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

#ifndef TRINITYCORE_FOREVER_MELEE_RULES_H
#define TRINITYCORE_FOREVER_MELEE_RULES_H

#include "MeleeRules.h"

namespace Trinity::Rules
{
    /// Classic 1.60 (WoW Forever) melee rules: vanilla weapon damage, rounded melee damage, weapon skill gains, vanilla daze.
    class TC_GAME_API ForeverMeleeRules : public MeleeRules
    {
    public:
        void WeaponDamage(Player const& player, Item const& item, float& minDamage, float& maxDamage) const override;
        int32 WeaponBasedAttackPower(Player const& player, Item const& item, bool apply) const override;
        float WeaponEnchantDamagePoints(SpellItemEnchantmentEntry const& enchantment, uint8 effectIndex) const override;
        uint32 RollWeaponDamage(float minDamage, float maxDamage) const override;
        bool FormSwingTimeIsNormalizedSpeed() const override;

        float AttackPowerPerDps() const override;
        bool PetHappinessModifiesDamage() const override;
        bool FlatDamageTakenReductionCappedAtHalf() const override;
        int32 RoundMeleeDamage(float damage) const override;

        bool GainsWeaponAndDefenseSkill() const override;
        uint32 DefensiveStateDuration() const override;
        bool ParryGivesHunterState(Unit const& victim) const override;
        bool AuraKeepsDefensiveState() const override;

        bool SwingsThroughExplosiveCast() const override;
        bool PendingExtraAttacksBlockNew() const override;
        float DazeChance(Unit const& attacker, Unit const& victim) const override;

        bool EnergizeThreatTakesModifiers(SpellInfo const* spellInfo) const override;

        float StackingSpeedBonus(Unit const& unit, AuraType auraType) const override;
        int32 GhostSpeedBonusPct(Player const& player) const override;
        float CombineSpeedBonuses(float mainSpeedMod, float stackBonus, float nonStackBonus) const override;
        void ApplyCreatureSpeedRate(Unit const& unit, UnitMoveType moveType, float& speed, float& baseSpeedRate) const override;
        bool SpeedLimitCapsBeforeSlows() const override;
    };
}

#endif // TRINITYCORE_FOREVER_MELEE_RULES_H
