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

#include "BnetAdminApi.h"
#include "Errors.h"
#include "RBAC.h"
#include "Realm.h"
#include "SharedDefines.h"
#include <boost/asio/ip/address.hpp>
#include <rapidjson/document.h>
#include <fstream>
#include <regex>
#include <sstream>

using namespace Trinity::Admin::Bnet;
using Trinity::Admin::Rejection;
using Trinity::Admin::RejectionCode;

namespace
{
Request RequestOf(std::string_view json)
{
    auto parsed = ParseRequest(json);
    REQUIRE(std::holds_alternative<Request>(parsed));
    return std::get<Request>(parsed);
}

Rejection RejectionOf(std::string_view json)
{
    auto parsed = ParseRequest(json);
    REQUIRE(std::holds_alternative<Response>(parsed));
    Response const& response = std::get<Response>(parsed);
    REQUIRE(std::holds_alternative<Rejection>(response.Result));
    return std::get<Rejection>(response.Result);
}

std::string WithContext(std::string const& operation)
{
    return R"({"context":{"operatorAccountId":7,"requestId":"req-1"},)" + operation + "}";
}

rapidjson::Document Parse(std::string const& json)
{
    rapidjson::Document document;
    document.Parse(json.c_str());
    REQUIRE(!document.HasParseError());
    return document;
}

std::set<uint32> const Viewer = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_SERVER_VIEW };
std::set<uint32> const SensitiveViewer = { rbac::RBAC_PERM_ADMIN_SERVER_VIEW, rbac::RBAC_PERM_ADMIN_CHAR_VIEW_SENSITIVE };
std::set<uint32> const Sanctioner = { rbac::RBAC_PERM_ADMIN_SERVER_VIEW, rbac::RBAC_PERM_ADMIN_SANCTION };
std::set<uint32> const RealmEditor = { rbac::RBAC_PERM_ADMIN_SERVER_VIEW, rbac::RBAC_PERM_ADMIN_REALM_EDIT };

std::string const ValidSettings = R"("settings":{"name":"Forever","address":"realm.example.org","localAddress":"10.0.0.5","port":8085,"type":4,"flags":32,"timezone":8,"allowedSecurityLevel":1,"build":66837})";

std::string UpdateWith(std::string const& body)
{
    return WithContext(R"("updateRealmlistEntry":{)" + body + "}");
}

std::string SettingsWith(std::string const& field, std::string const& value)
{
    std::string changed = ValidSettings;
    std::smatch match;
    REQUIRE(std::regex_search(changed, match, std::regex("\"" + field + "\":(\"[^\"]*\"|[0-9]+)")));
    return changed.replace(match.position(0), match.length(0), "\"" + field + "\":" + value);
}

bool UpdateRejected(std::string const& body)
{
    return RejectionOf(UpdateWith(body)).Code == RejectionCode::InvalidRequest;
}

bool SettingRejected(std::string const& field, std::string const& value)
{
    auto parsed = ParseRequest(UpdateWith(R"("realmId":2,)" + SettingsWith(field, value) + R"(,"reason":"x")"));
    return std::holds_alternative<Response>(parsed);
}
}

TEST_CASE("Each bnetserver operation is read from its proto3 JSON name", "[admin][bnet]")
{
    CHECK(RequestOf(WithContext(R"("status":{})")).Op == Operation::Status);
    CHECK(RequestOf(WithContext(R"("listConnections":{})")).Op == Operation::ListConnections);
    CHECK(RequestOf(WithContext(R"("listLauncherSessions":{})")).Op == Operation::ListLauncherSessions);
    CHECK(RequestOf(WithContext(R"("listLoginLocks":{})")).Op == Operation::ListLoginLocks);
    CHECK(RequestOf(WithContext(R"("realmlistState":{})")).Op == Operation::RealmlistState);
    CHECK(RequestOf(WithContext(R"("terminateLauncherSession":{"sessionId":"12","reason":"stolen"})")).Op == Operation::TerminateLauncherSession);
    CHECK(RequestOf(UpdateWith(R"("realmId":2,)" + ValidSettings + R"(,"reason":"rename")")).Op == Operation::UpdateRealmlistEntry);
}

TEST_CASE("A bnetserver request names its operator and request id, also with proto field names and quoted numbers", "[admin][bnet]")
{
    Request request = RequestOf(R"({"context":{"operator_account_id":"42","request_id":"req-2"},"list_connections":{}})");
    CHECK(request.Context.OperatorAccountId == 42);
    CHECK(request.Context.RequestId == "req-2");
    CHECK(request.Op == Operation::ListConnections);
}

TEST_CASE("A bnetserver request is validated like a worldserver request", "[admin][bnet]")
{
    CHECK(RejectionOf("{not json").Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(R"({"status":{}})").Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(R"({"context":{"operatorAccountId":0,"requestId":"r"},"status":{}})").Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(R"({"context":{"operatorAccountId":7,"requestId":"a b"},"status":{}})").Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(R"({"context":{"operatorAccountId":7,"requestId":")" + std::string(65, 'a') + R"("},"status":{}})").Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(R"({"context":{"operatorAccountId":7,"requestId":"r"}})").Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(WithContext(R"("status":{},"listConnections":{})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(WithContext(R"("status":true)")).Code == RejectionCode::InvalidRequest);
}

TEST_CASE("A worldserver operation sent to the bnetserver is an unknown operation named in the rejection", "[admin][bnet]")
{
    auto parsed = ParseRequest(WithContext(R"("serverStatus":{})"));
    REQUIRE(std::holds_alternative<Response>(parsed));
    Response const& response = std::get<Response>(parsed);
    CHECK(response.RequestId == "req-1");
    Rejection const& rejection = std::get<Rejection>(response.Result);
    CHECK(rejection.Code == RejectionCode::UnknownOperation);
    CHECK_THAT(rejection.Message, Catch::Matchers::ContainsSubstring("serverStatus"));
    CHECK_THAT(rejection.Message, Catch::Matchers::ContainsSubstring("bnetserver"));
}

TEST_CASE("Terminating a launcher session names the session and the reason", "[admin][bnet]")
{
    Request quoted = RequestOf(WithContext(R"("terminateLauncherSession":{"sessionId":"18446744073709551615","reason":"lost laptop"})"));
    CHECK(quoted.Terminate.SessionId == 18446744073709551615ull);
    CHECK(quoted.Terminate.Reason == "lost laptop");

    Request number = RequestOf(WithContext(R"("terminate_launcher_session":{"session_id":12,"reason":"x"})"));
    CHECK(number.Terminate.SessionId == 12);
}

TEST_CASE("Terminating a launcher session needs a session id and a reason of at most 255 bytes", "[admin][bnet]")
{
    CHECK(RejectionOf(WithContext(R"("terminateLauncherSession":{"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(WithContext(R"("terminateLauncherSession":{"sessionId":"0","reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(WithContext(R"("terminateLauncherSession":{"sessionId":"-1","reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(WithContext(R"("terminateLauncherSession":{"sessionId":"12"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(WithContext(R"("terminateLauncherSession":{"sessionId":"12","reason":""})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(WithContext(R"("terminateLauncherSession":{"sessionId":"12","reason":7})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(WithContext(R"("terminateLauncherSession":{"sessionId":"12","reason":")" + std::string(256, 'x') + R"("})")).Code == RejectionCode::InvalidRequest);
    CHECK(RequestOf(WithContext(R"("terminateLauncherSession":{"sessionId":"12","reason":")" + std::string(255, 'x') + R"("})")).Terminate.Reason.size() == 255);
}

TEST_CASE("A reason of only whitespace is no reason, and the reason is stored without surrounding whitespace", "[admin][bnet]")
{
    CHECK(RejectionOf(WithContext(R"("terminateLauncherSession":{"sessionId":"12","reason":" \t\r\n "})")).Code == RejectionCode::InvalidRequest);
    CHECK(RequestOf(WithContext(R"("terminateLauncherSession":{"sessionId":"12","reason":"  lost laptop\n"})")).Terminate.Reason == "lost laptop");
    CHECK(RequestOf(WithContext(R"("terminateLauncherSession":{"sessionId":"12","reason":"  )" + std::string(255, 'x') + R"(  "})")).Terminate.Reason.size() == 255);
}

TEST_CASE("Updating a realmlist entry names the realm, its settings and the reason", "[admin][bnet]")
{
    Request request = RequestOf(UpdateWith(R"("realmId":2,)" + ValidSettings + R"(,"reason":"move to the new host")"));
    CHECK(request.Update.RealmId == 2);
    CHECK(request.Update.Settings.Name == "Forever");
    CHECK(request.Update.Settings.Address == "realm.example.org");
    CHECK(request.Update.Settings.LocalAddress == "10.0.0.5");
    CHECK(request.Update.Settings.Port == 8085);
    CHECK(request.Update.Settings.Type == 4);
    CHECK(request.Update.Settings.Flags == 32);
    CHECK(request.Update.Settings.Timezone == 8);
    CHECK(request.Update.Settings.AllowedSecurityLevel == 1);
    CHECK(request.Update.Settings.Build == 66837);
    CHECK(request.Update.Reason == "move to the new host");

    Request protoNames = RequestOf(WithContext(R"("update_realmlist_entry":{"realm_id":"3","settings":{"name":"  Test Realm ","address":"::1",)"
        R"("local_address":"127.0.0.1","port":"8086","allowed_security_level":3,"build":"66837"},"reason":" x\n"})"));
    CHECK(protoNames.Update.RealmId == 3);
    CHECK(protoNames.Update.Settings.Name == "Test Realm");
    CHECK(protoNames.Update.Settings.Address == "::1");
    CHECK(protoNames.Update.Settings.Port == 8086);
    CHECK(protoNames.Update.Settings.Type == 0);
    CHECK(protoNames.Update.Settings.Flags == 0);
    CHECK(protoNames.Update.Settings.Timezone == 0);
    CHECK(protoNames.Update.Settings.AllowedSecurityLevel == 3);
    CHECK(protoNames.Update.Reason == "x");
}

TEST_CASE("Updating a realmlist entry needs a realm, settings and a reason of at most 255 bytes", "[admin][bnet]")
{
    CHECK(UpdateRejected(ValidSettings + R"(,"reason":"x")"));
    CHECK(UpdateRejected(R"("realmId":0,)" + ValidSettings + R"(,"reason":"x")"));
    CHECK(UpdateRejected(R"("realmId":2,"reason":"x")"));
    CHECK(UpdateRejected(R"("realmId":2,"settings":7,"reason":"x")"));
    CHECK(UpdateRejected(R"("realmId":2,)" + ValidSettings));
    CHECK(UpdateRejected(R"("realmId":2,)" + ValidSettings + R"(,"reason":"  ")"));
    CHECK(UpdateRejected(R"("realmId":2,)" + ValidSettings + R"(,"reason":")" + std::string(256, 'x') + "\""));
    CHECK(RequestOf(UpdateWith(R"("realmId":2,)" + ValidSettings + R"(,"reason":")" + std::string(255, 'x') + "\"")).Update.Reason.size() == 255);
}

TEST_CASE("A realmlist entry keeps to what the realmlist table and the bnetserver can hold", "[admin][bnet]")
{
    CHECK(SettingRejected("name", R"(" ")"));
    CHECK(SettingRejected("name", "\"" + std::string(33, 'n') + "\""));
    CHECK_FALSE(SettingRejected("name", "\"" + std::string(32, 'n') + "\""));
    CHECK_FALSE(SettingRejected("name", "\"Forever \xC3\xA4\xC3\xB6\xC3\xBC" + std::string(21, 'n') + "\""));
    CHECK(SettingRejected("name", "\"\xC3\x28\""));
    CHECK(SettingRejected("address", R"("")"));
    CHECK(SettingRejected("address", R"("realm example")"));
    CHECK(SettingRejected("address", R"("a';DROP")"));
    CHECK(SettingRejected("address", "\"" + std::string(256, 'a') + "\""));
    CHECK_FALSE(SettingRejected("address", "\"" + std::string(255, 'a') + "\""));
    CHECK_FALSE(SettingRejected("address", R"("2001:db8::1")"));
    CHECK(SettingRejected("localAddress", R"("")"));
    CHECK(SettingRejected("port", "0"));
    CHECK(SettingRejected("port", "65536"));
    CHECK_FALSE(SettingRejected("port", "65535"));
    CHECK(SettingRejected("type", "2"));
    CHECK(SettingRejected("type", "14"));
    for (char const* type : { "0", "1", "4", "6", "8", "16" })
        CHECK_FALSE(SettingRejected("type", type));
    CHECK(SettingRejected("flags", "256"));
    CHECK_FALSE(SettingRejected("flags", "255"));
    CHECK(SettingRejected("timezone", "256"));
    CHECK(SettingRejected("allowedSecurityLevel", "4"));
    CHECK_FALSE(SettingRejected("allowedSecurityLevel", "3"));
    CHECK(SettingRejected("build", "0"));
}

TEST_CASE("Updating a realmlist entry needs the realm edit permission", "[admin][bnet]")
{
    CHECK(RequiredPermission(Operation::UpdateRealmlistEntry) == rbac::RBAC_PERM_ADMIN_REALM_EDIT);
    CHECK_FALSE(CheckPermission(Operation::UpdateRealmlistEntry, RealmEditor).has_value());
    Optional<Rejection> denied = CheckPermission(Operation::UpdateRealmlistEntry, Sanctioner);
    REQUIRE(denied.has_value());
    CHECK(denied->Code == RejectionCode::PermissionDenied);
    CHECK(denied->RequiredPermission == 1105);
}

TEST_CASE("Reading bnetserver state needs the server view permission", "[admin][bnet]")
{
    for (Operation op : { Operation::Status, Operation::ListConnections, Operation::ListLauncherSessions, Operation::ListLoginLocks, Operation::RealmlistState })
    {
        CHECK(RequiredPermission(op) == rbac::RBAC_PERM_ADMIN_SERVER_VIEW);
        CHECK_FALSE(CheckPermission(op, Viewer).has_value());
        Optional<Rejection> denied = CheckPermission(op, { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN });
        REQUIRE(denied.has_value());
        CHECK(denied->Code == RejectionCode::PermissionDenied);
        CHECK(denied->RequiredPermission == 1102);
    }
}

TEST_CASE("Terminating a launcher session needs the sanction permission", "[admin][bnet]")
{
    CHECK(RequiredPermission(Operation::TerminateLauncherSession) == rbac::RBAC_PERM_ADMIN_SANCTION);
    CHECK_FALSE(CheckPermission(Operation::TerminateLauncherSession, Sanctioner).has_value());
    Optional<Rejection> denied = CheckPermission(Operation::TerminateLauncherSession, Viewer);
    REQUIRE(denied.has_value());
    CHECK(denied->RequiredPermission == 1111);
}

TEST_CASE("The permission ids of the bnetserver admin API are the RBAC ids", "[admin][bnet]")
{
    CHECK(Permission::ServerView == rbac::RBAC_PERM_ADMIN_SERVER_VIEW);
    CHECK(Permission::ViewSensitive == rbac::RBAC_PERM_ADMIN_CHAR_VIEW_SENSITIVE);
    CHECK(Permission::Sanction == rbac::RBAC_PERM_ADMIN_SANCTION);
    CHECK(Permission::RealmEdit == rbac::RBAC_PERM_ADMIN_REALM_EDIT);
}

TEST_CASE("IP addresses are shown only to operators who may view sensitive data", "[admin][bnet]")
{
    CHECK(MayViewIpAddresses(SensitiveViewer));
    CHECK_FALSE(MayViewIpAddresses(Viewer));
}

TEST_CASE("Hiding IP addresses blanks every address and keeps the rest", "[admin][bnet]")
{
    Response connections{ .RequestId = "r", .Result = ListConnectionsResponse{ .Connections = {
        Connection{ .SessionId = 3, .Ip = "203.0.113.9", .ViaGateway = false, .Authenticated = true, .BattlenetAccountId = 5, .BattlenetAccount = "a@b.c", .ConnectedAtUnix = 100 } } } };
    HideIpAddresses(connections);
    Connection const& connection = std::get<ListConnectionsResponse>(connections.Result).Connections.at(0);
    CHECK(connection.Ip.empty());
    CHECK(connection.SessionId == 3);
    CHECK(connection.BattlenetAccount == "a@b.c");

    Response sessions{ .RequestId = "r", .Result = ListLauncherSessionsResponse{ .Sessions = { LauncherSession{ .SessionId = 9, .Ip = "198.51.100.1" } } } };
    HideIpAddresses(sessions);
    CHECK(std::get<ListLauncherSessionsResponse>(sessions.Result).Sessions.at(0).Ip.empty());
    CHECK(std::get<ListLauncherSessionsResponse>(sessions.Result).Sessions.at(0).SessionId == 9);

    Response locks{ .RequestId = "r", .Result = ListLoginLocksResponse{
        .IpBans = { IpBan{ .Ip = "192.0.2.7", .Reason = "spam" } },
        .AccountLocks = { AccountLock{ .BattlenetAccountId = 4, .LockedToIp = true, .LastIp = "192.0.2.8", .LockCountry = "DE" } } } };
    HideIpAddresses(locks);
    ListLoginLocksResponse const& hidden = std::get<ListLoginLocksResponse>(locks.Result);
    CHECK(hidden.IpBans.at(0).Ip.empty());
    CHECK(hidden.IpBans.at(0).Reason == "spam");
    CHECK(hidden.AccountLocks.at(0).LastIp.empty());
    CHECK(hidden.AccountLocks.at(0).LockCountry == "DE");
}

TEST_CASE("A launcher tunnel connection comes from 127.77.a.b with a of at least 100", "[admin][bnet]")
{
    auto tunnel = [](char const* address) { return IsGatewayTunnelAddress(boost::asio::ip::make_address(address)); };
    CHECK(tunnel("127.77.100.2"));
    CHECK(tunnel("127.77.255.255"));
    CHECK_FALSE(tunnel("127.77.99.2"));
    CHECK_FALSE(tunnel("127.0.0.1"));
    CHECK_FALSE(tunnel("10.77.100.2"));
    CHECK_FALSE(tunnel("::1"));
}

TEST_CASE("A ban whose unban date equals its ban date is permanent and is written with unban time 0", "[admin][bnet]")
{
    CHECK(UnbanAtUnixOf(1700000000, 1700000000) == 0);
    CHECK(UnbanAtUnixOf(1700000000, 1700000600) == 1700000600);

    rapidjson::Document document = Parse(ToJson(Response{ .RequestId = "r", .Result = ListLoginLocksResponse{
        .AccountBans = { AccountBan{ .BannedAtUnix = 1700000000, .UnbanAtUnix = UnbanAtUnixOf(1700000000, 1700000000) } },
        .IpBans = { IpBan{ .BannedAtUnix = 1700000000, .UnbanAtUnix = UnbanAtUnixOf(1700000000, 1700000000) } } } }));
    CHECK(std::string(document["listLoginLocks"]["accountBans"][0]["unbanAtUnix"].GetString()) == "0");
    CHECK(std::string(document["listLoginLocks"]["ipBans"][0]["unbanAtUnix"].GetString()) == "0");
}

TEST_CASE("A ban is automatic when the wrong password autoban wrote it", "[admin][bnet]")
{
    CHECK(IsAutomaticBanReason("Failed login autoban"));
    CHECK_FALSE(IsAutomaticBanReason("cheating"));
}

TEST_CASE("The bnetserver status counts connections, authenticated ones and launcher tunnels", "[admin][bnet]")
{
    std::vector<Connection> connections =
    {
        { .Ip = "203.0.113.1", .ViaGateway = false, .Authenticated = true },
        { .Ip = "127.77.100.3", .ViaGateway = true, .Authenticated = true },
        { .Ip = "127.77.101.3", .ViaGateway = true, .Authenticated = false },
        { .Ip = "203.0.113.2", .ViaGateway = false, .Authenticated = false }
    };
    StatusResponse status;
    CountConnections(status, connections);
    CHECK(status.Connections == 4);
    CHECK(status.AuthenticatedConnections == 2);
    CHECK(status.GatewayTunnels == 2);
}

TEST_CASE("The bnetserver handshake answers with API version 1.1 and the build", "[admin][bnet]")
{
    rapidjson::Document document = Parse(ToJson(HandshakeResponse{ .ServerVersion = CurrentApiVersion, .ServerBuild = "ForeverCore rev. abc" }));
    CHECK(document["serverVersion"]["major"].GetUint() == 1);
    CHECK(document["serverVersion"]["minor"].GetUint() == 1);
    CHECK(std::string(document["serverBuild"].GetString()) == "ForeverCore rev. abc");
}

TEST_CASE("A bnetserver status answer writes 64-bit numbers as strings and the ban type as its enum name", "[admin][bnet]")
{
    StatusResponse status{ .UptimeSeconds = 61, .ServerVersion = "v", .Revision = "abc", .Connections = 4, .AuthenticatedConnections = 2,
        .GatewayTunnels = 1, .LauncherSessions = 3,
        .Limits = { .ConnectionsPerIp = 16, .RequestsPerSecond = 10, .IpsAtConnectionLimit = 1, .WrongPasswordMaxCount = 5,
            .WrongPasswordBan = WrongPasswordBanType::Account, .WrongPasswordBanSeconds = 600, .RegistrationsPerIpPerHour = 3 },
        .Realms = 2, .RealmsOffline = 1, .RealmlistUpdatedAtUnix = 1764600000, .RealmlistUpdateIntervalSeconds = 10 };

    rapidjson::Document document = Parse(ToJson(Response{ .RequestId = "req-3", .Result = status }));
    CHECK(std::string(document["requestId"].GetString()) == "req-3");
    rapidjson::Value const& body = document["status"];
    CHECK(body["uptimeSeconds"].GetUint() == 61);
    CHECK(body["gatewayTunnels"].GetUint() == 1);
    CHECK(std::string(body["realmlistUpdatedAtUnix"].GetString()) == "1764600000");
    CHECK(std::string(body["rateLimits"]["wrongPasswordBanType"].GetString()) == "WRONG_PASSWORD_BAN_TYPE_ACCOUNT");
    CHECK(body["rateLimits"]["registrationsPerIpPerHour"].GetUint() == 3);
}

TEST_CASE("A launcher session answer writes its 64-bit id as a string", "[admin][bnet]")
{
    rapidjson::Document document = Parse(ToJson(Response{ .RequestId = "r", .Result = ListLauncherSessionsResponse{ .Sessions = {
        LauncherSession{ .SessionId = 77, .BattlenetAccountId = 5, .BattlenetAccount = "a@b.c", .CreatedAtUnix = 1, .LastUsedAtUnix = 2, .ExpiresAtUnix = 3, .Ip = "" } } } }));
    rapidjson::Value const& session = document["listLauncherSessions"]["sessions"][0];
    CHECK(std::string(session["sessionId"].GetString()) == "77");
    CHECK(std::string(session["expiresAtUnix"].GetString()) == "3");
    CHECK(session["battlenetAccountId"].GetUint() == 5);
}

TEST_CASE("Empty lists are written as empty arrays", "[admin][bnet]")
{
    rapidjson::Document document = Parse(ToJson(Response{ .RequestId = "r", .Result = ListLoginLocksResponse{} }));
    CHECK(document["listLoginLocks"]["failedLogins"].IsArray());
    CHECK(document["listLoginLocks"]["accountBans"].Empty());
}

TEST_CASE("A bnetserver rejection is written like a worldserver rejection and mapped to the same HTTP status", "[admin][bnet]")
{
    Response denied = Reject("req-5", RejectionCode::PermissionDenied, "no");
    rapidjson::Document document = Parse(ToJson(denied));
    CHECK(std::string(document["rejection"]["code"].GetString()) == "REJECTION_CODE_PERMISSION_DENIED");
    CHECK(HttpStatusFor(denied) == 403);
    CHECK(HttpStatusFor(Reject("r", RejectionCode::InvalidRequest, "")) == 400);
    CHECK(HttpStatusFor(Reject("r", RejectionCode::UnknownOperation, "")) == 400);
    CHECK(HttpStatusFor(Reject("r", RejectionCode::Unavailable, "")) == 503);
    CHECK(HttpStatusFor(Reject("r", RejectionCode::Internal, "")) == 500);
    CHECK(HttpStatusFor(Response{ .RequestId = "r", .Result = RealmlistStateResponse{} }) == 200);
}

namespace
{
std::string ReadProto(char const* path)
{
    std::ifstream file(std::string(TC_SOURCE_DIR "/src/server/game/Admin/proto/forevercore/admin/") + path);
    REQUIRE(file.is_open());
    std::stringstream text;
    text << file.rdbuf();
    return text.str();
}

std::string ProtoBlock(std::string const& proto, std::string const& kind, std::string const& name)
{
    std::smatch match;
    REQUIRE(std::regex_search(proto, match, std::regex(kind + " " + name + " \\{([^}]*)\\}")));
    return match[1].str();
}

std::vector<std::string> ProtoJsonNames(std::string const& block)
{
    std::vector<std::string> names;
    std::regex field(R"((\w+)\s*=\s*\d+\s*;)");
    for (auto it = std::sregex_iterator(block.begin(), block.end(), field); it != std::sregex_iterator(); ++it)
    {
        std::string jsonName;
        bool upper = false;
        for (char c : (*it)[1].str())
        {
            if (c == '_')
                upper = true;
            else
            {
                jsonName += upper ? char(std::toupper(c)) : c;
                upper = false;
            }
        }
        names.push_back(jsonName);
    }
    return names;
}

std::vector<std::string> JsonKeys(rapidjson::Value const& object)
{
    std::vector<std::string> keys;
    for (auto const& member : object.GetObject())
        keys.emplace_back(member.name.GetString());
    return keys;
}
}

TEST_CASE("The JSON written for each bnetserver message matches the field names of bnet_admin_api.proto", "[admin][bnet]")
{
    std::string proto = ReadProto("bnet/v1/bnet_admin_api.proto");
    std::string common = ReadProto("v1/admin_api.proto");
    auto names = [&](char const* message) { return ProtoJsonNames(ProtoBlock(proto, "message", message)); };

    std::vector<std::string> responseFields = names("BnetAdminResponse");
    REQUIRE(responseFields.size() == 9);
    std::vector<std::string> requestFields = names("BnetAdminRequest");
    REQUIRE(requestFields.size() == 8);

    auto check = [&](Response const& response, std::size_t field, char const* message)
    {
        rapidjson::Document document = Parse(ToJson(response));
        CHECK(JsonKeys(document) == std::vector<std::string>{ responseFields[0], responseFields[field] });
        CHECK(JsonKeys(document[responseFields[field].c_str()]) == names(message));
        return document;
    };

    rapidjson::Document rejection = Parse(ToJson(Reject("r", RejectionCode::Internal, "x")));
    CHECK(JsonKeys(rejection) == std::vector<std::string>{ responseFields[0], responseFields[1] });
    CHECK(JsonKeys(rejection["rejection"]) == ProtoJsonNames(ProtoBlock(common, "message", "Rejection")));

    rapidjson::Document status = check(Response{ .RequestId = "r", .Result = StatusResponse{} }, 2, "BnetStatusResponse");
    CHECK(JsonKeys(status["status"]["rateLimits"]) == names("RateLimits"));

    rapidjson::Document connections = check(Response{ .RequestId = "r", .Result = ListConnectionsResponse{ .Connections = { Connection{} } } }, 3, "ListConnectionsResponse");
    CHECK(JsonKeys(connections[responseFields[3].c_str()]["connections"][0]) == names("Connection"));

    rapidjson::Document sessions = check(Response{ .RequestId = "r", .Result = ListLauncherSessionsResponse{ .Sessions = { LauncherSession{} } } }, 4, "ListLauncherSessionsResponse");
    CHECK(JsonKeys(sessions[responseFields[4].c_str()]["sessions"][0]) == names("LauncherSession"));

    check(Response{ .RequestId = "r", .Result = TerminateLauncherSessionResponse{} }, 5, "TerminateLauncherSessionResponse");

    rapidjson::Document locks = check(Response{ .RequestId = "r", .Result = ListLoginLocksResponse{ .FailedLogins = { FailedLoginCount{} },
        .AccountBans = { AccountBan{} }, .IpBans = { IpBan{} }, .AccountLocks = { AccountLock{} } } }, 6, "ListLoginLocksResponse");
    rapidjson::Value const& lockBody = locks[responseFields[6].c_str()];
    CHECK(JsonKeys(lockBody["failedLogins"][0]) == names("FailedLogins"));
    CHECK(JsonKeys(lockBody["accountBans"][0]) == names("AccountBan"));
    CHECK(JsonKeys(lockBody["ipBans"][0]) == names("IpBan"));
    CHECK(JsonKeys(lockBody["accountLocks"][0]) == names("AccountLock"));

    rapidjson::Document realmlist = check(Response{ .RequestId = "r", .Result = RealmlistStateResponse{ .Realms = { RealmlistEntry{} } } }, 7, "RealmlistStateResponse");
    CHECK(JsonKeys(realmlist[responseFields[7].c_str()]["realms"][0]) == names("RealmlistEntry"));

    rapidjson::Document updated = check(Response{ .RequestId = "r", .Result = UpdateRealmlistEntryResponse{} }, 8, "UpdateRealmlistEntryResponse");
    CHECK(JsonKeys(updated[responseFields[8].c_str()]["before"]) == names("RealmlistEntry"));
    CHECK(JsonKeys(updated[responseFields[8].c_str()]["after"]) == names("RealmlistEntry"));
    CHECK(names("UpdateRealmlistEntryRequest") == std::vector<std::string>{ "realmId", "settings", "reason" });
    CHECK(names("RealmlistSettings") == std::vector<std::string>{ "name", "address", "localAddress", "port", "type", "flags", "timezone",
        "allowedSecurityLevel", "build" });

    rapidjson::Document handshake = Parse(ToJson(HandshakeResponse{}));
    CHECK(JsonKeys(handshake) == names("BnetHandshakeResponse"));

    for (std::size_t i = 1; i < requestFields.size(); ++i)
    {
        std::string body = requestFields[i] == "terminateLauncherSession" ? R"({"sessionId":"1","reason":"r"})"
            : requestFields[i] == "updateRealmlistEntry" ? R"({"realmId":2,)" + ValidSettings + R"(,"reason":"r"})" : "{}";
        CHECK(OperationName(RequestOf(WithContext("\"" + requestFields[i] + "\":" + body)).Op) == requestFields[i]);
    }
}

TEST_CASE("The wrong password ban types are written with the enum names of bnet_admin_api.proto", "[admin][bnet]")
{
    std::string block = ProtoBlock(ReadProto("bnet/v1/bnet_admin_api.proto"), "enum", "WrongPasswordBanType");
    for (WrongPasswordBanType type : { WrongPasswordBanType::Unspecified, WrongPasswordBanType::Ip, WrongPasswordBanType::Account })
    {
        rapidjson::Document document = Parse(ToJson(Response{ .RequestId = "r", .Result = StatusResponse{ .Limits = { .WrongPasswordBan = type } } }));
        std::string name = document["status"]["rateLimits"]["wrongPasswordBanType"].GetString();
        CHECK_THAT(block, Catch::Matchers::ContainsSubstring(name + " = " + std::to_string(uint32(type)) + ";"));
    }
}

TEST_CASE("The realmlist update results are written with the enum names of bnet_admin_api.proto", "[admin][bnet]")
{
    std::string block = ProtoBlock(ReadProto("bnet/v1/bnet_admin_api.proto"), "enum", "RealmlistUpdateResult");
    for (RealmlistUpdateResult result : { RealmlistUpdateResult::Unspecified, RealmlistUpdateResult::Updated, RealmlistUpdateResult::RealmNotFound,
        RealmlistUpdateResult::NameTaken, RealmlistUpdateResult::UnknownBuild, RealmlistUpdateResult::WriteFailed })
    {
        rapidjson::Document document = Parse(ToJson(Response{ .RequestId = "r", .Result = UpdateRealmlistEntryResponse{ .Result = result } }));
        std::string name = document["updateRealmlistEntry"]["result"].GetString();
        CHECK_THAT(block, Catch::Matchers::ContainsSubstring(name + " = " + std::to_string(uint32(result)) + ";"));
    }
}

TEST_CASE("The realmlist state lists each realm with its first address and marks the offline ones", "[admin][bnet]")
{
    auto realm = [](uint32 id, std::string name, uint8 legacyFlags, std::vector<std::string> addresses)
    {
        std::shared_ptr<Realm> created = std::make_shared<Realm>();
        created->Id = Battlenet::RealmHandle{ 1, 1, id };
        created->SetName(std::move(name));
        for (std::string const& address : addresses)
            created->Addresses.push_back(boost::asio::ip::make_address(address));
        created->Port = 8085;
        created->Build = 66837;
        created->Type = 4;
        created->Timezone = 8;
        created->LegacyFlags = legacyFlags;
        created->Population = 1.5f;
        return std::shared_ptr<Realm const>(created);
    };

    RealmlistStateResponse state = DescribeRealmlist({ realm(2, "Forever", 0x00, { "10.0.0.5", "192.168.1.5" }), realm(3, "Test", 0x02 | 0x20, { "10.0.0.6" }) },
        1767225600, 10);

    CHECK(state.UpdatedAtUnix == 1767225600);
    CHECK(state.UpdateIntervalSeconds == 10);
    REQUIRE(state.Realms.size() == 2);
    CHECK(state.Realms[0].RealmId == 2);
    CHECK(state.Realms[0].Name == "Forever");
    CHECK(state.Realms[0].Address == "10.0.0.5");
    CHECK(state.Realms[0].Port == 8085);
    CHECK(state.Realms[0].Build == 66837);
    CHECK(state.Realms[0].Flags == 0);
    CHECK_FALSE(state.Realms[0].Offline);
    CHECK(state.Realms[0].Type == 4);
    CHECK(state.Realms[0].Timezone == 8);
    CHECK(state.Realms[0].Population == 1.5f);
    CHECK(state.Realms[1].Flags == 0x22);
    CHECK(state.Realms[1].Offline);

    StatusResponse status;
    CountRealms(status, state);
    CHECK(status.Realms == 2);
    CHECK(status.RealmsOffline == 1);
    CHECK(status.RealmlistUpdatedAtUnix == 1767225600);
    CHECK(status.RealmlistUpdateIntervalSeconds == 10);
}

TEST_CASE("The realmlist state of a bnetserver that has not read the realmlist yet is empty", "[admin][bnet]")
{
    RealmlistStateResponse state = DescribeRealmlist({}, 0, 10);
    CHECK(state.Realms.empty());
    CHECK(state.UpdatedAtUnix == 0);

    StatusResponse status;
    CountRealms(status, state);
    CHECK(status.Realms == 0);
    CHECK(status.RealmsOffline == 0);
}

TEST_CASE("The realmlist state names every realmlist row, marks the ones the bnetserver lists and the offline ones, and the also accepted builds", "[admin][bnet]")
{
    auto listed = [](uint32 id)
    {
        std::shared_ptr<Realm> created = std::make_shared<Realm>();
        created->Id = Battlenet::RealmHandle{ 1, 1, id };
        return std::shared_ptr<Realm const>(created);
    };

    std::vector<RealmlistEntry> rows =
    {
        { .RealmId = 2, .Name = "Forever", .Address = "realm.example.org", .Port = 8085, .Build = 66837, .Flags = 0x20, .Type = 4, .Timezone = 8,
            .Population = 1.5f, .LocalAddress = "10.0.0.5", .AllowedSecurityLevel = 0 },
        { .RealmId = 3, .Name = "Test", .Address = "unresolvable.invalid", .Port = 8086, .Build = 66837, .Flags = 0x02, .LocalAddress = "127.0.0.1",
            .AllowedSecurityLevel = 3 }
    };

    RealmlistStateResponse state = DescribeRealmlistRows(std::move(rows), { listed(2), listed(9) }, 1767225600, 10, { 66838, 66900 });
    CHECK(state.UpdatedAtUnix == 1767225600);
    CHECK(state.UpdateIntervalSeconds == 10);
    CHECK(state.AlsoAcceptBuilds == std::vector<uint32>{ 66838, 66900 });
    REQUIRE(state.Realms.size() == 2);
    CHECK(state.Realms[0].Name == "Forever");
    CHECK(state.Realms[0].Address == "realm.example.org");
    CHECK(state.Realms[0].LocalAddress == "10.0.0.5");
    CHECK(state.Realms[0].Listed);
    CHECK_FALSE(state.Realms[0].Offline);
    CHECK_FALSE(state.Realms[1].Listed);
    CHECK(state.Realms[1].Offline);
    CHECK(state.Realms[1].AllowedSecurityLevel == 3);

    rapidjson::Document document = Parse(ToJson(Response{ .RequestId = "r", .Result = state }));
    rapidjson::Value const& body = document["realmlistState"];
    REQUIRE(body["alsoAcceptBuilds"].IsArray());
    CHECK(body["alsoAcceptBuilds"][1].GetUint() == 66900);
    CHECK(body["realms"][0]["listed"].GetBool());
    CHECK(std::string(body["realms"][0]["localAddress"].GetString()) == "10.0.0.5");
}

TEST_CASE("An updated realmlist entry is answered with the row before and after the change", "[admin][bnet]")
{
    UpdateRealmlistEntryResponse update{ .Result = RealmlistUpdateResult::Updated, .Before = { .RealmId = 2, .Name = "Old" },
        .After = { .RealmId = 2, .Name = "New", .Listed = true } };
    rapidjson::Document document = Parse(ToJson(Response{ .RequestId = "r", .Result = update }));
    rapidjson::Value const& body = document["updateRealmlistEntry"];
    CHECK(std::string(body["result"].GetString()) == "REALMLIST_UPDATE_RESULT_UPDATED");
    CHECK(std::string(body["before"]["name"].GetString()) == "Old");
    CHECK(std::string(body["after"]["name"].GetString()) == "New");
    CHECK(body["after"]["listed"].GetBool());
}

TEST_CASE("A realmlist entry the database did not write is answered as failed, never as updated", "[admin][bnet]")
{
    RealmlistEntry before{ .RealmId = 2, .Name = "Old", .Port = 8085 };
    RealmlistEntry after{ .RealmId = 2, .Name = "New", .Port = 8086, .Listed = true };

    UpdateRealmlistEntryResponse failed = RealmlistUpdateOutcome(false, before, { after });
    CHECK(failed.Result == RealmlistUpdateResult::WriteFailed);
    CHECK(failed.Before.Name == "Old");

    UpdateRealmlistEntryResponse vanished = RealmlistUpdateOutcome(true, before, {});
    CHECK(vanished.Result == RealmlistUpdateResult::WriteFailed);
    CHECK(vanished.Before.Name == "Old");

    UpdateRealmlistEntryResponse updated = RealmlistUpdateOutcome(true, before, { after });
    CHECK(updated.Result == RealmlistUpdateResult::Updated);
    CHECK(updated.Before.Name == "Old");
    CHECK(updated.After.Name == "New");
    CHECK(updated.After.Listed);

    rapidjson::Document document = Parse(ToJson(Response{ .RequestId = "r", .Result = failed }));
    CHECK(std::string(document["updateRealmlistEntry"]["result"].GetString()) == "REALMLIST_UPDATE_RESULT_WRITE_FAILED");
}

TEST_CASE("Only WrongPass.BanType 0 bans the account, every other value bans the address like the login does", "[admin][bnet]")
{
    CHECK(WrongPasswordBanFromConfig(BAN_ACCOUNT) == WrongPasswordBanType::Account);
    CHECK(WrongPasswordBanFromConfig(BAN_IP) == WrongPasswordBanType::Ip);
    CHECK(WrongPasswordBanFromConfig(0) == WrongPasswordBanType::Account);
    CHECK(WrongPasswordBanFromConfig(1) == WrongPasswordBanType::Ip);
    CHECK(WrongPasswordBanFromConfig(2) == WrongPasswordBanType::Ip);
    CHECK(WrongPasswordBanFromConfig(-1) == WrongPasswordBanType::Ip);
}

TEST_CASE("bnetserver.conf.dist describes WrongPass.BanType as the login applies it", "[admin][bnet]")
{
    std::ifstream file(TC_SOURCE_DIR "/src/server/bnetserver/bnetserver.conf.dist");
    REQUIRE(file.is_open());
    std::stringstream text;
    text << file.rdbuf();
    std::string conf = text.str();

    std::smatch block;
    REQUIRE(std::regex_search(conf, block, std::regex("#    WrongPass\\.BanType\n((?:#[^\n]*\n)*)\nWrongPass\\.BanType = (-?[0-9]+)\n")));
    std::string description = block[1].str();
    int32 shipped = std::stoi(block[2].str());

    std::regex value("([0-9]+) - \\(Ban (IP|Account)\\)");
    std::size_t documented = 0;
    for (std::sregex_iterator it(description.begin(), description.end(), value), end; it != end; ++it, ++documented)
    {
        WrongPasswordBanType expected = (*it)[2].str() == "IP" ? WrongPasswordBanType::Ip : WrongPasswordBanType::Account;
        CHECK(WrongPasswordBanFromConfig(std::stoi((*it)[1].str())) == expected);
    }
    CHECK(documented >= 2);

    std::smatch defaultLine;
    REQUIRE(std::regex_search(description, defaultLine, std::regex("Default: +(-?[0-9]+) - ")));
    CHECK(std::stoi(defaultLine[1].str()) == shipped);
    CHECK(WrongPasswordBanFromConfig(shipped) == WrongPasswordBanType::Ip);
}
