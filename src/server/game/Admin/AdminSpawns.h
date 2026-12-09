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

#ifndef TRINITYCORE_ADMIN_SPAWNS_H
#define TRINITYCORE_ADMIN_SPAWNS_H

#include "AdminApi.h"
#include <variant>

class Creature;
class Map;

namespace Trinity::Admin
{
AdminResponse HandleSpawn(AdminRequest const& request);
AdminResponse HandleDeleteSpawn(AdminRequest const& request);
AdminResponse HandleMoveSpawn(AdminRequest const& request);
AdminResponse HandleListSpawnsNear(AdminRequest const& request);
AdminResponse HandleGetLiveObject(AdminRequest const& request);

struct LiveCreature
{
    Creature* Live = nullptr;
    uint32 Entry = 0;
    uint32 MapId = 0;
    uint32 InstanceId = 0;
};

std::variant<LiveCreature, AdminResponse> FindLiveCreature(AdminRequest const& request, std::string_view field, SpawnRef const& ref);
}

#endif
