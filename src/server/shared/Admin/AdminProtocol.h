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


#ifndef TRINITYCORE_ADMIN_PROTOCOL_H
#define TRINITYCORE_ADMIN_PROTOCOL_H

#include "Define.h"
#include <string>
#include <string_view>

namespace Trinity::Admin
{
constexpr std::size_t MaxRequestIdLength = 64;

struct ApiVersion
{
    uint32 Major = 0;
    uint32 Minor = 0;
};

struct RequestContext
{
    uint32 OperatorAccountId = 0;
    std::string RequestId;
};

enum class RejectionCode : uint8
{
    Unspecified      = 0,
    InvalidRequest   = 1,
    UnknownOperation = 2,
    PermissionDenied = 3,
    Unavailable      = 4,
    Internal         = 5,
    NotFound         = 6,
    Conflict         = 7
};

struct Rejection
{
    RejectionCode Code = RejectionCode::Unspecified;
    std::string Message;
    uint32 RequiredPermission = 0;
};

TC_SHARED_API bool IsValidRequestId(std::string_view requestId);
TC_SHARED_API std::string_view RejectionCodeName(RejectionCode code);
TC_SHARED_API uint32 HttpStatusFor(Rejection const* rejection);
TC_SHARED_API Rejection PermissionDenied(uint32 requiredPermission);
}

#endif
