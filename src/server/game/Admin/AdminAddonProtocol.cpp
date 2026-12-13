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

#include "AdminAddonProtocol.h"
#include "StringFormat.h"
#include "Util.h"
#include <algorithm>

namespace Trinity::Admin::Addon
{
namespace
{
bool NeedsEscape(uint8 byte)
{
    return byte < 0x20 || byte == 0x7F || byte == '%' || byte == ';' || byte == '=' || byte == '|';
}

bool IsUtf8Continuation(char byte)
{
    return (uint8(byte) & 0xC0) == 0x80;
}

std::vector<std::string_view> Split(std::string_view payload, std::size_t budget)
{
    std::vector<std::string_view> parts;
    std::size_t position = 0;
    while (position < payload.size())
    {
        std::size_t end = std::min(position + budget, payload.size());
        if (end < payload.size())
        {
            if (payload[end - 1] == '%')
                end -= 1;
            else if (end - position >= 2 && payload[end - 2] == '%')
                end -= 2;

            std::size_t boundary = end;
            while (boundary > position && IsUtf8Continuation(payload[boundary]))
                --boundary;
            if (boundary > position)
                end = boundary;
        }

        parts.push_back(payload.substr(position, end - position));
        position = end;
    }

    if (parts.empty())
        parts.emplace_back();

    return parts;
}

Optional<uint32> ParseNumber(std::string_view text, uint32 max)
{
    if (text.empty() || text.size() > 5 || (text.size() > 1 && text[0] == '0'))
        return {};

    uint32 value = 0;
    for (char c : text)
    {
        if (c < '0' || c > '9')
            return {};
        value = value * 10 + uint32(c - '0');
    }

    if (value > max)
        return {};

    return value;
}

bool IsValidOp(std::string_view op)
{
    if (op.empty() || op.size() > 16 || op[0] < 'A' || op[0] > 'Z')
        return false;

    return std::ranges::all_of(op, [](char c) { return (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_'; });
}

bool IsValidKey(std::string_view key)
{
    if (key.empty() || key.size() > 32)
        return false;

    return std::ranges::all_of(key, [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_'; });
}

Optional<uint8> HexValue(char c)
{
    if (c >= '0' && c <= '9')
        return uint8(c - '0');
    if (c >= 'A' && c <= 'F')
        return uint8(c - 'A' + 10);
    return {};
}

std::vector<std::string_view> SplitOn(std::string_view text, char separator)
{
    std::vector<std::string_view> parts;
    std::size_t start = 0;
    while (true)
    {
        std::size_t end = text.find(separator, start);
        parts.push_back(text.substr(start, end == std::string_view::npos ? std::string_view::npos : end - start));
        if (end == std::string_view::npos)
            return parts;
        start = end + 1;
    }
}

constexpr uint32 MaxId = 65535;

struct Frame
{
    uint16 Id = 0;
    uint32 Seq = 0;
    uint32 Total = 0;
    std::string_view Op;
    std::string_view Data;
};

Optional<Frame> ParseFrame(std::string_view text)
{
    if (text.size() > MaxFrameBytes)
        return {};

    std::vector<std::string_view> parts = SplitOn(text, '|');
    if (parts.size() != 5 || parts[0] != "v1")
        return {};

    Optional<uint32> id = ParseNumber(parts[1], MaxId);
    if (!id)
        return {};

    std::size_t slash = parts[2].find('/');
    if (slash == std::string_view::npos)
        return {};

    Optional<uint32> total = ParseNumber(parts[2].substr(slash + 1), MaxParts);
    if (!total || *total == 0)
        return {};

    Optional<uint32> seq = ParseNumber(parts[2].substr(0, slash), *total);
    if (!seq || *seq == 0)
        return {};

    if (!IsValidOp(parts[3]))
        return {};

    if (std::ranges::any_of(parts[4], [](char c) { return uint8(c) < 0x20 || uint8(c) == 0x7F; }))
        return {};

    return Frame{ .Id = uint16(*id), .Seq = *seq, .Total = *total, .Op = parts[3], .Data = parts[4] };
}

Reassembler::Result Complete(uint16 id, std::string_view op, std::string_view payload)
{
    Optional<Fields> fields = DecodePayload(payload);
    if (!fields)
        return Error{ .Code = ErrorCode::BadPayload, .Id = id };

    return Message{ .Id = id, .Op = std::string(op), .Payload = std::move(*fields) };
}
}

bool IsFieldKey(std::string_view key)
{
    return IsValidKey(key);
}

bool IsChannelPrefix(std::string_view prefix)
{
    return StringEqualI(prefix.substr(0, prefix.find('\0')), Prefix);
}

std::string_view ErrorCodeName(ErrorCode code)
{
    switch (code)
    {
        case ErrorCode::BadFrame: return "bad_frame";
        case ErrorCode::BadPayload: return "bad_payload";
        case ErrorCode::UnknownOp: return "unknown_op";
        case ErrorCode::RateLimited: return "rate_limited";
        case ErrorCode::TooLarge: return "too_large";
        case ErrorCode::PermissionDenied: return "permission_denied";
        case ErrorCode::Invalid: return "invalid";
        case ErrorCode::NotFound: return "not_found";
        case ErrorCode::NotOnline: return "not_online";
        case ErrorCode::Failed: return "failed";
        case ErrorCode::AlreadyBanned: return "already_banned";
        case ErrorCode::IpNotKnown: return "ip_not_known";
        case ErrorCode::Unavailable: return "unavailable";
        case ErrorCode::ItemNotFound: return "item_not_found";
        case ErrorCode::CreatureNotFound: return "creature_not_found";
        case ErrorCode::SpawnNotFound: return "spawn_not_found";
        case ErrorCode::NoGround: return "no_ground";
        case ErrorCode::GridNotLoaded: return "grid_not_loaded";
        case ErrorCode::MapNotPersistent: return "map_not_persistent";
        case ErrorCode::NoTarget: return "no_target";
        case ErrorCode::QuestNotFound: return "quest_not_found";
        case ErrorCode::SpellNotFound: return "spell_not_found";
        case ErrorCode::HigherSecurity: return "higher_security";
    }
    return "bad_frame";
}

std::string EncodePayload(Fields const& fields)
{
    static constexpr char HexDigits[] = "0123456789ABCDEF";

    std::string payload;
    for (auto const& [key, value] : fields)
    {
        if (!payload.empty())
            payload += ';';

        payload += key;
        payload += '=';
        for (char c : value)
        {
            uint8 byte = uint8(c);
            if (NeedsEscape(byte))
            {
                payload += '%';
                payload += HexDigits[byte >> 4];
                payload += HexDigits[byte & 0xF];
            }
            else
                payload += c;
        }
    }
    return payload;
}

Optional<std::vector<std::string>> Encode(Message const& message)
{
    std::string const payload = EncodePayload(message.Payload);
    for (uint32 total = 1; total <= MaxParts; ++total)
    {
        std::size_t const headerLength = Trinity::StringFormat("v1|{}|{}/{}|{}|", message.Id, total, total, message.Op).size();
        if (headerLength >= MaxFrameBytes)
            return {};

        std::vector<std::string_view> parts = Split(payload, MaxFrameBytes - headerLength);
        if (parts.size() > total)
            continue;

        std::vector<std::string> frames;
        frames.reserve(parts.size());
        for (std::size_t i = 0; i < parts.size(); ++i)
            frames.push_back(Trinity::StringFormat("v1|{}|{}/{}|{}|{}", message.Id, i + 1, parts.size(), message.Op, parts[i]));
        return frames;
    }
    return {};
}

Optional<Fields> DecodePayload(std::string_view payload)
{
    Fields fields;
    if (payload.empty())
        return fields;

    for (std::string_view field : SplitOn(payload, ';'))
    {
        std::size_t equals = field.find('=');
        if (equals == std::string_view::npos)
            return {};

        std::string_view key = field.substr(0, equals);
        std::string_view escaped = field.substr(equals + 1);
        if (!IsValidKey(key) || FindField(fields, key) || escaped.find('=') != std::string_view::npos)
            return {};

        std::string value;
        value.reserve(escaped.size());
        for (std::size_t i = 0; i < escaped.size(); ++i)
        {
            if (escaped[i] != '%')
            {
                value += escaped[i];
                continue;
            }

            if (i + 2 >= escaped.size())
                return {};

            Optional<uint8> high = HexValue(escaped[i + 1]);
            Optional<uint8> low = HexValue(escaped[i + 2]);
            if (!high || !low)
                return {};

            value += char((*high << 4) | *low);
            i += 2;
        }

        fields.emplace_back(std::string(key), std::move(value));
    }
    return fields;
}

uint16 ReadableId(std::string_view text)
{
    std::vector<std::string_view> parts = SplitOn(text.substr(0, MaxFrameBytes), '|');
    if (parts.size() < 2 || parts[0] != "v1")
        return 0;

    return uint16(ParseNumber(parts[1], MaxId).value_or(0));
}

Optional<std::string_view> FindField(Fields const& fields, std::string_view key)
{
    for (auto const& [fieldKey, value] : fields)
        if (fieldKey == key)
            return std::string_view(value);
    return {};
}

Reassembler::Result Reassembler::Add(std::string_view text, Clock::time_point now)
{
    std::erase_if(_incomplete, [now](auto const& entry) { return now - entry.second.FirstSeen >= IncompleteMessageLifetime; });

    Optional<Frame> frame = ParseFrame(text);
    if (!frame)
        return Error{ .Code = ErrorCode::BadFrame, .Id = ReadableId(text) };

    auto itr = _incomplete.find(frame->Id);
    if (itr == _incomplete.end())
    {
        if (frame->Total == 1)
            return Complete(frame->Id, frame->Op, frame->Data);

        if (_incomplete.size() >= MaxIncompleteMessages)
            _incomplete.erase(std::ranges::min_element(_incomplete, {}, [](auto const& entry) { return entry.second.FirstSeen; }));

        Incomplete& incomplete = _incomplete[frame->Id];
        incomplete.Total = frame->Total;
        incomplete.Op = std::string(frame->Op);
        incomplete.Parts.resize(frame->Total);
        incomplete.Parts[frame->Seq - 1] = std::string(frame->Data);
        incomplete.Received = 1;
        incomplete.FirstSeen = now;
        return Pending{};
    }

    Incomplete& incomplete = itr->second;
    if (incomplete.Total != frame->Total || incomplete.Op != frame->Op || incomplete.Parts[frame->Seq - 1])
    {
        _incomplete.erase(itr);
        return Error{ .Code = ErrorCode::BadFrame, .Id = frame->Id };
    }

    incomplete.Parts[frame->Seq - 1] = std::string(frame->Data);
    if (++incomplete.Received < incomplete.Total)
        return Pending{};

    std::string payload;
    for (Optional<std::string> const& part : incomplete.Parts)
        payload += *part;

    std::string op = std::move(incomplete.Op);
    _incomplete.erase(itr);
    return Complete(frame->Id, op, payload);
}
}
