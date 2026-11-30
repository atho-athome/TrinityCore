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

#ifndef TRINITYCORE_ADMIN_EVENT_BUS_H
#define TRINITYCORE_ADMIN_EVENT_BUS_H

#include <algorithm>
#include <atomic>
#include <chrono>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace Trinity::Admin
{
namespace EventStreamLimits
{
constexpr std::size_t MaxStreams = 8;
constexpr std::size_t MaxBacklog = 1024;
constexpr std::size_t MaxWriteQueue = 64;
constexpr std::chrono::seconds ReadIdle = std::chrono::seconds(60);
}

class EventSubscription
{
public:
    explicit EventSubscription(std::size_t backlogLimit) : _backlogLimit(backlogLimit) { }

    std::vector<std::string> Take()
    {
        std::lock_guard lock(_lock);
        return std::exchange(_events, {});
    }

    bool IsOverflowed() const
    {
        std::lock_guard lock(_lock);
        return _overflowed;
    }

private:
    friend class EventBus;

    bool Push(std::string const& event)
    {
        std::lock_guard lock(_lock);
        if (_events.size() >= _backlogLimit)
        {
            _overflowed = true;
            _events = {};
            return false;
        }

        _events.push_back(event);
        return true;
    }

    mutable std::mutex _lock;
    std::vector<std::string> _events;
    std::size_t _backlogLimit;
    bool _overflowed = false;
};

class EventBus
{
public:
    explicit EventBus(std::size_t maxSubscribers = EventStreamLimits::MaxStreams, std::size_t backlogLimit = EventStreamLimits::MaxBacklog) : _maxSubscribers(maxSubscribers), _backlogLimit(backlogLimit) { }

    std::shared_ptr<EventSubscription> Subscribe()
    {
        std::lock_guard lock(_lock);
        if (_subscriptions.size() >= _maxSubscribers)
            return nullptr;

        _subscriptions.push_back(std::make_shared<EventSubscription>(_backlogLimit));
        _subscriberCount = _subscriptions.size();
        return _subscriptions.back();
    }

    void Unsubscribe(std::shared_ptr<EventSubscription> const& subscription)
    {
        std::lock_guard lock(_lock);
        std::erase(_subscriptions, subscription);
        _subscriberCount = _subscriptions.size();
    }

    bool HasSubscribers() const { return _subscriberCount.load(std::memory_order_relaxed) != 0; }

    void Publish(std::string const& event)
    {
        std::lock_guard lock(_lock);
        std::erase_if(_subscriptions, [&event](std::shared_ptr<EventSubscription> const& subscription)
        {
            return !subscription->Push(event);
        });
        _subscriberCount = _subscriptions.size();
    }

private:
    std::mutex _lock;
    std::vector<std::shared_ptr<EventSubscription>> _subscriptions;
    std::atomic<std::size_t> _subscriberCount = 0;
    std::size_t _maxSubscribers;
    std::size_t _backlogLimit;
};
}

#endif
