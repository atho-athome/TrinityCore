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

#ifndef TRINITYCORE_FOREVER_STAT_RULES_H
#define TRINITYCORE_FOREVER_STAT_RULES_H

#include "StatRules.h"

namespace Trinity::Rules
{
    /// Classic 1.60 player stats (per-class agility/intellect rates, spirit regen, vanilla attack power).
    class TC_GAME_API ForeverStatRules : public StatRules
    {
    public:
        float ArmorFromStats(Player const& player) const override;
        float TotalArmor(Player const& player, float baseArmor) const override;

        float HealthFromStamina(Player const& player) const override;
        float ManaFromIntellect(Player const& player) const override;

        float BaseMeleeCritPct(Player const& player) const override;
        float BaseSpellCritPct(Player const& player) const override;
        void DodgeFromAgility(Player const& player, float& diminishing, float& nondiminishing) const override;
        float BaseDodgePct(Player const& player) const override;
        float DefenseSkillAvoidanceBonus(Player const& player) const override;

        float InnateHitChance(Player const& player, WeaponAttackType attType) const override;
        float InnateSpellHitChance(Player const& player) const override;
        float BaseExpertise(Player const& player) const override;

        float BaseAttackPower(Player const& player, bool ranged) const override;
        float AttackPowerPerDps(Player const& player) const override;
        bool AttackPowerFromStatAuras() const override;
        float AmmoDamagePerSecond(Player const& player, WeaponAttackType attType) const override;
        void FormWeaponDamage(Player const& player, SpellShapeshiftFormEntry const& form, float attackPowerMod, float& minDamage, float& maxDamage) const override;

        float HealthRegenPerTick(Player const& player, bool inCombat) const override;
        void ManaRegen(Player const& player, float& regen, float& regenInterrupted) const override;
        bool ManaRegenPctScalesFlatRegen(Player const& player) const override;
        bool ItemManaRegenStatCounts() const override;
        Optional<bool> IsManaRegenInterrupted(Player const& player) const override;
        bool RegeneratesComboPoints(Player const& player) const override;
        bool ResurrectSetsFixedPowers() const override;
        bool PowerRegenAffectedByHaste() const override;
        bool SendsUiHitModifiers() const override;
    };
}

#endif // TRINITYCORE_FOREVER_STAT_RULES_H
