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

#include "RetailSpellRules.h"
#include "Player.h"
#include "SpellInfo.h"
#include <algorithm>

namespace Trinity::Rules
{
    bool RetailSpellRules::KeepsFractions() const
    {
        return false;
    }

    int32 RetailSpellRules::RoundAmount(double exact) const
    {
        return int32(std::max(exact, 0.0));
    }

    int32 RetailSpellRules::VariedAmount(int32 amount, float variance, double factor /*= 1.0*/) const
    {
        int32 const varied = amount + int32(amount * variance);
        if (factor == 1.0)
            return varied;
        return int32(varied * factor);
    }

    bool RetailSpellRules::VarianceRollsWholeAmount() const
    {
        return false;
    }

    float RetailSpellRules::BonusCoefficient(SpellInfo const* /*spellInfo*/, SpellEffectInfo const& effectInfo, Spell const* /*spell*/) const
    {
        return effectInfo.BonusCoefficient;
    }

    bool RetailSpellRules::DamageTakenBonusAfterDoneMods() const
    {
        return false;
    }

    int32 RetailSpellRules::SpellPowerFromIntellect(Player const& player) const
    {
        if (player.GetPrimaryStat() == STAT_INTELLECT)
            return std::max(0, int32(player.GetStat(STAT_INTELLECT)));
        return 0;
    }

    // Check if we are ever using mana - PaperDollFrame.lua
    int32 RetailSpellRules::HealingPowerFromIntellect(Player const& player) const
    {
        if (player.GetPowerIndex(POWER_MANA) < MAX_POWERS_PER_CLASS)
            return std::max(0, int32(player.GetStat(STAT_INTELLECT)));
        return 0;
    }

    bool RetailSpellRules::AbsorbScalesWithHealing(SpellSchoolMask /*schoolMask*/) const
    {
        return true;
    }

    int32 RetailSpellRules::SpellCritDamage(uint32 damage) const
    {
        return damage * 2;
    }

    int32 RetailSpellRules::SpellCritHealingBonus(uint32 heal) const
    {
        return heal;
    }

    // spell crit suppression
    float RetailSpellRules::SpellCritSuppression(Unit const& victim, Unit const& caster) const
    {
        if (victim.GetTypeId() != TYPEID_UNIT)
            return 0.0f;
        int32 const levelDiff = static_cast<int32>(victim.GetLevelForTarget(&caster)) - caster.GetLevel();
        return levelDiff * 1.0f;
    }

    float RetailSpellRules::HealingCoefficientFactor(Unit const& /*caster*/, SpellInfo const* /*spellInfo*/, SpellEffectInfo const& /*effectInfo*/) const
    {
        return 1.0f;
    }
}
