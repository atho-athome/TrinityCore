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

#ifndef TRINITYCORE_ADMIN_ADDON_PROTOCOL_H
#define TRINITYCORE_ADMIN_ADDON_PROTOCOL_H

#include "Define.h"
#include "Optional.h"
#include <chrono>
#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace Trinity::Admin::Addon
{
constexpr std::string_view Prefix = "FCADM";
constexpr uint32 ProtocolVersion = 1;
constexpr std::size_t MaxFrameBytes = 255;
constexpr uint32 MaxParts = 32;
constexpr std::size_t MaxIncompleteMessages = 4;
constexpr std::chrono::seconds IncompleteMessageLifetime{ 10 };

using Clock = std::chrono::steady_clock;

enum class ErrorCode : uint8
{
    BadFrame,
    BadPayload,
    UnknownOp,
    RateLimited,
    TooLarge,
    PermissionDenied,
    Invalid,
    NotFound,
    NotOnline,
    Failed,
    AlreadyBanned,
    IpNotKnown,
    Unavailable,
    ItemNotFound,
    CreatureNotFound,
    SpawnNotFound,
    NoGround,
    GridNotLoaded,
    MapNotPersistent,
    NoTarget,
    QuestNotFound,
    SpellNotFound,
    HigherSecurity
};

TC_GAME_API bool IsChannelPrefix(std::string_view prefix);

TC_GAME_API bool IsFieldKey(std::string_view key);

TC_GAME_API std::string_view ErrorCodeName(ErrorCode code);

using Field = std::pair<std::string, std::string>;
using Fields = std::vector<Field>;

struct Message
{
    uint16 Id = 0;
    std::string Op;
    Fields Payload;
};

struct Error
{
    ErrorCode Code = ErrorCode::BadFrame;
    uint16 Id = 0;
};

TC_GAME_API std::string EncodePayload(Fields const& fields);
TC_GAME_API Optional<Fields> DecodePayload(std::string_view payload);

TC_GAME_API Optional<std::vector<std::string>> Encode(Message const& message);

TC_GAME_API uint16 ReadableId(std::string_view frame);

TC_GAME_API Optional<std::string_view> FindField(Fields const& fields, std::string_view key);

class TC_GAME_API Reassembler
{
public:
    struct Pending { };
    using Result = std::variant<Pending, Message, Error>;

    Result Add(std::string_view frame, Clock::time_point now);

    std::size_t IncompleteCount() const { return _incomplete.size(); }

private:
    struct Incomplete
    {
        uint32 Total = 0;
        std::string Op;
        std::vector<Optional<std::string>> Parts;
        uint32 Received = 0;
        Clock::time_point FirstSeen;
    };

    std::map<uint16, Incomplete> _incomplete;
};
}

#endif
