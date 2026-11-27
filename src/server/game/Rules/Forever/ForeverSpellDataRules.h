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

#ifndef TRINITYCORE_FOREVER_SPELL_DATA_RULES_H
#define TRINITYCORE_FOREVER_SPELL_DATA_RULES_H

#include "SpellDataRules.h"

namespace Trinity::Rules
{
    /// Classic 1.60 (WoW Forever) spell data: the classic fixups, vanilla diminishing returns, flat base points.
    class TC_GAME_API ForeverSpellDataRules : public SpellDataRules
    {
    public:
        bool ClassicSpellData() const override;
        bool ClassicDiminishing() const override;

        bool UsesFlatBasePoints(SpellInfo const& spellInfo, SpellEffectInfo const& effectInfo, WorldObject const* caster) const override;
        bool GameObjectSpellsUseOwnerLevel() const override;
        bool AddsRangedSlotCastTime() const override;

        bool TraitAchievementsAccountWide() const override;
        bool CapsTraitCurrencyAtSourcedMax() const override;
    };
}

#endif // TRINITYCORE_FOREVER_SPELL_DATA_RULES_H
