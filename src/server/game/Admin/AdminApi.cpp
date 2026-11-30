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

#include "AdminApi.h"
#include "Errors.h"
#include "Optional.h"
#include "RBAC.h"
#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>
#include <algorithm>
#include <charconv>
#include <numeric>

namespace Trinity::Admin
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
    { "serverStatus", "server_status", Operation::ServerStatus },
    { "scheduleShutdown", "schedule_shutdown", Operation::ScheduleShutdown },
    { "cancelShutdown", "cancel_shutdown", Operation::CancelShutdown }
};

OperationField const* FindOperationField(std::string_view key)
{
    for (OperationField const& field : OperationFields)
        if (key == field.JsonName || key == field.ProtoName)
            return &field;

    return nullptr;
}

rapidjson::Value const* FindField(rapidjson::Value const& object, char const* jsonName, char const* protoName)
{
    auto member = object.FindMember(jsonName);
    if (member != object.MemberEnd())
        return &member->value;

    member = object.FindMember(protoName);
    if (member != object.MemberEnd())
        return &member->value;

    return nullptr;
}

bool IsValidRequestId(std::string_view requestId)
{
    if (requestId.empty() || requestId.size() > MaxRequestIdLength)
        return false;

    return std::ranges::all_of(requestId, [](char c)
    {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' || c == '_' || c == ':' || c == '-';
    });
}

Optional<uint32> ReadUInt32(rapidjson::Value const* value)
{
    if (!value)
        return {};

    if (value->IsUint())
        return value->GetUint();

    if (value->IsString())
    {
        std::string_view text(value->GetString(), value->GetStringLength());
        uint32 number = 0;
        auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), number);
        if (error == std::errc() && end == text.data() + text.size() && !text.empty())
            return number;
    }

    return {};
}
}

namespace
{
using JsonWriter = rapidjson::Writer<rapidjson::StringBuffer>;

void WriteString(JsonWriter& writer, std::string_view value)
{
    writer.String(value.data(), rapidjson::SizeType(value.size()));
}

void WriteBody(JsonWriter& writer, ServerStatusResponse const& status)
{
    writer.Key("serverStatus");
    writer.StartObject();
    writer.Key("uptimeSeconds"); writer.Uint(status.UptimeSeconds);
    writer.Key("playersOnline"); writer.Uint(status.PlayersOnline);
    writer.Key("playersOnlineMax"); writer.Uint(status.PlayersOnlineMax);
    writer.Key("playersQueued"); writer.Uint(status.PlayersQueued);
    writer.Key("updateDiffAvgMs"); writer.Uint(status.UpdateDiffAvgMs);
    writer.Key("updateDiffMaxMs"); writer.Uint(status.UpdateDiffMaxMs);
    writer.Key("mapsLoaded"); writer.Uint(status.MapsLoaded);
    writer.Key("instancesLoaded"); writer.Uint(status.InstancesLoaded);
    writer.Key("build"); writer.Uint(status.Build);
    writer.Key("ruleset"); WriteString(writer, status.Ruleset);
    writer.Key("revision"); WriteString(writer, status.Revision);
    writer.Key("serverVersion"); WriteString(writer, status.ServerVersion);
    writer.Key("realmId"); writer.Uint(status.RealmId);
    writer.Key("shuttingDown"); writer.Bool(status.ShuttingDown);
    writer.Key("shutdownInSeconds"); writer.Uint(status.ShutdownInSeconds);
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, ScheduleShutdownResponse const& scheduled)
{
    writer.Key("scheduleShutdown");
    writer.StartObject();
    writer.Key("shutdownInSeconds"); writer.Uint(scheduled.ShutdownInSeconds);
    writer.Key("restart"); writer.Bool(scheduled.Restart);
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, CancelShutdownResponse const& cancelled)
{
    writer.Key("cancelShutdown");
    writer.StartObject();
    writer.Key("wasScheduled"); writer.Bool(cancelled.WasScheduled);
    writer.Key("secondsLeft"); writer.Uint(cancelled.SecondsLeft);
    writer.EndObject();
}

std::string_view RejectionCodeName(RejectionCode code)
{
    switch (code)
    {
        case RejectionCode::InvalidRequest: return "REJECTION_CODE_INVALID_REQUEST";
        case RejectionCode::UnknownOperation: return "REJECTION_CODE_UNKNOWN_OPERATION";
        case RejectionCode::PermissionDenied: return "REJECTION_CODE_PERMISSION_DENIED";
        case RejectionCode::Unavailable: return "REJECTION_CODE_UNAVAILABLE";
        case RejectionCode::Internal: return "REJECTION_CODE_INTERNAL";
        default: return "REJECTION_CODE_UNSPECIFIED";
    }
}

void WriteBody(JsonWriter& writer, Rejection const& rejection)
{
    writer.Key("rejection");
    writer.StartObject();
    writer.Key("code"); WriteString(writer, RejectionCodeName(rejection.Code));
    writer.Key("message"); WriteString(writer, rejection.Message);
    writer.Key("requiredPermission"); writer.Uint(rejection.RequiredPermission);
    writer.EndObject();
}
}

AdminResponse Reject(std::string requestId, RejectionCode code, std::string message)
{
    return { .RequestId = std::move(requestId), .Result = Rejection{ .Code = code, .Message = std::move(message) } };
}

std::string ToJson(AdminResponse const& response)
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

uint32 HttpStatusFor(AdminResponse const& response)
{
    Rejection const* rejection = std::get_if<Rejection>(&response.Result);
    if (!rejection)
        return 200;

    switch (rejection->Code)
    {
        case RejectionCode::InvalidRequest:
        case RejectionCode::UnknownOperation:
            return 400;
        case RejectionCode::PermissionDenied:
            return 403;
        case RejectionCode::Unavailable:
            return 503;
        default:
            return 500;
    }
}

std::string ToJson(HandshakeResponse const& response)
{
    rapidjson::StringBuffer buffer;
    JsonWriter writer(buffer);
    writer.StartObject();
    writer.Key("serverVersion");
    writer.StartObject();
    writer.Key("major"); writer.Uint(response.ServerVersion.Major);
    writer.Key("minor"); writer.Uint(response.ServerVersion.Minor);
    writer.EndObject();
    writer.Key("serverBuild"); WriteString(writer, response.ServerBuild);
    writer.Key("realmId"); writer.Uint(response.RealmId);
    writer.EndObject();
    return { buffer.GetString(), buffer.GetSize() };
}

namespace
{
void WriteUInt64(JsonWriter& writer, uint64 value)
{
    WriteString(writer, std::to_string(value));
}

template <typename PlayerEvent>
void WritePlayerEvent(JsonWriter& writer, char const* key, PlayerEvent const& event)
{
    writer.Key(key);
    writer.StartObject();
    writer.Key("characterGuid"); WriteUInt64(writer, event.CharacterGuid);
    writer.Key("characterName"); WriteString(writer, event.CharacterName);
    writer.Key("accountId"); writer.Uint(event.AccountId);
    writer.Key("playersOnline"); writer.Uint(event.PlayersOnline);
    writer.EndObject();
}

void WriteKind(JsonWriter& writer, PlayerLoginEvent const& event)
{
    WritePlayerEvent(writer, "playerLogin", event);
}

void WriteKind(JsonWriter& writer, PlayerLogoutEvent const& event)
{
    WritePlayerEvent(writer, "playerLogout", event);
}

void WriteKind(JsonWriter& writer, ShutdownCountdownEvent const& event)
{
    writer.Key("shutdownCountdown");
    writer.StartObject();
    writer.Key("secondsLeft"); writer.Uint(event.SecondsLeft);
    writer.Key("restart"); writer.Bool(event.Restart);
    writer.Key("reason"); WriteString(writer, event.Reason);
    writer.EndObject();
}

void WriteKind(JsonWriter& writer, ShutdownCancelledEvent const&)
{
    writer.Key("shutdownCancelled");
    writer.StartObject();
    writer.EndObject();
}
}

std::string ToJson(Event const& event)
{
    rapidjson::StringBuffer buffer;
    JsonWriter writer(buffer);
    writer.StartObject();
    writer.Key("realmId"); writer.Uint(event.RealmId);
    writer.Key("occurredAtUnix"); WriteString(writer, std::to_string(event.OccurredAtUnix));
    std::visit([&writer](auto const& kind) { WriteKind(writer, kind); }, event.Kind);
    writer.EndObject();
    return { buffer.GetString(), buffer.GetSize() };
}

namespace
{
Optional<std::string> ReadScheduleShutdown(rapidjson::Value const& body, ScheduleShutdownRequest& request)
{
    Optional<uint32> delay = ReadUInt32(FindField(body, "delaySeconds", "delay_seconds"));
    if (!delay || *delay < 1 || *delay > MaxShutdownDelaySeconds)
        return "scheduleShutdown.delaySeconds must be 1 to " + std::to_string(MaxShutdownDelaySeconds);

    request.DelaySeconds = *delay;

    if (rapidjson::Value const* restart = FindField(body, "restart", "restart"))
    {
        if (!restart->IsBool())
            return "scheduleShutdown.restart must be true or false";

        request.Restart = restart->GetBool();
    }

    if (rapidjson::Value const* reason = FindField(body, "reason", "reason"))
    {
        if (!reason->IsString())
            return "scheduleShutdown.reason must be text";

        if (reason->GetStringLength() > MaxShutdownReasonLength)
            return "scheduleShutdown.reason must be at most " + std::to_string(MaxShutdownReasonLength) + " bytes";

        request.Reason.assign(reason->GetString(), reason->GetStringLength());
    }

    return {};
}
}

std::variant<AdminRequest, AdminResponse> ParseAdminRequest(std::string_view json)
{
    rapidjson::Document document;
    document.Parse(json.data(), json.size());
    if (document.HasParseError())
        return Reject("", RejectionCode::InvalidRequest, "the body is not valid JSON");

    if (!document.IsObject())
        return Reject("", RejectionCode::InvalidRequest, "the body is not a JSON object");

    auto contextMember = document.FindMember("context");
    if (contextMember == document.MemberEnd() || !contextMember->value.IsObject())
        return Reject("", RejectionCode::InvalidRequest, "context is missing");

    AdminRequest request;
    rapidjson::Value const& context = contextMember->value;
    rapidjson::Value const* requestId = FindField(context, "requestId", "request_id");
    if (!requestId || !requestId->IsString())
        return Reject("", RejectionCode::InvalidRequest, "context.requestId is missing");

    std::string_view requestIdText(requestId->GetString(), requestId->GetStringLength());
    if (!IsValidRequestId(requestIdText))
        return Reject("", RejectionCode::InvalidRequest, "context.requestId must be 1 to 64 characters of A-Z a-z 0-9 . _ : -");

    request.Context.RequestId = requestIdText;
    Optional<uint32> operatorAccountId = ReadUInt32(FindField(context, "operatorAccountId", "operator_account_id"));
    if (!operatorAccountId || !*operatorAccountId)
        return Reject(request.Context.RequestId, RejectionCode::InvalidRequest, "context.operatorAccountId must be a positive account id");

    request.Context.OperatorAccountId = *operatorAccountId;

    OperationField const* operation = nullptr;
    rapidjson::Value const* body = nullptr;
    for (auto const& member : document.GetObject())
    {
        std::string_view key(member.name.GetString(), member.name.GetStringLength());
        if (key == "context")
            continue;

        OperationField const* field = FindOperationField(key);
        if (!field)
            return Reject(request.Context.RequestId, RejectionCode::UnknownOperation, "this worldserver does not know the operation " + std::string(key));

        if (operation)
            return Reject(request.Context.RequestId, RejectionCode::InvalidRequest, "the request names more than one operation");

        if (!member.value.IsObject())
            return Reject(request.Context.RequestId, RejectionCode::InvalidRequest, std::string(key) + " must be an object");

        operation = field;
        body = &member.value;
    }

    if (!operation)
        return Reject(request.Context.RequestId, RejectionCode::InvalidRequest, "the request names no operation");

    request.Op = operation->Op;
    if (request.Op == Operation::ScheduleShutdown)
        if (Optional<std::string> invalid = ReadScheduleShutdown(*body, request.ScheduleShutdown))
            return Reject(request.Context.RequestId, RejectionCode::InvalidRequest, std::move(*invalid));

    return request;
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
        case Operation::ServerStatus:
            return rbac::RBAC_PERM_ADMIN_SERVER_VIEW;
        case Operation::ScheduleShutdown:
        case Operation::CancelShutdown:
            return rbac::RBAC_PERM_ADMIN_SERVER_CONTROL;
    }

    return 0;
}

Optional<Rejection> CheckPermission(Operation op, std::set<uint32> const& grantedPermissions)
{
    uint32 required = RequiredPermission(op);
    if (required && grantedPermissions.contains(required))
        return {};

    return Rejection{ .Code = RejectionCode::PermissionDenied, .Message = "the operator lacks permission " + std::to_string(required),
        .RequiredPermission = required };
}

UpdateDiffWindow::UpdateDiffWindow(std::size_t capacity) : _capacity(std::max<std::size_t>(capacity, 1)), _next(0)
{
    _diffs.reserve(_capacity);
}

void UpdateDiffWindow::Add(uint32 diff)
{
    if (_diffs.size() < _capacity)
        _diffs.push_back(diff);
    else
        _diffs[_next] = diff;

    _next = (_next + 1) % _capacity;
}

uint32 UpdateDiffWindow::Average() const
{
    if (_diffs.empty())
        return 0;

    uint64 sum = std::accumulate(_diffs.begin(), _diffs.end(), uint64(0));
    return uint32((sum + _diffs.size() / 2) / _diffs.size());
}

uint32 UpdateDiffWindow::Max() const
{
    if (_diffs.empty())
        return 0;

    return *std::ranges::max_element(_diffs);
}
}
