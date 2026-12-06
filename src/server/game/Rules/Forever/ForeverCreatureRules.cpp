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

#include "ForeverCreatureRules.h"
#include "Creature.h"
#include "Map.h"
#include "World.h"
#include <algorithm>

namespace Trinity::Rules
{
    // Classic 1.60 (WoW Forever, Blizzard notes of 2 November 2026): starting zones respawn fastest, and respawns slow down as the
    // zones go up in level. No numbers were given, so the creature's level picks a percent of its normal respawn time
    // (Classic.Respawn.Level1to10Pct and the next ones; 100 = unchanged). Only open world spawns: dungeons, raids, battlegrounds,
    // summons, bosses and rares keep their own timers. Never shorter than 30 seconds.
    uint32 ForeverCreatureRules::RespawnDelay(Creature const& creature) const
    {
        uint32 const delay = creature.GetRespawnDelay();
        if (!delay || !creature.GetSpawnId() || creature.IsSummon() || creature.IsPet() || creature.IsDungeonBoss() || creature.isWorldBoss())
            return delay;

        Map const* map = creature.FindMap();
        if (!map || map->Instanceable())
            return delay;

        if (creature.HasClassification(CreatureClassifications::Rare) || creature.HasClassification(CreatureClassifications::RareElite))
            return delay;

        uint8 const level = creature.GetLevel();
        uint32 pct;
        if (level <= 10)
            pct = sWorld->getIntConfig(CONFIG_CLASSIC_RESPAWN_LEVEL_1_10_PCT);
        else if (level <= 20)
            pct = sWorld->getIntConfig(CONFIG_CLASSIC_RESPAWN_LEVEL_11_20_PCT);
        else if (level <= 30)
            pct = sWorld->getIntConfig(CONFIG_CLASSIC_RESPAWN_LEVEL_21_30_PCT);
        else
            pct = sWorld->getIntConfig(CONFIG_CLASSIC_RESPAWN_LEVEL_31_60_PCT);

        if (pct == 100)
            return delay;

        uint32 const scaled = uint32((uint64(delay) * pct + 50) / 100);
        return std::max(scaled, std::min(delay, 30u));
    }

    // Classic 1.60: the client refuses spells on PvP-flagged units while the player is not flagged, so monster factions
    // (e.g. Defias, 17) that carry FACTION_TEMPLATE_FLAG_PVP could only be meleed; like vanilla, only Alliance / Horde
    // aligned NPCs (guards) are PvP flagged
    bool ForeverCreatureRules::OnlyFactionAlignedCreaturesArePvP() const
    {
        return true;
    }

    // Classic 1.60: vanilla talents start at level 10 (retail: 15)
    uint8 ForeverCreatureRules::TalentResetMinLevel() const
    {
        return 10;
    }

    // Classic 1.60 (vanilla): the client's ExpectedStat CreatureAutoAttackDps is the whole average damage per second (x 2 s =
    // VMaNGOS melee_damage at every level); hits vary by 14% around it (VMaNGOS damage_variance). Retail: dps to 1.5 x dps,
    // plus attack power on top.
    void ForeverCreatureRules::BaseWeaponDamage(float baseDamage, float& minDamage, float& maxDamage) const
    {
        minDamage = baseDamage * 0.86f;
        maxDamage = baseDamage * 1.14f;
    }

    // Classic 1.60 (vanilla): the base damage already holds the creature's own attack power; only attack power changes from
    // auras (Battle Shout, Demoralizing Shout...) count, at the vanilla 14 attack power per 1 damage per second
    float ForeverCreatureRules::AttackPowerDamage(float attackPower, float baseAttackPower) const
    {
        return (attackPower - baseAttackPower) / 14.0f;
    }

    // Classic 1.60 (vanilla): a player's totem has the player's level (cMaNGOS / VMaNGOS EffectSummonTotem: the totem's level is the
    // caster's). A totem template whose content tuning holds it to a low level made a level 1 totem, and a creature's aggro radius
    // grows a yard for every level its target is below it (Creature::GetAttackDistance, up to 45 yd): mobs ran at a shaman's
    // Stoneskin Totem from across the camp (Discord 2026-11-16, "totems with a huge aggro range").
    bool ForeverCreatureRules::PlayerTotemsTakePlayerLevel() const
    {
        return true;
    }

    bool ForeverCreatureRules::AIScriptFixes() const
    {
        return true;
    }

    // Classic 1.60: a creature respawns once its corpse is gone
    bool ForeverCreatureRules::RespawnWaitsForCorpse() const
    {
        return true;
    }

    // Classic 1.60: a fleeing unit runs away from its attacker, not in a direction that depends on its facing
    bool ForeverCreatureRules::FleeStepsInWorldAngle() const
    {
        return true;
    }

    // Classic 1.60 (vanilla): pets get no share of their owner's stamina, intellect, resistances or armor (that came with The Burning
    // Crusade), hunter pets nothing from their owner's attack power, demons nothing from their warlock's fire or shadow damage
    bool ForeverCreatureRules::PetsScaleWithOwner() const
    {
        return false;
    }

    // Classic 1.60: vanilla 14 attack power per 1 damage per second
    float ForeverCreatureRules::PetAttackPowerPerDps() const
    {
        return 14.0f;
    }

    // Classic 1.60: a hunter pet swings at 2.0 sec and keeps the speed it had in the wild through its Faster / Slower Attack passive
    // (ClassicPetAttackSpeed.h); other pets keep their creature's attack speed
    bool ForeverCreatureRules::PetsKeepCreatureAttackSpeed() const
    {
        return true;
    }

    // Classic 1.60: vanilla hunter pet happiness, loyalty and training points (VMaNGOS Pet)
    bool ForeverCreatureRules::HunterPetHappinessAndLoyalty() const
    {
        return true;
    }

    bool ForeverCreatureRules::PetsCatchUpWithOwner() const
    {
        return true;
    }

    bool ForeverCreatureRules::PetMoveToActsAsStay() const
    {
        return true;
    }

    bool ForeverCreatureRules::HunterPetFollowPosition() const
    {
        return true;
    }

    bool ForeverCreatureRules::HunterPetScaleOverWholeLevelRange() const
    {
        return true;
    }

    bool ForeverCreatureRules::LoadsNewestUnslottedPet() const
    {
        return true;
    }

    // Classic 1.60: a pet catching up with its owner does not resend its speed on every small change
    bool ForeverCreatureRules::PetCatchUpSpeedHysteresis() const
    {
        return true;
    }

    // WoW Forever: pets share their owner's gear through a hidden owner scaling aura (Classic.PetGearScaling)
    bool ForeverCreatureRules::PetsShareOwnerGear() const
    {
        return sWorld->getBoolConfig(CONFIG_CLASSIC_PET_GEAR_SCALING);
    }

    bool ForeverCreatureRules::SpawnDefensiveFlagSetsDefensive() const
    {
        return true;
    }

    bool ForeverCreatureRules::ResumesMovementOnInteractionClose() const
    {
        return true;
    }

    bool ForeverCreatureRules::PetsLoadWithFullFocus() const
    {
        return true;
    }

    bool ForeverCreatureRules::PetFormationFollow() const
    {
        return true;
    }
}
