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

#include "AdminService.h"
#include "QueryResult.h"
#include <future>
#include <memory>
#include <string>
#include <vector>

using namespace Trinity::Admin;

namespace
{
struct FakeLoginDatabase
{
    std::vector<std::string> Sql;
    std::vector<std::promise<QueryResult>> Pending;

    QueryCallback Query(std::string const& sql)
    {
        Sql.push_back(sql);
        Pending.emplace_back();
        return QueryCallback(Pending.back().get_future());
    }

    void Answer(QueryResult result)
    {
        Pending.back().set_value(std::move(result));
    }
};

QueryResult Row()
{
    return std::make_shared<ResultSet>(nullptr, nullptr, 1, 0);
}

struct PollOutcome
{
    int Failed = 0;
    std::vector<QueryResult> Baseline;
    std::vector<QueryResult> NewTickets;
};

QueryCallback Start(FakeLoginDatabase& db, PollOutcome& outcome, Optional<uint32> lastTicketId)
{
    return StartTicketPoll({
        .Query = [&db](std::string const& sql) { return db.Query(sql); },
        .RealmId = 7,
        .LastTicketId = lastTicketId,
        .Failed = [&outcome]() { ++outcome.Failed; },
        .Baseline = [&outcome](QueryResult result) { outcome.Baseline.push_back(std::move(result)); },
        .NewTickets = [&outcome](QueryResult result) { outcome.NewTickets.push_back(std::move(result)); }
    });
}
}

TEST_CASE("A ticket poll without a known ticket id reads the baseline after the table check", "[admin]")
{
    FakeLoginDatabase db;
    PollOutcome outcome;
    QueryCallback poll = Start(db, outcome, {});

    REQUIRE(db.Sql.size() == 1);
    REQUIRE(db.Sql[0].find("information_schema.tables") != std::string::npos);
    REQUIRE_FALSE(poll.InvokeIfReady());

    db.Answer(Row());
    REQUIRE_FALSE(poll.InvokeIfReady());
    REQUIRE(db.Sql.size() == 2);
    REQUIRE(db.Sql[1] == "SELECT COALESCE(MAX(id), 0) FROM support_tickets WHERE realmId = 7");

    REQUIRE_FALSE(poll.InvokeIfReady());
    QueryResult baseline = Row();
    db.Answer(baseline);
    REQUIRE(poll.InvokeIfReady());
    REQUIRE(outcome.Baseline.size() == 1);
    REQUIRE(outcome.Baseline[0] == baseline);
    REQUIRE(outcome.NewTickets.empty());
    REQUIRE(outcome.Failed == 0);
}

TEST_CASE("A ticket poll with a known ticket id reads the tickets after it", "[admin]")
{
    FakeLoginDatabase db;
    PollOutcome outcome;
    QueryCallback poll = Start(db, outcome, 41u);

    db.Answer(Row());
    REQUIRE_FALSE(poll.InvokeIfReady());
    REQUIRE(db.Sql.size() == 2);
    REQUIRE(db.Sql[1] == "SELECT id, category, subject, characterGuid, characterName FROM support_tickets WHERE realmId = 7 AND id > 41 "
        "ORDER BY id LIMIT 10");

    db.Answer(nullptr);
    REQUIRE(poll.InvokeIfReady());
    REQUIRE(outcome.NewTickets.size() == 1);
    REQUIRE(outcome.NewTickets[0] == nullptr);
    REQUIRE(outcome.Baseline.empty());
    REQUIRE(outcome.Failed == 0);
}

TEST_CASE("A ticket poll ends after the table check when support_tickets is missing", "[admin]")
{
    for (Optional<uint32> lastTicketId : { Optional<uint32>(), Optional<uint32>(41u) })
    {
        FakeLoginDatabase db;
        PollOutcome outcome;
        QueryCallback poll = Start(db, outcome, lastTicketId);

        db.Answer(nullptr);
        REQUIRE(poll.InvokeIfReady());
        REQUIRE(db.Sql.size() == 1);
        REQUIRE(outcome.Failed == 1);
        REQUIRE(outcome.Baseline.empty());
        REQUIRE(outcome.NewTickets.empty());
    }
}
