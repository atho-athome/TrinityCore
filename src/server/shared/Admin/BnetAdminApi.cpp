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
#include "Util.h"
#include <algorithm>
#include <limits>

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
    { "realmlistState", "realmlist_state", Operation::RealmlistState },
    { "updateRealmlistEntry", "update_realmlist_entry", Operation::UpdateRealmlistEntry }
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

Optional<std::string> ReadReason(rapidjson::Value const& body, std::string const& operation, std::string& reason)
{
    rapidjson::Value const* value = FindField(body, "reason", "reason");
    if (!value || !value->IsString())
        return operation + ".reason must be given";

    std::string_view text = TrimWhitespace({ value->GetString(), value->GetStringLength() });
    if (text.empty())
        return operation + ".reason must be given";

    if (text.size() > MaxTerminateReasonLength)
        return operation + ".reason must be at most " + std::to_string(MaxTerminateReasonLength) + " bytes";

    reason.assign(text);
    return {};
}

Optional<std::string> ReadTerminate(rapidjson::Value const& body, TerminateLauncherSessionRequest& request)
{
    Optional<uint64> sessionId = ReadUInt64(FindField(body, "sessionId", "session_id"));
    if (!sessionId || !*sessionId)
        return "terminateLauncherSession.sessionId must be a positive session id";

    request.SessionId = *sessionId;
    return ReadReason(body, "terminateLauncherSession", request.Reason);
}

bool ReadOptionalString(rapidjson::Value const& object, char const* jsonName, char const* protoName, std::string& target)
{
    rapidjson::Value const* value = FindField(object, jsonName, protoName);
    if (!value)
        return true;

    if (!value->IsString())
        return false;

    target.assign(value->GetString(), value->GetStringLength());
    return true;
}

bool ReadOptionalUInt32(rapidjson::Value const& object, char const* jsonName, char const* protoName, uint32 max, uint32& target)
{
    rapidjson::Value const* value = FindField(object, jsonName, protoName);
    if (!value)
        return true;

    Optional<uint32> number = ReadUInt32(value);
    if (!number || *number > max)
        return false;

    target = *number;
    return true;
}

bool IsRealmAddress(std::string_view address)
{
    return !address.empty() && address.size() <= MaxRealmAddressLength && std::ranges::all_of(address, [](char c)
    {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' || c == '-' || c == ':';
    });
}

bool IsRealmType(uint32 type)
{
    return type == REALM_TYPE_NORMAL || type == REALM_TYPE_PVP || type == REALM_TYPE_NORMAL2 || type == REALM_TYPE_RP || type == REALM_TYPE_RPPVP
        || type == REALM_TYPE_FFA_PVP;
}

Optional<std::string> ReadSettings(rapidjson::Value const& body, RealmlistSettings& settings)
{
    rapidjson::Value const* object = FindField(body, "settings", "settings");
    if (!object || !object->IsObject())
        return "updateRealmlistEntry.settings must be given";

    std::string name;
    if (!ReadOptionalString(*object, "name", "name", name))
        return "updateRealmlistEntry.settings.name must be a string";

    settings.Name.assign(TrimWhitespace(name));
    std::size_t nameLength = utf8length(settings.Name);
    if (!nameLength || nameLength > MaxRealmNameLength)
        return "updateRealmlistEntry.settings.name must be 1 to " + std::to_string(MaxRealmNameLength) + " characters of UTF-8";

    if (!ReadOptionalString(*object, "address", "address", settings.Address) || !IsRealmAddress(settings.Address))
        return "updateRealmlistEntry.settings.address must be a host name or IP address of at most " + std::to_string(MaxRealmAddressLength) + " bytes";

    if (!ReadOptionalString(*object, "localAddress", "local_address", settings.LocalAddress) || !IsRealmAddress(settings.LocalAddress))
        return "updateRealmlistEntry.settings.localAddress must be a host name or IP address of at most " + std::to_string(MaxRealmAddressLength) + " bytes";

    if (!ReadOptionalUInt32(*object, "port", "port", 0xFFFF, settings.Port) || !settings.Port)
        return "updateRealmlistEntry.settings.port must be 1 to 65535";

    if (!ReadOptionalUInt32(*object, "type", "type", 0xFF, settings.Type) || !IsRealmType(settings.Type))
        return "updateRealmlistEntry.settings.type must be 0 (normal), 1 (PvP), 4 (normal), 6 (RP), 8 (RP PvP) or 16 (FFA PvP)";

    if (!ReadOptionalUInt32(*object, "flags", "flags", 0xFF, settings.Flags))
        return "updateRealmlistEntry.settings.flags must be 0 to 255";

    if (!ReadOptionalUInt32(*object, "timezone", "timezone", 0xFF, settings.Timezone))
        return "updateRealmlistEntry.settings.timezone must be 0 to 255";

    if (!ReadOptionalUInt32(*object, "allowedSecurityLevel", "allowed_security_level", SEC_ADMINISTRATOR, settings.AllowedSecurityLevel))
        return "updateRealmlistEntry.settings.allowedSecurityLevel must be 0 to " + std::to_string(SEC_ADMINISTRATOR);

    if (!ReadOptionalUInt32(*object, "build", "build", std::numeric_limits<uint32>::max(), settings.Build) || !settings.Build)
        return "updateRealmlistEntry.settings.build must be a client build";

    return {};
}

Optional<std::string> ReadUpdate(rapidjson::Value const& body, UpdateRealmlistEntryRequest& request)
{
    Optional<uint32> realmId = ReadUInt32(FindField(body, "realmId", "realm_id"));
    if (!realmId || !*realmId)
        return "updateRealmlistEntry.realmId must be a positive realm id";

    request.RealmId = *realmId;
    if (Optional<std::string> invalid = ReadSettings(body, request.Settings))
        return invalid;

    return ReadReason(body, "updateRealmlistEntry", request.Reason);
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

std::string_view RealmlistUpdateResultName(RealmlistUpdateResult result)
{
    switch (result)
    {
        case RealmlistUpdateResult::Updated: return "REALMLIST_UPDATE_RESULT_UPDATED";
        case RealmlistUpdateResult::RealmNotFound: return "REALMLIST_UPDATE_RESULT_REALM_NOT_FOUND";
        case RealmlistUpdateResult::NameTaken: return "REALMLIST_UPDATE_RESULT_NAME_TAKEN";
        case RealmlistUpdateResult::UnknownBuild: return "REALMLIST_UPDATE_RESULT_UNKNOWN_BUILD";
        case RealmlistUpdateResult::WriteFailed: return "REALMLIST_UPDATE_RESULT_WRITE_FAILED";
        default: return "REALMLIST_UPDATE_RESULT_UNSPECIFIED";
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

void WriteRealmlistEntry(JsonWriter& writer, RealmlistEntry const& realm)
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
    writer.Key("localAddress"); WriteString(writer, realm.LocalAddress);
    writer.Key("allowedSecurityLevel"); writer.Uint(realm.AllowedSecurityLevel);
    writer.Key("listed"); writer.Bool(realm.Listed);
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
        WriteRealmlistEntry(writer, realm);
    writer.EndArray();
    writer.Key("alsoAcceptBuilds");
    writer.StartArray();
    for (uint32 build : state.AlsoAcceptBuilds)
        writer.Uint(build);
    writer.EndArray();
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, UpdateRealmlistEntryResponse const& update)
{
    writer.Key("updateRealmlistEntry");
    writer.StartObject();
    writer.Key("result"); WriteString(writer, RealmlistUpdateResultName(update.Result));
    writer.Key("before"); WriteRealmlistEntry(writer, update.Before);
    writer.Key("after"); WriteRealmlistEntry(writer, update.After);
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

    if (request.Op == Operation::UpdateRealmlistEntry)
        if (Optional<std::string> invalid = ReadUpdate(*envelope.Body, request.Update))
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
        case Operation::UpdateRealmlistEntry:
            return Permission::RealmEdit;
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

RealmlistStateResponse DescribeRealmlistRows(std::vector<RealmlistEntry> rows, std::vector<std::shared_ptr<Realm const>> const& listed,
    time_t updatedAt, uint32 updateIntervalSeconds, std::vector<uint32> alsoAcceptBuilds)
{
    for (RealmlistEntry& row : rows)
    {
        row.Offline = (row.Flags & Trinity::Legacy::REALM_FLAG_OFFLINE) != 0;
        row.Listed = std::ranges::any_of(listed, [&row](std::shared_ptr<Realm const> const& realm) { return realm->Id.Realm == row.RealmId; });
    }

    return { .UpdatedAtUnix = int64(updatedAt), .UpdateIntervalSeconds = updateIntervalSeconds, .Realms = std::move(rows),
        .AlsoAcceptBuilds = std::move(alsoAcceptBuilds) };
}

UpdateRealmlistEntryResponse RealmlistUpdateOutcome(bool written, RealmlistEntry before, std::vector<RealmlistEntry> after)
{
    if (!written || after.empty())
        return { .Result = RealmlistUpdateResult::WriteFailed, .Before = std::move(before) };

    return { .Result = RealmlistUpdateResult::Updated, .Before = std::move(before), .After = std::move(after.front()) };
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
