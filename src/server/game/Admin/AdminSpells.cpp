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

#include "AdminSpells.h"
#include "SpellInfo.h"
#include "SpellMgr.h"

namespace Trinity::Admin
{
bool SpellProvenanceRecorded()
{
    return sSpellMgr->GetSpellProvenance() != nullptr;
}

std::vector<SpellInfoField> DescribeSpellFields(SpellInfo const& spell)
{
    SpellProvenance const* provenance = sSpellMgr->GetSpellProvenance();
    std::vector<SpellInfoField> fields = provenance ? provenance->Describe(spell) : SpellInfoFields(spell);

    ClassicSpellRuntimeRows rows;
    uint32 valueSpellId = sSpellMgr->GetClassicValueSpellId(spell.Id);
    if (ClassicSpellValue::AppliesToSpell(valueSpellId))
        for (SpellEffectInfo const& effect : spell.GetEffects())
            if (ClassicSpellValue::Value const* value = sSpellMgr->GetClassicSpellValue(valueSpellId, effect.EffectIndex))
                rows.Values.emplace_back(uint32(effect.EffectIndex), *value);
    if (ClassicSpellValue::AppliesToSpell(spell.Id))
        rows.Cost = sSpellMgr->GetClassicSpellCost(spell.Id);
    AddClassicRuntimeFields(fields, rows, provenance != nullptr);
    return fields;
}

AdminResponse HandleGetSpellInfo(AdminRequest const& request)
{
    GetSpellInfoRequest const& wanted = request.GetSpellInfo;
    GetSpellInfoResponse response{ .SpellId = wanted.SpellId, .Difficulty = wanted.Difficulty, .ProvenanceRecorded = SpellProvenanceRecorded() };

    SpellInfo const* spell = sSpellMgr->GetSpellInfo(wanted.SpellId, Difficulty(wanted.Difficulty));
    if (!spell)
        return { .RequestId = request.Context.RequestId, .Result = std::move(response) };

    response.Found = true;
    response.Difficulty = uint32(spell->Difficulty);
    response.Fields = DescribeSpellFields(*spell);
    return { .RequestId = request.Context.RequestId, .Result = std::move(response) };
}
}
