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

#ifndef TRINITYCORE_LAUNCHER_FRIENDS_H
#define TRINITYCORE_LAUNCHER_FRIENDS_H

#include "Define.h"
#include <string>
#include <string_view>

// Battle.net friends and the BattleTag for the Forever launcher (bnetserver /bnetserver/launcher/friends/... and
// /bnetserver/launcher/battletag/). The same tables the game's friends service uses (auth battlenet_friends,
// battlenet_friend_invitations, battlenet_accounts.battle_tag), plus battlenet_presence for who is online where.
//
// Every call answers with the caller's whole list:
// {"battle_tag":"Name#1234","friends":[{"id":7,"battle_tag":"Ora#2345","note":"","created":1763856000,"status":"online",
//   "launcher":false,"games":[{"realm":"Forever","character":"Ora","race":4,"class":11,"level":20,"zone":"Darkshore"}]}],
//  "received":[{"id":3,"account":9,"battle_tag":"Karrz#1111","created":1763856000}],"sent":[...]}
// status is online, away, busy or offline. An error is {"error":"<code>"} with a 4xx status.
namespace Battlenet::LauncherFriends
{
    enum class Action
    {
        List,           // GET
        Invite,         // {"target":"Name#1234" or e-mail}; accepts at once when the target has already invited the caller
        Accept,         // {"id":"<invitation id>"}
        Decline,        // {"id":"<invitation id>"}
        Revoke,         // {"id":"<invitation id>"}
        Remove,         // {"id":"<friend account id>"}
        Note,           // {"id":"<friend account id>","note":"..."}
        BattleTag       // {"name":"Ora"}: the server draws the number
    };

    // How long a launcher counts as online after its last friends call.
    constexpr uint32 LauncherOnlineSeconds = 120;

    struct Reply
    {
        uint32 Status = 200;    // HTTP status
        std::string Body;
    };

    Reply Handle(uint32 accountId, Action action, std::string_view body);
}

#endif // TRINITYCORE_LAUNCHER_FRIENDS_H
