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
#include "ObjectGuid.h"
#include "SharedDefines.h"
#include <deque>
#include <set>

class Player;
class WorldSession;

namespace Trinity::Admin
{
enum class AddonPushKind : uint32;
}

namespace Trinity::Admin::Addon
{
constexpr uint64 RateLimitBurst = 40;
constexpr uint64 RateLimitPerSecond = 20;
constexpr uint64 MicrosPerToken = 1000000;
constexpr std::size_t RememberedAnswers = 16;
constexpr std::chrono::seconds RepeatWindow{ 30 };

enum class Route : uint8
{
    PassThrough,
    Drop,
    Channel
};

struct Sender
{
    ObjectGuid Guid;
    std::string_view Name;
    std::string_view Realm;
};

enum class ToolbarOp : uint8
{
    Gm,
    Invis,
    Fly,
    Speed,
    Appear,
    Summon,
    Unstuck
};

struct ToolbarRequest
{
    ToolbarOp Op = ToolbarOp::Gm;
    bool On = false;
    float Rate = 0.0f;
    std::string RateText;
    std::string Name;
};

enum class ToolbarOutcome : uint8
{
    Done,
    NotFound,
    NotOnline,
    Failed
};

struct ToolbarResult
{
    ToolbarOutcome Outcome = ToolbarOutcome::Failed;
    std::string Name;
};

struct RestartNotice
{
    uint32 InSeconds = 0;
    bool Restart = false;
    std::string Reason;
    bool Cancel = false;
};

TC_GAME_API Optional<ToolbarOp> ToolbarOpFromName(std::string_view op);

TC_GAME_API std::string_view ToolbarOpName(ToolbarOp op);

TC_GAME_API Optional<ToolbarRequest> ParseToolbarRequest(ToolbarOp op, Fields const& fields);

TC_GAME_API std::string_view PushKindName(AddonPushKind kind);

TC_GAME_API Message PushMessage(AddonPushKind kind, std::string_view text, std::string_view from);

TC_GAME_API Message RestartMessage(RestartNotice const& notice);

TC_GAME_API void BroadcastRestart(RestartNotice const& notice);

TC_GAME_API bool IsWhisperToSelf(ChatMsg type, std::string const& target, Optional<ObjectGuid> const& targetGuid, Sender const& sender);

TC_GAME_API bool IsAdminChannelMessage(std::string_view ruleset, std::string_view prefix);

TC_GAME_API Route RouteAddonMessage(std::string_view ruleset, std::string_view prefix, bool channelEnabled, bool whisperToSelf);

class TC_GAME_API Channel
{
public:
    class Session
    {
    public:
        virtual ~Session() = default;
        virtual bool HasPermission(uint32 permission) = 0;
        virtual std::set<uint32> Permissions() = 0;
        virtual void Send(std::string const& frame) = 0;
        virtual ToolbarResult RunToolbar(ToolbarRequest const& request) = 0;
        virtual Optional<RestartNotice> PendingRestart() = 0;
    };

    explicit Channel(Session& session) : _session(session) { }

    void Receive(std::string_view frame, Clock::time_point now);

    bool CanPush();
    bool Push(Message const& message);

private:
    bool TakeToken(Clock::time_point now);
    bool Answer(Message const& request, Clock::time_point now);
    void SendError(ErrorCode code, uint16 id);
    void Send(std::vector<std::string> const& frames);
    Message Run(Message const& request);

    struct RememberedAnswer
    {
        Message Request;
        Clock::time_point Received;
        std::vector<std::string> Frames;
        bool Caps = false;
    };

    Session& _session;
    Reassembler _reassembler;
    std::deque<RememberedAnswer> _answers;
    uint64 _tokenMicros = RateLimitBurst * MicrosPerToken;
    Optional<Clock::time_point> _lastRefill;
    bool _rateLimitAnswered = false;
    bool _helloCompleted = false;
};

class TC_GAME_API WorldSessionChannel final : public Channel::Session
{
public:
    explicit WorldSessionChannel(WorldSession& session) : _worldSession(session), _channel(*this) { }

    void Receive(std::string_view frame) { _channel.Receive(frame, Clock::now()); }
    bool Push(Message const& message) { return _channel.Push(message); }

    bool HasPermission(uint32 permission) override;
    std::set<uint32> Permissions() override;
    void Send(std::string const& frame) override;
    ToolbarResult RunToolbar(ToolbarRequest const& request) override;
    Optional<RestartNotice> PendingRestart() override;

private:
    ToolbarResult RunToolbarOn(Player* self, ToolbarRequest const& request);

    WorldSession& _worldSession;
    Channel _channel;
};
}

#endif
