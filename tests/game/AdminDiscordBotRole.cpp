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

#include "tc_catch2.h"

#include "RBAC.h"
#include <filesystem>
#include <fstream>
#include <map>
#include <regex>
#include <set>
#include <sstream>
#include <string>

using namespace rbac;

namespace
{
    std::filesystem::path const SourceDir(TC_SOURCE_DIR);

    std::string ReadText(std::filesystem::path const& file)
    {
        std::ifstream in(file, std::ios::binary);
        std::stringstream text;
        text << in.rdbuf();
        return text.str();
    }

    std::string DiscordBotSql()
    {
        return ReadText(SourceDir / "sql" / "custom" / "auth" / "2026_12_10_00_auth_admin_rbac_discord_bot.sql");
    }

    std::set<uint32> LinkedInto(std::string const& sql, uint32 role)
    {
        std::set<uint32> linked;
        std::regex const row(R"(\((\d+),\s*(\d+)\))");
        for (std::sregex_iterator it(sql.begin(), sql.end(), row), end; it != end; ++it)
            if (std::stoul((*it)[1]) == role)
                linked.insert(uint32(std::stoul((*it)[2])));
        return linked;
    }

    std::map<uint32, std::string> PermissionNames(std::string const& sql)
    {
        std::map<uint32, std::string> names;
        std::regex const row(R"(\((\d+),\s*'([^']*)'\))");
        for (std::sregex_iterator it(sql.begin(), sql.end(), row), end; it != end; ++it)
            names[std::stoul((*it)[1])] = (*it)[2];
        return names;
    }
}

TEST_CASE("The Discord bot role links only the panel status, the console and the two commands the bot runs", "[rbac][admin][sql][security]")
{
    std::string const sql = DiscordBotSql();
    REQUIRE_FALSE(sql.empty());

    CHECK(LinkedInto(sql, RBAC_ROLE_ADMIN_DISCORD_BOT) == std::set<uint32>{
        RBAC_PERM_ADMIN_SERVER_VIEW, RBAC_PERM_ADMIN_COMMAND_RAW, RBAC_PERM_COMMAND_BNET_ACCOUNT_CREATE, RBAC_PERM_COMMAND_DISCORD_SAY });
    CHECK_FALSE(LinkedInto(sql, RBAC_ROLE_ADMIN_DISCORD_BOT).contains(RBAC_PERM_COMMAND_ANNOUNCE));
}

TEST_CASE("The Discord bot SQL names the role and the .discord say permission", "[rbac][admin][sql]")
{
    std::map<uint32, std::string> const names = PermissionNames(DiscordBotSql());

    CHECK(names == std::map<uint32, std::string>{
        { RBAC_PERM_COMMAND_DISCORD_SAY, "Command: discord say" },
        { RBAC_ROLE_ADMIN_DISCORD_BOT, "Role: Admin Discord Bot" } });
}

TEST_CASE(".discord say needs its own permission, not the one of .announce", "[rbac][admin][security]")
{
    std::string const source = ReadText(SourceDir / "src" / "server" / "scripts" / "Custom" / "Classic" / "world" / "classic_discord_commands.cpp");
    std::smatch entry;

    REQUIRE(std::regex_search(source, entry, std::regex(R"re(\{\s*"say",\s*HandleSayCommand,\s*rbac::(\w+))re")));
    CHECK(entry[1] == "RBAC_PERM_COMMAND_DISCORD_SAY");
    CHECK(RBAC_PERM_COMMAND_DISCORD_SAY != RBAC_PERM_COMMAND_ANNOUNCE);
}
