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

#include "ForeverCombatRules.h"
#include "ClassicArmor.h"
#include "ClassicRage.h"
#include "Creature.h"
#include "CreatureData.h"
#include "Item.h"
#include "Map.h"
#include "ItemTemplate.h"
#include "Player.h"
#include "Random.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "TemporarySummon.h"
#include "Unit.h"
#include "World.h"
#include <algorithm>
#include <atomic>

// Running totals of the rage a melee hit rewarded (the damage it was computed from and the power gained, in tenths of rage), read by the damage
// parity run to log rage per hit against the formula.
TC_GAME_API std::atomic<uint64> g_classicRageHitDamage(0);
TC_GAME_API std::atomic<uint64> g_classicRageHitGained(0);

namespace Trinity::Rules
{
namespace
{
// Classic 1.60 (vanilla) combat table: weapon skill of an attack. Players: skill of the weapon (with bonuses), feral forms and
// creatures: the maximum for the level (5 per level)
int32 GetClassicWeaponSkill(Unit const& unit, WeaponAttackType attType, Unit const* victim)
{
    if (Player const* player = unit.ToPlayer())
    {
        if (player->IsInFeralForm())
            return unit.GetMaxSkillValueForLevel(victim);

        uint32 skill = SKILL_UNARMED;
        if (Item const* weapon = player->GetWeaponForAttack(attType, true))
            skill = weapon->GetTemplate()->GetSkill();
        else if (attType != BASE_ATTACK)
            return unit.GetMaxSkillValueForLevel(victim);

        if (int32 value = player->GetSkillValue(skill))
            return value;
    }
    return unit.GetMaxSkillValueForLevel(victim);
}

// Classic 1.60 (vanilla, VMaNGOS): rage = damage / conversion(level) * 7.5 when dealing, * 2.5 when taking damage
int32 RewardClassicRage(Unit& unit, float damage, bool attacker)
{
    float addRage = ClassicRage::RageFromDamage(damage, float(unit.GetLevel()), attacker);
    if (attacker)
        AddPct(addRage, unit.GetTotalAuraModifier(SPELL_AURA_MOD_RAGE_FROM_DAMAGE_DEALT));
    addRage *= sWorld->getRate(RATE_POWER_RAGE_INCOME);
    return unit.ModifyPower(POWER_RAGE, int32(addRage * 10), false);
}
}

float ForeverCombatRules::CreatureDodgeChance(Unit const& /*attacker*/, Unit const& victim) const
{
    float chance = 5.0f;  // Classic 1.60 (vanilla): creatures 5% (retail 3% + 1.5% per level above)
    chance += victim.GetTotalAuraModifier(SPELL_AURA_MOD_DODGE_PERCENT);
    return chance;
}

float ForeverCombatRules::CreatureParryChance(Unit const& /*attacker*/, Unit const& victim) const
{
    float chance = 5.0f;  // Classic 1.60 (vanilla): creatures 5% (retail 6% + 1.5% per level above)
    chance += victim.GetTotalAuraModifier(SPELL_AURA_MOD_PARRY_PERCENT);
    return chance;
}

float ForeverCombatRules::CreatureBlockChance(Unit const& /*attacker*/, Unit const& victim) const
{
    float chance = 5.0f;  // Classic 1.60 (vanilla): creatures 5% (retail 3% + 1.5% per level above)
    chance += victim.GetTotalAuraModifier(SPELL_AURA_MOD_BLOCK_PERCENT);
    return chance;
}

float ForeverCombatRules::AdjustDodgeChance(Unit const& attacker, Unit const& victim, WeaponAttackType attType, float chance) const
{
    // Classic 1.60 (vanilla): 0.1% (players: 0.04%) per point of weapon skill above / below the victim's maximum defense,
    // creatures below level 10 dodge less
    int32 const skillDiff = GetClassicWeaponSkill(attacker, attType, &victim) - int32(victim.GetMaxSkillValueForLevel(&attacker));
    chance -= skillDiff * (victim.GetTypeId() == TYPEID_PLAYER ? 0.04f : 0.1f);
    if (victim.GetTypeId() != TYPEID_PLAYER && victim.GetLevel() < 10)
        chance *= victim.GetLevel() / 10.0f;
    return chance;
}

float ForeverCombatRules::AdjustParryChance(Unit const& attacker, Unit const& victim, WeaponAttackType attType, float chance) const
{
    // Classic 1.60 (vanilla): players 0.04% per point of weapon skill difference; creatures 0.2% per point of the capped skill
    // difference, 0.6% when more than 10 below; creatures below level 10 parry less
    if (chance > 0.0f)
    {
        int32 const weaponSkill = GetClassicWeaponSkill(attacker, attType, &victim);
        int32 const victimMaxSkill = int32(victim.GetMaxSkillValueForLevel(&attacker));
        if (victim.GetTypeId() == TYPEID_PLAYER)
            chance -= (weaponSkill - victimMaxSkill) * 0.04f;
        else
        {
            int32 const cappedDiff = std::min(int32(attacker.GetMaxSkillValueForLevel(&victim)), weaponSkill) - victimMaxSkill;
            chance -= cappedDiff * (cappedDiff < -10 ? 0.6f : 0.2f);
            if (victim.GetLevel() < 10)
                chance *= victim.GetLevel() / 10.0f;
        }
    }
    return chance;
}

float ForeverCombatRules::AdjustBlockChance(Unit const& attacker, Unit const& victim, WeaponAttackType attType, float chance) const
{
    // Classic 1.60 (vanilla): 0.1% (players: 0.04%) per point of weapon skill difference; creatures block at most 5% and less
    // below level 10
    if (chance > 0.0f)
    {
        int32 const skillDiff = GetClassicWeaponSkill(attacker, attType, &victim) - int32(victim.GetMaxSkillValueForLevel(&attacker));
        chance -= skillDiff * (victim.GetTypeId() == TYPEID_PLAYER ? 0.04f : 0.1f);
        if (victim.GetTypeId() != TYPEID_PLAYER)
        {
            chance = std::min(chance, 5.0f);
            if (victim.GetLevel() < 10)
                chance *= victim.GetLevel() / 10.0f;
        }
    }
    return chance;
}

float ForeverCombatRules::AdjustCritChanceAgainst(Unit const& attacker, Unit const& victim, WeaponAttackType attType, float chance) const
{
    // Classic 1.60 (vanilla): 0.04% crit per point of weapon skill above / below the victim's defense; against creatures with
    // more defense than the attacker's (capped) skill 0.2% per point
    int32 const weaponSkill = GetClassicWeaponSkill(attacker, attType, &victim);
    int32 const defense = victim.GetClassicDefenseSkill(&attacker);
    int32 const skillDiff = weaponSkill - defense;
    int32 const cappedDiff = std::min(int32(attacker.GetMaxSkillValueForLevel(&victim)), weaponSkill) - defense;
    chance += (victim.GetTypeId() == TYPEID_PLAYER || skillDiff > 0) ? skillDiff * 0.04f : cappedDiff * 0.2f;
    chance = std::max(chance, 0.0f);
    return chance;
}

float ForeverCombatRules::GetMeleeMissChance(Unit const& attacker, Unit const& victim, WeaponAttackType attType, SpellInfo const* spellInfo) const
{
    //calculate miss chance
    float missChance = victim.GetUnitMissChance();

    // Classic 1.60 (vanilla, VMaNGOS): 0.1% less miss per point of weapon skill above the victim's defense (0.2% when more than
    // 10 below, 0.04% against players), creatures below level 10 are missed less
    int32 const classicSkillDiff = GetClassicWeaponSkill(attacker, attType, &victim) - victim.GetClassicDefenseSkill(&attacker);

    // melee attacks while dual wielding have +19% chance to miss; Classic 1.60 (vanilla, VMaNGOS): not while a spell of the physical
    // school is being cast
    if (!spellInfo && attacker.haveOffhandWeapon() && attType != RANGED_ATTACK && !attacker.GetCurrentSpell(CURRENT_MELEE_SPELL)
        && !attacker.IsInFeralForm() && !attacker.HasAuraType(SPELL_AURA_IGNORE_DUAL_WIELD_HIT_PENALTY))
    {
        bool physicalSpellCast = false;
        for (uint32 i = CURRENT_FIRST_NON_MELEE_SPELL; i < CURRENT_MAX_SPELL; ++i)
            if (Spell const* spell = attacker.GetCurrentSpell(CurrentSpellTypes(i)))
                if (spell->GetSpellInfo()->GetSchoolMask() & SPELL_SCHOOL_MASK_NORMAL)
                    physicalSpellCast = true;
        if (!physicalSpellCast)
            missChance += 19.0f;
    }

    if (victim.GetTypeId() == TYPEID_PLAYER)
        missChance -= classicSkillDiff * 0.04f;
    else if (classicSkillDiff < -10)
        missChance -= classicSkillDiff * 0.2f;
    else
        missChance -= classicSkillDiff * 0.1f;
    if (victim.GetTypeId() != TYPEID_PLAYER && victim.GetLevel() < 10)
        missChance *= victim.GetLevel() / 10.0f;

    // Spellmod from SpellModOp::HitChance
    float resistMissChance = 100.0f;
    if (spellInfo)
        if (Player* modOwner = attacker.GetSpellModOwner())
            modOwner->ApplySpellMod(spellInfo, SpellModOp::HitChance, resistMissChance);

    float hitChance = resistMissChance - 100.0f;
    hitChance += attType == RANGED_ATTACK ? attacker.m_modRangedHitChance : attacker.m_modMeleeHitChance;

    // WoW Forever's Summon Hawk has its hunter's tamed pet's hit (wowsims/forever, MIT, docs/evidence EV-0074): the higher of the hunter's
    // melee and ranged hit, as the tamed pet's owner scaling aura gives it; the hunter's expertise does not reach it
    if (attacker.GetTypeId() == TYPEID_UNIT && attacker.GetEntry() == PET_HUNTER_HAWK && attacker.IsGuardian())
        if (Unit const* owner = attacker.GetOwner())
            if (Player const* hunter = owner->ToPlayer())
                hitChance += std::max(hunter->m_modMeleeHitChance, hunter->m_modRangedHitChance) + hunter->GetTotalAuraModifier(SPELL_AURA_MOD_HIT_CHANCE);

    // miss chance from auras after calculating skill based miss
    hitChance += attacker.GetTotalAuraModifier(SPELL_AURA_MOD_HIT_CHANCE);

    // Classic 1.60 (vanilla, VMaNGOS GetMeleeMissChance): the first 1% of +hit from talents and gear is ignored against a victim whose
    // maximum defense is more than 10 above the attacker's weapon skill (a boss three levels above a 300 skill player)
    if (hitChance > 0.0f && GetClassicWeaponSkill(attacker, attType, &victim) - int32(victim.GetMaxSkillValueForLevel(&attacker)) < -10)
        hitChance -= 1.0f;

    missChance -= hitChance;
    if (attType == RANGED_ATTACK)
        missChance -= victim.GetTotalAuraModifier(SPELL_AURA_MOD_ATTACKER_RANGED_HIT_CHANCE);
    else
        missChance -= victim.GetTotalAuraModifier(SPELL_AURA_MOD_ATTACKER_MELEE_HIT_CHANCE);

    // Classic 1.60 (vanilla, VMaNGOS): the miss chance is limited to 0..60%
    return std::clamp(missChance, 0.f, 60.f);
}

int32 ForeverCombatRules::GlancingChance(Unit const& attacker, Unit const& victim, WeaponAttackType attType) const
{
    // Classic 1.60 (vanilla, VMaNGOS): players / pets against creatures, 10% + 2% per point of the victim's defense above the
    // attacker's capped weapon skill, at most 40%
    if ((attacker.GetTypeId() == TYPEID_PLAYER || attacker.IsPet()) &&
        victim.GetTypeId() != TYPEID_PLAYER && !victim.IsPet() && attType != RANGED_ATTACK)
    {
        int32 const skill = std::min(GetClassicWeaponSkill(attacker, attType, &victim), int32(attacker.GetMaxSkillValueForLevel(&victim)));
        return std::clamp((10 + (victim.GetClassicDefenseSkill(&attacker) - skill) * 2) * 100, 0, 4000);
    }
    return 0;
}

int32 ForeverCombatRules::CrushingChance(Unit const& attacker, Unit const& victim, WeaponAttackType attType) const
{
    // Classic 1.60 (vanilla, VMaNGOS): creatures whose maximum skill is 15+ above the victim's (capped) defense: 2% per point - 15%
    // (retail: an operator precedence bug made the chance always negative)
    int32 skillDiff;
    if (attacker.GetTypeId() == TYPEID_UNIT && !attacker.IsControlledByPlayer() && attType != RANGED_ATTACK &&
        !(attacker.ToCreature()->GetCreatureTemplate()->flags_extra & CREATURE_FLAG_EXTRA_NO_CRUSHING_BLOWS))
        skillDiff = int32(attacker.GetMaxSkillValueForLevel(&victim)) - std::min(victim.GetClassicDefenseSkill(&attacker), int32(victim.GetMaxSkillValueForLevel(&attacker)));
    else
        skillDiff = 0;
    if (skillDiff >= 15)
        return skillDiff * 200 - 1500;
    return 0;
}

uint32 ForeverCombatRules::CalcMeleeBlockedAmount(Unit const& attacker, Unit const& victim, uint32 damage) const
{
    // Classic 1.60 (vanilla): the block value is blocked, not a share of the damage (retail: 30%)
    uint32 blocked = std::min(damage, victim.GetClassicShieldBlockValue());
    if (victim.IsBlockCritical())
    {
        blocked *= 2;
        blocked *= attacker.GetTotalAuraMultiplier(SPELL_AURA_MOD_CRITICAL_BLOCK_AMOUNT);
    }

    // a critical block must not subtract more than the incoming damage (unsigned, it would wrap)
    blocked = std::min(blocked, damage);
    return blocked;
}

uint32 ForeverCombatRules::CalcSpellBlockedAmount(Unit const& attacker, Unit const& victim, int32 /*damage*/) const
{
    // Classic 1.60 (vanilla): a blocked spell loses the flat shield block value like a melee hit (retail: a share of the damage;
    // Player::GetBlockPercent gave a fraction that truncated to 0, so players blocked nothing)
    float value = float(victim.GetClassicShieldBlockValue());
    if (victim.IsBlockCritical())
    {
        value *= 2; // double blocked amount if block is critical
        value *= attacker.GetTotalAuraMultiplier(SPELL_AURA_MOD_CRITICAL_BLOCK_AMOUNT);
    }

    return uint32(value);
}

bool ForeverCombatRules::BlockReducesMagicSpellDamage() const
{
    // a spell block (SPELL_AURA_ALLOW_BLOCKING_SPELLS, WorldObject::MagicSpellHitResult) takes the block value off like a melee one
    return true;
}

float ForeverCombatRules::GlancingDamageMultiplier(Unit const& attacker, Unit const& victim, WeaponAttackType attType) const
{
    // Classic 1.60 (vanilla, VMaNGOS): Baeza formula on the defense / weapon skill difference, casters glance harder
    int32 const skillDiff = victim.GetClassicDefenseSkill(&attacker) - GetClassicWeaponSkill(attacker, attType, &victim);
    float low = 1.3f - 0.05f * skillDiff;
    float high = 1.2f - 0.03f * skillDiff;
    float lowCap = 0.91f;
    if (attacker.GetClassMask() & CLASSMASK_WAND_USERS)
    {
        low -= 0.7f;
        high -= 0.3f;
        lowCap = 0.6f;
    }
    low = std::clamp(low, 0.01f, lowCap);
    high = std::clamp(high, 0.2f, 0.99f);

    return frand(std::min(low, high), std::max(low, high));
}

uint32 ForeverCombatRules::ArmorReducedDamage(Unit const* /*attacker*/, uint32 damage, float armor, uint8 attackerLevel) const
{
    // Classic 1.60 (vanilla, VMaNGOS SpellCaster::CalcArmorReducedDamage): armor / (armor + 400 + 85 * attacker level), at most 75%.
    // The client's retail expected-stat ArmorConstant and the retail 85% cap are not used.
    float const mitigation = ClassicArmor::Mitigation(armor, attackerLevel);
    // Classic 1.60 (vanilla): rounded, and armor never takes a hit below 1 damage (retail truncated: 1 damage hits became 0)
    if (!damage)
        return 0;
    return std::max<uint32>(uint32(damage * (1.0f - mitigation) + 0.5f), 1);
}

void ForeverCombatRules::OnMeleeSwingRage(Unit& attacker, CalcDamageInfo& damageInfo) const
{
    // Classic 1.60 (vanilla): rage from the damage dealt, 75% of the damage on a dodge / parry (retail: per weapon speed)
    // Classic 1.60 (client 70374): Dual Wield Specialization 23584 "Increases the damage done by your off-hand weapon by $m1%
    // and the Rage generated by your off-hand attacks by $m2%" (effect 1: server-side dummy, 10-50% by talent rank)
    float offHandRageBonusPct = 0.0f;
    if (damageInfo.AttackType == OFF_ATTACK)
        if (AuraEffect const* dualWieldSpec = attacker.GetAuraEffect(23584, EFFECT_1))
            if (dualWieldSpec->GetAuraType() == SPELL_AURA_DUMMY)
                offHandRageBonusPct = float(dualWieldSpec->GetAmount());
    // kept fractional until the rage is worked out, so the talent's bonus is not rounded away on small hits
    float const rageDamage = ClassicRage::SwingRageDamage(damageInfo.HitOutCome == MELEE_HIT_DODGE || damageInfo.HitOutCome == MELEE_HIT_PARRY,
        damageInfo.CleanDamage, damageInfo.Damage + damageInfo.Absorb, offHandRageBonusPct);
    if (rageDamage > 0.0f)
    {
        damageInfo.HitInfo |= HITINFO_RAGE_GAIN;
        damageInfo.RageGained = RewardClassicRage(attacker, rageDamage, true);
        g_classicRageHitDamage.fetch_add(uint64(rageDamage + 0.5f), std::memory_order_relaxed);
        g_classicRageHitGained.fetch_add(uint64(std::max<int64>(int64(damageInfo.RageGained), 0)), std::memory_order_relaxed);
    }
}

void ForeverCombatRules::OnDamageTakenRage(Unit& victim, uint32 damageTaken) const
{
    // Classic 1.60 (vanilla): rage from damage taken
    RewardClassicRage(victim, float(damageTaken), false);
}

// Classic 1.60 (Blizzard, hotfix of 1 December 2026): "Damage done by all outdoor world enemies increased by 20%" and "Damage done by
// enemies in high-level (50+) dungeons increased by 10%", with the 15 health per point of stamina. Only what a creature of the world does
// to players and what they control, so fights between NPCs stay as they were. Raids and battlegrounds are unchanged.
float ForeverCombatRules::EnemyDamageMod(Unit const& attacker, Unit const& victim) const
{
    if (attacker.GetTypeId() != TYPEID_UNIT || attacker.GetCharmerOrOwnerPlayerOrPlayerItself()
        || !victim.GetCharmerOrOwnerPlayerOrPlayerItself())
        return 1.0f;

    Map const* map = attacker.FindMap();
    if (!map)
        return 1.0f;

    uint32 pct = 0;
    if (map->IsWorldMap())
        pct = sWorld->getIntConfig(CONFIG_CLASSIC_ENEMY_DAMAGE_OUTDOOR_PCT);
    else
    {
        switch (map->GetId())
        {
            case 229:   // Blackrock Spire
            case 230:   // Blackrock Depths
            case 289:   // Scholomance
            case 329:   // Stratholme
            case 429:   // Dire Maul
            case 2974:  // Blackmaw Hold
            case 3001:  // Shaper's Terrace
                pct = sWorld->getIntConfig(CONFIG_CLASSIC_ENEMY_DAMAGE_HIGH_DUNGEON_PCT);
                break;
            default:
                break;
        }
    }

    return 1.0f + float(pct) / 100.0f;
}
}
