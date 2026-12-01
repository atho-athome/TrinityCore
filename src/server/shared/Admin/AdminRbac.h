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


#ifndef TRINITYCORE_ADMIN_RBAC_H
#define TRINITYCORE_ADMIN_RBAC_H

#include "Define.h"
#include <map>
#include <set>
#include <vector>

namespace Trinity::Admin
{
using RbacPermissions = std::map<uint32, std::vector<uint32>>;

struct RbacGrant
{
    uint32 PermissionId = 0;
    bool Granted = false;
};

TC_SHARED_API std::set<uint32> ExpandPermissions(RbacPermissions const& permissions, std::vector<RbacGrant> const& accountGrants,
    std::vector<uint32> const& defaultPermissions);
}

#endif
