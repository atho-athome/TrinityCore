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

#include "SessionManager.h"
#include <algorithm>

Battlenet::SessionManager& Battlenet::SessionManager::Instance()
{
    static SessionManager instance;
    return instance;
}

void Battlenet::SessionManager::RegisterSession(std::shared_ptr<Session> const& session)
{
    LiveSession info{ .SessionId = session->GetSessionId(), .Address = session->GetRemoteIpAddress(),
        .ConnectedAt = SystemTimePoint::clock::to_time_t(session->GetCreationTime()) };

    std::scoped_lock lock(_liveSessionsLock);
    _liveSessions[info.SessionId] = { .Info = std::move(info), .Owner = session };
}

void Battlenet::SessionManager::SetSessionAuthenticated(uint32 sessionId, uint32 accountId, std::string const& login)
{
    std::scoped_lock lock(_liveSessionsLock);
    auto itr = _liveSessions.find(sessionId);
    if (itr == _liveSessions.end())
        return;

    itr->second.Info.Authenticated = true;
    itr->second.Info.AccountId = accountId;
    itr->second.Info.AccountLogin = login;
}

void Battlenet::SessionManager::UnregisterSession(uint32 sessionId)
{
    std::scoped_lock lock(_liveSessionsLock);
    _liveSessions.erase(sessionId);
}

std::vector<Battlenet::LiveSession> Battlenet::SessionManager::GetLiveSessions() const
{
    std::scoped_lock lock(_liveSessionsLock);
    std::vector<LiveSession> sessions;
    sessions.reserve(_liveSessions.size());
    for (auto const& [sessionId, registered] : _liveSessions)
        sessions.push_back(registered.Info);

    std::ranges::sort(sessions, {}, &LiveSession::SessionId);
    return sessions;
}

uint32 Battlenet::SessionManager::CloseAccountSessions(uint32 accountId)
{
    std::vector<std::shared_ptr<Session>> sessions;
    {
        std::scoped_lock lock(_liveSessionsLock);
        for (auto const& [sessionId, registered] : _liveSessions)
            if (registered.Info.Authenticated && registered.Info.AccountId == accountId)
                if (std::shared_ptr<Session> session = registered.Owner.lock())
                    sessions.push_back(std::move(session));
    }

    for (std::shared_ptr<Session> const& session : sessions)
        session->RequestClose();

    return uint32(sessions.size());
}
