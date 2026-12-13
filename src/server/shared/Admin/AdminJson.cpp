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


#include "AdminJson.h"
#include <algorithm>
#include <charconv>
#include <limits>

namespace Trinity::Admin
{
bool IsValidRequestId(std::string_view requestId)
{
    if (requestId.empty() || requestId.size() > MaxRequestIdLength)
        return false;

    return std::ranges::all_of(requestId, [](char c)
    {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' || c == '_' || c == ':' || c == '-';
    });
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
        case RejectionCode::NotFound: return "REJECTION_CODE_NOT_FOUND";
        case RejectionCode::Conflict: return "REJECTION_CODE_CONFLICT";
        default: return "REJECTION_CODE_UNSPECIFIED";
    }
}

std::string_view RejectionDetailName(RejectionDetail detail)
{
    switch (detail)
    {
        case RejectionDetail::CharacterNotFound: return "REJECTION_DETAIL_CHARACTER_NOT_FOUND";
        case RejectionDetail::TargetCharacterNotFound: return "REJECTION_DETAIL_TARGET_CHARACTER_NOT_FOUND";
        case RejectionDetail::ItemNotFound: return "REJECTION_DETAIL_ITEM_NOT_FOUND";
        case RejectionDetail::HomeNotFound: return "REJECTION_DETAIL_HOME_NOT_FOUND";
        case RejectionDetail::InvalidDestination: return "REJECTION_DETAIL_INVALID_DESTINATION";
        case RejectionDetail::InvalidCharacterName: return "REJECTION_DETAIL_INVALID_CHARACTER_NAME";
        case RejectionDetail::CharacterNameUnchanged: return "REJECTION_DETAIL_CHARACTER_NAME_UNCHANGED";
        case RejectionDetail::CharacterNameTaken: return "REJECTION_DETAIL_CHARACTER_NAME_TAKEN";
        case RejectionDetail::CharacterBusy: return "REJECTION_DETAIL_CHARACTER_BUSY";
        case RejectionDetail::TargetNotInWorld: return "REJECTION_DETAIL_TARGET_NOT_IN_WORLD";
        case RejectionDetail::OperatorNotInWorld: return "REJECTION_DETAIL_OPERATOR_NOT_IN_WORLD";
        case RejectionDetail::InstanceNeedsOnlineCharacter: return "REJECTION_DETAIL_INSTANCE_NEEDS_ONLINE_CHARACTER";
        case RejectionDetail::InstanceGroupMismatch: return "REJECTION_DETAIL_INSTANCE_GROUP_MISMATCH";
        case RejectionDetail::InstanceNeedsGmMode: return "REJECTION_DETAIL_INSTANCE_NEEDS_GM_MODE";
        case RejectionDetail::BattlegroundNeedsGmMode: return "REJECTION_DETAIL_BATTLEGROUND_NEEDS_GM_MODE";
        case RejectionDetail::InstanceEntryRefused: return "REJECTION_DETAIL_INSTANCE_ENTRY_REFUSED";
        case RejectionDetail::CharacterNotOnline: return "REJECTION_DETAIL_CHARACTER_NOT_ONLINE";
        case RejectionDetail::AccountNotFound: return "REJECTION_DETAIL_ACCOUNT_NOT_FOUND";
        case RejectionDetail::IpNotKnown: return "REJECTION_DETAIL_IP_NOT_KNOWN";
        case RejectionDetail::AlreadyBanned: return "REJECTION_DETAIL_ALREADY_BANNED";
        case RejectionDetail::EntryNotFound: return "REJECTION_DETAIL_ENTRY_NOT_FOUND";
        case RejectionDetail::EntryNotSpawnable: return "REJECTION_DETAIL_ENTRY_NOT_SPAWNABLE";
        case RejectionDetail::MapNotPersistent: return "REJECTION_DETAIL_MAP_NOT_PERSISTENT";
        case RejectionDetail::InstanceNotFound: return "REJECTION_DETAIL_INSTANCE_NOT_FOUND";
        case RejectionDetail::GridNotLoaded: return "REJECTION_DETAIL_GRID_NOT_LOADED";
        case RejectionDetail::SpawnNotFound: return "REJECTION_DETAIL_SPAWN_NOT_FOUND";
        case RejectionDetail::SpawnNotManageable: return "REJECTION_DETAIL_SPAWN_NOT_MANAGEABLE";
        case RejectionDetail::CommandNotFound: return "REJECTION_DETAIL_COMMAND_NOT_FOUND";
        case RejectionDetail::CommandNotPermitted: return "REJECTION_DETAIL_COMMAND_NOT_PERMITTED";
        case RejectionDetail::CommandNeedsCharacter: return "REJECTION_DETAIL_COMMAND_NEEDS_CHARACTER";
        case RejectionDetail::TableNotReloadable: return "REJECTION_DETAIL_TABLE_NOT_RELOADABLE";
        case RejectionDetail::AddonNotConnected: return "REJECTION_DETAIL_ADDON_NOT_CONNECTED";
        case RejectionDetail::GoldListingNotFound: return "REJECTION_DETAIL_GOLD_LISTING_NOT_FOUND";
        case RejectionDetail::AddonRequestNotPending: return "REJECTION_DETAIL_ADDON_REQUEST_NOT_PENDING";
        case RejectionDetail::TargetHigherSecurity: return "REJECTION_DETAIL_TARGET_HIGHER_SECURITY";
        default: return "REJECTION_DETAIL_UNSPECIFIED";
    }
}

uint32 HttpStatusFor(Rejection const* rejection)
{
    if (!rejection)
        return 200;

    switch (rejection->Code)
    {
        case RejectionCode::InvalidRequest:
        case RejectionCode::UnknownOperation:
            return 400;
        case RejectionCode::PermissionDenied:
            return 403;
        case RejectionCode::NotFound:
            return 404;
        case RejectionCode::Conflict:
            return 409;
        case RejectionCode::Unavailable:
            return 503;
        default:
            return 500;
    }
}

Rejection PermissionDenied(uint32 requiredPermission)
{
    return { .Code = RejectionCode::PermissionDenied, .Message = "the operator lacks permission " + std::to_string(requiredPermission),
        .RequiredPermission = requiredPermission };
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

namespace
{
template <typename Number>
Optional<Number> ReadUnsigned(rapidjson::Value const* value)
{
    if (!value)
        return {};

    if (value->IsUint64() && value->GetUint64() <= std::numeric_limits<Number>::max())
        return Number(value->GetUint64());

    if (value->IsString())
    {
        std::string_view text(value->GetString(), value->GetStringLength());
        Number number = 0;
        auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), number);
        if (error == std::errc() && end == text.data() + text.size() && !text.empty())
            return number;
    }

    return {};
}
}

Optional<uint32> ReadUInt32(rapidjson::Value const* value)
{
    return ReadUnsigned<uint32>(value);
}

Optional<uint64> ReadUInt64(rapidjson::Value const* value)
{
    return ReadUnsigned<uint64>(value);
}

void WriteString(JsonWriter& writer, std::string_view value)
{
    writer.String(value.data(), rapidjson::SizeType(value.size()));
}

void WriteUInt64(JsonWriter& writer, uint64 value)
{
    WriteString(writer, std::to_string(value));
}

void WriteInt64(JsonWriter& writer, int64 value)
{
    WriteString(writer, std::to_string(value));
}

void WriteApiVersion(JsonWriter& writer, ApiVersion const& version)
{
    writer.StartObject();
    writer.Key("major"); writer.Uint(version.Major);
    writer.Key("minor"); writer.Uint(version.Minor);
    writer.EndObject();
}

void WriteRejection(JsonWriter& writer, Rejection const& rejection)
{
    writer.Key("rejection");
    writer.StartObject();
    writer.Key("code"); WriteString(writer, RejectionCodeName(rejection.Code));
    writer.Key("message"); WriteString(writer, rejection.Message);
    writer.Key("requiredPermission"); writer.Uint(rejection.RequiredPermission);
    writer.Key("detail"); WriteString(writer, RejectionDetailName(rejection.Detail));
    writer.EndObject();
}

std::variant<RequestEnvelope, EnvelopeRejection> ParseRequestEnvelope(rapidjson::Document& document, std::string_view json,
    std::function<bool(std::string_view)> const& isKnownOperation, std::string_view serverName)
{
    auto reject = [](std::string requestId, RejectionCode code, std::string message)
    {
        return EnvelopeRejection{ .RequestId = std::move(requestId), .Reason = { .Code = code, .Message = std::move(message) } };
    };

    document.Parse(json.data(), json.size());
    if (document.HasParseError())
        return reject("", RejectionCode::InvalidRequest, "the body is not valid JSON");

    if (!document.IsObject())
        return reject("", RejectionCode::InvalidRequest, "the body is not a JSON object");

    auto contextMember = document.FindMember("context");
    if (contextMember == document.MemberEnd() || !contextMember->value.IsObject())
        return reject("", RejectionCode::InvalidRequest, "context is missing");

    RequestEnvelope envelope;
    rapidjson::Value const& context = contextMember->value;
    rapidjson::Value const* requestId = FindField(context, "requestId", "request_id");
    if (!requestId || !requestId->IsString())
        return reject("", RejectionCode::InvalidRequest, "context.requestId is missing");

    std::string_view requestIdText(requestId->GetString(), requestId->GetStringLength());
    if (!IsValidRequestId(requestIdText))
        return reject("", RejectionCode::InvalidRequest, "context.requestId must be 1 to 64 characters of A-Z a-z 0-9 . _ : -");

    envelope.Context.RequestId = requestIdText;
    Optional<uint32> operatorAccountId = ReadUInt32(FindField(context, "operatorAccountId", "operator_account_id"));
    if (!operatorAccountId || !*operatorAccountId)
        return reject(envelope.Context.RequestId, RejectionCode::InvalidRequest, "context.operatorAccountId must be a positive account id");

    envelope.Context.OperatorAccountId = *operatorAccountId;

    for (auto const& member : document.GetObject())
    {
        std::string_view key(member.name.GetString(), member.name.GetStringLength());
        if (key == "context")
            continue;

        if (!isKnownOperation(key))
            return reject(envelope.Context.RequestId, RejectionCode::UnknownOperation,
                "this " + std::string(serverName) + " does not know the operation " + std::string(key));

        if (envelope.Body)
            return reject(envelope.Context.RequestId, RejectionCode::InvalidRequest, "the request names more than one operation");

        if (!member.value.IsObject())
            return reject(envelope.Context.RequestId, RejectionCode::InvalidRequest, std::string(key) + " must be an object");

        envelope.OperationKey = key;
        envelope.Body = &member.value;
    }

    if (!envelope.Body)
        return reject(envelope.Context.RequestId, RejectionCode::InvalidRequest, "the request names no operation");

    return envelope;
}
}
