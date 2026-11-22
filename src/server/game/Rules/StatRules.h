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

#ifndef TRINITYCORE_STAT_RULES_H
#define TRINITYCORE_STAT_RULES_H

#include "Define.h"

namespace Trinity::Rules
{
    /// Player stats derived from attributes: base crit/dodge, crit from agility/intellect, regen, attack power, health/mana from stamina/intellect.
    /// Implementations: Rules/Forever/ForeverStatRules.cpp (Classic 1.60 rules) and Rules/Retail/RetailStatRules.cpp (upstream rules).
    /// Methods are const and keep no state: they are called from every map thread.
    class TC_GAME_API StatRules
    {
    public:
        virtual ~StatRules() = default;
    };
}

#endif // TRINITYCORE_STAT_RULES_H
