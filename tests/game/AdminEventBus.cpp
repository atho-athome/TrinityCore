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

#include "tc_catch2.h"

#include "AdminEventBus.h"

using Trinity::Admin::EventBus;
using Trinity::Admin::EventSubscription;
namespace EventStreamLimits = Trinity::Admin::EventStreamLimits;

TEST_CASE("An admin event bus without subscribers drops what is published", "[admin]")
{
    EventBus bus;
    CHECK_FALSE(bus.HasSubscribers());

    bus.Publish("lost");

    std::shared_ptr<EventSubscription> late = bus.Subscribe();
    REQUIRE(late);
    CHECK(bus.HasSubscribers());
    CHECK(late->Take().empty());
}

TEST_CASE("Every admin event subscriber takes the published events in order, once", "[admin]")
{
    EventBus bus;
    std::shared_ptr<EventSubscription> first = bus.Subscribe();
    std::shared_ptr<EventSubscription> second = bus.Subscribe();

    bus.Publish("a");
    bus.Publish("b");

    CHECK(first->Take() == std::vector<std::string>{ "a", "b" });
    CHECK(first->Take().empty());
    CHECK(second->Take() == std::vector<std::string>{ "a", "b" });
}

TEST_CASE("An unsubscribed admin event subscriber gets nothing more", "[admin]")
{
    EventBus bus;
    std::shared_ptr<EventSubscription> subscription = bus.Subscribe();
    bus.Publish("a");

    bus.Unsubscribe(subscription);
    bus.Publish("b");

    CHECK_FALSE(bus.HasSubscribers());
    CHECK(subscription->Take() == std::vector<std::string>{ "a" });
}

TEST_CASE("An admin event subscriber that falls behind the backlog limit is dropped with its backlog", "[admin]")
{
    EventBus bus(8, 3);
    std::shared_ptr<EventSubscription> slow = bus.Subscribe();
    std::shared_ptr<EventSubscription> live = bus.Subscribe();

    for (char const* event : { "a", "b", "c" })
        bus.Publish(event);

    CHECK_FALSE(slow->IsOverflowed());
    CHECK(live->Take().size() == 3);

    bus.Publish("d");

    CHECK(slow->IsOverflowed());
    CHECK(slow->Take().empty());
    CHECK_FALSE(live->IsOverflowed());
    CHECK(live->Take() == std::vector<std::string>{ "d" });

    bus.Publish("e");
    CHECK(slow->Take().empty());
    CHECK(live->Take() == std::vector<std::string>{ "e" });

    bus.Unsubscribe(live);
    CHECK_FALSE(bus.HasSubscribers());
}

TEST_CASE("An admin event bus refuses subscribers beyond its limit until one leaves", "[admin]")
{
    EventBus bus(2, 3);
    std::shared_ptr<EventSubscription> first = bus.Subscribe();
    std::shared_ptr<EventSubscription> second = bus.Subscribe();
    REQUIRE(first);
    REQUIRE(second);

    CHECK_FALSE(bus.Subscribe());

    bus.Unsubscribe(first);
    CHECK(bus.Subscribe());
}

TEST_CASE("An admin event bus takes its limits from the event stream limits", "[admin]")
{
    EventBus bus;
    std::vector<std::shared_ptr<EventSubscription>> subscriptions;
    for (std::size_t i = 0; i < EventStreamLimits::MaxStreams; ++i)
        subscriptions.push_back(bus.Subscribe());

    CHECK(subscriptions.back() != nullptr);
    CHECK(bus.Subscribe() == nullptr);

    for (std::size_t i = 0; i < EventStreamLimits::MaxBacklog; ++i)
        bus.Publish("event");

    CHECK_FALSE(subscriptions.front()->IsOverflowed());

    bus.Publish("one too many");

    CHECK(subscriptions.front()->IsOverflowed());
}
