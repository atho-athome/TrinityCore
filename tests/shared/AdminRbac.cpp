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

#include "AdminRbac.h"

using Trinity::Admin::RbacGrant;
using Trinity::Admin::RbacPermissions;
using Trinity::Admin::ExpandPermissions;

namespace
{
RbacPermissions const Catalog =
{
    { 192, { 193, 1100 } },
    { 193, { 1102, 1107 } },
    { 1100, {} },
    { 1102, {} },
    { 1107, {} },
    { 1111, {} },
    { 1199, { 192 } }
};
}

TEST_CASE("A granted role expands through its linked permissions", "[admin][bnet]")
{
    CHECK(ExpandPermissions(Catalog, { { .PermissionId = 193, .Granted = true } }, {}) == std::set<uint32>{ 193, 1102, 1107 });
}

TEST_CASE("Default permissions of the security level are granted and expanded", "[admin][bnet]")
{
    CHECK(ExpandPermissions(Catalog, {}, { 192 }) == std::set<uint32>{ 192, 193, 1100, 1102, 1107 });
}

TEST_CASE("A denied permission is taken away with everything it links to", "[admin][bnet]")
{
    CHECK(ExpandPermissions(Catalog, { { .PermissionId = 193, .Granted = false } }, { 192 }) == std::set<uint32>{ 192, 1100 });
    CHECK(ExpandPermissions(Catalog, { { .PermissionId = 1107, .Granted = false }, { .PermissionId = 1111, .Granted = true } }, { 192 })
        == std::set<uint32>{ 192, 193, 1100, 1102, 1111 });
}

TEST_CASE("The first row for a permission wins, like the world server's RBAC", "[admin][bnet]")
{
    CHECK(ExpandPermissions(Catalog, { { .PermissionId = 1111, .Granted = true }, { .PermissionId = 1111, .Granted = false } }, {})
        == std::set<uint32>{ 1111 });
    CHECK(ExpandPermissions(Catalog, { { .PermissionId = 1111, .Granted = false }, { .PermissionId = 1111, .Granted = true } }, {}).empty());
    CHECK(ExpandPermissions(Catalog, { { .PermissionId = 192, .Granted = false } }, { 192 }).empty());
}

TEST_CASE("Unknown permission ids are ignored, also as links", "[admin][bnet]")
{
    CHECK(ExpandPermissions(Catalog, { { .PermissionId = 4242, .Granted = true } }, {}).empty());
    CHECK(ExpandPermissions(Catalog, { { .PermissionId = 4242, .Granted = false }, { .PermissionId = 4242, .Granted = true } }, {}).empty());
    CHECK(ExpandPermissions({ { 10, { 11 } } }, { { .PermissionId = 10, .Granted = true } }, {}) == std::set<uint32>{ 10 });
}

TEST_CASE("Linked permissions that link back do not loop", "[admin][bnet]")
{
    CHECK(ExpandPermissions({ { 1, { 2 } }, { 2, { 1 } } }, { { .PermissionId = 1, .Granted = true } }, {}) == std::set<uint32>{ 1, 2 });
}
