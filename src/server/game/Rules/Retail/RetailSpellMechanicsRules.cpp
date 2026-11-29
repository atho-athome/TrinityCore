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

#include "RetailSpellMechanicsRules.h"
#include "Random.h"
#include "SpellAuraDefines.h"
#include "SpellInfo.h"
#include "Unit.h"
#include <cmath>

namespace Trinity::Rules
{
    bool RetailSpellMechanicsRules::AutoShotHasWindup() const
    {
        return false;
    }

    bool RetailSpellMechanicsRules::WandShootHasWindup() const
    {
        return false;
    }

    bool RetailSpellMechanicsRules::InFlightAutoRepeatShotLands() const
    {
        return false;
    }

    bool RetailSpellMechanicsRules::PushbackHasHitLimit() const
    {
        return true;                                        // Spells may only be delayed twice
    }

    float RetailSpellMechanicsRules::PushbackReduction(Unit const* caster, float modifiedBase) const
    {
        // a fixed reduction: the mods and auras add up and take that percent off the delay
        return modifiedBase + (caster->GetTotalAuraModifier(SPELL_AURA_REDUCE_PUSHBACK) - 100.0f);
    }

    bool RetailSpellMechanicsRules::GlobalCooldownScalesWithHaste() const
    {
        return true;
    }

    bool RetailSpellMechanicsRules::CorruptedMindFizzlesHeals() const
    {
        return false;
    }

    bool RetailSpellMechanicsRules::EnforcesCombatResurrectionLimit() const
    {
        return true;
    }

    bool RetailSpellMechanicsRules::AllowsReleaseDuringEncounter() const
    {
        return false;
    }

    bool RetailSpellMechanicsRules::EncounterResetEndsEncounter() const
    {
        return false;
    }

    bool RetailSpellMechanicsRules::CasterStatesCheckedIndependently() const
    {
        return false;
    }

    bool RetailSpellMechanicsRules::TrapSpellsSkipRangeCheck() const
    {
        return false;
    }

    bool RetailSpellMechanicsRules::ChargePathLimitedByRealLength() const
    {
        return false;
    }

    bool RetailSpellMechanicsRules::OnHoldCooldownAlwaysReplaced() const
    {
        return false;
    }

    bool RetailSpellMechanicsRules::NoInitialThreatSpellsThreaten() const
    {
        return false;
    }

    bool RetailSpellMechanicsRules::BlockedHitPaysFullPowerCost() const
    {
        return false;
    }

    bool RetailSpellMechanicsRules::PaysPowerCostOnMiss(SpellPowerCost& /*cost*/) const
    {
        return true;
    }

    bool RetailSpellMechanicsRules::SpendsComboPointsAfterEffects() const
    {
        return false;
    }

    bool RetailSpellMechanicsRules::OnlySpentManaStartsFiveSecondRule() const
    {
        return false;
    }

    bool RetailSpellMechanicsRules::ComboPointsBelongToOneTarget() const
    {
        return false;
    }

    bool RetailSpellMechanicsRules::PowerGainThreatTakesModifiers(SpellInfo const* /*spellInfo*/) const
    {
        return false;
    }

    bool RetailSpellMechanicsRules::WarriorComboPointIsOverpowerWindow() const
    {
        return false;
    }

    bool RetailSpellMechanicsRules::ShieldAbilitiesSkipWeaponProcs() const
    {
        return false;
    }

    bool RetailSpellMechanicsRules::TemporaryEnchantsIgnoreItemLevel() const
    {
        return false;
    }

    bool RetailSpellMechanicsRules::TemporaryEnchantDurationAndChargesFromSpell() const
    {
        return false;
    }

    bool RetailSpellMechanicsRules::PetSpellLearningChecksRankAndFamily() const
    {
        return false;
    }

    int32 RetailSpellMechanicsRules::FishingBiteEndSeconds(int32 /*channelDurationMs*/) const
    {
        int32 lastSec = 0;
        switch (urand(0, 2))
        {
            case 0: lastSec =  3; break;
            case 1: lastSec =  7; break;
            case 2: lastSec = 13; break;
        }
        return lastSec;
    }

    bool RetailSpellMechanicsRules::RangedShotsUseAmmo() const
    {
        return false;
    }

    bool RetailSpellMechanicsRules::HunterPetsTeachWildSpells() const
    {
        return false;
    }

    bool RetailSpellMechanicsRules::EmptyPickPocketSendsLootError() const
    {
        return false;
    }

    bool RetailSpellMechanicsRules::SkinningIgnoresMissingContentTuning() const
    {
        return false;
    }

    uint32 RetailSpellMechanicsRules::MoonkinFormPassiveSpell() const
    {
        return 0;
    }

    bool RetailSpellMechanicsRules::UnchainedRanksDoNotStack() const
    {
        return false;
    }

    bool RetailSpellMechanicsRules::ExtraAttackProcsBlockEachOther() const
    {
        return false;
    }

    float RetailSpellMechanicsRules::PPMChance(uint32 speedMs, float ppm) const
    {
        return std::floor((speedMs * ppm) / 600.0f);       // result is chance in percents (probability = Speed_in_sec * (PPM / 60))
    }

    bool RetailSpellMechanicsRules::PPMOnSpellsUsesCastTime() const
    {
        return false;
    }

    bool RetailSpellMechanicsRules::PPMOnHitTakenUsesAttackerSpeed() const
    {
        return false;
    }

    bool RetailSpellMechanicsRules::PPMOnNonDamageSpells() const
    {
        return false;
    }

    bool RetailSpellMechanicsRules::DispelImmunityMatchesDispelMask() const
    {
        return false;
    }

    bool RetailSpellMechanicsRules::UncrittableTicksIgnoreCritTaken() const
    {
        return false;
    }

    bool RetailSpellMechanicsRules::GroundInterruptSparesNewAuras() const
    {
        return false;
    }

    // upstream: 18 seconds
    uint32 RetailSpellMechanicsRules::DiminishingResetMs() const
    {
        return 18000;
    }
}
