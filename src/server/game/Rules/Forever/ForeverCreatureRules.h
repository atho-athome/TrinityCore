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

#ifndef TRINITYCORE_FOREVER_CREATURE_RULES_H
#define TRINITYCORE_FOREVER_CREATURE_RULES_H

#include "CreatureRules.h"

namespace Trinity::Rules
{
    /// Classic 1.60 (WoW Forever) creature and pet rules.
    class TC_GAME_API ForeverCreatureRules : public CreatureRules
    {
    public:
        uint32 RespawnDelay(Creature const& creature) const override;
        bool OnlyFactionAlignedCreaturesArePvP() const override;
        uint8 TalentResetMinLevel() const override;
        void BaseWeaponDamage(float baseDamage, float& minDamage, float& maxDamage) const override;
        float AttackPowerDamage(float attackPower, float baseAttackPower) const override;
        bool PlayerTotemsTakePlayerLevel() const override;
        bool AIScriptFixes() const override;
        bool RespawnWaitsForCorpse() const override;
        bool FleeStepsInWorldAngle() const override;

        bool PetsScaleWithOwner() const override;
        float PetAttackPowerPerDps() const override;
        bool PetsShareOwnerGear() const override;
        bool SpawnDefensiveFlagSetsDefensive() const override;
        bool ResumesMovementOnInteractionClose() const override;
        bool PetsLoadWithFullFocus() const override;
        bool PetFormationFollow() const override;
        bool PetsKeepCreatureAttackSpeed() const override;
        bool HunterPetHappinessAndLoyalty() const override;
        bool PetsCatchUpWithOwner() const override;
        bool PetMoveToActsAsStay() const override;
        bool HunterPetFollowPosition() const override;
        bool HunterPetScaleOverWholeLevelRange() const override;
        bool LoadsNewestUnslottedPet() const override;
        bool PetCatchUpSpeedHysteresis() const override;
    };
}

#endif // TRINITYCORE_FOREVER_CREATURE_RULES_H
