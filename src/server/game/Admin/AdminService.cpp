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
#include "Configuration/Config.h"
#include "DatabaseEnv.h"
#include "GameTime.h"
#include "GitRevision.h"
#include "Log.h"
#include "Map.h"
#include "MapManager.h"
#include "RBAC.h"
#include "RealmList.h"
#include "Ruleset.h"
#include "World.h"
#include <boost/beast/http/field.hpp>
#include <openssl/ssl.h>
#include <openssl/x509_vfy.h>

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

bool AdminService::InitializeSsl(std::string const& allowedClient)
{
    std::string certFile = sConfigMgr->GetStringDefault("Admin.CertFile", "");
    std::string keyFile = sConfigMgr->GetStringDefault("Admin.KeyFile", "");
    std::string clientCaFile = sConfigMgr->GetStringDefault("Admin.ClientCAFile", "");

    if (certFile.empty() || keyFile.empty() || clientCaFile.empty() || allowedClient.empty())
    {
        TC_LOG_ERROR("server.admin", "Admin.CertFile, Admin.KeyFile, Admin.ClientCAFile and Admin.AllowedClientCN must all be set, admin service not started");
        return false;
    }

    SSL_CTX* native = _sslContext.native_handle();
    if (!SSL_CTX_set_min_proto_version(native, TLS1_3_VERSION))
    {
        TC_LOG_ERROR("server.admin", "OpenSSL refuses TLS 1.3 only, admin service not started");
        return false;
    }

    boost::system::error_code error;
    auto failed = [&](std::string_view what, std::string_view file)
    {
        if (!error)
            return false;
        TC_LOG_ERROR("server.admin", "{} {}: {}, admin service not started", what, file, error.message());
        return true;
    };

    _sslContext.use_certificate_chain_file(certFile, error);
    if (failed("Cannot load Admin.CertFile", certFile))
        return false;

    _sslContext.use_private_key_file(keyFile, boost::asio::ssl::context::pem, error);
    if (failed("Cannot load Admin.KeyFile", keyFile))
        return false;

    _sslContext.load_verify_file(clientCaFile, error);
    if (failed("Cannot load Admin.ClientCAFile", clientCaFile))
        return false;

    if (STACK_OF(X509_NAME)* clientCas = SSL_load_client_CA_file(clientCaFile.c_str()))
        SSL_CTX_set_client_CA_list(native, clientCas);

    X509_VERIFY_PARAM* verifyParam = SSL_CTX_get0_param(native);
    if (!X509_VERIFY_PARAM_set_purpose(verifyParam, X509_PURPOSE_SSL_CLIENT)
        || !X509_VERIFY_PARAM_set1_host(verifyParam, allowedClient.c_str(), allowedClient.size()))
    {
        TC_LOG_ERROR("server.admin", "Cannot pin the client certificate to Admin.AllowedClientCN {}, admin service not started", allowedClient);
        return false;
    }
    X509_VERIFY_PARAM_set_hostflags(verifyParam, X509_CHECK_FLAG_NO_WILDCARDS);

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

    std::string allowedClient = sConfigMgr->GetStringDefault("Admin.AllowedClientCN", "");
    if (!InitializeSsl(allowedClient))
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
    TC_LOG_INFO("server.admin", "Admin service listening on {}:{} (mTLS, client {})", bindIp, port, allowedClient);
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

void AdminService::Enqueue(std::shared_ptr<PendingOperation> operation)
{
    if (!_queue.Push(operation))
        operation->Response.set_value(Stopping(operation->Request.Context.RequestId));
}

void AdminService::Update(uint32 diff)
{
    if (!_running)
        return;

    _diffs.Add(diff);

    for (std::shared_ptr<PendingOperation>& operation : _queue.Take())
        operation->Response.set_value(Execute(*operation));
}

AdminResponse AdminService::Execute(PendingOperation& operation)
{
    AdminRequest const& request = operation.Request;

    rbac::RBACData operatorRbac(request.Context.OperatorAccountId, "", _realmId, operation.SecurityLevel);
    operatorRbac.LoadFromDBCallback(operation.Permissions);

    if (Optional<Rejection> denied = CheckPermission(request.Op, operatorRbac.GetPermissions()))
    {
        TC_LOG_INFO("server.admin", "Request {}: operator account {} lacks permission {} for {}", request.Context.RequestId,
            request.Context.OperatorAccountId, denied->RequiredPermission, OperationName(request.Op));
        return { .RequestId = request.Context.RequestId, .Result = std::move(*denied) };
    }

    TC_LOG_DEBUG("server.admin", "Request {}: operator account {} runs {}", request.Context.RequestId,
        request.Context.OperatorAccountId, OperationName(request.Op));

    switch (request.Op)
    {
        case Operation::ServerStatus:
            return { .RequestId = request.Context.RequestId, .Result = CollectServerStatus() };
        case Operation::ScheduleShutdown:
            return ScheduleShutdown(request);
        case Operation::CancelShutdown:
            return CancelShutdown(request);
    }

    return Reject(request.Context.RequestId, RejectionCode::UnknownOperation, "operation not implemented");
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

AdminResponse AdminService::CancelShutdown(AdminRequest const& request)
{
    uint32 secondsLeft = sWorld->ShutdownCancel();
    TC_LOG_INFO("server.admin", "Request {}: operator account {} cancels the shutdown ({} seconds left)", request.Context.RequestId,
        request.Context.OperatorAccountId, secondsLeft);

    return { .RequestId = request.Context.RequestId,
        .Result = CancelShutdownResponse{ .WasScheduled = secondsLeft > 0, .SecondsLeft = secondsLeft } };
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
}
