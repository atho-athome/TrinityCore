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

#ifndef TRINITYCORE_ADMIN_UNITS_H
#define TRINITYCORE_ADMIN_UNITS_H

#include "AdminApi.h"
#include "SpellDefines.h"
#include "SpellHistory.h"

class Unit;

namespace Trinity::Admin
{
TC_GAME_API Optional<SpellCooldown> DescribeCooldown(SpellHistory::CooldownEntry const& entry, SpellHistory::TimePoint now);
TC_GAME_API Optional<SpellChargeCooldown> DescribeCharges(uint32 categoryId, SpellHistory::ChargeEntryCollection const& consumed, int32 maxCharges,
    SpellHistory::TimePoint now);
TC_GAME_API void SortAuras(std::vector<ActiveAura>& auras);
TC_GAME_API uint32 ReportedAuraSlot(uint16 slot);
TC_GAME_API int32 ReportedAuraAmount(SpellEffectValue amount);
TC_GAME_API bool IsLiveCreature(bool inWorld, bool alive);
TC_GAME_API std::vector<ActiveAura> DescribeAuras(Unit const& unit);
AdminResponse HandleGetAuras(AdminRequest const& request);
AdminResponse HandleGetCooldowns(AdminRequest const& request);
}

#endif
