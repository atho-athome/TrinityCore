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

#ifndef TRINITYCORE_LAUNCHER_ANNOUNCEMENTS_H
#define TRINITYCORE_LAUNCHER_ANNOUNCEMENTS_H

#include "LauncherFriends.h"

// Announcements for the Forever launcher (bnetserver GET /bnetserver/launcher/announcements/), e.g. "Neustart um 03:00".
// GMs post them in game with .launcher announce (cs_launcher.cpp) into auth battlenet_launcher_announcements. They are
// public: no launcher token needed, the launcher polls them before sign-in too. An announcement ends at its expiry or when
// the realm that posted it starts again (cs_launcher.cpp), so launchers started after a restart do not see stale ones.
//
// The answer holds the active ones (expires 0 = never, or still in the future), newest first, at most MaxListed:
// {"announcements":[{"id":3,"text":"Neustart um 03:00","author":"Ora","created":1763856000,"expires":1763942400}]}
namespace Battlenet::LauncherAnnouncements
{
    using Reply = LauncherFriends::Reply;

    constexpr uint32 MaxListed = 10;

    Reply List();
}

#endif // TRINITYCORE_LAUNCHER_ANNOUNCEMENTS_H
