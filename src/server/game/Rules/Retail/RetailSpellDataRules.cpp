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

#include "RetailSpellDataRules.h"

namespace Trinity::Rules
{
    bool RetailSpellDataRules::ClassicSpellData() const
    {
        return false;
    }

    bool RetailSpellDataRules::ClassicDiminishing() const
    {
        return false;
    }

    bool RetailSpellDataRules::UsesFlatBasePoints(SpellInfo const& /*spellInfo*/, SpellEffectInfo const& /*effectInfo*/, WorldObject const* /*caster*/) const
    {
        // an effect with an expected stat always scales with it
        return false;
    }

    bool RetailSpellDataRules::GameObjectSpellsUseOwnerLevel() const
    {
        return false;
    }

    bool RetailSpellDataRules::AddsRangedSlotCastTime() const
    {
        return false;
    }

    bool RetailSpellDataRules::TraitAchievementsAccountWide() const
    {
        return false;
    }

    bool RetailSpellDataRules::CapsTraitCurrencyAtSourcedMax() const
    {
        return false;
    }
}
