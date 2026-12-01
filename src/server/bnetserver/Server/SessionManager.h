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

#ifndef TRINITYCORE_SESSION_MANAGER_H
#define TRINITYCORE_SESSION_MANAGER_H

#include "SocketMgr.h"
#include "Session.h"
#include <atomic>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace Battlenet
{
    class SessionNetworkThread final : public Trinity::Net::NetworkThread<Session, SessionNetworkThread>
    {
    };

    class SessionManager;

    struct SessionManagerTraits
    {
        using Self = SessionManager;
        using SocketType = Session;
        using ThreadType = SessionNetworkThread;
    };

    struct LiveSession
    {
        uint32 SessionId = 0;
        boost::asio::ip::address Address;
        bool Authenticated = false;
        uint32 AccountId = 0;
        std::string AccountLogin;
        time_t ConnectedAt = 0;
    };

    class SessionManager final : public Trinity::Net::SocketMgr<SessionManagerTraits>
    {
    public:
        static SessionManager& Instance();

        std::atomic<uint32> SessionIdGenerator = 0;

        void RegisterSession(std::shared_ptr<Session> const& session);
        void SetSessionAuthenticated(uint32 sessionId, uint32 accountId, std::string const& login);
        void UnregisterSession(uint32 sessionId);

        std::vector<LiveSession> GetLiveSessions() const;
        uint32 CloseAccountSessions(uint32 accountId);

    private:
        struct RegisteredSession
        {
            LiveSession Info;
            std::weak_ptr<Session> Owner;
        };

        mutable std::mutex _liveSessionsLock;
        std::unordered_map<uint32, RegisteredSession> _liveSessions;
    };
}

#define sSessionMgr Battlenet::SessionManager::Instance()

#endif // TRINITYCORE_SESSION_MANAGER_H
