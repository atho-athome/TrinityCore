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

#ifndef TRINITYCORE_ADMIN_ADDON_CHANNEL_H
#define TRINITYCORE_ADMIN_ADDON_CHANNEL_H

#include "AdminAddonProtocol.h"
#include <deque>
#include <set>

class WorldSession;

namespace Trinity::Admin::Addon
{
constexpr uint64 RateLimitBurst = 40;
constexpr uint64 RateLimitPerSecond = 20;
constexpr std::size_t RememberedAnswers = 16;

struct Delivery
{
    bool Enabled = false;
    bool WhisperToSelf = false;
};

class TC_GAME_API Channel
{
public:
    using Clock = std::chrono::steady_clock;

    class Session
    {
    public:
        virtual ~Session() = default;
        virtual bool HasPermission(uint32 permission) = 0;
        virtual std::set<uint32> Permissions() = 0;
        virtual void Send(std::string const& frame) = 0;
    };

    explicit Channel(Session& session) : _session(session) { }

    void Receive(Delivery delivery, std::string_view frame, Clock::time_point now);

private:
    bool TakeToken(Clock::time_point now);
    void Answer(Message const& request);
    void SendError(ErrorCode code, uint16 id);
    void Send(std::vector<std::string> const& frames);
    Message Run(Message const& request);

    Session& _session;
    Reassembler _reassembler;
    std::deque<std::pair<uint16, std::vector<std::string>>> _answers;
    uint64 _tokenMicros = RateLimitBurst * 1000000;
    Optional<Clock::time_point> _lastRefill;
    bool _rateLimitAnswered = false;
};

class TC_GAME_API WorldSessionChannel final : public Channel::Session
{
public:
    explicit WorldSessionChannel(WorldSession& session) : _worldSession(session), _channel(*this) { }

    void Receive(Delivery delivery, std::string_view frame) { _channel.Receive(delivery, frame, Channel::Clock::now()); }

    bool HasPermission(uint32 permission) override;
    std::set<uint32> Permissions() override;
    void Send(std::string const& frame) override;

private:
    WorldSession& _worldSession;
    Channel _channel;
};
}

#endif
