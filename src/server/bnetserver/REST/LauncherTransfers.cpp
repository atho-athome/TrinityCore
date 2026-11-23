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

#include "LauncherTransfers.h"
#include "AccountRegistration.h"
#include "DatabaseEnv.h"
#include "Log.h"
#include "StringConvert.h"
#include "StringFormat.h"
#include <map>

namespace Battlenet::LauncherTransfers
{
namespace
{
    using Trinity::AccountRegistration::JsonEscape;
    using Trinity::AccountRegistration::JsonStringMember;

    constexpr uint32 RealmFlagOffline = 0x02;
    constexpr std::size_t ListedTransfers = 20;
    constexpr char const* OpenStatuses = "'pending','exporting','exported','imported','import_failed'";

    Reply Error(uint32 status, std::string_view code)
    {
        return { status, Trinity::StringFormat(R"({{"error":"{}"}})", code) };
    }

    template <typename T>
    Optional<T> NumberMember(std::string_view body, std::string_view name)
    {
        Optional<std::string> value = JsonStringMember(body, name);
        return value ? Trinity::StringTo<T>(*value) : Optional<T>();
    }

    struct RealmInfo
    {
        std::string Name;
        uint32 Build = 0;
        bool Online = false;
    };

    // the realms whose worldserver takes part
    std::map<uint32, RealmInfo> Realms()
    {
        std::map<uint32, RealmInfo> realms;
        if (QueryResult result = LoginDatabase.Query("SELECT r.id, r.name, r.gamebuild, r.flag FROM realmlist r "
            "JOIN battlenet_character_transfer_realms t ON t.realm_id = r.id ORDER BY r.name"))
        {
            do
            {
                Field* fields = result->Fetch();
                realms[fields[0].GetUInt32()] = { fields[1].GetString(), fields[2].GetUInt32(), !(fields[3].GetUInt8() & RealmFlagOffline) };
            } while (result->NextRow());
        }
        return realms;
    }

    std::string List(uint32 me)
    {
        std::map<uint32, RealmInfo> const realms = Realms();

        std::string realmsJson;
        for (auto const& [id, realm] : realms)
            realmsJson += Trinity::StringFormat(R"({}{{"id":{},"name":"{}","online":{}}})", realmsJson.empty() ? "" : ",", id,
                JsonEscape(realm.Name), realm.Online);

        // the caller's characters, without those already on their way
        std::string characters;
        if (QueryResult result = LoginDatabase.PQuery("SELECT i.realm_id, i.guid, i.name, i.race, i.class, i.level FROM battlenet_character_index i "
            "JOIN account a ON a.id = i.account_id WHERE a.battlenet_account = {0} AND NOT EXISTS (SELECT 1 FROM battlenet_character_transfers t "
            "WHERE t.source_realm_id = i.realm_id AND t.source_guid = i.guid AND t.status IN ({1})) ORDER BY i.realm_id, i.level DESC, i.name", me, OpenStatuses))
        {
            do
            {
                Field* fields = result->Fetch();
                auto source = realms.find(fields[0].GetUInt32());
                if (source == realms.end())
                    continue;

                std::string targets;
                for (auto const& [id, realm] : realms)
                    if (id != source->first && realm.Build == source->second.Build)
                        targets += Trinity::StringFormat("{}{}", targets.empty() ? "" : ",", id);

                characters += Trinity::StringFormat(R"({}{{"realm":{},"guid":"{}","name":"{}","race":{},"class":{},"level":{},"targets":[{}]}})",
                    characters.empty() ? "" : ",", source->first, fields[1].GetUInt64(), JsonEscape(fields[2].GetString()), fields[3].GetUInt8(),
                    fields[4].GetUInt8(), fields[5].GetUInt8(), targets);
            } while (result->NextRow());
        }

        std::string transfers;
        if (QueryResult result = LoginDatabase.PQuery("SELECT t.id, t.name, t.race, t.class, t.level, COALESCE(s.name, ''), COALESCE(d.name, ''), t.status, "
            "t.error, t.created, t.updated FROM battlenet_character_transfers t LEFT JOIN realmlist s ON s.id = t.source_realm_id "
            "LEFT JOIN realmlist d ON d.id = t.target_realm_id WHERE t.battlenet_account_id = {} ORDER BY t.id DESC LIMIT {}", me, ListedTransfers))
        {
            do
            {
                Field* fields = result->Fetch();
                transfers += Trinity::StringFormat(R"({}{{"id":{},"name":"{}","race":{},"class":{},"level":{},"from":"{}","to":"{}","status":"{}","error":"{}","created":{},"updated":{}}})",
                    transfers.empty() ? "" : ",", fields[0].GetUInt32(), JsonEscape(fields[1].GetString()), fields[2].GetUInt8(), fields[3].GetUInt8(),
                    fields[4].GetUInt8(), JsonEscape(fields[5].GetString()), JsonEscape(fields[6].GetString()), fields[7].GetString(),
                    JsonEscape(fields[8].GetString()), fields[9].GetUInt32(), fields[10].GetUInt32());
            } while (result->NextRow());
        }

        return Trinity::StringFormat(R"({{"realms":[{}],"characters":[{}],"transfers":[{}]}})", realmsJson, characters, transfers);
    }

    Optional<Reply> Request(uint32 me, std::string_view body)
    {
        Optional<uint32> realm = NumberMember<uint32>(body, "realm");
        Optional<uint64> guid = NumberMember<uint64>(body, "guid");
        Optional<uint32> target = NumberMember<uint32>(body, "target");
        if (!realm || !guid || !target)
            return Error(400, "invalid_request");

        QueryResult character = LoginDatabase.PQuery("SELECT i.account_id, i.name, i.race, i.class, i.level FROM battlenet_character_index i "
            "JOIN account a ON a.id = i.account_id WHERE i.realm_id = {} AND i.guid = {} AND a.battlenet_account = {}", *realm, *guid, me);
        if (!character)
            return Error(404, "character_not_found");

        std::map<uint32, RealmInfo> const realms = Realms();
        auto source = realms.find(*realm);
        auto destination = realms.find(*target);
        if (source == realms.end() || destination == realms.end() || source == destination || source->second.Build != destination->second.Build)
            return Error(409, "realm_unavailable");

        if (LoginDatabase.PQuery("SELECT 1 FROM battlenet_character_transfers WHERE battlenet_account_id = {} AND status IN ({}) LIMIT 1", me, OpenStatuses))
            return Error(409, "transfer_open");

        Field* fields = character->Fetch();
        std::string name = fields[1].GetString();
        LoginDatabase.EscapeString(name);
        uint32 const now = uint32(time(nullptr));
        LoginDatabase.DirectPExecute("INSERT INTO battlenet_character_transfers (battlenet_account_id, account_id, source_realm_id, source_guid, "
            "target_realm_id, name, race, class, level, created, updated) VALUES ({}, {}, {}, {}, {}, '{}', {}, {}, {}, {}, {})", me, fields[0].GetUInt32(),
            *realm, *guid, *target, name, fields[2].GetUInt8(), fields[3].GetUInt8(), fields[4].GetUInt8(), now, now);
        TC_LOG_INFO("server.http.login", "[Id {}] launcher: realm transfer of character {} from realm {} to realm {} queued", me, *guid, *realm, *target);
        return {};
    }

    Optional<Reply> Cancel(uint32 me, std::string_view body)
    {
        Optional<uint32> id = NumberMember<uint32>(body, "id");
        if (!id)
            return Error(400, "invalid_request");

        LoginDatabase.DirectPExecute("UPDATE battlenet_character_transfers SET status = 'cancelled', updated = UNIX_TIMESTAMP() "
            "WHERE id = {} AND battlenet_account_id = {} AND status = 'pending'", *id, me);
        QueryResult result = LoginDatabase.PQuery("SELECT status FROM battlenet_character_transfers WHERE id = {} AND battlenet_account_id = {}", *id, me);
        if (!result || (*result)[0].GetStringView() != "cancelled")
            return Error(409, "not_cancellable");
        return {};
    }
}

Reply Handle(uint32 battlenetAccountId, Action action, std::string_view body)
{
    Optional<Reply> error;
    switch (action)
    {
        case Action::List: break;
        case Action::Request: error = Request(battlenetAccountId, body); break;
        case Action::Cancel: error = Cancel(battlenetAccountId, body); break;
    }
    if (error)
        return *error;
    return { 200, List(battlenetAccountId) };
}
}
