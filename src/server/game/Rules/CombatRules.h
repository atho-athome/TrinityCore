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

#ifndef TRINITYCORE_COMBAT_RULES_H
#define TRINITYCORE_COMBAT_RULES_H

#include "Define.h"

namespace Trinity::Rules
{
    /// Melee and spell attack table, avoidance chances, glancing/crushing/block, rage, armor mitigation.
    /// Implementations: Rules/Forever/ForeverCombatRules.cpp (Classic 1.60 rules) and Rules/Retail/RetailCombatRules.cpp (upstream rules).
    /// Methods are const and keep no state: they are called from every map thread.
    class TC_GAME_API CombatRules
    {
    public:
        virtual ~CombatRules() = default;
    };
}

#endif // TRINITYCORE_COMBAT_RULES_H
