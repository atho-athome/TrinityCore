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

#include "AdminAddonChannel.h"
#include "AdminApi.h"
#include "RBAC.h"
#include "Ruleset.h"
#include "StringFormat.h"

using namespace Trinity::Admin::Addon;

namespace
{
struct FakeSession : Channel::Session
{
    std::set<uint32> Granted;
    std::vector<std::string> Sent;
    uint32 PermissionChecks = 0;
    std::vector<ToolbarRequest> Toolbar;
    ToolbarResult Result{ .Outcome = ToolbarOutcome::Done, .Name = "Gm" };
    Optional<RestartNotice> Restart;

    bool HasPermission(uint32 permission) override
    {
        ++PermissionChecks;
        return Granted.contains(permission);
    }

    std::set<uint32> Permissions() override { return Granted; }

    void Send(std::string const& frame) override { Sent.push_back(frame); }

    ToolbarResult RunToolbar(ToolbarRequest const& request) override
    {
        Toolbar.push_back(request);
        return Result;
    }

    Optional<RestartNotice> PendingRestart() override { return Restart; }
};

Clock::time_point const Start{};

FakeSession Gm()
{
    FakeSession session;
    session.Granted = { 1, 195, rbac::RBAC_PERM_ADMIN_ADDON_USE, rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_CONTENT_VIEW,
        rbac::RBAC_PERM_ADMIN_CHAR_VIEW, 1200 };
    return session;
}

FakeSession Toolbar()
{
    FakeSession session = Gm();
    session.Granted.insert(rbac::RBAC_PERM_ADMIN_CHAR_MODIFY);
    return session;
}

std::vector<std::string> Garbage()
{
    return { "v1|1|1/1|HELLO|addon=0.1.0;proto=1", "v1|2|1/1|NOPE|", "v1|3|1/2|HELLO|addon=", "v1|4|1/1|HELLO|proto=0", "garbage",
        "v1|65536|1/1|HELLO|", "v1|5|1/1|HELLO|a=%zz", "" };
}
}

TEST_CASE("HELLO is answered with CAPS: API version, protocol 1 and the admin permissions in ascending order", "[admin][addon]")
{
    FakeSession session = Gm();
    Channel channel(session);

    channel.Receive("v1|1|1/1|HELLO|addon=0.1.0;proto=1", Start);

    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|CAPS|api=1.18;proto=1;perms=1100,1101,1106,1117" });
}

TEST_CASE("HELLO from an addon that speaks a newer protocol still gets protocol 1", "[admin][addon]")
{
    FakeSession session = Gm();
    Channel channel(session);

    channel.Receive("v1|2|1/1|HELLO|addon=0.2.0;proto=2", Start);

    CHECK(session.Sent == std::vector<std::string>{ "v1|2|1/1|CAPS|api=1.18;proto=1;perms=1100,1101,1106,1117" });
}

TEST_CASE("HELLO without fields or with a protocol below 1 is answered with bad_payload", "[admin][addon]")
{
    FakeSession session = Gm();
    Channel channel(session);

    channel.Receive("v1|3|1/1|HELLO|addon=0.1.0", Start);
    channel.Receive("v1|4|1/1|HELLO|proto=1", Start);
    channel.Receive("v1|5|1/1|HELLO|addon=0.1.0;proto=0", Start);
    channel.Receive("v1|6|1/1|HELLO|addon=0.1.0;proto=x", Start);

    CHECK(session.Sent == std::vector<std::string>{ "v1|3|1/1|ERR|code=bad_payload", "v1|4|1/1|ERR|code=bad_payload",
        "v1|5|1/1|ERR|code=bad_payload", "v1|6|1/1|ERR|code=bad_payload" });
}

TEST_CASE("Frame and payload errors and unknown operations are answered with their code and id", "[admin][addon]")
{
    FakeSession session = Gm();
    Channel channel(session);

    channel.Receive("v1|7|1/1|NOPE|", Start);
    channel.Receive("v1|8|1/33|HELLO|", Start);
    channel.Receive("nonsense", Start);
    channel.Receive("v1|9|1/1|HELLO|a=1;", Start);

    CHECK(session.Sent == std::vector<std::string>{ "v1|7|1/1|ERR|code=unknown_op", "v1|8|1/1|ERR|code=bad_frame",
        "v1|0|1/1|ERR|code=bad_frame", "v1|9|1/1|ERR|code=bad_payload" });
}

TEST_CASE("A multi-part HELLO is answered once all parts are there", "[admin][addon]")
{
    FakeSession session = Gm();
    Channel channel(session);

    channel.Receive("v1|10|2/2|HELLO|;proto=1", Start);
    CHECK(session.Sent.empty());
    channel.Receive("v1|10|1/2|HELLO|addon=0.1.0", Start);

    CHECK(session.Sent == std::vector<std::string>{ "v1|10|1/1|CAPS|api=1.18;proto=1;perms=1100,1101,1106,1117" });
}

TEST_CASE("A repeated request id gets the stored answer again without running the request again", "[admin][addon]")
{
    FakeSession session = Gm();
    Channel channel(session);

    channel.Receive("v1|11|1/1|HELLO|addon=0.1.0;proto=1", Start);
    session.Granted.erase(rbac::RBAC_PERM_ADMIN_CHAR_VIEW);
    channel.Receive("v1|11|1/1|HELLO|addon=0.1.0;proto=1", Start);

    CHECK(session.Sent == std::vector<std::string>{ "v1|11|1/1|CAPS|api=1.18;proto=1;perms=1100,1101,1106,1117",
        "v1|11|1/1|CAPS|api=1.18;proto=1;perms=1100,1101,1106,1117" });
}

TEST_CASE("A request with id 0 is answered with bad_frame: id 0 is reserved for the server", "[admin][addon]")
{
    FakeSession session = Gm();
    Channel channel(session);

    channel.Receive("v1|0|1/1|HELLO|addon=0.1.0;proto=1", Start);
    channel.Receive("v1|0|1/2|HELLO|addon=0.1.0", Start);

    CHECK(session.Sent == std::vector<std::string>{ "v1|0|1/1|ERR|code=bad_frame", "v1|0|1/1|ERR|code=bad_frame" });
}

TEST_CASE("A request that reuses an id with another operation or payload is run, not answered from the store", "[admin][addon]")
{
    FakeSession session = Gm();
    Channel channel(session);

    channel.Receive("v1|1|1/1|HELLO|addon=0.1.0;proto=1", Start);
    channel.Receive("v1|1|1/1|NOPE|", Start);
    session.Granted.erase(rbac::RBAC_PERM_ADMIN_CHAR_VIEW);
    channel.Receive("v1|1|1/1|HELLO|addon=0.2.0;proto=1", Start);

    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|CAPS|api=1.18;proto=1;perms=1100,1101,1106,1117",
        "v1|1|1/1|ERR|code=unknown_op", "v1|1|1/1|CAPS|api=1.18;proto=1;perms=1100,1101,1117" });
}

TEST_CASE("A stored answer is sent again only within 30 seconds of the original request", "[admin][addon]")
{
    FakeSession session = Gm();
    Channel channel(session);

    channel.Receive("v1|1|1/1|HELLO|addon=0.1.0;proto=1", Start);
    session.Granted.erase(rbac::RBAC_PERM_ADMIN_CHAR_VIEW);
    channel.Receive("v1|1|1/1|HELLO|addon=0.1.0;proto=1", Start + std::chrono::milliseconds(29999));
    channel.Receive("v1|1|1/1|HELLO|addon=0.1.0;proto=1", Start + std::chrono::seconds(30));

    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|CAPS|api=1.18;proto=1;perms=1100,1101,1106,1117",
        "v1|1|1/1|CAPS|api=1.18;proto=1;perms=1100,1101,1106,1117", "v1|1|1/1|CAPS|api=1.18;proto=1;perms=1100,1101,1117" });
}

TEST_CASE("Only the answers to the last 16 requests are kept", "[admin][addon]")
{
    FakeSession session = Gm();
    Channel channel(session);

    for (uint32 id = 1; id <= 17; ++id)
        channel.Receive(Trinity::StringFormat("v1|{}|1/1|HELLO|addon=0.1.0;proto=1", id), Start + std::chrono::seconds(id));
    session.Granted.erase(rbac::RBAC_PERM_ADMIN_CHAR_VIEW);
    session.Sent.clear();

    channel.Receive("v1|2|1/1|HELLO|addon=0.1.0;proto=1", Start + std::chrono::seconds(20));
    channel.Receive("v1|1|1/1|HELLO|addon=0.1.0;proto=1", Start + std::chrono::seconds(20));

    CHECK(session.Sent == std::vector<std::string>{ "v1|2|1/1|CAPS|api=1.18;proto=1;perms=1100,1101,1106,1117",
        "v1|1|1/1|CAPS|api=1.18;proto=1;perms=1100,1101,1117" });
}

TEST_CASE("Over 40 frames at once: the first dropped frame gets rate_limited, the next ones nothing", "[admin][addon]")
{
    FakeSession session = Gm();
    Channel channel(session);

    for (uint32 id = 1; id <= 45; ++id)
        channel.Receive(Trinity::StringFormat("v1|{}|1/1|NOPE|", id), Start);

    REQUIRE(session.Sent.size() == 41);
    CHECK(session.Sent[39] == "v1|40|1/1|ERR|code=unknown_op");
    CHECK(session.Sent[40] == "v1|41|1/1|ERR|code=rate_limited");
}

TEST_CASE("The rate limit refills 20 frames per second", "[admin][addon]")
{
    FakeSession session = Gm();
    Channel channel(session);

    for (uint32 id = 1; id <= 41; ++id)
        channel.Receive(Trinity::StringFormat("v1|{}|1/1|NOPE|", id), Start);
    session.Sent.clear();

    channel.Receive("v1|100|1/1|NOPE|", Start + std::chrono::milliseconds(40));
    channel.Receive("v1|101|1/1|NOPE|", Start + std::chrono::milliseconds(50));
    channel.Receive("v1|102|1/1|NOPE|", Start + std::chrono::milliseconds(60));
    channel.Receive("v1|103|1/1|NOPE|", Start + std::chrono::milliseconds(70));

    CHECK(session.Sent == std::vector<std::string>{ "v1|101|1/1|ERR|code=unknown_op", "v1|102|1/1|ERR|code=rate_limited" });
}

TEST_CASE("Security: a session without ADMIN_ADDON_USE gets no answer to forged FCADM frames", "[admin][addon][security]")
{
    FakeSession session;
    session.Granted = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_CHAR_VIEW, rbac::RBAC_PERM_ADMIN_COMMAND_RAW };
    Channel channel(session);

    for (std::string const& frame : Garbage())
        channel.Receive(frame, Start);
    for (uint32 i = 0; i < 1000; ++i)
        channel.Receive(Trinity::StringFormat("v1|{}|1/1|HELLO|addon=0.1.0;proto=1", i % 65536), Start);

    CHECK(session.Sent.empty());
}

TEST_CASE("Security: on the Forever ruleset every FCADM message is consumed; only a whisper to oneself with Admin.Addon.Enable on reaches the channel", "[admin][addon][security]")
{
    std::string_view const forever = Trinity::Rules::ForeverRulesetName;

    CHECK(RouteAddonMessage(forever, "FCADM", true, true) == Route::Channel);
    CHECK(RouteAddonMessage(forever, "fcadm", true, true) == Route::Channel);
    CHECK(RouteAddonMessage(forever, "FCADM", true, false) == Route::Drop);
    CHECK(RouteAddonMessage(forever, "FCADM", false, true) == Route::Drop);
    CHECK(RouteAddonMessage(forever, "FCADM", false, false) == Route::Drop);
    CHECK(RouteAddonMessage(forever, "FBOTS", true, true) == Route::PassThrough);
    CHECK(RouteAddonMessage(forever, "FCADM2", true, true) == Route::PassThrough);
}

TEST_CASE("On the retail ruleset FCADM is an ordinary addon message", "[admin][addon]")
{
    std::string_view const retail = Trinity::Rules::RetailRulesetName;

    CHECK(RouteAddonMessage(retail, "FCADM", true, true) == Route::PassThrough);
    CHECK(RouteAddonMessage(retail, "FCADM", true, false) == Route::PassThrough);
    CHECK(RouteAddonMessage(retail, "FCADM", false, false) == Route::PassThrough);
}

TEST_CASE("Security: only a whisper addressed to the sender on their own realm is a whisper to oneself", "[admin][addon][security]")
{
    ObjectGuid const self = ObjectGuid::Create<HighGuid::Player>(7);
    ObjectGuid const other = ObjectGuid::Create<HighGuid::Player>(8);
    Sender const sender{ .Guid = self, .Name = "Gm", .Realm = "ForeverCore" };

    CHECK(IsWhisperToSelf(CHAT_MSG_WHISPER, "Gm", {}, sender));
    CHECK(IsWhisperToSelf(CHAT_MSG_WHISPER, "gM", {}, sender));
    CHECK(IsWhisperToSelf(CHAT_MSG_WHISPER, "Gm-ForeverCore", {}, sender));
    CHECK(IsWhisperToSelf(CHAT_MSG_WHISPER, "", self, sender));
    CHECK(IsWhisperToSelf(CHAT_MSG_WHISPER, "Other", self, sender));

    CHECK_FALSE(IsWhisperToSelf(CHAT_MSG_WHISPER, "Gm-OtherRealm", {}, sender));
    CHECK_FALSE(IsWhisperToSelf(CHAT_MSG_WHISPER, "Gm-forevercore", {}, sender));
    CHECK_FALSE(IsWhisperToSelf(CHAT_MSG_WHISPER, "Other", {}, sender));
    CHECK_FALSE(IsWhisperToSelf(CHAT_MSG_WHISPER, "Other-ForeverCore", {}, sender));
    CHECK_FALSE(IsWhisperToSelf(CHAT_MSG_WHISPER, "", {}, sender));
    CHECK_FALSE(IsWhisperToSelf(CHAT_MSG_WHISPER, "Gm", other, sender));

    for (ChatMsg type : { CHAT_MSG_PARTY, CHAT_MSG_RAID, CHAT_MSG_GUILD, CHAT_MSG_OFFICER, CHAT_MSG_CHANNEL, CHAT_MSG_INSTANCE_CHAT })
    {
        CHECK_FALSE(IsWhisperToSelf(type, "Gm", {}, sender));
        CHECK_FALSE(IsWhisperToSelf(type, "Gm", self, sender));
    }
}

TEST_CASE("Security: every addon message with the FCADM prefix, in any spelling, belongs to the admin channel", "[admin][addon][security]")
{
    CHECK(IsChannelPrefix("FCADM"));
    CHECK(IsChannelPrefix("fcadm"));
    CHECK(IsChannelPrefix("FcAdM"));
    CHECK_FALSE(IsChannelPrefix("FCADM2"));
    CHECK_FALSE(IsChannelPrefix("FCAD"));
    CHECK_FALSE(IsChannelPrefix("FBOTS"));
    CHECK_FALSE(IsChannelPrefix(""));
}

TEST_CASE("Security: an FCADM prefix followed by a NUL byte still belongs to the admin channel", "[admin][addon][security]")
{
    using namespace std::string_view_literals;
    std::string_view const forever = Trinity::Rules::ForeverRulesetName;

    CHECK(IsChannelPrefix("FCADM\0"sv));
    CHECK(IsChannelPrefix("fcadm\0x"sv));
    CHECK_FALSE(IsChannelPrefix("\0FCADM"sv));
    CHECK(RouteAddonMessage(forever, "FCADM\0"sv, true, false) == Route::Drop);
    CHECK(RouteAddonMessage(forever, "FCADM\0PARTY"sv, false, false) == Route::Drop);
    CHECK(RouteAddonMessage(Trinity::Rules::RetailRulesetName, "FCADM\0"sv, true, false) == Route::PassThrough);
}

TEST_CASE("Security: on the Forever ruleset an FCADM message is an admin channel message, which keeps it out of the addon diagnostics log", "[admin][addon][security]")
{
    using namespace std::string_view_literals;
    std::string_view const forever = Trinity::Rules::ForeverRulesetName;

    CHECK(IsAdminChannelMessage(forever, "FCADM"));
    CHECK(IsAdminChannelMessage(forever, "fcadm"));
    CHECK(IsAdminChannelMessage(forever, "FCADM\0"sv));
    CHECK_FALSE(IsAdminChannelMessage(forever, "FBOTS"));
    CHECK_FALSE(IsAdminChannelMessage(forever, "PBC"));
    CHECK_FALSE(IsAdminChannelMessage(Trinity::Rules::RetailRulesetName, "FCADM"));
}

TEST_CASE("A toolbar operation without ADMIN_CHAR_MODIFY is answered with permission_denied and perm 1108 and is not run", "[admin][addon][security]")
{
    FakeSession session = Gm();
    Channel channel(session);

    channel.Receive("v1|1|1/1|GM|on=1", Start);
    channel.Receive("v1|2|1/1|INVIS|on=1", Start);
    channel.Receive("v1|3|1/1|FLY|on=1", Start);
    channel.Receive("v1|4|1/1|SPEED|rate=2", Start);
    channel.Receive("v1|5|1/1|APPEAR|name=Ana", Start);
    channel.Receive("v1|6|1/1|SUMMON|name=Ana", Start);
    channel.Receive("v1|7|1/1|UNSTUCK|", Start);
    channel.Receive("v1|8|1/1|GM|on=7", Start);

    CHECK(session.Toolbar.empty());
    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|ERR|code=permission_denied;perm=1108",
        "v1|2|1/1|ERR|code=permission_denied;perm=1108", "v1|3|1/1|ERR|code=permission_denied;perm=1108",
        "v1|4|1/1|ERR|code=permission_denied;perm=1108", "v1|5|1/1|ERR|code=permission_denied;perm=1108",
        "v1|6|1/1|ERR|code=permission_denied;perm=1108", "v1|7|1/1|ERR|code=permission_denied;perm=1108",
        "v1|8|1/1|ERR|code=permission_denied;perm=1108" });
}

TEST_CASE("A toolbar request with a missing, unknown, extra or out-of-range field or an empty name is answered with invalid and is not run", "[admin][addon][security]")
{
    std::vector<std::string> const requests = { "GM|", "GM|on=2", "GM|on=", "GM|on=1;x=1", "GM|off=1", "INVIS|", "INVIS|on=yes",
        "FLY|on=-1", "SPEED|", "SPEED|rate=0.09", "SPEED|rate=50.01", "SPEED|rate=0", "SPEED|rate=1.2.3", "SPEED|rate=-1", "SPEED|rate=1e1",
        "SPEED|rate=.", "SPEED|rate=.5", "SPEED|rate=1.", "SPEED|rate=50.1", "SPEED|rate=0.05", "SPEED|rate=", "SPEED|rate= 2", "SPEED|rate=2;on=1", "APPEAR|", "APPEAR|name=", "APPEAR|name=Ana;on=1", "SUMMON|",
        "SUMMON|name=", "SUMMON|who=Ana", "UNSTUCK|name=", "UNSTUCK|on=1" };

    for (std::string const& request : requests)
    {
        INFO(request);
        FakeSession session = Toolbar();
        Channel channel(session);

        channel.Receive("v1|9|1/1|" + request, Start);

        CHECK(session.Toolbar.empty());
        CHECK(session.Sent == std::vector<std::string>{ "v1|9|1/1|ERR|code=invalid" });
    }
}

TEST_CASE("Every toolbar operation name maps to its operation and back", "[admin][addon]")
{
    for (std::string_view name : { "GM", "INVIS", "FLY", "SPEED", "APPEAR", "SUMMON", "UNSTUCK" })
    {
        INFO(name);
        Optional<ToolbarOp> op = ToolbarOpFromName(name);
        REQUIRE(op.has_value());
        CHECK(ToolbarOpName(*op) == name);
    }
    CHECK_FALSE(ToolbarOpFromName("gm").has_value());
    CHECK_FALSE(ToolbarOpFromName("HELLO").has_value());
}

TEST_CASE("Toolbar requests reach the session with their parsed fields", "[admin][addon]")
{
    FakeSession session = Toolbar();
    Channel channel(session);

    channel.Receive("v1|1|1/1|GM|on=1", Start);
    channel.Receive("v1|2|1/1|INVIS|on=0", Start);
    channel.Receive("v1|3|1/1|FLY|on=1", Start);
    channel.Receive("v1|4|1/1|SPEED|rate=0.1", Start);
    channel.Receive("v1|5|1/1|SPEED|rate=50", Start);
    channel.Receive("v1|6|1/1|SPEED|rate=2.5", Start);
    channel.Receive("v1|7|1/1|APPEAR|name=Ana", Start);
    channel.Receive("v1|8|1/1|SUMMON|name=Bo", Start);
    channel.Receive("v1|9|1/1|UNSTUCK|name=Cy", Start);
    channel.Receive("v1|10|1/1|UNSTUCK|", Start);
    channel.Receive("v1|11|1/1|SPEED|rate=1", Start);

    REQUIRE(session.Toolbar.size() == 11);
    CHECK((session.Toolbar[0].Op == ToolbarOp::Gm && session.Toolbar[0].On));
    CHECK((session.Toolbar[1].Op == ToolbarOp::Invis && !session.Toolbar[1].On));
    CHECK((session.Toolbar[2].Op == ToolbarOp::Fly && session.Toolbar[2].On));
    CHECK((session.Toolbar[3].Op == ToolbarOp::Speed && session.Toolbar[3].Rate == Catch::Approx(0.1f) && session.Toolbar[3].RateText == "0.1"));
    CHECK((session.Toolbar[4].Rate == Catch::Approx(50.0f) && session.Toolbar[4].RateText == "50"));
    CHECK((session.Toolbar[5].Rate == Catch::Approx(2.5f) && session.Toolbar[5].RateText == "2.5"));
    CHECK((session.Toolbar[6].Op == ToolbarOp::Appear && session.Toolbar[6].Name == "Ana"));
    CHECK((session.Toolbar[7].Op == ToolbarOp::Summon && session.Toolbar[7].Name == "Bo"));
    CHECK((session.Toolbar[8].Op == ToolbarOp::Unstuck && session.Toolbar[8].Name == "Cy"));
    CHECK((session.Toolbar[9].Op == ToolbarOp::Unstuck && session.Toolbar[9].Name.empty()));
    CHECK((session.Toolbar[10].Rate == Catch::Approx(1.0f) && session.Toolbar[10].RateText == "1"));
}

TEST_CASE("A toolbar operation that ran is answered with OK and its fields", "[admin][addon]")
{
    FakeSession session = Toolbar();
    Channel channel(session);

    channel.Receive("v1|1|1/1|GM|on=1", Start);
    channel.Receive("v1|2|1/1|INVIS|on=0", Start);
    channel.Receive("v1|3|1/1|FLY|on=1", Start);
    channel.Receive("v1|4|1/1|SPEED|rate=2.50", Start);
    session.Result.Name = "Ana";
    channel.Receive("v1|5|1/1|APPEAR|name=ana", Start);
    channel.Receive("v1|6|1/1|SUMMON|name=ana", Start);
    channel.Receive("v1|7|1/1|UNSTUCK|name=ana", Start);
    session.Result.Name = "Gm";
    channel.Receive("v1|8|1/1|UNSTUCK|", Start);

    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|OK|on=1", "v1|2|1/1|OK|on=0", "v1|3|1/1|OK|on=1", "v1|4|1/1|OK|rate=2.50",
        "v1|5|1/1|OK|name=Ana", "v1|6|1/1|OK|name=Ana", "v1|7|1/1|OK|name=Ana", "v1|8|1/1|OK|name=Gm" });
}

TEST_CASE("A toolbar operation that could not run is answered with not_found, not_online or failed", "[admin][addon]")
{
    FakeSession session = Toolbar();
    Channel channel(session);

    session.Result = { .Outcome = ToolbarOutcome::NotFound };
    channel.Receive("v1|1|1/1|APPEAR|name=Nobody", Start);
    session.Result = { .Outcome = ToolbarOutcome::NotOnline };
    channel.Receive("v1|2|1/1|SUMMON|name=Ana", Start);
    session.Result = { .Outcome = ToolbarOutcome::Failed };
    channel.Receive("v1|3|1/1|SPEED|rate=2", Start);

    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|ERR|code=not_found", "v1|2|1/1|ERR|code=not_online", "v1|3|1/1|ERR|code=failed" });
}

TEST_CASE("A repeated toolbar request within 30 seconds gets the stored answer and is not run twice", "[admin][addon]")
{
    FakeSession session = Toolbar();
    Channel channel(session);

    channel.Receive("v1|1|1/1|GM|on=1", Start);
    channel.Receive("v1|1|1/1|GM|on=1", Start + std::chrono::seconds(5));

    CHECK(session.Toolbar.size() == 1);
    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|OK|on=1", "v1|1|1/1|OK|on=1" });
}

TEST_CASE("Pushes reach only a session that completed HELLO and still holds ADMIN_ADDON_USE", "[admin][addon][security]")
{
    FakeSession session = Gm();
    Channel channel(session);
    Message const push = PushMessage(Trinity::Admin::AddonPushKind::Message, "Hi", "Ops");

    CHECK_FALSE(channel.Push(push));
    channel.Receive("v1|1|1/1|HELLO|proto=0", Start);
    CHECK_FALSE(channel.Push(push));
    channel.Receive("v1|2|1/1|HELLO|addon=0.1.0;proto=1", Start);
    CHECK(channel.Push(push));
    session.Granted.erase(rbac::RBAC_PERM_ADMIN_ADDON_USE);
    CHECK_FALSE(channel.Push(push));

    CHECK(session.Sent.size() == 3);
    CHECK(session.Sent[2] == "v1|0|1/1|PUSH|kind=message;text=Hi;from=Ops");
}

TEST_CASE("PUSH and RESTART are server messages with id 0 and their fields in order", "[admin][addon]")
{
    FakeSession session = Gm();
    Channel channel(session);
    channel.Receive("v1|1|1/1|HELLO|addon=0.1.0;proto=1", Start);
    session.Sent.clear();

    CHECK(channel.Push(PushMessage(Trinity::Admin::AddonPushKind::Task, "Check ticket 12; then reply", "Ana")));
    CHECK(channel.Push(RestartMessage({ .InSeconds = 300, .Restart = true, .Reason = "Patch 1.2" })));
    CHECK(channel.Push(RestartMessage({ .InSeconds = 60 })));
    CHECK(channel.Push(RestartMessage({ .Cancel = true })));
    CHECK(channel.Push(PushMessage(Trinity::Admin::AddonPushKind::Message, std::string(500, 'x'), "Ops")));

    REQUIRE(session.Sent.size() == 7);
    CHECK(session.Sent[0] == "v1|0|1/1|PUSH|kind=task;text=Check ticket 12%3B then reply;from=Ana");
    CHECK(session.Sent[1] == "v1|0|1/1|RESTART|in=300;restart=1;reason=Patch 1.2");
    CHECK(session.Sent[2] == "v1|0|1/1|RESTART|in=60;restart=0;reason=");
    CHECK(session.Sent[3] == "v1|0|1/1|RESTART|in=0;restart=0;reason=;cancel=1");
    CHECK(session.Sent[4].starts_with("v1|0|1/3|PUSH|kind=message;text=x"));
    CHECK(session.Sent[6].starts_with("v1|0|3/3|PUSH|"));
}

TEST_CASE("A HELLO while a shutdown is pending is answered with CAPS and then one RESTART with the remaining seconds", "[admin][addon]")
{
    FakeSession session = Gm();
    session.Restart = RestartNotice{ .InSeconds = 42, .Restart = true, .Reason = "Patch" };
    Channel channel(session);

    channel.Receive("v1|1|1/1|HELLO|addon=0.1.0;proto=1", Start);
    channel.Receive("v1|2|1/1|HELLO|proto=0", Start);
    session.Restart.reset();
    channel.Receive("v1|3|1/1|HELLO|addon=0.1.0;proto=1", Start);

    REQUIRE(session.Sent.size() == 4);
    CHECK(session.Sent[0].starts_with("v1|1|1/1|CAPS|"));
    CHECK(session.Sent[1] == "v1|0|1/1|RESTART|in=42;restart=1;reason=Patch");
    CHECK(session.Sent[2] == "v1|2|1/1|ERR|code=bad_payload");
    CHECK(session.Sent[3].starts_with("v1|3|1/1|CAPS|"));
}
