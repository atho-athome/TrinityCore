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

AdminResponse Stopping(std::string requestId)
{
    return Reject(std::move(requestId), RejectionCode::Unavailable, "the worldserver is stopping");
}
}

AdminHttpSocket::AdminHttpSocket(Trinity::Net::IoContextTcpSocket&& socket) : SslSocket(std::move(socket), sAdminService.GetSslContext())
{
    underlying_stream().set_verify_mode(boost::asio::ssl::verify_peer | boost::asio::ssl::verify_fail_if_no_peer_cert);
}

bool AdminHttpSocket::Update()
{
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

AdminResponse AdminService::Execute(PendingOperation& operation) const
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
    }

    return Reject(request.Context.RequestId, RejectionCode::UnknownOperation, "operation not implemented");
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
