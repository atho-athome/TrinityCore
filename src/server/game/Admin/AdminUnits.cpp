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

#include "AdminUnits.h"
#include "AdminSpawns.h"
#include "CharacterCache.h"
#include "Creature.h"
#include "DB2Stores.h"
#include "GameTime.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "SpellAuraDefines.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace Trinity::Admin
{
namespace
{
int64 RemainingMs(SpellHistory::TimePoint end, SpellHistory::TimePoint now)
{
    return std::max<int64>((end - now).count(), 0);
}
}

Optional<SpellCooldown> DescribeCooldown(SpellHistory::CooldownEntry const& entry, SpellHistory::TimePoint now)
{
    SpellCooldown cooldown{ .SpellId = entry.SpellId, .ItemId = entry.ItemId, .CategoryId = entry.CategoryId, .OnHold = entry.OnHold };
    if (entry.OnHold)
        return cooldown;

    cooldown.RemainingMs = RemainingMs(entry.CooldownEnd, now);
    cooldown.CategoryRemainingMs = RemainingMs(entry.CategoryEnd, now);
    if (!cooldown.RemainingMs && !cooldown.CategoryRemainingMs)
        return {};

    return cooldown;
}

Optional<SpellChargeCooldown> DescribeCharges(uint32 categoryId, SpellHistory::ChargeEntryCollection const& consumed, int32 maxCharges,
    SpellHistory::TimePoint now)
{
    if (consumed.empty())
        return {};

    int64 next = RemainingMs(consumed.front().RechargeEnd, now);
    if (!next)
        return {};

    return SpellChargeCooldown{ .CategoryId = categoryId, .ConsumedCharges = uint32(consumed.size()), .MaxCharges = uint32(std::max(maxCharges, 0)),
        .NextChargeMs = next };
}

void SortAuras(std::vector<ActiveAura>& auras)
{
    std::ranges::sort(auras, [](ActiveAura const& left, ActiveAura const& right)
    {
        return std::tie(left.SpellId, left.CasterGuid) < std::tie(right.SpellId, right.CasterGuid);
    });
}

uint32 ReportedAuraSlot(uint16 slot)
{
    return slot < MAX_AURAS ? slot : 255;
}

int32 ReportedAuraAmount(SpellEffectValue amount)
{
    SpellEffectValue rounded = std::round(amount);
    if (rounded >= SpellEffectValue(std::numeric_limits<int32>::max()))
        return std::numeric_limits<int32>::max();
    if (rounded <= SpellEffectValue(std::numeric_limits<int32>::min()))
        return std::numeric_limits<int32>::min();
    return int32(rounded);
}

namespace
{
struct ResolvedUnit
{
    Unit* Live = nullptr;
    LiveUnit Description;
};

std::string SpellNameOf(uint32 spellId)
{
    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
    if (!spellInfo || !spellInfo->SpellName)
        return {};

    return (*spellInfo->SpellName)[DEFAULT_LOCALE];
}

std::string CreatureNameOf(uint32 entry)
{
    CreatureTemplate const* creatureTemplate = sObjectMgr->GetCreatureTemplate(entry);
    return creatureTemplate ? creatureTemplate->Name : std::string();
}

std::variant<ResolvedUnit, AdminResponse> ResolveUnit(AdminRequest const& request, UnitRef const& ref)
{
    std::string const field = std::string(OperationName(request.Op)) + ".unit";
    if (ref.IsCharacter())
    {
        ObjectGuid guid = ObjectGuid::Create<HighGuid::Player>(ref.CharacterGuid);
        CharacterCacheEntry const* character = sCharacterCache->GetCharacterCacheByGuid(guid);
        if (!character || character->IsDeleted)
            return Reject(request.Context.RequestId, RejectionCode::NotFound, RejectionDetail::CharacterNotFound,
                Trinity::StringFormat("{}.characterGuid {} is not a character", field, ref.CharacterGuid));

        Player* player = ObjectAccessor::FindConnectedPlayer(guid);
        if (!player)
            return Reject(request.Context.RequestId, RejectionCode::NotFound, RejectionDetail::CharacterNotOnline,
                Trinity::StringFormat("{}.characterGuid {} is not online", field, ref.CharacterGuid));

        return ResolvedUnit{ .Live = player, .Description = { .Guid = player->GetGUID().ToString(), .Name = player->GetName(),
            .CharacterGuid = ref.CharacterGuid, .MapId = player->GetMapId(), .InstanceId = player->GetInstanceId(), .InWorld = player->IsInWorld() } };
    }

    std::variant<LiveCreature, AdminResponse> found = FindLiveCreature(request, field + ".creature", ref.Creature);
    if (AdminResponse* rejected = std::get_if<AdminResponse>(&found))
        return std::move(*rejected);

    LiveCreature const& creature = std::get<LiveCreature>(found);
    ResolvedUnit unit{ .Live = creature.Live, .Description = { .Name = CreatureNameOf(creature.Entry), .Entry = creature.Entry,
        .MapId = creature.MapId, .InstanceId = creature.InstanceId } };
    if (creature.Live)
    {
        unit.Description.Guid = creature.Live->GetGUID().ToString();
        unit.Description.InWorld = creature.Live->IsInWorld();
    }
    if (!unit.Description.InWorld)
        unit.Live = nullptr;
    return unit;
}

std::string CasterNameOf(Aura const& aura)
{
    if (Unit const* caster = aura.GetCaster())
        return caster->GetName();

    ObjectGuid casterGuid = aura.GetCasterGUID();
    std::string name;
    if (casterGuid.IsPlayer() && sCharacterCache->GetCharacterNameByGuid(casterGuid, name))
        return name;

    if (casterGuid.IsCreatureOrVehicle())
        return CreatureNameOf(casterGuid.GetEntry());

    return {};
}

ActiveAura DescribeAura(AuraApplication const& application)
{
    Aura const& aura = *application.GetBase();
    ActiveAura described{ .SpellId = aura.GetId(), .SpellName = SpellNameOf(aura.GetId()), .DurationMs = aura.GetDuration(),
        .MaxDurationMs = aura.GetMaxDuration(), .Stacks = aura.GetStackAmount(), .Charges = aura.GetCharges(), .Passive = aura.IsPassive(),
        .Positive = application.IsPositive(), .Slot = ReportedAuraSlot(application.GetSlot()) };

    if (!aura.GetCasterGUID().IsEmpty())
    {
        described.CasterGuid = aura.GetCasterGUID().ToString();
        described.CasterName = CasterNameOf(aura);
    }

    for (AuraEffect const* effect : aura.GetAuraEffects())
    {
        if (!effect)
            continue;

        described.Effects.push_back({ .EffectIndex = uint32(effect->GetEffIndex()), .AuraType = uint32(effect->GetAuraType()),
            .Amount = ReportedAuraAmount(effect->GetAmount()), .BaseAmount = ReportedAuraAmount(effect->GetBaseAmount()),
            .MiscValue = effect->GetMiscValue(), .PeriodicTimerMs = effect->IsPeriodic() ? uint32(std::max(effect->GetPeriod(), 0)) : 0,
            .TickNumber = effect->GetTickNumber() });
    }

    return described;
}
}

AdminResponse HandleGetAuras(AdminRequest const& request)
{
    std::variant<ResolvedUnit, AdminResponse> resolved = ResolveUnit(request, request.GetAuras.Unit);
    if (AdminResponse* rejected = std::get_if<AdminResponse>(&resolved))
        return std::move(*rejected);

    ResolvedUnit& unit = std::get<ResolvedUnit>(resolved);
    GetAurasResponse response{ .Unit = std::move(unit.Description) };
    if (unit.Live)
    {
        for (auto const& [spellId, application] : unit.Live->GetAppliedAuras())
            response.Auras.push_back(DescribeAura(*application));
        SortAuras(response.Auras);
    }

    return { .RequestId = request.Context.RequestId, .Result = std::move(response) };
}

AdminResponse HandleGetCooldowns(AdminRequest const& request)
{
    std::variant<ResolvedUnit, AdminResponse> resolved = ResolveUnit(request, request.GetCooldowns.Unit);
    if (AdminResponse* rejected = std::get_if<AdminResponse>(&resolved))
        return std::move(*rejected);

    ResolvedUnit& unit = std::get<ResolvedUnit>(resolved);
    GetCooldownsResponse response{ .Unit = std::move(unit.Description) };
    if (unit.Live)
    {
        SpellHistory const* history = unit.Live->GetSpellHistory();
        SpellHistory::TimePoint now = time_point_cast<SpellHistory::Duration>(GameTime::GetTime<SpellHistory::Clock>());
        for (auto const& [spellId, entry] : history->GetSpellCooldowns())
        {
            if (Optional<SpellCooldown> cooldown = DescribeCooldown(entry, now))
            {
                cooldown->SpellName = SpellNameOf(spellId);
                response.Cooldowns.push_back(std::move(*cooldown));
            }
        }

        for (auto const& [categoryId, consumed] : history->GetConsumedCharges())
            if (Optional<SpellChargeCooldown> charges = DescribeCharges(categoryId, consumed, history->GetMaxCharges(categoryId), now))
                response.Charges.push_back(*charges);

        std::ranges::sort(response.Cooldowns, {}, &SpellCooldown::SpellId);
        std::ranges::sort(response.Charges, {}, &SpellChargeCooldown::CategoryId);
    }

    return { .RequestId = request.Context.RequestId, .Result = std::move(response) };
}
}
