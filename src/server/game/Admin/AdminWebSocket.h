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

#ifndef TRINITYCORE_ADMIN_WEB_SOCKET_H
#define TRINITYCORE_ADMIN_WEB_SOCKET_H

#include "Define.h"
#include <chrono>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace Trinity::Admin::WebSocket
{
constexpr std::size_t MaxClientPayload = 4096;

constexpr uint16 CloseNormal = 1000;
constexpr uint16 CloseProtocolError = 1002;
constexpr uint16 CloseMessageTooBig = 1009;

enum class Opcode : uint8
{
    Continuation = 0x0,
    Text         = 0x1,
    Binary       = 0x2,
    Close        = 0x8,
    Ping         = 0x9,
    Pong         = 0xA
};

struct UpgradeRequest
{
    std::string_view Upgrade;
    std::string_view Connection;
    std::string_view Version;
    std::string_view Key;
};

struct ClientData
{
    std::size_t Consumed = 0;
    std::vector<uint8> Reply;
    bool Close = false;
};

TC_GAME_API bool IsUpgradeRequest(UpgradeRequest const& request);
TC_GAME_API std::string AcceptKey(std::string_view key);
TC_GAME_API std::string UpgradeResponse(std::string_view key);

TC_GAME_API std::vector<uint8> EncodeFrame(Opcode opcode, std::span<uint8 const> payload);
TC_GAME_API std::vector<uint8> EncodeText(std::string_view text);
TC_GAME_API std::vector<uint8> EncodeTexts(std::span<std::string const> texts);
TC_GAME_API std::vector<uint8> EncodeClose(uint16 code);

TC_GAME_API ClientData HandleClientData(std::span<uint8 const> data);

class IdleTimer
{
public:
    using Clock = std::chrono::steady_clock;

    IdleTimer(Clock::duration limit, Clock::time_point now) : _limit(limit), _lastFrame(now) { }

    void Touch(Clock::time_point now) { _lastFrame = now; }
    bool IsExpired(Clock::time_point now) const { return now - _lastFrame >= _limit; }

private:
    Clock::duration _limit;
    Clock::time_point _lastFrame;
};
}

#endif
