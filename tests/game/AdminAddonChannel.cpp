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

    bool HasPermission(uint32 permission) override
    {
        ++PermissionChecks;
        return Granted.contains(permission);
    }

    std::set<uint32> Permissions() override { return Granted; }

    void Send(std::string const& frame) override { Sent.push_back(frame); }
};

Clock::time_point const Start{};

FakeSession Gm()
{
    FakeSession session;
    session.Granted = { 1, 195, rbac::RBAC_PERM_ADMIN_ADDON_USE, rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_CONTENT_VIEW,
        rbac::RBAC_PERM_ADMIN_CHAR_VIEW, 1200 };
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

    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|CAPS|api=1.17;proto=1;perms=1100,1101,1106,1117" });
}

TEST_CASE("HELLO from an addon that speaks a newer protocol still gets protocol 1", "[admin][addon]")
{
    FakeSession session = Gm();
    Channel channel(session);

    channel.Receive("v1|2|1/1|HELLO|addon=0.2.0;proto=2", Start);

    CHECK(session.Sent == std::vector<std::string>{ "v1|2|1/1|CAPS|api=1.17;proto=1;perms=1100,1101,1106,1117" });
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

    CHECK(session.Sent == std::vector<std::string>{ "v1|10|1/1|CAPS|api=1.17;proto=1;perms=1100,1101,1106,1117" });
}

TEST_CASE("A repeated request id gets the stored answer again without running the request again", "[admin][addon]")
{
    FakeSession session = Gm();
    Channel channel(session);

    channel.Receive("v1|11|1/1|HELLO|addon=0.1.0;proto=1", Start);
    session.Granted.erase(rbac::RBAC_PERM_ADMIN_CHAR_VIEW);
    channel.Receive("v1|11|1/1|HELLO|addon=0.1.0;proto=1", Start);

    CHECK(session.Sent == std::vector<std::string>{ "v1|11|1/1|CAPS|api=1.17;proto=1;perms=1100,1101,1106,1117",
        "v1|11|1/1|CAPS|api=1.17;proto=1;perms=1100,1101,1106,1117" });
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

    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|CAPS|api=1.17;proto=1;perms=1100,1101,1106,1117",
        "v1|1|1/1|ERR|code=unknown_op", "v1|1|1/1|CAPS|api=1.17;proto=1;perms=1100,1101,1117" });
}

TEST_CASE("A stored answer is sent again only within 30 seconds of the original request", "[admin][addon]")
{
    FakeSession session = Gm();
    Channel channel(session);

    channel.Receive("v1|1|1/1|HELLO|addon=0.1.0;proto=1", Start);
    session.Granted.erase(rbac::RBAC_PERM_ADMIN_CHAR_VIEW);
    channel.Receive("v1|1|1/1|HELLO|addon=0.1.0;proto=1", Start + std::chrono::milliseconds(29999));
    channel.Receive("v1|1|1/1|HELLO|addon=0.1.0;proto=1", Start + std::chrono::seconds(30));

    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|CAPS|api=1.17;proto=1;perms=1100,1101,1106,1117",
        "v1|1|1/1|CAPS|api=1.17;proto=1;perms=1100,1101,1106,1117", "v1|1|1/1|CAPS|api=1.17;proto=1;perms=1100,1101,1117" });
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

    CHECK(session.Sent == std::vector<std::string>{ "v1|2|1/1|CAPS|api=1.17;proto=1;perms=1100,1101,1106,1117",
        "v1|1|1/1|CAPS|api=1.17;proto=1;perms=1100,1101,1117" });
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
