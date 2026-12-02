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

#include "AdminApi.h"
#include "Errors.h"
#include "RBAC.h"
#include <rapidjson/document.h>
#include <fstream>
#include <regex>
#include <sstream>

using namespace Trinity::Admin;

TEST_CASE("A ServerStatus request names its operator and request id", "[admin]")
{
    auto parsed = ParseAdminRequest(R"({"context":{"operatorAccountId":7,"requestId":"req-1"},"serverStatus":{}})");

    REQUIRE(std::holds_alternative<AdminRequest>(parsed));
    AdminRequest const& request = std::get<AdminRequest>(parsed);
    CHECK(request.Context.OperatorAccountId == 7);
    CHECK(request.Context.RequestId == "req-1");
    CHECK(request.Op == Operation::ServerStatus);
}

namespace
{
Rejection RejectionOf(std::string_view json)
{
    auto parsed = ParseAdminRequest(json);
    REQUIRE(std::holds_alternative<AdminResponse>(parsed));
    AdminResponse const& response = std::get<AdminResponse>(parsed);
    REQUIRE(std::holds_alternative<Rejection>(response.Result));
    return std::get<Rejection>(response.Result);
}
}

TEST_CASE("A ScheduleShutdown request carries its delay, whether it restarts and the reason", "[admin]")
{
    auto parsed = ParseAdminRequest(R"({"context":{"operatorAccountId":7,"requestId":"req-4"},)"
        R"("scheduleShutdown":{"delaySeconds":300,"restart":true,"reason":"update 71139"}})");

    REQUIRE(std::holds_alternative<AdminRequest>(parsed));
    AdminRequest const& request = std::get<AdminRequest>(parsed);
    CHECK(request.Op == Operation::ScheduleShutdown);
    CHECK(request.ScheduleShutdown.DelaySeconds == 300);
    CHECK(request.ScheduleShutdown.Restart);
    CHECK(request.ScheduleShutdown.Reason == "update 71139");
}

TEST_CASE("A body that is not JSON is an invalid request", "[admin]")
{
    CHECK(RejectionOf("{not json").Code == RejectionCode::InvalidRequest);
}

TEST_CASE("A request without a context is an invalid request", "[admin]")
{
    CHECK(RejectionOf(R"({"serverStatus":{}})").Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(R"([1,2])").Code == RejectionCode::InvalidRequest);
}

namespace
{
std::string ScheduleShutdownJson(std::string const& body)
{
    return R"({"context":{"operatorAccountId":7,"requestId":"r"},"scheduleShutdown":)" + body + "}";
}
}

TEST_CASE("A shutdown is scheduled between one second and one day ahead", "[admin]")
{
    CHECK(RejectionOf(ScheduleShutdownJson(R"({"delaySeconds":0,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(ScheduleShutdownJson(R"({"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(ScheduleShutdownJson(R"({"delaySeconds":86401,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(ScheduleShutdownJson(R"({"delaySeconds":-5,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(ScheduleShutdownJson(R"({"delaySeconds":"soon","reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(std::holds_alternative<AdminRequest>(ParseAdminRequest(ScheduleShutdownJson(R"({"delaySeconds":1})"))));
    CHECK(std::holds_alternative<AdminRequest>(ParseAdminRequest(ScheduleShutdownJson(R"({"delaySeconds":"86400"})"))));
}

TEST_CASE("A shutdown reason is at most 255 bytes of text", "[admin]")
{
    CHECK(RejectionOf(ScheduleShutdownJson(R"({"delaySeconds":60,"reason":")" + std::string(256, 'a') + R"("})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(ScheduleShutdownJson(R"({"delaySeconds":60,"reason":")" + std::string(128, 'a') + "\u00e4" + std::string(126, 'a') + R"("})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(ScheduleShutdownJson(R"({"delaySeconds":60,"reason":7})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(ScheduleShutdownJson(R"({"delaySeconds":60,"restart":"yes"})")).Code == RejectionCode::InvalidRequest);

    auto parsed = ParseAdminRequest(ScheduleShutdownJson(R"({"delaySeconds":60,"reason":")" + std::string(255, 'a') + R"("})"));
    REQUIRE(std::holds_alternative<AdminRequest>(parsed));
    CHECK(std::get<AdminRequest>(parsed).ScheduleShutdown.Reason.size() == 255);
    CHECK_FALSE(std::get<AdminRequest>(parsed).ScheduleShutdown.Restart);
}

TEST_CASE("A CancelShutdown request needs nothing but the context", "[admin]")
{
    auto parsed = ParseAdminRequest(R"({"context":{"operatorAccountId":7,"requestId":"r"},"cancel_shutdown":{}})");
    REQUIRE(std::holds_alternative<AdminRequest>(parsed));
    CHECK(std::get<AdminRequest>(parsed).Op == Operation::CancelShutdown);
}

TEST_CASE("A ListOnlinePlayers request needs nothing but the context", "[admin]")
{
    auto parsed = ParseAdminRequest(R"({"context":{"operatorAccountId":7,"requestId":"r"},"listOnlinePlayers":{}})");
    REQUIRE(std::holds_alternative<AdminRequest>(parsed));
    CHECK(std::get<AdminRequest>(parsed).Op == Operation::ListOnlinePlayers);

    auto protoNamed = ParseAdminRequest(R"({"context":{"operatorAccountId":7,"requestId":"r"},"list_online_players":{}})");
    REQUIRE(std::holds_alternative<AdminRequest>(protoNamed));
    CHECK(std::get<AdminRequest>(protoNamed).Op == Operation::ListOnlinePlayers);
}

namespace
{
std::string GetCharacterJson(std::string const& body)
{
    return R"({"context":{"operatorAccountId":7,"requestId":"r"},"getCharacter":)" + body + "}";
}
}

TEST_CASE("A GetCharacter request names the character by its guid, as a number or a quoted uint64", "[admin]")
{
    auto parsed = ParseAdminRequest(GetCharacterJson(R"({"guid":"18446744073709551615"})"));
    REQUIRE(std::holds_alternative<AdminRequest>(parsed));
    CHECK(std::get<AdminRequest>(parsed).Op == Operation::GetCharacter);
    CHECK(std::get<AdminRequest>(parsed).GetCharacter.Guid == 18446744073709551615ull);

    auto numeric = ParseAdminRequest(R"({"context":{"operatorAccountId":7,"requestId":"r"},"get_character":{"guid":42}})");
    REQUIRE(std::holds_alternative<AdminRequest>(numeric));
    CHECK(std::get<AdminRequest>(numeric).GetCharacter.Guid == 42);
}

TEST_CASE("A GetCharacter request without a positive guid is an invalid request", "[admin]")
{
    CHECK(RejectionOf(GetCharacterJson("{}")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(GetCharacterJson(R"({"guid":0})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(GetCharacterJson(R"({"guid":-1})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(GetCharacterJson(R"({"guid":"Thrall"})")).Code == RejectionCode::InvalidRequest);
}

namespace
{
std::string GetItemTooltipsJson(std::string const& body)
{
    return R"({"context":{"operatorAccountId":7,"requestId":"r"},"getItemTooltips":)" + body + "}";
}

std::string ItemIdList(uint32 count)
{
    std::string ids;
    for (uint32 id = 1; id <= count; ++id)
        ids += (ids.empty() ? "" : ",") + std::to_string(id);
    return R"({"itemIds":[)" + ids + "]}";
}
}

TEST_CASE("A GetItemTooltips request lists the item ids once each, in the order first asked", "[admin]")
{
    auto parsed = ParseAdminRequest(GetItemTooltipsJson(R"({"itemIds":[19019,"2589",19019,6948,2589]})"));
    REQUIRE(std::holds_alternative<AdminRequest>(parsed));
    AdminRequest const& request = std::get<AdminRequest>(parsed);
    CHECK(request.Op == Operation::GetItemTooltips);
    CHECK(request.GetItemTooltips.ItemIds == std::vector<uint32>{ 19019, 2589, 6948 });

    auto protoNamed = ParseAdminRequest(R"({"context":{"operatorAccountId":7,"requestId":"r"},"get_item_tooltips":{"item_ids":[25]}})");
    REQUIRE(std::holds_alternative<AdminRequest>(protoNamed));
    CHECK(std::get<AdminRequest>(protoNamed).GetItemTooltips.ItemIds == std::vector<uint32>{ 25 });
}

TEST_CASE("A GetItemTooltips request asks for 1 to 256 item ids", "[admin]")
{
    CHECK(RejectionOf(GetItemTooltipsJson("{}")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(GetItemTooltipsJson(R"({"itemIds":[]})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(GetItemTooltipsJson(ItemIdList(257))).Code == RejectionCode::InvalidRequest);

    auto atLimit = ParseAdminRequest(GetItemTooltipsJson(ItemIdList(256)));
    REQUIRE(std::holds_alternative<AdminRequest>(atLimit));
    CHECK(std::get<AdminRequest>(atLimit).GetItemTooltips.ItemIds.size() == 256);
}

TEST_CASE("Item ids are unsigned 32-bit numbers in a list", "[admin]")
{
    CHECK(RejectionOf(GetItemTooltipsJson(R"({"itemIds":19019})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(GetItemTooltipsJson(R"({"itemIds":[-1]})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(GetItemTooltipsJson(R"({"itemIds":[4294967296]})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(GetItemTooltipsJson(R"({"itemIds":["Thunderfury"]})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(GetItemTooltipsJson(R"({"itemIds":[1.5]})")).Code == RejectionCode::InvalidRequest);
}

namespace
{
std::string SetAccountPermissionJson(std::string const& body)
{
    return R"({"context":{"operatorAccountId":7,"requestId":"r"},"setAccountPermission":)" + body + "}";
}
}

TEST_CASE("A SetAccountPermission request names the game account, the permission, the new state and the reason", "[admin]")
{
    auto parsed = ParseAdminRequest(SetAccountPermissionJson(
        R"({"gameAccountId":5,"permissionId":1193,"state":"ACCOUNT_PERMISSION_STATE_GRANTED","reason":"  promoted to senior GM  "})"));

    REQUIRE(std::holds_alternative<AdminRequest>(parsed));
    AdminRequest const& request = std::get<AdminRequest>(parsed);
    CHECK(request.Op == Operation::SetAccountPermission);
    CHECK(request.SetAccountPermission.GameAccountId == 5);
    CHECK(request.SetAccountPermission.PermissionId == 1193);
    CHECK(request.SetAccountPermission.State == AccountPermissionState::Granted);
    CHECK(request.SetAccountPermission.Reason == "promoted to senior GM");
}

TEST_CASE("A SetAccountPermission request takes proto field names and the state as enum name or number", "[admin]")
{
    auto denied = ParseAdminRequest(R"({"context":{"operatorAccountId":7,"requestId":"r"},"set_account_permission":)"
        R"({"game_account_id":"9","permission_id":1100,"state":2,"reason":"left the team"}})");
    REQUIRE(std::holds_alternative<AdminRequest>(denied));
    CHECK(std::get<AdminRequest>(denied).SetAccountPermission.GameAccountId == 9);
    CHECK(std::get<AdminRequest>(denied).SetAccountPermission.PermissionId == 1100);
    CHECK(std::get<AdminRequest>(denied).SetAccountPermission.State == AccountPermissionState::Denied);

    auto revoked = ParseAdminRequest(SetAccountPermissionJson(R"({"gameAccountId":9,"permissionId":1199,"state":"ACCOUNT_PERMISSION_STATE_REVOKED","reason":"x"})"));
    REQUIRE(std::holds_alternative<AdminRequest>(revoked));
    CHECK(std::get<AdminRequest>(revoked).SetAccountPermission.State == AccountPermissionState::Revoked);
}

TEST_CASE("A SetAccountPermission request names a real game account", "[admin]")
{
    CHECK(RejectionOf(SetAccountPermissionJson(R"({"permissionId":1193,"state":1,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(SetAccountPermissionJson(R"({"gameAccountId":0,"permissionId":1193,"state":1,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(SetAccountPermissionJson(R"({"gameAccountId":-5,"permissionId":1193,"state":1,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
}

TEST_CASE("An operator cannot change the permissions of their own game account", "[admin]")
{
    CHECK(RejectionOf(SetAccountPermissionJson(R"({"gameAccountId":7,"permissionId":1195,"state":1,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(SetAccountPermissionJson(R"({"gameAccountId":7,"permissionId":1102,"state":3,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
}

TEST_CASE("Only the admin permissions 1100 to 1199 can be set", "[admin]")
{
    CHECK(RejectionOf(SetAccountPermissionJson(R"({"gameAccountId":5,"state":1,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(SetAccountPermissionJson(R"({"gameAccountId":5,"permissionId":1099,"state":1,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(SetAccountPermissionJson(R"({"gameAccountId":5,"permissionId":1200,"state":1,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(SetAccountPermissionJson(R"({"gameAccountId":5,"permissionId":195,"state":1,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
}

TEST_CASE("A SetAccountPermission request grants, denies or revokes, nothing else", "[admin]")
{
    CHECK(RejectionOf(SetAccountPermissionJson(R"({"gameAccountId":5,"permissionId":1193,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(SetAccountPermissionJson(R"({"gameAccountId":5,"permissionId":1193,"state":0,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(SetAccountPermissionJson(R"({"gameAccountId":5,"permissionId":1193,"state":"ACCOUNT_PERMISSION_STATE_UNSPECIFIED","reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(SetAccountPermissionJson(R"({"gameAccountId":5,"permissionId":1193,"state":4,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(SetAccountPermissionJson(R"({"gameAccountId":5,"permissionId":1193,"state":"GRANTED","reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(SetAccountPermissionJson(R"({"gameAccountId":5,"permissionId":1193,"state":true,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
}

TEST_CASE("A permission change needs a reason of at most 255 bytes", "[admin]")
{
    CHECK(RejectionOf(SetAccountPermissionJson(R"({"gameAccountId":5,"permissionId":1193,"state":1})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(SetAccountPermissionJson(R"({"gameAccountId":5,"permissionId":1193,"state":1,"reason":""})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(SetAccountPermissionJson(R"({"gameAccountId":5,"permissionId":1193,"state":1,"reason":" \t\n "})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(SetAccountPermissionJson(R"({"gameAccountId":5,"permissionId":1193,"state":1,"reason":7})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(SetAccountPermissionJson(R"({"gameAccountId":5,"permissionId":1193,"state":1,"reason":")" + std::string(256, 'a') + R"("})")).Code == RejectionCode::InvalidRequest);

    auto atLimit = ParseAdminRequest(SetAccountPermissionJson(R"({"gameAccountId":5,"permissionId":1193,"state":1,"reason":" )" + std::string(255, 'a') + R"( "})"));
    REQUIRE(std::holds_alternative<AdminRequest>(atLimit));
    CHECK(std::get<AdminRequest>(atLimit).SetAccountPermission.Reason.size() == 255);
}

TEST_CASE("Setting an account permission needs the role management permission", "[admin]")
{
    std::set<uint32> roleManager = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_ROLES_MANAGE };
    std::set<uint32> everythingElse = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_SERVER_VIEW, rbac::RBAC_PERM_ADMIN_SERVER_CONTROL,
        rbac::RBAC_PERM_ADMIN_CHAR_VIEW_SENSITIVE, rbac::RBAC_PERM_ADMIN_CHAR_MODIFY, rbac::RBAC_PERM_ADMIN_AUDIT_VIEW };

    CHECK_FALSE(CheckPermission(Operation::SetAccountPermission, roleManager).has_value());
    Optional<Rejection> denied = CheckPermission(Operation::SetAccountPermission, everythingElse);
    REQUIRE(denied.has_value());
    CHECK(denied->Code == RejectionCode::PermissionDenied);
    CHECK(denied->RequiredPermission == 1116);
    CHECK(OperationName(Operation::SetAccountPermission) == "setAccountPermission");
}

TEST_CASE("A permission change answers the state before the change and whether a game session was refreshed", "[admin]")
{
    std::string json = ToJson(AdminResponse{ .RequestId = "req-8", .Result = SetAccountPermissionResponse{
        .PreviousState = AccountPermissionState::Denied, .SessionRefreshed = true } });

    CHECK(json == R"({"requestId":"req-8","setAccountPermission":{"previousState":"ACCOUNT_PERMISSION_STATE_DENIED","sessionRefreshed":true}})");
    CHECK(HttpStatusFor(AdminResponse{ .RequestId = "r", .Result = SetAccountPermissionResponse{} }) == 200);
}

TEST_CASE("A permission without an explicit row before the change was revoked", "[admin]")
{
    std::string json = ToJson(AdminResponse{ .RequestId = "r", .Result = SetAccountPermissionResponse{} });

    CHECK(json == R"({"requestId":"r","setAccountPermission":{"previousState":"ACCOUNT_PERMISSION_STATE_REVOKED","sessionRefreshed":false}})");
}

TEST_CASE("The operator must be a real account", "[admin]")
{
    CHECK(RejectionOf(R"({"context":{"requestId":"r"},"serverStatus":{}})").Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(R"({"context":{"operatorAccountId":0,"requestId":"r"},"serverStatus":{}})").Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(R"({"context":{"operatorAccountId":-3,"requestId":"r"},"serverStatus":{}})").Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(R"({"context":{"operatorAccountId":"seven","requestId":"r"},"serverStatus":{}})").Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(R"({"context":{"operatorAccountId":4294967296,"requestId":"r"},"serverStatus":{}})").Code == RejectionCode::InvalidRequest);
}

TEST_CASE("Proto field names and quoted numbers are read as the proto3 JSON mapping allows", "[admin]")
{
    auto parsed = ParseAdminRequest(R"({"context":{"operator_account_id":"42","request_id":"req-2"},"server_status":{}})");
    REQUIRE(std::holds_alternative<AdminRequest>(parsed));
    AdminRequest const& request = std::get<AdminRequest>(parsed);
    CHECK(request.Context.OperatorAccountId == 42);
    CHECK(request.Context.RequestId == "req-2");
    CHECK(request.Op == Operation::ServerStatus);
}

TEST_CASE("A request id is short and safe to log", "[admin]")
{
    CHECK(RejectionOf(R"({"context":{"operatorAccountId":7,"requestId":""},"serverStatus":{}})").Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(R"({"context":{"operatorAccountId":7,"requestId":"a b"},"serverStatus":{}})").Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(R"({"context":{"operatorAccountId":7,"requestId":"x\ny"},"serverStatus":{}})").Code == RejectionCode::InvalidRequest);
    std::string tooLong = R"({"context":{"operatorAccountId":7,"requestId":")" + std::string(65, 'a') + R"("},"serverStatus":{}})";
    CHECK(RejectionOf(tooLong).Code == RejectionCode::InvalidRequest);

    auto parsed = ParseAdminRequest(R"({"context":{"operatorAccountId":7,"requestId":")" + std::string(64, 'a') + R"("},"serverStatus":{}})");
    CHECK(std::holds_alternative<AdminRequest>(parsed));
    CHECK(std::holds_alternative<AdminRequest>(ParseAdminRequest(R"({"context":{"operatorAccountId":7,"requestId":"0f3c.A_b:c-9"},"serverStatus":{}})")));
}

TEST_CASE("A request without an operation is an invalid request", "[admin]")
{
    CHECK(RejectionOf(R"({"context":{"operatorAccountId":7,"requestId":"r"}})").Code == RejectionCode::InvalidRequest);
}

TEST_CASE("An operation this worldserver does not know is named in the rejection", "[admin]")
{
    auto parsed = ParseAdminRequest(R"({"context":{"operatorAccountId":7,"requestId":"req-9"},"kickPlayer":{"name":"Bob"}})");
    REQUIRE(std::holds_alternative<AdminResponse>(parsed));
    AdminResponse const& response = std::get<AdminResponse>(parsed);
    CHECK(response.RequestId == "req-9");
    REQUIRE(std::holds_alternative<Rejection>(response.Result));
    Rejection const& rejection = std::get<Rejection>(response.Result);
    CHECK(rejection.Code == RejectionCode::UnknownOperation);
    CHECK_THAT(rejection.Message, Catch::Matchers::ContainsSubstring("kickPlayer"));
}

TEST_CASE("A request carries exactly one operation, given as an object", "[admin]")
{
    CHECK(RejectionOf(R"({"context":{"operatorAccountId":7,"requestId":"r"},"serverStatus":{},"server_status":{}})").Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(R"({"context":{"operatorAccountId":7,"requestId":"r"},"serverStatus":true})").Code == RejectionCode::InvalidRequest);
}

TEST_CASE("Reading the server status needs the server view permission", "[admin]")
{
    std::set<uint32> viewer = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_SERVER_VIEW };
    CHECK_FALSE(CheckPermission(Operation::ServerStatus, viewer).has_value());
}

TEST_CASE("An operator without the server view permission is denied and told which permission is missing", "[admin]")
{
    std::set<uint32> panelOnly = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_SERVER_CONTROL };
    Optional<Rejection> denied = CheckPermission(Operation::ServerStatus, panelOnly);
    REQUIRE(denied.has_value());
    CHECK(denied->Code == RejectionCode::PermissionDenied);
    CHECK(denied->RequiredPermission == 1102);
}

TEST_CASE("Scheduling and cancelling a shutdown need the server control permission", "[admin]")
{
    std::set<uint32> controller = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_SERVER_VIEW, rbac::RBAC_PERM_ADMIN_SERVER_CONTROL };
    std::set<uint32> viewer = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_SERVER_VIEW };

    for (Operation op : { Operation::ScheduleShutdown, Operation::CancelShutdown })
    {
        CHECK_FALSE(CheckPermission(op, controller).has_value());
        Optional<Rejection> denied = CheckPermission(op, viewer);
        REQUIRE(denied.has_value());
        CHECK(denied->Code == RejectionCode::PermissionDenied);
        CHECK(denied->RequiredPermission == 1103);
    }
}

TEST_CASE("Listing players, reading a character and item tooltips need the character view permission", "[admin]")
{
    std::set<uint32> charViewer = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_CHAR_VIEW };
    std::set<uint32> serverOperator = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_SERVER_VIEW,
        rbac::RBAC_PERM_ADMIN_SERVER_CONTROL, rbac::RBAC_PERM_ADMIN_CHAR_VIEW_SENSITIVE };

    for (Operation op : { Operation::ListOnlinePlayers, Operation::GetCharacter, Operation::GetItemTooltips })
    {
        CHECK_FALSE(CheckPermission(op, charViewer).has_value());
        Optional<Rejection> denied = CheckPermission(op, serverOperator);
        REQUIRE(denied.has_value());
        CHECK(denied->Code == RejectionCode::PermissionDenied);
        CHECK(denied->RequiredPermission == 1106);
    }
}

TEST_CASE("The new operations are named as in the request", "[admin]")
{
    CHECK(OperationName(Operation::ListOnlinePlayers) == "listOnlinePlayers");
    CHECK(OperationName(Operation::GetCharacter) == "getCharacter");
    CHECK(OperationName(Operation::GetItemTooltips) == "getItemTooltips");
}

TEST_CASE("A scheduled shutdown answers how long is left and whether it restarts", "[admin]")
{
    std::string json = ToJson(AdminResponse{ .RequestId = "req-5", .Result = ScheduleShutdownResponse{ .ShutdownInSeconds = 300, .Restart = true } });

    CHECK(json == R"({"requestId":"req-5","scheduleShutdown":{"shutdownInSeconds":300,"restart":true}})");
}

TEST_CASE("A cancelled shutdown answers whether one was scheduled and how long it had left", "[admin]")
{
    std::string json = ToJson(AdminResponse{ .RequestId = "req-6", .Result = CancelShutdownResponse{ .WasScheduled = true, .SecondsLeft = 42 } });

    CHECK(json == R"({"requestId":"req-6","cancelShutdown":{"wasScheduled":true,"secondsLeft":42}})");
}

namespace
{
OnlinePlayer Thrall()
{
    OnlinePlayer player;
    player.Guid = 18446744073709551615ull;
    player.Name = "Thrall";
    player.AccountId = 7;
    player.Level = 60;
    player.Race = 2;
    player.ClassId = 7;
    player.Gender = 0;
    player.MapId = 1;
    player.MapName = "Kalimdor";
    player.ZoneId = 1637;
    player.ZoneName = "Orgrimmar";
    player.AreaId = 5170;
    player.AreaName = "Grommash Hold";
    player.InstanceId = 0;
    player.PositionX = 1920.5f;
    player.PositionY = -4139.25f;
    player.PositionZ = 40.625f;
    player.Orientation = 1.5f;
    player.GuildGuid = 12;
    player.GuildName = "Horde";
    player.GroupLeaderGuid = 42;
    player.GroupSize = 5;
    player.Money = 12345678901ull;
    player.TotalPlayedSeconds = 864000;
    player.LevelPlayedSeconds = 3600;
    player.LatencyMs = 48;
    return player;
}

constexpr char const* ThrallJson = R"({"guid":"18446744073709551615","name":"Thrall","accountId":7,"level":60,"race":2,"classId":7,"gender":0,)"
    R"("mapId":1,"mapName":"Kalimdor","zoneId":1637,"zoneName":"Orgrimmar","areaId":5170,"areaName":"Grommash Hold","instanceId":0,)"
    R"("positionX":1920.5,"positionY":-4139.25,"positionZ":40.625,"orientation":1.5,"guildGuid":"12","guildName":"Horde",)"
    R"("groupLeaderGuid":"42","groupSize":5,"money":"12345678901","totalPlayedSeconds":864000,"levelPlayedSeconds":3600,"latencyMs":48})";
}

TEST_CASE("The online players answer lists every player with position, guild, group, money and played time", "[admin]")
{
    std::string json = ToJson(AdminResponse{ .RequestId = "req-8", .Result = ListOnlinePlayersResponse{ .Players = { Thrall() } } });

    CHECK(json == std::string(R"({"requestId":"req-8","listOnlinePlayers":{"players":[)") + ThrallJson + "]}}");
    CHECK(ToJson(AdminResponse{ .RequestId = "r", .Result = ListOnlinePlayersResponse{} }) == R"({"requestId":"r","listOnlinePlayers":{"players":[]}})");
}

TEST_CASE("A character answer carries the player only while the character is online", "[admin]")
{
    std::string online = ToJson(AdminResponse{ .RequestId = "req-9", .Result = GetCharacterResponse{ .Player = Thrall() } });
    CHECK(online == std::string(R"({"requestId":"req-9","getCharacter":{"online":true,"player":)") + ThrallJson + "}}");

    std::string offline = ToJson(AdminResponse{ .RequestId = "req-9", .Result = GetCharacterResponse{} });
    CHECK(offline == R"({"requestId":"req-9","getCharacter":{"online":false}})");
}

TEST_CASE("An item tooltips answer lists the known items with stats and spells and names the unknown ids", "[admin]")
{
    ItemTooltip thunderfury;
    thunderfury.ItemId = 19019;
    thunderfury.Name = "Thunderfury, Blessed Blade of the Windseeker";
    thunderfury.Quality = 5;
    thunderfury.ItemLevel = 80;
    thunderfury.RequiredLevel = 60;
    thunderfury.ItemClass = 2;
    thunderfury.ItemSubclass = 7;
    thunderfury.InventoryType = 13;
    thunderfury.Bonding = 1;
    thunderfury.Armor = 0;
    thunderfury.DamageMin = 44.0f;
    thunderfury.DamageMax = 115.0f;
    thunderfury.DelayMs = 1900;
    thunderfury.Stats = { { .Type = 3, .Value = 5 }, { .Type = 7, .Value = 8 } };
    thunderfury.Spells = { { .SpellId = 21992, .Trigger = 2, .Description = "" } };
    thunderfury.MaxDurability = 125;
    thunderfury.ContainerSlots = 0;
    thunderfury.MaxStack = 1;
    thunderfury.SellPrice = 255355;
    thunderfury.AllowableClass = -1;
    thunderfury.Description = "";
    thunderfury.IconFileDataId = 135349;

    std::string json = ToJson(AdminResponse{ .RequestId = "req-10", .Result = GetItemTooltipsResponse{ .Items = { thunderfury }, .UnknownItemIds = { 999999, 4 } } });

    CHECK(json == R"({"requestId":"req-10","getItemTooltips":{"items":[{"itemId":19019,"name":"Thunderfury, Blessed Blade of the Windseeker",)"
        R"("quality":5,"itemLevel":80,"requiredLevel":60,"itemClass":2,"itemSubclass":7,"inventoryType":13,"bonding":1,"armor":0,)"
        R"("damageMin":44.0,"damageMax":115.0,"delayMs":1900,"stats":[{"type":3,"value":5},{"type":7,"value":8}],)"
        R"("spells":[{"spellId":21992,"trigger":2,"description":""}],"maxDurability":125,"containerSlots":0,"maxStack":1,)"
        R"("sellPrice":"255355","allowableClass":-1,"description":"","iconFileDataId":135349}],"unknownItemIds":[999999,4]}})");
}

TEST_CASE("A server status answer is written with the proto3 JSON field names", "[admin]")
{
    ServerStatusResponse status;
    status.UptimeSeconds = 3600;
    status.PlayersOnline = 12;
    status.PlayersOnlineMax = 40;
    status.PlayersQueued = 1;
    status.UpdateDiffAvgMs = 9;
    status.UpdateDiffMaxMs = 51;
    status.MapsLoaded = 4;
    status.InstancesLoaded = 2;
    status.Build = 61582;
    status.Ruleset = "classic";
    status.Revision = "36dd67c79c";
    status.ServerVersion = "TrinityCore rev. 36dd67c79c";
    status.RealmId = 1;
    status.ShuttingDown = true;
    status.ShutdownInSeconds = 300;

    std::string json = ToJson(AdminResponse{ .RequestId = "req-1", .Result = status });

    CHECK(json == R"({"requestId":"req-1","serverStatus":{"uptimeSeconds":3600,"playersOnline":12,"playersOnlineMax":40,"playersQueued":1,)"
        R"("updateDiffAvgMs":9,"updateDiffMaxMs":51,"mapsLoaded":4,"instancesLoaded":2,"build":61582,"ruleset":"classic",)"
        R"("revision":"36dd67c79c","serverVersion":"TrinityCore rev. 36dd67c79c","realmId":1,"shuttingDown":true,"shutdownInSeconds":300}})");
}

TEST_CASE("A rejection is written with its code as the proto enum name", "[admin]")
{
    Rejection rejection{ .Code = RejectionCode::PermissionDenied, .Message = "no", .RequiredPermission = 1102 };
    std::string json = ToJson(AdminResponse{ .RequestId = "req-3", .Result = rejection });

    CHECK(json == R"({"requestId":"req-3","rejection":{"code":"REJECTION_CODE_PERMISSION_DENIED","message":"no","requiredPermission":1102}})");
}

TEST_CASE("The handshake answers with API version 1.4, the build and the realm", "[admin]")
{
    std::string json = ToJson(HandshakeResponse{ .ServerVersion = CurrentApiVersion, .ServerBuild = "TrinityCore rev. 36dd67c79c", .RealmId = 2 });

    CHECK(json == R"({"serverVersion":{"major":1,"minor":4},"serverBuild":"TrinityCore rev. 36dd67c79c","realmId":2})");
}

TEST_CASE("A player login event names the character, its account and the new player count", "[admin]")
{
    Event event{ .RealmId = 2, .OccurredAtUnix = 1796022000, .Kind = PlayerLoginEvent{ .CharacterGuid = 18446744073709551615ull,
        .CharacterName = "Thrall", .AccountId = 7, .PlayersOnline = 13 } };

    CHECK(ToJson(event) == R"({"realmId":2,"occurredAtUnix":"1796022000","playerLogin":{"characterGuid":"18446744073709551615",)"
        R"("characterName":"Thrall","accountId":7,"playersOnline":13}})");
}

TEST_CASE("A player logout event names the character, its account and the new player count", "[admin]")
{
    Event event{ .RealmId = 1, .OccurredAtUnix = 1796022060, .Kind = PlayerLogoutEvent{ .CharacterGuid = 42,
        .CharacterName = "Jaina", .AccountId = 9, .PlayersOnline = 12 } };

    CHECK(ToJson(event) == R"({"realmId":1,"occurredAtUnix":"1796022060","playerLogout":{"characterGuid":"42",)"
        R"("characterName":"Jaina","accountId":9,"playersOnline":12}})");
}

TEST_CASE("A shutdown countdown event says how long is left, whether it is a restart and why", "[admin]")
{
    Event event{ .RealmId = 1, .OccurredAtUnix = 1796022000, .Kind = ShutdownCountdownEvent{ .SecondsLeft = 300, .Restart = true,
        .Reason = "update \"71139\"" } };

    CHECK(ToJson(event) == R"({"realmId":1,"occurredAtUnix":"1796022000","shutdownCountdown":{"secondsLeft":300,"restart":true,)"
        R"("reason":"update \"71139\""}})");
}

TEST_CASE("A shutdown cancelled event carries nothing but its kind", "[admin]")
{
    Event event{ .RealmId = 1, .OccurredAtUnix = 1796022000, .Kind = ShutdownCancelledEvent{} };

    CHECK(ToJson(event) == R"({"realmId":1,"occurredAtUnix":"1796022000","shutdownCancelled":{}})");
}

TEST_CASE("The HTTP status follows the outcome", "[admin]")
{
    auto rejected = [](RejectionCode code) { return AdminResponse{ .RequestId = "r", .Result = Rejection{ .Code = code } }; };

    CHECK(HttpStatusFor(AdminResponse{ .RequestId = "r", .Result = ServerStatusResponse{} }) == 200);
    CHECK(HttpStatusFor(AdminResponse{ .RequestId = "r", .Result = ScheduleShutdownResponse{} }) == 200);
    CHECK(HttpStatusFor(AdminResponse{ .RequestId = "r", .Result = CancelShutdownResponse{} }) == 200);
    CHECK(HttpStatusFor(AdminResponse{ .RequestId = "r", .Result = ListOnlinePlayersResponse{} }) == 200);
    CHECK(HttpStatusFor(AdminResponse{ .RequestId = "r", .Result = GetCharacterResponse{} }) == 200);
    CHECK(HttpStatusFor(AdminResponse{ .RequestId = "r", .Result = GetItemTooltipsResponse{} }) == 200);
    CHECK(HttpStatusFor(rejected(RejectionCode::InvalidRequest)) == 400);
    CHECK(HttpStatusFor(rejected(RejectionCode::UnknownOperation)) == 400);
    CHECK(HttpStatusFor(rejected(RejectionCode::PermissionDenied)) == 403);
    CHECK(HttpStatusFor(rejected(RejectionCode::Unavailable)) == 503);
    CHECK(HttpStatusFor(rejected(RejectionCode::Internal)) == 500);
}

TEST_CASE("Update diff average and maximum cover only the most recent ticks", "[admin]")
{
    UpdateDiffWindow window(3);
    CHECK(window.Average() == 0);
    CHECK(window.Max() == 0);

    window.Add(100);
    window.Add(10);
    window.Add(20);
    CHECK(window.Average() == 43);
    CHECK(window.Max() == 100);

    window.Add(30);
    CHECK(window.Average() == 20);
    CHECK(window.Max() == 30);
}

namespace
{
std::string ReadAdminProto()
{
    std::ifstream file(TC_SOURCE_DIR "/src/server/game/Admin/proto/forevercore/admin/v1/admin_api.proto");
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

TEST_CASE("The JSON written for each message matches the field names of admin_api.proto", "[admin]")
{
    std::string proto = ReadAdminProto();
    rapidjson::Document document;

    document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = ServerStatusResponse{} }).c_str());
    CHECK(JsonKeys(document["serverStatus"]) == ProtoJsonNames(ProtoBlock(proto, "message", "ServerStatusResponse")));

    document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = Rejection{} }).c_str());
    CHECK(JsonKeys(document["rejection"]) == ProtoJsonNames(ProtoBlock(proto, "message", "Rejection")));

    document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = ScheduleShutdownResponse{} }).c_str());
    CHECK(JsonKeys(document["scheduleShutdown"]) == ProtoJsonNames(ProtoBlock(proto, "message", "ScheduleShutdownResponse")));

    document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = CancelShutdownResponse{} }).c_str());
    CHECK(JsonKeys(document["cancelShutdown"]) == ProtoJsonNames(ProtoBlock(proto, "message", "CancelShutdownResponse")));

    document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = ListOnlinePlayersResponse{ .Players = { OnlinePlayer{} } } }).c_str());
    CHECK(JsonKeys(document["listOnlinePlayers"]) == ProtoJsonNames(ProtoBlock(proto, "message", "ListOnlinePlayersResponse")));
    CHECK(JsonKeys(document["listOnlinePlayers"]["players"][0]) == ProtoJsonNames(ProtoBlock(proto, "message", "OnlinePlayer")));

    document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = GetCharacterResponse{ .Player = OnlinePlayer{} } }).c_str());
    CHECK(JsonKeys(document["getCharacter"]) == ProtoJsonNames(ProtoBlock(proto, "message", "GetCharacterResponse")));

    ItemTooltip tooltip;
    tooltip.Stats = { ItemStat{} };
    tooltip.Spells = { ItemSpell{} };
    document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = GetItemTooltipsResponse{ .Items = { tooltip } } }).c_str());
    CHECK(JsonKeys(document["getItemTooltips"]) == ProtoJsonNames(ProtoBlock(proto, "message", "GetItemTooltipsResponse")));
    CHECK(JsonKeys(document["getItemTooltips"]["items"][0]) == ProtoJsonNames(ProtoBlock(proto, "message", "ItemTooltip")));
    CHECK(JsonKeys(document["getItemTooltips"]["items"][0]["stats"][0]) == ProtoJsonNames(ProtoBlock(proto, "message", "ItemStat")));
    CHECK(JsonKeys(document["getItemTooltips"]["items"][0]["spells"][0]) == ProtoJsonNames(ProtoBlock(proto, "message", "ItemSpell")));

    document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = SetAccountPermissionResponse{} }).c_str());
    CHECK(JsonKeys(document["setAccountPermission"]) == ProtoJsonNames(ProtoBlock(proto, "message", "SetAccountPermissionResponse")));

    document.Parse(ToJson(HandshakeResponse{}).c_str());
    CHECK(JsonKeys(document) == ProtoJsonNames(ProtoBlock(proto, "message", "HandshakeResponse")));
    CHECK(JsonKeys(document["serverVersion"]) == ProtoJsonNames(ProtoBlock(proto, "message", "ApiVersion")));
}

TEST_CASE("The JSON written for each event matches the field names of admin_api.proto", "[admin]")
{
    std::string proto = ReadAdminProto();
    std::vector<std::string> eventFields = ProtoJsonNames(ProtoBlock(proto, "message", "Event"));
    REQUIRE(eventFields.size() == 6);

    auto check = [&](Event const& event, std::size_t kindField, std::string const& message)
    {
        rapidjson::Document document;
        document.Parse(ToJson(event).c_str());
        CHECK(JsonKeys(document) == std::vector<std::string>{ eventFields[0], eventFields[1], eventFields[kindField] });
        CHECK(document[eventFields[1].c_str()].IsString());
        CHECK(JsonKeys(document[eventFields[kindField].c_str()]) == ProtoJsonNames(ProtoBlock(proto, "message", message)));
    };

    check(Event{ .Kind = PlayerLoginEvent{} }, 2, "PlayerLoginEvent");
    check(Event{ .Kind = PlayerLogoutEvent{} }, 3, "PlayerLogoutEvent");
    check(Event{ .Kind = ShutdownCountdownEvent{} }, 4, "ShutdownCountdownEvent");
    check(Event{ .Kind = ShutdownCancelledEvent{} }, 5, "ShutdownCancelledEvent");
}

TEST_CASE("Rejection codes are written with the enum names of admin_api.proto", "[admin]")
{
    std::string proto = ReadAdminProto();
    std::string block = ProtoBlock(proto, "enum", "RejectionCode");

    for (RejectionCode code : { RejectionCode::Unspecified, RejectionCode::InvalidRequest, RejectionCode::UnknownOperation,
        RejectionCode::PermissionDenied, RejectionCode::Unavailable, RejectionCode::Internal })
    {
        rapidjson::Document document;
        document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = Rejection{ .Code = code } }).c_str());
        std::string name = document["rejection"]["code"].GetString();
        CHECK_THAT(block, Catch::Matchers::ContainsSubstring(name + " = " + std::to_string(uint32(code)) + ";"));
    }
}

TEST_CASE("A rejected request still names its request id when that id is valid", "[admin]")
{
    auto parsed = ParseAdminRequest(R"({"context":{"operatorAccountId":0,"requestId":"req-7"},"serverStatus":{}})");
    REQUIRE(std::holds_alternative<AdminResponse>(parsed));
    CHECK(std::get<AdminResponse>(parsed).RequestId == "req-7");
}

TEST_CASE("Account permission states are written with the enum names of admin_api.proto", "[admin]")
{
    std::string proto = ReadAdminProto();
    std::string block = ProtoBlock(proto, "enum", "AccountPermissionState");

    for (AccountPermissionState state : { AccountPermissionState::Unspecified, AccountPermissionState::Granted, AccountPermissionState::Denied,
        AccountPermissionState::Revoked })
    {
        rapidjson::Document document;
        document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = SetAccountPermissionResponse{ .PreviousState = state } }).c_str());
        std::string name = document["setAccountPermission"]["previousState"].GetString();
        CHECK_THAT(block, Catch::Matchers::ContainsSubstring(name + " = " + std::to_string(uint32(state)) + ";"));
    }
}
