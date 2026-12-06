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

#ifndef TRINITYCORE_CREATURE_RULES_H
#define TRINITYCORE_CREATURE_RULES_H

#include "Define.h"

class Creature;

namespace Trinity::Rules
{
    /// Creature and pet rules: creature respawn times and damage (Creature), summon levels (TempSummon), pet stats and attack speed
    /// (Guardian, Pet) and hunter pet happiness and loyalty (Pet).
    /// Implementations: Rules/Forever/ForeverCreatureRules.cpp (Classic 1.60 rules) and Rules/Retail/RetailCreatureRules.cpp (upstream rules).
    /// Methods are const and keep no state: they are called from every map thread.
    class TC_GAME_API CreatureRules
    {
    public:
        virtual ~CreatureRules() = default;

        // Creatures

        /// the respawn time of a creature in seconds (Creature::GetEffectiveRespawnDelay), from its spawn's respawn delay
        virtual uint32 RespawnDelay(Creature const& creature) const = 0;
        /// true if a creature whose faction template has FACTION_TEMPLATE_FLAG_PVP is PvP flagged only when the faction is Alliance or Horde aligned
        virtual bool OnlyFactionAlignedCreaturesArePvP() const = 0;
        /// the lowest player level a class trainer resets talents for
        virtual uint8 TalentResetMinLevel() const = 0;
        /// a creature's weapon damage range from its base damage for its level (Creature::UpdateLevelDependantStats)
        virtual void BaseWeaponDamage(float baseDamage, float& minDamage, float& maxDamage) const = 0;
        /// damage a creature's attack power adds to a hit, before the attack type's variance (Creature::CalculateMinMaxDamage);
        /// baseAttackPower is the creature's own attack power for its level
        virtual float AttackPowerDamage(float attackPower, float baseAttackPower) const = 0;
        /// true if a player's totem always has its player's level, whatever level range its creature has
        virtual bool PlayerTotemsTakePlayerLevel() const = 0;
        /// true if the AI scripts take the fork's fixes: an escort's last node is found by node id, SmartAI StopFollow gives its credit,
        /// a SmartScript area trigger quest fills its ObjectID -1 objective, PlayerRange minDist 0 means no minimum, FARTHEST honours
        /// minDist, FRIENDLY_HEALTH_PCT needs the creature engaged and an instant timed action list called from a list runs inline
        virtual bool AIScriptFixes() const = 0;
        /// true if a creature does not respawn while its corpse is still there, and a respawn removes the corpse first
        virtual bool RespawnWaitsForCorpse() const = 0;
        /// true if a fleeing unit picks its next step as a world angle (away from the attacker when near, back toward it when far,
        /// ClassicFleeAngle.h); false: the angle is taken relative to its facing
        virtual bool FleeStepsInWorldAngle() const = 0;

        // Pets

        /// true if pets get a share of their owner's stats: stamina and intellect, resistances, armor, a hunter's attack power,
        /// a warlock's fire or shadow damage
        virtual bool PetsScaleWithOwner() const = 0;
        /// attack power per 1 damage per second of a pet or guardian (Guardian::UpdateDamagePhysical)
        virtual float PetAttackPowerPerDps() const = 0;
        /// true if a pet shares its owner's gear stats through its owner scaling aura (Classic.PetGearScaling: hit, crit, expertise, haste)
        virtual bool PetsShareOwnerGear() const = 0;
        // CREATURE_STATIC_FLAG_2_SPAWN_DEFENSIVE puts the creature into defensive react state
        virtual bool SpawnDefensiveFlagSetsDefensive() const = 0;
        // a creature stopped by gossip/interaction resumes its movement when the interaction is closed
        virtual bool ResumesMovementOnInteractionClose() const = 0;
        // focus using pets are loaded with full focus
        virtual bool PetsLoadWithFullFocus() const = 0;
        // pets follow their owner in an exact formation slot (with target velocity lookahead)
        virtual bool PetFormationFollow() const = 0;
        /// true if pets and guardians swing at their creature's attack speed (a hunter pet: 2.0 s plus the Faster / Slower Attack passive
        /// of its wild speed) instead of 2.0 s for all
        virtual bool PetsKeepCreatureAttackSpeed() const = 0;
        /// true if hunter pets have happiness (fed with Feed Pet), loyalty levels and training points
        virtual bool HunterPetHappinessAndLoyalty() const = 0;
        /// true if a pet out of its owner's sight is set down next to the owner, or put away while the owner travels, instead of dismissed
        virtual bool PetsCatchUpWithOwner() const = 0;
        /// true if the Move To command holds a pet at its spot like Stay (CharmInfo::HasStayCommand)
        virtual bool PetMoveToActsAsStay() const = 0;
        /// true if a hunter pet follows at half the pet follow angle and Call Pet places it at its follow position
        virtual bool HunterPetFollowPosition() const = 0;
        /// true if a hunter pet's family scale grows over MinScaleLevel..MaxScaleLevel; false: the level past MinScaleLevel is divided
        /// by MaxScaleLevel
        virtual bool HunterPetScaleOverWholeLevelRange() const = 0;
        /// true if loading an unslotted pet by entry takes the one saved last; false: the first one found
        virtual bool LoadsNewestUnslottedPet() const = 0;
        /// true if a pet's catch-up speed is only sent again when it changed enough to matter (Unit::UpdateSpeed)
        virtual bool PetCatchUpSpeedHysteresis() const = 0;
    };
}

#endif // TRINITYCORE_CREATURE_RULES_H
