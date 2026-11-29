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

#ifndef TRINITYCORE_FOREVER_SPELL_MECHANICS_RULES_H
#define TRINITYCORE_FOREVER_SPELL_MECHANICS_RULES_H

#include "SpellMechanicsRules.h"

namespace Trinity::Rules
{
    /// Classic 1.60 (WoW Forever) spell mechanics.
    class TC_GAME_API ForeverSpellMechanicsRules : public SpellMechanicsRules
    {
    public:
        bool AutoShotHasWindup() const override;
        bool WandShootHasWindup() const override;
        bool InFlightAutoRepeatShotLands() const override;
        bool PushbackHasHitLimit() const override;
        float PushbackReduction(Unit const* caster, float modifiedBase) const override;
        bool GlobalCooldownScalesWithHaste() const override;
        bool CorruptedMindFizzlesHeals() const override;
        bool EnforcesCombatResurrectionLimit() const override;
        bool AllowsReleaseDuringEncounter() const override;
        bool EncounterResetEndsEncounter() const override;
        bool CasterStatesCheckedIndependently() const override;
        bool TrapSpellsSkipRangeCheck() const override;
        bool ChargePathLimitedByRealLength() const override;
        bool OnHoldCooldownAlwaysReplaced() const override;
        bool NoInitialThreatSpellsThreaten() const override;

        bool BlockedHitPaysFullPowerCost() const override;
        bool PaysPowerCostOnMiss(SpellPowerCost& cost) const override;
        bool SpendsComboPointsAfterEffects() const override;
        bool OnlySpentManaStartsFiveSecondRule() const override;
        bool ComboPointsBelongToOneTarget() const override;
        bool PowerGainThreatTakesModifiers(SpellInfo const* spellInfo) const override;
        bool WarriorComboPointIsOverpowerWindow() const override;

        bool ShieldAbilitiesSkipWeaponProcs() const override;
        bool TemporaryEnchantsIgnoreItemLevel() const override;
        bool TemporaryEnchantDurationAndChargesFromSpell() const override;
        bool PetSpellLearningChecksRankAndFamily() const override;
        int32 FishingBiteEndSeconds(int32 channelDurationMs) const override;
        bool RangedShotsUseAmmo() const override;
        bool HunterPetsTeachWildSpells() const override;
        bool EmptyPickPocketSendsLootError() const override;
        bool SkinningIgnoresMissingContentTuning() const override;

        uint32 MoonkinFormPassiveSpell() const override;
        bool UnchainedRanksDoNotStack() const override;
        bool ExtraAttackProcsBlockEachOther() const override;
        float PPMChance(uint32 speedMs, float ppm) const override;
        bool PPMOnSpellsUsesCastTime() const override;
        bool PPMOnHitTakenUsesAttackerSpeed() const override;
        bool PPMOnNonDamageSpells() const override;
        bool DispelImmunityMatchesDispelMask() const override;
        bool UncrittableTicksIgnoreCritTaken() const override;
        bool GroundInterruptSparesNewAuras() const override;
        uint32 DiminishingResetMs() const override;
    };
}

#endif // TRINITYCORE_FOREVER_SPELL_MECHANICS_RULES_H
