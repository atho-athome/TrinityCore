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

#include "AdminAddonChannel.h"
#include "AdminApi.h"
#include "ChatPackets.h"
#include "Log.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "RBAC.h"
#include "Ruleset.h"
#include "StringConvert.h"
#include "StringFormat.h"
#include "WorldSession.h"
#include <algorithm>

namespace Trinity::Admin::Addon
{
namespace
{
Message ErrorMessage(ErrorCode code, uint16 id)
{
    return Message{ .Id = id, .Op = "ERR", .Payload = { { "code", std::string(ErrorCodeName(code)) } } };
}

std::string AdminPermissionList(std::set<uint32> const& permissions)
{
    std::string list;
    for (uint32 permission : permissions)
    {
        if (permission < MinManageablePermission || permission > MaxManageablePermission)
            continue;

        if (!list.empty())
            list += ',';
        list += std::to_string(permission);
    }
    return list;
}
}

bool IsWhisperToSelf(ChatMsg type, std::string const& target, Optional<ObjectGuid> const& targetGuid, Sender const& sender)
{
    if (type != CHAT_MSG_WHISPER)
        return false;

    if (targetGuid && !targetGuid->IsEmpty())
        return *targetGuid == sender.Guid;

    ExtendedPlayerName name = ExtractExtendedPlayerName(target);
    if (!normalizePlayerName(name.Name) || name.Name != sender.Name)
        return false;

    return name.Realm.empty() || name.Realm == sender.Realm;
}

bool IsAdminChannelMessage(std::string_view ruleset, std::string_view prefix)
{
    return ruleset == Trinity::Rules::ForeverRulesetName && IsChannelPrefix(prefix);
}

Route RouteAddonMessage(std::string_view ruleset, std::string_view prefix, bool channelEnabled, bool whisperToSelf)
{
    if (!IsAdminChannelMessage(ruleset, prefix))
        return Route::PassThrough;

    if (!channelEnabled || !whisperToSelf)
        return Route::Drop;

    return Route::Channel;
}

void Channel::Receive(std::string_view frame, Clock::time_point now)
{
    if (!_session.HasPermission(rbac::RBAC_PERM_ADMIN_ADDON_USE))
    {
        TC_LOG_DEBUG("server.admin.addon", "FCADM frame dropped: the session lacks ADMIN_ADDON_USE");
        return;
    }

    if (!TakeToken(now))
    {
        if (!_rateLimitAnswered)
        {
            _rateLimitAnswered = true;
            SendError(ErrorCode::RateLimited, ReadableId(frame));
        }
        return;
    }

    _rateLimitAnswered = false;

    if (ReadableId(frame) == 0)
    {
        SendError(ErrorCode::BadFrame, 0);
        return;
    }

    Reassembler::Result result = _reassembler.Add(frame, now);
    if (Error const* error = std::get_if<Error>(&result))
    {
        SendError(error->Code, error->Id);
        return;
    }

    if (Message const* request = std::get_if<Message>(&result))
    {
        auto remembered = std::ranges::find_if(_answers, [&](RememberedAnswer const& answer)
        {
            return answer.Request.Id == request->Id && answer.Request.Op == request->Op && answer.Request.Payload == request->Payload
                && now - answer.Received < RepeatWindow;
        });
        if (remembered != _answers.end())
        {
            Send(remembered->Frames);
            return;
        }

        Answer(*request, now);
    }
}

bool Channel::TakeToken(Clock::time_point now)
{
    constexpr uint64 CapacityMicros = RateLimitBurst * MicrosPerToken;

    if (_lastRefill && now > *_lastRefill)
    {
        uint64 elapsed = uint64(std::chrono::duration_cast<std::chrono::microseconds>(now - *_lastRefill).count());
        _tokenMicros = std::min(CapacityMicros, _tokenMicros + std::min(elapsed, CapacityMicros) * RateLimitPerSecond);
    }
    if (!_lastRefill || now > *_lastRefill)
        _lastRefill = now;

    if (_tokenMicros < MicrosPerToken)
        return false;

    _tokenMicros -= MicrosPerToken;
    return true;
}

Message Channel::Run(Message const& request)
{
    if (request.Op == "HELLO")
    {
        Optional<std::string_view> proto = FindField(request.Payload, "proto");
        Optional<uint32> protoVersion = proto ? Trinity::StringTo<uint32>(*proto) : Optional<uint32>();
        if (!FindField(request.Payload, "addon") || !protoVersion || *protoVersion < 1)
            return ErrorMessage(ErrorCode::BadPayload, request.Id);

        return Message{ .Id = request.Id, .Op = "CAPS", .Payload = {
            { "api", Trinity::StringFormat("{}.{}", CurrentApiVersion.Major, CurrentApiVersion.Minor) },
            { "proto", std::to_string(ProtocolVersion) },
            { "perms", AdminPermissionList(_session.Permissions()) } } };
    }

    return ErrorMessage(ErrorCode::UnknownOp, request.Id);
}

void Channel::Answer(Message const& request, Clock::time_point now)
{
    Optional<std::vector<std::string>> frames = Encode(Run(request));
    if (!frames)
        frames = Encode(ErrorMessage(ErrorCode::TooLarge, request.Id));

    if (_answers.size() >= RememberedAnswers)
        _answers.pop_front();
    _answers.push_back({ .Request = request, .Received = now, .Frames = *frames });

    Send(*frames);
}

void Channel::SendError(ErrorCode code, uint16 id)
{
    if (Optional<std::vector<std::string>> frames = Encode(ErrorMessage(code, id)))
        Send(*frames);
}

void Channel::Send(std::vector<std::string> const& frames)
{
    for (std::string const& frame : frames)
        _session.Send(frame);
}

bool WorldSessionChannel::HasPermission(uint32 permission)
{
    return _worldSession.HasPermission(permission);
}

std::set<uint32> WorldSessionChannel::Permissions()
{
    if (rbac::RBACData const* rbac = _worldSession.GetRBACData())
        return rbac->GetPermissions();
    return {};
}

void WorldSessionChannel::Send(std::string const& frame)
{
    Player* player = _worldSession.GetPlayer();
    if (!player)
        return;

    WorldPackets::Chat::Chat packet;
    packet.Initialize(CHAT_MSG_WHISPER, LANG_ADDON, player, player, frame, 0, "", DEFAULT_LOCALE, Prefix);
    _worldSession.SendPacket(packet.Write());
}
}
