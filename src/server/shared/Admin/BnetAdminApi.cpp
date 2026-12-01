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


#include "BnetAdminApi.h"
#include "AdminJson.h"
#include "Realm.h"
#include <algorithm>

namespace Trinity::Admin::Bnet
{
namespace
{
struct OperationField
{
    char const* JsonName;
    char const* ProtoName;
    Operation Op;
};

constexpr OperationField OperationFields[] =
{
    { "status", "status", Operation::Status },
    { "listConnections", "list_connections", Operation::ListConnections },
    { "listLauncherSessions", "list_launcher_sessions", Operation::ListLauncherSessions },
    { "terminateLauncherSession", "terminate_launcher_session", Operation::TerminateLauncherSession },
    { "listLoginLocks", "list_login_locks", Operation::ListLoginLocks },
    { "realmlistState", "realmlist_state", Operation::RealmlistState }
};

OperationField const* FindOperationField(std::string_view key)
{
    for (OperationField const& field : OperationFields)
        if (key == field.JsonName || key == field.ProtoName)
            return &field;

    return nullptr;
}

std::string_view TrimWhitespace(std::string_view text)
{
    constexpr std::string_view Whitespace = " \t\n\v\f\r";
    std::size_t first = text.find_first_not_of(Whitespace);
    if (first == std::string_view::npos)
        return {};

    return text.substr(first, text.find_last_not_of(Whitespace) - first + 1);
}

Optional<std::string> ReadTerminate(rapidjson::Value const& body, TerminateLauncherSessionRequest& request)
{
    Optional<uint64> sessionId = ReadUInt64(FindField(body, "sessionId", "session_id"));
    if (!sessionId || !*sessionId)
        return "terminateLauncherSession.sessionId must be a positive session id";

    request.SessionId = *sessionId;

    rapidjson::Value const* reason = FindField(body, "reason", "reason");
    if (!reason || !reason->IsString())
        return "terminateLauncherSession.reason must be given";

    std::string_view text = TrimWhitespace({ reason->GetString(), reason->GetStringLength() });
    if (text.empty())
        return "terminateLauncherSession.reason must be given";

    if (text.size() > MaxTerminateReasonLength)
        return "terminateLauncherSession.reason must be at most " + std::to_string(MaxTerminateReasonLength) + " bytes";

    request.Reason.assign(text);
    return {};
}

std::string_view WrongPasswordBanTypeName(WrongPasswordBanType type)
{
    switch (type)
    {
        case WrongPasswordBanType::Ip: return "WRONG_PASSWORD_BAN_TYPE_IP";
        case WrongPasswordBanType::Account: return "WRONG_PASSWORD_BAN_TYPE_ACCOUNT";
        default: return "WRONG_PASSWORD_BAN_TYPE_UNSPECIFIED";
    }
}

void WriteBody(JsonWriter& writer, Rejection const& rejection)
{
    WriteRejection(writer, rejection);
}

void WriteBody(JsonWriter& writer, StatusResponse const& status)
{
    writer.Key("status");
    writer.StartObject();
    writer.Key("uptimeSeconds"); writer.Uint(status.UptimeSeconds);
    writer.Key("serverVersion"); WriteString(writer, status.ServerVersion);
    writer.Key("revision"); WriteString(writer, status.Revision);
    writer.Key("connections"); writer.Uint(status.Connections);
    writer.Key("authenticatedConnections"); writer.Uint(status.AuthenticatedConnections);
    writer.Key("gatewayTunnels"); writer.Uint(status.GatewayTunnels);
    writer.Key("launcherSessions"); writer.Uint(status.LauncherSessions);
    writer.Key("rateLimits");
    writer.StartObject();
    writer.Key("connectionsPerIp"); writer.Uint(status.Limits.ConnectionsPerIp);
    writer.Key("requestsPerSecond"); writer.Uint(status.Limits.RequestsPerSecond);
    writer.Key("ipsAtConnectionLimit"); writer.Uint(status.Limits.IpsAtConnectionLimit);
    writer.Key("wrongPasswordMaxCount"); writer.Uint(status.Limits.WrongPasswordMaxCount);
    writer.Key("wrongPasswordBanType"); WriteString(writer, WrongPasswordBanTypeName(status.Limits.WrongPasswordBan));
    writer.Key("wrongPasswordBanSeconds"); writer.Uint(status.Limits.WrongPasswordBanSeconds);
    writer.Key("registrationsPerIpPerHour"); writer.Uint(status.Limits.RegistrationsPerIpPerHour);
    writer.EndObject();
    writer.Key("realms"); writer.Uint(status.Realms);
    writer.Key("realmsOffline"); writer.Uint(status.RealmsOffline);
    writer.Key("realmlistUpdatedAtUnix"); WriteInt64(writer, status.RealmlistUpdatedAtUnix);
    writer.Key("realmlistUpdateIntervalSeconds"); writer.Uint(status.RealmlistUpdateIntervalSeconds);
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, ListConnectionsResponse const& list)
{
    writer.Key("listConnections");
    writer.StartObject();
    writer.Key("connections");
    writer.StartArray();
    for (Connection const& connection : list.Connections)
    {
        writer.StartObject();
        writer.Key("sessionId"); writer.Uint(connection.SessionId);
        writer.Key("ip"); WriteString(writer, connection.Ip);
        writer.Key("viaGateway"); writer.Bool(connection.ViaGateway);
        writer.Key("authenticated"); writer.Bool(connection.Authenticated);
        writer.Key("battlenetAccountId"); writer.Uint(connection.BattlenetAccountId);
        writer.Key("battlenetAccount"); WriteString(writer, connection.BattlenetAccount);
        writer.Key("connectedAtUnix"); WriteInt64(writer, connection.ConnectedAtUnix);
        writer.EndObject();
    }
    writer.EndArray();
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, ListLauncherSessionsResponse const& list)
{
    writer.Key("listLauncherSessions");
    writer.StartObject();
    writer.Key("sessions");
    writer.StartArray();
    for (LauncherSession const& session : list.Sessions)
    {
        writer.StartObject();
        writer.Key("sessionId"); WriteUInt64(writer, session.SessionId);
        writer.Key("battlenetAccountId"); writer.Uint(session.BattlenetAccountId);
        writer.Key("battlenetAccount"); WriteString(writer, session.BattlenetAccount);
        writer.Key("createdAtUnix"); WriteInt64(writer, session.CreatedAtUnix);
        writer.Key("lastUsedAtUnix"); WriteInt64(writer, session.LastUsedAtUnix);
        writer.Key("expiresAtUnix"); WriteInt64(writer, session.ExpiresAtUnix);
        writer.Key("ip"); WriteString(writer, session.Ip);
        writer.EndObject();
    }
    writer.EndArray();
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, TerminateLauncherSessionResponse const& terminated)
{
    writer.Key("terminateLauncherSession");
    writer.StartObject();
    writer.Key("terminated"); writer.Bool(terminated.Terminated);
    writer.Key("battlenetAccountId"); writer.Uint(terminated.BattlenetAccountId);
    writer.Key("closedConnections"); writer.Uint(terminated.ClosedConnections);
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, ListLoginLocksResponse const& locks)
{
    writer.Key("listLoginLocks");
    writer.StartObject();
    writer.Key("failedLogins");
    writer.StartArray();
    for (FailedLoginCount const& failed : locks.FailedLogins)
    {
        writer.StartObject();
        writer.Key("battlenetAccountId"); writer.Uint(failed.BattlenetAccountId);
        writer.Key("battlenetAccount"); WriteString(writer, failed.BattlenetAccount);
        writer.Key("failedLogins"); writer.Uint(failed.Count);
        writer.EndObject();
    }
    writer.EndArray();
    writer.Key("accountBans");
    writer.StartArray();
    for (AccountBan const& ban : locks.AccountBans)
    {
        writer.StartObject();
        writer.Key("battlenetAccountId"); writer.Uint(ban.BattlenetAccountId);
        writer.Key("battlenetAccount"); WriteString(writer, ban.BattlenetAccount);
        writer.Key("bannedAtUnix"); WriteInt64(writer, ban.BannedAtUnix);
        writer.Key("unbanAtUnix"); WriteInt64(writer, ban.UnbanAtUnix);
        writer.Key("bannedBy"); WriteString(writer, ban.BannedBy);
        writer.Key("reason"); WriteString(writer, ban.Reason);
        writer.Key("automatic"); writer.Bool(ban.Automatic);
        writer.EndObject();
    }
    writer.EndArray();
    writer.Key("ipBans");
    writer.StartArray();
    for (IpBan const& ban : locks.IpBans)
    {
        writer.StartObject();
        writer.Key("ip"); WriteString(writer, ban.Ip);
        writer.Key("bannedAtUnix"); WriteInt64(writer, ban.BannedAtUnix);
        writer.Key("unbanAtUnix"); WriteInt64(writer, ban.UnbanAtUnix);
        writer.Key("bannedBy"); WriteString(writer, ban.BannedBy);
        writer.Key("reason"); WriteString(writer, ban.Reason);
        writer.Key("automatic"); writer.Bool(ban.Automatic);
        writer.EndObject();
    }
    writer.EndArray();
    writer.Key("accountLocks");
    writer.StartArray();
    for (AccountLock const& lock : locks.AccountLocks)
    {
        writer.StartObject();
        writer.Key("battlenetAccountId"); writer.Uint(lock.BattlenetAccountId);
        writer.Key("battlenetAccount"); WriteString(writer, lock.BattlenetAccount);
        writer.Key("lockedToIp"); writer.Bool(lock.LockedToIp);
        writer.Key("lastIp"); WriteString(writer, lock.LastIp);
        writer.Key("lockCountry"); WriteString(writer, lock.LockCountry);
        writer.EndObject();
    }
    writer.EndArray();
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, RealmlistStateResponse const& state)
{
    writer.Key("realmlistState");
    writer.StartObject();
    writer.Key("updatedAtUnix"); WriteInt64(writer, state.UpdatedAtUnix);
    writer.Key("updateIntervalSeconds"); writer.Uint(state.UpdateIntervalSeconds);
    writer.Key("realms");
    writer.StartArray();
    for (RealmlistEntry const& realm : state.Realms)
    {
        writer.StartObject();
        writer.Key("realmId"); writer.Uint(realm.RealmId);
        writer.Key("name"); WriteString(writer, realm.Name);
        writer.Key("address"); WriteString(writer, realm.Address);
        writer.Key("port"); writer.Uint(realm.Port);
        writer.Key("build"); writer.Uint(realm.Build);
        writer.Key("flags"); writer.Uint(realm.Flags);
        writer.Key("offline"); writer.Bool(realm.Offline);
        writer.Key("type"); writer.Uint(realm.Type);
        writer.Key("timezone"); writer.Uint(realm.Timezone);
        writer.Key("population"); writer.Double(realm.Population);
        writer.EndObject();
    }
    writer.EndArray();
    writer.EndObject();
}
}

Response Reject(std::string requestId, RejectionCode code, std::string message)
{
    return { .RequestId = std::move(requestId), .Result = Rejection{ .Code = code, .Message = std::move(message) } };
}

std::variant<Request, Response> ParseRequest(std::string_view json)
{
    rapidjson::Document document;
    auto parsed = ParseRequestEnvelope(document, json, [](std::string_view key) { return FindOperationField(key) != nullptr; }, "bnetserver");
    if (EnvelopeRejection* rejected = std::get_if<EnvelopeRejection>(&parsed))
        return Response{ .RequestId = std::move(rejected->RequestId), .Result = std::move(rejected->Reason) };

    RequestEnvelope& envelope = std::get<RequestEnvelope>(parsed);
    Request request;
    request.Context = std::move(envelope.Context);
    request.Op = FindOperationField(envelope.OperationKey)->Op;
    if (request.Op == Operation::TerminateLauncherSession)
        if (Optional<std::string> invalid = ReadTerminate(*envelope.Body, request.Terminate))
            return Reject(request.Context.RequestId, RejectionCode::InvalidRequest, std::move(*invalid));

    return request;
}

std::string ToJson(Response const& response)
{
    rapidjson::StringBuffer buffer;
    JsonWriter writer(buffer);
    writer.StartObject();
    writer.Key("requestId");
    WriteString(writer, response.RequestId);
    std::visit([&writer](auto const& result) { WriteBody(writer, result); }, response.Result);
    writer.EndObject();
    return { buffer.GetString(), buffer.GetSize() };
}

std::string ToJson(HandshakeResponse const& response)
{
    rapidjson::StringBuffer buffer;
    JsonWriter writer(buffer);
    writer.StartObject();
    writer.Key("serverVersion");
    WriteApiVersion(writer, response.ServerVersion);
    writer.Key("serverBuild"); WriteString(writer, response.ServerBuild);
    writer.EndObject();
    return { buffer.GetString(), buffer.GetSize() };
}

uint32 HttpStatusFor(Response const& response)
{
    return Trinity::Admin::HttpStatusFor(std::get_if<Rejection>(&response.Result));
}

std::string_view OperationName(Operation op)
{
    for (OperationField const& field : OperationFields)
        if (field.Op == op)
            return field.JsonName;

    return "unknown";
}

uint32 RequiredPermission(Operation op)
{
    switch (op)
    {
        case Operation::Status:
        case Operation::ListConnections:
        case Operation::ListLauncherSessions:
        case Operation::ListLoginLocks:
        case Operation::RealmlistState:
            return Permission::ServerView;
        case Operation::TerminateLauncherSession:
            return Permission::Sanction;
    }

    return 0;
}

Optional<Rejection> CheckPermission(Operation op, std::set<uint32> const& grantedPermissions)
{
    uint32 required = RequiredPermission(op);
    if (required && grantedPermissions.contains(required))
        return {};

    return PermissionDenied(required);
}

bool MayViewIpAddresses(std::set<uint32> const& grantedPermissions)
{
    return grantedPermissions.contains(Permission::ViewSensitive);
}

void HideIpAddresses(Response& response)
{
    if (ListConnectionsResponse* list = std::get_if<ListConnectionsResponse>(&response.Result))
        for (Connection& connection : list->Connections)
            connection.Ip.clear();

    if (ListLauncherSessionsResponse* list = std::get_if<ListLauncherSessionsResponse>(&response.Result))
        for (LauncherSession& session : list->Sessions)
            session.Ip.clear();

    if (ListLoginLocksResponse* locks = std::get_if<ListLoginLocksResponse>(&response.Result))
    {
        for (IpBan& ban : locks->IpBans)
            ban.Ip.clear();

        for (AccountLock& lock : locks->AccountLocks)
            lock.LastIp.clear();
    }
}

bool IsGatewayTunnelAddress(boost::asio::ip::address const& address)
{
    if (!address.is_v4())
        return false;

    boost::asio::ip::address_v4::bytes_type bytes = address.to_v4().to_bytes();
    return bytes[0] == 127 && bytes[1] == 77 && bytes[2] >= 100;
}

bool IsAutomaticBanReason(std::string_view reason)
{
    return reason == "Failed login autoban";
}

int64 UnbanAtUnixOf(int64 bannedAtUnix, int64 unbanAtUnix)
{
    return unbanAtUnix == bannedAtUnix ? 0 : unbanAtUnix;
}

void CountConnections(StatusResponse& status, std::vector<Connection> const& connections)
{
    status.Connections = uint32(connections.size());
    status.AuthenticatedConnections = uint32(std::ranges::count_if(connections, &Connection::Authenticated));
    status.GatewayTunnels = uint32(std::ranges::count_if(connections, &Connection::ViaGateway));
}

RealmlistStateResponse DescribeRealmlist(std::vector<std::shared_ptr<Realm const>> const& realms, time_t updatedAt, uint32 updateIntervalSeconds)
{
    RealmlistStateResponse state{ .UpdatedAtUnix = int64(updatedAt), .UpdateIntervalSeconds = updateIntervalSeconds };
    state.Realms.reserve(realms.size());
    for (std::shared_ptr<Realm const> const& realm : realms)
    {
        state.Realms.push_back({
            .RealmId = realm->Id.Realm,
            .Name = realm->Name,
            .Address = realm->Addresses.empty() ? std::string() : realm->Addresses.front().to_string(),
            .Port = realm->Port,
            .Build = realm->Build,
            .Flags = realm->LegacyFlags,
            .Offline = (realm->LegacyFlags & Trinity::Legacy::REALM_FLAG_OFFLINE) != 0,
            .Type = realm->Type,
            .Timezone = realm->Timezone,
            .Population = realm->Population
        });
    }

    return state;
}

void CountRealms(StatusResponse& status, RealmlistStateResponse const& realmlist)
{
    status.Realms = uint32(realmlist.Realms.size());
    status.RealmsOffline = uint32(std::ranges::count_if(realmlist.Realms, &RealmlistEntry::Offline));
    status.RealmlistUpdatedAtUnix = realmlist.UpdatedAtUnix;
    status.RealmlistUpdateIntervalSeconds = realmlist.UpdateIntervalSeconds;
}

WrongPasswordBanType WrongPasswordBanFromConfig(int32 banType)
{
    return banType == 0 ? WrongPasswordBanType::Account : WrongPasswordBanType::Ip;
}
}
