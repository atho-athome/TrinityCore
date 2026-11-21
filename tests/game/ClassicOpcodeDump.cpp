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

// Classic opcode dump: what the server sends a Classic 1.60.1 client, and where each client message lands, for every Classic
// build that has a build_info row (sql/custom/auth, sql/base/auth_database.sql). Everything is keyed by NAME, never by the core
// number, so an upstream renumbering of the retail opcodes shows up as a difference here unless the Classic layer follows it.
//
//   S <build> <SMSG name> 0x<number sent to the client> [blocked] [stub=<bytes>]
//   C <build> 0x<Classic client number> <CMSG name the core handles it as>
//
// The reference is tests/game/data/ClassicOpcodeReference.txt. Regenerate it (only when a Classic number really changed) with
//   CLASSIC_OPCODE_DUMP_OUT=<file> tests "[ClassicOpcodeDump]"
// once per test case (each needs its own process, see below) and concatenate the two outputs.
//
// Housing (retail groups 0x32, 0x55, 0x59) does not exist in Classic; upstream renames and removes messages there (12.1.5:
// CMSG_HOUSING_DECOR_SET_PET -> ..._SET_BATTLE_PET, SMSG_HOUSING_DECOR_DRAW_SERVER_LIGHTING_DEBUG_SPHERES_RESPONSE removed), so lines of
// housing messages are not compared.
//
// The group shift (Classic.OpcodeGroupShift) is read once per process, so each test case needs its own process: ctest runs every
// test case on its own (catch_discover_tests). Run by hand in one process, the second test case is skipped.

#include "tc_catch2.h"

#include "ClassicOpcodes.h"
#include "Config.h"
#include "Opcodes.h"
#include <boost/filesystem.hpp>
#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <map>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace
{
namespace fs = boost::filesystem;

std::vector<uint32> SupportedClassicBuilds()
{
    std::set<uint32> builds;
    std::regex const row(R"(\((7\d{4})\s*,\s*1\s*,\s*60\s*,)");
    std::vector<fs::path> files;
    fs::path const source(TC_SOURCE_DIR);
    for (fs::directory_iterator itr(source / "sql" / "custom" / "auth"), end; itr != end; ++itr)
        if (itr->path().extension() == ".sql")
            files.push_back(itr->path());
    files.push_back(source / "sql" / "base" / "auth_database.sql");
    for (fs::path const& file : files)
    {
        std::ifstream in(file.string());
        std::stringstream text;
        text << in.rdbuf();
        std::string const content = text.str();
        for (std::sregex_iterator m(content.begin(), content.end(), row), end; m != end; ++m)
            builds.insert(uint32(std::stoul((*m)[1].str())));
    }
    return { builds.begin(), builds.end() };
}

std::string Hex(uint32 value)
{
    char buf[16];
    snprintf(buf, sizeof(buf), "0x%06X", value);
    return buf;
}

// every registered opcode, by walking all numbers the array index function accepts
template <typename Opcode>
std::vector<std::pair<Opcode, std::string>> AllOpcodes()
{
    std::vector<std::pair<Opcode, std::string>> result;
    for (uint32 group = 0; group <= 0xFF; ++group)
        for (uint32 index = 0; index <= 0xFFFF; ++index)
        {
            Opcode const opcode = Opcode((group << 16) | index);
            if (!opcodeTable.IsValid(opcode))
                continue;
            if (auto const* handler = opcodeTable[opcode])
                result.emplace_back(opcode, handler->Name);
        }
    return result;
}

// lines keyed by "S <build> <name>" / "C <build> <number>", value = the whole line
std::map<std::string, std::string> Dump(std::vector<uint32> const& builds)
{
    std::map<std::string, std::string> lines;
    auto const servers = AllOpcodes<OpcodeServer>();
    std::map<uint32, std::string> clientNames;
    for (auto const& [opcode, name] : AllOpcodes<OpcodeClient>())
        clientNames[uint32(opcode)] = name;

    for (uint32 build : builds)
    {
        for (auto const& [opcode, name] : servers)
        {
            std::string line = "S " + std::to_string(build) + " " + name + " " + Hex(ClassicOpcodes::TranslateServerOpcode(opcode, build));
            if (ClassicOpcodes::IsServerOpcodeBlocked(opcode, build))
                line += " blocked";
            if (std::vector<uint8> const* stub = ClassicOpcodes::GetServerStubPayload(opcode))
                line += " stub=" + std::to_string(stub->size());
            lines["S " + std::to_string(build) + " " + name] = line;
        }

        // the client only sends numbers in the groups around the retail ones (0x2A..0x46); scan a wider window
        for (uint32 group = 0x20; group <= 0x50; ++group)
            for (uint32 index = 0; index <= 0xFFFF; ++index)
            {
                uint32 const classic = (group << 16) | index;
                uint32 const core = ClassicOpcodes::TranslateClientOpcode(classic, build);
                auto itr = clientNames.find(core);
                if (itr == clientNames.end())
                    continue;
                std::string key = "C " + std::to_string(build) + " " + Hex(classic);
                lines[key] = key + " " + itr->second;
            }
    }
    return lines;
}

std::map<std::string, std::string> ReadReference()
{
    std::map<std::string, std::string> lines;
    std::ifstream in((fs::path(TC_SOURCE_DIR) / "tests" / "game" / "data" / "ClassicOpcodeReference.txt").string());
    std::string line;
    while (std::getline(in, line))
    {
        if (line.empty() || line[0] == '#')
            continue;
        std::istringstream fields(line);
        std::string kind, build, key;
        fields >> kind >> build >> key;
        lines[kind + " " + build + " " + key] = line;
    }
    return lines;
}

bool IsHousing(std::string const& name, std::map<std::string, uint32> const& coreNumbers)
{
    if (name.find("HOUSING") != std::string::npos)
        return true;
    auto itr = coreNumbers.find(name);
    if (itr == coreNumbers.end())
        return false;
    uint32 group = itr->second >> 16;
    return group == 0x32 || group == 0x55 || group == 0x59;
}

void CheckShift(uint32 shift)
{
    // the shift is cached on first use; a process that already used another one cannot check this one
    {
        std::string const file = (fs::temp_directory_path() / fs::unique_path("classic-opcode-%%%%%%.conf")).string();
        std::ofstream(file) << "[worldserver]\nClassic.OpcodeGroupShift = " << shift << "\n";
        std::string error;
        REQUIRE(sConfigMgr->LoadInitial(file, {}, error));
        fs::remove(file);
    }
    if (ClassicOpcodes::IsBuild70291OrLater() != (shift != 0))
        SKIP("Classic.OpcodeGroupShift already fixed at another value in this process (run this test case on its own)");

    opcodeTable.Initialize();

    std::vector<uint32> builds;
    for (uint32 build : SupportedClassicBuilds())
        if ((build >= 70291) == (shift != 0))
            builds.push_back(build);
    REQUIRE(!builds.empty());

    std::map<std::string, std::string> const dump = Dump(builds);

    if (char const* out = std::getenv("CLASSIC_OPCODE_DUMP_OUT"))
    {
        std::ofstream file(out);
        for (auto const& [key, line] : dump)
            file << line << '\n';
        SUCCEED("dump written to " << out);
        return;
    }

    std::map<std::string, std::string> const reference = ReadReference();
    std::map<std::string, uint32> coreNumbers;
    for (auto const& [opcode, name] : AllOpcodes<OpcodeServer>())
        coreNumbers[name] = uint32(opcode);
    for (auto const& [opcode, name] : AllOpcodes<OpcodeClient>())
        coreNumbers[name] = uint32(opcode);
    std::set<std::string> buildSet;
    for (uint32 build : builds)
        buildSet.insert(std::to_string(build));

    // numbers used by names that existed before, per build
    std::map<std::string, std::set<std::string>> usedServerNumbers;
    std::size_t checked = 0;
    for (auto const& [key, line] : reference)
    {
        std::istringstream fields(line);
        std::string kind, build, name, number, flag;
        fields >> kind >> build >> name >> number;
        if (!buildSet.contains(build))
            continue;
        if (IsHousing(kind == "S" ? name : number, coreNumbers))
            continue;
        ++checked;
        if (kind == "S")
        {
            bool blocked = false;
            while (fields >> flag)
                blocked = blocked || flag == "blocked";
            if (!blocked)
                usedServerNumbers[build].insert(number);
            auto itr = dump.find(key);
            if (itr == dump.end())
            {
                // the name is gone; acceptable only for a message the Classic client never got
                INFO("server message no longer exists: " << line);
                CHECK(blocked);
                continue;
            }
            INFO("server message " << key);
            CHECK(itr->second == line);
        }
        else
        {
            auto itr = dump.find(key);
            INFO("client message " << key);
            REQUIRE(itr != dump.end());
            CHECK(itr->second == line);
        }
    }
    REQUIRE(checked > 0);

    for (auto const& [key, line] : dump)
    {
        if (reference.contains(key))
            continue;
        std::istringstream fields(line);
        std::string kind, build, name, number, flag;
        fields >> kind >> build >> name >> number;
        if (IsHousing(kind == "S" ? name : number, coreNumbers))
            continue;
        INFO("new in this tree: " << line);
        // a client number that reached no handler before must not reach one now
        CHECK(kind == "S");
        if (kind != "S")
            continue;
        bool blocked = false;
        while (fields >> flag)
            blocked = blocked || flag == "blocked";
        // a new server message must be blocked or sit on a number no earlier message used
        CHECK((blocked || !usedServerNumbers[build].contains(number)));
    }
}
}

TEST_CASE("Classic opcode dump matches the reference, builds before 70291 (no group shift)", "[ClassicOpcodeDump]")
{
    CheckShift(0);
}

TEST_CASE("Classic opcode dump matches the reference, builds 70291 and later (group shift)", "[ClassicOpcodeDump]")
{
    CheckShift(1);
}
