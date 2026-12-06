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

#include "RetailCombatRules.h"
#include "Creature.h"
#include "CreatureData.h"
#include "DB2Stores.h"
#include "GameTables.h"
#include "Player.h"
#include "Unit.h"
#include "World.h"

namespace Trinity::Rules
{
namespace
{
// Calculates the normalized rage amount per weapon swing
uint32 CalcMeleeAttackRageGain(Unit const* attacker, WeaponAttackType attType)
{
    if (!attacker || (attType != BASE_ATTACK && attType != OFF_ATTACK))
        return 0;

    uint32 rage = uint32(attacker->GetBaseAttackTime(attType) / 1000.f * 1.75f);
    if (attType == OFF_ATTACK)
        rage /= 2;

    return rage;
}
}

float RetailCombatRules::CreatureDodgeChance(Unit const& attacker, Unit const& victim) const
{
    int32 const levelDiff = victim.GetLevelForTarget(&attacker) - attacker.GetLevelForTarget(&victim);

    float chance = 3.0f;
    chance += victim.GetTotalAuraModifier(SPELL_AURA_MOD_DODGE_PERCENT);

    float levelBonus = 0.0f;
    if (levelDiff > 0)
        levelBonus = 1.5f * levelDiff;

    chance += levelBonus;
    return chance;
}

float RetailCombatRules::CreatureParryChance(Unit const& attacker, Unit const& victim) const
{
    int32 const levelDiff = victim.GetLevelForTarget(&attacker) - attacker.GetLevelForTarget(&victim);

    float chance = 6.0f;
    chance += victim.GetTotalAuraModifier(SPELL_AURA_MOD_PARRY_PERCENT);

    float levelBonus = 0.0f;
    if (levelDiff > 0)
        levelBonus = 1.5f * levelDiff;

    chance += levelBonus;
    return chance;
}

float RetailCombatRules::CreatureBlockChance(Unit const& attacker, Unit const& victim) const
{
    int32 const levelDiff = victim.GetLevelForTarget(&attacker) - attacker.GetLevelForTarget(&victim);

    float chance = 3.0f;
    chance += victim.GetTotalAuraModifier(SPELL_AURA_MOD_BLOCK_PERCENT);

    float levelBonus = 0.0f;
    if (levelDiff > 0)
        levelBonus = 1.5f * levelDiff;

    chance += levelBonus;
    return chance;
}

float RetailCombatRules::AdjustDodgeChance(Unit const& /*attacker*/, Unit const& /*victim*/, WeaponAttackType /*attType*/, float chance) const
{
    return chance;
}

float RetailCombatRules::AdjustParryChance(Unit const& /*attacker*/, Unit const& /*victim*/, WeaponAttackType /*attType*/, float chance) const
{
    return chance;
}

float RetailCombatRules::AdjustBlockChance(Unit const& /*attacker*/, Unit const& /*victim*/, WeaponAttackType /*attType*/, float chance) const
{
    return chance;
}

float RetailCombatRules::AdjustCritChanceAgainst(Unit const& /*attacker*/, Unit const& /*victim*/, WeaponAttackType /*attType*/, float chance) const
{
    return chance;
}

float RetailCombatRules::GetMeleeMissChance(Unit const& attacker, Unit const& victim, WeaponAttackType attType, SpellInfo const* spellInfo) const
{
    //calculate miss chance
    float missChance = victim.GetUnitMissChance();

    // melee attacks while dual wielding have +19% chance to miss
    if (!spellInfo && attacker.haveOffhandWeapon() && attType != RANGED_ATTACK && !attacker.GetCurrentSpell(CURRENT_MELEE_SPELL)
        && !attacker.IsInFeralForm() && !attacker.HasAuraType(SPELL_AURA_IGNORE_DUAL_WIELD_HIT_PENALTY))
        missChance += 19.0f;

    // Spellmod from SpellModOp::HitChance
    float resistMissChance = 100.0f;
    if (spellInfo)
        if (Player* modOwner = attacker.GetSpellModOwner())
            modOwner->ApplySpellMod(spellInfo, SpellModOp::HitChance, resistMissChance);

    missChance -= resistMissChance - 100.0f;

    if (attType == RANGED_ATTACK)
        missChance -= attacker.m_modRangedHitChance;
    else
        missChance -= attacker.m_modMeleeHitChance;

    // miss chance from auras after calculating skill based miss
    missChance -= attacker.GetTotalAuraModifier(SPELL_AURA_MOD_HIT_CHANCE);
    if (attType == RANGED_ATTACK)
        missChance -= victim.GetTotalAuraModifier(SPELL_AURA_MOD_ATTACKER_RANGED_HIT_CHANCE);
    else
        missChance -= victim.GetTotalAuraModifier(SPELL_AURA_MOD_ATTACKER_MELEE_HIT_CHANCE);

    return std::max(missChance, 0.f);
}

int32 RetailCombatRules::GlancingChance(Unit const& attacker, Unit const& victim, WeaponAttackType /*attType*/) const
{
    int32 attackerLevel = attacker.GetLevelForTarget(&victim);
    int32 victimLevel = victim.GetLevelForTarget(&attacker);

    // Max 40% chance to score a glancing blow against mobs that are higher level (can do only players and pets and not with ranged weapon)
    if ((attacker.GetTypeId() == TYPEID_PLAYER || attacker.IsPet()) &&
        victim.GetTypeId() != TYPEID_PLAYER && !victim.IsPet() &&
        attackerLevel + 3 < victimLevel)
    {
        // cap possible value (with bonuses > max skill)
        return (10 + 10 * (victimLevel - attackerLevel)) * 100;
    }
    return 0;
}

int32 RetailCombatRules::CrushingChance(Unit const& attacker, Unit const& victim, WeaponAttackType /*attType*/) const
{
    int32 attackerLevel = attacker.GetLevelForTarget(&victim);
    int32 victimLevel = victim.GetLevelForTarget(&attacker);

    // mobs can score crushing blows if they're 4 or more levels above victim
    if (attackerLevel >= victimLevel + 4 &&
        // can be from by creature (if can) or from controlled player that considered as creature
        !attacker.IsControlledByPlayer() &&
        !(attacker.GetTypeId() == TYPEID_UNIT && attacker.ToCreature()->GetCreatureTemplate()->flags_extra & CREATURE_FLAG_EXTRA_NO_CRUSHING_BLOWS))
    {
        // add 2% chance per level, min. is 15%
        // upstream as is: operator precedence makes this always negative, so creatures never score a crushing blow
        return attackerLevel - victimLevel * 1000 - 1500;
    }
    return 0;
}

uint32 RetailCombatRules::CalcMeleeBlockedAmount(Unit const& attacker, Unit const& victim, uint32 damage) const
{
    // 30% damage blocked, double blocked amount if block is critical
    uint32 blocked = CalculatePct(damage, victim.GetBlockPercent(attacker.GetLevel()));
    if (victim.IsBlockCritical())
    {
        blocked *= 2;
        blocked *= attacker.GetTotalAuraMultiplier(SPELL_AURA_MOD_CRITICAL_BLOCK_AMOUNT);
    }

    return blocked;
}

uint32 RetailCombatRules::CalcSpellBlockedAmount(Unit const& attacker, Unit const& victim, int32 damage) const
{
    // double blocked amount if block is critical
    uint32 value = victim.GetBlockPercent(attacker.GetLevel());
    if (victim.IsBlockCritical())
    {
        value *= 2; // double blocked percent
        value *= attacker.GetTotalAuraMultiplier(SPELL_AURA_MOD_CRITICAL_BLOCK_AMOUNT);
    }

    return CalculatePct(damage, value);
}

bool RetailCombatRules::BlockReducesMagicSpellDamage() const
{
    return false;
}

float RetailCombatRules::GlancingDamageMultiplier(Unit const& attacker, Unit const& victim, WeaponAttackType /*attType*/) const
{
    int32 leveldif = int32(victim.GetLevel()) - int32(attacker.GetLevel());
    if (leveldif > 3)
        leveldif = 3;

    return 1.f - leveldif * 0.1f;
}

uint32 RetailCombatRules::ArmorReducedDamage(Unit const* attacker, uint32 damage, float armor, uint8 attackerLevel) const
{
    Classes attackerClass = CLASS_NONE;
    Optional<float> attackerItemLevel;
    if (attacker)
    {
        if (Player const* ownerPlayer = attacker->GetCharmerOrOwnerPlayerOrPlayerItself())
            attackerItemLevel = ownerPlayer->m_playerData->AvgItemLevel[AsUnderlyingType(AvgItemLevelCategory::EquippedBase)];
        else
            attackerClass = Classes(attacker->GetClass());
    }

    // Expansion and ContentTuningID necessary? Does Player get a ContentTuningID too ?
    float armorConstant = sDB2Manager.EvaluateExpectedStat(ExpectedStatType::ArmorConstant, attackerLevel, -2, 0, attackerClass, 0);
    if (attackerItemLevel)
    {
        uint32 maxLevelForExpansion = GetMaxLevelForExpansion(sWorld->getIntConfig(CONFIG_EXPANSION));
        if (attackerLevel == maxLevelForExpansion)
        {
            float itemLevelDelta = *attackerItemLevel - ASSERT_NOTNULL(sItemLevelByLevelTable.GetRow(maxLevelForExpansion))->ItemLevel;
            if (uint32 curveId = sDB2Manager.GetGlobalCurveId(GlobalCurve::ArmorItemLevelDiminishing))
                armorConstant *= sDB2Manager.GetCurveValueAt(curveId, itemLevelDelta);
        }
    }

    if (!(armor + armorConstant))
        return damage;

    float mitigation = std::min(armor / (armor + armorConstant), 0.85f);
    return uint32(std::max(damage * (1.0f - mitigation), 0.0f));
}

void RetailCombatRules::OnMeleeSwingRage(Unit& attacker, CalcDamageInfo& damageInfo) const
{
    if (uint32 rageReward = CalcMeleeAttackRageGain(&attacker, damageInfo.AttackType))
    {
        damageInfo.HitInfo |= HITINFO_RAGE_GAIN;
        damageInfo.RageGained = attacker.RewardRage(rageReward);
    }
}

void RetailCombatRules::OnDamageTakenRage(Unit& /*victim*/, uint32 /*damageTaken*/) const
{
    // upstream grants no rage for damage taken here
}

float RetailCombatRules::EnemyDamageMod(Unit const& /*attacker*/, Unit const& /*victim*/) const
{
    return 1.0f;
}
}
