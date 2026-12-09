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

#include "AdminSpawns.h"
#include "CellImpl.h"
#include "Creature.h"
#include "DB2Stores.h"
#include "DatabaseEnv.h"
#include "GameObject.h"
#include "GameTime.h"
#include "IteratorPair.h"
#include "Log.h"
#include "Map.h"
#include "MapManager.h"
#include "ObjectMgr.h"
#include "PhasingHandler.h"
#include "PoolMgr.h"
#include "StringFormat.h"
#include "TemporarySummon.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <variant>

namespace Trinity::Admin
{
namespace
{
constexpr Seconds TemporaryCorpseDespawn = 60s;

struct Refusal
{
    RejectionCode Code = RejectionCode::InvalidRequest;
    RejectionDetail Detail = RejectionDetail::Unspecified;
    std::string Message;
};

using SpawnOutcome = std::variant<SpawnInfo, Refusal>;

AdminResponse Refuse(AdminRequest const& request, Refusal refusal)
{
    return Reject(request.Context.RequestId, refusal.Code, refusal.Detail, std::move(refusal.Message));
}

std::string_view KindName(SpawnKind kind)
{
    return kind == SpawnKind::Creature ? "creature" : "game object";
}

SpawnObjectType SpawnTypeOf(SpawnKind kind)
{
    return kind == SpawnKind::Creature ? SPAWN_TYPE_CREATURE : SPAWN_TYPE_GAMEOBJECT;
}

std::string NameOf(SpawnKind kind, uint32 entry)
{
    if (kind == SpawnKind::Creature)
    {
        if (CreatureTemplate const* creatureTemplate = sObjectMgr->GetCreatureTemplate(entry))
            return creatureTemplate->Name;
    }
    else if (GameObjectTemplate const* goInfo = sObjectMgr->GetGameObjectTemplate(entry))
        return goInfo->name;

    return {};
}

std::string DescribePosition(Position const& pos)
{
    return Trinity::StringFormat("({}, {}, {})", pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ());
}

bool IsBaseMap(uint32 mapId)
{
    MapEntry const* map = sMapStore.LookupEntry(mapId);
    return map && !map->Instanceable() && !map->IsGarrison() && !sObjectMgr->IsTransportMap(mapId);
}

Optional<Refusal> CheckDestination(std::string_view field, uint32 mapId, Position const& pos)
{
    if (!sMapStore.LookupEntry(mapId) || sObjectMgr->IsTransportMap(mapId))
        return Refusal{ .Detail = RejectionDetail::InvalidDestination,
            .Message = Trinity::StringFormat("{}: map {} is not a map objects can be spawned on", field, mapId) };

    if (!MapManager::IsValidMapCoord(mapId, pos))
        return Refusal{ .Detail = RejectionDetail::InvalidDestination,
            .Message = Trinity::StringFormat("{}: {} is not a valid position on map {}", field, DescribePosition(pos), mapId) };

    return {};
}

Optional<Refusal> CheckPhase(std::string_view field, uint32 phaseId)
{
    if (!phaseId)
        return {};

    if (phaseId > std::numeric_limits<uint16>::max() || !sPhaseStore.LookupEntry(phaseId))
        return Refusal{ .Message = Trinity::StringFormat("{}.phaseId {} is not a phase", field, phaseId) };

    if (PhasingHandler::IsPersonalPhase(phaseId))
        return Refusal{ .Message = Trinity::StringFormat("{}.phaseId {} is a personal phase", field, phaseId) };

    return {};
}

Optional<Refusal> CheckEntry(std::string_view field, SpawnKind kind, uint32 entry)
{
    if (kind == SpawnKind::Creature)
    {
        if (!sObjectMgr->GetCreatureTemplate(entry))
            return Refusal{ .Code = RejectionCode::NotFound, .Detail = RejectionDetail::EntryNotFound,
                .Message = Trinity::StringFormat("{}.entry {} is not a creature template", field, entry) };
        return {};
    }

    GameObjectTemplate const* goInfo = sObjectMgr->GetGameObjectTemplate(entry);
    if (!goInfo)
        return Refusal{ .Code = RejectionCode::NotFound, .Detail = RejectionDetail::EntryNotFound,
            .Message = Trinity::StringFormat("{}.entry {} is not a game object template", field, entry) };

    if (goInfo->displayId && !sGameObjectDisplayInfoStore.LookupEntry(goInfo->displayId))
        return Refusal{ .Detail = RejectionDetail::EntryNotSpawnable,
            .Message = Trinity::StringFormat("{}.entry {} has the unknown display id {}", field, entry, goInfo->displayId) };

    if (goInfo->type == GAMEOBJECT_TYPE_TRANSPORT || goInfo->type == GAMEOBJECT_TYPE_MAP_OBJ_TRANSPORT)
        return Refusal{ .Detail = RejectionDetail::EntryNotSpawnable,
            .Message = Trinity::StringFormat("{}.entry {} is a transport", field, entry) };

    return {};
}

Optional<std::string> WhyNotManageable(Creature const& creature)
{
    if (creature.GetSpawnId())
        return Trinity::StringFormat("has spawn id {}, use spawnId", creature.GetSpawnId());
    if (creature.IsPet() || creature.IsTotem() || creature.HasUnitTypeMask(UNIT_MASK_MINION | UNIT_MASK_GUARDIAN | UNIT_MASK_PUPPET))
        return "is a pet, guardian, totem or minion";
    if (!creature.GetOwnerGUID().IsEmpty())
        return Trinity::StringFormat("is owned by {}", creature.GetOwnerGUID().ToString());
    if (!creature.GetCharmerGUID().IsEmpty())
        return Trinity::StringFormat("is charmed by {}", creature.GetCharmerGUID().ToString());
    if (creature.GetVehicle())
        return "rides a vehicle";
    if (creature.GetTransport())
        return "is on a transport";
    if (TempSummon const* summon = creature.ToTempSummon(); summon && !summon->GetSummonerGUID().IsEmpty())
        return Trinity::StringFormat("was summoned by {}", summon->GetSummonerGUID().ToString());
    return {};
}

Optional<std::string> WhyNotManageable(GameObject const& go)
{
    if (go.GetSpawnId())
        return Trinity::StringFormat("has spawn id {}, use spawnId", go.GetSpawnId());
    if (!go.GetOwnerGUID().IsEmpty())
        return Trinity::StringFormat("is owned by {}", go.GetOwnerGUID().ToString());
    if (go.IsTransport() || go.GetGoType() == GAMEOBJECT_TYPE_TRANSPORT || go.GetGoType() == GAMEOBJECT_TYPE_MAP_OBJ_TRANSPORT)
        return "is a transport";
    if (go.GetTransport())
        return "is on a transport";
    return {};
}

void SetPosition(SpawnInfo& info, Position const& pos)
{
    info.PositionX = pos.GetPositionX();
    info.PositionY = pos.GetPositionY();
    info.PositionZ = pos.GetPositionZ();
    info.Orientation = pos.GetOrientation();
}

uint32 PhaseOf(WorldObject const& object)
{
    PhaseShift::PhaseContainer const& phases = object.GetPhaseShift().GetPhases();
    return phases.empty() ? 0 : phases.begin()->Id;
}

int64 DespawnAtUnix(Milliseconds left)
{
    if (left <= 0ms)
        return 0;

    return int64(GameTime::GetGameTime()) + int64((left.count() + 999) / 1000);
}

int64 DespawnAtUnix(Creature const& creature)
{
    TempSummon const* summon = creature.ToTempSummon();
    if (!summon || summon->GetSummonType() != TEMPSUMMON_TIMED_DESPAWN)
        return 0;

    return DespawnAtUnix(summon->GetTimer());
}

int64 DespawnAtUnix(GameObject const& go)
{
    return DespawnAtUnix(go.GetDespawnDelay());
}

LiveObjectCondition ConditionOf(WorldObject const* object)
{
    if (!object)
        return LiveObjectCondition::Absent;

    if (Creature const* creature = object->ToCreature())
    {
        switch (creature->getDeathState())
        {
            case JUST_DIED:
            case CORPSE:
                return LiveObjectCondition::Corpse;
            case DEAD:
                return LiveObjectCondition::Despawned;
            default:
                return LiveObjectCondition::Alive;
        }
    }

    GameObject const* go = object->ToGameObject();
    return go && !go->isSpawned() ? LiveObjectCondition::Despawned : LiveObjectCondition::Alive;
}

int64 ObjectRespawnAtUnix(WorldObject const* object)
{
    if (ConditionOf(object) != LiveObjectCondition::Despawned)
        return 0;

    if (Creature const* creature = object->ToCreature())
        return int64(creature->GetRespawnTime());

    return int64(object->ToGameObject()->GetRespawnTime());
}

template <typename Object>
SpawnInfo DescribeTemporary(SpawnKind kind, Object const& object)
{
    SpawnInfo info;
    info.Kind = kind;
    info.Entry = object.GetEntry();
    info.Name = NameOf(kind, object.GetEntry());
    info.Guid = object.GetGUID().ToString();
    info.MapId = object.GetMapId();
    info.InstanceId = object.GetInstanceId();
    SetPosition(info, object);
    info.PhaseId = PhaseOf(object);
    info.GridLoaded = object.GetMap()->IsGridLoaded(object.GetPosition());
    info.InWorld = object.IsInWorld();
    info.DespawnAtUnix = DespawnAtUnix(object);
    info.State = DeriveLiveState(ConditionOf(&object), info.GridLoaded, 0);
    return info;
}

WorldObject const* LiveCopy(SpawnKind kind, Map const* map, uint64 spawnId)
{
    if (!map)
        return nullptr;

    if (kind == SpawnKind::Creature)
        return map->GetCreatureBySpawnId(spawnId);

    return map->GetGameObjectBySpawnId(spawnId);
}

SpawnInfo DescribePersistent(SpawnKind kind, SpawnData const& data, Map const* map, WorldObject const* live)
{
    SpawnInfo info;
    info.Kind = kind;
    info.Entry = data.id;
    info.Name = NameOf(kind, data.id);
    info.Persistent = true;
    info.SpawnId = data.spawnId;
    info.MapId = data.mapId;
    SetPosition(info, data.spawnPoint);
    info.PhaseId = data.phaseId;
    if (map)
    {
        info.InstanceId = map->GetInstanceId();
        info.GridLoaded = map->IsGridLoaded(data.spawnPoint);
    }
    if (live)
    {
        info.Guid = live->GetGUID().ToString();
        SetPosition(info, *live);
        info.InWorld = live->IsInWorld();
    }
    int64 respawnAtUnix = map ? int64(map->GetRespawnTime(SpawnTypeOf(kind), data.spawnId)) : 0;
    if (!respawnAtUnix)
        respawnAtUnix = ObjectRespawnAtUnix(live);
    info.State = DeriveLiveState(ConditionOf(live), info.GridLoaded, respawnAtUnix);
    info.RespawnAtUnix = ReportedRespawnAtUnix(info.State, respawnAtUnix);
    return info;
}

SpawnInfo DescribePersistent(SpawnKind kind, SpawnData const& data, Map const* map)
{
    return DescribePersistent(kind, data, map, LiveCopy(kind, map, data.spawnId));
}

SpawnData const* FindSpawnData(SpawnKind kind, uint64 spawnId)
{
    if (kind == SpawnKind::Creature)
        return sObjectMgr->GetCreatureData(spawnId);

    return sObjectMgr->GetGameObjectData(spawnId);
}

Optional<Refusal> CheckPersistentRef(std::string_view field, SpawnRef const& ref, SpawnData const* data)
{
    if (!data)
        return Refusal{ .Code = RejectionCode::NotFound, .Detail = RejectionDetail::SpawnNotFound,
            .Message = Trinity::StringFormat("{}.spawn.spawnId {} is not a {} spawn", field, ref.SpawnId, KindName(ref.Kind)) };

    if (!IsBaseMap(data->mapId))
        return Refusal{ .Detail = RejectionDetail::MapNotPersistent,
            .Message = Trinity::StringFormat("{}: {} spawn {} is on map {}, which is not a base map", field, KindName(ref.Kind), ref.SpawnId, data->mapId) };

    return {};
}

Optional<Refusal> FindTemporaryMap(std::string_view field, SpawnRef const& ref, Map*& map)
{
    map = sMapMgr->FindMap(ref.MapId, ref.InstanceId);
    if (map)
        return {};

    if (ref.InstanceId)
        return Refusal{ .Code = RejectionCode::NotFound, .Detail = RejectionDetail::InstanceNotFound,
            .Message = Trinity::StringFormat("{}: map {} has no running instance {}", field, ref.MapId, ref.InstanceId) };

    return Refusal{ .Code = RejectionCode::NotFound, .Detail = RejectionDetail::SpawnNotFound,
        .Message = Trinity::StringFormat("{}: map {} is not loaded, so {} is not in the world", field, ref.MapId, ref.Guid.ToString()) };
}

template <typename Object>
Optional<Refusal> FindTemporary(std::string_view field, SpawnRef const& ref, Map& map, Object*& object)
{
    if constexpr (std::is_same_v<Object, Creature>)
        object = map.GetCreature(ref.Guid);
    else
        object = map.GetGameObject(ref.Guid);

    if (!object || !object->IsInWorld())
        return Refusal{ .Code = RejectionCode::NotFound, .Detail = RejectionDetail::SpawnNotFound,
            .Message = Trinity::StringFormat("{}.spawn.guid {} is not on map {} instance {}", field, ref.Guid.ToString(), ref.MapId, ref.InstanceId) };

    if (Optional<std::string> why = WhyNotManageable(*object))
        return Refusal{ .Code = RejectionCode::Conflict, .Detail = RejectionDetail::SpawnNotManageable,
            .Message = Trinity::StringFormat("{}.spawn.guid {} {}", field, ref.Guid.ToString(), *why) };

    return {};
}

Optional<Refusal> CheckGridLoaded(std::string_view field, Map const& map, Position const& pos)
{
    if (map.IsGridLoaded(pos))
        return {};

    return Refusal{ .Code = RejectionCode::Conflict, .Detail = RejectionDetail::GridNotLoaded,
        .Message = Trinity::StringFormat("{}: the grid at {} on map {} instance {} is not loaded", field, DescribePosition(pos), map.GetId(),
            map.GetInstanceId()) };
}

GameObject* CreateTemporaryGameObject(uint32 entry, Map& map, Position const& pos, uint32 phaseId, Milliseconds despawnAfter)
{
    GameObject* go = GameObject::CreateGameObject(entry, &map, pos, QuaternionData::fromOrientation(pos.GetOrientation()), InitialPhaseShift(), 255,
        GO_STATE_READY);
    if (!go)
        return nullptr;

    if (phaseId)
        PhasingHandler::InitDbPhaseShift(go->GetPhaseShift(), 0, uint16(phaseId), 0);

    if (!map.AddToMap(go))
    {
        delete go;
        return nullptr;
    }

    if (despawnAfter > 0ms)
        go->DespawnOrUnsummon(despawnAfter);

    return go;
}

SpawnOutcome SpawnTemporary(std::string_view field, SpawnKind kind, SpawnRequest const& spawn, Position const& pos)
{
    Map* map = sMapMgr->FindMap(spawn.MapId, spawn.InstanceId);
    if (!map)
    {
        if (spawn.InstanceId)
            return Refusal{ .Code = RejectionCode::NotFound, .Detail = RejectionDetail::InstanceNotFound,
                .Message = Trinity::StringFormat("{}: map {} has no running instance {}", field, spawn.MapId, spawn.InstanceId) };

        return Refusal{ .Code = RejectionCode::Conflict, .Detail = RejectionDetail::GridNotLoaded,
            .Message = Trinity::StringFormat("{}: map {} is not loaded", field, spawn.MapId) };
    }

    if (Optional<Refusal> refusal = CheckGridLoaded(field, *map, pos))
        return std::move(*refusal);

    if (kind == SpawnKind::Creature)
    {
        Milliseconds const duration = spawn.DespawnAfterSeconds ? Milliseconds(Seconds(spawn.DespawnAfterSeconds)) : Milliseconds(TemporaryCorpseDespawn);
        TempSummon* summon = map->SummonCreature(spawn.Entry, pos, nullptr, duration);
        if (!summon)
            return Refusal{ .Code = RejectionCode::Internal, .Message = Trinity::StringFormat("{}: creature {} could not be spawned", field, spawn.Entry) };

        summon->SetTempSummonType(spawn.DespawnAfterSeconds ? TEMPSUMMON_TIMED_DESPAWN : TEMPSUMMON_CORPSE_TIMED_DESPAWN);
        if (spawn.PhaseId)
            PhasingHandler::AddPhase(summon, spawn.PhaseId, true);

        return DescribeTemporary(SpawnKind::Creature, static_cast<Creature const&>(*summon));
    }

    GameObject* go = CreateTemporaryGameObject(spawn.Entry, *map, pos, spawn.PhaseId, Seconds(spawn.DespawnAfterSeconds));
    if (!go)
        return Refusal{ .Code = RejectionCode::Internal, .Message = Trinity::StringFormat("{}: game object {} could not be spawned", field, spawn.Entry) };

    return DescribeTemporary(SpawnKind::GameObject, *go);
}

Map* HostMap(uint32 mapId)
{
    Map* host = nullptr;
    sMapMgr->DoForAllMapsWithMapId(mapId, [&host](Map* map)
    {
        if (!host)
            host = map;
    });

    return host ? host : sMapMgr->PrewarmContinentMap(mapId);
}

Optional<uint64> SaveNewSpawn(SpawnKind kind, Map* host, SpawnRequest const& spawn, Position const& pos)
{
    if (kind == SpawnKind::Creature)
    {
        Creature* creature = Creature::CreateCreature(spawn.Entry, host, pos, InitialPhaseShift());
        if (!creature)
            return {};

        creature->SetDBPhase(int32(spawn.PhaseId));
        creature->SaveToDB(spawn.MapId, { DIFFICULTY_NONE });
        uint64 const spawnId = creature->GetSpawnId();
        creature->CleanupsBeforeDelete();
        delete creature;
        sObjectMgr->AddCreatureToGrid(sObjectMgr->GetCreatureData(spawnId));
        return spawnId;
    }

    GameObject* go = GameObject::CreateGameObject(spawn.Entry, host, pos, QuaternionData::fromOrientation(pos.GetOrientation()), InitialPhaseShift(), 255,
        GO_STATE_READY);
    if (!go)
        return {};

    go->SetDBPhase(int32(spawn.PhaseId));
    go->SaveToDB(spawn.MapId, { DIFFICULTY_NONE });
    uint64 const spawnId = go->GetSpawnId();
    delete go;
    sObjectMgr->AddGameobjectToGrid(sObjectMgr->GetGameObjectData(spawnId));
    return spawnId;
}

WorldObject* LoadSpawn(SpawnKind kind, uint64 spawnId, Map* map)
{
    if (kind == SpawnKind::Creature)
        return Creature::CreateCreatureFromDB(spawnId, map, true, true);

    return GameObject::CreateGameObjectFromDB(spawnId, map, true);
}

SpawnOutcome SpawnPersistent(std::string_view field, SpawnKind kind, SpawnRequest const& spawn, Position const& pos)
{
    Map* host = HostMap(spawn.MapId);
    if (!host)
        return Refusal{ .Code = RejectionCode::Conflict, .Detail = RejectionDetail::GridNotLoaded,
            .Message = Trinity::StringFormat("{}: map {} is not loaded", field, spawn.MapId) };

    Optional<uint64> spawnId = SaveNewSpawn(kind, host, spawn, pos);
    if (!spawnId)
        return Refusal{ .Code = RejectionCode::Internal,
            .Message = Trinity::StringFormat("{}: {} {} could not be spawned", field, KindName(kind), spawn.Entry) };

    Map* answerMap = nullptr;
    WorldObject const* live = nullptr;
    sMapMgr->DoForAllMapsWithMapId(spawn.MapId, [&](Map* map)
    {
        WorldObject const* loaded = map->IsGridLoaded(pos) ? LoadSpawn(kind, *spawnId, map) : nullptr;
        if (!answerMap)
        {
            answerMap = map;
            live = loaded;
        }
    });

    return DescribePersistent(kind, *FindSpawnData(kind, *spawnId), answerMap, live);
}

uint32 CountLiveCopies(SpawnKind kind, uint32 mapId, uint64 spawnId)
{
    uint32 copies = 0;
    sMapMgr->DoForAllMapsWithMapId(mapId, [&](Map* map)
    {
        copies += uint32(kind == SpawnKind::Creature ? map->GetCreatureBySpawnIdStore().count(spawnId) : map->GetGameObjectBySpawnIdStore().count(spawnId));
    });
    return copies;
}

uint32 RemoveLiveCopies(SpawnKind kind, Map& map, uint64 spawnId)
{
    std::vector<WorldObject*> copies;
    if (kind == SpawnKind::Creature)
    {
        for (auto const& [id, creature] : Trinity::Containers::MapEqualRange(map.GetCreatureBySpawnIdStore(), spawnId))
            copies.push_back(creature);
    }
    else
    {
        for (auto const& [id, go] : Trinity::Containers::MapEqualRange(map.GetGameObjectBySpawnIdStore(), spawnId))
            copies.push_back(go);
    }

    for (WorldObject* copy : copies)
        map.AddObjectToRemoveList(copy);

    return uint32(copies.size());
}

bool IsSpawnedByItself(SpawnData const& data, Map const& map)
{
    if (sPoolMgr->IsPartOfAPool(data.type, data.spawnId))
        return false;

    return !data.spawnGroupData || map.IsSpawnGroupActive(data.spawnGroupData->groupId);
}

void UpdateSpawnPosition(SpawnKind kind, SpawnData const& data, Position const& pos)
{
    if (kind == SpawnKind::Creature)
    {
        CreatureData* creatureData = const_cast<CreatureData*>(sObjectMgr->GetCreatureData(data.spawnId));
        sObjectMgr->RemoveCreatureFromGrid(creatureData);
        creatureData->spawnPoint.Relocate(pos);
        sObjectMgr->AddCreatureToGrid(creatureData);

        WorldDatabasePreparedStatement* stmt = WorldDatabase.GetPreparedStatement(WORLD_UPD_CREATURE_POSITION);
        stmt->setFloat(0, pos.GetPositionX());
        stmt->setFloat(1, pos.GetPositionY());
        stmt->setFloat(2, pos.GetPositionZ());
        stmt->setFloat(3, pos.GetOrientation());
        stmt->setUInt64(4, data.spawnId);
        WorldDatabase.Execute(stmt);
        return;
    }

    GameObjectData* goData = const_cast<GameObjectData*>(sObjectMgr->GetGameObjectData(data.spawnId));
    sObjectMgr->RemoveGameobjectFromGrid(goData);
    goData->spawnPoint.Relocate(pos);
    goData->rotation = QuaternionData::fromOrientation(pos.GetOrientation());
    sObjectMgr->AddGameobjectToGrid(goData);

    WorldDatabasePreparedStatement* stmt = WorldDatabase.GetPreparedStatement(WORLD_UPD_GAMEOBJECT_POSITION);
    stmt->setFloat(0, pos.GetPositionX());
    stmt->setFloat(1, pos.GetPositionY());
    stmt->setFloat(2, pos.GetPositionZ());
    stmt->setFloat(3, pos.GetOrientation());
    stmt->setFloat(4, goData->rotation.x);
    stmt->setFloat(5, goData->rotation.y);
    stmt->setFloat(6, goData->rotation.z);
    stmt->setFloat(7, goData->rotation.w);
    stmt->setUInt64(8, data.spawnId);
    WorldDatabase.Execute(stmt);
}

SpawnOutcome MovePersistent(std::string_view field, SpawnRef const& ref, Position const& pos)
{
    SpawnData const* data = FindSpawnData(ref.Kind, ref.SpawnId);
    if (Optional<Refusal> refusal = CheckPersistentRef(field, ref, data))
        return std::move(*refusal);

    if (!MapManager::IsValidMapCoord(data->mapId, pos))
        return Refusal{ .Detail = RejectionDetail::InvalidDestination,
            .Message = Trinity::StringFormat("{}: {} is not a valid position on map {}", field, DescribePosition(pos), data->mapId) };

    UpdateSpawnPosition(ref.Kind, *data, pos);

    Map* answerMap = nullptr;
    WorldObject const* live = nullptr;
    sMapMgr->DoForAllMapsWithMapId(data->mapId, [&](Map* map)
    {
        uint32 const removed = RemoveLiveCopies(ref.Kind, *map, ref.SpawnId);
        WorldObject const* loaded = nullptr;
        if (map->IsGridLoaded(pos) && (removed || IsSpawnedByItself(*data, *map)))
        {
            map->RemoveRespawnTime(SpawnTypeOf(ref.Kind), ref.SpawnId);
            loaded = LoadSpawn(ref.Kind, ref.SpawnId, map);
        }
        if (!answerMap)
        {
            answerMap = map;
            live = loaded;
        }
    });

    return DescribePersistent(ref.Kind, *data, answerMap, live);
}

SpawnOutcome MoveTemporary(std::string_view field, SpawnRef const& ref, Position const& pos)
{
    if (!MapManager::IsValidMapCoord(ref.MapId, pos))
        return Refusal{ .Detail = RejectionDetail::InvalidDestination,
            .Message = Trinity::StringFormat("{}: {} is not a valid position on map {}", field, DescribePosition(pos), ref.MapId) };

    Map* map = nullptr;
    if (Optional<Refusal> refusal = FindTemporaryMap(field, ref, map))
        return std::move(*refusal);

    if (ref.Kind == SpawnKind::Creature)
    {
        Creature* creature = nullptr;
        if (Optional<Refusal> refusal = FindTemporary(field, ref, *map, creature))
            return std::move(*refusal);
        if (Optional<Refusal> refusal = CheckGridLoaded(field, *map, pos))
            return std::move(*refusal);

        creature->NearTeleportTo(pos);
        creature->SetHomePosition(pos);
        return DescribeTemporary(SpawnKind::Creature, *creature);
    }

    GameObject* go = nullptr;
    if (Optional<Refusal> refusal = FindTemporary(field, ref, *map, go))
        return std::move(*refusal);
    if (Optional<Refusal> refusal = CheckGridLoaded(field, *map, pos))
        return std::move(*refusal);

    uint32 const entry = go->GetEntry();
    uint32 const phaseId = PhaseOf(*go);
    Milliseconds const despawnAfter = go->GetDespawnDelay();
    go->Delete();

    GameObject* moved = CreateTemporaryGameObject(entry, *map, pos, phaseId, despawnAfter);
    if (!moved)
        return Refusal{ .Code = RejectionCode::Internal,
            .Message = Trinity::StringFormat("{}: game object {} could not be spawned at the new position", field, entry) };

    return DescribeTemporary(SpawnKind::GameObject, *moved);
}

struct TemporaryCollector
{
    std::vector<Creature*> Creatures;
    std::vector<GameObject*> GameObjects;

    void Visit(CreatureMapType& creatures)
    {
        for (CreatureMapType::iterator itr = creatures.begin(); itr != creatures.end(); ++itr)
            Creatures.push_back(itr->GetSource());
    }

    void Visit(GameObjectMapType& gameObjects)
    {
        for (GameObjectMapType::iterator itr = gameObjects.begin(); itr != gameObjects.end(); ++itr)
            GameObjects.push_back(itr->GetSource());
    }

    template <class T>
    void Visit(GridRefManager<T>&) { }
};

float DistanceOf(SpawnInfo const& info, Position const& center)
{
    float const dx = info.PositionX - center.GetPositionX();
    float const dy = info.PositionY - center.GetPositionY();
    float const dz = info.PositionZ - center.GetPositionZ();
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

void ListPersistent(ListSpawnsNearRequest const& list, Map* map, Position const& center, std::vector<SpawnInfo>& found)
{
    GridObjectGuidsMap const* grids = sObjectMgr->GetMapObjectGuids(list.MapId, map ? map->GetDifficultyID() : DIFFICULTY_NONE);
    if (!grids)
        return;

    float minX = list.PositionX - list.Radius;
    float maxX = list.PositionX + list.Radius;
    float minY = list.PositionY - list.Radius;
    float maxY = list.PositionY + list.Radius;
    Trinity::NormalizeMapCoord(minX);
    Trinity::NormalizeMapCoord(maxX);
    Trinity::NormalizeMapCoord(minY);
    Trinity::NormalizeMapCoord(maxY);
    GridCoord const low = Trinity::ComputeGridCoord(minX, minY);
    GridCoord const high = Trinity::ComputeGridCoord(maxX, maxY);

    auto consider = [&](SpawnKind kind, uint64 spawnId)
    {
        SpawnData const* data = FindSpawnData(kind, spawnId);
        if (!data || (list.Entry && data->id != list.Entry))
            return;

        SpawnInfo info = DescribePersistent(kind, *data, map);
        info.Distance = DistanceOf(info, center);
        if (info.Distance <= list.Radius)
            found.push_back(std::move(info));
    };

    for (uint32 x = std::min(low.x_coord, high.x_coord); x <= std::max(low.x_coord, high.x_coord); ++x)
    {
        for (uint32 y = std::min(low.y_coord, high.y_coord); y <= std::max(low.y_coord, high.y_coord); ++y)
        {
            auto itr = grids->find(GridCoord(x, y).GetId());
            if (itr == grids->end())
                continue;

            if (list.Kind != SpawnKind::GameObject)
                for (uint64 spawnId : itr->second.creatures)
                    consider(SpawnKind::Creature, spawnId);

            if (list.Kind != SpawnKind::Creature)
                for (uint64 spawnId : itr->second.gameobjects)
                    consider(SpawnKind::GameObject, spawnId);
        }
    }
}

void DescribeServerValue(SpawnData const& data, GetLiveObjectResponse& response)
{
    response.RespawnDelaySeconds = uint32(std::abs(data.spawntimesecs));
    response.LoadedPositionX = data.spawnPoint.GetPositionX();
    response.LoadedPositionY = data.spawnPoint.GetPositionY();
    response.LoadedPositionZ = data.spawnPoint.GetPositionZ();
    response.LoadedOrientation = data.spawnPoint.GetOrientation();
    response.LoadedPhaseId = data.phaseId;
}

void DescribeLiveObject(WorldObject const& object, GetLiveObjectResponse& response)
{
    for (PhaseShift::PhaseRef const& phase : object.GetPhaseShift().GetPhases())
        response.PhaseIds.push_back(phase.Id);

    if (Creature const* creature = object.ToCreature())
    {
        response.Health = creature->GetHealth();
        response.MaxHealth = creature->GetMaxHealth();
        response.AiName = creature->GetAIName();
        response.ScriptName = creature->GetScriptName();
        return;
    }

    if (GameObject const* go = object.ToGameObject())
    {
        response.GameObjectState = uint32(go->GetGoState());
        response.LootState = uint32(go->getLootState());
        response.AiName = go->GetAIName();
        response.ScriptName = sObjectMgr->GetScriptName(go->GetScriptId());
    }
}

uint64 SpawnIdOf(WorldObject const& object)
{
    if (Creature const* creature = object.ToCreature())
        return creature->GetSpawnId();
    if (GameObject const* go = object.ToGameObject())
        return go->GetSpawnId();
    return 0;
}

uint32 RespawnDelayOf(WorldObject const& object)
{
    if (Creature const* creature = object.ToCreature())
        return creature->GetRespawnDelay();
    if (GameObject const* go = object.ToGameObject())
        return go->GetRespawnDelay();
    return 0;
}

template <typename Object>
void ListTemporary(ListSpawnsNearRequest const& list, SpawnKind kind, std::vector<Object*> const& objects, Position const& center,
    std::vector<SpawnInfo>& found)
{
    for (Object const* object : objects)
    {
        if (!object->IsInWorld() || WhyNotManageable(*object) || (list.Entry && object->GetEntry() != list.Entry))
            continue;

        SpawnInfo info = DescribeTemporary(kind, *object);
        info.Distance = DistanceOf(info, center);
        if (info.Distance <= list.Radius)
            found.push_back(std::move(info));
    }
}
}

AdminResponse HandleSpawn(AdminRequest const& request)
{
    SpawnRequest const& spawn = request.Spawn;
    SpawnKind const kind = request.Op == Operation::SpawnCreature ? SpawnKind::Creature : SpawnKind::GameObject;
    std::string_view const field = OperationName(request.Op);
    Position const pos(spawn.PositionX, spawn.PositionY, spawn.PositionZ, spawn.Orientation);

    Optional<Refusal> refusal = CheckDestination(field, spawn.MapId, pos);
    if (!refusal)
        refusal = CheckPhase(field, spawn.PhaseId);
    if (!refusal)
        refusal = CheckEntry(field, kind, spawn.Entry);
    if (!refusal && spawn.Persistent && !IsBaseMap(spawn.MapId))
        refusal = Refusal{ .Detail = RejectionDetail::MapNotPersistent,
            .Message = Trinity::StringFormat("{}: map {} is not a base map, persistent spawns are only possible on continents", field, spawn.MapId) };
    if (refusal)
        return Refuse(request, std::move(*refusal));

    SpawnOutcome outcome = spawn.Persistent ? SpawnPersistent(field, kind, spawn, pos) : SpawnTemporary(field, kind, spawn, pos);
    if (Refusal* refused = std::get_if<Refusal>(&outcome))
        return Refuse(request, std::move(*refused));

    SpawnInfo& info = std::get<SpawnInfo>(outcome);
    TC_LOG_INFO("server.admin", "Request {}: operator account {} spawns {} {} {} on map {} instance {} at {} phase {} as {}, reason: {}",
        request.Context.RequestId, request.Context.OperatorAccountId, spawn.Persistent ? "persistent" : "temporary", KindName(kind), spawn.Entry,
        spawn.MapId, spawn.InstanceId, DescribePosition(pos), spawn.PhaseId,
        info.Persistent ? Trinity::StringFormat("spawn id {}", info.SpawnId) : info.Guid, spawn.Reason);

    return { .RequestId = request.Context.RequestId, .Result = SpawnResult{ .Op = request.Op, .Spawn = std::move(info) } };
}

AdminResponse HandleDeleteSpawn(AdminRequest const& request)
{
    DeleteSpawnRequest const& deletion = request.DeleteSpawn;
    SpawnRef const& ref = deletion.Spawn;
    std::string_view const field = OperationName(request.Op);

    DeleteSpawnResponse response;
    if (ref.IsPersistent())
    {
        SpawnData const* data = FindSpawnData(ref.Kind, ref.SpawnId);
        if (Optional<Refusal> refusal = CheckPersistentRef(field, ref, data))
            return Refuse(request, std::move(*refusal));

        if (sPoolMgr->IsPartOfAPool(SpawnTypeOf(ref.Kind), ref.SpawnId))
            return Refuse(request, { .Code = RejectionCode::Conflict, .Detail = RejectionDetail::SpawnNotManageable,
                .Message = Trinity::StringFormat("{}: {} spawn {} belongs to a pool", field, KindName(ref.Kind), ref.SpawnId) });

        response.Spawn = DescribePersistent(ref.Kind, *data, sMapMgr->FindMap(data->mapId, 0));
        response.ObjectsRemoved = CountLiveCopies(ref.Kind, data->mapId, ref.SpawnId);

        bool const deleted = ref.Kind == SpawnKind::Creature ? Creature::DeleteFromDB(ref.SpawnId) : GameObject::DeleteFromDB(ref.SpawnId);
        if (!deleted)
            return Reject(request.Context.RequestId, RejectionCode::Internal,
                Trinity::StringFormat("{}: {} spawn {} could not be deleted", field, KindName(ref.Kind), ref.SpawnId));

        TC_LOG_INFO("server.admin", "Request {}: operator account {} deletes {} spawn {} (entry {}) on map {}, {} live objects removed, reason: {}",
            request.Context.RequestId, request.Context.OperatorAccountId, KindName(ref.Kind), ref.SpawnId, response.Spawn.Entry,
            response.Spawn.MapId, response.ObjectsRemoved, deletion.Reason);
    }
    else
    {
        Map* map = nullptr;
        if (Optional<Refusal> refusal = FindTemporaryMap(field, ref, map))
            return Refuse(request, std::move(*refusal));

        if (ref.Kind == SpawnKind::Creature)
        {
            Creature* creature = nullptr;
            if (Optional<Refusal> refusal = FindTemporary(field, ref, *map, creature))
                return Refuse(request, std::move(*refusal));

            response.Spawn = DescribeTemporary(SpawnKind::Creature, *creature);
            if (TempSummon* summon = creature->ToTempSummon())
                summon->UnSummon();
            else
                creature->AddObjectToRemoveList();
        }
        else
        {
            GameObject* go = nullptr;
            if (Optional<Refusal> refusal = FindTemporary(field, ref, *map, go))
                return Refuse(request, std::move(*refusal));

            response.Spawn = DescribeTemporary(SpawnKind::GameObject, *go);
            go->Delete();
        }
        response.ObjectsRemoved = 1;

        TC_LOG_INFO("server.admin", "Request {}: operator account {} deletes temporary {} {} (entry {}) on map {} instance {}, reason: {}",
            request.Context.RequestId, request.Context.OperatorAccountId, KindName(ref.Kind), response.Spawn.Guid, response.Spawn.Entry,
            ref.MapId, ref.InstanceId, deletion.Reason);
    }

    return { .RequestId = request.Context.RequestId, .Result = std::move(response) };
}

AdminResponse HandleMoveSpawn(AdminRequest const& request)
{
    MoveSpawnRequest const& move = request.MoveSpawn;
    SpawnRef const& ref = move.Spawn;
    std::string_view const field = OperationName(request.Op);
    Position const pos(move.PositionX, move.PositionY, move.PositionZ, move.Orientation);

    SpawnOutcome outcome = ref.IsPersistent() ? MovePersistent(field, ref, pos) : MoveTemporary(field, ref, pos);
    if (Refusal* refused = std::get_if<Refusal>(&outcome))
        return Refuse(request, std::move(*refused));

    SpawnInfo& info = std::get<SpawnInfo>(outcome);
    TC_LOG_INFO("server.admin", "Request {}: operator account {} moves {} {} (entry {}) on map {} to {}, reason: {}",
        request.Context.RequestId, request.Context.OperatorAccountId, KindName(ref.Kind),
        ref.IsPersistent() ? Trinity::StringFormat("spawn {}", ref.SpawnId) : Trinity::StringFormat("{} now {}", ref.Guid.ToString(), info.Guid),
        info.Entry, info.MapId, DescribePosition(pos), move.Reason);

    return { .RequestId = request.Context.RequestId, .Result = SpawnResult{ .Op = request.Op, .Spawn = std::move(info) } };
}

AdminResponse HandleListSpawnsNear(AdminRequest const& request)
{
    ListSpawnsNearRequest const& list = request.ListSpawnsNear;
    std::string_view const field = OperationName(request.Op);
    Position const center(list.PositionX, list.PositionY, list.PositionZ);

    if (!sMapStore.LookupEntry(list.MapId))
        return Reject(request.Context.RequestId, RejectionCode::InvalidRequest, RejectionDetail::InvalidDestination,
            Trinity::StringFormat("{}: map {} does not exist", field, list.MapId));

    if (!Trinity::IsValidMapCoord(list.PositionX, list.PositionY, list.PositionZ))
        return Reject(request.Context.RequestId, RejectionCode::InvalidRequest, RejectionDetail::InvalidDestination,
            Trinity::StringFormat("{}: {} is not a valid position", field, DescribePosition(center)));

    Map* map = sMapMgr->FindMap(list.MapId, list.InstanceId);
    if (!map && list.InstanceId)
        return Reject(request.Context.RequestId, RejectionCode::NotFound, RejectionDetail::InstanceNotFound,
            Trinity::StringFormat("{}: map {} has no running instance {}", field, list.MapId, list.InstanceId));

    std::vector<SpawnInfo> found;
    ListPersistent(list, map, center, found);

    if (map)
    {
        TemporaryCollector collector;
        Cell::VisitAllObjects(list.PositionX, list.PositionY, map, collector, list.Radius);
        if (list.Kind != SpawnKind::GameObject)
            ListTemporary(list, SpawnKind::Creature, collector.Creatures, center, found);
        if (list.Kind != SpawnKind::Creature)
            ListTemporary(list, SpawnKind::GameObject, collector.GameObjects, center, found);
    }

    std::stable_sort(found.begin(), found.end(), [](SpawnInfo const& left, SpawnInfo const& right) { return left.Distance < right.Distance; });

    ListSpawnsNearResponse response;
    response.TotalFound = uint32(found.size());
    response.Truncated = found.size() > list.Limit;
    if (response.Truncated)
        found.resize(list.Limit);
    response.Spawns = std::move(found);
    return { .RequestId = request.Context.RequestId, .Result = std::move(response) };
}

AdminResponse HandleGetLiveObject(AdminRequest const& request)
{
    SpawnRef const& ref = request.GetLiveObject.Spawn;
    std::string_view const field = OperationName(request.Op);

    GetLiveObjectResponse response;
    if (ref.IsPersistent())
    {
        SpawnData const* data = FindSpawnData(ref.Kind, ref.SpawnId);
        if (!data)
            return Reject(request.Context.RequestId, RejectionCode::NotFound, RejectionDetail::SpawnNotFound,
                Trinity::StringFormat("{}.spawn.spawnId {} is not a {} spawn", field, ref.SpawnId, KindName(ref.Kind)));

        Map const* map = sMapMgr->FindMap(data->mapId, ref.InstanceId);
        if (!map && ref.InstanceId)
            return Reject(request.Context.RequestId, RejectionCode::NotFound, RejectionDetail::InstanceNotFound,
                Trinity::StringFormat("{}: map {} has no running instance {}", field, data->mapId, ref.InstanceId));

        WorldObject const* live = LiveCopy(ref.Kind, map, ref.SpawnId);
        if (!map)
            sMapMgr->DoForAllMapsWithMapId(data->mapId, [&](Map* instance)
            {
                if (live)
                    return;
                if (WorldObject const* copy = LiveCopy(ref.Kind, instance, ref.SpawnId))
                {
                    map = instance;
                    live = copy;
                }
            });
        response.Spawn = DescribePersistent(ref.Kind, *data, map, live);
        DescribeServerValue(*data, response);
        if (live)
            DescribeLiveObject(*live, response);
        return { .RequestId = request.Context.RequestId, .Result = std::move(response) };
    }

    Map* map = nullptr;
    if (Optional<Refusal> refusal = FindTemporaryMap(field, ref, map))
        return Refuse(request, std::move(*refusal));

    WorldObject const* object = ref.Kind == SpawnKind::Creature ? static_cast<WorldObject const*>(map->GetCreature(ref.Guid)) : map->GetGameObject(ref.Guid);
    if (!object || !object->IsInWorld())
        return Reject(request.Context.RequestId, RejectionCode::NotFound, RejectionDetail::SpawnNotFound,
            Trinity::StringFormat("{}.spawn.guid {} is not on map {} instance {}", field, ref.Guid.ToString(), ref.MapId, ref.InstanceId));

    if (SpawnData const* data = FindSpawnData(ref.Kind, SpawnIdOf(*object)); data && SpawnIdOf(*object))
    {
        response.Spawn = DescribePersistent(ref.Kind, *data, map, object);
        DescribeServerValue(*data, response);
    }
    else
    {
        response.Spawn = ref.Kind == SpawnKind::Creature ? DescribeTemporary(ref.Kind, *object->ToCreature())
            : DescribeTemporary(ref.Kind, *object->ToGameObject());
        response.RespawnDelaySeconds = RespawnDelayOf(*object);
    }
    DescribeLiveObject(*object, response);
    return { .RequestId = request.Context.RequestId, .Result = std::move(response) };
}

std::variant<LiveCreature, AdminResponse> FindLiveCreature(AdminRequest const& request, std::string_view field, SpawnRef const& ref)
{
    if (ref.IsPersistent())
    {
        CreatureData const* data = sObjectMgr->GetCreatureData(ref.SpawnId);
        if (!data)
            return Reject(request.Context.RequestId, RejectionCode::NotFound, RejectionDetail::SpawnNotFound,
                Trinity::StringFormat("{}.spawnId {} is not a creature spawn", field, ref.SpawnId));

        Map* map = sMapMgr->FindMap(data->mapId, ref.InstanceId);
        if (!map && ref.InstanceId)
            return Reject(request.Context.RequestId, RejectionCode::NotFound, RejectionDetail::InstanceNotFound,
                Trinity::StringFormat("{}: map {} has no running instance {}", field, data->mapId, ref.InstanceId));

        Creature* live = map ? map->GetCreatureBySpawnId(ref.SpawnId) : nullptr;
        if (!map)
            sMapMgr->DoForAllMapsWithMapId(data->mapId, [&](Map* instance)
            {
                if (live)
                    return;
                if (Creature* copy = instance->GetCreatureBySpawnId(ref.SpawnId))
                {
                    map = instance;
                    live = copy;
                }
            });

        return LiveCreature{ .Live = live, .Entry = data->id, .MapId = data->mapId, .InstanceId = map ? map->GetInstanceId() : ref.InstanceId };
    }

    Map* map = sMapMgr->FindMap(ref.MapId, ref.InstanceId);
    if (!map && ref.InstanceId)
        return Reject(request.Context.RequestId, RejectionCode::NotFound, RejectionDetail::InstanceNotFound,
            Trinity::StringFormat("{}: map {} has no running instance {}", field, ref.MapId, ref.InstanceId));

    Creature* creature = map ? map->GetCreature(ref.Guid) : nullptr;
    if (!creature || !creature->IsInWorld())
        return Reject(request.Context.RequestId, RejectionCode::NotFound, RejectionDetail::SpawnNotFound,
            Trinity::StringFormat("{}.guid {} is not on map {} instance {}", field, ref.Guid.ToString(), ref.MapId, ref.InstanceId));

    return LiveCreature{ .Live = creature, .Entry = creature->GetEntry(), .MapId = creature->GetMapId(), .InstanceId = creature->GetInstanceId() };
}
}
