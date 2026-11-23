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

#include "RetailMeleeRules.h"
#include "Creature.h"
#include "DB2Structure.h"
#include "Item.h"
#include "Player.h"
#include "Random.h"
#include "Unit.h"
#include "Util.h"

namespace Trinity::Rules
{
    void RetailMeleeRules::WeaponDamage(Player const& player, Item const& item, float& minDamage, float& maxDamage) const
    {
        uint32 itemLevel = item.GetItemLevel(&player);
        item.GetTemplate()->GetDamage(itemLevel, minDamage, maxDamage);
    }

    int32 RetailMeleeRules::WeaponBasedAttackPower(Player const& player, Item const& item, bool apply) const
    {
        uint32 itemLevel = item.GetItemLevel(&player);
        return apply ? int32(item.GetTemplate()->GetDPS(itemLevel) * 6.0f) : 0;
    }

    float RetailMeleeRules::WeaponEnchantDamagePoints(SpellItemEnchantmentEntry const& enchantment, uint8 effectIndex) const
    {
        return enchantment.EffectScalingPoints[effectIndex];
    }

    uint32 RetailMeleeRules::RollWeaponDamage(float minDamage, float maxDamage) const
    {
        return urand(uint32(minDamage), uint32(maxDamage));
    }

    bool RetailMeleeRules::FormSwingTimeIsNormalizedSpeed() const
    {
        return false;
    }

    float RetailMeleeRules::AttackPowerPerDps() const
    {
        return 3.5f;
    }

    bool RetailMeleeRules::PetHappinessModifiesDamage() const
    {
        return false;
    }

    bool RetailMeleeRules::FlatDamageTakenReductionCappedAtHalf() const
    {
        return false;
    }

    int32 RetailMeleeRules::RoundMeleeDamage(float damage) const
    {
        return int32(std::max(damage, 0.0f));
    }

    bool RetailMeleeRules::GainsWeaponAndDefenseSkill() const
    {
        return false;
    }

    uint32 RetailMeleeRules::DefensiveStateDuration() const
    {
        return REACTIVE_TIMER_START;
    }

    bool RetailMeleeRules::ParryGivesHunterState(Unit const& /*victim*/) const
    {
        return false;
    }

    bool RetailMeleeRules::AuraKeepsDefensiveState() const
    {
        return false;
    }

    bool RetailMeleeRules::SwingsThroughExplosiveCast() const
    {
        return false;
    }

    bool RetailMeleeRules::PendingExtraAttacksBlockNew() const
    {
        return false;
    }

    float RetailMeleeRules::DazeChance(Unit const& attacker, Unit const& victim) const
    {
        // 20% base chance
        float chance = 20.0f;

        // there is a newbie protection, at level 10 just 7% base chance; assuming linear function
        if (victim.GetLevel() < 30)
            chance = 0.65f * victim.GetLevelForTarget(&attacker) + 0.5f;

        uint32 const victimDefense = victim.GetMaxSkillValueForLevel(&attacker);
        uint32 const attackerMeleeSkill = attacker.GetMaxSkillValueForLevel();

        chance *= attackerMeleeSkill / float(victimDefense) * 0.16f;

        // -probability is between 0% and 40%
        RoundToInterval(chance, 0.0f, 40.0f);
        return chance;
    }

    bool RetailMeleeRules::EnergizeThreatTakesModifiers(SpellInfo const* /*spellInfo*/) const
    {
        return false;
    }

    float RetailMeleeRules::StackingSpeedBonus(Unit const& unit, AuraType auraType) const
    {
        return float(unit.GetTotalAuraModifier(auraType));
    }

    int32 RetailMeleeRules::GhostSpeedBonusPct(Player const& /*player*/) const
    {
        return 0;
    }

    float RetailMeleeRules::CombineSpeedBonuses(float mainSpeedMod, float stackBonus, float nonStackBonus) const
    {
        float speed = 1.0f;
        AddPct(speed, mainSpeedMod + std::max(nonStackBonus, stackBonus));
        return speed;
    }

    void RetailMeleeRules::ApplyCreatureSpeedRate(Unit const& unit, UnitMoveType moveType, float& speed, float& baseSpeedRate) const
    {
        if (moveType == MOVE_RUN && unit.GetTypeId() == TYPEID_UNIT && !unit.GetOwnerGUID().IsPlayer() && !unit.IsHunterPet())
            baseSpeedRate = unit.ToCreature()->GetCreatureTemplate()->speed_run;

        speed *= baseSpeedRate;
    }

    bool RetailMeleeRules::SpeedLimitCapsBeforeSlows() const
    {
        return false;
    }
}
