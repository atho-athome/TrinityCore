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


#ifndef TRINITYCORE_BNET_ADMIN_SERVICE_H
#define TRINITYCORE_BNET_ADMIN_SERVICE_H

#include "AsyncCallbackProcessor.h"
#include "BnetAdminApi.h"
#include "DatabaseEnvFwd.h"
#include "HttpService.h"
#include "HttpSslSocket.h"
#include "QueryCallback.h"
#include "Transaction.h"
#include <boost/asio/ssl/context.hpp>
#include <ctime>
#include <functional>
#include <future>
#include <memory>
#include <string>
#include <vector>

namespace Trinity::Admin::Bnet
{
class AdminHttpSocket final : public Trinity::Net::Http::SslSocket
{
public:
    explicit AdminHttpSocket(Trinity::Net::IoContextTcpSocket&& socket);

    bool Update() override;

    Trinity::Net::Http::RequestHandlerResult RequestHandler(Trinity::Net::Http::RequestContext& context) override;

    void RunQueries(std::vector<std::string> queries, std::function<void(std::vector<QueryResult>)> done);
    void RunQuery(LoginDatabasePreparedStatement* statement, std::function<void(PreparedQueryResult)> done);
    void Commit(LoginDatabaseTransaction transaction, std::function<void(bool)> done);
    void WhenReady(std::future<void> ready, std::function<void()> done);

protected:
    std::shared_ptr<Trinity::Net::Http::SessionState> ObtainSessionState(Trinity::Net::Http::RequestContext&) const override { return nullptr; }

private:
    QueryCallbackProcessor _queryProcessor;
    AsyncCallbackProcessor<TransactionCallback> _transactionProcessor;
    std::vector<std::pair<std::future<void>, std::function<void()>>> _waiting;
};

struct PendingRequest;

class AdminService final : public Trinity::Net::Http::HttpService<AdminHttpSocket>
{
public:
    using RequestHandlerResult = Trinity::Net::Http::RequestHandlerResult;
    using HttpRequestContext = Trinity::Net::Http::RequestContext;

    static AdminService& Instance();

    bool Start(Trinity::Asio::IoContext& ioContext, time_t serverStartTime);
    void Stop();

    boost::asio::ssl::context& GetSslContext() { return _sslContext; }

private:
    AdminService();

    RequestHandlerResult HandleHandshake(std::shared_ptr<AdminHttpSocket> session, HttpRequestContext& context) const;
    RequestHandlerResult HandleExecute(std::shared_ptr<AdminHttpSocket> session, HttpRequestContext& context) const;

    void Execute(std::shared_ptr<PendingRequest> pending) const;
    void Status(std::shared_ptr<PendingRequest> pending) const;
    void ListLauncherSessions(std::shared_ptr<PendingRequest> pending) const;
    void TerminateLauncherSession(std::shared_ptr<PendingRequest> pending) const;
    void ListLoginLocks(std::shared_ptr<PendingRequest> pending) const;
    void RealmlistState(std::shared_ptr<PendingRequest> pending) const;
    void UpdateRealmlistEntry(std::shared_ptr<PendingRequest> pending) const;
    void Respond(PendingRequest& pending, Response response) const;

    boost::asio::ssl::context _sslContext;
    bool _running;
    time_t _serverStartTime;
};
}

#define sBnetAdminService Trinity::Admin::Bnet::AdminService::Instance()

#endif
