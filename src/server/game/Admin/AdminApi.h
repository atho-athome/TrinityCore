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

#ifndef TRINITYCORE_ADMIN_API_H
#define TRINITYCORE_ADMIN_API_H

#include "Define.h"
#include "Optional.h"
#include <set>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace Trinity::Admin
{
constexpr std::size_t MaxRequestIdLength = 64;
constexpr uint32 MaxShutdownDelaySeconds = 86400;
constexpr std::size_t MaxShutdownReasonLength = 255;

struct ApiVersion
{
    uint32 Major = 0;
    uint32 Minor = 0;
};

constexpr ApiVersion CurrentApiVersion = { .Major = 1, .Minor = 2 };

struct HandshakeResponse
{
    ApiVersion ServerVersion;
    std::string ServerBuild;
    uint32 RealmId = 0;
};

enum class Operation : uint8
{
    ServerStatus,
    ScheduleShutdown,
    CancelShutdown
};

struct RequestContext
{
    uint32 OperatorAccountId = 0;
    std::string RequestId;
};

struct ScheduleShutdownRequest
{
    uint32 DelaySeconds = 0;
    bool Restart = false;
    std::string Reason;
};

struct AdminRequest
{
    RequestContext Context;
    Operation Op = Operation::ServerStatus;
    ScheduleShutdownRequest ScheduleShutdown;
};

enum class RejectionCode : uint8
{
    Unspecified      = 0,
    InvalidRequest   = 1,
    UnknownOperation = 2,
    PermissionDenied = 3,
    Unavailable      = 4,
    Internal         = 5
};

struct Rejection
{
    RejectionCode Code = RejectionCode::Unspecified;
    std::string Message;
    uint32 RequiredPermission = 0;
};

struct ServerStatusResponse
{
    uint32 UptimeSeconds = 0;
    uint32 PlayersOnline = 0;
    uint32 PlayersOnlineMax = 0;
    uint32 PlayersQueued = 0;
    uint32 UpdateDiffAvgMs = 0;
    uint32 UpdateDiffMaxMs = 0;
    uint32 MapsLoaded = 0;
    uint32 InstancesLoaded = 0;
    uint32 Build = 0;
    std::string Ruleset;
    std::string Revision;
    std::string ServerVersion;
    uint32 RealmId = 0;
    bool ShuttingDown = false;
    uint32 ShutdownInSeconds = 0;
};

struct ScheduleShutdownResponse
{
    uint32 ShutdownInSeconds = 0;
    bool Restart = false;
};

struct CancelShutdownResponse
{
    bool WasScheduled = false;
    uint32 SecondsLeft = 0;
};

struct AdminResponse
{
    std::string RequestId;
    std::variant<Rejection, ServerStatusResponse, ScheduleShutdownResponse, CancelShutdownResponse> Result;
};

struct PlayerLoginEvent
{
    uint64 CharacterGuid = 0;
    std::string CharacterName;
    uint32 AccountId = 0;
    uint32 PlayersOnline = 0;
};

struct PlayerLogoutEvent
{
    uint64 CharacterGuid = 0;
    std::string CharacterName;
    uint32 AccountId = 0;
    uint32 PlayersOnline = 0;
};

struct ShutdownCountdownEvent
{
    uint32 SecondsLeft = 0;
    bool Restart = false;
    std::string Reason;
};

struct ShutdownCancelledEvent
{
};

using EventKind = std::variant<PlayerLoginEvent, PlayerLogoutEvent, ShutdownCountdownEvent, ShutdownCancelledEvent>;

struct Event
{
    uint32 RealmId = 0;
    int64 OccurredAtUnix = 0;
    EventKind Kind;
};

class TC_GAME_API UpdateDiffWindow
{
public:
    explicit UpdateDiffWindow(std::size_t capacity = 300);

    void Add(uint32 diff);
    uint32 Average() const;
    uint32 Max() const;

private:
    std::vector<uint32> _diffs;
    std::size_t _capacity;
    std::size_t _next;
};

TC_GAME_API AdminResponse Reject(std::string requestId, RejectionCode code, std::string message);

TC_GAME_API std::variant<AdminRequest, AdminResponse> ParseAdminRequest(std::string_view json);

TC_GAME_API std::string ToJson(AdminResponse const& response);
TC_GAME_API std::string ToJson(HandshakeResponse const& response);
TC_GAME_API std::string ToJson(Event const& event);
TC_GAME_API uint32 HttpStatusFor(AdminResponse const& response);

TC_GAME_API std::string_view OperationName(Operation op);
TC_GAME_API uint32 RequiredPermission(Operation op);
TC_GAME_API Optional<Rejection> CheckPermission(Operation op, std::set<uint32> const& grantedPermissions);
}

#endif
