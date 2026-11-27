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

#ifndef TRINITYCORE_MELEE_RULES_H
#define TRINITYCORE_MELEE_RULES_H

#include "Define.h"

class Item;
class Player;
class Unit;
struct SpellItemEnchantmentEntry;
enum AuraType : uint32;
enum UnitMoveType : uint8;

namespace Trinity::Rules
{
    /// Melee and physical combat outside the attack table: weapon damage, melee damage modifiers and rounding, weapon and defense skill
    /// gains, reactive states (dodge/parry/block windows), daze, extra attacks, threat from gained power, movement speed.
    /// Implementations: Rules/Forever/ForeverMeleeRules.cpp (Classic 1.60 rules) and Rules/Retail/RetailMeleeRules.cpp (upstream rules).
    /// Methods are const and keep no state: they are called from every map thread.
    class TC_GAME_API MeleeRules
    {
    public:
        virtual ~MeleeRules() = default;

        // Weapon damage

        /// attack power from the equipped weapon's damage per second that abilities use (Player::SetMainHandWeaponAttackPower...)
        virtual int32 WeaponBasedAttackPower(Player const& player, Item const& item, bool apply) const = 0;
        /// points a weapon damage or totem enchant effect adds (Player::UpdateDamageDoneMods)
        virtual float WeaponEnchantDamagePoints(SpellItemEnchantmentEntry const& enchantment, uint8 effectIndex) const = 0;
        /// a swing's damage rolled from the weapon damage range (Unit::CalculateDamage), min <= max, both >= 0
        virtual uint32 RollWeaponDamage(float minDamage, float maxDamage) const = 0;
        /// true if in a feral form a normalized attack uses the form's swing time too (Unit::GetAPMultiplier)
        virtual bool FormSwingTimeIsNormalizedSpeed() const = 0;

        // Melee damage modifiers

        /// attack power per 1 damage per second of a melee or ranged ability's attack power bonus, for every unit (Unit::MeleeDamageBonusDone)
        virtual float AttackPowerPerDps() const = 0;
        /// true: a flat damage taken reduction takes at most half of a melee hit; false: a hit smaller than it does nothing
        virtual bool FlatDamageTakenReductionCappedAtHalf() const = 0;
        /// whole damage of a melee hit after its done or taken modifiers; 0 for anything not above 0
        virtual int32 RoundMeleeDamage(float damage) const = 0;

        // Skills and reactive states

        /// true if a player's weapon skill and defense rise in melee (Player::UpdateCombatSkills)
        virtual bool GainsWeaponAndDefenseSkill() const = 0;
        /// milliseconds the defensive state (AURA_STATE_DEFENSIVE: Revenge, Riposte...) lasts after a dodge, parry or block
        virtual uint32 DefensiveStateDuration() const = 0;
        /// true if this victim's parry gives AURA_STATE_DEFENSIVE_2 (hunter Counterattack) instead of AURA_STATE_DEFENSIVE
        virtual bool ParryGivesHunterState(Unit const& victim) const = 0;
        /// true if an aura that gives AURA_STATE_DEFENSIVE keeps the state when the reactive timer runs out
        virtual bool AuraKeepsDefensiveState() const = 0;
        /// true if removing an aura that gives AURA_STATE_DEFENSIVE keeps the state while the reactive timer (REACTIVE_DEFENSE) runs
        virtual bool ReactiveTimerKeepsDefensiveState() const = 0;

        // Melee swing

        /// true if the swing keeps running while the unit throws an explosive (Unit::IsClassicExplosiveCast)
        virtual bool SwingsThroughExplosiveCast() const = 0;
        /// true if extra attacks still pending block new ones (Unit::AddExtraAttacks)
        virtual bool PendingExtraAttacksBlockNew() const = 0;
        /// chance in percent that a creature's melee hit from behind dazes the victim
        virtual float DazeChance(Unit const& attacker, Unit const& victim) const = 0;
        /// true if the melee range height check measures between the units' bodies (the collision heights are taken off the height
        /// difference); false: between their feet
        virtual bool MeleeRangeHeightFromBodies() const = 0;
        /// true if a nearby target picked to switch to (Unit::SelectNearbyTarget) must be a valid attack target
        virtual bool NearbyTargetsMustBeAttackable() const = 0;

        // Movement speed (Unit::UpdateSpeed)

        /// bonus in percent of the auras of a stacking speed aura type
        virtual float StackingSpeedBonus(Unit const& unit, AuraType auraType) const = 0;
        /// extra ghost speed in percent a player has from rules outside the ghost aura (0: none)
        virtual int32 GhostSpeedBonusPct(Player const& player) const = 0;
        /// speed rate from the main speed aura and the larger of the stacking and non-stacking bonus (percent)
        virtual float CombineSpeedBonuses(float mainSpeedMod, float stackBonus, float nonStackBonus) const = 0;
        /// applies creature_template.speed_run to the speed (run, run back, swim, flight) and gives the base rate SPELL_AURA_SPEED_LIMIT_MIN_PCT is a percent of
        virtual void ApplyCreatureSpeedRate(Unit const& unit, UnitMoveType moveType, float& speed, float& baseSpeedRate) const = 0;
        /// true: SPELL_AURA_SPEED_LIMIT_MAX caps the speed before slows; false: it caps the final speed
        virtual bool SpeedLimitCapsBeforeSlows() const = 0;
    };
}

#endif // TRINITYCORE_MELEE_RULES_H
