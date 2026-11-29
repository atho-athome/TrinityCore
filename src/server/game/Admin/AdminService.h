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

#ifndef TRINITYCORE_ADMIN_SERVICE_H
#define TRINITYCORE_ADMIN_SERVICE_H

#include "AdminApi.h"
#include "AdminOperationQueue.h"
#include "AsyncCallbackProcessor.h"
#include "DatabaseEnvFwd.h"
#include "HttpService.h"
#include "HttpSslSocket.h"
#include "QueryCallback.h"
#include <boost/asio/ssl/context.hpp>
#include <atomic>
#include <future>
#include <memory>
#include <vector>

namespace Trinity::Admin
{
class AdminHttpSocket final : public Trinity::Net::Http::SslSocket
{
public:
    explicit AdminHttpSocket(Trinity::Net::IoContextTcpSocket&& socket);

    bool Update() override;

    Trinity::Net::Http::RequestHandlerResult RequestHandler(Trinity::Net::Http::RequestContext& context) override;

    void QueueQuery(QueryCallback&& query);
    void AwaitResponse(Trinity::Net::Http::RequestContext&& context, std::future<AdminResponse> response);

protected:
    std::shared_ptr<Trinity::Net::Http::SessionState> ObtainSessionState(Trinity::Net::Http::RequestContext&) const override { return nullptr; }

private:
    struct PendingResponse
    {
        Trinity::Net::Http::RequestContext Context;
        std::future<AdminResponse> Response;
    };

    QueryCallbackProcessor _queryProcessor;
    std::vector<PendingResponse> _pendingResponses;
};

class TC_GAME_API AdminService final : public Trinity::Net::Http::HttpService<AdminHttpSocket>
{
public:
    using RequestHandlerResult = Trinity::Net::Http::RequestHandlerResult;
    using HttpRequestContext = Trinity::Net::Http::RequestContext;

    static AdminService& Instance();

    bool Start(Trinity::Asio::IoContext& ioContext);
    void Stop();
    bool IsRunning() const { return _running; }

    void Update(uint32 diff);

    boost::asio::ssl::context& GetSslContext() { return _sslContext; }

private:
    struct PendingOperation
    {
        AdminRequest Request;
        uint8 SecurityLevel = 0;
        PreparedQueryResult Permissions;
        std::promise<AdminResponse> Response;
    };

    AdminService();

    bool InitializeSsl(std::string const& allowedClient);

    RequestHandlerResult HandleHandshake(std::shared_ptr<AdminHttpSocket> session, HttpRequestContext& context) const;
    RequestHandlerResult HandleExecute(std::shared_ptr<AdminHttpSocket> session, HttpRequestContext& context);

    void Enqueue(std::shared_ptr<PendingOperation> operation);
    AdminResponse Execute(PendingOperation& operation) const;
    ServerStatusResponse CollectServerStatus() const;

    boost::asio::ssl::context _sslContext;
    std::atomic<bool> _running;
    uint32 _realmId;

    OperationQueue<std::shared_ptr<PendingOperation>> _queue;

    UpdateDiffWindow _diffs;
};
}

#define sAdminService Trinity::Admin::AdminService::Instance()

#endif
