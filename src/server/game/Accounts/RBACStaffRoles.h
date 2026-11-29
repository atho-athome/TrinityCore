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

#ifndef TRINITY_RBAC_STAFF_ROLES_H
#define TRINITY_RBAC_STAFF_ROLES_H

#include "RBAC.h"
#include <array>
#include <set>
#include <utility>

namespace rbac
{

inline constexpr std::array<std::pair<RBACPermissions, RBACPermissions>, 24> StaffRoleLinks =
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
    { RBAC_ROLE_ADMIN_OWNER,      RBAC_ROLE_ADMIN_DEVELOPER },
    { RBAC_ROLE_ADMIN_OWNER,      RBAC_PERM_ADMIN_REALM_EDIT },
    { RBAC_ROLE_ADMIN_OWNER,      RBAC_PERM_ADMIN_CHAR_VIEW_SENSITIVE },
    { RBAC_ROLE_ADMIN_OWNER,      RBAC_PERM_ADMIN_SHOP },
    { RBAC_ROLE_ADMIN_OWNER,      RBAC_PERM_ADMIN_AUDIT_VIEW },
    { RBAC_ROLE_ADMIN_OWNER,      RBAC_PERM_ADMIN_ROLES_MANAGE },
} };

inline std::set<uint32> StaffRolePermissions(uint32 roleId)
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

}

#endif
