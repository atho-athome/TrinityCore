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


#include "BnetAdminService.h"
#include "AdminRbac.h"
#include "AdminTls.h"
#include "Config.h"
#include "DatabaseEnv.h"
#include "GitRevision.h"
#include "Log.h"
#include "RealmList.h"
#include "SessionManager.h"
#include "StringFormat.h"
#include <boost/beast/http/field.hpp>

namespace Trinity::Admin::Bnet
{
struct PendingRequest
{
    std::shared_ptr<AdminHttpSocket> Session;
    Trinity::Net::Http::RequestContext Context;
    Bnet::Request Request;
    std::set<uint32> Permissions;
};

namespace
{
void WriteJson(Trinity::Net::Http::RequestContext& context, uint32 status, std::string body)
{
    context.response.result(status);
    context.response.set(boost::beast::http::field::content_type, "application/json");
    context.response.body() = std::move(body);
}

uint32 ConfigCount(char const* name, int32 defaultValue)
{
    return uint32(std::max(sConfigMgr->GetIntDefault(name, defaultValue), 0));
}

std::string Describe(Response const& response)
{
    if (Rejection const* rejection = std::get_if<Rejection>(&response.Result))
        return Trinity::StringFormat("rejected ({}): {}", RejectionCodeName(rejection->Code), rejection->Message);

    return "ok";
}

std::string Describe(Request const& request, UpdateRealmlistEntryResponse const& update)
{
    UpdateRealmlistEntryRequest const& change = request.Update;
    if (update.Result == RealmlistUpdateResult::RealmNotFound)
        return Trinity::StringFormat("realm {} not found, reason: {}", change.RealmId, change.Reason);

    if (update.Result == RealmlistUpdateResult::NameTaken)
        return Trinity::StringFormat("realm {} not renamed, \"{}\" is taken, reason: {}", change.RealmId, change.Settings.Name, change.Reason);

    if (update.Result == RealmlistUpdateResult::UnknownBuild)
        return Trinity::StringFormat("realm {} not changed, build {} is unknown, reason: {}", change.RealmId, change.Settings.Build, change.Reason);

    if (update.Result == RealmlistUpdateResult::WriteFailed)
        return Trinity::StringFormat("realm {} not changed, the database did not write the realmlist row, reason: {}", change.RealmId, change.Reason);

    RealmlistSettings const& settings = change.Settings;
    return Trinity::StringFormat("realm {} \"{}\" set to name \"{}\", address {}, local address {}, port {}, type {}, flags {}, timezone {}, "
        "allowed security level {}, build {}, {}listed, reason: {}", change.RealmId, update.Before.Name, settings.Name, settings.Address,
        settings.LocalAddress, settings.Port, settings.Type, settings.Flags, settings.Timezone, settings.AllowedSecurityLevel, settings.Build,
        update.After.Listed ? "" : "not ", change.Reason);
}

std::string Describe(Request const& request, Response const& response)
{
    if (UpdateRealmlistEntryResponse const* update = std::get_if<UpdateRealmlistEntryResponse>(&response.Result))
        return Describe(request, *update);

    TerminateLauncherSessionResponse const* terminated = std::get_if<TerminateLauncherSessionResponse>(&response.Result);
    if (!terminated)
        return Describe(response);

    if (!terminated->Terminated)
        return Trinity::StringFormat("launcher session {} not found, reason: {}", request.Terminate.SessionId, request.Terminate.Reason);

    return Trinity::StringFormat("launcher session {} of battlenet account {} terminated, {} connections closed, reason: {}",
        request.Terminate.SessionId, terminated->BattlenetAccountId, terminated->ClosedConnections, request.Terminate.Reason);
}

std::vector<Connection> CollectConnections()
{
    std::vector<Connection> connections;
    for (Battlenet::LiveSession const& session : sSessionMgr.GetLiveSessions())
    {
        connections.push_back({
            .SessionId = session.SessionId,
            .Ip = session.Address.to_string(),
            .ViaGateway = IsGatewayTunnelAddress(session.Address),
            .Authenticated = session.Authenticated,
            .BattlenetAccountId = session.AccountId,
            .BattlenetAccount = session.AccountLogin,
            .ConnectedAtUnix = int64(session.ConnectedAt)
        });
    }

    return connections;
}

RateLimits CollectRateLimits()
{
    return {
        .ConnectionsPerIp = ConfigCount("Network.ConnectionsPerIp", 16),
        .RequestsPerSecond = ConfigCount("Network.RequestsPerSecond", 10),
        .IpsAtConnectionLimit = Battlenet::Session::CountAddressesAtConnectionLimit(),
        .WrongPasswordMaxCount = ConfigCount("WrongPass.MaxCount", 0),
        .WrongPasswordBan = WrongPasswordBanFromConfig(sConfigMgr->GetIntDefault("WrongPass.BanType", 2)),
        .WrongPasswordBanSeconds = ConfigCount("WrongPass.BanTime", 600),
        .RegistrationsPerIpPerHour = sConfigMgr->GetBoolDefault("LoginREST.Registration.Enable", false)
            ? ConfigCount("LoginREST.Registration.PerIpPerHour", 3) : 0
    };
}

RealmlistStateResponse CollectRealmlist()
{
    return DescribeRealmlist(sRealmList->GetRealms(), sRealmList->GetLastUpdateTime(), sRealmList->GetUpdateInterval());
}

std::string AccountName(Field const& field)
{
    return field.IsNull() ? std::string() : field.GetString();
}

std::string RealmlistRowsQuery(std::string_view where)
{
    return Trinity::StringFormat("SELECT id, name, address, localAddress, port, icon, flag, timezone, allowedSecurityLevel, population, gamebuild "
        "FROM realmlist {} ORDER BY id", where);
}

std::vector<RealmlistEntry> ReadRealmlistRows(QueryResult const& rows)
{
    std::vector<RealmlistEntry> entries;
    if (!rows)
        return entries;

    do
    {
        Field* fields = rows->Fetch();
        entries.push_back({
            .RealmId = fields[0].GetUInt32(),
            .Name = fields[1].GetString(),
            .Address = fields[2].GetString(),
            .Port = fields[4].GetUInt16(),
            .Build = fields[10].GetUInt32(),
            .Flags = fields[6].GetUInt8(),
            .Type = fields[5].GetUInt8(),
            .Timezone = fields[7].GetUInt8(),
            .Population = fields[9].GetFloat(),
            .LocalAddress = fields[3].GetString(),
            .AllowedSecurityLevel = fields[8].GetUInt8()
        });
    } while (rows->NextRow());

    return entries;
}

RealmlistStateResponse DescribeRealmlistRows(QueryResult const& rows)
{
    return DescribeRealmlistRows(ReadRealmlistRows(rows), sRealmList->GetRealms(), sRealmList->GetLastUpdateTime(), sRealmList->GetUpdateInterval(),
        RealmList::GetAlsoAcceptedBuilds());
}
}

AdminHttpSocket::AdminHttpSocket(Trinity::Net::IoContextTcpSocket&& socket) : SslSocket(std::move(socket), sBnetAdminService.GetSslContext())
{
    underlying_stream().set_verify_mode(boost::asio::ssl::verify_peer | boost::asio::ssl::verify_fail_if_no_peer_cert);
}

bool AdminHttpSocket::Update()
{
    if (!SslSocket::Update())
        return false;

    _queryProcessor.ProcessReadyCallbacks();
    _transactionProcessor.ProcessReadyCallbacks();

    std::vector<std::function<void()>> ready;
    std::erase_if(_waiting, [&ready](std::pair<std::future<void>, std::function<void()>>& waiting)
    {
        if (waiting.first.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
            return false;

        ready.push_back(std::move(waiting.second));
        return true;
    });

    for (std::function<void()> const& done : ready)
        done();

    return true;
}

void AdminHttpSocket::WhenReady(std::future<void> ready, std::function<void()> done)
{
    _waiting.emplace_back(std::move(ready), std::move(done));
}

Trinity::Net::Http::RequestHandlerResult AdminHttpSocket::RequestHandler(Trinity::Net::Http::RequestContext& context)
{
    return sBnetAdminService.HandleRequest(std::static_pointer_cast<AdminHttpSocket>(this->shared_from_this()), context);
}

void AdminHttpSocket::RunQueries(std::vector<std::string> queries, std::function<void(std::vector<QueryResult>)> done)
{
    std::shared_ptr<std::vector<std::string>> sql = std::make_shared<std::vector<std::string>>(std::move(queries));
    std::shared_ptr<std::vector<QueryResult>> results = std::make_shared<std::vector<QueryResult>>();

    QueryCallback callback = LoginDatabase.AsyncQuery(sql->front().c_str());
    for (std::size_t i = 0; i < sql->size(); ++i)
    {
        callback.WithChainingCallback([sql, results, done](QueryCallback& next, QueryResult result)
        {
            results->push_back(std::move(result));
            if (results->size() < sql->size())
                next.SetNextQuery(LoginDatabase.AsyncQuery((*sql)[results->size()].c_str()));
            else
                done(std::move(*results));
        });
    }

    _queryProcessor.AddCallback(std::move(callback));
}

void AdminHttpSocket::RunQuery(LoginDatabasePreparedStatement* statement, std::function<void(PreparedQueryResult)> done)
{
    _queryProcessor.AddCallback(LoginDatabase.AsyncQuery(statement).WithPreparedCallback(std::move(done)));
}

void AdminHttpSocket::Commit(LoginDatabaseTransaction transaction, std::function<void(bool)> done)
{
    _transactionProcessor.AddCallback(LoginDatabase.AsyncCommitTransaction(std::move(transaction))).AfterComplete(std::move(done));
}

AdminService::AdminService() : HttpService("admin"), _sslContext(boost::asio::ssl::context::tls_server), _running(false), _serverStartTime(0)
{
}

AdminService& AdminService::Instance()
{
    static AdminService instance;
    return instance;
}

bool AdminService::Start(Trinity::Asio::IoContext& ioContext, time_t serverStartTime)
{
    std::string bindIp = sConfigMgr->GetStringDefault("Admin.BindIP", "127.0.0.1");
    int32 port = sConfigMgr->GetIntDefault("Admin.Port", 8096);
    if (port <= 0 || port > 0xFFFF)
    {
        TC_LOG_ERROR("server.admin", "Admin.Port {} is not a valid port, admin service not started", port);
        return false;
    }

    MutualTlsConfig tls = ReadMutualTlsConfig();
    if (Optional<std::string> error = ConfigureMutualTls(_sslContext, tls))
    {
        TC_LOG_ERROR("server.admin", "{}, admin service not started", *error);
        return false;
    }

    _serverStartTime = serverStartTime;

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
}

AdminService::RequestHandlerResult AdminService::HandleHandshake(std::shared_ptr<AdminHttpSocket>, HttpRequestContext& context) const
{
    WriteJson(context, 200, ToJson(HandshakeResponse{ .ServerVersion = CurrentApiVersion, .ServerBuild = GitRevision::GetFullVersion() }));
    return RequestHandlerResult::Handled;
}

AdminService::RequestHandlerResult AdminService::HandleExecute(std::shared_ptr<AdminHttpSocket> session, HttpRequestContext& context) const
{
    std::variant<Request, Response> parsed = ParseRequest(context.request.body());
    if (Response const* rejected = std::get_if<Response>(&parsed))
    {
        TC_LOG_INFO("server.admin", "Request {}: {}", rejected->RequestId.empty() ? "-" : rejected->RequestId, Describe(*rejected));
        WriteJson(context, HttpStatusFor(*rejected), ToJson(*rejected));
        return RequestHandlerResult::Handled;
    }

    std::shared_ptr<PendingRequest> pending = std::make_shared<PendingRequest>();
    pending->Session = session;
    pending->Context = std::move(context);
    pending->Request = std::get<Request>(std::move(parsed));

    uint32 operatorAccountId = pending->Request.Context.OperatorAccountId;
    session->RunQueries({
        Trinity::StringFormat("SELECT permissionId, granted FROM rbac_account_permissions WHERE accountId = {} AND realmId = -1 ORDER BY permissionId",
            operatorAccountId),
        "SELECT p.id AS permission_id, l.linkedId AS linked_id FROM rbac_permissions p LEFT JOIN rbac_linked_permissions l ON l.id = p.id",
        Trinity::StringFormat("SELECT permissionId FROM rbac_default_permissions WHERE realmId = -1 AND secId = "
            "COALESCE((SELECT SecurityLevel FROM account_access WHERE AccountID = {} AND RealmID = -1), 0)", operatorAccountId)
    }, [this, pending](std::vector<QueryResult> results)
    {
        std::vector<RbacGrant> grants;
        if (QueryResult const& rows = results[0])
        {
            do
                grants.push_back({ .PermissionId = (*rows)[0].GetUInt32(), .Granted = (*rows)[1].GetUInt8() != 0 });
            while (rows->NextRow());
        }

        RbacPermissions catalog;
        if (QueryResult const& rows = results[1])
        {
            do
            {
                std::vector<uint32>& linked = catalog[(*rows)[0].GetUInt32()];
                if (!(*rows)[1].IsNull())
                    linked.push_back((*rows)[1].GetUInt32());
            } while (rows->NextRow());
        }

        std::vector<uint32> defaults;
        if (QueryResult const& rows = results[2])
        {
            do
                defaults.push_back((*rows)[0].GetUInt32());
            while (rows->NextRow());
        }

        pending->Permissions = ExpandPermissions(catalog, grants, defaults);
        Execute(pending);
    });

    return RequestHandlerResult::Async;
}

void AdminService::Execute(std::shared_ptr<PendingRequest> pending) const
{
    Request const& request = pending->Request;
    if (Optional<Rejection> denied = CheckPermission(request.Op, pending->Permissions))
    {
        Respond(*pending, { .RequestId = request.Context.RequestId, .Result = std::move(*denied) });
        return;
    }

    switch (request.Op)
    {
        case Operation::Status:
            Status(std::move(pending));
            return;
        case Operation::ListConnections:
            Respond(*pending, { .RequestId = request.Context.RequestId, .Result = ListConnectionsResponse{ .Connections = CollectConnections() } });
            return;
        case Operation::ListLauncherSessions:
            ListLauncherSessions(std::move(pending));
            return;
        case Operation::TerminateLauncherSession:
            TerminateLauncherSession(std::move(pending));
            return;
        case Operation::ListLoginLocks:
            ListLoginLocks(std::move(pending));
            return;
        case Operation::RealmlistState:
            RealmlistState(std::move(pending));
            return;
        case Operation::UpdateRealmlistEntry:
            UpdateRealmlistEntry(std::move(pending));
            return;
    }

    Respond(*pending, Reject(request.Context.RequestId, RejectionCode::UnknownOperation, "operation not implemented"));
}

void AdminService::Status(std::shared_ptr<PendingRequest> pending) const
{
    pending->Session->RunQueries({ "SELECT COUNT(*) AS sessions FROM battlenet_launcher_tokens WHERE expires > UNIX_TIMESTAMP()" },
        [this, pending](std::vector<QueryResult> results)
    {
        StatusResponse status;
        time_t now = time(nullptr);
        status.UptimeSeconds = now > _serverStartTime ? uint32(now - _serverStartTime) : 0;
        status.ServerVersion = GitRevision::GetFullVersion();
        status.Revision = GitRevision::GetHash();
        CountConnections(status, CollectConnections());
        status.LauncherSessions = results[0] ? uint32((*results[0])[0].GetUInt64()) : 0;
        status.Limits = CollectRateLimits();
        CountRealms(status, CollectRealmlist());
        Respond(*pending, { .RequestId = pending->Request.Context.RequestId, .Result = std::move(status) });
    });
}

void AdminService::ListLauncherSessions(std::shared_ptr<PendingRequest> pending) const
{
    pending->Session->RunQueries({ "SELECT t.id AS token_id, t.account_id AS account_id, a.email AS email, t.created AS created, "
        "t.last_used AS last_used, t.expires AS expires, t.ip AS ip FROM battlenet_launcher_tokens t "
        "LEFT JOIN battlenet_accounts a ON a.id = t.account_id WHERE t.expires > UNIX_TIMESTAMP() ORDER BY t.id" },
        [this, pending](std::vector<QueryResult> results)
    {
        ListLauncherSessionsResponse sessions;
        if (QueryResult const& rows = results[0])
        {
            do
            {
                Field* fields = rows->Fetch();
                sessions.Sessions.push_back({
                    .SessionId = fields[0].GetUInt32(),
                    .BattlenetAccountId = fields[1].GetUInt32(),
                    .BattlenetAccount = AccountName(fields[2]),
                    .CreatedAtUnix = fields[3].GetUInt32(),
                    .LastUsedAtUnix = fields[4].GetUInt32(),
                    .ExpiresAtUnix = fields[5].GetUInt32(),
                    .Ip = fields[6].GetString()
                });
            } while (rows->NextRow());
        }

        Respond(*pending, { .RequestId = pending->Request.Context.RequestId, .Result = std::move(sessions) });
    });
}

void AdminService::TerminateLauncherSession(std::shared_ptr<PendingRequest> pending) const
{
    pending->Session->RunQueries({ Trinity::StringFormat("SELECT account_id FROM battlenet_launcher_tokens WHERE id = {} AND expires > UNIX_TIMESTAMP()",
        pending->Request.Terminate.SessionId) },
        [this, pending](std::vector<QueryResult> results)
    {
        Request const& request = pending->Request;
        TerminateLauncherSessionResponse terminated;
        if (QueryResult const& rows = results[0])
        {
            terminated.Terminated = true;
            terminated.BattlenetAccountId = (*rows)[0].GetUInt32();

            LoginDatabase.DirectPExecute("DELETE FROM battlenet_launcher_tokens WHERE id = {}", request.Terminate.SessionId);
            LoginDatabase.DirectPExecute("UPDATE battlenet_accounts SET LoginTicket = NULL, LoginTicketExpiry = 0 WHERE id = {}", terminated.BattlenetAccountId);
            terminated.ClosedConnections = sSessionMgr.CloseAccountSessions(terminated.BattlenetAccountId);
        }

        Respond(*pending, { .RequestId = request.Context.RequestId, .Result = terminated });
    });
}

void AdminService::ListLoginLocks(std::shared_ptr<PendingRequest> pending) const
{
    pending->Session->RunQueries({
        "SELECT id, email, failed_logins FROM battlenet_accounts WHERE failed_logins > 0 ORDER BY failed_logins DESC, id",
        "SELECT b.id AS account_id, a.email AS email, b.bandate AS bandate, b.unbandate AS unbandate, b.bannedby AS bannedby, b.banreason AS banreason "
            "FROM battlenet_account_bans b LEFT JOIN battlenet_accounts a ON a.id = b.id "
            "WHERE b.bandate = b.unbandate OR b.unbandate > UNIX_TIMESTAMP() ORDER BY b.bandate DESC, b.id",
        "SELECT ip, bandate, unbandate, bannedby, banreason FROM ip_banned WHERE bandate = unbandate OR unbandate > UNIX_TIMESTAMP() ORDER BY bandate DESC, ip",
        "SELECT id, email, locked, last_ip, lock_country FROM battlenet_accounts WHERE locked <> 0 OR lock_country <> '00' ORDER BY id"
    }, [this, pending](std::vector<QueryResult> results)
    {
        ListLoginLocksResponse locks;
        if (QueryResult const& rows = results[0])
        {
            do
            {
                Field* fields = rows->Fetch();
                locks.FailedLogins.push_back({ .BattlenetAccountId = fields[0].GetUInt32(), .BattlenetAccount = fields[1].GetString(),
                    .Count = fields[2].GetUInt32() });
            } while (rows->NextRow());
        }

        if (QueryResult const& rows = results[1])
        {
            do
            {
                Field* fields = rows->Fetch();
                std::string reason = fields[5].GetString();
                locks.AccountBans.push_back({ .BattlenetAccountId = fields[0].GetUInt32(), .BattlenetAccount = AccountName(fields[1]),
                    .BannedAtUnix = fields[2].GetUInt32(), .UnbanAtUnix = UnbanAtUnixOf(fields[2].GetUInt32(), fields[3].GetUInt32()), .BannedBy = fields[4].GetString(),
                    .Reason = reason, .Automatic = IsAutomaticBanReason(reason) });
            } while (rows->NextRow());
        }

        if (QueryResult const& rows = results[2])
        {
            do
            {
                Field* fields = rows->Fetch();
                std::string reason = fields[4].GetString();
                locks.IpBans.push_back({ .Ip = fields[0].GetString(), .BannedAtUnix = fields[1].GetUInt32(), .UnbanAtUnix = UnbanAtUnixOf(fields[1].GetUInt32(), fields[2].GetUInt32()),
                    .BannedBy = fields[3].GetString(), .Reason = reason, .Automatic = IsAutomaticBanReason(reason) });
            } while (rows->NextRow());
        }

        if (QueryResult const& rows = results[3])
        {
            do
            {
                Field* fields = rows->Fetch();
                std::string country = fields[4].GetString();
                locks.AccountLocks.push_back({ .BattlenetAccountId = fields[0].GetUInt32(), .BattlenetAccount = fields[1].GetString(),
                    .LockedToIp = fields[2].GetUInt8() != 0, .LastIp = fields[3].GetString(), .LockCountry = country == "00" ? std::string() : country });
            } while (rows->NextRow());
        }

        Respond(*pending, { .RequestId = pending->Request.Context.RequestId, .Result = std::move(locks) });
    });
}

void AdminService::RealmlistState(std::shared_ptr<PendingRequest> pending) const
{
    pending->Session->RunQueries({ RealmlistRowsQuery("") }, [this, pending](std::vector<QueryResult> results)
    {
        Respond(*pending, { .RequestId = pending->Request.Context.RequestId, .Result = DescribeRealmlistRows(results[0]) });
    });
}

void AdminService::UpdateRealmlistEntry(std::shared_ptr<PendingRequest> pending) const
{
    UpdateRealmlistEntryRequest const& update = pending->Request.Update;
    if (!ClientBuild::GetBuildInfo(update.Settings.Build))
    {
        Respond(*pending, { .RequestId = pending->Request.Context.RequestId,
            .Result = UpdateRealmlistEntryResponse{ .Result = RealmlistUpdateResult::UnknownBuild } });
        return;
    }

    std::string const realmRow = RealmlistRowsQuery(Trinity::StringFormat("WHERE id = {}", update.RealmId));
    pending->Session->RunQueries({ realmRow }, [this, pending, realmRow](std::vector<QueryResult> results)
    {
        Request const& request = pending->Request;
        RealmlistStateResponse before = DescribeRealmlistRows(results[0]);
        if (before.Realms.empty())
        {
            Respond(*pending, { .RequestId = request.Context.RequestId,
                .Result = UpdateRealmlistEntryResponse{ .Result = RealmlistUpdateResult::RealmNotFound } });
            return;
        }

        RealmlistEntry previous = std::move(before.Realms.front());
        RealmlistSettings const& settings = request.Update.Settings;
        LoginDatabasePreparedStatement* nameTaken = LoginDatabase.GetPreparedStatement(LOGIN_SEL_REALMLIST_NAME_TAKEN);
        nameTaken->setString(0, settings.Name);
        nameTaken->setUInt32(1, request.Update.RealmId);
        pending->Session->RunQuery(nameTaken, [this, pending, realmRow, previous](PreparedQueryResult taken)
        {
            Request const& request = pending->Request;
            if (taken)
            {
                Respond(*pending, { .RequestId = request.Context.RequestId,
                    .Result = UpdateRealmlistEntryResponse{ .Result = RealmlistUpdateResult::NameTaken, .Before = previous } });
                return;
            }

            RealmlistSettings const& settings = request.Update.Settings;
            LoginDatabasePreparedStatement* stmt = LoginDatabase.GetPreparedStatement(LOGIN_UPD_REALMLIST_ENTRY);
            stmt->setString(0, settings.Name);
            stmt->setString(1, settings.Address);
            stmt->setString(2, settings.LocalAddress);
            stmt->setUInt16(3, uint16(settings.Port));
            stmt->setUInt8(4, uint8(settings.Type));
            stmt->setUInt8(5, uint8(settings.Flags));
            stmt->setUInt8(6, uint8(settings.Timezone));
            stmt->setUInt8(7, uint8(settings.AllowedSecurityLevel));
            stmt->setUInt32(8, settings.Build);
            stmt->setUInt32(9, request.Update.RealmId);

            LoginDatabaseTransaction trans = LoginDatabase.BeginTransaction();
            trans->Append(stmt);
            pending->Session->Commit(trans, [this, pending, realmRow, previous](bool written)
            {
                if (!written)
                {
                    Respond(*pending, { .RequestId = pending->Request.Context.RequestId, .Result = RealmlistUpdateOutcome(false, previous, {}) });
                    return;
                }

                pending->Session->WhenReady(sRealmList->UpdateRealmsNow(), [this, pending, realmRow, previous]
                {
                    pending->Session->RunQueries({ realmRow }, [this, pending, previous](std::vector<QueryResult> results)
                    {
                        Respond(*pending, { .RequestId = pending->Request.Context.RequestId,
                            .Result = RealmlistUpdateOutcome(true, previous, DescribeRealmlistRows(results[0]).Realms) });
                    });
                });
            });
        });
    });
}

void AdminService::Respond(PendingRequest& pending, Response response) const
{
    if (!MayViewIpAddresses(pending.Permissions))
        HideIpAddresses(response);

    TC_LOG_INFO("server.admin", "Request {}: operator account {} {}: {}", pending.Request.Context.RequestId, pending.Request.Context.OperatorAccountId,
        OperationName(pending.Request.Op), Describe(pending.Request, response));

    WriteJson(pending.Context, HttpStatusFor(response), ToJson(response));
    pending.Session->SendResponse(pending.Context);
    pending.Session.reset();
}
}
