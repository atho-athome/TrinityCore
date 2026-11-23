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

#ifndef TRINITYCORE_LAUNCHER_TRANSFERS_H
#define TRINITYCORE_LAUNCHER_TRANSFERS_H

#include "LauncherFriends.h"

// Realm transfers for the Forever launcher (bnetserver /bnetserver/launcher/transfers/...). The bnetserver only queues them in auth
// battlenet_character_transfers; the worldservers of both realms carry them out (game CharacterTransfer.h) and keep the
// character list in battlenet_character_index.
//
// Every call answers with the caller's whole picture:
// {"realms":[{"id":1,"name":"Forever","online":true}],
//  "characters":[{"realm":1,"guid":"42","name":"Ora","race":4,"class":11,"level":20,"targets":[2]}],
//  "transfers":[{"id":5,"name":"Ora","race":4,"class":11,"level":20,"from":"Forever","to":"Other","status":"pending","error":"",
//    "created":1763856000,"updated":1763856000}]}
// status is pending, exporting, exported, imported, import_failed, done, failed or cancelled; error says why it failed
// (character_not_found, auctions, guild_master, export_failed, too_many_characters, import_failed) or is renamed when the
// character has to pick a new name on the target realm. An error is {"error":"<code>"} with a 4xx status.
namespace Battlenet::LauncherTransfers
{
    using Reply = LauncherFriends::Reply;

    enum class Action
    {
        List,       // GET
        Request,    // {"realm":"1","guid":"42","target":"2"}
        Cancel      // {"id":"5"}: only while it is pending
    };

    Reply Handle(uint32 battlenetAccountId, Action action, std::string_view body);
}

#endif // TRINITYCORE_LAUNCHER_TRANSFERS_H
