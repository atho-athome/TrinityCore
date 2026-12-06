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

#include "ForeverSpellRules.h"
#include "ClassicRounding.h"
#include "Random.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellInfo.h"
#include "SpellMgr.h"

namespace Trinity::Rules
{
    namespace
    {
        // the VMaNGOS spell power / healing power factor of a legacy spell effect, when the vanilla table has one (classic_spell_value.bonus_coeff)
        ClassicSpellValue::Value const* ClassicCoefficientRow(SpellInfo const* spellInfo, SpellEffectInfo const& effectInfo)
        {
            uint32 const valueSpellId = sSpellMgr->GetClassicValueSpellId(spellInfo->Id);   // a Forever copy takes the legacy spell's row
            if (!ClassicSpellValue::AppliesToSpell(valueSpellId))
                return nullptr;
            return sSpellMgr->GetClassicSpellValue(valueSpellId, uint32(effectInfo.EffectIndex));
        }
    }

    // a hit's, heal's or tick's amount rounds up with a chance equal to its fraction (ClassicRounding.h, EV-0095)
    bool ForeverSpellRules::KeepsFractions() const
    {
        return true;
    }

    int32 ForeverSpellRules::RoundAmount(double exact) const
    {
        return ClassicRounding::RoundByFraction(exact, rand_norm());
    }

    int32 ForeverSpellRules::VariedAmount(int32 amount, float variance, double factor /*= 1.0*/) const
    {
        return ClassicRounding::RoundByFraction(amount * (1.0 + variance) * factor, rand_norm());
    }

    // WoW Forever: a spell-school hit or heal rolls its whole amount, power included, once by +-Variance/2; a physical effect rolls its
    // base only (wowsims/forever, MIT, docs/evidence EV-0106 and EV-0045, docs/rulings R-0033)
    bool ForeverSpellRules::VarianceRollsWholeAmount() const
    {
        return true;
    }

    // the spell power / healing power factor of an effect with the vanilla level penalty in. A vanilla table row is already penalised and
    // is taken as it is; the client's coefficient is the unpenalized one and gets 1 - (20 - spell level) * 3.75% below level 20
    // (Fireball rank 1: 0.429 x 0.2875 = 0.123). See ClassicSpellValue::BonusCoefficientWithLevelPenalty.
    // A spell an aura triggers (a seal's hit, a shield's proc) takes the level of the aura that cast it: the client gives many of them
    // spell level 1, so they were penalised like a level 1 spell. WoW Forever: Seal of Fury rank 5's hit (20418, level 1) is
    // floor(35 + 0.1 x spell power) on live, no penalty (wowsims/forever EV-0143, 437 + 591 level 60 hits); with level 1 it got 0.029.
    float ForeverSpellRules::BonusCoefficient(SpellInfo const* spellInfo, SpellEffectInfo const& effectInfo, Spell const* spell) const
    {
        int32 spellLevel = int32(spellInfo->SpellLevel);
        if (spell)
            if (SpellInfo const* triggeringAura = spell->GetTriggeredByAuraSpell())
                spellLevel = std::max(spellLevel, int32(triggeringAura->SpellLevel));
        return ClassicSpellValue::BonusCoefficientWithLevelPenalty(ClassicCoefficientRow(spellInfo, effectInfo), effectInfo.BonusCoefficient, spellLevel);
    }

    // WoW Forever: the victim's SPELL_AURA_MOD_DAMAGE_TAKEN (Judgement of the Crusader, Amplify / Dampen Magic) adds at the spell's
    // coefficient after the done multipliers, which do not scale it (wowsims/forever, MIT, docs/evidence EV-0143)
    bool ForeverSpellRules::DamageTakenBonusAfterDoneMods() const
    {
        return true;
    }

    // intellect gives mana (StatRules::ManaFromIntellect), no spell damage or healing
    int32 ForeverSpellRules::SpellPowerFromIntellect(Player const& /*player*/) const
    {
        return 0;
    }

    int32 ForeverSpellRules::HealingPowerFromIntellect(Player const& /*player*/) const
    {
        return 0;
    }

    // vanilla (VMaNGOS Aura::HandleSchoolAbsorb): a holy shield (Power Word: Shield) grows with healing power, the mage and warlock wards
    // (Fire Ward, Frost Ward, Shadow Ward) with spell damage of their school
    bool ForeverSpellRules::AbsorbScalesWithHealing(SpellSchoolMask schoolMask) const
    {
        return (schoolMask & SPELL_SCHOOL_MASK_HOLY) != 0;
    }

    // vanilla: spell crits do 150% damage; talents such as Ice Shards or Ruin add to the 50% bonus
    int32 ForeverSpellRules::SpellCritDamage(uint32 damage) const
    {
        return damage + damage / 2;
    }

    // vanilla: heal crits heal for 150%; talents add to the 50% bonus
    int32 ForeverSpellRules::SpellCritHealingBonus(uint32 heal) const
    {
        return heal / 2;
    }

    // no spell crit suppression by target level (vanilla GetSpellCritChance has none); level only matters through the spell hit table
    float ForeverSpellRules::SpellCritSuppression(Unit const& /*victim*/, Unit const& /*caster*/) const
    {
        return 0.0f;
    }

    // WoW Forever: a player's priest heal rank keeps (32 + its MaxLevel - the caster's level) / 20 of its +healing factor,
    // at least a tenth and at most all of it; the rank's base amount stays its own. At level 60 every rank with a MaxLevel of 48 or more
    // keeps it all. Live logs: 727 points over 28 priest heal ranks, 11 to 30 November, Heal rank 4 at level 60 reading 0.555 against the
    // formula's 0.55 (wowsims/forever, MIT, docs/evidence EV-0243). Direct heals and heal ticks only: a rank with no MaxLevel (Prayer of
    // Mending) and the absorbs (Power Word: Shield) keep theirs.
    float ForeverSpellRules::HealingCoefficientFactor(Unit const& caster, SpellInfo const* spellInfo, SpellEffectInfo const& effectInfo) const
    {
        if (!caster.IsPlayer() || spellInfo->SpellFamilyName != SPELLFAMILY_PRIEST || !spellInfo->MaxLevel)
            return 1.0f;

        if (!effectInfo.IsEffect(SPELL_EFFECT_HEAL) && !effectInfo.IsAura(SPELL_AURA_PERIODIC_HEAL))
            return 1.0f;

        float const share = (32.0f + float(spellInfo->MaxLevel) - float(caster.GetLevel())) / 20.0f;
        return std::clamp(share, 0.1f, 1.0f);
    }
}
