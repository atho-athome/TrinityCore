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

#include "AdminService.h"
#include "AccountMgr.h"
#include "AdminCommandHandler.h"
#include "AdminQuests.h"
#include "AdminSpawns.h"
#include "AdminSpells.h"
#include "AdminTemplates.h"
#include "AdminUnits.h"
#include "AdminTls.h"
#include "AdminAddonChannel.h"
#include "CharacterCache.h"
#include "Chat.h"
#include "ChatCommand.h"
#include "ChatPackets.h"
#include "Configuration/Config.h"
#include "DB2Stores.h"
#include "DatabaseEnv.h"
#include "GameTables.h"
#include "GameTime.h"
#include "GitRevision.h"
#include "Group.h"
#include "Guild.h"
#include "GuildMgr.h"
#include "ItemEnchantmentMgr.h"
#include "ItemRules.h"
#include "ItemTemplate.h"
#include "Language.h"
#include "Log.h"
#include "Mail.h"
#include "Map.h"
#include "MapManager.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "RBAC.h"
#include "RealmList.h"
#include "Ruleset.h"
#include "ShopAdmin.h"
#include "StringFormat.h"
#include "TerrainMgr.h"
#include "TransmogMgr.h"
#include "World.h"
#include "WorldSession.h"
#include <boost/beast/http/field.hpp>
#include <algorithm>
#include <cmath>
#include <iterator>

namespace Trinity::Admin
{
namespace
{
void WriteJson(Trinity::Net::Http::RequestContext& context, uint32 status, std::string body)
{
    context.response.result(status);
    context.response.set(boost::beast::http::field::content_type, "application/json");
    context.response.body() = std::move(body);
}

void WriteResponse(Trinity::Net::Http::RequestContext& context, AdminResponse const& response)
{
    WriteJson(context, HttpStatusFor(response), ToJson(response));
}

void WriteText(Trinity::Net::Http::RequestContext& context, boost::beast::http::status status, std::string body)
{
    context.response.result(status);
    context.response.set(boost::beast::http::field::content_type, "text/plain");
    context.response.body() = std::move(body);
}

AdminResponse Stopping(std::string requestId)
{
    return Reject(std::move(requestId), RejectionCode::Unavailable, "the worldserver is stopping");
}

std::string AreaName(uint32 areaId, LocaleConstant locale)
{
    if (AreaTableEntry const* area = sAreaTableStore.LookupEntry(areaId))
        return area->AreaName[locale];

    return {};
}

OnlinePlayer DescribePlayer(Player const& player)
{
    LocaleConstant const locale = sWorld->GetDefaultDbcLocale();

    OnlinePlayer described;
    described.Guid = player.GetGUID().GetCounter();
    described.Name = player.GetName();
    described.AccountId = player.GetSession()->GetAccountId();
    described.Level = player.GetLevel();
    described.Race = player.GetRace();
    described.ClassId = player.GetClass();
    described.Gender = player.GetNativeGender();
    described.MapId = player.GetMapId();
    if (MapEntry const* map = sMapStore.LookupEntry(player.GetMapId()))
        described.MapName = map->MapName[locale];
    described.ZoneId = player.GetZoneId();
    described.ZoneName = AreaName(player.GetZoneId(), locale);
    described.AreaId = player.GetAreaId();
    described.AreaName = AreaName(player.GetAreaId(), locale);
    described.InstanceId = player.GetInstanceId();
    described.PositionX = player.GetPositionX();
    described.PositionY = player.GetPositionY();
    described.PositionZ = player.GetPositionZ();
    described.Orientation = player.GetOrientation();
    if (Guild const* guild = sGuildMgr->GetGuildById(player.GetGuildId()))
    {
        described.GuildGuid = guild->GetId();
        described.GuildName = guild->GetName();
    }
    if (Group const* group = player.GetGroup())
    {
        described.GroupLeaderGuid = group->GetLeaderGUID().GetCounter();
        described.GroupSize = group->GetMembersCount();
    }
    described.Money = player.GetMoney();
    described.TotalPlayedSeconds = player.GetTotalPlayedTime();
    described.LevelPlayedSeconds = player.GetLevelPlayedTime();
    described.LatencyMs = player.GetSession()->GetLatency();
    return described;
}

uint32 ItemIconFileDataId(uint32 itemId)
{
    ItemModifiedAppearanceEntry const* modifiedAppearance = TransmogMgr::GetItemModifiedAppearance(itemId, 0);
    if (!modifiedAppearance)
        return 0;

    if (ItemModifiedAppearanceExtraEntry const* extra = sItemModifiedAppearanceExtraStore.LookupEntry(modifiedAppearance->ID))
        if (extra->IconFileDataID > 0)
            return extra->IconFileDataID;

    if (ItemAppearanceEntry const* appearance = sItemAppearanceStore.LookupEntry(modifiedAppearance->ItemAppearanceID))
        return std::max(appearance->DefaultIconFileDataID, 0);

    return 0;
}

std::vector<ItemStat> ItemStats(ItemTemplate const& proto, uint32 itemLevel)
{
    float const randomPropPoints = GetRandomPropertyPoints(itemLevel, proto.GetQuality(), proto.GetInventoryType(), proto.GetSubClass());
    GtItemSocketCostPerLevelEntry const* socketCost = sItemSocketCostPerLevelGameTable.GetRow(itemLevel);

    std::vector<ItemStat> stats;
    for (uint32 i = 0; i < MAX_ITEM_PROTO_STATS; ++i)
    {
        int32 const type = proto.GetStatModifierBonusStat(i);
        if (type == -1)
            continue;

        float value = 0.0f;
        if (type == ITEM_MOD_CORRUPTION || type == ITEM_MOD_CORRUPTION_RESISTANCE)
            value = float(proto.GetStatPercentEditor(i));
        else if (randomPropPoints)
        {
            value = float(proto.GetStatPercentEditor(i) * randomPropPoints) * 0.0001f;
            if (socketCost)
                value -= float(proto.GetStatPercentageOfSocket(i) * socketCost->SocketCost);
        }

        int32 const rounded = int32(std::lround(value));
        if (rounded != 0)
            stats.push_back({ .Type = type, .Value = rounded });
    }

    return stats;
}

ItemTooltip DescribeItem(ItemTemplate const& proto)
{
    LocaleConstant const locale = sWorld->GetDefaultDbcLocale();
    uint32 const itemLevel = proto.GetBaseItemLevel();

    ItemTooltip tooltip;
    tooltip.ItemId = proto.GetId();
    tooltip.Name = proto.GetName(locale);
    tooltip.Quality = proto.GetQuality();
    tooltip.ItemLevel = itemLevel;
    tooltip.RequiredLevel = uint32(std::max(proto.GetBaseRequiredLevel(), 0));
    tooltip.ItemClass = proto.GetClass();
    tooltip.ItemSubclass = proto.GetSubClass();
    tooltip.InventoryType = proto.GetInventoryType();
    tooltip.Bonding = proto.GetBonding();
    tooltip.Armor = proto.GetArmor(itemLevel) + uint32(std::lround(sRuleset.Items().BonusArmor(proto)));
    if (proto.IsWeapon())
    {
        proto.GetDamage(itemLevel, tooltip.DamageMin, tooltip.DamageMax);
        tooltip.DelayMs = proto.GetDelay();
    }
    tooltip.Stats = ItemStats(proto, itemLevel);
    for (ItemEffectEntry const* effect : proto.Effects)
        if (effect->SpellID > 0)
            tooltip.Spells.push_back({ .SpellId = uint32(effect->SpellID), .Trigger = effect->TriggerType, .Description = "" });
    tooltip.MaxDurability = proto.MaxDurability;
    tooltip.ContainerSlots = proto.GetContainerSlots();
    tooltip.MaxStack = proto.GetMaxStackSize();
    tooltip.SellPrice = proto.GetSellPrice();
    tooltip.AllowableClass = proto.GetAllowableClass();
    tooltip.Description = proto.ExtendedData->Description[locale];
    tooltip.IconFileDataId = ItemIconFileDataId(proto.GetId());
    return tooltip;
}
}

AdminHttpSocket::AdminHttpSocket(Trinity::Net::IoContextTcpSocket&& socket) : SslSocket(std::move(socket), sAdminService.GetSslContext())
{
    underlying_stream().set_verify_mode(boost::asio::ssl::verify_peer | boost::asio::ssl::verify_fail_if_no_peer_cert);
}

AdminHttpSocket::~AdminHttpSocket()
{
    StopEventStream();
}

void AdminHttpSocket::OnClose()
{
    StopEventStream();
}

void AdminHttpSocket::StopEventStream()
{
    if (std::shared_ptr<EventSubscription> events = std::move(_events))
        sAdminService.GetEvents().Unsubscribe(events);
}

void AdminHttpSocket::StartEventStream(std::shared_ptr<EventSubscription> subscription, std::string_view key)
{
    _events = std::move(subscription);
    _eventsIdle.emplace(EventStreamLimits::ReadIdle, WebSocket::IdleTimer::Clock::now());

    std::string response = WebSocket::UpgradeResponse(key);
    QueueBytes(response.data(), response.size());

    TC_LOG_INFO("server.admin", "{} Event stream opened", GetClientInfo());
}

void AdminHttpSocket::QueueBytes(void const* data, std::size_t size)
{
    MessageBuffer buffer(size);
    buffer.Write(data, size);
    QueuePacket(std::move(buffer));
}

Optional<Trinity::Net::SocketReadCallbackResult> AdminHttpSocket::ReadUpgradedConnection()
{
    if (!_events)
        return {};

    return ReadEventStream() ? Trinity::Net::SocketReadCallbackResult::KeepReading : Trinity::Net::SocketReadCallbackResult::Stop;
}

bool AdminHttpSocket::ReadEventStream()
{
    MessageBuffer& packet = GetReadBuffer();
    WebSocket::ClientData data = WebSocket::HandleClientData({ packet.GetReadPointer(), packet.GetActiveSize() });
    packet.ReadCompleted(data.Consumed);

    if (data.Consumed)
        _eventsIdle->Touch(WebSocket::IdleTimer::Clock::now());

    if (!data.Reply.empty())
        QueueBytes(data.Reply.data(), data.Reply.size());

    if (data.Close)
    {
        TC_LOG_INFO("server.admin", "{} Event stream closed", GetClientInfo());
        StopEventStream();
        DelayedCloseSocket();
        return false;
    }

    if (GetWriteQueueSize() > EventStreamLimits::MaxWriteQueue)
    {
        TC_LOG_WARN("server.admin", "{} Event stream dropped, the subscriber does not read its answers", GetClientInfo());
        CloseSocket();
        return false;
    }

    return true;
}

bool AdminHttpSocket::SendEvents()
{
    if (_events->IsOverflowed())
    {
        TC_LOG_WARN("server.admin", "{} Event stream dropped, the subscriber fell behind", GetClientInfo());
        CloseSocket();
        return false;
    }

    if (_eventsIdle->IsExpired(WebSocket::IdleTimer::Clock::now()))
    {
        TC_LOG_WARN("server.admin", "{} Event stream dropped, the subscriber sent nothing for {} seconds", GetClientInfo(), EventStreamLimits::ReadIdle.count());
        CloseSocket();
        return false;
    }

    if (GetWriteQueueSize())
        return true;

    std::vector<uint8> frames = WebSocket::EncodeTexts(_events->Take());
    if (!frames.empty())
        QueueBytes(frames.data(), frames.size());

    return true;
}

bool AdminHttpSocket::Update()
{
    if (_events && IsOpen() && !SendEvents())
        return false;

    if (!SslSocket::Update())
        return false;

    _queryProcessor.ProcessReadyCallbacks();

    std::erase_if(_pendingResponses, [this](PendingResponse& pending)
    {
        if (pending.Response.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
            return false;

        WriteResponse(pending.Context, pending.Response.get());
        SendResponse(pending.Context);
        return true;
    });
    return true;
}

Trinity::Net::Http::RequestHandlerResult AdminHttpSocket::RequestHandler(Trinity::Net::Http::RequestContext& context)
{
    return sAdminService.HandleRequest(std::static_pointer_cast<AdminHttpSocket>(this->shared_from_this()), context);
}

void AdminHttpSocket::QueueQuery(QueryCallback&& query)
{
    _queryProcessor.AddCallback(std::move(query));
}

void AdminHttpSocket::AwaitResponse(Trinity::Net::Http::RequestContext&& context, std::future<AdminResponse> response)
{
    _pendingResponses.push_back({ .Context = std::move(context), .Response = std::move(response) });
}

AdminService::AdminService() : HttpService("admin"), _sslContext(boost::asio::ssl::context::tls_server), _running(false), _realmId(0)
{
}

AdminService& AdminService::Instance()
{
    static AdminService instance;
    return instance;
}

bool AdminService::InitializeSsl(MutualTlsConfig const& tls)
{
    if (Optional<std::string> error = ConfigureMutualTls(_sslContext, tls))
    {
        TC_LOG_ERROR("server.admin", "{}, admin service not started", *error);
        return false;
    }

    return true;
}

bool AdminService::Start(Trinity::Asio::IoContext& ioContext)
{
    std::string bindIp = sConfigMgr->GetStringDefault("Admin.BindIP", "127.0.0.1");
    int32 port = sConfigMgr->GetIntDefault("Admin.Port", 8095);
    if (port <= 0 || port > 0xFFFF)
    {
        TC_LOG_ERROR("server.admin", "Admin.Port {} is not a valid port, admin service not started", port);
        return false;
    }

    MutualTlsConfig tls = ReadMutualTlsConfig();
    if (!InitializeSsl(tls))
        return false;

    _realmId = sRealmList->GetCurrentRealmId().Realm;

    RegisterHandler(boost::beast::http::verb::post, "/v1/handshake", [this](std::shared_ptr<AdminHttpSocket> session, HttpRequestContext& context)
    {
        return HandleHandshake(std::move(session), context);
    });

    RegisterHandler(boost::beast::http::verb::post, "/v1/execute", [this](std::shared_ptr<AdminHttpSocket> session, HttpRequestContext& context)
    {
        return HandleExecute(std::move(session), context);
    });

    RegisterHandler(boost::beast::http::verb::get, "/v1/events", [this](std::shared_ptr<AdminHttpSocket> session, HttpRequestContext& context)
    {
        return HandleEvents(std::move(session), context);
    });

    if (!HttpService::StartNetwork(ioContext, bindIp, uint16(port), 1))
    {
        TC_LOG_ERROR("server.admin", "Admin service could not listen on {}:{}", bindIp, port);
        return false;
    }

    _queue.Open();
    _running = true;
    TC_LOG_INFO("server.admin", "Admin service listening on {}:{} (mTLS, client {})", bindIp, port, tls.AllowedClientCN);
    return true;
}

void AdminService::Stop()
{
    if (!_running)
        return;

    _running = false;
    HttpService::StopNetwork();

    for (std::shared_ptr<PendingOperation>& operation : _queue.Close())
        operation->Response.set_value(Stopping(operation->Request.Context.RequestId));
}

AdminService::RequestHandlerResult AdminService::HandleHandshake(std::shared_ptr<AdminHttpSocket>, HttpRequestContext& context) const
{
    HandshakeResponse response{ .ServerVersion = CurrentApiVersion, .ServerBuild = GitRevision::GetFullVersion(), .RealmId = _realmId };
    WriteJson(context, 200, ToJson(response));
    return RequestHandlerResult::Handled;
}

AdminService::RequestHandlerResult AdminService::HandleExecute(std::shared_ptr<AdminHttpSocket> session, HttpRequestContext& context)
{
    std::variant<AdminRequest, AdminResponse> parsed = ParseAdminRequest(context.request.body());
    if (AdminResponse const* rejected = std::get_if<AdminResponse>(&parsed))
    {
        WriteResponse(context, *rejected);
        return RequestHandlerResult::Handled;
    }

    std::shared_ptr<PendingOperation> operation = std::make_shared<PendingOperation>();
    operation->Request = std::get<AdminRequest>(std::move(parsed));
    session->AwaitResponse(std::move(context), operation->Response.get_future());

    LoginDatabasePreparedStatement* security = LoginDatabase.GetPreparedStatement(LOGIN_GET_GMLEVEL_BY_REALMID);
    security->setUInt32(0, operation->Request.Context.OperatorAccountId);
    security->setInt32(1, _realmId);

    session->QueueQuery(LoginDatabase.AsyncQuery(security)
        .WithChainingPreparedCallback([this, operation](QueryCallback& callback, PreparedQueryResult result)
        {
            operation->SecurityLevel = result ? (*result)[0].GetUInt8() : uint8(SEC_PLAYER);

            LoginDatabasePreparedStatement* permissions = LoginDatabase.GetPreparedStatement(LOGIN_SEL_RBAC_ACCOUNT_PERMISSIONS);
            permissions->setUInt32(0, operation->Request.Context.OperatorAccountId);
            permissions->setInt32(1, _realmId);

            callback.SetNextQuery(LoginDatabase.AsyncQuery(permissions));
        })
        .WithChainingPreparedCallback([this, operation](QueryCallback&, PreparedQueryResult rows)
        {
            operation->Permissions = std::move(rows);
            Enqueue(operation);
        }));

    return RequestHandlerResult::Async;
}

AdminService::RequestHandlerResult AdminService::HandleEvents(std::shared_ptr<AdminHttpSocket> session, HttpRequestContext& context)
{
    namespace http = boost::beast::http;

    std::string_view key = Trinity::Net::Http::ToStdStringView(context.request[http::field::sec_websocket_key]);
    WebSocket::UpgradeRequest upgrade
    {
        .Upgrade = Trinity::Net::Http::ToStdStringView(context.request[http::field::upgrade]),
        .Connection = Trinity::Net::Http::ToStdStringView(context.request[http::field::connection]),
        .Version = Trinity::Net::Http::ToStdStringView(context.request[http::field::sec_websocket_version]),
        .Key = key
    };

    if (context.request.method() != http::verb::get || !WebSocket::IsUpgradeRequest(upgrade))
    {
        context.response.set(http::field::upgrade, "websocket");
        context.response.set(http::field::sec_websocket_version, "13");
        WriteText(context, http::status::upgrade_required, "the event stream is a WebSocket (RFC 6455, version 13)");
        return RequestHandlerResult::Handled;
    }

    if (session->HasPendingResponses())
    {
        WriteText(context, http::status::conflict, "an answer is still pending on this connection");
        return RequestHandlerResult::Handled;
    }

    std::shared_ptr<EventSubscription> subscription = _events.Subscribe();
    if (!subscription)
    {
        WriteText(context, http::status::service_unavailable, "too many event streams are open");
        return RequestHandlerResult::Handled;
    }

    session->StartEventStream(std::move(subscription), key);
    return RequestHandlerResult::Async;
}

template <typename EventFactory>
void AdminService::PublishEvent(EventFactory&& makeEvent)
{
    if (!_events.HasSubscribers())
        return;

    _events.Publish(ToJson(Event{ .RealmId = _realmId, .OccurredAtUnix = int64(GameTime::GetGameTime()), .Kind = makeEvent() }));
}

void AdminService::PlayerLoggedIn(uint64 characterGuid, std::string_view characterName, uint32 accountId)
{
    PublishEvent([&]() -> EventKind
    {
        return PlayerLoginEvent{ .CharacterGuid = characterGuid, .CharacterName = std::string(characterName), .AccountId = accountId,
            .PlayersOnline = sWorld->GetPlayerCount() };
    });
}

void AdminService::PlayerLoggedOut(uint64 characterGuid, std::string_view characterName, uint32 accountId)
{
    PublishEvent([&]() -> EventKind
    {
        return PlayerLogoutEvent{ .CharacterGuid = characterGuid, .CharacterName = std::string(characterName), .AccountId = accountId,
            .PlayersOnline = sWorld->GetPlayerCount() };
    });
}

void AdminService::ShutdownScheduled(uint32 secondsLeft, bool restart, std::string_view reason)
{
    _shutdownReason = reason;
    ShutdownCountdown(secondsLeft, restart);
}

void AdminService::ShutdownCountdown(uint32 secondsLeft, bool restart)
{
    PublishEvent([&]() -> EventKind
    {
        return ShutdownCountdownEvent{ .SecondsLeft = secondsLeft, .Restart = restart, .Reason = _shutdownReason };
    });
}

void AdminService::ShutdownCancelled()
{
    PublishEvent([]() -> EventKind { return ShutdownCancelledEvent{}; });
}

std::future<AdminResponse> AdminService::Submit(AdminRequest request, uint8 securityLevel, std::set<uint32> permissions)
{
    std::shared_ptr<PendingOperation> operation = std::make_shared<PendingOperation>();
    operation->Request = std::move(request);
    operation->SecurityLevel = securityLevel;
    operation->Granted = std::move(permissions);
    std::future<AdminResponse> response = operation->Response.get_future();
    if (!_running)
        operation->Response.set_value(Stopping(operation->Request.Context.RequestId));
    else
        Enqueue(std::move(operation));
    return response;
}

void AdminService::Publish(EventKind const& event)
{
    PublishEvent([&]() -> EventKind { return event; });
}

void AdminService::Detach(Addon::DetachedAction action)
{
    std::lock_guard lock(_detachedLock);
    _detached.push_back(std::move(action));
}

void AdminService::AuditDetachedActions()
{
    std::vector<Addon::DetachedAction> ready;
    {
        std::lock_guard lock(_detachedLock);
        auto finished = std::ranges::partition(_detached, [](Addon::DetachedAction const& action)
        {
            return action.Response.wait_for(std::chrono::seconds::zero()) != std::future_status::ready;
        });
        std::ranges::move(finished, std::back_inserter(ready));
        _detached.erase(finished.begin(), finished.end());
    }

    for (Addon::DetachedAction& action : ready)
    {
        AddonActionEvent event = action.Audit(action.Response.get());
        TC_LOG_INFO("server.admin", "FCADM: account {} left before its {} on {} ({}) finished: {}", event.GameAccountId, event.Action,
            event.TargetName, event.TargetGuid, event.Result);
        Publish(event);
    }
}

void AdminService::Enqueue(std::shared_ptr<PendingOperation> operation)
{
    if (!_queue.Push(operation))
        operation->Response.set_value(Stopping(operation->Request.Context.RequestId));
}

void AdminService::Update(uint32 diff)
{
    AuditDetachedActions();

    if (!_running)
        return;

    _diffs.Add(diff);

    PollTickets(diff);
    _queries.ProcessReadyCallbacks();
    _transactions.ProcessReadyCallbacks();

    for (std::shared_ptr<PendingOperation>& operation : _queue.Take())
        Execute(std::move(operation));
}

namespace
{
std::vector<uint32> TargetAccounts(AdminRequest const& request)
{
    std::vector<uint64> characterGuids;
    switch (request.Op)
    {
        case Operation::Kick:
            characterGuids = { request.Kick.CharacterGuid };
            break;
        case Operation::Mute:
            characterGuids = { request.Mute.CharacterGuid };
            break;
        case Operation::Ban:
            characterGuids = { request.Ban.CharacterGuid };
            break;
        case Operation::Summon:
            characterGuids = { request.Summon.CharacterGuid };
            break;
        case Operation::TeleportToPlayer:
            characterGuids = { request.TeleportToPlayer.CharacterGuid, request.TeleportToPlayer.TargetCharacterGuid };
            break;
        default:
            break;
    }

    std::vector<uint32> accountIds;
    for (uint64 characterGuid : characterGuids)
    {
        uint32 accountId = sCharacterCache->GetCharacterAccountIdByGuid(ObjectGuid::Create<HighGuid::Player>(characterGuid));
        if (accountId && std::ranges::find(accountIds, accountId) == accountIds.end())
            accountIds.push_back(accountId);
    }
    return accountIds;
}
}

void AdminService::LoadTargetSecurity(std::shared_ptr<PendingOperation> operation, std::vector<uint32> accountIds)
{
    if (accountIds.empty())
    {
        Execute(std::move(operation));
        return;
    }

    uint32 accountId = accountIds.back();
    accountIds.pop_back();
    _queries.AddCallback(AccountMgr::GetSecurityAsync(accountId, _realmId,
        [this, operation, accountId, accountIds = std::move(accountIds)](uint32 security) mutable
    {
        (*operation->TargetSecurity)[accountId] = security;
        LoadTargetSecurity(std::move(operation), std::move(accountIds));
    }));
}

void AdminService::Execute(std::shared_ptr<PendingOperation> operation)
{
    AdminRequest const& request = operation->Request;

    std::set<uint32> const permissions = OperatorPermissions(operation->Granted, [&]
    {
        rbac::RBACData operatorRbac(request.Context.OperatorAccountId, "", _realmId, operation->SecurityLevel);
        operatorRbac.LoadFromDBCallback(operation->Permissions);
        return operatorRbac.GetPermissions();
    });

    if (Optional<Rejection> denied = CheckPermission(request, permissions))
    {
        TC_LOG_INFO("server.admin", "Request {}: operator account {} lacks permission {} for {}", request.Context.RequestId,
            request.Context.OperatorAccountId, denied->RequiredPermission, OperationName(request.Op));
        operation->Response.set_value(AdminResponse{ .RequestId = request.Context.RequestId, .Result = std::move(*denied) });
        return;
    }

    if (!operation->TargetSecurity)
    {
        std::vector<uint32> accountIds = TargetAccounts(request);
        if (!accountIds.empty())
        {
            operation->Granted = permissions;
            operation->TargetSecurity.emplace();
            LoadTargetSecurity(std::move(operation), std::move(accountIds));
            return;
        }
    }

    TC_LOG_DEBUG("server.admin", "Request {}: operator account {} runs {}", request.Context.RequestId,
        request.Context.OperatorAccountId, OperationName(request.Op));

    switch (request.Op)
    {
        case Operation::SetAccountPermission:
            SetAccountPermission(std::move(operation));
            return;
        case Operation::GiveItem:
            GiveItem(std::move(operation));
            return;
        case Operation::SendMail:
            SendMail(std::move(operation));
            return;
        case Operation::Teleport:
            Teleport(std::move(operation));
            return;
        case Operation::TeleportToPlayer:
            TeleportToPlayer(std::move(operation));
            return;
        case Operation::Summon:
            Summon(std::move(operation));
            return;
        case Operation::Unstuck:
            Unstuck(std::move(operation));
            return;
        case Operation::SetAtLoginFlags:
            SetAtLoginFlags(std::move(operation));
            return;
        case Operation::RenameCharacter:
            RenameCharacter(std::move(operation));
            return;
        case Operation::Kick:
            Kick(std::move(operation));
            return;
        case Operation::Mute:
            Mute(std::move(operation));
            return;
        case Operation::Ban:
            Ban(std::move(operation));
            return;
        case Operation::Announce:
            Announce(std::move(operation));
            return;
        case Operation::ListCommands:
            operation->Response.set_value(ListConsoleCommands(request, operation->SecurityLevel, permissions));
            return;
        case Operation::RunCommand:
            operation->Response.set_value(RunConsoleCommand(request, operation->SecurityLevel, permissions));
            return;
        case Operation::ListReloadTables:
            operation->Response.set_value(AdminResponse{ .RequestId = request.Context.RequestId, .Result = ListReloadTables(permissions) });
            return;
        case Operation::ReloadTable:
            operation->Response.set_value(ReloadTable(request, operation->SecurityLevel, permissions));
            return;
        default:
            break;
    }

    operation->Response.set_value(Run(request));
}

AdminResponse AdminService::Run(AdminRequest const& request)
{
    switch (request.Op)
    {
        case Operation::ServerStatus:
            return { .RequestId = request.Context.RequestId, .Result = CollectServerStatus() };
        case Operation::ScheduleShutdown:
            return ScheduleShutdown(request);
        case Operation::CancelShutdown:
            return CancelShutdown(request);
        case Operation::ListOnlinePlayers:
            return { .RequestId = request.Context.RequestId, .Result = ListOnlinePlayers() };
        case Operation::GetCharacter:
            return { .RequestId = request.Context.RequestId, .Result = GetCharacter(request.GetCharacter) };
        case Operation::GetItemTooltips:
            return { .RequestId = request.Context.RequestId, .Result = GetItemTooltips(request.GetItemTooltips) };
        case Operation::SpawnCreature:
        case Operation::SpawnGameObject:
            return HandleSpawn(request);
        case Operation::DeleteSpawn:
            return HandleDeleteSpawn(request);
        case Operation::MoveSpawn:
            return HandleMoveSpawn(request);
        case Operation::ListSpawnsNear:
            return HandleListSpawnsNear(request);
        case Operation::GetTemplate:
            return HandleGetTemplate(request);
        case Operation::GetSpellInfo:
            return HandleGetSpellInfo(request);
        case Operation::GetLiveObject:
            return HandleGetLiveObject(request);
        case Operation::GetQuestHolders:
            return HandleGetQuestHolders(request);
        case Operation::GetAuras:
            return HandleGetAuras(request);
        case Operation::GetCooldowns:
            return HandleGetCooldowns(request);
        case Operation::AddonPush:
            return AddonPush(request);
        case Operation::AddonNotes:
            return AddonNotes(request);
        case Operation::AddonInspect:
            return AddonInspect(request);
        case Operation::AddonTicketAnswer:
            return AddonTicketAnswer(request);
        case Operation::ReloadShop:
            return ReloadShop(request);
        case Operation::CancelGoldListing:
            return CancelGoldListing(request);
        case Operation::SetAccountPermission:
        case Operation::GiveItem:
        case Operation::SendMail:
        case Operation::Teleport:
        case Operation::TeleportToPlayer:
        case Operation::Summon:
        case Operation::Unstuck:
        case Operation::SetAtLoginFlags:
        case Operation::RenameCharacter:
        case Operation::Kick:
        case Operation::Mute:
        case Operation::Ban:
        case Operation::Announce:
        case Operation::ListCommands:
        case Operation::RunCommand:
        case Operation::ListReloadTables:
        case Operation::ReloadTable:
            break;
    }

    return Reject(request.Context.RequestId, RejectionCode::UnknownOperation, "operation not implemented");
}

namespace
{
std::vector<ConsoleCommand> CollectConsoleCommands(ChatHandler const& handler)
{
    std::vector<ConsoleCommand> commands;
    for (Trinity::Impl::ChatCommands::ChatCommandDescription& command : Trinity::Impl::ChatCommands::ChatCommandNode::GetExecutableCommands(handler))
        commands.push_back({ .Name = std::move(command.Name), .Help = std::move(command.Help), .Permission = command.Permission,
            .Console = command.AllowConsole == Trinity::ChatCommands::Console::Yes });

    return commands;
}
}

AdminResponse AdminService::ListConsoleCommands(AdminRequest const& request, uint8 securityLevel, std::set<uint32> const& permissions) const
{
    AdminCommandHandler handler(request.Context.OperatorAccountId, {}, AccountTypes(securityLevel), permissions);
    return { .RequestId = request.Context.RequestId, .Result = ListCommands(CollectConsoleCommands(handler), permissions) };
}

AdminResponse AdminService::RunConsoleCommand(AdminRequest const& request, uint8 securityLevel, std::set<uint32> const& permissions)
{
    std::string const& text = request.RunCommand.Text;
    std::string operatorName;
    if (!AccountMgr::GetName(request.Context.OperatorAccountId, operatorName))
        operatorName = Trinity::StringFormat("Admin-API account {}", request.Context.OperatorAccountId);

    AdminCommandHandler handler(request.Context.OperatorAccountId, std::move(operatorName), AccountTypes(securityLevel), permissions);
    std::variant<ResolvedCommand, Rejection> resolved = ResolveCommand(CollectConsoleCommands(handler), permissions, text);
    if (Rejection* rejected = std::get_if<Rejection>(&resolved))
    {
        TC_LOG_INFO("server.admin", "Request {}: operator account {} may not run \"{}\": {}", request.Context.RequestId,
            request.Context.OperatorAccountId, RedactCommandText(text), rejected->Message);
        return { .RequestId = request.Context.RequestId, .Result = std::move(*rejected) };
    }

    ResolvedCommand const& command = std::get<ResolvedCommand>(resolved);
    TC_LOG_INFO("server.admin", "Request {}: operator account {} runs the command {} with security level {}: {}", request.Context.RequestId,
        request.Context.OperatorAccountId, command.Name, uint32(securityLevel),
        RedactCommandText(command.Arguments.empty() ? command.Name : command.Name + ' ' + command.Arguments));

    Optional<bool> success = Trinity::Impl::ChatCommands::ChatCommandNode::ExecuteCommand(handler, command.Name, command.Arguments);
    if (!success)
        return Reject(request.Context.RequestId, RejectionCode::Internal, "the command \"" + command.Name + "\" could not be run");

    TC_LOG_DEBUG("server.admin", "Request {}: the command {} {} with {} lines of output", request.Context.RequestId, command.Name,
        *success ? "succeeded" : "failed", handler.GetOutput().size());
    return { .RequestId = request.Context.RequestId,
        .Result = RunCommandResponse{ .Command = command.Name, .Success = *success, .Output = handler.GetOutput() } };
}

AdminResponse AdminService::ReloadTable(AdminRequest const& request, uint8 securityLevel, std::set<uint32> const& permissions)
{
    ReloadTableRequest const& reload = request.ReloadTable;
    std::string loggedEntries = JoinReloadEntries(reload.Entries);
    if (loggedEntries.empty())
        loggedEntries = "none";
    else if (reload.Entries.size() > MaxReloadEntries)
        loggedEntries = std::to_string(reload.Entries.size()) + " entries";
    std::variant<ResolvedCommand, Rejection> resolved = ResolveReloadTable(reload, permissions);
    if (Rejection* rejected = std::get_if<Rejection>(&resolved))
    {
        TC_LOG_INFO("server.admin", "Request {}: operator account {} may not reload the table \"{}\" with entries {}: {}", request.Context.RequestId,
            request.Context.OperatorAccountId, reload.Table, loggedEntries, rejected->Message);
        return { .RequestId = request.Context.RequestId, .Result = std::move(*rejected) };
    }

    ResolvedCommand const& command = std::get<ResolvedCommand>(resolved);
    TC_LOG_INFO("server.admin", "Request {}: operator account {} reloads the table {} with entries {}", request.Context.RequestId,
        request.Context.OperatorAccountId, reload.Table, loggedEntries);

    std::string operatorName;
    if (!AccountMgr::GetName(request.Context.OperatorAccountId, operatorName))
        operatorName = Trinity::StringFormat("Admin-API account {}", request.Context.OperatorAccountId);

    AdminCommandHandler handler(request.Context.OperatorAccountId, std::move(operatorName), AccountTypes(securityLevel), permissions);
    Optional<bool> success = Trinity::Impl::ChatCommands::ChatCommandNode::ExecuteCommand(handler, command.Name, command.Arguments);
    if (!success)
        return Reject(request.Context.RequestId, RejectionCode::Internal, "the command \"" + command.Name + "\" could not be run");

    TC_LOG_INFO("server.admin", "Request {}: the table {} {} reloading with {} lines of output", request.Context.RequestId, reload.Table,
        *success ? "succeeded" : "failed", handler.GetOutput().size());
    return { .RequestId = request.Context.RequestId, .Result = ReloadTableResponse{ .Table = reload.Table, .Success = *success, .Output = handler.GetOutput() } };
}

void AdminService::SetAccountPermission(std::shared_ptr<PendingOperation> operation)
{
    AdminRequest const& request = operation->Request;
    SetAccountPermissionRequest const& change = request.SetAccountPermission;
    if (!sAccountMgr->GetRBACPermission(change.PermissionId))
    {
        operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::InvalidRequest,
            Trinity::StringFormat("setAccountPermission.permissionId {} is not a known RBAC permission", change.PermissionId)));
        return;
    }

    LoginDatabasePreparedStatement* current = LoginDatabase.GetPreparedStatement(LOGIN_SEL_RBAC_ACCOUNT_PERMISSION_ON_REALM);
    current->setUInt32(0, change.PermissionId);
    current->setInt32(1, int32(_realmId));
    current->setUInt32(2, change.GameAccountId);

    _queries.AddCallback(LoginDatabase.AsyncQuery(current).WithPreparedCallback([this, operation](PreparedQueryResult result)
    {
        AdminRequest const& request = operation->Request;
        SetAccountPermissionRequest const& change = request.SetAccountPermission;
        if (!result)
        {
            operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::InvalidRequest,
                Trinity::StringFormat("setAccountPermission.gameAccountId {} is not a game account", change.GameAccountId)));
            return;
        }

        Field* fields = result->Fetch();
        AccountPermissionState previous = fields[1].IsNull() ? AccountPermissionState::Revoked
            : fields[1].GetBool() ? AccountPermissionState::Granted : AccountPermissionState::Denied;

        LoginDatabasePreparedStatement* write;
        if (change.State == AccountPermissionState::Revoked)
        {
            write = LoginDatabase.GetPreparedStatement(LOGIN_DEL_RBAC_ACCOUNT_PERMISSION_ON_REALM);
            write->setUInt32(0, change.GameAccountId);
            write->setUInt32(1, change.PermissionId);
            write->setInt32(2, int32(_realmId));
        }
        else
        {
            write = LoginDatabase.GetPreparedStatement(LOGIN_INS_RBAC_ACCOUNT_PERMISSION);
            write->setUInt32(0, change.GameAccountId);
            write->setUInt32(1, change.PermissionId);
            write->setBool(2, change.State == AccountPermissionState::Granted);
            write->setInt32(3, int32(_realmId));
        }

        LoginDatabaseTransaction transaction = LoginDatabase.BeginTransaction();
        transaction->Append(write);
        _transactions.AddCallback(LoginDatabase.AsyncCommitTransaction(transaction)).AfterComplete([this, operation, previous](bool written)
        {
            AdminRequest const& request = operation->Request;
            SetAccountPermissionRequest const& change = request.SetAccountPermission;
            if (!written)
            {
                TC_LOG_ERROR("server.admin", "Request {}: the auth database did not write permission {} of game account {} on realm {}",
                    request.Context.RequestId, change.PermissionId, change.GameAccountId, _realmId);
                operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::Internal,
                    "the auth database did not write the permission change"));
                return;
            }

            bool refreshed = false;
            if (WorldSession* session = sWorld->FindSession(change.GameAccountId))
            {
                if (session->GetRBACData())
                    session->InvalidateRBACData();
                session->LoadPermissions();
                refreshed = true;
            }

            TC_LOG_INFO("server.admin", "Request {}: operator account {} sets permission {} of game account {} on realm {} from {} to {}{}: {}",
                request.Context.RequestId, request.Context.OperatorAccountId, change.PermissionId, change.GameAccountId, _realmId,
                uint32(previous), uint32(change.State), refreshed ? ", online session refreshed" : "", change.Reason);

            operation->Response.set_value(AdminResponse{ .RequestId = request.Context.RequestId,
                .Result = SetAccountPermissionResponse{ .PreviousState = previous, .SessionRefreshed = refreshed } });
        });
    }));
}

namespace
{
static_assert(MaxItemsPerMail == MAX_MAIL_ITEMS);

using MailItems = std::vector<std::vector<std::unique_ptr<Item>>>;

bool IsLivingCharacter(uint64 characterGuid)
{
    CharacterCacheEntry const* character = sCharacterCache->GetCharacterCacheByGuid(ObjectGuid::Create<HighGuid::Player>(characterGuid));
    return character && !character->IsDeleted;
}

Optional<MailItems> CreateMailItems(std::vector<PlannedMail> const& mails, Player const* receiver)
{
    MailItems items(mails.size());
    for (std::size_t i = 0; i < mails.size(); ++i)
    {
        for (ItemGrant const& stack : mails[i].Stacks)
        {
            std::unique_ptr<Item> item(Item::CreateItem(stack.ItemId, stack.Count, ItemContext::NONE, receiver));
            if (!item)
                return {};

            items[i].push_back(std::move(item));
        }
    }
    return items;
}

std::vector<uint64> SendPlannedMails(CharacterDatabaseTransaction transaction, std::vector<PlannedMail> const& mails, MailItems items,
    uint64 characterGuid, Player* receiver, std::string const& subject, std::string const& body)
{
    std::vector<uint64> mailIds;
    mailIds.reserve(mails.size());
    for (std::size_t i = 0; i < mails.size(); ++i)
    {
        MailDraft draft(subject, body);
        if (mails[i].Money)
            draft.AddMoney(mails[i].Money);

        for (std::unique_ptr<Item>& item : items[i])
        {
            item->SaveToDB(transaction);
            draft.AddItem(item.release());
        }

        mailIds.push_back(draft.SendMailTo(transaction, MailReceiver(receiver, characterGuid),
            MailSender(MAIL_NORMAL, UI64LIT(0), MAIL_STATIONERY_GM), MAIL_CHECK_MASK_NOT_RETURNABLE));
    }
    return mailIds;
}
}

void AdminService::GiveItem(std::shared_ptr<PendingOperation> operation)
{
    AdminRequest const& request = operation->Request;
    GiveItemRequest const& grant = request.GiveItem;

    if (!IsLivingCharacter(grant.CharacterGuid))
    {
        operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::NotFound, RejectionDetail::CharacterNotFound,
            Trinity::StringFormat("giveItem.characterGuid {} is not a character", grant.CharacterGuid)));
        return;
    }

    ItemTemplate const* proto = sObjectMgr->GetItemTemplate(grant.ItemId);
    if (!proto)
    {
        operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::NotFound, RejectionDetail::ItemNotFound,
            Trinity::StringFormat("giveItem.itemId {} is not an item", grant.ItemId)));
        return;
    }

    uint32 maxStackSize = proto->GetMaxStackSize();
    if (!PlanMails({ { .ItemId = grant.ItemId, .Count = grant.Count, .MaxStackSize = maxStackSize } }, 0))
    {
        operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::InvalidRequest,
            Trinity::StringFormat("giveItem.count {} would need more than {} mails", grant.Count, MaxMailsPerRequest)));
        return;
    }

    ObjectGuid guid = ObjectGuid::Create<HighGuid::Player>(grant.CharacterGuid);
    Player* connected = ObjectAccessor::FindConnectedPlayer(guid);
    Player* inWorld = ObjectAccessor::FindPlayer(guid);

    ItemPosCountVec dest;
    uint32 countInBags = 0;
    if (inWorld)
    {
        uint32 noSpace = 0;
        countInBags = grant.Count;
        if (inWorld->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, grant.ItemId, grant.Count, &noSpace) != EQUIP_ERR_OK)
            countInBags = noSpace < grant.Count ? grant.Count - noSpace : 0;
        if (dest.empty())
            countInBags = 0;
    }

    uint32 countMailed = grant.Count - countInBags;
    std::vector<PlannedMail> mails;
    if (countMailed)
        mails = *PlanMails({ { .ItemId = grant.ItemId, .Count = countMailed, .MaxStackSize = maxStackSize } }, 0);

    Optional<MailItems> mailItems = CreateMailItems(mails, connected);
    if (!mailItems)
    {
        operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::Internal,
            Trinity::StringFormat("giveItem.itemId {} could not be created for the mail, nothing was given", grant.ItemId)));
        return;
    }

    CharacterDatabaseTransaction transaction = CharacterDatabase.BeginTransaction();
    if (countInBags)
    {
        Item* item = inWorld->StoreNewItem(dest, grant.ItemId, true, GenerateItemRandomBonusListId(grant.ItemId));
        if (!item)
        {
            operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::Internal,
                Trinity::StringFormat("giveItem.itemId {} could not be stored in the bags, nothing was given", grant.ItemId)));
            return;
        }

        inWorld->SendNewItem(item, countInBags, true, false);
        inWorld->SaveInventoryAndGoldToDB(transaction);
    }

    std::vector<uint64> mailIds = SendPlannedMails(transaction, mails, std::move(*mailItems), grant.CharacterGuid, connected,
        "Item delivery", "");

    ItemDelivery delivery = !countMailed ? ItemDelivery::Bags : countInBags ? ItemDelivery::BagsAndMail : ItemDelivery::Mail;

    std::string done = Trinity::StringFormat("gives {}x item {} to character {} ({} in bags, {} by {} mails{})", grant.Count, grant.ItemId,
        grant.CharacterGuid, countInBags, countMailed, mailIds.size(), connected ? ", online" : "");

    GiveItemResponse given{ .Delivery = delivery, .Online = connected != nullptr, .CountInBags = countInBags, .CountMailed = countMailed,
        .MailIds = std::move(mailIds) };
    Optional<AdminResponse> unsaved;
    if (countInBags || (countMailed && connected))
    {
        GiveItemResponse saveFailed = given;
        saveFailed.SaveFailed = true;
        unsaved = AdminResponse{ .RequestId = request.Context.RequestId, .Result = std::move(saveFailed) };
    }

    AnswerAfterCommit(std::move(operation), CharacterDatabase.AsyncCommitTransaction(transaction), "characters",
        AdminResponse{ .RequestId = request.Context.RequestId, .Result = std::move(given) }, std::move(done), grant.Reason, {}, std::move(unsaved));
}

void AdminService::SendMail(std::shared_ptr<PendingOperation> operation)
{
    AdminRequest const& request = operation->Request;
    SendMailRequest const& mail = request.SendMail;

    if (!IsLivingCharacter(mail.CharacterGuid))
    {
        operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::NotFound, RejectionDetail::CharacterNotFound,
            Trinity::StringFormat("sendMail.characterGuid {} is not a character", mail.CharacterGuid)));
        return;
    }

    std::vector<StackableGrant> grants;
    grants.reserve(mail.Items.size());
    for (std::size_t i = 0; i < mail.Items.size(); ++i)
    {
        ItemTemplate const* proto = sObjectMgr->GetItemTemplate(mail.Items[i].ItemId);
        if (!proto)
        {
            operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::NotFound, RejectionDetail::ItemNotFound,
                Trinity::StringFormat("sendMail.items[{}].itemId {} is not an item", i, mail.Items[i].ItemId)));
            return;
        }
        grants.push_back({ .ItemId = mail.Items[i].ItemId, .Count = mail.Items[i].Count, .MaxStackSize = proto->GetMaxStackSize() });
    }

    Optional<std::vector<PlannedMail>> mails = PlanMails(grants, mail.Money);
    if (!mails)
    {
        operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::InvalidRequest,
            Trinity::StringFormat("sendMail.items would need more than {} mails", MaxMailsPerRequest)));
        return;
    }

    Player* connected = ObjectAccessor::FindConnectedPlayer(ObjectGuid::Create<HighGuid::Player>(mail.CharacterGuid));

    Optional<MailItems> mailItems = CreateMailItems(*mails, connected);
    if (!mailItems)
    {
        operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::Internal,
            "sendMail.items could not be created, nothing was sent"));
        return;
    }

    CharacterDatabaseTransaction transaction = CharacterDatabase.BeginTransaction();
    std::vector<uint64> mailIds = SendPlannedMails(transaction, *mails, std::move(*mailItems), mail.CharacterGuid, connected, mail.Subject,
        mail.Body);

    std::string done = Trinity::StringFormat("sends {} mails with {} copper and {} item kinds to character {}{}", mailIds.size(), mail.Money,
        mail.Items.size(), mail.CharacterGuid, connected ? ", online" : "");

    AnswerAfterCommit(std::move(operation), std::move(transaction), AdminResponse{ .RequestId = request.Context.RequestId,
        .Result = SendMailResponse{ .Online = connected != nullptr, .MailIds = std::move(mailIds) } }, std::move(done), mail.Reason);
}

namespace
{
TeleportResponse DescribeDestination(bool online, WorldLocation const& destination)
{
    return { .Online = online, .MapId = destination.GetMapId(), .PositionX = destination.GetPositionX(), .PositionY = destination.GetPositionY(),
        .PositionZ = destination.GetPositionZ(), .Orientation = destination.GetOrientation(),
        .ZoneId = sTerrainMgr.GetZoneId(PhasingHandler::GetEmptyPhaseShift(), destination) };
}

bool IsTeleportDestination(WorldLocation const& destination)
{
    MapEntry const* map = sMapStore.LookupEntry(destination.GetMapId());
    return map && !map->IsBattlegroundOrArena() && !sObjectMgr->IsTransportMap(destination.GetMapId())
        && MapManager::IsValidMapCoord(destination);
}

bool IsInWorld(Player const* player)
{
    return player && player->IsInWorld() && !player->IsBeingTeleported();
}

WorldLocation BesidePlayer(Player const& anchor, Player const* moved)
{
    float x, y, z;
    anchor.GetClosePoint(x, y, z, moved ? moved->GetCombatReach() : DEFAULT_PLAYER_COMBAT_REACH, 1.0f);
    if (std::fabs(z - anchor.GetPositionZ()) > 2.0f)
        z = anchor.GetPositionZ();
    return WorldLocation(anchor.GetMapId(), x, y, z, anchor.GetOrientation());
}

std::string_view DescribeTransferAbort(TransferAbortReason reason)
{
    switch (reason)
    {
        case TRANSFER_ABORT_MAX_PLAYERS: return "the instance is full";
        case TRANSFER_ABORT_TOO_MANY_INSTANCES: return "the character entered too many instances recently";
        case TRANSFER_ABORT_ZONE_IN_COMBAT: return "an encounter is in progress";
        case TRANSFER_ABORT_INSUF_EXPAN_LVL: return "the character's expansion does not include the map";
        case TRANSFER_ABORT_DIFFICULTY: return "the map has no instance for the character's difficulty";
        case TRANSFER_ABORT_NEED_GROUP: return "the character must be in a raid group";
        case TRANSFER_ABORT_LOCKED_TO_DIFFERENT_INSTANCE: return "the character is locked to a different instance";
        case TRANSFER_ABORT_ALREADY_COMPLETED_ENCOUNTER: return "the character is locked to an instance with a defeated encounter";
        case TRANSFER_ABORT_MAP_NOT_ALLOWED: return "the map cannot be entered";
        default: return "the character does not meet the requirements of the instance";
    }
}
}

void AdminService::MoveCharacter(std::shared_ptr<PendingOperation> operation, uint64 characterGuid, WorldLocation const& destination,
    Player* anchor, std::string_view what, std::string_view reason)
{
    AdminRequest const& request = operation->Request;
    std::string_view operationName = OperationName(request.Op);
    ObjectGuid guid = ObjectGuid::Create<HighGuid::Player>(characterGuid);
    Player* connected = ObjectAccessor::FindConnectedPlayer(guid);
    if (!connected)
    {
        TeleportResponse moved = DescribeDestination(false, destination);
        CharacterDatabaseTransaction transaction = CharacterDatabase.BeginTransaction();
        Player::SavePositionInDB(destination, moved.ZoneId, guid, transaction);
        std::string done = Trinity::StringFormat("{} character {} to map {} ({}, {}, {}), offline", what, characterGuid, destination.GetMapId(),
            destination.GetPositionX(), destination.GetPositionY(), destination.GetPositionZ());
        AnswerAfterCommit(std::move(operation), std::move(transaction), AdminResponse{ .RequestId = request.Context.RequestId,
            .Result = TeleportResult{ .Op = request.Op, .Moved = moved } }, std::move(done), reason);
        return;
    }

    if (!IsInWorld(connected))
    {
        operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::Conflict, RejectionDetail::CharacterBusy,
            Trinity::StringFormat("{}.characterGuid {} is loading or being teleported, try again", operationName, characterGuid)));
        return;
    }

    Map* anchorMap = anchor ? anchor->GetMap() : nullptr;
    if (anchorMap && anchorMap->IsDungeon())
    {
        if (anchorMap->IsRaid())
        {
            connected->SetRaidDifficultyID(anchor->GetRaidDifficultyID());
            connected->SetLegacyRaidDifficultyID(anchor->GetLegacyRaidDifficultyID());
        }
        else
            connected->SetDungeonDifficultyID(anchor->GetDungeonDifficultyID());
    }

    if (connected->GetMapId() != destination.GetMapId())
    {
        if (TransferAbortParams refused = Map::PlayerCannotEnter(destination.GetMapId(), connected))
        {
            operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::Conflict, RejectionDetail::InstanceEntryRefused,
                Trinity::StringFormat("{}.characterGuid {} cannot enter map {}: {}", operationName, characterGuid, destination.GetMapId(),
                    DescribeTransferAbort(refused.Reason))));
            return;
        }
    }

    if (anchor)
    {
        if (connected->GetBattlegroundId() && connected->GetBattlegroundId() != anchor->GetBattlegroundId())
            connected->LeaveBattleground(false, true);

        if (anchorMap->IsBattlegroundOrArena())
        {
            connected->SetBattlegroundId(anchor->GetBattlegroundId(), anchor->GetBattlegroundTypeId(), BATTLEGROUND_QUEUE_NONE);
            if (!connected->GetMap()->IsBattlegroundOrArena())
                connected->SetBattlegroundEntryPoint();
        }
    }

    if (connected->IsInFlight())
        connected->FinishTaxiFlight();
    else
        connected->SaveRecallPosition();

    Optional<uint32> instanceId;
    if (anchorMap && anchorMap->Instanceable())
        instanceId = anchor->GetInstanceId();

    if (!connected->TeleportTo(destination, TELE_TO_NONE, instanceId))
    {
        operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::Conflict, RejectionDetail::CharacterBusy,
            Trinity::StringFormat("{}.characterGuid {} cannot be teleported there now", operationName, characterGuid)));
        return;
    }

    if (anchor)
    {
        PhasingHandler::InheritPhaseShift(connected, anchor);
        connected->UpdateObjectVisibility();
    }

    TC_LOG_INFO("server.admin", "Request {}: operator account {} {} character {} to map {} ({}, {}, {}), online, reason: {}",
        request.Context.RequestId, request.Context.OperatorAccountId, what, characterGuid, destination.GetMapId(), destination.GetPositionX(),
        destination.GetPositionY(), destination.GetPositionZ(), reason);
    operation->Response.set_value(AdminResponse{ .RequestId = request.Context.RequestId,
        .Result = TeleportResult{ .Op = request.Op, .Moved = DescribeDestination(true, destination) } });
}

void AdminService::Teleport(std::shared_ptr<PendingOperation> operation)
{
    AdminRequest const& request = operation->Request;
    TeleportRequest const& teleport = request.Teleport;
    if (!IsLivingCharacter(teleport.CharacterGuid))
    {
        operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::NotFound, RejectionDetail::CharacterNotFound,
            Trinity::StringFormat("teleport.characterGuid {} is not a character", teleport.CharacterGuid)));
        return;
    }

    WorldLocation destination(teleport.MapId, teleport.PositionX, teleport.PositionY, teleport.PositionZ, teleport.Orientation);
    if (!IsTeleportDestination(destination))
    {
        operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::InvalidRequest, RejectionDetail::InvalidDestination,
            Trinity::StringFormat("teleport.mapId {} at ({}, {}, {}) is not a place a character can be teleported to", teleport.MapId,
                teleport.PositionX, teleport.PositionY, teleport.PositionZ)));
        return;
    }

    MoveCharacter(std::move(operation), teleport.CharacterGuid, destination, nullptr, "teleports", teleport.Reason);
}

bool AdminService::RejectHigherSecurity(PendingOperation& operation, std::string_view field, uint64 characterGuid) const
{
    uint32 accountId = sCharacterCache->GetCharacterAccountIdByGuid(ObjectGuid::Create<HighGuid::Player>(characterGuid));
    WorldSession* session = sWorld->FindSession(accountId);
    uint32 security = SEC_PLAYER;
    if (session)
        security = uint32(session->GetSecurity());
    else if (operation.TargetSecurity)
    {
        auto loaded = operation.TargetSecurity->find(accountId);
        if (loaded != operation.TargetSecurity->end())
            security = loaded->second;
    }

    if (security <= operation.SecurityLevel)
        return false;

    operation.Response.set_value(Reject(operation.Request.Context.RequestId, RejectionCode::PermissionDenied,
        RejectionDetail::TargetHigherSecurity, Trinity::StringFormat("{} {} belongs to account {} with security level {}, above the operator's {}",
            field, characterGuid, accountId, security, operation.SecurityLevel)));
    return true;
}

void AdminService::TeleportToPlayer(std::shared_ptr<PendingOperation> operation)
{
    AdminRequest const& request = operation->Request;
    TeleportToPlayerRequest const& teleport = request.TeleportToPlayer;
    if (!IsLivingCharacter(teleport.CharacterGuid))
    {
        operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::NotFound, RejectionDetail::CharacterNotFound,
            Trinity::StringFormat("teleportToPlayer.characterGuid {} is not a character", teleport.CharacterGuid)));
        return;
    }

    if (!IsLivingCharacter(teleport.TargetCharacterGuid))
    {
        operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::NotFound, RejectionDetail::TargetCharacterNotFound,
            Trinity::StringFormat("teleportToPlayer.targetCharacterGuid {} is not a character", teleport.TargetCharacterGuid)));
        return;
    }

    if (RejectHigherSecurity(*operation, "teleportToPlayer.characterGuid", teleport.CharacterGuid)
        || RejectHigherSecurity(*operation, "teleportToPlayer.targetCharacterGuid", teleport.TargetCharacterGuid))
        return;

    Player* target = ObjectAccessor::FindPlayer(ObjectGuid::Create<HighGuid::Player>(teleport.TargetCharacterGuid));
    if (!IsInWorld(target))
    {
        operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::Conflict, RejectionDetail::TargetNotInWorld,
            Trinity::StringFormat("teleportToPlayer.targetCharacterGuid {} is not in the world", teleport.TargetCharacterGuid)));
        return;
    }

    Player* moved = ObjectAccessor::FindConnectedPlayer(ObjectGuid::Create<HighGuid::Player>(teleport.CharacterGuid));
    Map* map = target->GetMap();
    if (map->Instanceable() && !moved)
    {
        operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::Conflict, RejectionDetail::InstanceNeedsOnlineCharacter,
            Trinity::StringFormat("teleportToPlayer.characterGuid {} is offline and cannot join the instance of map {}", teleport.CharacterGuid,
                map->GetId())));
        return;
    }

    if (map->IsBattlegroundOrArena() && !moved->IsGameMaster())
    {
        operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::Conflict, RejectionDetail::BattlegroundNeedsGmMode,
            Trinity::StringFormat("teleportToPlayer.characterGuid {} must have GM mode on to join a battleground or arena", teleport.CharacterGuid)));
        return;
    }

    if (map->IsDungeon())
    {
        if (moved->GetGroup() && moved->GetGroup() != target->GetGroup())
        {
            operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::Conflict, RejectionDetail::InstanceGroupMismatch,
                Trinity::StringFormat("teleportToPlayer.characterGuid {} is in another group than character {} in its instance",
                    teleport.CharacterGuid, teleport.TargetCharacterGuid)));
            return;
        }

        if (!moved->GetGroup() && !moved->IsGameMaster())
        {
            operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::Conflict, RejectionDetail::InstanceNeedsGmMode,
                Trinity::StringFormat("teleportToPlayer.characterGuid {} has no group and must have GM mode on to join an instance",
                    teleport.CharacterGuid)));
            return;
        }
    }

    MoveCharacter(std::move(operation), teleport.CharacterGuid, BesidePlayer(*target, moved), target,
        Trinity::StringFormat("teleports to character {}", teleport.TargetCharacterGuid), teleport.Reason);
}

void AdminService::Summon(std::shared_ptr<PendingOperation> operation)
{
    AdminRequest const& request = operation->Request;
    SummonRequest const& summon = request.Summon;
    if (!IsLivingCharacter(summon.CharacterGuid))
    {
        operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::NotFound, RejectionDetail::CharacterNotFound,
            Trinity::StringFormat("summon.characterGuid {} is not a character", summon.CharacterGuid)));
        return;
    }

    if (RejectHigherSecurity(*operation, "summon.characterGuid", summon.CharacterGuid))
        return;

    WorldSession* operatorSession = sWorld->FindSession(request.Context.OperatorAccountId);
    Player* summoner = operatorSession ? operatorSession->GetPlayer() : nullptr;
    if (summoner && summoner->GetGUID().GetCounter() == summon.CharacterGuid)
    {
        operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::InvalidRequest,
            "summon.characterGuid must not be the operator's own character"));
        return;
    }

    if (!IsInWorld(summoner))
    {
        operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::Conflict, RejectionDetail::OperatorNotInWorld,
            Trinity::StringFormat("summon: game account {} of the operator has no character in the world", request.Context.OperatorAccountId)));
        return;
    }

    Player* moved = ObjectAccessor::FindConnectedPlayer(ObjectGuid::Create<HighGuid::Player>(summon.CharacterGuid));
    Map* map = summoner->GetMap();
    if (map->Instanceable() && !moved)
    {
        operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::Conflict, RejectionDetail::InstanceNeedsOnlineCharacter,
            Trinity::StringFormat("summon.characterGuid {} is offline and cannot join the instance of map {}", summon.CharacterGuid, map->GetId())));
        return;
    }

    if (map->IsBattlegroundOrArena() && !summoner->IsGameMaster())
    {
        operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::Conflict, RejectionDetail::BattlegroundNeedsGmMode,
            Trinity::StringFormat("summon: character {} of the operator must have GM mode on to summon into a battleground or arena",
                summoner->GetGUID().GetCounter())));
        return;
    }

    if (map->IsDungeon() && moved->IsInWorld())
    {
        Map const* movedMap = moved->GetMap();
        Player* leader = nullptr;
        if (Group* group = moved->GetGroup())
            leader = ObjectAccessor::GetPlayer(map, group->GetLeaderGUID());

        bool sameMap = movedMap->GetId() == map->GetId();
        bool movedInside = sameMap && movedMap->GetInstanceId() == map->GetInstanceId();
        bool leaderInside = leader && leader->GetMapId() == map->GetId() && leader->GetInstanceId() == map->GetInstanceId();
        if ((!leaderInside && !movedInside) || (sameMap && !movedInside))
        {
            operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::Conflict, RejectionDetail::InstanceGroupMismatch,
                Trinity::StringFormat("summon.characterGuid {} is neither inside the operator's instance nor led by a character inside it",
                    summon.CharacterGuid)));
            return;
        }
    }

    MoveCharacter(std::move(operation), summon.CharacterGuid, BesidePlayer(*summoner, moved), summoner,
        Trinity::StringFormat("summons to character {}", summoner->GetGUID().GetCounter()), summon.Reason);
}

void AdminService::Unstuck(std::shared_ptr<PendingOperation> operation)
{
    AdminRequest const& request = operation->Request;
    UnstuckRequest const& unstuck = request.Unstuck;
    if (!IsLivingCharacter(unstuck.CharacterGuid))
    {
        operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::NotFound, RejectionDetail::CharacterNotFound,
            Trinity::StringFormat("unstuck.characterGuid {} is not a character", unstuck.CharacterGuid)));
        return;
    }

    if (Player* connected = ObjectAccessor::FindConnectedPlayer(ObjectGuid::Create<HighGuid::Player>(unstuck.CharacterGuid)))
    {
        if (connected->IsInWorld() && (connected->IsInCombat() || connected->IsInFlight()))
        {
            operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::Conflict, RejectionDetail::CharacterBusy,
                Trinity::StringFormat("unstuck.characterGuid {} is in combat or in flight", unstuck.CharacterGuid)));
            return;
        }

        WorldLocation home = connected->m_homebind;
        MoveCharacter(std::move(operation), unstuck.CharacterGuid, home, nullptr, "sends home", unstuck.Reason);
        return;
    }

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_CHARACTER_HOMEBIND);
    stmt->setUInt64(0, unstuck.CharacterGuid);
    _queries.AddCallback(CharacterDatabase.AsyncQuery(stmt).WithPreparedCallback([this, operation](PreparedQueryResult result) mutable
    {
        AdminRequest const& request = operation->Request;
        if (!result)
        {
            operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::NotFound, RejectionDetail::HomeNotFound,
                Trinity::StringFormat("unstuck.characterGuid {} has no home", request.Unstuck.CharacterGuid)));
            return;
        }

        Field* fields = result->Fetch();
        WorldLocation home(fields[0].GetUInt16(), fields[2].GetFloat(), fields[3].GetFloat(), fields[4].GetFloat(), fields[5].GetFloat());
        uint64 characterGuid = request.Unstuck.CharacterGuid;
        std::string_view reason = request.Unstuck.Reason;
        MoveCharacter(std::move(operation), characterGuid, home, nullptr, "sends home", reason);
    }));
}

void AdminService::SetAtLoginFlags(std::shared_ptr<PendingOperation> operation)
{
    AdminRequest const& request = operation->Request;
    SetAtLoginFlagsRequest const& change = request.SetAtLoginFlags;
    if (!IsLivingCharacter(change.CharacterGuid))
    {
        operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::NotFound, RejectionDetail::CharacterNotFound,
            Trinity::StringFormat("setAtLoginFlags.characterGuid {} is not a character", change.CharacterGuid)));
        return;
    }

    uint16 flags = (change.Rename ? AT_LOGIN_RENAME : 0) | (change.Customize ? AT_LOGIN_CUSTOMIZE : 0);
    Player* connected = ObjectAccessor::FindConnectedPlayer(ObjectGuid::Create<HighGuid::Player>(change.CharacterGuid));
    if (connected)
    {
        if (change.Rename)
            connected->SetAtLoginFlag(AT_LOGIN_RENAME);
        if (change.Customize)
            connected->SetAtLoginFlag(AT_LOGIN_CUSTOMIZE);
    }

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_ADD_AT_LOGIN_FLAG);
    stmt->setUInt16(0, flags);
    stmt->setUInt64(1, change.CharacterGuid);
    CharacterDatabaseTransaction transaction = CharacterDatabase.BeginTransaction();
    transaction->Append(stmt);

    std::string done = Trinity::StringFormat("asks character {} for{}{} at next login{}", change.CharacterGuid, change.Rename ? " a new name" : "",
        change.Rename && change.Customize ? " and" : "", change.Customize ? " a new look" : "");
    if (connected)
        done += ", online";

    AnswerAfterCommit(std::move(operation), std::move(transaction), AdminResponse{ .RequestId = request.Context.RequestId,
        .Result = SetAtLoginFlagsResponse{ .Online = connected != nullptr } }, std::move(done), change.Reason);
}

void AdminService::RenameCharacter(std::shared_ptr<PendingOperation> operation)
{
    AdminRequest const& request = operation->Request;
    RenameCharacterRequest const& rename = request.RenameCharacter;
    ObjectGuid guid = ObjectGuid::Create<HighGuid::Player>(rename.CharacterGuid);
    std::string previousName;
    if (!IsLivingCharacter(rename.CharacterGuid) || !sCharacterCache->GetCharacterNameByGuid(guid, previousName))
    {
        operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::NotFound, RejectionDetail::CharacterNotFound,
            Trinity::StringFormat("renameCharacter.characterGuid {} is not a character", rename.CharacterGuid)));
        return;
    }

    Player* connected = ObjectAccessor::FindConnectedPlayer(guid);
    std::string newName = rename.NewName;
    LocaleConstant locale = connected ? connected->GetSession()->GetSessionDbcLocale() : sWorld->GetDefaultDbcLocale();
    if (!normalizePlayerName(newName) || ObjectMgr::CheckPlayerName(newName, locale, true) != CHAR_NAME_SUCCESS)
    {
        operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::InvalidRequest, RejectionDetail::InvalidCharacterName,
            Trinity::StringFormat("renameCharacter.newName {} is not a valid character name", rename.NewName)));
        return;
    }

    if (sObjectMgr->IsReservedName(newName))
    {
        operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::InvalidRequest, RejectionDetail::InvalidCharacterName,
            Trinity::StringFormat("renameCharacter.newName {} is reserved", newName)));
        return;
    }

    if (newName == previousName)
    {
        operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::InvalidRequest, RejectionDetail::CharacterNameUnchanged,
            Trinity::StringFormat("renameCharacter.newName {} is the character's name already", newName)));
        return;
    }

    if (!sCharacterCache->GetCharacterGuidByName(newName).IsEmpty())
    {
        operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::Conflict, RejectionDetail::CharacterNameTaken,
            Trinity::StringFormat("renameCharacter.newName {} is taken", newName)));
        return;
    }

    CharacterDatabaseTransaction transaction = CharacterDatabase.BeginTransaction();
    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_DEL_CHAR_DECLINED_NAME);
    stmt->setUInt64(0, rename.CharacterGuid);
    transaction->Append(stmt);
    stmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_NAME_BY_GUID);
    stmt->setString(0, newName);
    stmt->setUInt64(1, rename.CharacterGuid);
    transaction->Append(stmt);
    stmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_REM_AT_LOGIN_FLAG);
    stmt->setUInt16(0, uint16(AT_LOGIN_RENAME));
    stmt->setUInt64(1, rename.CharacterGuid);
    transaction->Append(stmt);

    if (connected)
    {
        connected->SetName(newName);
        connected->RemoveAtLoginFlag(AT_LOGIN_RENAME);
        connected->GetSession()->KickPlayer("AdminService::RenameCharacter");
    }

    sCharacterCache->UpdateCharacterData(guid, newName);

    std::string done = Trinity::StringFormat("renames character {} from {} to {}{}", rename.CharacterGuid, previousName, newName,
        connected ? ", online and kicked" : "");
    AnswerAfterCommit(std::move(operation), std::move(transaction), AdminResponse{ .RequestId = request.Context.RequestId,
        .Result = RenameCharacterResponse{ .PreviousName = previousName, .NewName = newName, .Online = connected != nullptr } },
        std::move(done), rename.Reason);
}

void AdminService::Kick(std::shared_ptr<PendingOperation> operation)
{
    AdminRequest const& request = operation->Request;
    KickRequest const& kick = request.Kick;
    ObjectGuid guid = ObjectGuid::Create<HighGuid::Player>(kick.CharacterGuid);
    std::string name;
    if (!IsLivingCharacter(kick.CharacterGuid) || !sCharacterCache->GetCharacterNameByGuid(guid, name))
    {
        operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::NotFound, RejectionDetail::CharacterNotFound,
            Trinity::StringFormat("kick.characterGuid {} is not a character", kick.CharacterGuid)));
        return;
    }

    if (RejectHigherSecurity(*operation, "kick.characterGuid", kick.CharacterGuid))
        return;

    Player* connected = ObjectAccessor::FindConnectedPlayer(guid);
    if (!connected)
    {
        operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::Conflict, RejectionDetail::CharacterNotOnline,
            Trinity::StringFormat("kick.characterGuid {} is not online", kick.CharacterGuid)));
        return;
    }

    uint32 accountId = connected->GetSession()->GetAccountId();
    connected->GetSession()->KickPlayer("AdminService::Kick");

    TC_LOG_INFO("server.admin", "Request {}: operator account {} kicks character {} ({}) of account {}: {}", request.Context.RequestId,
        request.Context.OperatorAccountId, kick.CharacterGuid, name, accountId, kick.Reason);
    operation->Response.set_value(AdminResponse{ .RequestId = request.Context.RequestId,
        .Result = KickResponse{ .CharacterName = name, .AccountId = accountId } });
}

namespace
{
bool IsKnownIp(std::string_view ip)
{
    return !ip.empty() && ip != "0.0.0.0";
}

std::string KickedSessions(AdminResponse& response, uint32 kicked)
{
    std::get<BanResponse>(response.Result).SessionsKicked = kicked;
    return Trinity::StringFormat(", {} sessions kicked", kicked);
}

std::string OperatorName(Field const& username, uint32 operatorAccountId)
{
    return username.IsNull() ? Trinity::StringFormat("Admin-API account {}", operatorAccountId) : username.GetString();
}
}

void AdminService::Mute(std::shared_ptr<PendingOperation> operation)
{
    AdminRequest const& request = operation->Request;
    MuteRequest const& mute = request.Mute;
    ObjectGuid guid = ObjectGuid::Create<HighGuid::Player>(mute.CharacterGuid);
    if (!IsLivingCharacter(mute.CharacterGuid))
    {
        operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::NotFound, RejectionDetail::CharacterNotFound,
            Trinity::StringFormat("mute.characterGuid {} is not a character", mute.CharacterGuid)));
        return;
    }

    if (RejectHigherSecurity(*operation, "mute.characterGuid", mute.CharacterGuid))
        return;

    uint32 accountId = sCharacterCache->GetCharacterAccountIdByGuid(guid);
    LoginDatabasePreparedStatement* stmt = LoginDatabase.GetPreparedStatement(LOGIN_SEL_ACCOUNT_SANCTION_INFO);
    stmt->setUInt32(0, request.Context.OperatorAccountId);
    stmt->setUInt32(1, accountId);
    _queries.AddCallback(LoginDatabase.AsyncQuery(stmt).WithPreparedCallback([this, operation, accountId](PreparedQueryResult result)
    {
        AdminRequest const& request = operation->Request;
        MuteRequest const& mute = request.Mute;
        if (!result)
        {
            operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::NotFound, RejectionDetail::AccountNotFound,
                Trinity::StringFormat("the account {} of mute.characterGuid {} does not exist", accountId, mute.CharacterGuid)));
            return;
        }

        std::string author = OperatorName(result->Fetch()[3], request.Context.OperatorAccountId);
        WorldSession* session = sWorld->FindSession(accountId);
        int64 seconds = int64(mute.DurationMinutes) * MINUTE;
        int64 mutedUntil = session ? GameTime::GetGameTime() + seconds : 0;

        LoginDatabaseTransaction transaction = LoginDatabase.BeginTransaction();
        LoginDatabasePreparedStatement* stmt = LoginDatabase.GetPreparedStatement(LOGIN_UPD_MUTE_TIME);
        stmt->setInt64(0, session ? mutedUntil : -seconds);
        stmt->setString(1, mute.Reason);
        stmt->setString(2, author);
        stmt->setUInt32(3, accountId);
        transaction->Append(stmt);
        stmt = LoginDatabase.GetPreparedStatement(LOGIN_INS_ACCOUNT_MUTE);
        stmt->setUInt32(0, accountId);
        stmt->setUInt32(1, mute.DurationMinutes);
        stmt->setString(2, author);
        stmt->setString(3, mute.Reason);
        transaction->Append(stmt);

        std::string done = Trinity::StringFormat("mutes account {} of character {} for {} minutes{}", accountId, mute.CharacterGuid,
            mute.DurationMinutes, session ? ", online" : ", from the next login");
        AnswerAfterCommit(operation, std::move(transaction), AdminResponse{ .RequestId = request.Context.RequestId,
            .Result = MuteResponse{ .AccountId = accountId, .Online = session != nullptr, .DurationMinutes = mute.DurationMinutes,
                .MutedUntilUnix = mutedUntil } }, std::move(done), mute.Reason,
            [accountId, mutedUntil, minutes = mute.DurationMinutes, reason = mute.Reason, author = std::move(author)](AdminResponse&)
        {
            if (!mutedUntil)
                return std::string();
            WorldSession* session = sWorld->FindSession(accountId);
            if (!session)
                return std::string(", the session ended before the commit");
            session->m_muteTime = mutedUntil;
            if (session->GetPlayer())
                ChatHandler(session).PSendSysMessage(LANG_YOUR_CHAT_DISABLED, minutes, author.c_str(), reason.c_str());
            return std::string();
        });
    }));
}

void AdminService::Ban(std::shared_ptr<PendingOperation> operation)
{
    AdminRequest const& request = operation->Request;
    BanRequest const& ban = request.Ban;
    ObjectGuid guid = ObjectGuid::Create<HighGuid::Player>(ban.CharacterGuid);
    std::string name;
    if (!IsLivingCharacter(ban.CharacterGuid) || !sCharacterCache->GetCharacterNameByGuid(guid, name))
    {
        operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::NotFound, RejectionDetail::CharacterNotFound,
            Trinity::StringFormat("ban.characterGuid {} is not a character", ban.CharacterGuid)));
        return;
    }

    if (RejectHigherSecurity(*operation, "ban.characterGuid", ban.CharacterGuid))
        return;

    if (uint64(GameTime::GetGameTime()) + ban.DurationSeconds > std::numeric_limits<uint32>::max())
    {
        operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::InvalidRequest,
            Trinity::StringFormat("ban.durationSeconds {} ends after the year 2106", ban.DurationSeconds)));
        return;
    }

    uint32 accountId = sCharacterCache->GetCharacterAccountIdByGuid(guid);
    LoginDatabasePreparedStatement* stmt = LoginDatabase.GetPreparedStatement(LOGIN_SEL_ACCOUNT_SANCTION_INFO);
    stmt->setUInt32(0, request.Context.OperatorAccountId);
    stmt->setUInt32(1, accountId);
    _queries.AddCallback(LoginDatabase.AsyncQuery(stmt).WithPreparedCallback(
        [this, operation, accountId, name = std::move(name)](PreparedQueryResult result) mutable
    {
        AdminRequest const& request = operation->Request;
        BanRequest const& ban = request.Ban;
        if (!result)
        {
            operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::NotFound, RejectionDetail::AccountNotFound,
                Trinity::StringFormat("the account {} of ban.characterGuid {} does not exist", accountId, ban.CharacterGuid)));
            return;
        }

        Field* fields = result->Fetch();
        std::string author = OperatorName(fields[3], request.Context.OperatorAccountId);
        switch (ban.Target)
        {
            case BanTarget::Account:
                BanAccount(std::move(operation), accountId, std::move(name), std::move(author), fields[2].GetInt64() != 0);
                return;
            case BanTarget::Character:
                BanCharacter(std::move(operation), accountId, std::move(name), std::move(author));
                return;
            case BanTarget::Ip:
            {
                WorldSession* session = sWorld->FindSession(accountId);
                std::string ip = session ? session->GetRemoteAddress() : fields[1].GetString();
                BanIp(std::move(operation), accountId, std::move(name), std::move(author), std::move(ip));
                return;
            }
            default:
                operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::InvalidRequest, "ban.target is not known"));
                return;
        }
    }));
}

BanResponse AdminService::BanAnswer(BanRequest const& ban, uint32 accountId, std::string characterName, std::string ip,
    uint32 sessionsKicked) const
{
    int64 now = GameTime::GetGameTime();
    return BanResponse{ .Target = ban.Target, .AccountId = accountId, .CharacterName = std::move(characterName), .Ip = std::move(ip),
        .Permanent = ban.DurationSeconds == 0, .BannedAtUnix = now, .UnbanAtUnix = ban.DurationSeconds ? now + ban.DurationSeconds : 0,
        .SessionsKicked = sessionsKicked };
}

void AdminService::BanAccount(std::shared_ptr<PendingOperation> operation, uint32 accountId, std::string characterName, std::string author,
    bool banned)
{
    AdminRequest const& request = operation->Request;
    BanRequest const& ban = request.Ban;
    if (banned)
    {
        operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::Conflict, RejectionDetail::AlreadyBanned,
            Trinity::StringFormat("account {} of ban.characterGuid {} is already banned", accountId, ban.CharacterGuid)));
        return;
    }

    LoginDatabaseTransaction transaction = LoginDatabase.BeginTransaction();
    LoginDatabasePreparedStatement* stmt = LoginDatabase.GetPreparedStatement(LOGIN_UPD_ACCOUNT_NOT_BANNED);
    stmt->setUInt32(0, accountId);
    transaction->Append(stmt);
    stmt = LoginDatabase.GetPreparedStatement(LOGIN_INS_ACCOUNT_BANNED);
    stmt->setUInt32(0, accountId);
    stmt->setUInt32(1, ban.DurationSeconds);
    stmt->setString(2, author);
    stmt->setString(3, ban.Reason);
    transaction->Append(stmt);

    std::string done = Trinity::StringFormat("bans account {} of character {} {}", accountId, ban.CharacterGuid,
        ban.DurationSeconds ? Trinity::StringFormat("for {} seconds", ban.DurationSeconds) : "permanently");
    AnswerAfterCommit(operation, std::move(transaction), AdminResponse{ .RequestId = request.Context.RequestId,
        .Result = BanAnswer(ban, accountId, std::move(characterName), "", 0) }, std::move(done), ban.Reason,
        [accountId](AdminResponse& response)
    {
        uint32 kicked = 0;
        if (WorldSession* session = sWorld->FindSession(accountId))
        {
            session->KickPlayer("AdminService::BanAccount");
            ++kicked;
        }
        return KickedSessions(response, kicked);
    });
}

void AdminService::BanCharacter(std::shared_ptr<PendingOperation> operation, uint32 accountId, std::string characterName, std::string author)
{
    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_CHARACTER_BAN_ACTIVE);
    stmt->setUInt64(0, operation->Request.Ban.CharacterGuid);
    _queries.AddCallback(CharacterDatabase.AsyncQuery(stmt).WithPreparedCallback(
        [this, operation, accountId, characterName = std::move(characterName), author = std::move(author)](PreparedQueryResult result) mutable
    {
        AdminRequest const& request = operation->Request;
        BanRequest const& ban = request.Ban;
        if (result)
        {
            operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::Conflict, RejectionDetail::AlreadyBanned,
                Trinity::StringFormat("ban.characterGuid {} is already banned", ban.CharacterGuid)));
            return;
        }

        CharacterDatabaseTransaction transaction = CharacterDatabase.BeginTransaction();
        CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_CHARACTER_BAN);
        stmt->setUInt64(0, ban.CharacterGuid);
        transaction->Append(stmt);
        stmt = CharacterDatabase.GetPreparedStatement(CHAR_INS_CHARACTER_BAN);
        stmt->setUInt64(0, ban.CharacterGuid);
        stmt->setInt64(1, ban.DurationSeconds);
        stmt->setString(2, author);
        stmt->setString(3, ban.Reason);
        transaction->Append(stmt);

        std::string done = Trinity::StringFormat("bans character {} ({}) {}", ban.CharacterGuid, characterName,
            ban.DurationSeconds ? Trinity::StringFormat("for {} seconds", ban.DurationSeconds) : "permanently");
        AnswerAfterCommit(operation, std::move(transaction), AdminResponse{ .RequestId = request.Context.RequestId,
            .Result = BanAnswer(ban, accountId, std::move(characterName), "", 0) }, std::move(done), ban.Reason,
            [characterGuid = ban.CharacterGuid](AdminResponse& response)
        {
            uint32 kicked = 0;
            if (Player* connected = ObjectAccessor::FindConnectedPlayer(ObjectGuid::Create<HighGuid::Player>(characterGuid)))
            {
                connected->GetSession()->KickPlayer("AdminService::BanCharacter");
                ++kicked;
            }
            return KickedSessions(response, kicked);
        });
    }));
}

void AdminService::BanIp(std::shared_ptr<PendingOperation> operation, uint32 accountId, std::string characterName, std::string author,
    std::string ip)
{
    AdminRequest const& request = operation->Request;
    if (!IsKnownIp(ip))
    {
        operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::Conflict, RejectionDetail::IpNotKnown,
            Trinity::StringFormat("no IP address is known for account {} of ban.characterGuid {}", accountId, request.Ban.CharacterGuid)));
        return;
    }

    LoginDatabasePreparedStatement* stmt = LoginDatabase.GetPreparedStatement(LOGIN_SEL_IP_INFO);
    stmt->setString(0, ip);
    _queries.AddCallback(LoginDatabase.AsyncQuery(stmt).WithPreparedCallback([this, operation, accountId,
        characterName = std::move(characterName), author = std::move(author), ip = std::move(ip)](PreparedQueryResult result) mutable
    {
        AdminRequest const& request = operation->Request;
        BanRequest const& ban = request.Ban;
        if (result)
        {
            do
            {
                if (result->Fetch()[0].GetInt64() != 0)
                {
                    operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::Conflict, RejectionDetail::AlreadyBanned,
                        Trinity::StringFormat("IP {} of ban.characterGuid {} is already banned", ip, ban.CharacterGuid)));
                    return;
                }
            } while (result->NextRow());
        }

        LoginDatabaseTransaction transaction = LoginDatabase.BeginTransaction();
        LoginDatabasePreparedStatement* stmt = LoginDatabase.GetPreparedStatement(LOGIN_INS_IP_BANNED);
        stmt->setString(0, ip);
        stmt->setUInt32(1, ban.DurationSeconds);
        stmt->setString(2, author);
        stmt->setString(3, ban.Reason);
        transaction->Append(stmt);

        std::string done = Trinity::StringFormat("bans IP {} of character {} {}", ip, ban.CharacterGuid,
            ban.DurationSeconds ? Trinity::StringFormat("for {} seconds", ban.DurationSeconds) : "permanently");
        AnswerAfterCommit(operation, std::move(transaction), AdminResponse{ .RequestId = request.Context.RequestId,
            .Result = BanAnswer(ban, accountId, std::move(characterName), ip, 0) }, std::move(done), ban.Reason,
            [ip](AdminResponse& response)
        {
            uint32 kicked = 0;
            for (auto const& [sessionAccountId, session] : sWorld->GetAllSessions())
            {
                if (session->GetRemoteAddress() != ip)
                    continue;
                session->KickPlayer("AdminService::BanIp");
                ++kicked;
            }
            return KickedSessions(response, kicked);
        });
    }));
}

namespace
{
uint32 PlayersInWorld()
{
    uint32 players = 0;
    for (auto const& [accountId, session] : sWorld->GetAllSessions())
        if (session && session->GetPlayer() && session->GetPlayer()->IsInWorld())
            ++players;
    return players;
}

uint32 SendSystemMessage(std::string const& text)
{
    uint32 recipients = PlayersInWorld();
    sWorld->SendServerMessage(SERVER_MSG_STRING,
        ChatHandler::PGetParseString(sObjectMgr->GetTrinityStringForDBCLocale(LANG_SYSTEMMESSAGE), text.c_str()));
    return recipients;
}

uint32 SendNotification(std::string const& text)
{
    uint32 recipients = PlayersInWorld();
    std::string notification = sObjectMgr->GetTrinityStringForDBCLocale(LANG_GLOBAL_NOTIFY);
    notification += text;
    sWorld->SendGlobalMessage(WorldPackets::Chat::PrintNotification(notification).Write());
    return recipients;
}

uint32 SendRaidWarning(std::string const& text)
{
    uint32 recipients = PlayersInWorld();
    WorldPackets::Chat::Chat packet;
    packet.Initialize(CHAT_MSG_RAID_WARNING, LANG_UNIVERSAL, nullptr, nullptr, text);
    sWorld->SendGlobalMessage(packet.Write());
    return recipients;
}

constexpr std::string_view LauncherAnnouncementAuthor = "Admin";
}

void AdminService::Announce(std::shared_ptr<PendingOperation> operation)
{
    AdminRequest const& request = operation->Request;
    AnnounceRequest const& announce = request.Announce;
    uint32 recipients = 0;
    std::string_view kind;
    switch (announce.Type)
    {
        case AnnounceType::Chat:
            recipients = SendSystemMessage(announce.Text);
            kind = "a system message";
            break;
        case AnnounceType::Notify:
            recipients = SendNotification(announce.Text);
            kind = "a notification";
            break;
        case AnnounceType::RaidWarning:
            recipients = SendRaidWarning(announce.Text);
            kind = "a raid warning";
            break;
        case AnnounceType::Launcher:
            AnnounceOnLauncher(std::move(operation));
            return;
        default:
            operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::InvalidRequest, "announce.type is not known"));
            return;
    }

    TC_LOG_INFO("server.admin", "Request {}: operator account {} sends {} to {} players: {}", request.Context.RequestId,
        request.Context.OperatorAccountId, kind, recipients, announce.Text);
    operation->Response.set_value(AdminResponse{ .RequestId = request.Context.RequestId,
        .Result = AnnounceResponse{ .Type = announce.Type, .Recipients = recipients } });
}

void AdminService::AnnounceOnLauncher(std::shared_ptr<PendingOperation> operation)
{
    AdminRequest const& request = operation->Request;
    AnnounceRequest const& announce = request.Announce;
    int64 now = GameTime::GetGameTime();
    Optional<int64> expires = LauncherAnnouncementExpiresAt(now, announce.DurationSeconds);
    if (!expires)
    {
        operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::InvalidRequest,
            Trinity::StringFormat("announce.durationSeconds {} ends after the year 2106", announce.DurationSeconds)));
        return;
    }

    LoginDatabaseTransaction transaction = LoginDatabase.BeginTransaction();
    LoginDatabasePreparedStatement* stmt = LoginDatabase.GetPreparedStatement(LOGIN_INS_LAUNCHER_ANNOUNCEMENT);
    stmt->setString(0, announce.Text);
    stmt->setString(1, LauncherAnnouncementAuthor);
    stmt->setUInt32(2, _realmId);
    stmt->setUInt32(3, uint32(now));
    stmt->setUInt32(4, uint32(*expires));
    transaction->Append(stmt);

    _transactions.AddCallback(LoginDatabase.AsyncCommitTransaction(transaction)).AfterComplete(
        [this, operation, now, expires = *expires](bool written)
    {
        AdminRequest const& request = operation->Request;
        AnnounceRequest const& announce = request.Announce;
        if (!written)
        {
            TC_LOG_ERROR("server.admin", "Request {}: the auth database did not store the launcher announcement of operator account {}: {}",
                request.Context.RequestId, request.Context.OperatorAccountId, announce.Text);
            operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::Internal,
                "the auth database did not store the launcher announcement"));
            return;
        }

        LoginDatabasePreparedStatement* stmt = LoginDatabase.GetPreparedStatement(LOGIN_SEL_LAUNCHER_ANNOUNCEMENT_ID);
        stmt->setString(0, announce.Text);
        stmt->setString(1, LauncherAnnouncementAuthor);
        stmt->setUInt32(2, uint32(now));
        _queries.AddCallback(LoginDatabase.AsyncQuery(stmt).WithPreparedCallback([operation, now, expires](PreparedQueryResult result)
        {
            AdminRequest const& request = operation->Request;
            AnnounceRequest const& announce = request.Announce;
            if (!result || (*result)[0].IsNull())
            {
                TC_LOG_ERROR("server.admin", "Request {}: the launcher announcement of operator account {} was not found after storing it: {}",
                    request.Context.RequestId, request.Context.OperatorAccountId, announce.Text);
                operation->Response.set_value(Reject(request.Context.RequestId, RejectionCode::Internal,
                    "the auth database did not store the launcher announcement"));
                return;
            }

            uint32 id = (*result)[0].GetUInt32();
            uint32 recipients = SendSystemMessage(announce.Text);
            TC_LOG_INFO("server.admin", "Request {}: operator account {} posts launcher announcement #{} until {}, to {} players in game: {}",
                request.Context.RequestId, request.Context.OperatorAccountId, id, expires, recipients, announce.Text);
            operation->Response.set_value(AdminResponse{ .RequestId = request.Context.RequestId,
                .Result = AnnounceResponse{ .Type = AnnounceType::Launcher, .Recipients = recipients, .LauncherAnnouncementId = id,
                    .CreatedAtUnix = now, .ExpiresAtUnix = expires } });
        }));
    });
}

void AdminService::AnswerAfterCommit(std::shared_ptr<PendingOperation> operation, CharacterDatabaseTransaction transaction,
    AdminResponse response, std::string done, std::string_view reason)
{
    AnswerAfterCommit(std::move(operation), std::move(transaction), std::move(response), std::move(done), reason, {});
}

void AdminService::AnswerAfterCommit(std::shared_ptr<PendingOperation> operation, CharacterDatabaseTransaction transaction,
    AdminResponse response, std::string done, std::string_view reason, AfterCommit afterCommit)
{
    AnswerAfterCommit(std::move(operation), CharacterDatabase.AsyncCommitTransaction(transaction), "characters", std::move(response),
        std::move(done), reason, std::move(afterCommit));
}

void AdminService::AnswerAfterCommit(std::shared_ptr<PendingOperation> operation, LoginDatabaseTransaction transaction,
    AdminResponse response, std::string done, std::string_view reason, AfterCommit afterCommit)
{
    AnswerAfterCommit(std::move(operation), LoginDatabase.AsyncCommitTransaction(transaction), "auth", std::move(response),
        std::move(done), reason, std::move(afterCommit));
}

void AdminService::AnswerAfterCommit(std::shared_ptr<PendingOperation> operation, TransactionCallback commit, std::string_view database,
    AdminResponse response, std::string done, std::string_view reason, AfterCommit afterCommit, Optional<AdminResponse> unsaved)
{
    _transactions.AddCallback(std::move(commit)).AfterComplete([operation, database = std::string(database), response = std::move(response),
        done = std::move(done), reason = std::string(reason), afterCommit = std::move(afterCommit), unsaved = std::move(unsaved)](bool written) mutable
    {
        RequestContext const& context = operation->Request.Context;
        if (!written)
        {
            TC_LOG_ERROR("server.admin", "Request {}: the {} database did not write: operator account {} {}{}: {}",
                context.RequestId, database, context.OperatorAccountId, done, unsaved ? ", given but not saved" : "", reason);
            if (unsaved)
                operation->Response.set_value(std::move(*unsaved));
            else
                operation->Response.set_value(Reject(context.RequestId, RejectionCode::Internal,
                    Trinity::StringFormat("the {} database did not write the change", database)));
            return;
        }

        if (afterCommit)
            done += afterCommit(response);

        TC_LOG_INFO("server.admin", "Request {}: operator account {} {}: {}", context.RequestId, context.OperatorAccountId, done, reason);
        operation->Response.set_value(std::move(response));
    });
}

AdminResponse AdminService::ScheduleShutdown(AdminRequest const& request)
{
    if (World::IsStopped())
        return Stopping(request.Context.RequestId);

    ScheduleShutdownRequest const& shutdown = request.ScheduleShutdown;
    TC_LOG_INFO("server.admin", "Request {}: operator account {} schedules a {} in {} seconds: {}", request.Context.RequestId,
        request.Context.OperatorAccountId, shutdown.Restart ? "restart" : "shutdown", shutdown.DelaySeconds, shutdown.Reason);

    sWorld->ShutdownServ(shutdown.DelaySeconds, shutdown.Restart ? SHUTDOWN_MASK_RESTART : 0,
        shutdown.Restart ? RESTART_EXIT_CODE : SHUTDOWN_EXIT_CODE, shutdown.Reason);

    return { .RequestId = request.Context.RequestId,
        .Result = ScheduleShutdownResponse{ .ShutdownInSeconds = sWorld->GetShutDownTimeLeft(), .Restart = shutdown.Restart } };
}

AdminResponse AdminService::AddonPush(AdminRequest const& request)
{
    AddonPushRequest const& push = request.AddonPush;
    ObjectGuid guid = ObjectGuid::Create<HighGuid::Player>(push.CharacterGuid);
    std::string name;
    if (!IsLivingCharacter(push.CharacterGuid) || !sCharacterCache->GetCharacterNameByGuid(guid, name))
        return Reject(request.Context.RequestId, RejectionCode::NotFound, RejectionDetail::CharacterNotFound,
            Trinity::StringFormat("addonPush.characterGuid {} is not a character", push.CharacterGuid));

    Player* player = ObjectAccessor::FindPlayer(guid);
    if (!player || !player->IsInWorld())
        return Reject(request.Context.RequestId, RejectionCode::Unavailable, RejectionDetail::CharacterNotOnline,
            Trinity::StringFormat("addonPush.characterGuid {} is not online", push.CharacterGuid));

    Addon::WorldSessionChannel* channel = player->GetSession()->GetAdminAddonChannel();
    if (!channel || !channel->Push(Addon::PushMessage(push.Kind, push.Text, push.From)))
        return Reject(request.Context.RequestId, RejectionCode::Conflict, RejectionDetail::AddonNotConnected,
            Trinity::StringFormat("addonPush.characterGuid {} has no admin addon connected", push.CharacterGuid));

    TC_LOG_INFO("server.admin", "Request {}: operator account {} pushes a {} from {} to character {} ({}): {}", request.Context.RequestId,
        request.Context.OperatorAccountId, Addon::PushKindName(push.Kind), push.From, push.CharacterGuid, name, push.Text);
    return { .RequestId = request.Context.RequestId, .Result = AddonPushResponse{ .CharacterName = name } };
}

AdminResponse AdminService::AddonNotes(AdminRequest const& request)
{
    AddonNotesRequest const& notes = request.AddonNotes;
    ObjectGuid guid = ObjectGuid::Create<HighGuid::Player>(notes.ViewerGuid);
    std::string name;
    if (!IsLivingCharacter(notes.ViewerGuid) || !sCharacterCache->GetCharacterNameByGuid(guid, name))
        return Reject(request.Context.RequestId, RejectionCode::NotFound, RejectionDetail::CharacterNotFound,
            Trinity::StringFormat("addonNotes.viewerGuid {} is not a character", notes.ViewerGuid));

    Player* player = ObjectAccessor::FindPlayer(guid);
    if (!player || !player->IsInWorld())
        return Reject(request.Context.RequestId, RejectionCode::Unavailable, RejectionDetail::CharacterNotOnline,
            Trinity::StringFormat("addonNotes.viewerGuid {} is not online", notes.ViewerGuid));

    if (!player->GetSession()->HasPermission(rbac::RBAC_PERM_ADMIN_CHAR_VIEW))
    {
        Rejection denied = PermissionDenied(rbac::RBAC_PERM_ADMIN_CHAR_VIEW);
        denied.Message = Trinity::StringFormat("the account of addonNotes.viewerGuid {} lacks the permission {}", notes.ViewerGuid,
            uint32(rbac::RBAC_PERM_ADMIN_CHAR_VIEW));
        return { .RequestId = request.Context.RequestId, .Result = std::move(denied) };
    }

    Addon::WorldSessionChannel* channel = player->GetSession()->GetAdminAddonChannel();
    if (!channel || !channel->Push(Addon::NotesMessage(notes)))
        return Reject(request.Context.RequestId, RejectionCode::Conflict, RejectionDetail::AddonNotConnected,
            Trinity::StringFormat("addonNotes.viewerGuid {} has no admin addon connected", notes.ViewerGuid));

    TC_LOG_INFO("server.admin", "Request {}: operator account {} sends {} of {} notes on character {} to character {} ({})",
        request.Context.RequestId, request.Context.OperatorAccountId, notes.Notes.size(), notes.Total, notes.CharacterGuid, notes.ViewerGuid, name);
    return { .RequestId = request.Context.RequestId, .Result = AddonNotesResponse{ .ViewerName = name } };
}

AdminResponse AdminService::AddonTicketAnswer(AdminRequest const& request)
{
    AddonTicketAnswerRequest const& answer = request.AddonTicketAnswer;
    ObjectGuid guid = ObjectGuid::Create<HighGuid::Player>(answer.ViewerGuid);
    std::string name;
    if (!IsLivingCharacter(answer.ViewerGuid) || !sCharacterCache->GetCharacterNameByGuid(guid, name))
        return Reject(request.Context.RequestId, RejectionCode::NotFound, RejectionDetail::CharacterNotFound,
            Trinity::StringFormat("addonTicketAnswer.viewerGuid {} is not a character", answer.ViewerGuid));

    Player* player = ObjectAccessor::FindPlayer(guid);
    if (!player || !player->IsInWorld())
        return Reject(request.Context.RequestId, RejectionCode::Unavailable, RejectionDetail::CharacterNotOnline,
            Trinity::StringFormat("addonTicketAnswer.viewerGuid {} is not online", answer.ViewerGuid));

    Addon::WorldSessionChannel* channel = player->GetSession()->GetAdminAddonChannel();
    Addon::TicketAnswerOutcome outcome = channel ? channel->AnswerTicket(Addon::TicketAnswerMessage(answer)) : Addon::TicketAnswerOutcome::NotConnected;
    switch (outcome)
    {
        case Addon::TicketAnswerOutcome::NotConnected:
            return Reject(request.Context.RequestId, RejectionCode::Conflict, RejectionDetail::AddonNotConnected,
                Trinity::StringFormat("addonTicketAnswer.viewerGuid {} has no admin addon connected", answer.ViewerGuid));
        case Addon::TicketAnswerOutcome::NotPending:
            return Reject(request.Context.RequestId, RejectionCode::Conflict, RejectionDetail::AddonRequestNotPending,
                Trinity::StringFormat("addon request {} of addonTicketAnswer.viewerGuid {} is not waiting for an answer", answer.MessageId,
                    answer.ViewerGuid));
        case Addon::TicketAnswerOutcome::Sent:
            break;
    }

    TC_LOG_INFO("server.admin", "Request {}: operator account {} answers addon request {} of character {} ({}){}{}", request.Context.RequestId,
        request.Context.OperatorAccountId, answer.MessageId, answer.ViewerGuid, name, answer.Error.empty() ? "" : " with ", answer.Error);
    return { .RequestId = request.Context.RequestId, .Result = AddonTicketAnswerResponse{ .ViewerName = name } };
}

QueryCallback StartTicketPoll(TicketPoll poll)
{
    std::shared_ptr<TicketPoll const> state = std::make_shared<TicketPoll>(std::move(poll));
    return state->Query("SELECT 1 FROM information_schema.tables WHERE table_schema = DATABASE() AND table_name = 'support_tickets'")
        .WithChainingCallback([state](QueryCallback& callback, QueryResult exists)
        {
            if (!exists)
            {
                state->Failed();
                return;
            }

            if (!state->LastTicketId)
                callback.SetNextQuery(state->Query(Trinity::StringFormat("SELECT COALESCE(MAX(id), 0) FROM support_tickets WHERE realmId = {}",
                    state->RealmId)));
            else
                callback.SetNextQuery(state->Query(Trinity::StringFormat(
                    "SELECT id, category, subject, characterGuid, characterName FROM support_tickets WHERE realmId = {} AND id > {} ORDER BY id LIMIT {}",
                    state->RealmId, *state->LastTicketId, MaxNewTicketsPerPoll)));
        })
        .WithCallback([state](QueryResult result)
        {
            if (!state->LastTicketId)
                state->Baseline(std::move(result));
            else
                state->NewTickets(std::move(result));
        });
}

void AdminService::PollTickets(uint32 diff)
{
    _ticketPollTimer += diff;
    if (_ticketPolling || _ticketPollTimer < TicketPollIntervalMs)
        return;

    _ticketPollTimer = 0;
    _ticketPolling = true;
    _queries.AddCallback(StartTicketPoll({
        .Query = [](std::string const& sql) { return LoginDatabase.AsyncQuery(sql.c_str()); },
        .RealmId = _realmId,
        .LastTicketId = _lastTicketId,
        .Failed = [this]() { TicketReadFailed(); },
        .Baseline = [this](QueryResult baseline)
        {
            _ticketPolling = false;
            if (!baseline)
            {
                TicketReadFailed();
                return;
            }

            _ticketReadFailed = false;
            _lastTicketId = uint32(baseline->Fetch()[0].GetUInt64());
        },
        .NewTickets = [this](QueryResult tickets) { ReadNewTickets(std::move(tickets)); }
    }));
}

void AdminService::ReadNewTickets(QueryResult result)
{
    _ticketPolling = false;
    _ticketReadFailed = false;
    if (!result)
        return;

    do
    {
        Field* fields = result->Fetch();
        Addon::NewTicket ticket{ .Id = fields[0].GetUInt32(), .Category = fields[1].GetString(), .Subject = fields[2].GetString(),
            .CharacterGuid = fields[3].GetUInt64(), .CharacterName = fields[4].GetString() };
        _lastTicketId = std::max(_lastTicketId.value_or(0), ticket.Id);
        NotifyNewTicket(ticket);
    } while (result->NextRow());
}

void AdminService::TicketReadFailed()
{
    _ticketPolling = false;
    if (_ticketReadFailed)
        return;

    _ticketReadFailed = true;
    TC_LOG_WARN("server.admin", "The Admin service cannot read support_tickets of the auth database; new tickets reach no admin addon until it can");
}

void AdminService::NotifyNewTicket(Addon::NewTicket const& ticket)
{
    Addon::Message const message = Addon::TicketNewMessage(ticket);
    uint32 notified = 0;
    for (auto const& [accountId, session] : sWorld->GetAllSessions())
        if (Addon::WorldSessionChannel* channel = session->GetAdminAddonChannel())
            if (channel->Push(message, rbac::RBAC_PERM_ADMIN_TICKETS))
                ++notified;

    TC_LOG_INFO("server.admin", "Support ticket {} ({}) is new; {} admin addon session(s) notified", ticket.Id, ticket.Category, notified);
    PublishEvent([&]() -> EventKind
    {
        return TicketCreatedEvent{ .TicketId = ticket.Id, .Category = ticket.Category, .Subject = ticket.Subject,
            .CharacterGuid = ticket.CharacterGuid, .CharacterName = ticket.CharacterName, .Notified = notified };
    });
}

AdminResponse AdminService::AddonInspect(AdminRequest const& request)
{
    AddonInspectRequest const& inspect = request.AddonInspect;
    ObjectGuid guid = ObjectGuid::Create<HighGuid::Player>(inspect.ViewerGuid);
    std::string name;
    if (!IsLivingCharacter(inspect.ViewerGuid) || !sCharacterCache->GetCharacterNameByGuid(guid, name))
        return Reject(request.Context.RequestId, RejectionCode::NotFound, RejectionDetail::CharacterNotFound,
            Trinity::StringFormat("addonInspect.viewerGuid {} is not a character", inspect.ViewerGuid));

    Player* player = ObjectAccessor::FindPlayer(guid);
    if (!player || !player->IsInWorld())
        return Reject(request.Context.RequestId, RejectionCode::Unavailable, RejectionDetail::CharacterNotOnline,
            Trinity::StringFormat("addonInspect.viewerGuid {} is not online", inspect.ViewerGuid));

    if (!player->GetSession()->HasPermission(rbac::RBAC_PERM_ADMIN_CONTENT_VIEW))
    {
        Rejection denied = PermissionDenied(rbac::RBAC_PERM_ADMIN_CONTENT_VIEW);
        denied.Message = Trinity::StringFormat("the account of addonInspect.viewerGuid {} lacks the permission {}", inspect.ViewerGuid,
            uint32(rbac::RBAC_PERM_ADMIN_CONTENT_VIEW));
        return { .RequestId = request.Context.RequestId, .Result = std::move(denied) };
    }

    Addon::WorldSessionChannel* channel = player->GetSession()->GetAdminAddonChannel();
    if (!channel || !channel->Push(Addon::InspectInfoMessage(inspect)))
        return Reject(request.Context.RequestId, RejectionCode::Conflict, RejectionDetail::AddonNotConnected,
            Trinity::StringFormat("addonInspect.viewerGuid {} has no admin addon connected", inspect.ViewerGuid));

    TC_LOG_INFO("server.admin", "Request {}: operator account {} sends the matrix and findings of {} {} to character {} ({})",
        request.Context.RequestId, request.Context.OperatorAccountId, Addon::InspectKindName(inspect.Kind), inspect.Entry,
        inspect.ViewerGuid, name);
    return { .RequestId = request.Context.RequestId, .Result = AddonInspectResponse{ .ViewerName = name } };
}

AdminResponse AdminService::CancelShutdown(AdminRequest const& request)
{
    uint32 secondsLeft = sWorld->ShutdownCancel();
    TC_LOG_INFO("server.admin", "Request {}: operator account {} cancels the shutdown ({} seconds left)", request.Context.RequestId,
        request.Context.OperatorAccountId, secondsLeft);

    return { .RequestId = request.Context.RequestId,
        .Result = CancelShutdownResponse{ .WasScheduled = secondsLeft > 0, .SecondsLeft = secondsLeft } };
}

AdminResponse AdminService::ReloadShop(AdminRequest const& request)
{
    Trinity::Shop::ShopCounts counts = Trinity::Shop::ReloadShop();
    TC_LOG_INFO("server.admin", "Request {}: operator account {} reloads the shop: {} tabs, {} products", request.Context.RequestId,
        request.Context.OperatorAccountId, counts.Tabs, counts.Products);

    return { .RequestId = request.Context.RequestId, .Result = ReloadShopResponse{ .Tabs = counts.Tabs, .Products = counts.Products } };
}

AdminResponse CancelGoldListingAnswer(std::string requestId, Trinity::Shop::CancelGoldListingResult const& result)
{
    Trinity::Shop::CancelledGoldListing const& listing = result.Listing;
    switch (result.Status)
    {
        case Trinity::Shop::CancelGoldListingStatus::Cancelled:
            return { .RequestId = std::move(requestId), .Result = CancelGoldListingResponse{ .ListingId = listing.ListingId,
                .SellerAccount = listing.SellerAccount, .SellerGuid = listing.SellerGuid, .Gold = listing.Gold } };
        case Trinity::Shop::CancelGoldListingStatus::SellerGone:
            return Reject(std::move(requestId), RejectionCode::NotFound, RejectionDetail::CharacterNotFound,
                Trinity::StringFormat("the seller character {} of the Gold Market listing {} no longer exists, the listing stays", listing.SellerGuid,
                    listing.ListingId));
        case Trinity::Shop::CancelGoldListingStatus::Failed:
            return Reject(std::move(requestId), RejectionCode::Internal,
                Trinity::StringFormat("the Gold Market listing {} could not be removed (database error), try again", listing.ListingId));
        case Trinity::Shop::CancelGoldListingStatus::NotFound:
        default:
            return Reject(std::move(requestId), RejectionCode::NotFound, RejectionDetail::GoldListingNotFound,
                Trinity::StringFormat("the Gold Market listing {} does not exist (sold or removed already)", listing.ListingId));
    }
}

AdminResponse AdminService::CancelGoldListing(AdminRequest const& request)
{
    uint32 listingId = request.CancelGoldListing.ListingId;
    Trinity::Shop::CancelGoldListingResult result = Trinity::Shop::CancelGoldListing(listingId);
    if (result.Status == Trinity::Shop::CancelGoldListingStatus::Cancelled)
        TC_LOG_INFO("server.admin", "Request {}: operator account {} cancels the Gold Market listing {} of account {}, {} gold mailed back to {}",
            request.Context.RequestId, request.Context.OperatorAccountId, listingId, result.Listing.SellerAccount, result.Listing.Gold,
            result.Listing.SellerGuid);
    else
        TC_LOG_INFO("server.admin", "Request {}: operator account {} cannot cancel the Gold Market listing {} (status {})", request.Context.RequestId,
            request.Context.OperatorAccountId, listingId, uint32(result.Status));

    return CancelGoldListingAnswer(request.Context.RequestId, result);
}

ServerStatusResponse AdminService::CollectServerStatus() const
{
    ServerStatusResponse status;
    status.UptimeSeconds = GameTime::GetUptime();
    status.PlayersOnline = sWorld->GetPlayerCount();
    status.PlayersOnlineMax = sWorld->GetMaxPlayerCount();
    status.PlayersQueued = sWorld->GetQueuedSessionCount();
    status.UpdateDiffAvgMs = _diffs.Average();
    status.UpdateDiffMaxMs = _diffs.Max();

    sMapMgr->DoForAllMaps([&status](Map const* map)
    {
        if (map->Instanceable())
            ++status.InstancesLoaded;
        else
            ++status.MapsLoaded;
    });

    if (std::shared_ptr<Realm const> realm = sRealmList->GetCurrentRealm())
        status.Build = realm->Build;

    status.Ruleset = std::string(sRuleset.GetName());
    status.Revision = GitRevision::GetHash();
    status.ServerVersion = GitRevision::GetFullVersion();
    status.RealmId = _realmId;
    status.ShuttingDown = sWorld->IsShuttingDown();
    status.ShutdownInSeconds = sWorld->GetShutDownTimeLeft();
    return status;
}

ListOnlinePlayersResponse AdminService::ListOnlinePlayers() const
{
    ListOnlinePlayersResponse online;
    for (auto const& [guid, player] : ObjectAccessor::GetPlayers())
        if (player->IsInWorld() && player->GetSession())
            online.Players.push_back(DescribePlayer(*player));

    return online;
}

GetCharacterResponse AdminService::GetCharacter(GetCharacterRequest const& request) const
{
    GetCharacterResponse character;
    if (Player const* player = ObjectAccessor::FindPlayer(ObjectGuid::Create<HighGuid::Player>(request.Guid)))
        if (player->GetSession())
            character.Player = DescribePlayer(*player);

    return character;
}

GetItemTooltipsResponse AdminService::GetItemTooltips(GetItemTooltipsRequest const& request) const
{
    GetItemTooltipsResponse tooltips;
    for (uint32 itemId : request.ItemIds)
    {
        if (ItemTemplate const* proto = sObjectMgr->GetItemTemplate(itemId))
            tooltips.Items.push_back(DescribeItem(*proto));
        else
            tooltips.UnknownItemIds.push_back(itemId);
    }

    return tooltips;
}
}
