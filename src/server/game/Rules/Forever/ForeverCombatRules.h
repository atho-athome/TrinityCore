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

#ifndef TRINITYCORE_FOREVER_COMBAT_RULES_H
#define TRINITYCORE_FOREVER_COMBAT_RULES_H

#include "CombatRules.h"

namespace Trinity::Rules
{
    /// Classic 1.60 combat: weapon/defense skill based attack table, vanilla rage and armor.
    class TC_GAME_API ForeverCombatRules : public CombatRules
    {
    public:
        float CreatureDodgeChance(Unit const& attacker, Unit const& victim) const override;
        float CreatureParryChance(Unit const& attacker, Unit const& victim) const override;
        float CreatureBlockChance(Unit const& attacker, Unit const& victim) const override;
        float AdjustDodgeChance(Unit const& attacker, Unit const& victim, WeaponAttackType attType, float chance) const override;
        float AdjustParryChance(Unit const& attacker, Unit const& victim, WeaponAttackType attType, float chance) const override;
        float AdjustBlockChance(Unit const& attacker, Unit const& victim, WeaponAttackType attType, float chance) const override;
        float AdjustCritChanceAgainst(Unit const& attacker, Unit const& victim, WeaponAttackType attType, float chance) const override;
        float GetMeleeMissChance(Unit const& attacker, Unit const& victim, WeaponAttackType attType, SpellInfo const* spellInfo) const override;
        float EnemyDamageMod(Unit const& attacker, Unit const& victim) const override;

        int32 GlancingChance(Unit const& attacker, Unit const& victim, WeaponAttackType attType) const override;
        int32 CrushingChance(Unit const& attacker, Unit const& victim, WeaponAttackType attType) const override;

        uint32 CalcMeleeBlockedAmount(Unit const& attacker, Unit const& victim, uint32 damage) const override;
        uint32 CalcSpellBlockedAmount(Unit const& attacker, Unit const& victim, int32 damage) const override;
        bool BlockReducesMagicSpellDamage() const override;
        float GlancingDamageMultiplier(Unit const& attacker, Unit const& victim, WeaponAttackType attType) const override;
        uint32 ArmorReducedDamage(Unit const* attacker, uint32 damage, float armor, uint8 attackerLevel) const override;

        void OnMeleeSwingRage(Unit& attacker, CalcDamageInfo& damageInfo) const override;
        void OnDamageTakenRage(Unit& victim, uint32 damageTaken) const override;
    };
}

#endif // TRINITYCORE_FOREVER_COMBAT_RULES_H
