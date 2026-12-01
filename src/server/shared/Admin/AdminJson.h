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


#ifndef TRINITYCORE_ADMIN_JSON_H
#define TRINITYCORE_ADMIN_JSON_H

#include "AdminProtocol.h"
#include "Errors.h"
#include "Optional.h"
#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>
#include <functional>
#include <variant>

namespace Trinity::Admin
{
using JsonWriter = rapidjson::Writer<rapidjson::StringBuffer>;

struct RequestEnvelope
{
    RequestContext Context;
    std::string OperationKey;
    rapidjson::Value const* Body = nullptr;
};

struct EnvelopeRejection
{
    std::string RequestId;
    Rejection Reason;
};

TC_SHARED_API rapidjson::Value const* FindField(rapidjson::Value const& object, char const* jsonName, char const* protoName);
TC_SHARED_API Optional<uint32> ReadUInt32(rapidjson::Value const* value);
TC_SHARED_API Optional<uint64> ReadUInt64(rapidjson::Value const* value);

TC_SHARED_API void WriteString(JsonWriter& writer, std::string_view value);
TC_SHARED_API void WriteUInt64(JsonWriter& writer, uint64 value);
TC_SHARED_API void WriteInt64(JsonWriter& writer, int64 value);
TC_SHARED_API void WriteApiVersion(JsonWriter& writer, ApiVersion const& version);
TC_SHARED_API void WriteRejection(JsonWriter& writer, Rejection const& rejection);

TC_SHARED_API std::variant<RequestEnvelope, EnvelopeRejection> ParseRequestEnvelope(rapidjson::Document& document, std::string_view json,
    std::function<bool(std::string_view)> const& isKnownOperation, std::string_view serverName);
}

#endif
