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

#include "AdminAddonChannel.h"
#include "AdminApi.h"
#include "AdminEventBus.h"
#include "AdminOperationQueue.h"
#include "AdminWebSocket.h"
#include "AsyncCallbackProcessor.h"
#include "DatabaseEnvFwd.h"
#include "HttpService.h"
#include "HttpSslSocket.h"
#include "Optional.h"
#include "QueryCallback.h"
#include "ShopAdmin.h"
#include "Transaction.h"
#include <boost/asio/ssl/context.hpp>
#include <atomic>
#include <functional>
#include <future>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

class Player;
class WorldLocation;

namespace Trinity::Admin
{
struct MutualTlsConfig;

constexpr uint32 TicketPollIntervalMs = 10000;
constexpr uint32 MaxNewTicketsPerPoll = 10;

struct TicketPoll
{
    std::function<QueryCallback(std::string const& sql)> Query;
    uint32 RealmId = 0;
    Optional<uint32> LastTicketId;
    std::function<void()> Failed;
    std::function<void(QueryResult)> Baseline;
    std::function<void(QueryResult)> NewTickets;
};

TC_GAME_API QueryCallback StartTicketPoll(TicketPoll poll);

class AdminHttpSocket final : public Trinity::Net::Http::SslSocket
{
public:
    explicit AdminHttpSocket(Trinity::Net::IoContextTcpSocket&& socket);
    ~AdminHttpSocket();

    bool Update() override;

    Trinity::Net::Http::RequestHandlerResult RequestHandler(Trinity::Net::Http::RequestContext& context) override;

    void QueueQuery(QueryCallback&& query);
    void AwaitResponse(Trinity::Net::Http::RequestContext&& context, std::future<AdminResponse> response);
    bool HasPendingResponses() const { return !_pendingResponses.empty(); }
    void StartEventStream(std::shared_ptr<EventSubscription> subscription, std::string_view key);

protected:
    void OnClose() override;

    Optional<Trinity::Net::SocketReadCallbackResult> ReadUpgradedConnection() override;

    std::shared_ptr<Trinity::Net::Http::SessionState> ObtainSessionState(Trinity::Net::Http::RequestContext&) const override { return nullptr; }

private:
    struct PendingResponse
    {
        Trinity::Net::Http::RequestContext Context;
        std::future<AdminResponse> Response;
    };

    bool ReadEventStream();
    bool SendEvents();
    void QueueBytes(void const* data, std::size_t size);
    void StopEventStream();

    QueryCallbackProcessor _queryProcessor;
    std::vector<PendingResponse> _pendingResponses;
    std::shared_ptr<EventSubscription> _events;
    Optional<WebSocket::IdleTimer> _eventsIdle;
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

    EventBus& GetEvents() { return _events; }

    std::future<AdminResponse> Submit(AdminRequest request, uint8 securityLevel, std::set<uint32> permissions);
    void Publish(EventKind const& event);
    void Detach(Addon::DetachedAction action);

    void PlayerLoggedIn(uint64 characterGuid, std::string_view characterName, uint32 accountId);
    void PlayerLoggedOut(uint64 characterGuid, std::string_view characterName, uint32 accountId);
    void ShutdownScheduled(uint32 secondsLeft, bool restart, std::string_view reason);
    void ShutdownCountdown(uint32 secondsLeft, bool restart);
    void ShutdownCancelled();

    boost::asio::ssl::context& GetSslContext() { return _sslContext; }

private:
    struct PendingOperation
    {
        AdminRequest Request;
        uint8 SecurityLevel = 0;
        PreparedQueryResult Permissions;
        Optional<std::set<uint32>> Granted;
        Optional<std::map<uint32, uint32>> TargetSecurity;
        std::promise<AdminResponse> Response;
    };

    AdminService();

    bool InitializeSsl(MutualTlsConfig const& tls);

    RequestHandlerResult HandleHandshake(std::shared_ptr<AdminHttpSocket> session, HttpRequestContext& context) const;
    RequestHandlerResult HandleExecute(std::shared_ptr<AdminHttpSocket> session, HttpRequestContext& context);
    RequestHandlerResult HandleEvents(std::shared_ptr<AdminHttpSocket> session, HttpRequestContext& context);

    void Enqueue(std::shared_ptr<PendingOperation> operation);
    void AuditDetachedActions();
    void Execute(std::shared_ptr<PendingOperation> operation);
    void LoadTargetSecurity(std::shared_ptr<PendingOperation> operation, std::vector<uint32> accountIds);
    AdminResponse Run(AdminRequest const& request);
    AdminResponse ListConsoleCommands(AdminRequest const& request, uint8 securityLevel, std::set<uint32> const& permissions) const;
    AdminResponse RunConsoleCommand(AdminRequest const& request, uint8 securityLevel, std::set<uint32> const& permissions);
    AdminResponse ReloadTable(AdminRequest const& request, uint8 securityLevel, std::set<uint32> const& permissions);
    void SetAccountPermission(std::shared_ptr<PendingOperation> operation);
    void GiveItem(std::shared_ptr<PendingOperation> operation);
    void SendMail(std::shared_ptr<PendingOperation> operation);
    void Teleport(std::shared_ptr<PendingOperation> operation);
    void TeleportToPlayer(std::shared_ptr<PendingOperation> operation);
    void Summon(std::shared_ptr<PendingOperation> operation);
    void Unstuck(std::shared_ptr<PendingOperation> operation);
    void SetAtLoginFlags(std::shared_ptr<PendingOperation> operation);
    void RenameCharacter(std::shared_ptr<PendingOperation> operation);
    void Kick(std::shared_ptr<PendingOperation> operation);
    void Mute(std::shared_ptr<PendingOperation> operation);
    void Ban(std::shared_ptr<PendingOperation> operation);
    void Announce(std::shared_ptr<PendingOperation> operation);
    void AnnounceOnLauncher(std::shared_ptr<PendingOperation> operation);
    void BanAccount(std::shared_ptr<PendingOperation> operation, uint32 accountId, std::string characterName, std::string author, bool banned);
    void BanCharacter(std::shared_ptr<PendingOperation> operation, uint32 accountId, std::string characterName, std::string author);
    void BanIp(std::shared_ptr<PendingOperation> operation, uint32 accountId, std::string characterName, std::string author, std::string ip);
    BanResponse BanAnswer(BanRequest const& ban, uint32 accountId, std::string characterName, std::string ip, uint32 sessionsKicked) const;
    bool RejectHigherSecurity(PendingOperation& operation, std::string_view field, uint64 characterGuid) const;
    void MoveCharacter(std::shared_ptr<PendingOperation> operation, uint64 characterGuid, WorldLocation const& destination, Player* anchor,
        std::string_view what, std::string_view reason);
    void AnswerAfterCommit(std::shared_ptr<PendingOperation> operation, CharacterDatabaseTransaction transaction, AdminResponse response,
        std::string done, std::string_view reason);
    using AfterCommit = std::function<std::string(AdminResponse& response)>;
    void AnswerAfterCommit(std::shared_ptr<PendingOperation> operation, LoginDatabaseTransaction transaction, AdminResponse response,
        std::string done, std::string_view reason, AfterCommit afterCommit);
    void AnswerAfterCommit(std::shared_ptr<PendingOperation> operation, CharacterDatabaseTransaction transaction, AdminResponse response,
        std::string done, std::string_view reason, AfterCommit afterCommit);
    void AnswerAfterCommit(std::shared_ptr<PendingOperation> operation, TransactionCallback commit, std::string_view database,
        AdminResponse response, std::string done, std::string_view reason, AfterCommit afterCommit, Optional<AdminResponse> unsaved = {});
    AdminResponse ScheduleShutdown(AdminRequest const& request);
    AdminResponse CancelShutdown(AdminRequest const& request);
    AdminResponse ReloadShop(AdminRequest const& request);
    AdminResponse CancelGoldListing(AdminRequest const& request);
    AdminResponse AddonPush(AdminRequest const& request);
    AdminResponse AddonNotes(AdminRequest const& request);
    AdminResponse AddonInspect(AdminRequest const& request);
    AdminResponse AddonTicketAnswer(AdminRequest const& request);
    void PollTickets(uint32 diff);
    void ReadNewTickets(QueryResult result);
    void TicketReadFailed();
    void NotifyNewTicket(Addon::NewTicket const& ticket);
    ServerStatusResponse CollectServerStatus() const;
    ListOnlinePlayersResponse ListOnlinePlayers() const;
    GetCharacterResponse GetCharacter(GetCharacterRequest const& request) const;
    GetItemTooltipsResponse GetItemTooltips(GetItemTooltipsRequest const& request) const;

    template <typename EventFactory>
    void PublishEvent(EventFactory&& makeEvent);

    boost::asio::ssl::context _sslContext;
    std::atomic<bool> _running;
    uint32 _realmId;

    OperationQueue<std::shared_ptr<PendingOperation>> _queue;
    std::mutex _detachedLock;
    std::vector<Addon::DetachedAction> _detached;

    EventBus _events;
    std::string _shutdownReason;

    UpdateDiffWindow _diffs;

    QueryCallbackProcessor _queries;
    AsyncCallbackProcessor<TransactionCallback> _transactions;

    uint32 _ticketPollTimer = TicketPollIntervalMs;
    bool _ticketPolling = false;
    bool _ticketReadFailed = false;
    Optional<uint32> _lastTicketId;
};

TC_GAME_API AdminResponse CancelGoldListingAnswer(std::string requestId, Trinity::Shop::CancelGoldListingResult const& result);
}

#define sAdminService Trinity::Admin::AdminService::Instance()

#endif
