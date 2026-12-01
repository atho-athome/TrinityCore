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


#include "AdminRbac.h"

namespace Trinity::Admin
{
namespace
{
std::set<uint32> Expand(RbacPermissions const& permissions, std::set<uint32> toCheck)
{
    std::set<uint32> expanded;
    while (!toCheck.empty())
    {
        uint32 permissionId = *toCheck.begin();
        toCheck.erase(toCheck.begin());

        auto permission = permissions.find(permissionId);
        if (permission == permissions.end())
            continue;

        expanded.insert(permissionId);
        for (uint32 linked : permission->second)
            if (!expanded.contains(linked))
                toCheck.insert(linked);
    }

    return expanded;
}
}

std::set<uint32> ExpandPermissions(RbacPermissions const& permissions, std::vector<RbacGrant> const& accountGrants,
    std::vector<uint32> const& defaultPermissions)
{
    std::set<uint32> granted;
    std::set<uint32> denied;
    auto add = [&](uint32 permissionId, bool grant)
    {
        if (!permissions.contains(permissionId) || granted.contains(permissionId) || denied.contains(permissionId))
            return;

        (grant ? granted : denied).insert(permissionId);
    };

    for (RbacGrant const& grant : accountGrants)
        add(grant.PermissionId, grant.Granted);

    for (uint32 permissionId : defaultPermissions)
        add(permissionId, true);

    std::set<uint32> effective = Expand(permissions, std::move(granted));
    for (uint32 permissionId : Expand(permissions, std::move(denied)))
        effective.erase(permissionId);

    return effective;
}
}
