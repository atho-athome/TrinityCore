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
#include <functional>
#include <unordered_map>
#include <variant>

class Map;
class WorldObject;
struct SpawnData;

namespace Trinity::Admin
{
AdminResponse HandleSpawn(AdminRequest const& request);
AdminResponse HandleDeleteSpawn(AdminRequest const& request);
AdminResponse HandleMoveSpawn(AdminRequest const& request);
AdminResponse HandleListSpawnsNear(AdminRequest const& request);
AdminResponse HandleGetLiveObject(AdminRequest const& request);
TC_GAME_API GetLiveObjectResponse LiveObjectOf(SpawnKind kind, WorldObject const& object, Map const* where);

struct LocatedSpawn
{
    SpawnData const* Data = nullptr;
    Map* Where = nullptr;
    WorldObject* Object = nullptr;
};

class TC_GAME_API TemporaryCreatures
{
public:
    static constexpr std::size_t PruneAt = 1024;

    void Add(ObjectGuid guid, uint32 instanceId, std::function<bool(ObjectGuid guid, uint32 instanceId)> const& alive);
    void Remove(ObjectGuid guid) { _known.erase(guid); }
    bool Contains(ObjectGuid guid) const { return _known.contains(guid); }
    std::size_t Size() const { return _known.size(); }

private:
    std::unordered_map<ObjectGuid, uint32> _known;
    std::size_t _pruneAt = PruneAt;
};

TC_GAME_API bool IsAdminTemporaryCreature(ObjectGuid guid);

std::variant<LocatedSpawn, AdminResponse> LocateSpawn(AdminRequest const& request, std::string_view field, std::string_view spawnField, SpawnRef const& ref);
}

#endif
