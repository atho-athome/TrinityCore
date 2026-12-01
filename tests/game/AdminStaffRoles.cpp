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
#include <array>
#include <compare>
#include <filesystem>
#include <fstream>
#include <map>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <vector>

using namespace rbac;

namespace
{
    struct RoleLink
    {
        uint32 role;
        uint32 linked;

        friend auto operator<=>(RoleLink const&, RoleLink const&) = default;
    };

    constexpr std::array<RoleLink, 25> StaffRoleLinks =
    { {
        { RBAC_ROLE_ADMIN_VIEWER,     RBAC_PERM_ADMIN_PANEL_LOGIN },
        { RBAC_ROLE_ADMIN_VIEWER,     RBAC_PERM_ADMIN_SERVER_VIEW },
        { RBAC_ROLE_ADMIN_SUPPORT,    RBAC_ROLE_ADMIN_VIEWER },
        { RBAC_ROLE_ADMIN_SUPPORT,    RBAC_PERM_ADMIN_ADDON_USE },
        { RBAC_ROLE_ADMIN_SUPPORT,    RBAC_PERM_ADMIN_CHAR_VIEW },
        { RBAC_ROLE_ADMIN_SUPPORT,    RBAC_PERM_ADMIN_SANCTION },
        { RBAC_ROLE_ADMIN_SUPPORT,    RBAC_PERM_ADMIN_TICKETS },
        { RBAC_ROLE_ADMIN_GAMEMASTER, RBAC_ROLE_ADMIN_SUPPORT },
        { RBAC_ROLE_ADMIN_GAMEMASTER, RBAC_PERM_ADMIN_CHAR_MODIFY },
        { RBAC_ROLE_ADMIN_GAMEMASTER, RBAC_PERM_ADMIN_ITEM_GRANT },
        { RBAC_ROLE_ADMIN_GAMEMASTER, RBAC_PERM_ADMIN_WORLD_SPAWN },
        { RBAC_ROLE_ADMIN_GAMEMASTER, RBAC_PERM_ADMIN_CONTENT_VIEW },
        { RBAC_ROLE_ADMIN_SENIOR_GM,  RBAC_ROLE_ADMIN_GAMEMASTER },
        { RBAC_ROLE_ADMIN_SENIOR_GM,  RBAC_PERM_ADMIN_SERVER_CONTROL },
        { RBAC_ROLE_ADMIN_DEVELOPER,  RBAC_ROLE_ADMIN_SENIOR_GM },
        { RBAC_ROLE_ADMIN_DEVELOPER,  RBAC_PERM_ADMIN_SERVER_KILL },
        { RBAC_ROLE_ADMIN_DEVELOPER,  RBAC_PERM_ADMIN_COMMAND_RAW },
        { RBAC_ROLE_ADMIN_DEVELOPER,  RBAC_PERM_ADMIN_CONTENT_RUN },
        { RBAC_ROLE_ADMIN_DEVELOPER,  RBAC_PERM_ADMIN_SERVER_DIAGNOSTICS },
        { RBAC_ROLE_ADMIN_OWNER,      RBAC_ROLE_ADMIN_DEVELOPER },
        { RBAC_ROLE_ADMIN_OWNER,      RBAC_PERM_ADMIN_REALM_EDIT },
        { RBAC_ROLE_ADMIN_OWNER,      RBAC_PERM_ADMIN_CHAR_VIEW_SENSITIVE },
        { RBAC_ROLE_ADMIN_OWNER,      RBAC_PERM_ADMIN_SHOP },
        { RBAC_ROLE_ADMIN_OWNER,      RBAC_PERM_ADMIN_AUDIT_VIEW },
        { RBAC_ROLE_ADMIN_OWNER,      RBAC_PERM_ADMIN_ROLES_MANAGE },
    } };

    std::set<uint32> StaffRolePermissions(uint32 roleId)
    {
        std::set<uint32> granted;
        for (auto const& [role, linked] : StaffRoleLinks)
        {
            if (role != roleId)
                continue;
            if (linked >= RBAC_ROLE_ADMIN_VIEWER)
                granted.merge(StaffRolePermissions(linked));
            else
                granted.insert(linked);
        }
        return granted;
    }

    std::filesystem::path const AdminRbacSqlDir = std::filesystem::path(TC_SOURCE_DIR) / "sql" / "custom" / "auth";
    std::array<std::filesystem::path, 2> const AdminRbacSql =
    {
        AdminRbacSqlDir / "2026_11_29_00_auth_admin_rbac.sql",
        AdminRbacSqlDir / "2026_11_30_00_auth_admin_rbac_server_diagnostics.sql",
    };

    std::vector<std::string> AdminRbacSqlStatements()
    {
        std::vector<std::string> statements;
        for (std::filesystem::path const& file : AdminRbacSql)
        {
            std::ifstream in(file, std::ios::binary);
            std::stringstream text;
            text << in.rdbuf();
            std::string statement;
            while (std::getline(text, statement, ';'))
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    statements.push_back(statement);
        }
        return statements;
    }

    bool IsStatementOnTable(std::string const& statement, std::string const& verb, std::string const& table)
    {
        return std::regex_search(statement, std::regex("^\\s*" + verb + "[^`]*`" + table + "`", std::regex::icase));
    }

    std::map<uint32, std::string> SqlPermissions()
    {
        std::map<uint32, std::string> names;
        std::regex const row(R"(\((\d+),\s*'([^']*)'\))");
        for (std::string const& statement : AdminRbacSqlStatements())
            if (IsStatementOnTable(statement, "INSERT", "rbac_permissions"))
                for (std::sregex_iterator it(statement.begin(), statement.end(), row), end; it != end; ++it)
                    names[std::stoul((*it)[1])] = (*it)[2];
        return names;
    }

    std::set<RoleLink> SqlLinks()
    {
        std::set<RoleLink> links;
        std::regex const row(R"(\((\d+),\s*(\d+)\))");
        for (std::string const& statement : AdminRbacSqlStatements())
            if (IsStatementOnTable(statement, "INSERT", "rbac_linked_permissions"))
                for (std::sregex_iterator it(statement.begin(), statement.end(), row), end; it != end; ++it)
                    links.insert({ uint32(std::stoul((*it)[1])), uint32(std::stoul((*it)[2])) });
        return links;
    }
}

TEST_CASE("Admin staff roles grant the permissions of the spec, each role on top of the one below", "[rbac][admin]")
{
    std::set<uint32> const viewer = { 1100, 1102 };
    std::set<uint32> const support = { 1100, 1101, 1102, 1106, 1111, 1113 };
    std::set<uint32> const gamemaster = { 1100, 1101, 1102, 1106, 1108, 1109, 1110, 1111, 1113, 1117 };
    std::set<uint32> const seniorGm = { 1100, 1101, 1102, 1103, 1106, 1108, 1109, 1110, 1111, 1113, 1117 };
    std::set<uint32> const developer = { 1100, 1101, 1102, 1103, 1104, 1106, 1108, 1109, 1110, 1111, 1112, 1113, 1117, 1118, 1119 };
    std::set<uint32> const owner = { 1100, 1101, 1102, 1103, 1104, 1105, 1106, 1107, 1108, 1109, 1110, 1111, 1112, 1113, 1114, 1115, 1116, 1117, 1118, 1119 };

    CHECK(StaffRolePermissions(RBAC_ROLE_ADMIN_VIEWER) == viewer);
    CHECK(StaffRolePermissions(RBAC_ROLE_ADMIN_SUPPORT) == support);
    CHECK(StaffRolePermissions(RBAC_ROLE_ADMIN_GAMEMASTER) == gamemaster);
    CHECK(StaffRolePermissions(RBAC_ROLE_ADMIN_SENIOR_GM) == seniorGm);
    CHECK(StaffRolePermissions(RBAC_ROLE_ADMIN_DEVELOPER) == developer);
    CHECK(StaffRolePermissions(RBAC_ROLE_ADMIN_OWNER) == owner);
}

TEST_CASE("Content view starts at GameMaster, content runs and server diagnostics at Developer, sensitive data and role management only for Admin/Owner", "[rbac][admin]")
{
    for (RBACPermissions role : { RBAC_ROLE_ADMIN_VIEWER, RBAC_ROLE_ADMIN_SUPPORT })
        CHECK_FALSE(StaffRolePermissions(role).contains(RBAC_PERM_ADMIN_CONTENT_VIEW));
    for (RBACPermissions role : { RBAC_ROLE_ADMIN_GAMEMASTER, RBAC_ROLE_ADMIN_SENIOR_GM, RBAC_ROLE_ADMIN_DEVELOPER, RBAC_ROLE_ADMIN_OWNER })
        CHECK(StaffRolePermissions(role).contains(RBAC_PERM_ADMIN_CONTENT_VIEW));
    for (RBACPermissions role : { RBAC_ROLE_ADMIN_VIEWER, RBAC_ROLE_ADMIN_SUPPORT, RBAC_ROLE_ADMIN_GAMEMASTER, RBAC_ROLE_ADMIN_SENIOR_GM })
        CHECK_FALSE(StaffRolePermissions(role).contains(RBAC_PERM_ADMIN_CONTENT_RUN));
    CHECK(StaffRolePermissions(RBAC_ROLE_ADMIN_DEVELOPER).contains(RBAC_PERM_ADMIN_CONTENT_RUN));
    for (RBACPermissions role : { RBAC_ROLE_ADMIN_VIEWER, RBAC_ROLE_ADMIN_SUPPORT, RBAC_ROLE_ADMIN_GAMEMASTER, RBAC_ROLE_ADMIN_SENIOR_GM })
        CHECK_FALSE(StaffRolePermissions(role).contains(RBAC_PERM_ADMIN_SERVER_DIAGNOSTICS));
    for (RBACPermissions role : { RBAC_ROLE_ADMIN_DEVELOPER, RBAC_ROLE_ADMIN_OWNER })
        CHECK(StaffRolePermissions(role).contains(RBAC_PERM_ADMIN_SERVER_DIAGNOSTICS));
    for (RBACPermissions role : { RBAC_ROLE_ADMIN_VIEWER, RBAC_ROLE_ADMIN_SUPPORT, RBAC_ROLE_ADMIN_GAMEMASTER, RBAC_ROLE_ADMIN_SENIOR_GM, RBAC_ROLE_ADMIN_DEVELOPER })
        for (RBACPermissions perm : { RBAC_PERM_ADMIN_CHAR_VIEW_SENSITIVE, RBAC_PERM_ADMIN_ROLES_MANAGE, RBAC_PERM_ADMIN_REALM_EDIT })
            CHECK_FALSE(StaffRolePermissions(role).contains(perm));
}

TEST_CASE("A role id that is not an admin staff role grants no admin permissions", "[rbac][admin]")
{
    CHECK(StaffRolePermissions(RBAC_ROLE_ADMINISTRATOR).empty());
    CHECK(StaffRolePermissions(RBAC_PERM_ADMIN_PANEL_LOGIN).empty());
}

TEST_CASE("The admin RBAC SQL names permissions 1100-1119 as in the spec and the six staff roles", "[rbac][admin][sql]")
{
    for (std::filesystem::path const& file : AdminRbacSql)
    {
        INFO("SQL expected at " << file.string());
        REQUIRE(std::filesystem::is_regular_file(file));
    }

    std::map<uint32, std::string> const expected =
    {
        { 1100, "ADMIN_PANEL_LOGIN" },
        { 1101, "ADMIN_ADDON_USE" },
        { 1102, "ADMIN_SERVER_VIEW" },
        { 1103, "ADMIN_SERVER_CONTROL" },
        { 1104, "ADMIN_SERVER_KILL" },
        { 1105, "ADMIN_REALM_EDIT" },
        { 1106, "ADMIN_CHAR_VIEW" },
        { 1107, "ADMIN_CHAR_VIEW_SENSITIVE" },
        { 1108, "ADMIN_CHAR_MODIFY" },
        { 1109, "ADMIN_ITEM_GRANT" },
        { 1110, "ADMIN_WORLD_SPAWN" },
        { 1111, "ADMIN_SANCTION" },
        { 1112, "ADMIN_COMMAND_RAW" },
        { 1113, "ADMIN_TICKETS" },
        { 1114, "ADMIN_SHOP" },
        { 1115, "ADMIN_AUDIT_VIEW" },
        { 1116, "ADMIN_ROLES_MANAGE" },
        { 1117, "ADMIN_CONTENT_VIEW" },
        { 1118, "ADMIN_CONTENT_RUN" },
        { 1119, "ADMIN_SERVER_DIAGNOSTICS" },
        { 1190, "Role: Admin Viewer" },
        { 1191, "Role: Admin Support/Moderator" },
        { 1192, "Role: Admin GameMaster" },
        { 1193, "Role: Admin Senior GM" },
        { 1194, "Role: Admin Developer" },
        { 1195, "Role: Admin Owner" },
    };
    CHECK(SqlPermissions() == expected);
}

TEST_CASE("The admin RBAC SQL links exactly the staff role mapping of the spec", "[rbac][admin][sql]")
{
    for (std::filesystem::path const& file : AdminRbacSql)
    {
        INFO("SQL expected at " << file.string());
        REQUIRE(std::filesystem::is_regular_file(file));
    }
    std::set<RoleLink> const expected(StaffRoleLinks.begin(), StaffRoleLinks.end());
    CHECK(expected.size() == StaffRoleLinks.size());
    CHECK(SqlLinks() == expected);
}

TEST_CASE("The admin RBAC SQL leaves existing permissions, roles, defaults and account grants alone", "[rbac][admin][sql]")
{
    std::vector<std::string> const statements = AdminRbacSqlStatements();
    REQUIRE_FALSE(statements.empty());
    for (std::string const& statement : statements)
    {
        INFO(statement);
        bool const insertPermission = IsStatementOnTable(statement, "INSERT INTO", "rbac_permissions");
        bool const insertLink = IsStatementOnTable(statement, "INSERT INTO", "rbac_linked_permissions");
        bool const deleteOwnLinks = IsStatementOnTable(statement, "DELETE FROM", "rbac_linked_permissions")
            && std::regex_search(statement, std::regex(R"(WHERE\s+`?id`?\s+BETWEEN\s+1190\s+AND\s+1195\s*$)", std::regex::icase));
        CHECK((insertPermission || insertLink || deleteOwnLinks));
        CHECK_FALSE(std::regex_search(statement, std::regex(R"(\bREPLACE\b)", std::regex::icase)));
    }
    for (auto const& [id, name] : SqlPermissions())
        CHECK((id >= 1100 && id <= 1199));
    for (auto const& [role, linked] : SqlLinks())
    {
        CHECK((role >= 1190 && role <= 1195));
        CHECK((linked >= 1100 && linked <= 1199));
    }
}
