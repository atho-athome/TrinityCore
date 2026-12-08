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

#ifndef TRINITYCORE_SPELL_PROVENANCE_H
#define TRINITYCORE_SPELL_PROVENANCE_H

#include "Define.h"
#include "ClassicSpellValue.h"
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

class SpellInfo;

enum class SpellLayer : uint32
{
    Unspecified = 0,
    Db2 = 1,
    Hotfix = 2,
    Serverside = 3,
    Correction = 4,
    Classic = 5
};

struct SpellLayerValue
{
    SpellLayer Layer = SpellLayer::Unspecified;
    std::string Source;
    std::string Value;
};

struct SpellInfoField
{
    std::string Name;
    std::string Value;
    SpellLayer Layer = SpellLayer::Unspecified;
    std::string Source;
    std::vector<SpellLayerValue> Below;
};

struct ClassicSpellRuntimeRows
{
    std::vector<std::pair<uint32, ClassicSpellValue::Value>> Values;
    ClassicSpellValue::Cost const* Cost = nullptr;
};

TC_GAME_API std::vector<SpellInfoField> SpellInfoFields(SpellInfo const& spell);
TC_GAME_API void AddClassicRuntimeFields(std::vector<SpellInfoField>& fields, ClassicSpellRuntimeRows const& rows, bool recorded);

class TC_GAME_API SpellProvenance
{
public:
    void Record(SpellLayer layer, std::string_view source, std::vector<SpellInfo const*> const& spells);
    void Finish();
    std::vector<SpellInfoField> Describe(SpellInfo const& spell) const;

private:
    struct Change
    {
        uint32 Field = 0;
        SpellLayer Layer = SpellLayer::Unspecified;
        uint16 Source = 0;
        bool HadPrevious = false;
        uint32 Previous = 0;
    };

    struct History
    {
        SpellLayer BaseLayer = SpellLayer::Db2;
        uint16 BaseSource = 0;
        std::vector<Change> Changes;
    };

    uint16 SourceIndex(std::string_view source);
    std::string_view SourceName(uint16 index, uint32 field) const;

    std::vector<std::string> _sources;
    std::unordered_map<uint64, std::vector<uint32>> _snapshot;
    std::unordered_map<uint64, History> _histories;
    bool _recorded = false;
};

#endif
