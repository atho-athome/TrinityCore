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

#ifndef TRINITYCORE_RESIST_RULES_H
#define TRINITYCORE_RESIST_RULES_H

#include "Define.h"

class SpellInfo;
class Unit;
class WorldObject;
enum class ClassicResistRoll : uint8;
enum SpellSchoolMask : uint32;

namespace Trinity::Rules
{
    /// Spell hit chance and magic resistance: the spell hit table (WorldObject::MagicSpellHitResult), the average resist of a target
    /// (Unit::CalculateAverageResistReduction) and the partial resist roll (Unit::CalcSpellResistedDamage, Unit::CalcSpellPiercingBonusDamage).
    /// Implementations: Rules/Forever/ForeverResistRules.cpp (Classic 1.60 rules) and Rules/Retail/RetailResistRules.cpp (upstream rules).
    /// Methods are const and keep no state: they are called from every map thread.
    class TC_GAME_API ResistRules
    {
    public:
        virtual ~ResistRules() = default;

        // Spell hit table

        /// true if a spell with SPELL_ATTR3_ALWAYS_HIT never misses (no minimum miss chance either)
        virtual bool AlwaysHitSpellsNeverMiss() const = 0;
        /// base hit chance in percent of a spell against a target levelDiff levels above the caster (negative: below)
        virtual float BaseSpellHitChance(int32 levelDiff, bool victimIsPlayer) const = 0;
        /// true if a binary spell is resisted whole in the hit roll, with the target's average resist as the chance
        virtual bool BinarySpellsResistInHitRoll() const = 0;
        /// the final spell hit chance in percent, kept inside the ruleset's bounds
        virtual float ClampSpellHitChance(float hitChance) const = 0;
        /// true if SPELL_AURA_ALLOW_BLOCKING_SPELLS lets the target block damaging spells from the front with its melee block chance
        virtual bool AuraAllowsBlockingSpells() const = 0;

        // Resistance

        /// the target's average resist against the caster: a fraction (forever) or the raw resistance (retail).
        /// May be negative when the ruleset lets spell penetration go past the target's resistance.
        virtual float SignedAverageResist(WorldObject const* caster, SpellSchoolMask schoolMask, Unit const& victim, SpellInfo const* spellInfo) const = 0;
        /// false if a hit or tick of this spell takes no partial resist at all
        virtual bool TakesPartialResist(SpellInfo const* spellInfo, ClassicResistRoll resistRoll) const = 0;
        /// share of the average resist a hit or tick meets (1 = all of it)
        virtual float ResistShare(SpellInfo const* spellInfo, bool periodicTick, ClassicResistRoll resistRoll) const = 0;
        /// damage taken off by a partial resist roll of the given tenths, before resist ignoring auras
        virtual float ResistedDamage(uint32 damage, uint32 tenths) const = 0;
        /// true if a negative average resist (spell penetration past the target's resistance) adds bonus damage in tenths
        virtual bool NegativeResistAddsDamage() const = 0;
        /// true if this hit or tick can take that bonus (only asked when NegativeResistAddsDamage is true)
        virtual bool TakesPiercingBonus(SpellInfo const* spellInfo, bool periodicTick, ClassicResistRoll resistRoll) const = 0;
    };
}

#endif // TRINITYCORE_RESIST_RULES_H
