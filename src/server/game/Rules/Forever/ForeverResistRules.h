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

#ifndef TRINITYCORE_FOREVER_RESIST_RULES_H
#define TRINITYCORE_FOREVER_RESIST_RULES_H

#include "ResistRules.h"

namespace Trinity::Rules
{
    /// Classic 1.60 (WoW Forever) spell hit and resist rules.
    class TC_GAME_API ForeverResistRules : public ResistRules
    {
    public:
        bool AlwaysHitSpellsNeverMiss() const override;
        float BaseSpellHitChance(int32 levelDiff, bool victimIsPlayer) const override;
        bool BinarySpellsResistInHitRoll() const override;
        float ClampSpellHitChance(float hitChance) const override;
        bool AuraAllowsBlockingSpells() const override;

        float SignedAverageResist(WorldObject const* caster, SpellSchoolMask schoolMask, Unit const& victim, SpellInfo const* spellInfo) const override;
        bool TakesPartialResist(SpellInfo const* spellInfo, ClassicResistRoll resistRoll) const override;
        float ResistShare(SpellInfo const* spellInfo, bool periodicTick, ClassicResistRoll resistRoll) const override;
        float ResistedDamage(uint32 damage, uint32 tenths) const override;
        bool NegativeResistAddsDamage() const override;
        bool TakesPiercingBonus(SpellInfo const* spellInfo, bool periodicTick, ClassicResistRoll resistRoll) const override;
    };
}

#endif // TRINITYCORE_FOREVER_RESIST_RULES_H
