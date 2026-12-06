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

#ifndef TRINITYCORE_SPELL_RULES_H
#define TRINITYCORE_SPELL_RULES_H

#include "Define.h"

class Player;
class Spell;
class SpellInfo;
class SpellEffectInfo;
class Unit;
enum SpellSchoolMask : uint32;

namespace Trinity::Rules
{
    /// Spell damage, healing and absorb amounts: rounding, spell power coefficients, spell power from stats, spell crit size.
    /// Implementations: Rules/Forever/ForeverSpellRules.cpp (Classic 1.60 rules) and Rules/Retail/RetailSpellRules.cpp (upstream rules).
    /// Methods are const and keep no state: they are called from every map thread.
    class TC_GAME_API SpellRules
    {
    public:
        virtual ~SpellRules() = default;

        // Rounding

        /// true: an amount keeps its fractions through spell power, multipliers and variance and is rounded once, at the end, with
        /// RoundAmount; a periodic tick carries its fraction to the next tick. false: every step truncates (upstream).
        virtual bool KeepsFractions() const = 0;
        /// the whole amount of an exact hit, heal or tick; 0 for anything not above 0
        virtual int32 RoundAmount(double exact) const = 0;
        /// a direct damage, heal or drain amount after its random variance (SpellEffectInfo::Variance), times a factor
        virtual int32 VariedAmount(int32 amount, float variance, double factor = 1.0) const = 0;
        /// true: a spell-school hit or heal rolls its variance once, on its whole amount (in the effect handler), and a physical effect
        /// on its base points only (SpellEffectInfo::ClassicRollsWholeAmount); false: the base points and the whole amount both roll
        virtual bool VarianceRollsWholeAmount() const = 0;

        // Spell power

        /// spell power coefficient of an effect, before spell mods (SpellModOp::BonusCoefficient); spell is the cast, if there is one
        virtual float BonusCoefficient(SpellInfo const* spellInfo, SpellEffectInfo const& effectInfo, Spell const* spell = nullptr) const = 0;
        /// factor on a heal's healing power coefficient for this caster (downranking); 1: the whole coefficient
        virtual float HealingCoefficientFactor(Unit const& caster, SpellInfo const* spellInfo, SpellEffectInfo const& effectInfo) const = 0;
        /// true: the victim's SPELL_AURA_MOD_DAMAGE_TAKEN adds at the spell's coefficient after the caster's done multipliers;
        /// false: it adds to the caster's spell power before them
        virtual bool DamageTakenBonusAfterDoneMods() const = 0;
        /// spell damage a player gets from intellect
        virtual int32 SpellPowerFromIntellect(Player const& player) const = 0;
        /// healing power a player gets from intellect
        virtual int32 HealingPowerFromIntellect(Player const& player) const = 0;
        /// true: an absorb shield of this school grows with healing power; false: with spell damage of its school
        virtual bool AbsorbScalesWithHealing(SpellSchoolMask schoolMask) const = 0;

        // Spell crits

        /// damage of a spell crit before crit damage auras and talents
        virtual int32 SpellCritDamage(uint32 damage) const = 0;
        /// healing a heal crit adds before talents and SPELL_AURA_MOD_CRITICAL_HEALING_AMOUNT
        virtual int32 SpellCritHealingBonus(uint32 heal) const = 0;
        /// crit chance (percent points) a creature victim takes off a caster's spell crit chance
        virtual float SpellCritSuppression(Unit const& victim, Unit const& caster) const = 0;
    };
}

#endif // TRINITYCORE_SPELL_RULES_H
