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

#ifndef TRINITYCORE_FOREVER_SPELL_RULES_H
#define TRINITYCORE_FOREVER_SPELL_RULES_H

#include "SpellRules.h"

namespace Trinity::Rules
{
    /// Classic 1.60 (WoW Forever) spell amount rules: amounts keep their fractions and round by chance (EV-0095), vanilla coefficients, 150% crits.
    class TC_GAME_API ForeverSpellRules : public SpellRules
    {
    public:
        bool KeepsFractions() const override;
        int32 RoundAmount(double exact) const override;
        int32 VariedAmount(int32 amount, float variance, double factor = 1.0) const override;
        bool VarianceRollsWholeAmount() const override;

        float BonusCoefficient(SpellInfo const* spellInfo, SpellEffectInfo const& effectInfo, Spell const* spell = nullptr) const override;
        float HealingCoefficientFactor(Unit const& caster, SpellInfo const* spellInfo, SpellEffectInfo const& effectInfo) const override;
        bool DamageTakenBonusAfterDoneMods() const override;
        int32 SpellPowerFromIntellect(Player const& player) const override;
        int32 HealingPowerFromIntellect(Player const& player) const override;
        bool AbsorbScalesWithHealing(SpellSchoolMask schoolMask) const override;

        int32 SpellCritDamage(uint32 damage) const override;
        int32 SpellCritHealingBonus(uint32 heal) const override;
        float SpellCritSuppression(Unit const& victim, Unit const& caster) const override;
    };
}

#endif // TRINITYCORE_FOREVER_SPELL_RULES_H
