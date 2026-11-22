/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "LauncherFriends.h"
#include "AccountRegistration.h"
#include "BattleTag.h"
#include "DatabaseEnv.h"
#include "Log.h"
#include "StringConvert.h"
#include "StringFormat.h"
#include "Util.h"
#include <algorithm>
#include <map>
#include <vector>

namespace Battlenet::LauncherFriends
{
namespace
{
    using Trinity::AccountRegistration::JsonEscape;
    using Trinity::AccountRegistration::JsonStringMember;

    // the same limits as the game's friends service
    constexpr std::size_t MaxFriends = 200;
    constexpr std::size_t MaxPendingInvitations = 100;
    constexpr std::size_t MaxNoteLength = 127;

    enum PresenceStatus : uint8 { StatusOnline = 0, StatusAway = 1, StatusBusy = 2, StatusHidden = 3 };

    Reply Error(uint32 status, std::string_view code)
    {
        return { status, Trinity::StringFormat(R"({{"error":"{}"}})", code) };
    }

    std::size_t Count(std::string const& sql)
    {
        if (QueryResult result = LoginDatabase.Query(sql.c_str()))
            return std::size_t((*result)[0].GetUInt64());
        return 0;
    }

    bool AreFriends(uint32 me, uint32 other)
    {
        return LoginDatabase.PQuery("SELECT 1 FROM battlenet_friends WHERE account_id = {} AND friend_account_id = {}", me, other) != nullptr;
    }

    void MakeFriends(uint32 a, uint32 b)
    {
        LoginDatabaseTransaction trans = LoginDatabase.BeginTransaction();
        trans->PAppend("DELETE FROM battlenet_friend_invitations WHERE (inviter_account_id = {0} AND invitee_account_id = {1}) OR (inviter_account_id = {1} AND invitee_account_id = {0})", a, b);
        trans->PAppend("REPLACE INTO battlenet_friends (account_id, friend_account_id, created) VALUES ({0}, {1}, {2}), ({1}, {0}, {2})", a, b, uint32(time(nullptr)));
        LoginDatabase.DirectCommitTransaction(trans);
        TC_LOG_INFO("server.http.login", "[Id {}] launcher: now Battle.net friends with account {}", a, b);
    }

    Optional<uint32> IdMember(std::string_view body)
    {
        Optional<std::string> id = JsonStringMember(body, "id");
        return id ? Trinity::StringTo<uint32>(*id) : Optional<uint32>();
    }

    std::string Tag(Field const& field)
    {
        return field.IsNull() ? std::string() : field.GetString();
    }

    struct Game
    {
        std::string Realm, Character, Zone;
        uint32 Race = 0, Class = 0, Level = 0;
        uint8 Status = StatusOnline;
    };

    struct Presence
    {
        bool Launcher = false;
        bool Hidden = false;        // appears offline in a game: offline everywhere
        std::vector<Game> Games;
    };

    std::string List(uint32 me)
    {
        uint32 const now = uint32(time(nullptr));

        // who of the friends is online where
        std::map<uint32, Presence> presence;
        if (QueryResult result = LoginDatabase.PQuery("SELECT p.account_id, p.realm_id, p.realm_name, p.character_name, p.race, p.class, p.level, p.zone, "
            "p.status, p.updated FROM battlenet_presence p JOIN battlenet_friends f ON f.friend_account_id = p.account_id WHERE f.account_id = {} "
            "ORDER BY p.realm_name", me))
        {
            do
            {
                Field* fields = result->Fetch();
                Presence& entry = presence[fields[0].GetUInt32()];
                if (fields[1].GetUInt32() == 0)
                {
                    entry.Launcher = fields[9].GetUInt32() + LauncherOnlineSeconds >= now;
                    continue;
                }
                Game game{ fields[2].GetString(), fields[3].GetString(), fields[7].GetString(), fields[4].GetUInt8(), fields[5].GetUInt8(),
                    fields[6].GetUInt8(), fields[8].GetUInt8() };
                if (game.Status == StatusHidden)
                    entry.Hidden = true;
                else
                    entry.Games.push_back(std::move(game));
            } while (result->NextRow());
        }

        std::string friends;
        if (QueryResult result = LoginDatabase.PQuery("SELECT f.friend_account_id, a.battle_tag, f.note, f.created FROM battlenet_friends f "
            "JOIN battlenet_accounts a ON a.id = f.friend_account_id WHERE f.account_id = {}", me))
        {
            do
            {
                Field* fields = result->Fetch();
                uint32 const id = fields[0].GetUInt32();
                auto itr = presence.find(id);
                Presence const* where = itr != presence.end() ? &itr->second : nullptr;
                bool const hidden = !where || where->Hidden;
                std::string status = "offline";
                std::string games;
                if (!hidden && !where->Games.empty())
                {
                    uint8 best = StatusBusy;
                    for (Game const& game : where->Games)
                    {
                        best = std::min(best, game.Status);
                        games += Trinity::StringFormat(R"({}{{"realm":"{}","character":"{}","race":{},"class":{},"level":{},"zone":"{}"}})",
                            games.empty() ? "" : ",", JsonEscape(game.Realm), JsonEscape(game.Character), game.Race, game.Class, game.Level,
                            JsonEscape(game.Zone));
                    }
                    status = best == StatusAway ? "away" : best == StatusBusy ? "busy" : "online";
                }
                else if (!hidden && where->Launcher)
                    status = "online";

                friends += Trinity::StringFormat(R"({}{{"id":{},"battle_tag":"{}","note":"{}","created":{},"status":"{}","launcher":{},"games":[{}]}})",
                    friends.empty() ? "" : ",", id, JsonEscape(Tag(fields[1])), JsonEscape(fields[2].GetString()), fields[3].GetUInt32(), status,
                    !hidden && where->Launcher, games);
            } while (result->NextRow());
        }

        auto invitations = [](QueryResult result)
        {
            std::string out;
            if (result)
            {
                do
                {
                    Field* fields = result->Fetch();
                    out += Trinity::StringFormat(R"({}{{"id":{},"account":{},"battle_tag":"{}","created":{}}})", out.empty() ? "" : ",",
                        fields[0].GetUInt32(), fields[1].GetUInt32(), JsonEscape(Tag(fields[2])), fields[3].GetUInt32());
                } while (result->NextRow());
            }
            return out;
        };
        std::string const received = invitations(LoginDatabase.PQuery("SELECT i.id, i.inviter_account_id, a.battle_tag, i.created FROM battlenet_friend_invitations i "
            "JOIN battlenet_accounts a ON a.id = i.inviter_account_id WHERE i.invitee_account_id = {} ORDER BY i.created", me));
        std::string const sent = invitations(LoginDatabase.PQuery("SELECT i.id, i.invitee_account_id, a.battle_tag, i.created FROM battlenet_friend_invitations i "
            "JOIN battlenet_accounts a ON a.id = i.invitee_account_id WHERE i.inviter_account_id = {} ORDER BY i.created", me));

        return Trinity::StringFormat(R"({{"battle_tag":"{}","friends":[{}],"received":[{}],"sent":[{}]}})",
            JsonEscape(Trinity::BattleTag::Read(me)), friends, received, sent);
    }

    // nullopt: done, the caller answers with the list
    Optional<Reply> Invite(uint32 me, std::string_view body)
    {
        Optional<std::string> target = JsonStringMember(body, "target");
        if (!target)
            return Error(400, "bad_request");
        std::string upper = *target;
        Utf8ToUpperOnlyLatin(upper);
        upper.erase(0, upper.find_first_not_of(" \t"));
        upper.erase(upper.find_last_not_of(" \t") + 1);
        if (upper.empty() || upper.size() > 320)
            return Error(400, "bad_request");
        LoginDatabase.EscapeString(upper);

        QueryResult found = LoginDatabase.PQuery("SELECT id FROM battlenet_accounts WHERE UPPER(battle_tag) = '{0}' OR email = '{0}' LIMIT 1", upper);
        if (!found)
            return Error(404, "friend_not_found");
        uint32 const other = (*found)[0].GetUInt32();
        if (other == me)
            return Error(400, "friend_self");
        if (AreFriends(me, other))
            return Error(409, "friend_already");
        if (Count(Trinity::StringFormat("SELECT COUNT(*) FROM battlenet_friends WHERE account_id = {}", me)) >= MaxFriends)
            return Error(409, "friend_list_full");

        // they asked first: that makes us friends, as in game
        if (LoginDatabase.PQuery("SELECT 1 FROM battlenet_friend_invitations WHERE inviter_account_id = {} AND invitee_account_id = {}", other, me))
        {
            if (Count(Trinity::StringFormat("SELECT COUNT(*) FROM battlenet_friends WHERE account_id = {}", other)) >= MaxFriends)
                return Error(409, "friend_their_list_full");
            MakeFriends(me, other);
            return {};
        }

        if (LoginDatabase.PQuery("SELECT 1 FROM battlenet_friend_invitations WHERE inviter_account_id = {} AND invitee_account_id = {}", me, other))
            return Error(409, "friend_already_invited");
        if (Count(Trinity::StringFormat("SELECT COUNT(*) FROM battlenet_friend_invitations WHERE inviter_account_id = {}", me)) >= MaxPendingInvitations)
            return Error(409, "friend_too_many_invitations");

        LoginDatabase.DirectPExecute("INSERT IGNORE INTO battlenet_friend_invitations (inviter_account_id, invitee_account_id, created) VALUES ({}, {}, UNIX_TIMESTAMP())",
            me, other);
        TC_LOG_INFO("server.http.login", "[Id {}] launcher: Battle.net friend invitation to account {}", me, other);
        return {};
    }

    Optional<Reply> Accept(uint32 me, std::string_view body)
    {
        Optional<uint32> id = IdMember(body);
        if (!id)
            return Error(400, "bad_request");
        QueryResult result = LoginDatabase.PQuery("SELECT inviter_account_id FROM battlenet_friend_invitations WHERE id = {} AND invitee_account_id = {}", *id, me);
        if (!result)
            return Error(404, "friend_invitation_gone");
        uint32 const other = (*result)[0].GetUInt32();
        if (Count(Trinity::StringFormat("SELECT COUNT(*) FROM battlenet_friends WHERE account_id = {}", me)) >= MaxFriends)
            return Error(409, "friend_list_full");
        if (Count(Trinity::StringFormat("SELECT COUNT(*) FROM battlenet_friends WHERE account_id = {}", other)) >= MaxFriends)
            return Error(409, "friend_their_list_full");
        MakeFriends(me, other);
        return {};
    }

    // decline (as invitee) or revoke (as inviter); gone already counts as done
    Optional<Reply> DropInvitation(uint32 me, std::string_view body, char const* column)
    {
        Optional<uint32> id = IdMember(body);
        if (!id)
            return Error(400, "bad_request");
        LoginDatabase.DirectPExecute("DELETE FROM battlenet_friend_invitations WHERE id = {} AND {} = {}", *id, column, me);
        return {};
    }

    Optional<Reply> Remove(uint32 me, std::string_view body)
    {
        Optional<uint32> other = IdMember(body);
        if (!other)
            return Error(400, "bad_request");
        LoginDatabase.DirectPExecute("DELETE FROM battlenet_friends WHERE (account_id = {0} AND friend_account_id = {1}) OR (account_id = {1} AND friend_account_id = {0})",
            me, *other);
        TC_LOG_INFO("server.http.login", "[Id {}] launcher: removed Battle.net friend {}", me, *other);
        return {};
    }

    Optional<Reply> Note(uint32 me, std::string_view body)
    {
        Optional<uint32> other = IdMember(body);
        Optional<std::string> note = JsonStringMember(body, "note");
        if (!other || !note)
            return Error(400, "bad_request");
        std::wstring wide;
        if (!Utf8toWStr(*note, wide) || wide.size() > MaxNoteLength)
            return Error(400, "friend_note_too_long");
        std::ranges::replace_if(*note, [](char c) { return uint8(c) < 0x20; }, ' ');
        LoginDatabase.EscapeString(*note);
        LoginDatabase.DirectPExecute("UPDATE battlenet_friends SET note = '{}' WHERE account_id = {} AND friend_account_id = {}", *note, me, *other);
        return {};
    }

    Optional<Reply> SetBattleTag(uint32 me, std::string_view body)
    {
        Optional<std::string> name = JsonStringMember(body, "name");
        if (!name)
            return Error(400, "bad_request");
        if (!Trinity::BattleTag::IsValidName(*name))
            return Error(400, "battletag_invalid");
        if (Trinity::BattleTag::Assign(me, *name, false).empty())
            return Error(409, "battletag_full");
        return {};
    }
}

Reply Handle(uint32 accountId, Action action, std::string_view body)
{
    Optional<Reply> error;
    switch (action)
    {
        case Action::List: break;
        case Action::Invite: error = Invite(accountId, body); break;
        case Action::Accept: error = Accept(accountId, body); break;
        case Action::Decline: error = DropInvitation(accountId, body, "invitee_account_id"); break;
        case Action::Revoke: error = DropInvitation(accountId, body, "inviter_account_id"); break;
        case Action::Remove: error = Remove(accountId, body); break;
        case Action::Note: error = Note(accountId, body); break;
        case Action::BattleTag: error = SetBattleTag(accountId, body); break;
    }
    if (error)
        return *error;

    // the launcher is online while it asks
    LoginDatabase.DirectPExecute("INSERT INTO battlenet_presence (account_id, realm_id, updated) VALUES ({}, 0, UNIX_TIMESTAMP()) "
        "ON DUPLICATE KEY UPDATE updated = VALUES(updated)", accountId);
    return { 200, List(accountId) };
}
}
