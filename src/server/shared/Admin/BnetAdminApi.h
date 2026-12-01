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


#ifndef TRINITYCORE_BNET_ADMIN_API_H
#define TRINITYCORE_BNET_ADMIN_API_H

#include "AdminProtocol.h"
#include "Optional.h"
#include <boost/asio/ip/address.hpp>
#include <ctime>
#include <memory>
#include <set>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

struct Realm;

namespace Trinity::Admin::Bnet
{
constexpr ApiVersion CurrentApiVersion = { .Major = 1, .Minor = 1 };
constexpr std::size_t MaxTerminateReasonLength = 255;
constexpr std::size_t MaxRealmNameLength = 32;
constexpr std::size_t MaxRealmAddressLength = 255;

namespace Permission
{
constexpr uint32 ServerView = 1102;
constexpr uint32 RealmEdit = 1105;
constexpr uint32 ViewSensitive = 1107;
constexpr uint32 Sanction = 1111;
}

struct HandshakeResponse
{
    ApiVersion ServerVersion;
    std::string ServerBuild;
};

enum class Operation : uint8
{
    Status,
    ListConnections,
    ListLauncherSessions,
    TerminateLauncherSession,
    ListLoginLocks,
    RealmlistState,
    UpdateRealmlistEntry
};

struct TerminateLauncherSessionRequest
{
    uint64 SessionId = 0;
    std::string Reason;
};

struct RealmlistSettings
{
    std::string Name;
    std::string Address;
    std::string LocalAddress;
    uint32 Port = 0;
    uint32 Type = 0;
    uint32 Flags = 0;
    uint32 Timezone = 0;
    uint32 AllowedSecurityLevel = 0;
    uint32 Build = 0;
};

struct UpdateRealmlistEntryRequest
{
    uint32 RealmId = 0;
    RealmlistSettings Settings;
    std::string Reason;
};

struct Request
{
    RequestContext Context;
    Operation Op = Operation::Status;
    TerminateLauncherSessionRequest Terminate;
    UpdateRealmlistEntryRequest Update;
};

enum class WrongPasswordBanType : uint8
{
    Unspecified = 0,
    Ip          = 1,
    Account     = 2
};

struct RateLimits
{
    uint32 ConnectionsPerIp = 0;
    uint32 RequestsPerSecond = 0;
    uint32 IpsAtConnectionLimit = 0;
    uint32 WrongPasswordMaxCount = 0;
    WrongPasswordBanType WrongPasswordBan = WrongPasswordBanType::Unspecified;
    uint32 WrongPasswordBanSeconds = 0;
    uint32 RegistrationsPerIpPerHour = 0;
};

struct StatusResponse
{
    uint32 UptimeSeconds = 0;
    std::string ServerVersion;
    std::string Revision;
    uint32 Connections = 0;
    uint32 AuthenticatedConnections = 0;
    uint32 GatewayTunnels = 0;
    uint32 LauncherSessions = 0;
    RateLimits Limits;
    uint32 Realms = 0;
    uint32 RealmsOffline = 0;
    int64 RealmlistUpdatedAtUnix = 0;
    uint32 RealmlistUpdateIntervalSeconds = 0;
};

struct Connection
{
    uint32 SessionId = 0;
    std::string Ip;
    bool ViaGateway = false;
    bool Authenticated = false;
    uint32 BattlenetAccountId = 0;
    std::string BattlenetAccount;
    int64 ConnectedAtUnix = 0;
};

struct ListConnectionsResponse
{
    std::vector<Connection> Connections;
};

struct LauncherSession
{
    uint64 SessionId = 0;
    uint32 BattlenetAccountId = 0;
    std::string BattlenetAccount;
    int64 CreatedAtUnix = 0;
    int64 LastUsedAtUnix = 0;
    int64 ExpiresAtUnix = 0;
    std::string Ip;
};

struct ListLauncherSessionsResponse
{
    std::vector<LauncherSession> Sessions;
};

struct TerminateLauncherSessionResponse
{
    bool Terminated = false;
    uint32 BattlenetAccountId = 0;
    uint32 ClosedConnections = 0;
};

struct FailedLoginCount
{
    uint32 BattlenetAccountId = 0;
    std::string BattlenetAccount;
    uint32 Count = 0;
};

struct AccountBan
{
    uint32 BattlenetAccountId = 0;
    std::string BattlenetAccount;
    int64 BannedAtUnix = 0;
    int64 UnbanAtUnix = 0;
    std::string BannedBy;
    std::string Reason;
    bool Automatic = false;
};

struct IpBan
{
    std::string Ip;
    int64 BannedAtUnix = 0;
    int64 UnbanAtUnix = 0;
    std::string BannedBy;
    std::string Reason;
    bool Automatic = false;
};

struct AccountLock
{
    uint32 BattlenetAccountId = 0;
    std::string BattlenetAccount;
    bool LockedToIp = false;
    std::string LastIp;
    std::string LockCountry;
};

struct ListLoginLocksResponse
{
    std::vector<FailedLoginCount> FailedLogins;
    std::vector<AccountBan> AccountBans;
    std::vector<IpBan> IpBans;
    std::vector<AccountLock> AccountLocks;
};

struct RealmlistEntry
{
    uint32 RealmId = 0;
    std::string Name;
    std::string Address;
    uint32 Port = 0;
    uint32 Build = 0;
    uint32 Flags = 0;
    bool Offline = false;
    uint32 Type = 0;
    uint32 Timezone = 0;
    float Population = 0.0f;
    std::string LocalAddress;
    uint32 AllowedSecurityLevel = 0;
    bool Listed = false;
};

struct RealmlistStateResponse
{
    int64 UpdatedAtUnix = 0;
    uint32 UpdateIntervalSeconds = 0;
    std::vector<RealmlistEntry> Realms;
    std::vector<uint32> AlsoAcceptBuilds;
};

enum class RealmlistUpdateResult : uint8
{
    Unspecified   = 0,
    Updated       = 1,
    RealmNotFound = 2,
    NameTaken     = 3,
    UnknownBuild  = 4,
    WriteFailed   = 5
};

struct UpdateRealmlistEntryResponse
{
    RealmlistUpdateResult Result = RealmlistUpdateResult::Unspecified;
    RealmlistEntry Before;
    RealmlistEntry After;
};

struct Response
{
    std::string RequestId;
    std::variant<Rejection, StatusResponse, ListConnectionsResponse, ListLauncherSessionsResponse, TerminateLauncherSessionResponse,
        ListLoginLocksResponse, RealmlistStateResponse, UpdateRealmlistEntryResponse> Result;
};

TC_SHARED_API Response Reject(std::string requestId, RejectionCode code, std::string message);
TC_SHARED_API std::variant<Request, Response> ParseRequest(std::string_view json);

TC_SHARED_API std::string ToJson(Response const& response);
TC_SHARED_API std::string ToJson(HandshakeResponse const& response);
TC_SHARED_API uint32 HttpStatusFor(Response const& response);

TC_SHARED_API std::string_view OperationName(Operation op);
TC_SHARED_API uint32 RequiredPermission(Operation op);
TC_SHARED_API Optional<Rejection> CheckPermission(Operation op, std::set<uint32> const& grantedPermissions);

TC_SHARED_API bool MayViewIpAddresses(std::set<uint32> const& grantedPermissions);
TC_SHARED_API void HideIpAddresses(Response& response);

TC_SHARED_API bool IsGatewayTunnelAddress(boost::asio::ip::address const& address);
TC_SHARED_API bool IsAutomaticBanReason(std::string_view reason);
TC_SHARED_API int64 UnbanAtUnixOf(int64 bannedAtUnix, int64 unbanAtUnix);
TC_SHARED_API void CountConnections(StatusResponse& status, std::vector<Connection> const& connections);
TC_SHARED_API RealmlistStateResponse DescribeRealmlist(std::vector<std::shared_ptr<Realm const>> const& realms, time_t updatedAt, uint32 updateIntervalSeconds);
TC_SHARED_API RealmlistStateResponse DescribeRealmlistRows(std::vector<RealmlistEntry> rows, std::vector<std::shared_ptr<Realm const>> const& listed,
    time_t updatedAt, uint32 updateIntervalSeconds, std::vector<uint32> alsoAcceptBuilds);
TC_SHARED_API UpdateRealmlistEntryResponse RealmlistUpdateOutcome(bool written, RealmlistEntry before, std::vector<RealmlistEntry> after);
TC_SHARED_API void CountRealms(StatusResponse& status, RealmlistStateResponse const& realmlist);
TC_SHARED_API WrongPasswordBanType WrongPasswordBanFromConfig(int32 banType);
}

#endif
