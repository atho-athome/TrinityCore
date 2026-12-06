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

#include "RetailCreatureRules.h"
#include "Creature.h"

namespace Trinity::Rules
{
    uint32 RetailCreatureRules::RespawnDelay(Creature const& creature) const
    {
        return creature.GetRespawnDelay();
    }

    bool RetailCreatureRules::OnlyFactionAlignedCreaturesArePvP() const
    {
        return false;
    }

    uint8 RetailCreatureRules::TalentResetMinLevel() const
    {
        return 15;
    }

    void RetailCreatureRules::BaseWeaponDamage(float baseDamage, float& minDamage, float& maxDamage) const
    {
        minDamage = baseDamage;
        maxDamage = baseDamage * 1.5f;
    }

    float RetailCreatureRules::AttackPowerDamage(float attackPower, float /*baseAttackPower*/) const
    {
        return attackPower / 3.5f;
    }

    bool RetailCreatureRules::PlayerTotemsTakePlayerLevel() const
    {
        return false;
    }

    bool RetailCreatureRules::AIScriptFixes() const
    {
        return false;
    }

    bool RetailCreatureRules::RespawnWaitsForCorpse() const
    {
        return false;
    }

    bool RetailCreatureRules::FleeStepsInWorldAngle() const
    {
        return false;
    }

    // hunter and warlock pets get a share of their owner's stamina, intellect, resistances, armor and attack or spell power
    bool RetailCreatureRules::PetsScaleWithOwner() const
    {
        return true;
    }

    float RetailCreatureRules::PetAttackPowerPerDps() const
    {
        return 3.5f;
    }

    // every pet and guardian swings at BASE_ATTACK_TIME
    bool RetailCreatureRules::PetsKeepCreatureAttackSpeed() const
    {
        return false;
    }

    bool RetailCreatureRules::HunterPetHappinessAndLoyalty() const
    {
        return false;
    }

    bool RetailCreatureRules::PetsCatchUpWithOwner() const
    {
        return false;
    }

    bool RetailCreatureRules::PetMoveToActsAsStay() const
    {
        return false;
    }

    bool RetailCreatureRules::HunterPetFollowPosition() const
    {
        return false;
    }

    bool RetailCreatureRules::HunterPetScaleOverWholeLevelRange() const
    {
        return false;
    }

    bool RetailCreatureRules::LoadsNewestUnslottedPet() const
    {
        return false;
    }

    bool RetailCreatureRules::PetCatchUpSpeedHysteresis() const
    {
        return false;
    }

    bool RetailCreatureRules::PetsShareOwnerGear() const
    {
        return false;
    }

    bool RetailCreatureRules::SpawnDefensiveFlagSetsDefensive() const
    {
        return false;
    }

    bool RetailCreatureRules::ResumesMovementOnInteractionClose() const
    {
        return false;
    }

    bool RetailCreatureRules::PetsLoadWithFullFocus() const
    {
        return false;
    }

    bool RetailCreatureRules::PetFormationFollow() const
    {
        return false;
    }
}
