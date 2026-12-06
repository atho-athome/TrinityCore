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

#ifndef TRINITYCORE_STAT_RULES_H
#define TRINITYCORE_STAT_RULES_H

#include "Define.h"
#include "Optional.h"

class Player;
struct SpellShapeshiftFormEntry;
enum WeaponAttackType : uint8;

namespace Trinity::Rules
{
    /// Player stats derived from attributes: base crit/dodge, crit from agility/intellect, regen, attack power, health/mana from stamina/intellect.
    /// Implementations: Rules/Forever/ForeverStatRules.cpp (Classic 1.60 rules) and Rules/Retail/RetailStatRules.cpp (upstream rules).
    /// Methods are const and keep no state: they are called from every map thread.
    class TC_GAME_API StatRules
    {
    public:
        virtual ~StatRules() = default;

        // Armor

        /// armor from attributes, added to the base armor (before SPELL_AURA_MOD_ARMOR_PCT_FROM_STAT)
        virtual float ArmorFromStats(Player const& player) const = 0;
        /// total armor from the base armor: adds the bonus armor (UNIT_MOD_ARMOR TOTAL_VALUE) and applies TOTAL_PCT and form armor multipliers
        virtual float TotalArmor(Player const& player, float baseArmor) const = 0;

        // Health and mana

        /// max health from stamina
        virtual float HealthFromStamina(Player const& player) const = 0;
        /// max mana from intellect
        virtual float ManaFromIntellect(Player const& player) const = 0;

        // Crit and avoidance (percent)

        /// melee/ranged crit chance before auras and rating (class base and agility)
        virtual float BaseMeleeCritPct(Player const& player) const = 0;
        /// spell crit chance before auras and rating (class base and intellect)
        virtual float BaseSpellCritPct(Player const& player) const = 0;
        /// dodge from agility, split into the part subject to diminishing returns and the part that is not (both start at 0)
        virtual void DodgeFromAgility(Player const& player, float& diminishing, float& nondiminishing) const = 0;
        /// base dodge chance of the class, added to the non-diminishing dodge
        virtual float BaseDodgePct(Player const& player) const = 0;
        /// dodge/parry/block from defense skill above or below the level maximum
        virtual float DefenseSkillAvoidanceBonus(Player const& player) const = 0;

        // Hit and expertise (percent)

        /// innate melee (BASE_ATTACK, OFF_ATTACK) or ranged (RANGED_ATTACK) hit chance before rating
        virtual float InnateHitChance(Player const& player, WeaponAttackType attType) const = 0;
        /// innate spell hit chance before auras and rating
        virtual float InnateSpellHitChance(Player const& player) const = 0;
        /// innate expertise: dodge and parry chance taken off the target's
        virtual float BaseExpertise(Player const& player) const = 0;

        // Attack power and weapon damage

        /// attack power from level and attributes (melee or ranged), before SPELL_AURA_598 and attack power auras
        virtual float BaseAttackPower(Player const& player, bool ranged) const = 0;
        /// attack power per 1 weapon damage per second
        virtual float AttackPowerPerDps(Player const& player) const = 0;
        /// true if SPELL_AURA_598 gives attack power equal to a percent of a stat (misc value = stat)
        virtual bool AttackPowerFromStatAuras() const = 0;
        /// damage per second of the ammo the attack uses, added to the weapon's damage times its speed (0: no ammo)
        virtual float AmmoDamagePerSecond(Player const& player, WeaponAttackType attType) const = 0;
        /// weapon damage range while in a form with its own swing time (CombatRoundTime, druid feral forms); minDamage/maxDamage hold the weapon's range
        virtual void FormWeaponDamage(Player const& player, SpellShapeshiftFormEntry const& form, float attackPowerMod, float& minDamage, float& maxDamage) const = 0;

        // Regeneration

        /// health per regen tick before Rate.Health and auras (inCombat: only with SPELL_AURA_MOD_REGEN_DURING_COMBAT)
        virtual float HealthRegenPerTick(Player const& player, bool inCombat) const = 0;
        /// mana per second: regen and regenInterrupted come in holding the power type's RegenPeace/RegenCombat
        virtual void ManaRegen(Player const& player, float& regen, float& regenInterrupted) const = 0;
        /// whether SPELL_AURA_MOD_POWER_REGEN_PERCENT on mana also multiplies the flat mana regen (MP5)
        virtual bool ManaRegenPctScalesFlatRegen(Player const& player) const = 0;
        /// whether the item stat mana per 5 sec. (ITEM_MOD_MANA_REGENERATION, Player::m_baseManaRegen) adds to the flat mana regen
        virtual bool ItemManaRegenStatCounts() const = 0;
        /// whether mana regen runs at its interrupted rate now; unset: the power type's own interrupt rule (UseRegenInterrupt, combat) applies
        virtual Optional<bool> IsManaRegenInterrupted(Player const& player) const = 0;
        /// whether combo points can regenerate from the power type's regen
        virtual bool RegeneratesComboPoints(Player const& player) const = 0;
        /// true if resurrection sets rage and lunar power to 0 and energy and focus to the restore percent; false: every power type
        /// follows its PowerType.db2 resurrect flags
        virtual bool ResurrectSetsFixedPowers() const = 0;
        /// true if haste speeds up the regeneration of power types flagged RegenAffectedByHaste
        virtual bool PowerRegenAffectedByHaste() const = 0;

        // Character sheet

        /// true if the hit chance updates also write the character sheet's UiHitModifier / UiSpellHitModifier fields
        virtual bool SendsUiHitModifiers() const = 0;
    };
}

#endif // TRINITYCORE_STAT_RULES_H
