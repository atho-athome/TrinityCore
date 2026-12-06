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

#ifndef TRINITYCORE_COMBAT_RULES_H
#define TRINITYCORE_COMBAT_RULES_H

#include "Define.h"

class SpellInfo;
class Unit;
struct CalcDamageInfo;
enum WeaponAttackType : uint8;

namespace Trinity::Rules
{
    /// Melee and spell attack table, avoidance chances, glancing/crushing/block, rage, armor mitigation.
    /// Implementations: Rules/Forever/ForeverCombatRules.cpp (Classic 1.60 rules) and Rules/Retail/RetailCombatRules.cpp (upstream rules).
    /// Methods are const and keep no state: they are called from every map thread.
    class TC_GAME_API CombatRules
    {
    public:
        virtual ~CombatRules() = default;

        // Avoidance. Unit::GetUnit*Chance reads the victim's own chance (player stats, creature base), asks these, then applies the
        // attacker's modifiers (auras, expertise). Chances are in percent.

        /// creature (not totem) victim's base dodge chance, its dodge auras included
        virtual float CreatureDodgeChance(Unit const& attacker, Unit const& victim) const = 0;
        /// creature (not totem, can parry) victim's base parry chance, its parry auras included
        virtual float CreatureParryChance(Unit const& attacker, Unit const& victim) const = 0;
        /// creature (not totem, can block) victim's base block chance, its block auras included
        virtual float CreatureBlockChance(Unit const& attacker, Unit const& victim) const = 0;
        /// victim's dodge chance (player or creature) adjusted for the attacker's weapon skill, before the attacker's modifiers
        virtual float AdjustDodgeChance(Unit const& attacker, Unit const& victim, WeaponAttackType attType, float chance) const = 0;
        /// victim's parry chance (player or creature) adjusted for the attacker's weapon skill, before the attacker's expertise
        virtual float AdjustParryChance(Unit const& attacker, Unit const& victim, WeaponAttackType attType, float chance) const = 0;
        /// victim's block chance (player or creature) adjusted for the attacker's weapon skill (final, clamped at 0 by the caller)
        virtual float AdjustBlockChance(Unit const& attacker, Unit const& victim, WeaponAttackType attType, float chance) const = 0;
        /// attacker's crit chance against the victim, from its crit chance done, before the victim's crit taken modifiers
        virtual float AdjustCritChanceAgainst(Unit const& attacker, Unit const& victim, WeaponAttackType attType, float chance) const = 0;
        /// melee / ranged miss chance of an attack or a melee spell (SPELL_ATTR7_NO_ATTACK_MISS is handled by the caller)
        virtual float GetMeleeMissChance(Unit const& attacker, Unit const& victim, WeaponAttackType attType, SpellInfo const* spellInfo) const = 0;
        /// multiplier on the damage (melee and spells) an attacker does to a victim, on top of every other done modifier
        virtual float EnemyDamageMod(Unit const& attacker, Unit const& victim) const = 0;

        // Attack table (Unit::RollMeleeOutcomeAgainst). Chances are in hundredths of a percent, 0 or less = cannot happen.

        /// chance of a glancing blow
        virtual int32 GlancingChance(Unit const& attacker, Unit const& victim, WeaponAttackType attType) const = 0;
        /// chance of a crushing blow
        virtual int32 CrushingChance(Unit const& attacker, Unit const& victim, WeaponAttackType attType) const = 0;

        // Damage

        /// damage a blocked melee hit loses (at most the damage); rolls the critical block
        virtual uint32 CalcMeleeBlockedAmount(Unit const& attacker, Unit const& victim, uint32 damage) const = 0;
        /// damage a blocked spell hit loses (the caller caps it to the damage); rolls the critical block
        virtual uint32 CalcSpellBlockedAmount(Unit const& attacker, Unit const& victim, int32 damage) const = 0;
        /// whether a blocked magic class spell (SPELL_AURA_ALLOW_BLOCKING_SPELLS) loses damage like a melee class one
        virtual bool BlockReducesMagicSpellDamage() const = 0;
        /// share of the damage a glancing blow keeps (may roll)
        virtual float GlancingDamageMultiplier(Unit const& attacker, Unit const& victim, WeaponAttackType attType) const = 0;
        /// damage left after armor; armor > 0 already includes penetration and bypass, attackerLevel = attacker's level for the victim
        virtual uint32 ArmorReducedDamage(Unit const* attacker, uint32 damage, float armor, uint8 attackerLevel) const = 0;

        // Rage

        /// rage for a rage user's melee swing that did not miss (sets HITINFO_RAGE_GAIN and RageGained)
        virtual void OnMeleeSwingRage(Unit& attacker, CalcDamageInfo& damageInfo) const = 0;
        /// rage for a player rage user taking damage from someone else
        virtual void OnDamageTakenRage(Unit& victim, uint32 damageTaken) const = 0;
    };
}

#endif // TRINITYCORE_COMBAT_RULES_H
