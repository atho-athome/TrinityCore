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

/* ScriptData
Name: launcher_commandscript
%Complete: 100
Comment: Announcements for the Forever launcher (auth battlenet_launcher_announcements, bnetserver LauncherAnnouncements.h)
Category: commandscripts
EndScriptData */

#include "ScriptMgr.h"
#include "Chat.h"
#include "ChatCommand.h"
#include "DatabaseEnv.h"
#include "Language.h"
#include "RBAC.h"
#include "RealmList.h"
#include "StringConvert.h"
#include "StringFormat.h"
#include "Util.h"
#include "World.h"
#include "WorldSession.h"
#include <ctime>
#include <limits>

using namespace Trinity::ChatCommands;

namespace
{
    constexpr uint32 DefaultLifetime = DAY;
    constexpr std::size_t MaxTextLength = 255;     // battlenet_launcher_announcements.text
    constexpr uint32 MaxListed = 50;

    // only tokens made of <number><d|h|m|s> pairs (30m, 3h, 1d12h) count as a duration; anything else starts the text
    Optional<uint32> ParseDuration(std::string_view token)
    {
        if (token.empty() || !isdigit(static_cast<unsigned char>(token.front())) || isdigit(static_cast<unsigned char>(token.back())))
            return {};

        bool afterDigit = false;
        for (char c : token)
        {
            if (isdigit(static_cast<unsigned char>(c)))
                afterDigit = true;
            else if (afterDigit && (c == 'd' || c == 'h' || c == 'm' || c == 's'))
                afterDigit = false;
            else
                return {};
        }

        uint32 const secs = TimeStringToSecs(std::string(token));
        return secs ? Optional<uint32>(secs) : Optional<uint32>();
    }

    std::string Remaining(uint32 expires, uint32 now)
    {
        return expires ? "expires in " + secsToTimeString(expires > now ? expires - now : 0, TimeFormat::ShortText) : std::string("never expires");
    }
}

class launcher_commandscript : public CommandScript
{
public:
    launcher_commandscript() : CommandScript("launcher_commandscript") { }

    std::span<ChatCommandBuilder const> GetCommands() const override
    {
        static ChatCommandTable launcherCommandTable =
        {
            { "announce",   HandleLauncherAnnounceCommand,  rbac::RBAC_PERM_COMMAND_LAUNCHER_ANNOUNCE,  Console::Yes },
            { "list",       HandleLauncherListCommand,      rbac::RBAC_PERM_COMMAND_LAUNCHER_LIST,      Console::Yes },
            { "remove",     HandleLauncherRemoveCommand,    rbac::RBAC_PERM_COMMAND_LAUNCHER_REMOVE,    Console::Yes },
        };
        static ChatCommandTable commandTable =
        {
            { "launcher", launcherCommandTable },
        };
        return commandTable;
    }

    // .launcher announce [duration] text: shown by Forever launchers until it expires (24 hours without a duration) or this realm
    // starts again, and once in game
    static bool HandleLauncherAnnounceCommand(ChatHandler* handler, Tail args)
    {
        std::string_view rest = args;
        uint32 lifetime = DefaultLifetime;
        std::size_t const space = rest.find(' ');
        if (Optional<uint32> duration = ParseDuration(rest.substr(0, space)))
        {
            if (space == std::string_view::npos)
                return false;   // a duration without text

            lifetime = *duration;
            rest.remove_prefix(space + 1);
        }

        while (!rest.empty() && rest.front() == ' ')
            rest.remove_prefix(1);
        while (!rest.empty() && rest.back() == ' ')
            rest.remove_suffix(1);

        std::string text(rest);
        if (text.empty() || !utf8length(text))
            return false;

        if (utf8length(text) > MaxTextLength)
        {
            handler->PSendSysMessage("The announcement is too long: at most %u characters.", uint32(MaxTextLength));
            handler->SetSentErrorMessage(true);
            return false;
        }

        std::string const author = handler->GetSession() ? handler->GetSession()->GetPlayerName() : std::string("Console");
        uint32 const now = uint32(time(nullptr));
        if (lifetime > std::numeric_limits<uint32>::max() - now)
            return false;
        uint32 const expires = now + lifetime;

        LoginDatabasePreparedStatement* stmt = LoginDatabase.GetPreparedStatement(LOGIN_INS_LAUNCHER_ANNOUNCEMENT);
        stmt->setString(0, text);
        stmt->setString(1, author);
        stmt->setUInt32(2, sRealmList->GetCurrentRealmId().Realm);
        stmt->setUInt32(3, now);
        stmt->setUInt32(4, expires);
        LoginDatabase.DirectExecute(stmt);

        stmt = LoginDatabase.GetPreparedStatement(LOGIN_SEL_LAUNCHER_ANNOUNCEMENT_ID);
        stmt->setString(0, text);
        stmt->setString(1, author);
        stmt->setUInt32(2, now);
        PreparedQueryResult result = LoginDatabase.Query(stmt);
        if (!result || (*result)[0].IsNull())
        {
            handler->SendSysMessage("The announcement could not be stored.");
            handler->SetSentErrorMessage(true);
            return false;
        }

        sWorld->SendServerMessage(SERVER_MSG_STRING, handler->PGetParseString(LANG_SYSTEMMESSAGE, text.c_str()));
        handler->SendSysMessage(Trinity::StringFormat("Launcher announcement #{} posted, {} ({}).", (*result)[0].GetUInt32(),
            Remaining(expires, now), TimeToTimestampStr(time_t(expires))));
        return true;
    }

    // .launcher list: the announcements launchers show now, newest first
    static bool HandleLauncherListCommand(ChatHandler* handler)
    {
        uint32 const now = uint32(time(nullptr));
        LoginDatabasePreparedStatement* stmt = LoginDatabase.GetPreparedStatement(LOGIN_SEL_LAUNCHER_ANNOUNCEMENTS_ACTIVE);
        stmt->setUInt32(0, now);
        stmt->setUInt32(1, MaxListed);
        PreparedQueryResult result = LoginDatabase.Query(stmt);
        if (!result)
        {
            handler->SendSysMessage("No active launcher announcements.");
            return true;
        }

        do
        {
            Field* fields = result->Fetch();
            handler->SendSysMessage(Trinity::StringFormat("#{} by {}, {}: {}", fields[0].GetUInt32(), fields[2].GetStringView(),
                Remaining(fields[4].GetUInt32(), now), fields[1].GetStringView()));
        } while (result->NextRow());
        return true;
    }

    // .launcher remove #id
    static bool HandleLauncherRemoveCommand(ChatHandler* handler, std::string_view idArg)
    {
        if (!idArg.empty() && idArg.front() == '#')
            idArg.remove_prefix(1);
        Optional<uint32> id = Trinity::StringTo<uint32>(idArg);
        if (!id)
            return false;

        LoginDatabasePreparedStatement* stmt = LoginDatabase.GetPreparedStatement(LOGIN_SEL_LAUNCHER_ANNOUNCEMENT);
        stmt->setUInt32(0, *id);
        PreparedQueryResult result = LoginDatabase.Query(stmt);
        if (!result)
        {
            handler->PSendSysMessage("There is no launcher announcement #%u.", *id);
            handler->SetSentErrorMessage(true);
            return false;
        }

        stmt = LoginDatabase.GetPreparedStatement(LOGIN_DEL_LAUNCHER_ANNOUNCEMENT);
        stmt->setUInt32(0, *id);
        LoginDatabase.DirectExecute(stmt);
        handler->SendSysMessage(Trinity::StringFormat("Launcher announcement #{} removed: {}", *id, (*result)[0].GetStringView()));
        return true;
    }
};

// Announcements are mostly about a restart ("restart at 03:00"): once the realm that posted them is up again they are out of date,
// so a launcher started afterwards must not show them.
class launcher_announcements_world : public WorldScript
{
public:
    launcher_announcements_world() : WorldScript("launcher_announcements_world") { }

    void OnStartup() override
    {
        uint32 const now = uint32(time(nullptr));
        LoginDatabasePreparedStatement* stmt = LoginDatabase.GetPreparedStatement(LOGIN_UPD_LAUNCHER_ANNOUNCEMENTS_END);
        stmt->setUInt32(0, now);
        stmt->setUInt32(1, sRealmList->GetCurrentRealmId().Realm);
        stmt->setUInt32(2, now);
        LoginDatabase.DirectExecute(stmt);
    }
};

void AddSC_launcher_commandscript()
{
    new launcher_commandscript();
    new launcher_announcements_world();
}
