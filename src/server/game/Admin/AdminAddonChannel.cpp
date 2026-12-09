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
#include "AccountMgr.h"
#include "AdminApi.h"
#include "CharacterCache.h"
#include "ChatPackets.h"
#include "DatabaseEnv.h"
#include "Group.h"
#include "Language.h"
#include "Log.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "RBAC.h"
#include "RealmList.h"
#include "Ruleset.h"
#include "StringConvert.h"
#include "StringFormat.h"
#include "World.h"
#include "WorldSession.h"
#include <algorithm>
#include <cmath>

namespace Trinity::Admin::Addon
{
namespace
{
Message ErrorMessage(ErrorCode code, uint16 id)
{
    return Message{ .Id = id, .Op = "ERR", .Payload = { { "code", std::string(ErrorCodeName(code)) } } };
}

Message PermissionDenied(uint16 id, uint32 permission)
{
    Message message = ErrorMessage(ErrorCode::PermissionDenied, id);
    message.Payload.emplace_back("perm", std::to_string(permission));
    return message;
}

constexpr std::pair<ToolbarOp, std::string_view> ToolbarOpNames[] = { { ToolbarOp::Gm, "GM" }, { ToolbarOp::Invis, "INVIS" },
    { ToolbarOp::Fly, "FLY" }, { ToolbarOp::Speed, "SPEED" }, { ToolbarOp::Appear, "APPEAR" }, { ToolbarOp::Summon, "SUMMON" },
    { ToolbarOp::Unstuck, "UNSTUCK" } };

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

Optional<ToolbarOp> ToolbarOpFromName(std::string_view op)
{
    for (auto const& [value, name] : ToolbarOpNames)
        if (name == op)
            return value;
    return {};
}

std::string_view ToolbarOpName(ToolbarOp op)
{
    for (auto const& [value, name] : ToolbarOpNames)
        if (value == op)
            return name;
    return "";
}

Optional<ToolbarRequest> ParseToolbarRequest(ToolbarOp op, Fields const& fields)
{
    ToolbarRequest request{ .Op = op };
    switch (op)
    {
        case ToolbarOp::Gm:
        case ToolbarOp::Invis:
        case ToolbarOp::Fly:
        {
            if (fields.size() != 1 || fields[0].first != "on" || (fields[0].second != "0" && fields[0].second != "1"))
                return {};
            request.On = fields[0].second == "1";
            return request;
        }
        case ToolbarOp::Speed:
        {
            if (fields.size() != 1 || fields[0].first != "rate")
                return {};
            std::string const& text = fields[0].second;
            auto isDigit = [](char c) { return c >= '0' && c <= '9'; };
            std::string_view whole = std::string_view(text).substr(0, text.find('.'));
            std::string_view fraction = whole.size() < text.size() ? std::string_view(text).substr(whole.size() + 1) : std::string_view();
            if (whole.empty() || !std::ranges::all_of(whole, isDigit) || (whole.size() < text.size() && fraction.empty())
                || !std::ranges::all_of(fraction, isDigit))
                return {};
            Optional<float> rate = Trinity::StringTo<float>(text);
            if (!rate || *rate < 0.1f || *rate > 50.0f)
                return {};
            request.Rate = *rate;
            request.RateText = text;
            return request;
        }
        case ToolbarOp::Appear:
        case ToolbarOp::Summon:
        case ToolbarOp::Unstuck:
        {
            if (op == ToolbarOp::Unstuck && fields.empty())
                return request;
            if (fields.size() != 1 || fields[0].first != "name" || fields[0].second.empty())
                return {};
            request.Name = fields[0].second;
            return request;
        }
    }
    return {};
}

std::string_view PushKindName(AddonPushKind kind)
{
    return kind == AddonPushKind::Task ? "task" : "message";
}

Message PushMessage(AddonPushKind kind, std::string_view text, std::string_view from)
{
    return Message{ .Id = 0, .Op = "PUSH", .Payload = { { "kind", std::string(PushKindName(kind)) }, { "text", std::string(text) }, { "from", std::string(from) } } };
}

Message RestartMessage(RestartNotice const& notice)
{
    Message message{ .Id = 0, .Op = "RESTART", .Payload = { { "in", std::to_string(notice.Cancel ? 0 : notice.InSeconds) },
        { "restart", notice.Restart && !notice.Cancel ? "1" : "0" }, { "reason", notice.Cancel ? std::string() : notice.Reason } } };
    if (notice.Cancel)
        message.Payload.emplace_back("cancel", "1");
    return message;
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
        bool caps = false;
        if (remembered != _answers.end())
        {
            Send(remembered->Frames);
            caps = remembered->Caps;
        }
        else
            caps = Answer(*request, now);

        if (caps)
            if (Optional<RestartNotice> restart = _session.PendingRestart())
                Push(RestartMessage(*restart));
    }
}

bool Channel::CanPush()
{
    return _helloCompleted && _session.HasPermission(rbac::RBAC_PERM_ADMIN_ADDON_USE);
}

bool Channel::Push(Message const& message)
{
    if (!CanPush())
        return false;

    Optional<std::vector<std::string>> frames = Encode(message);
    if (!frames)
        return false;

    Send(*frames);
    return true;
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

        _helloCompleted = true;
        return Message{ .Id = request.Id, .Op = "CAPS", .Payload = {
            { "api", Trinity::StringFormat("{}.{}", CurrentApiVersion.Major, CurrentApiVersion.Minor) },
            { "proto", std::to_string(ProtocolVersion) },
            { "perms", AdminPermissionList(_session.Permissions()) } } };
    }

    if (Optional<ToolbarOp> op = ToolbarOpFromName(request.Op))
    {
        if (!_session.HasPermission(rbac::RBAC_PERM_ADMIN_CHAR_MODIFY))
            return PermissionDenied(request.Id, rbac::RBAC_PERM_ADMIN_CHAR_MODIFY);

        Optional<ToolbarRequest> toolbar = ParseToolbarRequest(*op, request.Payload);
        if (!toolbar)
            return ErrorMessage(ErrorCode::Invalid, request.Id);

        ToolbarResult result = _session.RunToolbar(*toolbar);
        switch (result.Outcome)
        {
            case ToolbarOutcome::Done:
                break;
            case ToolbarOutcome::NotFound:
                return ErrorMessage(ErrorCode::NotFound, request.Id);
            case ToolbarOutcome::NotOnline:
                return ErrorMessage(ErrorCode::NotOnline, request.Id);
            case ToolbarOutcome::Failed:
                return ErrorMessage(ErrorCode::Failed, request.Id);
        }

        Message ok{ .Id = request.Id, .Op = "OK" };
        switch (toolbar->Op)
        {
            case ToolbarOp::Gm:
            case ToolbarOp::Invis:
            case ToolbarOp::Fly:
                ok.Payload.emplace_back("on", toolbar->On ? "1" : "0");
                break;
            case ToolbarOp::Speed:
                ok.Payload.emplace_back("rate", toolbar->RateText);
                break;
            case ToolbarOp::Appear:
            case ToolbarOp::Summon:
            case ToolbarOp::Unstuck:
                ok.Payload.emplace_back("name", result.Name);
                break;
        }
        return ok;
    }

    return ErrorMessage(ErrorCode::UnknownOp, request.Id);
}

bool Channel::Answer(Message const& request, Clock::time_point now)
{
    Message answer = Run(request);
    Optional<std::vector<std::string>> frames = Encode(answer);
    if (!frames)
    {
        answer = ErrorMessage(ErrorCode::TooLarge, request.Id);
        frames = Encode(answer);
    }

    bool caps = answer.Op == "CAPS";
    if (_answers.size() >= RememberedAnswers)
        _answers.pop_front();
    _answers.push_back({ .Request = request, .Received = now, .Frames = *frames, .Caps = caps });

    Send(*frames);
    return caps;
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

namespace Trinity::Admin::Addon
{
namespace
{
constexpr uint32 GmInvisibleAura = 37800;

struct PendingShutdown
{
    bool Restart = false;
    std::string Reason;
};

PendingShutdown& LastShutdown()
{
    static PendingShutdown shutdown;
    return shutdown;
}

std::string ToolbarFields(ToolbarRequest const& request)
{
    switch (request.Op)
    {
        case ToolbarOp::Gm:
        case ToolbarOp::Invis:
        case ToolbarOp::Fly:
            return request.On ? "on=1" : "on=0";
        case ToolbarOp::Speed:
            return "rate=" + request.RateText;
        default:
            return request.Name.empty() ? std::string() : "name=" + request.Name;
    }
}

bool IsReady(Player const* player)
{
    return player && player->IsInWorld() && !player->IsBeingTeleported();
}

ToolbarResult Done(std::string name = {})
{
    return { .Outcome = ToolbarOutcome::Done, .Name = std::move(name) };
}

ToolbarResult Outcome(ToolbarOutcome outcome)
{
    return { .Outcome = outcome };
}

void StopFlightOrRemember(Player* player)
{
    if (player->IsInFlight())
        player->FinishTaxiFlight();
    else
        player->SaveRecallPosition();
}

void JoinBattleground(Player* moved, Player const* anchor)
{
    if (moved->GetBattlegroundId() && moved->GetBattlegroundId() != anchor->GetBattlegroundId())
        moved->LeaveBattleground(false, true);

    if (anchor->GetMap()->IsBattlegroundOrArena())
    {
        moved->SetBattlegroundId(anchor->GetBattlegroundId(), anchor->GetBattlegroundTypeId(), BATTLEGROUND_QUEUE_NONE);
        if (!moved->GetMap()->IsBattlegroundOrArena())
            moved->SetBattlegroundEntryPoint();
    }
}

bool MoveBeside(Player* moved, Player* anchor, TeleportToOptions options)
{
    float x, y, z;
    anchor->GetClosePoint(x, y, z, moved->GetCombatReach(), 1.0f);
    if (std::fabs(z - anchor->GetPositionZ()) > 2.0f)
        z = anchor->GetPositionZ();

    if (!moved->TeleportTo(anchor->GetMapId(), x, y, z, moved->GetAbsoluteAngle(anchor), options, anchor->GetInstanceId()))
        return false;

    PhasingHandler::InheritPhaseShift(moved, anchor);
    moved->UpdateObjectVisibility();
    return true;
}

ToolbarResult Appear(Player* self, Player* target)
{
    Map* map = target->GetMap();
    if (map->IsBattlegroundOrArena() && !self->IsGameMaster())
        return Outcome(ToolbarOutcome::Failed);

    if (map->IsDungeon())
    {
        if (self->GetGroup() ? self->GetGroup() != target->GetGroup() : !self->IsGameMaster())
            return Outcome(ToolbarOutcome::Failed);

        if (map->IsRaid())
        {
            self->SetRaidDifficultyID(target->GetRaidDifficultyID());
            self->SetLegacyRaidDifficultyID(target->GetLegacyRaidDifficultyID());
        }
        else
            self->SetDungeonDifficultyID(target->GetDungeonDifficultyID());
    }

    JoinBattleground(self, target);
    StopFlightOrRemember(self);
    if (!MoveBeside(self, target, TELE_TO_GM_MODE))
        return Outcome(ToolbarOutcome::Failed);

    return Done(target->GetName());
}

ToolbarResult Summon(Player* self, Player* target)
{
    Map* map = self->GetMap();
    if (map->IsBattlegroundOrArena() && !self->IsGameMaster())
        return Outcome(ToolbarOutcome::Failed);

    if (map->IsDungeon())
    {
        Map const* targetMap = target->GetMap();
        Player* leader = nullptr;
        if (Group* group = target->GetGroup())
            leader = ObjectAccessor::GetPlayer(map, group->GetLeaderGUID());

        bool sameMap = targetMap->GetId() == map->GetId();
        bool targetInside = sameMap && targetMap->GetInstanceId() == map->GetInstanceId();
        bool leaderInside = leader && leader->GetMapId() == map->GetId() && leader->GetInstanceId() == map->GetInstanceId();
        if ((!leaderInside && !targetInside) || (sameMap && !targetInside))
            return Outcome(ToolbarOutcome::Failed);
    }

    JoinBattleground(target, self);
    StopFlightOrRemember(target);
    if (!MoveBeside(target, self, TELE_TO_NONE))
        return Outcome(ToolbarOutcome::Failed);

    return Done(target->GetName());
}

ToolbarResult Unstuck(ObjectGuid guid, std::string const& name)
{
    if (Player* target = ObjectAccessor::FindConnectedPlayer(guid))
    {
        if (!IsReady(target) || target->IsInCombat() || target->IsInFlight())
            return Outcome(ToolbarOutcome::Failed);

        if (!target->TeleportTo(target->m_homebind))
            return Outcome(ToolbarOutcome::Failed);

        return Done(name);
    }

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_CHAR_HOMEBIND);
    stmt->setUInt64(0, guid.GetCounter());
    PreparedQueryResult result = CharacterDatabase.Query(stmt);
    if (!result)
        return Outcome(ToolbarOutcome::Failed);

    ::Field* fields = result->Fetch();
    CharacterDatabaseTransaction direct;
    Player::SavePositionInDB(WorldLocation(fields[0].GetUInt16(), fields[2].GetFloat(), fields[3].GetFloat(), fields[4].GetFloat(),
        fields[5].GetFloat()), fields[1].GetUInt16(), guid, direct);
    return Done(name);
}
}

void BroadcastRestart(RestartNotice const& notice)
{
    LastShutdown() = notice.Cancel ? PendingShutdown{} : PendingShutdown{ .Restart = notice.Restart, .Reason = notice.Reason };

    Message message = RestartMessage(notice);
    for (auto const& [accountId, session] : sWorld->GetAllSessions())
        if (WorldSessionChannel* channel = session->GetAdminAddonChannel())
            channel->Push(message);
}

ToolbarResult WorldSessionChannel::RunToolbar(ToolbarRequest const& request)
{
    Player* self = _worldSession.GetPlayer();
    if (!IsReady(self))
        return Outcome(ToolbarOutcome::Failed);

    ToolbarResult result = RunToolbarOn(self, request);
    if (result.Outcome == ToolbarOutcome::Done)
        TC_LOG_INFO("server.admin", "FCADM: account {} character {} ({}) ran {} {}", _worldSession.GetAccountId(), self->GetName(),
            self->GetGUID().GetCounter(), ToolbarOpName(request.Op), ToolbarFields(request));
    else
        TC_LOG_DEBUG("server.admin.addon", "FCADM: account {} character {} could not run {} {}", _worldSession.GetAccountId(), self->GetName(),
            ToolbarOpName(request.Op), ToolbarFields(request));
    return result;
}

ToolbarResult WorldSessionChannel::RunToolbarOn(Player* self, ToolbarRequest const& request)
{
    switch (request.Op)
    {
        case ToolbarOp::Gm:
            self->SetGameMaster(request.On);
            self->UpdateTriggerVisibility();
            _worldSession.SendNotification(request.On ? LANG_GM_ON : LANG_GM_OFF);
            return Done();
        case ToolbarOp::Invis:
            if (request.On)
                self->AddAura(GmInvisibleAura, self);
            else if (self->HasAura(GmInvisibleAura))
                self->RemoveAurasDueToSpell(GmInvisibleAura);
            self->SetGMVisible(!request.On);
            self->UpdateObjectVisibility();
            _worldSession.SendNotification(request.On ? LANG_INVISIBLE_INVISIBLE : LANG_INVISIBLE_VISIBLE);
            return Done();
        case ToolbarOp::Fly:
            self->SetCanFly(request.On);
            self->SetCanTransitionBetweenSwimAndFly(request.On);
            return Done();
        case ToolbarOp::Speed:
            if (self->IsInFlight())
                return Outcome(ToolbarOutcome::Failed);
            for (UnitMoveType type : { MOVE_WALK, MOVE_RUN, MOVE_SWIM, MOVE_FLIGHT, MOVE_RUN_BACK, MOVE_SWIM_BACK, MOVE_FLIGHT_BACK })
                self->SetSpeedRate(type, request.Rate);
            return Done();
        default:
            break;
    }

    std::string name = request.Op == ToolbarOp::Unstuck && request.Name.empty() ? self->GetName() : request.Name;
    if (!normalizePlayerName(name))
        return Outcome(ToolbarOutcome::NotFound);

    ObjectGuid guid = sCharacterCache->GetCharacterGuidByName(name);
    CharacterCacheEntry const* character = guid.IsEmpty() ? nullptr : sCharacterCache->GetCharacterCacheByGuid(guid);
    if (!character || character->IsDeleted)
        return Outcome(ToolbarOutcome::NotFound);

    if (request.Op == ToolbarOp::Unstuck)
    {
        Player* target = ObjectAccessor::FindConnectedPlayer(guid);
        uint32 targetSecurity = target ? uint32(target->GetSession()->GetSecurity())
            : AccountMgr::GetSecurity(character->AccountId, sRealmList->GetCurrentRealmId().Realm);
        if (targetSecurity > uint32(_worldSession.GetSecurity()))
            return Outcome(ToolbarOutcome::Failed);
        return Unstuck(guid, character->Name);
    }

    if (guid == self->GetGUID())
        return Outcome(ToolbarOutcome::Failed);

    Player* target = ObjectAccessor::FindPlayer(guid);
    if (!target)
        return Outcome(ToolbarOutcome::NotOnline);

    if (target->GetSession()->GetSecurity() > _worldSession.GetSecurity() || !IsReady(target))
        return Outcome(ToolbarOutcome::Failed);

    return request.Op == ToolbarOp::Appear ? Appear(self, target) : Summon(self, target);
}

Optional<RestartNotice> WorldSessionChannel::PendingRestart()
{
    if (!sWorld->IsShuttingDown())
        return {};

    PendingShutdown const& shutdown = LastShutdown();
    return RestartNotice{ .InSeconds = sWorld->GetShutDownTimeLeft(), .Restart = shutdown.Restart, .Reason = shutdown.Reason };
}
}
