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
#include "Player.h"
#include "RBAC.h"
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

void Channel::Receive(Delivery delivery, std::string_view frame, Clock::time_point now)
{
    if (!delivery.Enabled)
    {
        TC_LOG_TRACE("server.admin.addon", "FCADM frame dropped: Admin.Addon.Enable is off");
        return;
    }

    if (!delivery.WhisperToSelf)
    {
        TC_LOG_DEBUG("server.admin.addon", "FCADM frame dropped: not a whisper to the sender");
        return;
    }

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

    Reassembler::Result result = _reassembler.Add(frame, now);
    if (Error const* error = std::get_if<Error>(&result))
    {
        if (error->Code == ErrorCode::BadPayload)
        {
            Answer(ErrorMessage(error->Code, error->Id));
            return;
        }

        SendError(error->Code, error->Id);
        return;
    }

    if (Message const* request = std::get_if<Message>(&result))
    {
        auto remembered = std::ranges::find(_answers, request->Id, &decltype(_answers)::value_type::first);
        if (remembered != _answers.end())
        {
            Send(remembered->second);
            return;
        }

        Answer(Run(*request));
    }
}

bool Channel::TakeToken(Clock::time_point now)
{
    constexpr uint64 TokenMicros = 1000000;
    constexpr uint64 CapacityMicros = RateLimitBurst * TokenMicros;

    if (_lastRefill && now > *_lastRefill)
    {
        uint64 elapsed = uint64(std::chrono::duration_cast<std::chrono::microseconds>(now - *_lastRefill).count());
        _tokenMicros = std::min(CapacityMicros, _tokenMicros + std::min(elapsed, CapacityMicros) * RateLimitPerSecond);
    }
    if (!_lastRefill || now > *_lastRefill)
        _lastRefill = now;

    if (_tokenMicros < TokenMicros)
        return false;

    _tokenMicros -= TokenMicros;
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

void Channel::Answer(Message const& answer)
{
    Optional<std::vector<std::string>> frames = Encode(answer);
    if (!frames)
        frames = Encode(ErrorMessage(ErrorCode::TooLarge, answer.Id));

    if (_answers.size() >= RememberedAnswers)
        _answers.pop_front();
    _answers.emplace_back(answer.Id, *frames);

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
