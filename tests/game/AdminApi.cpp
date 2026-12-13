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
#include "AdminCommandHandler.h"
#include "AdminQuests.h"
#include "AdminTemplates.h"
#include "AdminUnits.h"
#include "CreatureData.h"
#include "Errors.h"
#include "GameObjectData.h"
#include "RBAC.h"
#include "SpellAuraDefines.h"
#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>
#include <fstream>
#include <numeric>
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

TEST_CASE("A panel request checks the permissions loaded from the database, an addon request the ones it was granted", "[admin][security]")
{
    std::set<uint32> const loaded = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_SERVER_VIEW };
    uint32 loads = 0;
    auto load = [&]
    {
        ++loads;
        return loaded;
    };

    std::set<uint32> const panel = OperatorPermissions({}, load);
    CHECK(panel == loaded);
    CHECK(loads == 1);
    CHECK_FALSE(CheckPermission(Operation::ServerStatus, panel).has_value());

    std::set<uint32> const granted = { rbac::RBAC_PERM_ADMIN_ADDON_USE };
    CHECK(OperatorPermissions(granted, load) == granted);
    CHECK(loads == 1);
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

namespace
{
std::string GiveItemJson(std::string const& body)
{
    return R"({"context":{"operatorAccountId":7,"requestId":"r"},"giveItem":)" + body + "}";
}
}

TEST_CASE("A GiveItem request names the character, the item, how many and the reason", "[admin]")
{
    auto parsed = ParseAdminRequest(GiveItemJson(R"({"characterGuid":"42","itemId":19019,"count":3,"reason":"  ticket 1234  "})"));

    REQUIRE(std::holds_alternative<AdminRequest>(parsed));
    AdminRequest const& request = std::get<AdminRequest>(parsed);
    CHECK(request.Op == Operation::GiveItem);
    CHECK(request.GiveItem.CharacterGuid == 42);
    CHECK(request.GiveItem.ItemId == 19019);
    CHECK(request.GiveItem.Count == 3);
    CHECK(request.GiveItem.Reason == "ticket 1234");
}

TEST_CASE("A GiveItem request takes proto field names and has no upper limit on the count", "[admin]")
{
    auto parsed = ParseAdminRequest(R"({"context":{"operatorAccountId":7,"requestId":"r"},"give_item":)"
        R"({"character_guid":18446744073709551615,"item_id":"6948","count":4294967295,"reason":"x"}})");

    REQUIRE(std::holds_alternative<AdminRequest>(parsed));
    AdminRequest const& request = std::get<AdminRequest>(parsed);
    CHECK(request.Op == Operation::GiveItem);
    CHECK(request.GiveItem.CharacterGuid == 18446744073709551615ull);
    CHECK(request.GiveItem.ItemId == 6948);
    CHECK(request.GiveItem.Count == 4294967295u);
}

TEST_CASE("A GiveItem request names a character guid, an item id and at least one item", "[admin]")
{
    CHECK(RejectionOf(GiveItemJson(R"({"itemId":6948,"count":1,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(GiveItemJson(R"({"characterGuid":0,"itemId":6948,"count":1,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(GiveItemJson(R"({"characterGuid":-1,"itemId":6948,"count":1,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(GiveItemJson(R"({"characterGuid":42,"count":1,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(GiveItemJson(R"({"characterGuid":42,"itemId":0,"count":1,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(GiveItemJson(R"({"characterGuid":42,"itemId":4294967296,"count":1,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(GiveItemJson(R"({"characterGuid":42,"itemId":6948,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(GiveItemJson(R"({"characterGuid":42,"itemId":6948,"count":0,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(GiveItemJson(R"({"characterGuid":42,"itemId":6948,"count":-2,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(GiveItemJson(R"({"characterGuid":42,"itemId":6948,"count":1.5,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
}

TEST_CASE("A GiveItem request needs a reason of at most 255 bytes", "[admin]")
{
    CHECK(RejectionOf(GiveItemJson(R"({"characterGuid":42,"itemId":6948,"count":1})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(GiveItemJson(R"({"characterGuid":42,"itemId":6948,"count":1,"reason":" \t\n "})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(GiveItemJson(R"({"characterGuid":42,"itemId":6948,"count":1,"reason":7})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(GiveItemJson(R"({"characterGuid":42,"itemId":6948,"count":1,"reason":")" + std::string(256, 'a') + R"("})"))
        .Code == RejectionCode::InvalidRequest);

    auto atLimit = ParseAdminRequest(GiveItemJson(R"({"characterGuid":42,"itemId":6948,"count":1,"reason":" )" + std::string(255, 'a') + R"( "})"));
    REQUIRE(std::holds_alternative<AdminRequest>(atLimit));
    CHECK(std::get<AdminRequest>(atLimit).GiveItem.Reason.size() == 255);
}

namespace
{
std::string SendMailJson(std::string const& body)
{
    return R"({"context":{"operatorAccountId":7,"requestId":"r"},"sendMail":)" + body + "}";
}
}

TEST_CASE("A SendMail request names the character, subject, body, money, items and the reason", "[admin]")
{
    auto parsed = ParseAdminRequest(SendMailJson(R"({"characterGuid":"42","subject":"  Sorry for the outage  ","body":"  Here is something.\n",)"
        R"("money":"12345678901","items":[{"itemId":6948,"count":2},{"itemId":"2589","count":"60"}],"reason":" ticket 99 "})"));

    REQUIRE(std::holds_alternative<AdminRequest>(parsed));
    AdminRequest const& request = std::get<AdminRequest>(parsed);
    CHECK(request.Op == Operation::SendMail);
    CHECK(request.SendMail.CharacterGuid == 42);
    CHECK(request.SendMail.Subject == "Sorry for the outage");
    CHECK(request.SendMail.Body == "  Here is something.\n");
    CHECK(request.SendMail.Money == 12345678901ull);
    REQUIRE(request.SendMail.Items.size() == 2);
    CHECK(request.SendMail.Items[0].ItemId == 6948);
    CHECK(request.SendMail.Items[0].Count == 2);
    CHECK(request.SendMail.Items[1].ItemId == 2589);
    CHECK(request.SendMail.Items[1].Count == 60);
    CHECK(request.SendMail.Reason == "ticket 99");
}

TEST_CASE("A SendMail request takes proto field names and needs only one of body, money or items", "[admin]")
{
    auto moneyOnly = ParseAdminRequest(R"({"context":{"operatorAccountId":7,"requestId":"r"},"send_mail":)"
        R"({"character_guid":42,"subject":"Gold","money":1,"reason":"x"}})");
    REQUIRE(std::holds_alternative<AdminRequest>(moneyOnly));
    CHECK(std::get<AdminRequest>(moneyOnly).SendMail.Money == 1);
    CHECK(std::get<AdminRequest>(moneyOnly).SendMail.Body.empty());
    CHECK(std::get<AdminRequest>(moneyOnly).SendMail.Items.empty());

    auto itemsOnly = ParseAdminRequest(SendMailJson(R"({"characterGuid":42,"subject":"Items","items":[{"item_id":6948,"count":4294967295}],"reason":"x"})"));
    REQUIRE(std::holds_alternative<AdminRequest>(itemsOnly));
    CHECK(std::get<AdminRequest>(itemsOnly).SendMail.Items[0].Count == 4294967295u);

    CHECK(std::holds_alternative<AdminRequest>(ParseAdminRequest(SendMailJson(R"({"characterGuid":42,"subject":"Hi","body":"text","reason":"x"})"))));
    CHECK(RejectionOf(SendMailJson(R"({"characterGuid":42,"subject":"Hi","reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(SendMailJson(R"({"characterGuid":42,"subject":"Hi","body":"  \n ","money":0,"items":[],"reason":"x"})"))
        .Code == RejectionCode::InvalidRequest);
}

TEST_CASE("A mail has a subject of 1 to 128 bytes and a body of at most 8000 bytes", "[admin]")
{
    CHECK(RejectionOf(SendMailJson(R"({"characterGuid":42,"body":"b","reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(SendMailJson(R"({"characterGuid":42,"subject":"   ","body":"b","reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(SendMailJson(R"({"characterGuid":42,"subject":5,"body":"b","reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(SendMailJson(R"({"characterGuid":42,"subject":")" + std::string(129, 's') + R"(","body":"b","reason":"x"})"))
        .Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(SendMailJson(R"({"characterGuid":42,"subject":"s","body":")" + std::string(8001, 'b') + R"(","reason":"x"})"))
        .Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(SendMailJson(R"({"characterGuid":42,"subject":"s","body":false,"reason":"x"})")).Code == RejectionCode::InvalidRequest);

    auto atLimit = ParseAdminRequest(SendMailJson(R"({"characterGuid":42,"subject":" )" + std::string(128, 's') + R"( ","body":")"
        + std::string(8000, 'b') + R"(","reason":"x"})"));
    REQUIRE(std::holds_alternative<AdminRequest>(atLimit));
    CHECK(std::get<AdminRequest>(atLimit).SendMail.Subject.size() == 128);
    CHECK(std::get<AdminRequest>(atLimit).SendMail.Body.size() == 8000);
}

TEST_CASE("A mail carries at most the most money a character can hold", "[admin]")
{
    CHECK(RejectionOf(SendMailJson(R"({"characterGuid":42,"subject":"s","money":-1,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(SendMailJson(R"({"characterGuid":42,"subject":"s","money":"100000000000","reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(SendMailJson(R"({"characterGuid":42,"subject":"s","money":"lots","reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(std::holds_alternative<AdminRequest>(ParseAdminRequest(SendMailJson(R"({"characterGuid":42,"subject":"s","money":"99999999999","reason":"x"})"))));
}

TEST_CASE("Mailed items name a positive item id and at least one item each", "[admin]")
{
    CHECK(RejectionOf(SendMailJson(R"({"characterGuid":42,"subject":"s","items":{"itemId":6948,"count":1},"reason":"x"})"))
        .Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(SendMailJson(R"({"characterGuid":42,"subject":"s","items":[6948],"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(SendMailJson(R"({"characterGuid":42,"subject":"s","items":[{"count":1}],"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(SendMailJson(R"({"characterGuid":42,"subject":"s","items":[{"itemId":0,"count":1}],"reason":"x"})"))
        .Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(SendMailJson(R"({"characterGuid":42,"subject":"s","items":[{"itemId":6948}],"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(SendMailJson(R"({"characterGuid":42,"subject":"s","items":[{"itemId":6948,"count":0}],"reason":"x"})"))
        .Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(SendMailJson(R"({"characterGuid":42,"subject":"s","items":[{"itemId":6948,"count":1},{"itemId":6948,"count":-1}],"reason":"x"})"))
        .Code == RejectionCode::InvalidRequest);
}

TEST_CASE("A SendMail request names a character and needs a reason of at most 255 bytes", "[admin]")
{
    CHECK(RejectionOf(SendMailJson(R"({"subject":"s","body":"b","reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(SendMailJson(R"({"characterGuid":0,"subject":"s","body":"b","reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(SendMailJson(R"({"characterGuid":42,"subject":"s","body":"b"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(SendMailJson(R"({"characterGuid":42,"subject":"s","body":"b","reason":""})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(SendMailJson(R"({"characterGuid":42,"subject":"s","body":"b","reason":")" + std::string(256, 'a') + R"("})"))
        .Code == RejectionCode::InvalidRequest);
}

TEST_CASE("Mailed items are split into full stacks, 16 to a mail, with the money on the first mail", "[admin]")
{
    Optional<std::vector<PlannedMail>> mails = PlanMails({ { .ItemId = 2589, .Count = 45, .MaxStackSize = 20 },
        { .ItemId = 19019, .Count = 15, .MaxStackSize = 1 } }, 500);

    REQUIRE(mails.has_value());
    REQUIRE(mails->size() == 2);
    CHECK((*mails)[0].Money == 500);
    CHECK((*mails)[1].Money == 0);
    REQUIRE((*mails)[0].Stacks.size() == 16);
    CHECK((*mails)[0].Stacks[0].ItemId == 2589);
    CHECK((*mails)[0].Stacks[0].Count == 20);
    CHECK((*mails)[0].Stacks[1].Count == 20);
    CHECK((*mails)[0].Stacks[2].Count == 5);
    CHECK((*mails)[0].Stacks[3].ItemId == 19019);
    CHECK((*mails)[0].Stacks[3].Count == 1);
    REQUIRE((*mails)[1].Stacks.size() == 2);
    CHECK((*mails)[1].Stacks[1].ItemId == 19019);
}

TEST_CASE("A mail without items is still one mail", "[admin]")
{
    Optional<std::vector<PlannedMail>> mails = PlanMails({}, 0);

    REQUIRE(mails.has_value());
    REQUIRE(mails->size() == 1);
    CHECK(mails->front().Stacks.empty());
    CHECK(mails->front().Money == 0);
}

TEST_CASE("Exactly 16 stacks fit into one mail", "[admin]")
{
    Optional<std::vector<PlannedMail>> mails = PlanMails({ { .ItemId = 6948, .Count = 320, .MaxStackSize = 20 } }, 0);

    REQUIRE(mails.has_value());
    REQUIRE(mails->size() == 1);
    CHECK(mails->front().Stacks.size() == 16);
}

TEST_CASE("A grant that would need more than 1000 mails is not planned", "[admin]")
{
    CHECK(PlanMails({ { .ItemId = 19019, .Count = 16000, .MaxStackSize = 1 } }, 0).has_value());
    CHECK_FALSE(PlanMails({ { .ItemId = 19019, .Count = 16001, .MaxStackSize = 1 } }, 0).has_value());
    CHECK_FALSE(PlanMails({ { .ItemId = 19019, .Count = 4294967295u, .MaxStackSize = 1 } }, 0).has_value());
    CHECK(PlanMails({ { .ItemId = 2589, .Count = 4294967295u, .MaxStackSize = 2147483646 } }, 0).has_value());
}

TEST_CASE("Giving an item and sending a mail need the item grant permission", "[admin]")
{
    std::set<uint32> granter = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_ITEM_GRANT };
    std::set<uint32> everythingElse = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_SERVER_VIEW, rbac::RBAC_PERM_ADMIN_SERVER_CONTROL,
        rbac::RBAC_PERM_ADMIN_CHAR_VIEW, rbac::RBAC_PERM_ADMIN_CHAR_VIEW_SENSITIVE, rbac::RBAC_PERM_ADMIN_CHAR_MODIFY, rbac::RBAC_PERM_ADMIN_ROLES_MANAGE };

    for (Operation op : { Operation::GiveItem, Operation::SendMail })
    {
        CHECK_FALSE(CheckPermission(op, granter).has_value());
        Optional<Rejection> denied = CheckPermission(op, everythingElse);
        REQUIRE(denied.has_value());
        CHECK(denied->Code == RejectionCode::PermissionDenied);
        CHECK(denied->RequiredPermission == 1109);
    }

    CHECK(OperationName(Operation::GiveItem) == "giveItem");
    CHECK(OperationName(Operation::SendMail) == "sendMail");
}

TEST_CASE("A GiveItem answer says where the items went, how many and which mails carry them", "[admin]")
{
    std::string json = ToJson(AdminResponse{ .RequestId = "req-11", .Result = GiveItemResponse{ .Delivery = ItemDelivery::BagsAndMail,
        .Online = true, .CountInBags = 12, .CountMailed = 8, .MailIds = { 18446744073709551615ull, 7 } } });

    CHECK(json == R"({"requestId":"req-11","giveItem":{"delivery":"ITEM_DELIVERY_BAGS_AND_MAIL","online":true,"countInBags":12,"countMailed":8,)"
        R"("mailIds":["18446744073709551615","7"],"saveFailed":false}})");
    CHECK(HttpStatusFor(AdminResponse{ .RequestId = "r", .Result = GiveItemResponse{} }) == 200);
    CHECK(ToJson(AdminResponse{ .RequestId = "r", .Result = GiveItemResponse{ .Delivery = ItemDelivery::Bags, .SaveFailed = true } })
        .ends_with(R"("mailIds":[],"saveFailed":true}})"));
}

TEST_CASE("A SendMail answer says whether the character is online and names the mails", "[admin]")
{
    std::string json = ToJson(AdminResponse{ .RequestId = "req-12", .Result = SendMailResponse{ .Online = false, .MailIds = { 101, 102 } } });

    CHECK(json == R"({"requestId":"req-12","sendMail":{"online":false,"mailIds":["101","102"]}})");
    CHECK(ToJson(AdminResponse{ .RequestId = "r", .Result = SendMailResponse{} }) == R"({"requestId":"r","sendMail":{"online":false,"mailIds":[]}})");
    CHECK(HttpStatusFor(AdminResponse{ .RequestId = "r", .Result = SendMailResponse{} }) == 200);
}

TEST_CASE("An unknown character or item is not found", "[admin]")
{
    std::string json = ToJson(Reject("req-13", RejectionCode::NotFound, RejectionDetail::ItemNotFound, "giveItem.itemId 999999 is not an item"));

    CHECK(json ==
        R"({"requestId":"req-13","rejection":{"code":"REJECTION_CODE_NOT_FOUND","message":"giveItem.itemId 999999 is not an item","requiredPermission":0,"detail":"REJECTION_DETAIL_ITEM_NOT_FOUND"}})");
    CHECK(HttpStatusFor(Reject("r", RejectionCode::NotFound, "")) == 404);
}

TEST_CASE("The operator must be a real account", "[admin]")
{
    CHECK(RejectionOf(R"({"context":{"requestId":"r"},"serverStatus":{}})").Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(R"({"context":{"operatorAccountId":0,"requestId":"r"},"serverStatus":{}})").Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(R"({"context":{"operatorAccountId":-3,"requestId":"r"},"serverStatus":{}})").Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(R"({"context":{"operatorAccountId":"seven","requestId":"r"},"serverStatus":{}})").Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(R"({"context":{"operatorAccountId":4294967296,"requestId":"r"},"serverStatus":{}})").Code == RejectionCode::InvalidRequest);
}

namespace
{
std::string OperationJson(std::string const& operation, std::string const& body)
{
    return R"({"context":{"operatorAccountId":7,"requestId":"r"},")" + operation + R"(":)" + body + "}";
}
}

TEST_CASE("A Teleport request names the character, the map, the position, the orientation and the reason", "[admin]")
{
    auto parsed = ParseAdminRequest(OperationJson("teleport",
        R"({"characterGuid":"42","mapId":1,"positionX":-618.5,"positionY":-4251.75,"positionZ":38.75,"orientation":3.5,"reason":" ticket 7 "})"));

    REQUIRE(std::holds_alternative<AdminRequest>(parsed));
    AdminRequest const& request = std::get<AdminRequest>(parsed);
    CHECK(request.Op == Operation::Teleport);
    CHECK(request.Teleport.CharacterGuid == 42);
    CHECK(request.Teleport.MapId == 1);
    CHECK(request.Teleport.PositionX == -618.5f);
    CHECK(request.Teleport.PositionY == -4251.75f);
    CHECK(request.Teleport.PositionZ == 38.75f);
    CHECK(request.Teleport.Orientation == 3.5f);
    CHECK(request.Teleport.Reason == "ticket 7");
}

TEST_CASE("A Teleport request leaves out what is zero, as proto3 JSON does, and takes proto field names", "[admin]")
{
    auto parsed = ParseAdminRequest(OperationJson("teleport", R"({"character_guid":42,"position_y":"12.5","reason":"x"})"));

    REQUIRE(std::holds_alternative<AdminRequest>(parsed));
    TeleportRequest const& teleport = std::get<AdminRequest>(parsed).Teleport;
    CHECK(teleport.CharacterGuid == 42);
    CHECK(teleport.MapId == 0);
    CHECK(teleport.PositionX == 0.0f);
    CHECK(teleport.PositionY == 12.5f);
    CHECK(teleport.PositionZ == 0.0f);
    CHECK(teleport.Orientation == 0.0f);
}

TEST_CASE("A Teleport request names a character, a map id and finite coordinates and needs a reason", "[admin]")
{
    CHECK(RejectionOf(OperationJson("teleport", R"({"mapId":1,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("teleport", R"({"characterGuid":42,"mapId":-1,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("teleport", R"({"characterGuid":42,"positionX":"west","reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("teleport", R"({"characterGuid":42,"positionZ":"NaN","reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("teleport", R"({"characterGuid":42,"positionX":1e300,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("teleport", R"({"characterGuid":42,"orientation":true,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("teleport", R"({"characterGuid":42,"mapId":1})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("teleport", R"({"characterGuid":42,"mapId":1,"reason":")" + std::string(256, 'a') + R"("})"))
        .Code == RejectionCode::InvalidRequest);
}

TEST_CASE("A TeleportToPlayer request names the character and the character to go to", "[admin]")
{
    auto parsed = ParseAdminRequest(OperationJson("teleportToPlayer", R"({"characterGuid":42,"targetCharacterGuid":"43","reason":"x"})"));

    REQUIRE(std::holds_alternative<AdminRequest>(parsed));
    AdminRequest const& request = std::get<AdminRequest>(parsed);
    CHECK(request.Op == Operation::TeleportToPlayer);
    CHECK(request.TeleportToPlayer.CharacterGuid == 42);
    CHECK(request.TeleportToPlayer.TargetCharacterGuid == 43);
    CHECK(request.TeleportToPlayer.Reason == "x");

    CHECK(RejectionOf(OperationJson("teleport_to_player", R"({"characterGuid":42,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("teleportToPlayer", R"({"characterGuid":42,"targetCharacterGuid":42,"reason":"x"})")).Code
        == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("teleportToPlayer", R"({"characterGuid":42,"targetCharacterGuid":43})")).Code == RejectionCode::InvalidRequest);
}

TEST_CASE("Summon and Unstuck name the character and the reason", "[admin]")
{
    auto summon = ParseAdminRequest(OperationJson("summon", R"({"characterGuid":42,"reason":"stuck in a wall"})"));
    REQUIRE(std::holds_alternative<AdminRequest>(summon));
    CHECK(std::get<AdminRequest>(summon).Op == Operation::Summon);
    CHECK(std::get<AdminRequest>(summon).Summon.CharacterGuid == 42);
    CHECK(std::get<AdminRequest>(summon).Summon.Reason == "stuck in a wall");

    auto unstuck = ParseAdminRequest(OperationJson("unstuck", R"({"character_guid":"42","reason":"x"})"));
    REQUIRE(std::holds_alternative<AdminRequest>(unstuck));
    CHECK(std::get<AdminRequest>(unstuck).Op == Operation::Unstuck);
    CHECK(std::get<AdminRequest>(unstuck).Unstuck.CharacterGuid == 42);

    CHECK(RejectionOf(OperationJson("summon", R"({"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("summon", R"({"characterGuid":42,"reason":"  "})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("unstuck", R"({"characterGuid":0,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("unstuck", R"({"characterGuid":42})")).Code == RejectionCode::InvalidRequest);
}

TEST_CASE("A SetAtLoginFlags request sets the rename flag, the customize flag or both", "[admin]")
{
    auto parsed = ParseAdminRequest(OperationJson("setAtLoginFlags", R"({"characterGuid":42,"rename":true,"reason":"offensive name"})"));

    REQUIRE(std::holds_alternative<AdminRequest>(parsed));
    AdminRequest const& request = std::get<AdminRequest>(parsed);
    CHECK(request.Op == Operation::SetAtLoginFlags);
    CHECK(request.SetAtLoginFlags.CharacterGuid == 42);
    CHECK(request.SetAtLoginFlags.Rename);
    CHECK_FALSE(request.SetAtLoginFlags.Customize);
    CHECK(request.SetAtLoginFlags.Reason == "offensive name");

    auto both = ParseAdminRequest(OperationJson("set_at_login_flags", R"({"characterGuid":42,"rename":true,"customize":true,"reason":"x"})"));
    REQUIRE(std::holds_alternative<AdminRequest>(both));
    CHECK(std::get<AdminRequest>(both).SetAtLoginFlags.Rename);
    CHECK(std::get<AdminRequest>(both).SetAtLoginFlags.Customize);

    CHECK(RejectionOf(OperationJson("setAtLoginFlags", R"({"characterGuid":42,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("setAtLoginFlags", R"({"characterGuid":42,"rename":false,"customize":false,"reason":"x"})")).Code
        == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("setAtLoginFlags", R"({"characterGuid":42,"rename":1,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("setAtLoginFlags", R"({"rename":true,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("setAtLoginFlags", R"({"characterGuid":42,"rename":true})")).Code == RejectionCode::InvalidRequest);
}

TEST_CASE("A RenameCharacter request names the character, the new name and the reason", "[admin]")
{
    auto parsed = ParseAdminRequest(OperationJson("renameCharacter", R"({"characterGuid":42,"newName":" Thrall ","reason":"x"})"));

    REQUIRE(std::holds_alternative<AdminRequest>(parsed));
    AdminRequest const& request = std::get<AdminRequest>(parsed);
    CHECK(request.Op == Operation::RenameCharacter);
    CHECK(request.RenameCharacter.CharacterGuid == 42);
    CHECK(request.RenameCharacter.NewName == "Thrall");

    CHECK(RejectionOf(OperationJson("renameCharacter", R"({"characterGuid":42,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("renameCharacter", R"({"characterGuid":42,"newName":"   ","reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("renameCharacter", R"({"characterGuid":42,"newName":7,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("renameCharacter", R"({"characterGuid":42,"newName":")" + std::string(49, 'a') + R"(","reason":"x"})"))
        .Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("rename_character", R"({"newName":"Thrall","reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("renameCharacter", R"({"characterGuid":42,"newName":"Thrall"})")).Code == RejectionCode::InvalidRequest);
}

TEST_CASE("Moving a character, its login flags and its name need the character modify permission", "[admin]")
{
    std::set<uint32> modifier = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_CHAR_MODIFY };
    std::set<uint32> everythingElse = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_SERVER_VIEW, rbac::RBAC_PERM_ADMIN_SERVER_CONTROL,
        rbac::RBAC_PERM_ADMIN_CHAR_VIEW, rbac::RBAC_PERM_ADMIN_CHAR_VIEW_SENSITIVE, rbac::RBAC_PERM_ADMIN_ITEM_GRANT };

    for (Operation op : { Operation::Teleport, Operation::TeleportToPlayer, Operation::Summon, Operation::Unstuck, Operation::SetAtLoginFlags,
        Operation::RenameCharacter })
    {
        CHECK_FALSE(CheckPermission(op, modifier).has_value());
        Optional<Rejection> denied = CheckPermission(op, everythingElse);
        REQUIRE(denied.has_value());
        CHECK(denied->Code == RejectionCode::PermissionDenied);
        CHECK(denied->RequiredPermission == 1108);
    }

    CHECK(OperationName(Operation::Teleport) == "teleport");
    CHECK(OperationName(Operation::TeleportToPlayer) == "teleportToPlayer");
    CHECK(OperationName(Operation::Summon) == "summon");
    CHECK(OperationName(Operation::Unstuck) == "unstuck");
    CHECK(OperationName(Operation::SetAtLoginFlags) == "setAtLoginFlags");
    CHECK(OperationName(Operation::RenameCharacter) == "renameCharacter");
}

TEST_CASE("A teleport answer says whether the character was online and where it went, under the operation it answers", "[admin]")
{
    TeleportResponse moved{ .Online = true, .MapId = 1, .PositionX = -618.5f, .PositionY = -4251.75f, .PositionZ = 38.75f, .Orientation = 3.5f,
        .ZoneId = 14 };

    CHECK(ToJson(AdminResponse{ .RequestId = "req-20", .Result = TeleportResult{ .Op = Operation::Teleport, .Moved = moved } }) ==
        R"({"requestId":"req-20","teleport":{"online":true,"mapId":1,"positionX":-618.5,"positionY":-4251.75,"positionZ":38.75,"orientation":3.5,)"
        R"("zoneId":14}})");
    CHECK(ToJson(AdminResponse{ .RequestId = "r", .Result = TeleportResult{ .Op = Operation::TeleportToPlayer, .Moved = {} } }) ==
        R"({"requestId":"r","teleportToPlayer":{"online":false,"mapId":0,"positionX":0.0,"positionY":0.0,"positionZ":0.0,"orientation":0.0,"zoneId":0}})");
    CHECK(ToJson(AdminResponse{ .RequestId = "r", .Result = TeleportResult{ .Op = Operation::Summon, .Moved = {} } }).starts_with(
        R"({"requestId":"r","summon":{)"));
    CHECK(ToJson(AdminResponse{ .RequestId = "r", .Result = TeleportResult{ .Op = Operation::Unstuck, .Moved = {} } }).starts_with(
        R"({"requestId":"r","unstuck":{)"));
    CHECK(HttpStatusFor(AdminResponse{ .RequestId = "r", .Result = TeleportResult{ .Op = Operation::Teleport, .Moved = {} } }) == 200);
}

TEST_CASE("Login flag and rename answers say whether the character was online", "[admin]")
{
    CHECK(ToJson(AdminResponse{ .RequestId = "req-21", .Result = SetAtLoginFlagsResponse{ .Online = true } })
        == R"({"requestId":"req-21","setAtLoginFlags":{"online":true}})");
    CHECK(ToJson(AdminResponse{ .RequestId = "req-22", .Result = RenameCharacterResponse{ .PreviousName = "Thrall", .NewName = "Go\"el",
        .Online = false } }) == R"({"requestId":"req-22","renameCharacter":{"previousName":"Thrall","newName":"Go\"el","online":false}})");
    CHECK(HttpStatusFor(AdminResponse{ .RequestId = "r", .Result = SetAtLoginFlagsResponse{} }) == 200);
    CHECK(HttpStatusFor(AdminResponse{ .RequestId = "r", .Result = RenameCharacterResponse{} }) == 200);
}

TEST_CASE("A taken name or a character that has to be in the world conflicts", "[admin]")
{
    std::string json = ToJson(Reject("req-23", RejectionCode::Conflict, RejectionDetail::CharacterNameTaken, "renameCharacter.newName Thrall is taken"));

    CHECK(json ==
        R"({"requestId":"req-23","rejection":{"code":"REJECTION_CODE_CONFLICT","message":"renameCharacter.newName Thrall is taken","requiredPermission":0,"detail":"REJECTION_DETAIL_CHARACTER_NAME_TAKEN"}})");
    CHECK(HttpStatusFor(Reject("r", RejectionCode::Conflict, "")) == 409);
}

TEST_CASE("A rejection names what exactly went wrong as the proto enum name of its detail", "[admin]")
{
    CHECK(ToJson(Reject("req-24", RejectionCode::Conflict, RejectionDetail::InstanceGroupMismatch, "teleportToPlayer.characterGuid 4 is in another group")) ==
        R"({"requestId":"req-24","rejection":{"code":"REJECTION_CODE_CONFLICT","message":"teleportToPlayer.characterGuid 4 is in another group",)"
        R"("requiredPermission":0,"detail":"REJECTION_DETAIL_INSTANCE_GROUP_MISMATCH"}})");
    CHECK(ToJson(Reject("r", RejectionCode::InvalidRequest, RejectionDetail::CharacterNameUnchanged, "")).ends_with(
        R"("detail":"REJECTION_DETAIL_CHARACTER_NAME_UNCHANGED"}})"));
    CHECK(ToJson(Reject("r", RejectionCode::NotFound, RejectionDetail::HomeNotFound, "")).ends_with(R"("detail":"REJECTION_DETAIL_HOME_NOT_FOUND"}})"));
    CHECK(ToJson(Reject("r", RejectionCode::Conflict, RejectionDetail::InstanceEntryRefused, "")).ends_with(
        R"("detail":"REJECTION_DETAIL_INSTANCE_ENTRY_REFUSED"}})"));
    CHECK(HttpStatusFor(Reject("r", RejectionCode::Conflict, RejectionDetail::BattlegroundNeedsGmMode, "")) == 409);
}

TEST_CASE("A Kick request names the character and the reason", "[admin]")
{
    auto parsed = ParseAdminRequest(OperationJson("kick", R"({"characterGuid":42,"reason":" spamming trade "})"));

    REQUIRE(std::holds_alternative<AdminRequest>(parsed));
    AdminRequest const& request = std::get<AdminRequest>(parsed);
    CHECK(request.Op == Operation::Kick);
    CHECK(request.Kick.CharacterGuid == 42);
    CHECK(request.Kick.Reason == "spamming trade");

    auto proto = ParseAdminRequest(OperationJson("kick", R"({"character_guid":"42","reason":"x"})"));
    REQUIRE(std::holds_alternative<AdminRequest>(proto));
    CHECK(std::get<AdminRequest>(proto).Kick.CharacterGuid == 42);

    CHECK(RejectionOf(OperationJson("kick", R"({"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("kick", R"({"characterGuid":0,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("kick", R"({"characterGuid":42})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("kick", R"({"characterGuid":42,"reason":"   "})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("kick", R"({"characterGuid":42,"reason":")" + std::string(256, 'a') + R"("})")).Code
        == RejectionCode::InvalidRequest);
}

TEST_CASE("A Mute request names the character, for how many minutes and the reason", "[admin]")
{
    auto parsed = ParseAdminRequest(OperationJson("mute", R"({"characterGuid":42,"durationMinutes":30,"reason":"insults"})"));

    REQUIRE(std::holds_alternative<AdminRequest>(parsed));
    AdminRequest const& request = std::get<AdminRequest>(parsed);
    CHECK(request.Op == Operation::Mute);
    CHECK(request.Mute.CharacterGuid == 42);
    CHECK(request.Mute.DurationMinutes == 30);
    CHECK(request.Mute.Reason == "insults");

    auto year = ParseAdminRequest(OperationJson("mute", R"({"character_guid":"42","duration_minutes":"525600","reason":"x"})"));
    REQUIRE(std::holds_alternative<AdminRequest>(year));
    CHECK(std::get<AdminRequest>(year).Mute.DurationMinutes == 525600);
}

TEST_CASE("A mute lasts one minute to one year and needs a character and a reason", "[admin]")
{
    CHECK(RejectionOf(OperationJson("mute", R"({"characterGuid":42,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("mute", R"({"characterGuid":42,"durationMinutes":0,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("mute", R"({"characterGuid":42,"durationMinutes":525601,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("mute", R"({"characterGuid":42,"durationMinutes":-5,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("mute", R"({"durationMinutes":5,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("mute", R"({"characterGuid":42,"durationMinutes":5})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("mute", R"({"characterGuid":42,"durationMinutes":5,"reason":" "})")).Code == RejectionCode::InvalidRequest);
}

TEST_CASE("A Mute answer names the account, whether it was online, the minutes and until when the mute runs", "[admin]")
{
    CHECK(ToJson(AdminResponse{ .RequestId = "req-27", .Result = MuteResponse{ .AccountId = 6, .Online = true, .DurationMinutes = 30,
        .MutedUntilUnix = 1796000000 } })
        == R"({"requestId":"req-27","mute":{"accountId":6,"online":true,"durationMinutes":30,"mutedUntilUnix":"1796000000"}})");
    CHECK(ToJson(AdminResponse{ .RequestId = "r", .Result = MuteResponse{ .AccountId = 6, .DurationMinutes = 30 } })
        == R"({"requestId":"r","mute":{"accountId":6,"online":false,"durationMinutes":30,"mutedUntilUnix":"0"}})");
    CHECK(HttpStatusFor(AdminResponse{ .RequestId = "r", .Result = MuteResponse{} }) == 200);
}

TEST_CASE("A Ban request names the character, what to ban, for how long and the reason", "[admin]")
{
    auto parsed = ParseAdminRequest(OperationJson("ban",
        R"({"characterGuid":42,"target":"BAN_TARGET_CHARACTER","durationSeconds":3600,"reason":"botting"})"));

    REQUIRE(std::holds_alternative<AdminRequest>(parsed));
    AdminRequest const& request = std::get<AdminRequest>(parsed);
    CHECK(request.Op == Operation::Ban);
    CHECK(request.Ban.CharacterGuid == 42);
    CHECK(request.Ban.Target == BanTarget::Character);
    CHECK(request.Ban.DurationSeconds == 3600);
    CHECK(request.Ban.Reason == "botting");

    auto byNumber = ParseAdminRequest(OperationJson("ban", R"({"character_guid":"42","target":3,"duration_seconds":"60","reason":"x"})"));
    REQUIRE(std::holds_alternative<AdminRequest>(byNumber));
    CHECK(std::get<AdminRequest>(byNumber).Ban.Target == BanTarget::Ip);
    CHECK(std::get<AdminRequest>(byNumber).Ban.DurationSeconds == 60);
}

TEST_CASE("A Ban without a duration is permanent", "[admin]")
{
    auto parsed = ParseAdminRequest(OperationJson("ban", R"({"characterGuid":42,"target":"BAN_TARGET_ACCOUNT","reason":"x"})"));

    REQUIRE(std::holds_alternative<AdminRequest>(parsed));
    CHECK(std::get<AdminRequest>(parsed).Ban.Target == BanTarget::Account);
    CHECK(std::get<AdminRequest>(parsed).Ban.DurationSeconds == 0);
}

TEST_CASE("A ban needs a character, a known target and a reason", "[admin]")
{
    CHECK(RejectionOf(OperationJson("ban", R"({"characterGuid":42,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("ban", R"({"characterGuid":42,"target":"BAN_TARGET_UNSPECIFIED","reason":"x"})")).Code
        == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("ban", R"({"characterGuid":42,"target":0,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("ban", R"({"characterGuid":42,"target":4,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("ban", R"({"characterGuid":42,"target":"account","reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("ban", R"({"characterGuid":42,"target":1,"durationSeconds":-1,"reason":"x"})")).Code
        == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("ban", R"({"target":1,"reason":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("ban", R"({"characterGuid":42,"target":1})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("ban", R"({"characterGuid":42,"target":1,"reason":"  "})")).Code == RejectionCode::InvalidRequest);
}

TEST_CASE("A Ban answer names what was banned, until when and how many sessions were kicked", "[admin]")
{
    CHECK(ToJson(AdminResponse{ .RequestId = "req-28", .Result = BanResponse{ .Target = BanTarget::Ip, .AccountId = 6,
        .CharacterName = "Chdeety", .Ip = "10.0.0.7", .BannedAtUnix = 1796000000, .UnbanAtUnix = 1796003600, .SessionsKicked = 2 } })
        == R"({"requestId":"req-28","ban":{"target":"BAN_TARGET_IP","accountId":6,"characterName":"Chdeety","ip":"10.0.0.7",)"
        R"("permanent":false,"bannedAtUnix":"1796000000","unbanAtUnix":"1796003600","sessionsKicked":2}})");
    CHECK(ToJson(AdminResponse{ .RequestId = "r", .Result = BanResponse{ .Target = BanTarget::Account, .AccountId = 6,
        .CharacterName = "Chdeety", .Permanent = true, .BannedAtUnix = 1796000000 } })
        == R"({"requestId":"r","ban":{"target":"BAN_TARGET_ACCOUNT","accountId":6,"characterName":"Chdeety","ip":"",)"
        R"("permanent":true,"bannedAtUnix":"1796000000","unbanAtUnix":"0","sessionsKicked":0}})");
    CHECK(HttpStatusFor(AdminResponse{ .RequestId = "r", .Result = BanResponse{} }) == 200);
}

TEST_CASE("Kick, Mute and Ban need the sanction permission", "[admin]")
{
    std::set<uint32> sanctioner = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_SANCTION };
    std::set<uint32> everythingElse = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_SERVER_VIEW, rbac::RBAC_PERM_ADMIN_SERVER_CONTROL,
        rbac::RBAC_PERM_ADMIN_CHAR_VIEW, rbac::RBAC_PERM_ADMIN_CHAR_VIEW_SENSITIVE, rbac::RBAC_PERM_ADMIN_CHAR_MODIFY, rbac::RBAC_PERM_ADMIN_ITEM_GRANT,
        rbac::RBAC_PERM_ADMIN_ROLES_MANAGE };

    for (Operation op : { Operation::Kick, Operation::Mute, Operation::Ban })
    {
        CHECK_FALSE(CheckPermission(op, sanctioner).has_value());
        Optional<Rejection> denied = CheckPermission(op, everythingElse);
        REQUIRE(denied.has_value());
        CHECK(denied->Code == RejectionCode::PermissionDenied);
        CHECK(denied->RequiredPermission == 1111);
    }

    CHECK(OperationName(Operation::Kick) == "kick");
    CHECK(OperationName(Operation::Mute) == "mute");
    CHECK(OperationName(Operation::Ban) == "ban");
}

TEST_CASE("A Kick answer names the kicked character and its account", "[admin]")
{
    CHECK(ToJson(AdminResponse{ .RequestId = "req-25", .Result = KickResponse{ .CharacterName = "Chdeety", .AccountId = 6 } })
        == R"({"requestId":"req-25","kick":{"characterName":"Chdeety","accountId":6}})");
    CHECK(HttpStatusFor(AdminResponse{ .RequestId = "r", .Result = KickResponse{} }) == 200);
}

TEST_CASE("A sanction names an offline character, a missing account, an unknown IP or an existing ban", "[admin]")
{
    CHECK(ToJson(Reject("req-26", RejectionCode::Conflict, RejectionDetail::CharacterNotOnline, "kick.characterGuid 4 is not online")) ==
        R"({"requestId":"req-26","rejection":{"code":"REJECTION_CODE_CONFLICT","message":"kick.characterGuid 4 is not online",)"
        R"("requiredPermission":0,"detail":"REJECTION_DETAIL_CHARACTER_NOT_ONLINE"}})");
    CHECK(ToJson(Reject("r", RejectionCode::NotFound, RejectionDetail::AccountNotFound, "")).ends_with(
        R"("detail":"REJECTION_DETAIL_ACCOUNT_NOT_FOUND"}})"));
    CHECK(ToJson(Reject("r", RejectionCode::Conflict, RejectionDetail::IpNotKnown, "")).ends_with(R"("detail":"REJECTION_DETAIL_IP_NOT_KNOWN"}})"));
    CHECK(ToJson(Reject("r", RejectionCode::Conflict, RejectionDetail::AlreadyBanned, "")).ends_with(R"("detail":"REJECTION_DETAIL_ALREADY_BANNED"}})"));
}

TEST_CASE("An Announce request names the type and the trimmed text", "[admin]")
{
    auto parsed = ParseAdminRequest(OperationJson("announce", R"({"type":"ANNOUNCE_TYPE_CHAT","text":"  Server restart at 20:00  "})"));

    REQUIRE(std::holds_alternative<AdminRequest>(parsed));
    AdminRequest const& request = std::get<AdminRequest>(parsed);
    CHECK(request.Op == Operation::Announce);
    CHECK(request.Announce.Type == AnnounceType::Chat);
    CHECK(request.Announce.Text == "Server restart at 20:00");
    CHECK(request.Announce.DurationSeconds == 0);
}

TEST_CASE("A launcher Announce names how many seconds it is shown", "[admin]")
{
    auto parsed = ParseAdminRequest(OperationJson("announce", R"({"type":4,"text":"Patch day","duration_seconds":"3600"})"));

    REQUIRE(std::holds_alternative<AdminRequest>(parsed));
    AnnounceRequest const& announce = std::get<AdminRequest>(parsed).Announce;
    CHECK(announce.Type == AnnounceType::Launcher);
    CHECK(announce.Text == "Patch day");
    CHECK(announce.DurationSeconds == 3600);

    auto byName = ParseAdminRequest(OperationJson("announce", R"({"type":"ANNOUNCE_TYPE_RAID_WARNING","text":"x","durationSeconds":60})"));
    REQUIRE(std::holds_alternative<AdminRequest>(byName));
    CHECK(std::get<AdminRequest>(byName).Announce.Type == AnnounceType::RaidWarning);

    auto notify = ParseAdminRequest(OperationJson("announce", R"({"type":2,"text":"x","durationSeconds":null})"));
    REQUIRE(std::holds_alternative<AdminRequest>(notify));
    CHECK(std::get<AdminRequest>(notify).Announce.Type == AnnounceType::Notify);
    CHECK(std::get<AdminRequest>(notify).Announce.DurationSeconds == 0);
}

TEST_CASE("An announcement is 1 to 255 characters of text after trimming", "[admin]")
{
    std::string umlauts;
    for (int i = 0; i < 255; ++i)
        umlauts += "\xC3\xA4";

    auto longest = ParseAdminRequest(OperationJson("announce", R"({"type":1,"text":")" + umlauts + R"("})"));
    REQUIRE(std::holds_alternative<AdminRequest>(longest));
    CHECK(std::get<AdminRequest>(longest).Announce.Text == umlauts);

    auto ascii = ParseAdminRequest(OperationJson("announce", R"({"type":1,"text":" )" + std::string(255, 'a') + R"( "})"));
    REQUIRE(std::holds_alternative<AdminRequest>(ascii));
    CHECK(std::get<AdminRequest>(ascii).Announce.Text == std::string(255, 'a'));

    CHECK(RejectionOf(OperationJson("announce", R"({"type":1,"text":")" + std::string(256, 'a') + R"("})")).Code
        == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("announce", R"({"type":1,"text":")" + umlauts + "\xC3\xA4" + R"("})")).Code
        == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("announce", R"({"type":1,"text":""})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("announce", R"({"type":1,"text":"  \t "})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("announce", R"({"type":1})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("announce", R"({"type":1,"text":42})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("announce", "{\"type\":1,\"text\":\"\xC3\x28\"}")).Code == RejectionCode::InvalidRequest);
}

TEST_CASE("Announce needs the announce permission", "[admin]")
{
    std::set<uint32> announcer = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_ANNOUNCE };
    std::set<uint32> everythingElse = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_SERVER_VIEW, rbac::RBAC_PERM_ADMIN_SERVER_CONTROL,
        rbac::RBAC_PERM_ADMIN_CHAR_VIEW, rbac::RBAC_PERM_ADMIN_CHAR_MODIFY, rbac::RBAC_PERM_ADMIN_ITEM_GRANT, rbac::RBAC_PERM_ADMIN_SANCTION,
        rbac::RBAC_PERM_ADMIN_ROLES_MANAGE, rbac::RBAC_PERM_ADMIN_SERVER_DIAGNOSTICS };

    CHECK_FALSE(CheckPermission(Operation::Announce, announcer).has_value());
    Optional<Rejection> denied = CheckPermission(Operation::Announce, everythingElse);
    REQUIRE(denied.has_value());
    CHECK(denied->Code == RejectionCode::PermissionDenied);
    CHECK(denied->RequiredPermission == 1120);

    CHECK(OperationName(Operation::Announce) == "announce");
}

TEST_CASE("An Announce answer names the type, how many players got it and the launcher announcement", "[admin]")
{
    CHECK(ToJson(AdminResponse{ .RequestId = "req-29", .Result = AnnounceResponse{ .Type = AnnounceType::Launcher, .Recipients = 3,
        .LauncherAnnouncementId = 12, .CreatedAtUnix = 1796000000, .ExpiresAtUnix = 1796086400 } })
        == R"({"requestId":"req-29","announce":{"type":"ANNOUNCE_TYPE_LAUNCHER","recipients":3,"launcherAnnouncementId":12,)"
        R"("createdAtUnix":"1796000000","expiresAtUnix":"1796086400"}})");
    CHECK(ToJson(AdminResponse{ .RequestId = "r", .Result = AnnounceResponse{ .Type = AnnounceType::RaidWarning, .Recipients = 1 } })
        == R"({"requestId":"r","announce":{"type":"ANNOUNCE_TYPE_RAID_WARNING","recipients":1,"launcherAnnouncementId":0,)"
        R"("createdAtUnix":"0","expiresAtUnix":"0"}})");
    CHECK(HttpStatusFor(AdminResponse{ .RequestId = "r", .Result = AnnounceResponse{} }) == 200);
}

TEST_CASE("A launcher announcement is shown for a day without a duration and must end before the year 2106", "[admin]")
{
    CHECK(LauncherAnnouncementExpiresAt(1796000000, 0) == 1796086400);
    CHECK(LauncherAnnouncementExpiresAt(1796000000, 3600) == 1796003600);
    CHECK(LauncherAnnouncementExpiresAt(4294967000, 295) == 4294967295);
    CHECK_FALSE(LauncherAnnouncementExpiresAt(4294967000, 296).has_value());
    CHECK_FALSE(LauncherAnnouncementExpiresAt(1796000000, 4294967295).has_value());
    CHECK_FALSE(LauncherAnnouncementExpiresAt(4294967200, 0).has_value());
}

TEST_CASE("An announcement needs a known type and a duration that is a number of seconds", "[admin]")
{
    CHECK(RejectionOf(OperationJson("announce", R"({"text":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("announce", R"({"type":"ANNOUNCE_TYPE_UNSPECIFIED","text":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("announce", R"({"type":0,"text":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("announce", R"({"type":5,"text":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("announce", R"({"type":"chat","text":"x"})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("announce", R"({"type":4,"text":"x","durationSeconds":-1})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("announce", R"({"type":4,"text":"x","durationSeconds":4294967296})")).Code
        == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("announce", R"({"type":4,"text":"x","durationSeconds":"soon"})")).Code
        == RejectionCode::InvalidRequest);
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

    CHECK(json == R"({"requestId":"req-3","rejection":{"code":"REJECTION_CODE_PERMISSION_DENIED","message":"no","requiredPermission":1102,"detail":"REJECTION_DETAIL_UNSPECIFIED"}})");
}

TEST_CASE("The handshake answers with API version 1.25, the build and the realm", "[admin]")
{
    std::string json = ToJson(HandshakeResponse{ .ServerVersion = CurrentApiVersion, .ServerBuild = "TrinityCore rev. 36dd67c79c", .RealmId = 2 });

    CHECK(json == R"({"serverVersion":{"major":1,"minor":26},"serverBuild":"TrinityCore rev. 36dd67c79c","realmId":2})");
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

TEST_CASE("An addon action event names the acting accounts and character, the action, its target, parameters, reason and result", "[admin]")
{
    Event event{ .RealmId = 2, .OccurredAtUnix = 1796022000, .Kind = AddonActionEvent{ .BattlenetAccountId = 3, .GameAccountId = 5,
        .CharacterGuid = 18446744073709551615ull, .Action = "ban", .TargetGuid = 42, .TargetName = "Thrall",
        .ParametersJson = R"({"banTarget":"account"})", .Reason = "gold \"selling\"", .Result = "already_banned", .MessageId = 65535 } };

    CHECK(ToJson(event) == R"({"realmId":2,"occurredAtUnix":"1796022000","addonAction":{"battlenetAccountId":3,"gameAccountId":5,)"
        R"("characterGuid":"18446744073709551615","action":"ban","targetGuid":"42","targetName":"Thrall",)"
        R"("parametersJson":"{\"banTarget\":\"account\"}","reason":"gold \"selling\"","result":"already_banned","messageId":65535}})");
}

TEST_CASE("An addon character viewed event names the viewing accounts and character and the viewed character", "[admin]")
{
    Event event{ .RealmId = 1, .OccurredAtUnix = 1796022000, .Kind = AddonCharacterViewedEvent{ .BattlenetAccountId = 3, .GameAccountId = 5,
        .ViewerGuid = 7, .CharacterGuid = 18446744073709551615ull } };

    CHECK(ToJson(event) == R"({"realmId":1,"occurredAtUnix":"1796022000","addonCharacterViewed":{"battlenetAccountId":3,"gameAccountId":5,)"
        R"("viewerGuid":"7","characterGuid":"18446744073709551615"}})");
}

TEST_CASE("An addon entity inspected event names the viewing accounts and character and the inspected kind and entry", "[admin]")
{
    Event event{ .RealmId = 1, .OccurredAtUnix = 1796022000, .Kind = AddonEntityInspectedEvent{ .BattlenetAccountId = 3, .GameAccountId = 5,
        .ViewerGuid = 18446744073709551615ull, .Kind = InspectKind::GameObject, .Entry = 1731 } };

    CHECK(ToJson(event) == R"({"realmId":1,"occurredAtUnix":"1796022000","addonEntityInspected":{"battlenetAccountId":3,"gameAccountId":5,)"
        R"("viewerGuid":"18446744073709551615","kind":"INSPECT_KIND_GAME_OBJECT","entry":1731}})");
}

TEST_CASE("An addon entity inspected event for a quest names INSPECT_KIND_QUEST and the quest id as entry", "[admin]")
{
    Event event{ .RealmId = 1, .OccurredAtUnix = 1796022000, .Kind = AddonEntityInspectedEvent{ .BattlenetAccountId = 3, .GameAccountId = 5,
        .ViewerGuid = 7, .Kind = InspectKind::Quest, .Entry = 176 } };

    CHECK(ToJson(event) == R"({"realmId":1,"occurredAtUnix":"1796022000","addonEntityInspected":{"battlenetAccountId":3,"gameAccountId":5,)"
        R"("viewerGuid":"7","kind":"INSPECT_KIND_QUEST","entry":176}})");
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
    CHECK(HttpStatusFor(rejected(RejectionCode::NotFound)) == 404);
    CHECK(HttpStatusFor(rejected(RejectionCode::Conflict)) == 409);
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

    document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = GiveItemResponse{} }).c_str());
    CHECK(JsonKeys(document["giveItem"]) == ProtoJsonNames(ProtoBlock(proto, "message", "GiveItemResponse")));

    document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = SendMailResponse{} }).c_str());
    CHECK(JsonKeys(document["sendMail"]) == ProtoJsonNames(ProtoBlock(proto, "message", "SendMailResponse")));

    for (auto [op, key] : { std::pair{ Operation::Teleport, "teleport" }, std::pair{ Operation::TeleportToPlayer, "teleportToPlayer" },
        std::pair{ Operation::Summon, "summon" }, std::pair{ Operation::Unstuck, "unstuck" } })
    {
        document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = TeleportResult{ .Op = op, .Moved = {} } }).c_str());
        CHECK(JsonKeys(document[key]) == ProtoJsonNames(ProtoBlock(proto, "message", "TeleportResponse")));
    }

    document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = SetAtLoginFlagsResponse{} }).c_str());
    CHECK(JsonKeys(document["setAtLoginFlags"]) == ProtoJsonNames(ProtoBlock(proto, "message", "SetAtLoginFlagsResponse")));

    document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = RenameCharacterResponse{} }).c_str());
    CHECK(JsonKeys(document["renameCharacter"]) == ProtoJsonNames(ProtoBlock(proto, "message", "RenameCharacterResponse")));

    document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = KickResponse{} }).c_str());
    CHECK(JsonKeys(document["kick"]) == ProtoJsonNames(ProtoBlock(proto, "message", "KickResponse")));

    document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = MuteResponse{} }).c_str());
    CHECK(JsonKeys(document["mute"]) == ProtoJsonNames(ProtoBlock(proto, "message", "MuteResponse")));

    document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = BanResponse{} }).c_str());
    CHECK(JsonKeys(document["ban"]) == ProtoJsonNames(ProtoBlock(proto, "message", "BanResponse")));

    document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = AnnounceResponse{} }).c_str());
    CHECK(JsonKeys(document["announce"]) == ProtoJsonNames(ProtoBlock(proto, "message", "AnnounceResponse")));

    for (Operation op : { Operation::SpawnCreature, Operation::SpawnGameObject, Operation::MoveSpawn })
    {
        document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = SpawnResult{ .Op = op } }).c_str());
        CHECK(JsonKeys(document[OperationName(op).data()]) == ProtoJsonNames(ProtoBlock(proto, "message", "SpawnResponse")));
        CHECK(JsonKeys(document[OperationName(op).data()]["spawn"]) == ProtoJsonNames(ProtoBlock(proto, "message", "SpawnInfo")));
    }

    document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = DeleteSpawnResponse{} }).c_str());
    CHECK(JsonKeys(document["deleteSpawn"]) == ProtoJsonNames(ProtoBlock(proto, "message", "DeleteSpawnResponse")));

    document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = ListSpawnsNearResponse{ .Spawns = { SpawnInfo{} } } }).c_str());
    CHECK(JsonKeys(document["listSpawnsNear"]) == ProtoJsonNames(ProtoBlock(proto, "message", "ListSpawnsNearResponse")));
    CHECK(JsonKeys(document["listSpawnsNear"]["spawns"][0]) == ProtoJsonNames(ProtoBlock(proto, "message", "SpawnInfo")));

    document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = ListCommandsResponse{ .Commands = { CommandInfo{} } } }).c_str());
    CHECK(JsonKeys(document["listCommands"]) == ProtoJsonNames(ProtoBlock(proto, "message", "ListCommandsResponse")));
    CHECK(JsonKeys(document["listCommands"]["commands"][0]) == ProtoJsonNames(ProtoBlock(proto, "message", "CommandInfo")));

    document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = RunCommandResponse{} }).c_str());
    CHECK(JsonKeys(document["runCommand"]) == ProtoJsonNames(ProtoBlock(proto, "message", "RunCommandResponse")));

    document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = ListReloadTablesResponse{ .Tables = { ReloadTableInfo{} } } }).c_str());
    CHECK(JsonKeys(document["listReloadTables"]) == ProtoJsonNames(ProtoBlock(proto, "message", "ListReloadTablesResponse")));
    CHECK(JsonKeys(document["listReloadTables"]["tables"][0]) == ProtoJsonNames(ProtoBlock(proto, "message", "ReloadTableInfo")));

    document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = ReloadTableResponse{} }).c_str());
    CHECK(JsonKeys(document["reloadTable"]) == ProtoJsonNames(ProtoBlock(proto, "message", "ReloadTableResponse")));

    document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = GetTemplateResponse{ .Fields = { TemplateField{} } } }).c_str());
    CHECK(JsonKeys(document["getTemplate"]) == ProtoJsonNames(ProtoBlock(proto, "message", "GetTemplateResponse")));
    CHECK(JsonKeys(document["getTemplate"]["fields"][0]) == ProtoJsonNames(ProtoBlock(proto, "message", "TemplateField")));

    document.Parse(ToJson(AdminResponse{ .RequestId = "r",
        .Result = GetSpellInfoResponse{ .Fields = { SpellInfoField{ .Below = { SpellLayerValue{} } } } } }).c_str());
    CHECK(JsonKeys(document["getSpellInfo"]) == ProtoJsonNames(ProtoBlock(proto, "message", "GetSpellInfoResponse")));
    CHECK(JsonKeys(document["getSpellInfo"]["fields"][0]) == ProtoJsonNames(ProtoBlock(proto, "message", "SpellInfoField")));
    CHECK(JsonKeys(document["getSpellInfo"]["fields"][0]["below"][0]) == ProtoJsonNames(ProtoBlock(proto, "message", "SpellLayerValue")));

    document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = GetLiveObjectResponse{} }).c_str());
    CHECK(JsonKeys(document["getLiveObject"]) == ProtoJsonNames(ProtoBlock(proto, "message", "GetLiveObjectResponse")));
    CHECK(JsonKeys(document["getLiveObject"]["spawn"]) == ProtoJsonNames(ProtoBlock(proto, "message", "SpawnInfo")));

    document.Parse(ToJson(AdminResponse{ .RequestId = "r",
        .Result = GetQuestHoldersResponse{ .Holders = { QuestHolder{ .Objectives = { QuestObjectiveProgress{} } } } } }).c_str());
    CHECK(JsonKeys(document["getQuestHolders"]) == ProtoJsonNames(ProtoBlock(proto, "message", "GetQuestHoldersResponse")));
    CHECK(JsonKeys(document["getQuestHolders"]["holders"][0]) == ProtoJsonNames(ProtoBlock(proto, "message", "QuestHolder")));
    CHECK(JsonKeys(document["getQuestHolders"]["holders"][0]["objectives"][0]) == ProtoJsonNames(ProtoBlock(proto, "message", "QuestObjectiveProgress")));

    document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = ReloadShopResponse{} }).c_str());
    CHECK(JsonKeys(document["reloadShop"]) == ProtoJsonNames(ProtoBlock(proto, "message", "ReloadShopResponse")));

    document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = CancelGoldListingResponse{} }).c_str());
    CHECK(JsonKeys(document["cancelGoldListing"]) == ProtoJsonNames(ProtoBlock(proto, "message", "CancelGoldListingResponse")));

    document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = AddonTicketAnswerResponse{} }).c_str());
    CHECK(JsonKeys(document["addonTicketAnswer"]) == ProtoJsonNames(ProtoBlock(proto, "message", "AddonTicketAnswerResponse")));

    document.Parse(ToJson(HandshakeResponse{}).c_str());
    CHECK(JsonKeys(document) == ProtoJsonNames(ProtoBlock(proto, "message", "HandshakeResponse")));
    CHECK(JsonKeys(document["serverVersion"]) == ProtoJsonNames(ProtoBlock(proto, "message", "ApiVersion")));
}

TEST_CASE("The JSON written for each event matches the field names of admin_api.proto", "[admin]")
{
    std::string proto = ReadAdminProto();
    std::vector<std::string> eventFields = ProtoJsonNames(ProtoBlock(proto, "message", "Event"));
    REQUIRE(eventFields.size() == 11);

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
    check(Event{ .Kind = AddonActionEvent{} }, 6, "AddonActionEvent");
    check(Event{ .Kind = AddonCharacterViewedEvent{} }, 7, "AddonCharacterViewedEvent");
    check(Event{ .Kind = AddonEntityInspectedEvent{} }, 8, "AddonEntityInspectedEvent");
    check(Event{ .Kind = AddonTicketRequestedEvent{} }, 9, "AddonTicketRequestedEvent");
    check(Event{ .Kind = TicketCreatedEvent{} }, 10, "TicketCreatedEvent");
}

TEST_CASE("Rejection codes are written with the enum names of admin_api.proto", "[admin]")
{
    std::string proto = ReadAdminProto();
    std::string block = ProtoBlock(proto, "enum", "RejectionCode");

    for (RejectionCode code : { RejectionCode::Unspecified, RejectionCode::InvalidRequest, RejectionCode::UnknownOperation,
        RejectionCode::PermissionDenied, RejectionCode::Unavailable, RejectionCode::Internal, RejectionCode::NotFound, RejectionCode::Conflict })
    {
        rapidjson::Document document;
        document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = Rejection{ .Code = code } }).c_str());
        std::string name = document["rejection"]["code"].GetString();
        CHECK_THAT(block, Catch::Matchers::ContainsSubstring(name + " = " + std::to_string(uint32(code)) + ";"));
    }
}

TEST_CASE("Rejection details are written with the enum names of admin_api.proto", "[admin]")
{
    std::string proto = ReadAdminProto();
    std::string block = ProtoBlock(proto, "enum", "RejectionDetail");

    for (uint32 detail = uint32(RejectionDetail::Unspecified); detail <= uint32(RejectionDetail::TargetHigherSecurity); ++detail)
    {
        rapidjson::Document document;
        document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = Rejection{ .Detail = RejectionDetail(detail) } }).c_str());
        std::string name = document["rejection"]["detail"].GetString();
        CHECK_THAT(block, Catch::Matchers::ContainsSubstring(name + " = " + std::to_string(detail) + ";"));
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

TEST_CASE("Item deliveries are written with the enum names of admin_api.proto", "[admin]")
{
    std::string proto = ReadAdminProto();
    std::string block = ProtoBlock(proto, "enum", "ItemDelivery");

    for (ItemDelivery delivery : { ItemDelivery::Unspecified, ItemDelivery::Bags, ItemDelivery::Mail, ItemDelivery::BagsAndMail })
    {
        rapidjson::Document document;
        document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = GiveItemResponse{ .Delivery = delivery } }).c_str());
        std::string name = document["giveItem"]["delivery"].GetString();
        CHECK_THAT(block, Catch::Matchers::ContainsSubstring(name + " = " + std::to_string(uint32(delivery)) + ";"));
    }
}

TEST_CASE("Ban targets are written with the enum names of admin_api.proto", "[admin]")
{
    std::string proto = ReadAdminProto();
    std::string block = ProtoBlock(proto, "enum", "BanTarget");

    for (BanTarget target : { BanTarget::Unspecified, BanTarget::Account, BanTarget::Character, BanTarget::Ip })
    {
        rapidjson::Document document;
        document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = BanResponse{ .Target = target } }).c_str());
        std::string name = document["ban"]["target"].GetString();
        CHECK_THAT(block, Catch::Matchers::ContainsSubstring(name + " = " + std::to_string(uint32(target)) + ";"));
    }
}

TEST_CASE("Template kinds are written with the enum names of admin_api.proto", "[admin]")
{
    std::string proto = ReadAdminProto();
    std::string block = ProtoBlock(proto, "enum", "TemplateKind");

    for (TemplateKind kind : { TemplateKind::Unspecified, TemplateKind::Quest, TemplateKind::Creature, TemplateKind::GameObject, TemplateKind::Item })
    {
        rapidjson::Document document;
        document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = GetTemplateResponse{ .Kind = kind } }).c_str());
        std::string name = document["getTemplate"]["kind"].GetString();
        CHECK_THAT(block, Catch::Matchers::ContainsSubstring(name + " = " + std::to_string(uint32(kind)) + ";"));
    }
}

TEST_CASE("Spell layers are written with the enum names of admin_api.proto", "[admin]")
{
    std::string proto = ReadAdminProto();
    std::string block = ProtoBlock(proto, "enum", "SpellLayer");

    for (SpellLayer layer : { SpellLayer::Unspecified, SpellLayer::Db2, SpellLayer::Hotfix, SpellLayer::Serverside, SpellLayer::Correction,
        SpellLayer::Classic })
    {
        rapidjson::Document document;
        document.Parse(ToJson(AdminResponse{ .RequestId = "r",
            .Result = GetSpellInfoResponse{ .Fields = { { .Layer = layer, .Below = { { .Layer = layer } } } } } }).c_str());
        std::string name = document["getSpellInfo"]["fields"][0]["layer"].GetString();
        CHECK_THAT(block, Catch::Matchers::ContainsSubstring(name + " = " + std::to_string(uint32(layer)) + ";"));
        CHECK(std::string(document["getSpellInfo"]["fields"][0]["below"][0]["layer"].GetString()) == name);
    }
}

TEST_CASE("Announce types are written with the enum names of admin_api.proto", "[admin]")
{
    std::string proto = ReadAdminProto();
    std::string block = ProtoBlock(proto, "enum", "AnnounceType");

    for (AnnounceType type : { AnnounceType::Unspecified, AnnounceType::Chat, AnnounceType::Notify, AnnounceType::RaidWarning,
        AnnounceType::Launcher })
    {
        rapidjson::Document document;
        document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = AnnounceResponse{ .Type = type } }).c_str());
        std::string name = document["announce"]["type"].GetString();
        CHECK_THAT(block, Catch::Matchers::ContainsSubstring(name + " = " + std::to_string(uint32(type)) + ";"));
    }
}

TEST_CASE("The new requests use the field names of admin_api.proto", "[admin]")
{
    std::string proto = ReadAdminProto();

    CHECK(ProtoJsonNames(ProtoBlock(proto, "message", "GiveItemRequest")) == std::vector<std::string>{ "characterGuid", "itemId", "count", "reason" });
    CHECK(ProtoJsonNames(ProtoBlock(proto, "message", "SendMailRequest"))
        == std::vector<std::string>{ "characterGuid", "subject", "body", "money", "items", "reason" });
    CHECK(ProtoJsonNames(ProtoBlock(proto, "message", "ItemGrant")) == std::vector<std::string>{ "itemId", "count" });
    CHECK(ProtoJsonNames(ProtoBlock(proto, "message", "TeleportRequest"))
        == std::vector<std::string>{ "characterGuid", "mapId", "positionX", "positionY", "positionZ", "orientation", "reason" });
    CHECK(ProtoJsonNames(ProtoBlock(proto, "message", "TeleportToPlayerRequest"))
        == std::vector<std::string>{ "characterGuid", "targetCharacterGuid", "reason" });
    CHECK(ProtoJsonNames(ProtoBlock(proto, "message", "SummonRequest")) == std::vector<std::string>{ "characterGuid", "reason" });
    CHECK(ProtoJsonNames(ProtoBlock(proto, "message", "UnstuckRequest")) == std::vector<std::string>{ "characterGuid", "reason" });
    CHECK(ProtoJsonNames(ProtoBlock(proto, "message", "SetAtLoginFlagsRequest"))
        == std::vector<std::string>{ "characterGuid", "rename", "customize", "reason" });
    CHECK(ProtoJsonNames(ProtoBlock(proto, "message", "RenameCharacterRequest")) == std::vector<std::string>{ "characterGuid", "newName", "reason" });
    CHECK(ProtoJsonNames(ProtoBlock(proto, "message", "KickRequest")) == std::vector<std::string>{ "characterGuid", "reason" });
    CHECK(ProtoJsonNames(ProtoBlock(proto, "message", "MuteRequest")) == std::vector<std::string>{ "characterGuid", "durationMinutes", "reason" });
    CHECK(ProtoJsonNames(ProtoBlock(proto, "message", "BanRequest"))
        == std::vector<std::string>{ "characterGuid", "target", "durationSeconds", "reason" });
    CHECK(ProtoJsonNames(ProtoBlock(proto, "message", "AnnounceRequest")) == std::vector<std::string>{ "type", "text", "durationSeconds" });
    for (std::string message : { "SpawnCreatureRequest", "SpawnGameObjectRequest" })
        CHECK(ProtoJsonNames(ProtoBlock(proto, "message", message)) == std::vector<std::string>{ "entry", "mapId", "instanceId", "positionX", "positionY",
            "positionZ", "orientation", "persistent", "phaseId", "despawnAfterSeconds", "reason" });
    CHECK(ProtoJsonNames(ProtoBlock(proto, "message", "SpawnRef")) == std::vector<std::string>{ "kind", "spawnId", "guid" });
    CHECK_THAT(proto, Catch::Matchers::ContainsSubstring("uint32 map_id = 4;\n  uint32 instance_id = 5;\n}"));
    CHECK(ProtoJsonNames(ProtoBlock(proto, "message", "DeleteSpawnRequest")) == std::vector<std::string>{ "spawn", "reason" });
    CHECK(ProtoJsonNames(ProtoBlock(proto, "message", "MoveSpawnRequest"))
        == std::vector<std::string>{ "spawn", "positionX", "positionY", "positionZ", "orientation", "reason" });
    CHECK(ProtoJsonNames(ProtoBlock(proto, "message", "ListSpawnsNearRequest"))
        == std::vector<std::string>{ "mapId", "instanceId", "positionX", "positionY", "positionZ", "radius", "limit", "kind", "entry" });
    CHECK(ProtoJsonNames(ProtoBlock(proto, "message", "ListCommandsRequest")).empty());
    CHECK(ProtoJsonNames(ProtoBlock(proto, "message", "RunCommandRequest")) == std::vector<std::string>{ "text" });
    CHECK(ProtoJsonNames(ProtoBlock(proto, "message", "ListReloadTablesRequest")).empty());
    CHECK(ProtoJsonNames(ProtoBlock(proto, "message", "ReloadTableRequest")) == std::vector<std::string>{ "table", "entries" });
    CHECK(ProtoJsonNames(ProtoBlock(proto, "message", "GetTemplateRequest")) == std::vector<std::string>{ "kind", "id" });
    CHECK(ProtoJsonNames(ProtoBlock(proto, "message", "GetSpellInfoRequest")) == std::vector<std::string>{ "spellId", "difficulty" });
    CHECK(ProtoJsonNames(ProtoBlock(proto, "message", "GetLiveObjectRequest")) == std::vector<std::string>{ "spawn" });
    CHECK(ProtoJsonNames(ProtoBlock(proto, "message", "GetQuestHoldersRequest")) == std::vector<std::string>{ "questId" });
    CHECK(ProtoJsonNames(ProtoBlock(proto, "message", "ReloadShopRequest")).empty());
    CHECK(ProtoJsonNames(ProtoBlock(proto, "message", "CancelGoldListingRequest")) == std::vector<std::string>{ "listingId" });
    CHECK(ProtoJsonNames(ProtoBlock(proto, "message", "AddonTicketAnswerRequest")) == std::vector<std::string>{ "viewerGuid", "messageId", "error", "fields" });
    CHECK(ProtoJsonNames(ProtoBlock(proto, "message", "AddonField")) == std::vector<std::string>{ "key", "value" });
}

TEST_CASE("A SpawnCreature request names the entry, where it stands, whether it is persistent, its phase, its timer and the reason", "[admin]")
{
    auto parsed = ParseAdminRequest(OperationJson("spawnCreature", R"({"entry":3100,"mapId":1,"instanceId":0,"positionX":-618.5,)"
        R"("positionY":-4251.75,"positionZ":38.75,"orientation":3.5,"phaseId":169,"despawnAfterSeconds":600,"reason":" event 4 "})"));

    REQUIRE(std::holds_alternative<AdminRequest>(parsed));
    AdminRequest const& request = std::get<AdminRequest>(parsed);
    CHECK(request.Op == Operation::SpawnCreature);
    CHECK(request.Spawn.Entry == 3100);
    CHECK(request.Spawn.MapId == 1);
    CHECK(request.Spawn.InstanceId == 0);
    CHECK(request.Spawn.PositionX == -618.5f);
    CHECK(request.Spawn.PositionY == -4251.75f);
    CHECK(request.Spawn.PositionZ == 38.75f);
    CHECK(request.Spawn.Orientation == 3.5f);
    CHECK_FALSE(request.Spawn.Persistent);
    CHECK(request.Spawn.PhaseId == 169);
    CHECK(request.Spawn.DespawnAfterSeconds == 600);
    CHECK(request.Spawn.Reason == "event 4");
}

TEST_CASE("A persistent SpawnGameObject request takes proto field names and needs no reason on the worldserver", "[admin]")
{
    auto parsed = ParseAdminRequest(OperationJson("spawn_game_object", R"({"entry":"1731","map_id":0,"position_x":-9000,"position_y":400,)"
        R"("position_z":"93.5","persistent":true})"));

    REQUIRE(std::holds_alternative<AdminRequest>(parsed));
    AdminRequest const& request = std::get<AdminRequest>(parsed);
    CHECK(request.Op == Operation::SpawnGameObject);
    CHECK(request.Spawn.Entry == 1731);
    CHECK(request.Spawn.MapId == 0);
    CHECK(request.Spawn.PositionX == -9000.0f);
    CHECK(request.Spawn.PositionZ == 93.5f);
    CHECK(request.Spawn.Orientation == 0.0f);
    CHECK(request.Spawn.Persistent);
    CHECK(request.Spawn.PhaseId == 0);
    CHECK(request.Spawn.DespawnAfterSeconds == 0);
    CHECK(request.Spawn.Reason.empty());
}

TEST_CASE("A spawn needs an entry, finite coordinates and a reason of at most 255 bytes", "[admin]")
{
    for (std::string op : { "spawnCreature", "spawnGameObject" })
    {
        CHECK(RejectionOf(OperationJson(op, R"({"mapId":0})")).Code == RejectionCode::InvalidRequest);
        CHECK(RejectionOf(OperationJson(op, R"({"entry":0})")).Code == RejectionCode::InvalidRequest);
        CHECK(RejectionOf(OperationJson(op, R"({"entry":-1})")).Code == RejectionCode::InvalidRequest);
        CHECK(RejectionOf(OperationJson(op, R"({"entry":1,"positionX":"west"})")).Code == RejectionCode::InvalidRequest);
        CHECK(RejectionOf(OperationJson(op, R"({"entry":1,"positionY":1e300})")).Code == RejectionCode::InvalidRequest);
        CHECK(RejectionOf(OperationJson(op, R"({"entry":1,"persistent":"yes"})")).Code == RejectionCode::InvalidRequest);
        CHECK(RejectionOf(OperationJson(op, R"({"entry":1,"mapId":-1})")).Code == RejectionCode::InvalidRequest);
        CHECK(RejectionOf(OperationJson(op, R"({"entry":1,"reason":")" + std::string(256, 'a') + R"("})")).Code == RejectionCode::InvalidRequest);
        CHECK(RejectionOf(OperationJson(op, R"({"entry":1,"reason":7})")).Code == RejectionCode::InvalidRequest);
        CHECK(std::holds_alternative<AdminRequest>(ParseAdminRequest(OperationJson(op, R"({"entry":1,"reason":")" + std::string(255, 'a') + R"("})"))));
        CHECK(std::holds_alternative<AdminRequest>(ParseAdminRequest(OperationJson(op, R"({"entry":1,"reason":"   "})"))));
    }
}

TEST_CASE("A temporary spawn despawns after at most seven days, a persistent one has no timer and no instance", "[admin]")
{
    auto week = ParseAdminRequest(OperationJson("spawnCreature", R"({"entry":1,"despawnAfterSeconds":604800})"));
    REQUIRE(std::holds_alternative<AdminRequest>(week));
    CHECK(std::get<AdminRequest>(week).Spawn.DespawnAfterSeconds == 604800);

    auto instanced = ParseAdminRequest(OperationJson("spawnCreature", R"({"entry":1,"mapId":33,"instanceId":4})"));
    REQUIRE(std::holds_alternative<AdminRequest>(instanced));
    CHECK(std::get<AdminRequest>(instanced).Spawn.InstanceId == 4);

    CHECK(RejectionOf(OperationJson("spawnCreature", R"({"entry":1,"despawnAfterSeconds":604801})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("spawnGameObject", R"({"entry":1,"persistent":true,"despawnAfterSeconds":60})")).Code
        == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("spawnCreature", R"({"entry":1,"persistent":true,"instanceId":1})")).Code == RejectionCode::InvalidRequest);
}

TEST_CASE("A DeleteSpawn request names a persistent spawn by kind and spawn id", "[admin]")
{
    auto parsed = ParseAdminRequest(OperationJson("deleteSpawn", R"({"spawn":{"kind":"SPAWN_KIND_CREATURE","spawnId":"3110001"},"reason":"wrong npc"})"));

    REQUIRE(std::holds_alternative<AdminRequest>(parsed));
    AdminRequest const& request = std::get<AdminRequest>(parsed);
    CHECK(request.Op == Operation::DeleteSpawn);
    CHECK(request.DeleteSpawn.Spawn.Kind == SpawnKind::Creature);
    CHECK(request.DeleteSpawn.Spawn.SpawnId == 3110001);
    CHECK(request.DeleteSpawn.Spawn.Guid.IsEmpty());
    CHECK(request.DeleteSpawn.Spawn.IsPersistent());
    CHECK(request.DeleteSpawn.Reason == "wrong npc");
}

TEST_CASE("A DeleteSpawn request names a temporary spawn by its guid, map and instance", "[admin]")
{
    auto parsed = ParseAdminRequest(OperationJson("delete_spawn",
        R"({"spawn":{"kind":2,"guid":"GameObject-0-1-36-0-1731-000000002A","map_id":36,"instance_id":"5"}})"));

    REQUIRE(std::holds_alternative<AdminRequest>(parsed));
    SpawnRef const& spawn = std::get<AdminRequest>(parsed).DeleteSpawn.Spawn;
    CHECK(spawn.Kind == SpawnKind::GameObject);
    CHECK(spawn.SpawnId == 0);
    CHECK_FALSE(spawn.IsPersistent());
    CHECK(spawn.Guid.IsGameObject());
    CHECK(spawn.Guid.GetEntry() == 1731);
    CHECK(spawn.Guid.GetCounter() == 42);
    CHECK(spawn.MapId == 36);
    CHECK(spawn.InstanceId == 5);

    auto vehicle = ParseAdminRequest(OperationJson("deleteSpawn", R"({"spawn":{"kind":1,"guid":"Vehicle-0-1-1-0-33109-0000000010","mapId":1}})"));
    REQUIRE(std::holds_alternative<AdminRequest>(vehicle));
    CHECK(std::get<AdminRequest>(vehicle).DeleteSpawn.Spawn.Guid.IsVehicle());
}

TEST_CASE("A spawn reference needs a kind and exactly one valid id that fits the kind and the map", "[admin]")
{
    for (std::string spawn : {
        R"({"spawnId":1})",
        R"({"kind":"SPAWN_KIND_UNSPECIFIED","spawnId":1})",
        R"({"kind":3,"spawnId":1})",
        R"({"kind":"creature","spawnId":1})",
        R"({"kind":1})",
        R"({"kind":1,"spawnId":0})",
        R"({"kind":1,"spawnId":-4})",
        R"({"kind":1,"spawnId":1,"guid":"Creature-0-1-1-0-3100-0000001A2B","mapId":1})",
        R"({"kind":1,"guid":""})",
        R"({"kind":1,"guid":"Creature-0-1-1-0-3100"})",
        R"({"kind":1,"guid":"Creature-0-1-1-0-3100-0000001A2B","mapId":0})",
        R"({"kind":2,"guid":"Creature-0-1-1-0-3100-0000001A2B","mapId":1})",
        R"({"kind":1,"guid":"GameObject-0-1-1-0-1731-000000002A","mapId":1})",
        R"({"kind":1,"guid":"Player-1-0000002A"})",
        R"({"kind":1,"guid":42})" })
        CHECK(RejectionOf(OperationJson("deleteSpawn", R"({"spawn":)" + spawn + "}")).Code == RejectionCode::InvalidRequest);

    CHECK(RejectionOf(OperationJson("deleteSpawn", R"({})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("deleteSpawn", R"({"spawn":7})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("deleteSpawn", R"({"spawn":{"kind":1,"spawnId":1},"reason":")" + std::string(256, 'a') + R"("})")).Code
        == RejectionCode::InvalidRequest);
}

TEST_CASE("A MoveSpawn request names the spawn, where it goes and the reason", "[admin]")
{
    auto parsed = ParseAdminRequest(OperationJson("moveSpawn", R"({"spawn":{"kind":"SPAWN_KIND_GAME_OBJECT","spawnId":77},)"
        R"("positionX":-8913.25,"positionY":554.5,"positionZ":"93.75","orientation":1.5,"reason":" layout "})"));

    REQUIRE(std::holds_alternative<AdminRequest>(parsed));
    AdminRequest const& request = std::get<AdminRequest>(parsed);
    CHECK(request.Op == Operation::MoveSpawn);
    CHECK(request.MoveSpawn.Spawn.Kind == SpawnKind::GameObject);
    CHECK(request.MoveSpawn.Spawn.SpawnId == 77);
    CHECK(request.MoveSpawn.PositionX == -8913.25f);
    CHECK(request.MoveSpawn.PositionY == 554.5f);
    CHECK(request.MoveSpawn.PositionZ == 93.75f);
    CHECK(request.MoveSpawn.Orientation == 1.5f);
    CHECK(request.MoveSpawn.Reason == "layout");

    CHECK(RejectionOf(OperationJson("move_spawn", R"({"spawn":{"kind":1},"positionX":1})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("moveSpawn", R"({"spawn":{"kind":1,"spawnId":1},"positionZ":"high"})")).Code == RejectionCode::InvalidRequest);
}

TEST_CASE("A ListSpawnsNear request names the map, the instance, the centre, the radius, the limit and optional filters", "[admin]")
{
    auto parsed = ParseAdminRequest(OperationJson("listSpawnsNear", R"({"mapId":0,"instanceId":0,"positionX":-8913.25,"positionY":554.5,)"
        R"("positionZ":93.75,"radius":40,"limit":20,"kind":"SPAWN_KIND_CREATURE","entry":68})"));

    REQUIRE(std::holds_alternative<AdminRequest>(parsed));
    AdminRequest const& request = std::get<AdminRequest>(parsed);
    CHECK(request.Op == Operation::ListSpawnsNear);
    CHECK(request.ListSpawnsNear.MapId == 0);
    CHECK(request.ListSpawnsNear.PositionX == -8913.25f);
    CHECK(request.ListSpawnsNear.PositionY == 554.5f);
    CHECK(request.ListSpawnsNear.PositionZ == 93.75f);
    CHECK(request.ListSpawnsNear.Radius == 40.0f);
    CHECK(request.ListSpawnsNear.Limit == 20);
    CHECK(request.ListSpawnsNear.Kind == SpawnKind::Creature);
    CHECK(request.ListSpawnsNear.Entry == 68);
}

TEST_CASE("ListSpawnsNear searches up to 250 yards, lists 100 spawns without a limit and at most 500", "[admin]")
{
    auto defaults = ParseAdminRequest(OperationJson("list_spawns_near", R"({"map_id":1,"instance_id":3,"radius":250})"));
    REQUIRE(std::holds_alternative<AdminRequest>(defaults));
    ListSpawnsNearRequest const& list = std::get<AdminRequest>(defaults).ListSpawnsNear;
    CHECK(list.MapId == 1);
    CHECK(list.InstanceId == 3);
    CHECK(list.Radius == 250.0f);
    CHECK(list.Limit == DefaultSpawnSearchResults);
    CHECK(list.Kind == SpawnKind::Unspecified);
    CHECK(list.Entry == 0);

    auto most = ParseAdminRequest(OperationJson("listSpawnsNear", R"({"radius":1,"limit":500,"kind":2})"));
    REQUIRE(std::holds_alternative<AdminRequest>(most));
    CHECK(std::get<AdminRequest>(most).ListSpawnsNear.Limit == 500);
    CHECK(std::get<AdminRequest>(most).ListSpawnsNear.Kind == SpawnKind::GameObject);

    CHECK(RejectionOf(OperationJson("listSpawnsNear", R"({})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("listSpawnsNear", R"({"radius":0})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("listSpawnsNear", R"({"radius":-5})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("listSpawnsNear", R"({"radius":250.5})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("listSpawnsNear", R"({"radius":10,"limit":501})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("listSpawnsNear", R"({"radius":10,"kind":7})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("listSpawnsNear", R"({"radius":10,"positionX":"x"})")).Code == RejectionCode::InvalidRequest);
}

namespace
{
AdminRequest RequestOf(std::string const& operation, std::string const& body)
{
    auto parsed = ParseAdminRequest(OperationJson(operation, body));
    REQUIRE(std::holds_alternative<AdminRequest>(parsed));
    return std::get<AdminRequest>(parsed);
}
}

TEST_CASE("Every world spawn operation needs the world spawn permission", "[admin]")
{
    std::set<uint32> everythingElse = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_SERVER_VIEW, rbac::RBAC_PERM_ADMIN_SERVER_CONTROL,
        rbac::RBAC_PERM_ADMIN_CHAR_VIEW, rbac::RBAC_PERM_ADMIN_CHAR_MODIFY, rbac::RBAC_PERM_ADMIN_ITEM_GRANT, rbac::RBAC_PERM_ADMIN_SANCTION,
        rbac::RBAC_PERM_ADMIN_ROLES_MANAGE, rbac::RBAC_PERM_ADMIN_SERVER_DIAGNOSTICS, rbac::RBAC_PERM_ADMIN_ANNOUNCE,
        rbac::RBAC_PERM_ADMIN_WORLD_SPAWN_PERSISTENT };
    std::set<uint32> spawner = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_WORLD_SPAWN };

    for (Operation op : { Operation::SpawnCreature, Operation::SpawnGameObject, Operation::DeleteSpawn, Operation::MoveSpawn, Operation::ListSpawnsNear })
    {
        CHECK(RequiredPermission(op) == 1110);
        CHECK_FALSE(CheckPermission(op, spawner).has_value());
        Optional<Rejection> denied = CheckPermission(op, everythingElse);
        REQUIRE(denied.has_value());
        CHECK(denied->Code == RejectionCode::PermissionDenied);
        CHECK(denied->RequiredPermission == 1110);
    }

    CHECK(OperationName(Operation::SpawnCreature) == "spawnCreature");
    CHECK(OperationName(Operation::SpawnGameObject) == "spawnGameObject");
    CHECK(OperationName(Operation::DeleteSpawn) == "deleteSpawn");
    CHECK(OperationName(Operation::MoveSpawn) == "moveSpawn");
    CHECK(OperationName(Operation::ListSpawnsNear) == "listSpawnsNear");
}

TEST_CASE("Persistent spawns and changes to them also need the persistent world spawn permission, checked after the world spawn permission", "[admin]")
{
    std::set<uint32> gameMaster = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_WORLD_SPAWN };
    std::set<uint32> seniorGameMaster = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_WORLD_SPAWN, rbac::RBAC_PERM_ADMIN_WORLD_SPAWN_PERSISTENT };
    std::set<uint32> persistentOnly = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_WORLD_SPAWN_PERSISTENT };

    CHECK(rbac::RBAC_PERM_ADMIN_WORLD_SPAWN_PERSISTENT == 1121);

    std::vector<AdminRequest> persistent = {
        RequestOf("spawnCreature", R"({"entry":1,"persistent":true})"),
        RequestOf("spawnGameObject", R"({"entry":1,"persistent":true})"),
        RequestOf("deleteSpawn", R"({"spawn":{"kind":1,"spawnId":5}})"),
        RequestOf("moveSpawn", R"({"spawn":{"kind":2,"spawnId":5}})") };
    for (AdminRequest const& request : persistent)
    {
        CHECK_FALSE(CheckPermission(request, seniorGameMaster).has_value());

        Optional<Rejection> denied = CheckPermission(request, gameMaster);
        REQUIRE(denied.has_value());
        CHECK(denied->Code == RejectionCode::PermissionDenied);
        CHECK(denied->RequiredPermission == 1121);

        Optional<Rejection> first = CheckPermission(request, persistentOnly);
        REQUIRE(first.has_value());
        CHECK(first->RequiredPermission == 1110);
    }

    std::vector<AdminRequest> temporary = {
        RequestOf("spawnCreature", R"({"entry":1})"),
        RequestOf("spawnGameObject", R"({"entry":1,"persistent":false})"),
        RequestOf("deleteSpawn", R"({"spawn":{"kind":1,"guid":"Creature-0-1-1-0-3100-0000001A2B","mapId":1}})"),
        RequestOf("moveSpawn", R"({"spawn":{"kind":2,"guid":"GameObject-0-1-0-0-1731-000000002A"}})"),
        RequestOf("listSpawnsNear", R"({"radius":10})") };
    for (AdminRequest const& request : temporary)
    {
        CHECK_FALSE(CheckPermission(request, gameMaster).has_value());
        Optional<Rejection> denied = CheckPermission(request, persistentOnly);
        REQUIRE(denied.has_value());
        CHECK(denied->RequiredPermission == 1110);
    }

    CHECK_FALSE(CheckPermission(RequestOf("announce", R"({"type":1,"text":"x"})"), { rbac::RBAC_PERM_ADMIN_ANNOUNCE }).has_value());
}

TEST_CASE("Spawn kinds are written with the enum names of admin_api.proto", "[admin]")
{
    std::string proto = ReadAdminProto();
    std::string block = ProtoBlock(proto, "enum", "SpawnKind");

    for (SpawnKind kind : { SpawnKind::Unspecified, SpawnKind::Creature, SpawnKind::GameObject })
    {
        rapidjson::Document document;
        document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = DeleteSpawnResponse{ .Spawn = { .Kind = kind } } }).c_str());
        std::string name = document["deleteSpawn"]["spawn"]["kind"].GetString();
        CHECK_THAT(block, Catch::Matchers::ContainsSubstring(name + " = " + std::to_string(uint32(kind)) + ";"));
    }
}

TEST_CASE("A spawn answer names the spawn, whether it is persistent, where it stands and whether it is in the world", "[admin]")
{
    SpawnInfo spawn{ .Kind = SpawnKind::Creature, .Entry = 3100, .Name = "Kolkar Drudge", .Persistent = false, .SpawnId = 0,
        .Guid = "Creature-0-1-1-0-3100-0000001A2B", .MapId = 1, .InstanceId = 0, .PositionX = -618.5f, .PositionY = -4251.75f, .PositionZ = 38.75f,
        .Orientation = 3.5f, .PhaseId = 169, .GridLoaded = true, .InWorld = true, .Distance = 0.0f, .DespawnAtUnix = 1796000600, .State = LiveState::Alive };

    CHECK(ToJson(AdminResponse{ .RequestId = "req-30", .Result = SpawnResult{ .Op = Operation::SpawnCreature, .Spawn = spawn } })
        == R"({"requestId":"req-30","spawnCreature":{"spawn":{"kind":"SPAWN_KIND_CREATURE","entry":3100,"name":"Kolkar Drudge","persistent":false,)"
        R"("spawnId":"0","guid":"Creature-0-1-1-0-3100-0000001A2B","mapId":1,"instanceId":0,"positionX":-618.5,"positionY":-4251.75,)"
        R"("positionZ":38.75,"orientation":3.5,"phaseId":169,"gridLoaded":true,"inWorld":true,"distance":0.0,"despawnAtUnix":"1796000600",)"
        R"("liveState":"LIVE_STATE_ALIVE","respawnAtUnix":"0"}}})");

    std::string moved = ToJson(AdminResponse{ .RequestId = "r", .Result = SpawnResult{ .Op = Operation::MoveSpawn,
        .Spawn = { .Kind = SpawnKind::GameObject, .Persistent = true, .SpawnId = 77 } } });
    CHECK_THAT(moved, Catch::Matchers::StartsWith(R"({"requestId":"r","moveSpawn":{"spawn":{"kind":"SPAWN_KIND_GAME_OBJECT",)"));
    CHECK_THAT(moved, Catch::Matchers::ContainsSubstring(R"("persistent":true,"spawnId":"77","guid":"",)"));

    CHECK(ToJson(AdminResponse{ .RequestId = "r", .Result = SpawnResult{ .Op = Operation::SpawnGameObject } })
        .starts_with(R"({"requestId":"r","spawnGameObject":{)"));
    CHECK(ToJson(AdminResponse{ .RequestId = "r", .Result = DeleteSpawnResponse{ .ObjectsRemoved = 2 } }).ends_with(R"("objectsRemoved":2}})"));
    CHECK(HttpStatusFor(AdminResponse{ .RequestId = "r", .Result = SpawnResult{} }) == 200);
}

TEST_CASE("A ListSpawnsNear answer lists the spawns, how many were found and whether the list was cut", "[admin]")
{
    std::string json = ToJson(AdminResponse{ .RequestId = "r", .Result = ListSpawnsNearResponse{ .Spawns = {
        SpawnInfo{ .Kind = SpawnKind::Creature, .Entry = 68, .Persistent = true, .SpawnId = 79911, .Distance = 1.5f },
        SpawnInfo{ .Kind = SpawnKind::GameObject, .Entry = 1731, .Distance = 12.25f } }, .TotalFound = 7, .Truncated = true } });

    rapidjson::Document document;
    document.Parse(json.c_str());
    REQUIRE(document["listSpawnsNear"]["spawns"].Size() == 2);
    CHECK(std::string(document["listSpawnsNear"]["spawns"][0]["spawnId"].GetString()) == "79911");
    CHECK(document["listSpawnsNear"]["spawns"][1]["distance"].GetDouble() == 12.25);
    CHECK(json.ends_with(R"(],"totalFound":7,"truncated":true}})"));
}

TEST_CASE("A ListSpawnsNear answer tells for each spawn its live state and when it respawns", "[admin]")
{
    std::string json = ToJson(AdminResponse{ .RequestId = "r", .Result = ListSpawnsNearResponse{ .Spawns = {
        SpawnInfo{ .Kind = SpawnKind::Creature, .Entry = 68, .Persistent = true, .SpawnId = 79911, .State = LiveState::Respawning,
            .RespawnAtUnix = 1796000900 } }, .TotalFound = 1 } });

    rapidjson::Document document;
    document.Parse(json.c_str());
    CHECK(std::string(document["listSpawnsNear"]["spawns"][0]["liveState"].GetString()) == "LIVE_STATE_RESPAWNING");
    CHECK(std::string(document["listSpawnsNear"]["spawns"][0]["respawnAtUnix"].GetString()) == "1796000900");
}

TEST_CASE("Live states are written with the enum names of admin_api.proto", "[admin]")
{
    std::string proto = ReadAdminProto();
    std::string block = ProtoBlock(proto, "enum", "LiveState");

    for (LiveState state : { LiveState::Unspecified, LiveState::GridNotLoaded, LiveState::Alive, LiveState::Dead, LiveState::Respawning,
        LiveState::NotSpawned })
    {
        rapidjson::Document document;
        document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = GetLiveObjectResponse{ .Spawn = { .State = state } } }).c_str());
        std::string name = document["getLiveObject"]["spawn"]["liveState"].GetString();
        CHECK_THAT(block, Catch::Matchers::ContainsSubstring(name + " = " + std::to_string(uint32(state)) + ";"));
    }
}

TEST_CASE("A spawn with an object in the world is alive, a corpse is dead", "[admin]")
{
    for (bool gridLoaded : { true, false })
    {
        CHECK(DeriveLiveState(LiveObjectCondition::Alive, gridLoaded, 0) == LiveState::Alive);
        CHECK(DeriveLiveState(LiveObjectCondition::Corpse, gridLoaded, 1796000900) == LiveState::Dead);
    }
}

TEST_CASE("A spawn without an object respawns when a respawn is pending, otherwise it is not spawned or its grid is not loaded", "[admin]")
{
    CHECK(DeriveLiveState(LiveObjectCondition::Absent, true, 1796000900) == LiveState::Respawning);
    CHECK(DeriveLiveState(LiveObjectCondition::Absent, true, 0) == LiveState::NotSpawned);
    CHECK(DeriveLiveState(LiveObjectCondition::Absent, false, 0) == LiveState::GridNotLoaded);
    CHECK(DeriveLiveState(LiveObjectCondition::Absent, false, 1796000900) == LiveState::GridNotLoaded);
}

TEST_CASE("A despawned object in the world respawns when a respawn is pending, otherwise it is not spawned", "[admin]")
{
    CHECK(DeriveLiveState(LiveObjectCondition::Despawned, true, 1796000900) == LiveState::Respawning);
    CHECK(DeriveLiveState(LiveObjectCondition::Despawned, true, 0) == LiveState::NotSpawned);
}

TEST_CASE("A spawn reports its respawn time only while it respawns or its grid is not loaded", "[admin]")
{
    CHECK(ReportedRespawnAtUnix(LiveState::Respawning, 1796000900) == 1796000900);
    CHECK(ReportedRespawnAtUnix(LiveState::GridNotLoaded, 1796000900) == 1796000900);
    CHECK(ReportedRespawnAtUnix(LiveState::Alive, 1796000900) == 0);
    CHECK(ReportedRespawnAtUnix(LiveState::Dead, 1796000900) == 0);
    CHECK(ReportedRespawnAtUnix(LiveState::NotSpawned, 1796000900) == 0);
}

TEST_CASE("Reading the live object of a spawn needs the content view permission", "[admin]")
{
    std::set<uint32> viewer = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_CONTENT_VIEW };
    std::set<uint32> spawner = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_WORLD_SPAWN, rbac::RBAC_PERM_ADMIN_WORLD_SPAWN_PERSISTENT };

    CHECK(RequiredPermission(Operation::GetLiveObject) == 1117);
    CHECK_FALSE(CheckPermission(Operation::GetLiveObject, viewer).has_value());
    CHECK_FALSE(CheckPermission(RequestOf("getLiveObject", R"({"spawn":{"kind":1,"spawnId":5}})"), viewer).has_value());
    Optional<Rejection> denied = CheckPermission(Operation::GetLiveObject, spawner);
    REQUIRE(denied.has_value());
    CHECK(denied->Code == RejectionCode::PermissionDenied);
    CHECK(denied->RequiredPermission == 1117);
    CHECK(OperationName(Operation::GetLiveObject) == "getLiveObject");
}

TEST_CASE("Listing spawns nearby also works with only the content view permission, changing spawns does not", "[admin]")
{
    std::set<uint32> viewer = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_CONTENT_VIEW };
    std::set<uint32> neither = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_CONTENT_RUN };

    CHECK(RequiredPermission(Operation::ListSpawnsNear) == 1110);
    CHECK_FALSE(CheckPermission(Operation::ListSpawnsNear, viewer).has_value());
    CHECK_FALSE(CheckPermission(RequestOf("listSpawnsNear", R"({"radius":10})"), viewer).has_value());

    Optional<Rejection> denied = CheckPermission(Operation::ListSpawnsNear, neither);
    REQUIRE(denied.has_value());
    CHECK(denied->RequiredPermission == 1110);

    for (Operation op : { Operation::SpawnCreature, Operation::SpawnGameObject, Operation::DeleteSpawn, Operation::MoveSpawn })
    {
        Optional<Rejection> refused = CheckPermission(op, viewer);
        REQUIRE(refused.has_value());
        CHECK(refused->RequiredPermission == 1110);
    }
}

TEST_CASE("A GetLiveObject request names the spawn by spawn id or by guid", "[admin]")
{
    AdminRequest persistent = RequestOf("getLiveObject", R"({"spawn":{"kind":"SPAWN_KIND_CREATURE","spawnId":"79911"}})");
    CHECK(persistent.Op == Operation::GetLiveObject);
    CHECK(persistent.GetLiveObject.Spawn.Kind == SpawnKind::Creature);
    CHECK(persistent.GetLiveObject.Spawn.SpawnId == 79911);

    AdminRequest temporary = RequestOf("get_live_object", R"({"spawn":{"kind":2,"guid":"GameObject-0-1-0-0-1731-000000002A","map_id":0}})");
    CHECK(temporary.Op == Operation::GetLiveObject);
    CHECK(temporary.GetLiveObject.Spawn.Kind == SpawnKind::GameObject);
    CHECK(temporary.GetLiveObject.Spawn.Guid.ToString() == "GameObject-0-1-0-0-1731-000000002A");
    CHECK_FALSE(temporary.GetLiveObject.Spawn.IsPersistent());
}

TEST_CASE("A GetLiveObject request without a spawn is invalid", "[admin]")
{
    CHECK(RejectionOf(OperationJson("getLiveObject", R"({})")).Message == "getLiveObject.spawn must name a spawn");
    CHECK(RejectionOf(OperationJson("getLiveObject", R"({"spawn":{"kind":1}})")).Message == "getLiveObject.spawn must name a spawnId or a guid");
    CHECK(RejectionOf(OperationJson("getLiveObject", R"({"spawn":{"spawnId":5}})")).Code == RejectionCode::InvalidRequest);
}

TEST_CASE("A GetLiveObject response shows the live object next to the spawn data the server loaded", "[admin]")
{
    std::string json = ToJson(AdminResponse{ .RequestId = "r", .Result = GetLiveObjectResponse{
        .Spawn = { .Kind = SpawnKind::Creature, .Entry = 68, .Name = "Stormwind City Guard", .Persistent = true, .SpawnId = 79911,
            .Guid = "Creature-0-1-0-0-68-0000001A2B", .PositionX = -8913.5f, .PositionY = 554.25f, .PositionZ = 93.5f, .Orientation = 0.75f,
            .PhaseId = 169, .GridLoaded = true, .InWorld = true, .State = LiveState::Alive },
        .Health = 42000, .MaxHealth = 42000, .PhaseIds = { 169, 170 }, .AiName = "SmartAI", .ScriptName = "npc_guard", .RespawnDelaySeconds = 300,
        .GameObjectState = 0, .LootState = 0, .LoadedPositionX = -8913.25f, .LoadedPositionY = 554.5f, .LoadedPositionZ = 93.75f,
        .LoadedOrientation = 0.5f, .LoadedPhaseId = 169 } });

    CHECK(json == R"({"requestId":"r","getLiveObject":{"spawn":{"kind":"SPAWN_KIND_CREATURE","entry":68,"name":"Stormwind City Guard",)"
        R"("persistent":true,"spawnId":"79911","guid":"Creature-0-1-0-0-68-0000001A2B","mapId":0,"instanceId":0,"positionX":-8913.5,)"
        R"("positionY":554.25,"positionZ":93.5,"orientation":0.75,"phaseId":169,"gridLoaded":true,"inWorld":true,"distance":0.0,)"
        R"("despawnAtUnix":"0","liveState":"LIVE_STATE_ALIVE","respawnAtUnix":"0"},"health":"42000","maxHealth":"42000","phaseIds":[169,170],)"
        R"("aiName":"SmartAI","scriptName":"npc_guard","respawnDelaySeconds":300,"gameObjectState":0,"lootState":0,)"
        R"("loadedPositionX":-8913.25,"loadedPositionY":554.5,"loadedPositionZ":93.75,"loadedOrientation":0.5,"loadedPhaseId":169}})");
    CHECK(HttpStatusFor(AdminResponse{ .RequestId = "r", .Result = GetLiveObjectResponse{} }) == 200);
}

TEST_CASE("The world spawn rejections name their detail with the enum names of admin_api.proto", "[admin]")
{
    CHECK(ToJson(Reject("r", RejectionCode::NotFound, RejectionDetail::EntryNotFound, "")).ends_with(R"("detail":"REJECTION_DETAIL_ENTRY_NOT_FOUND"}})"));
    CHECK(ToJson(Reject("r", RejectionCode::InvalidRequest, RejectionDetail::EntryNotSpawnable, ""))
        .ends_with(R"("detail":"REJECTION_DETAIL_ENTRY_NOT_SPAWNABLE"}})"));
    CHECK(ToJson(Reject("r", RejectionCode::InvalidRequest, RejectionDetail::MapNotPersistent, ""))
        .ends_with(R"("detail":"REJECTION_DETAIL_MAP_NOT_PERSISTENT"}})"));
    CHECK(ToJson(Reject("r", RejectionCode::NotFound, RejectionDetail::InstanceNotFound, "")).ends_with(R"("detail":"REJECTION_DETAIL_INSTANCE_NOT_FOUND"}})"));
    CHECK(ToJson(Reject("r", RejectionCode::Conflict, RejectionDetail::GridNotLoaded, "")).ends_with(R"("detail":"REJECTION_DETAIL_GRID_NOT_LOADED"}})"));
    CHECK(ToJson(Reject("r", RejectionCode::NotFound, RejectionDetail::SpawnNotFound, "")).ends_with(R"("detail":"REJECTION_DETAIL_SPAWN_NOT_FOUND"}})"));
    CHECK(ToJson(Reject("r", RejectionCode::Conflict, RejectionDetail::SpawnNotManageable, ""))
        .ends_with(R"("detail":"REJECTION_DETAIL_SPAWN_NOT_MANAGEABLE"}})"));
}

TEST_CASE("Listing and running console commands need the raw command permission", "[admin]")
{
    std::set<uint32> everythingElse = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_SERVER_VIEW, rbac::RBAC_PERM_ADMIN_SERVER_CONTROL,
        rbac::RBAC_PERM_ADMIN_CHAR_VIEW, rbac::RBAC_PERM_ADMIN_CHAR_MODIFY, rbac::RBAC_PERM_ADMIN_ITEM_GRANT, rbac::RBAC_PERM_ADMIN_SANCTION,
        rbac::RBAC_PERM_ADMIN_ROLES_MANAGE, rbac::RBAC_PERM_ADMIN_SERVER_DIAGNOSTICS, rbac::RBAC_PERM_ADMIN_ANNOUNCE,
        rbac::RBAC_PERM_ADMIN_WORLD_SPAWN, rbac::RBAC_PERM_ADMIN_WORLD_SPAWN_PERSISTENT };
    std::set<uint32> console = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_COMMAND_RAW };

    for (Operation op : { Operation::ListCommands, Operation::RunCommand })
    {
        CHECK(RequiredPermission(op) == 1112);
        CHECK_FALSE(CheckPermission(op, console).has_value());
        Optional<Rejection> denied = CheckPermission(op, everythingElse);
        REQUIRE(denied.has_value());
        CHECK(denied->Code == RejectionCode::PermissionDenied);
        CHECK(denied->RequiredPermission == 1112);
    }

    CHECK(OperationName(Operation::ListCommands) == "listCommands");
    CHECK(OperationName(Operation::RunCommand) == "runCommand");
}

TEST_CASE("A ListCommands request has no fields and a RunCommand request names the command text", "[admin]")
{
    auto list = ParseAdminRequest(OperationJson("listCommands", "{}"));
    REQUIRE(std::holds_alternative<AdminRequest>(list));
    CHECK(std::get<AdminRequest>(list).Op == Operation::ListCommands);

    auto run = ParseAdminRequest(OperationJson("run_command", R"({"text":"server info"})"));
    REQUIRE(std::holds_alternative<AdminRequest>(run));
    CHECK(std::get<AdminRequest>(run).Op == Operation::RunCommand);
    CHECK(std::get<AdminRequest>(run).RunCommand.Text == "server info");
}

namespace
{
std::string RunCommandText(std::string const& text)
{
    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    writer.String(text.c_str(), rapidjson::SizeType(text.size()));
    auto parsed = ParseAdminRequest(OperationJson("runCommand", R"({"text":)" + std::string(buffer.GetString()) + "}"));
    REQUIRE(std::holds_alternative<AdminRequest>(parsed));
    return std::get<AdminRequest>(parsed).RunCommand.Text;
}
}

TEST_CASE("A command text is trimmed and loses one leading . or !", "[admin]")
{
    CHECK(RunCommandText("  server info \t\n") == "server info");
    CHECK(RunCommandText(".server info") == "server info");
    CHECK(RunCommandText("!saveall") == "saveall");
    CHECK(RunCommandText("  .account set password Thrall a b ") == "account set password Thrall a b");
    CHECK(RunCommandText("..saveall") == ".saveall");
    CHECK(RunCommandText(".!saveall") == "!saveall");
    CHECK(RunCommandText(std::string(255, 'a')) == std::string(255, 'a'));
    CHECK(RunCommandText("." + std::string(255, 'a')) == std::string(255, 'a'));
    CHECK(RunCommandText(". server info") == "server info");
    CHECK(RunCommandText(" ! \tsaveall ") == "saveall");
    CHECK(RunCommandText(".  " + std::string(255, 'a')) == std::string(255, 'a'));
}

TEST_CASE("A command text is 1 to 255 bytes after trimming and the leading . or !", "[admin]")
{
    std::string const limits = "runCommand.text must be 1 to 255 bytes after trimming whitespace and one leading . or !";
    for (std::string body : { std::string("{}"), std::string(R"({"text":""})"), std::string(R"({"text":"   "})"), std::string(R"({"text":"."})"),
        std::string(R"({"text":" ! "})"), std::string(R"({"text":7})"), std::string(R"({"text":["saveall"]})"),
        R"({"text":")" + std::string(256, 'a') + R"("})", R"({"text":"!)" + std::string(256, 'a') + R"("})", std::string(R"({"text":". \t"})"),
        R"({"text":")" + std::string(254, 'a') + "ä" + R"("})" })
    {
        Rejection rejection = RejectionOf(OperationJson("runCommand", body));
        CHECK(rejection.Code == RejectionCode::InvalidRequest);
        CHECK(rejection.Message == limits);
    }
}

namespace
{
std::vector<ConsoleCommand> const ConsoleCommands = {
    { .Name = "server motd", .Help = "Syntax: .server motd", .Permission = 15, .Console = true },
    { .Name = "account set password", .Help = "Syntax: .account set password $account $password $password", .Permission = 11, .Console = true },
    { .Name = "account onlinelist", .Help = "", .Permission = 10, .Console = true },
    { .Name = "account set seclevel", .Help = "Syntax: .account set seclevel", .Permission = 12, .Console = true },
    { .Name = "gps", .Help = "Syntax: .gps", .Permission = 13, .Console = false },
    { .Name = "server info", .Help = "Syntax: .server info", .Permission = 14, .Console = true },
    { .Name = "saveall", .Help = "Syntax: .saveall", .Permission = 17, .Console = true },
    { .Name = "reload config", .Help = "", .Permission = 16, .Console = true } };

std::set<uint32> const Granted = { 10, 11, 13, 14, 15, 16, 17 };

ResolvedCommand Resolved(std::set<uint32> const& granted, std::string_view text)
{
    auto resolved = ResolveCommand(ConsoleCommands, granted, text);
    REQUIRE(std::holds_alternative<ResolvedCommand>(resolved));
    return std::get<ResolvedCommand>(resolved);
}

Rejection Unresolved(std::set<uint32> const& granted, std::string_view text)
{
    auto resolved = ResolveCommand(ConsoleCommands, granted, text);
    REQUIRE(std::holds_alternative<Rejection>(resolved));
    return std::get<Rejection>(resolved);
}
}

TEST_CASE("The command list holds the console commands the operator may run, sorted by name, with help and permission", "[admin]")
{
    ListCommandsResponse list = ListCommands(ConsoleCommands, Granted);

    std::vector<std::string> names;
    for (CommandInfo const& command : list.Commands)
        names.push_back(command.Name);
    CHECK(names == std::vector<std::string>{ "account onlinelist", "account set password", "reload config", "saveall", "server info", "server motd" });
    CHECK(list.Commands[1].Help == "Syntax: .account set password $account $password $password");
    CHECK(list.Commands[1].Permission == 11);
    CHECK(list.Commands[0].Help.empty());

    CHECK(ListCommands(ConsoleCommands, {}).Commands.empty());
    CHECK(ListCommands(ConsoleCommands, { 13 }).Commands.empty());
}

TEST_CASE("A command resolves to its full path and its arguments, with unique abbreviations as in chat", "[admin]")
{
    ResolvedCommand info = Resolved(Granted, "server info");
    CHECK(info.Name == "server info");
    CHECK(info.Arguments.empty());

    ResolvedCommand password = Resolved(Granted, "acc SET pass Thrall  secret secret ");
    CHECK(password.Name == "account set password");
    CHECK(password.Arguments == "Thrall  secret secret");

    CHECK(Resolved(Granted, "se m Welcome to the realm").Name == "server motd");
    CHECK(Resolved(Granted, "se m Welcome to the realm").Arguments == "Welcome to the realm");
    CHECK(Resolved(Granted, "  saveall").Name == "saveall");
    CHECK(Resolved(Granted, "acc s p Thrall a a").Name == "account set password");
}

TEST_CASE("A command that does not exist, is ambiguous or names only a group is not found", "[admin]")
{
    Rejection unknown = Unresolved(Granted, "frobnicate now");
    CHECK(unknown.Code == RejectionCode::NotFound);
    CHECK(unknown.Detail == RejectionDetail::CommandNotFound);
    CHECK(unknown.Message == R"(there is no command "frobnicate now")");

    Rejection ambiguous = Unresolved(Granted, "s");
    CHECK(ambiguous.Code == RejectionCode::NotFound);
    CHECK(ambiguous.Detail == RejectionDetail::CommandNotFound);
    CHECK(ambiguous.Message == R"("s" is ambiguous, it may mean saveall, server)");

    Rejection group = Unresolved(Granted, "server");
    CHECK(group.Code == RejectionCode::NotFound);
    CHECK(group.Detail == RejectionDetail::CommandNotFound);

    CHECK(Unresolved(Granted, "server uptime").Detail == RejectionDetail::CommandNotFound);
    CHECK(Unresolved(Granted, "serverinfo").Detail == RejectionDetail::CommandNotFound);
    CHECK(Unresolved(Granted, "account create Thrall secret").Message == R"(there is no command "account create ***")");
}

TEST_CASE("An operator without the permission of a command cannot run it, even abbreviated", "[admin]")
{
    for (std::string_view text : { "account set seclevel Thrall 3", "ACCOUNT SET SECLEVEL Thrall 3", "acc set sec Thrall 3", "account set s Thrall 3" })
    {
        Rejection denied = Unresolved(Granted, text);
        CHECK(denied.Code == RejectionCode::PermissionDenied);
        CHECK(denied.Detail == RejectionDetail::CommandNotPermitted);
        CHECK(denied.RequiredPermission == 12);
        CHECK(denied.Message == R"(the command "account set seclevel" needs permission 12)");
    }

    Rejection nothing = Unresolved({ rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_COMMAND_RAW }, "server info");
    CHECK(nothing.Code == RejectionCode::PermissionDenied);
    CHECK(nothing.Detail == RejectionDetail::CommandNotPermitted);
    CHECK(nothing.RequiredPermission == 14);

    CHECK(Resolved({ 10, 11, 12 }, "account set seclevel Thrall 3").Name == "account set seclevel");
}

TEST_CASE("A command that needs a character in the game cannot run from the console", "[admin]")
{
    Rejection gps = Unresolved(Granted, "gps");
    CHECK(gps.Code == RejectionCode::InvalidRequest);
    CHECK(gps.Detail == RejectionDetail::CommandNeedsCharacter);
    CHECK(gps.RequiredPermission == 0);
    CHECK(gps.Message == R"(the command "gps" needs a character in the game and cannot run from the console)");

    CHECK(Unresolved({ 10 }, "gps").Detail == RejectionDetail::CommandNotPermitted);
}

TEST_CASE("The admin command handler checks the operator's permissions and has no console privileges", "[admin]")
{
    AdminCommandHandler handler(7, "THRALL", SEC_GAMEMASTER, { rbac::RBAC_PERM_COMMAND_SERVER_INFO });

    CHECK(handler.HasPermission(rbac::RBAC_PERM_COMMAND_SERVER_INFO));
    CHECK_FALSE(handler.HasPermission(rbac::RBAC_PERM_COMMAND_ACCOUNT));
    CHECK_FALSE(handler.HasPermission(rbac::RBAC_PERM_CAN_IGNORE_LOWER_SECURITY_CHECK));
    CHECK_FALSE(handler.HasConsoleSecurity());
    CHECK(handler.GetSecurity() == SEC_GAMEMASTER);
    CHECK(handler.GetAccountId() == 7);
    CHECK(handler.IsConsole());
    CHECK(handler.GetSession() == nullptr);
}

TEST_CASE("A command run by an operator credits the operator's account, the console keeps its own name", "[admin]")
{
    AdminCommandHandler handler(7, "THRALL", SEC_GAMEMASTER, {});
    CHECK(static_cast<ChatHandler const&>(handler).GetCommandAuthor("Server") == "THRALL");

    CliHandler console(nullptr, nullptr);
    CHECK(console.GetCommandAuthor("Server") == "Server");
    CHECK(console.GetCommandAuthor("Console") == "Console");
}

TEST_CASE("The arguments of a command that takes a password or a token are not logged", "[admin]")
{
    CHECK(RedactCommandText("account set password Thrall secret secret") == "account set password ***");
    CHECK(RedactCommandText("acc S p Thrall secret secret") == "acc S p ***");
    CHECK(RedactCommandText("account create Thrall secret") == "account create ***");
    CHECK(RedactCommandText("account set 2fa Thrall JBSWY3DPEHPK3PXP") == "account set 2fa ***");
    CHECK(RedactCommandText("account 2fa setup 123456") == "account 2fa ***");
    CHECK(RedactCommandText("account 2fa remove 123456") == "account 2fa ***");
    CHECK(RedactCommandText("account password old new new") == "account password ***");
    CHECK(RedactCommandText("account email old@x secret new@x new@x") == "account email ***");
    CHECK(RedactCommandText("bnetaccount set password a@b secret secret") == "bnetaccount set password ***");
    CHECK(RedactCommandText("bnet create a@b secret") == "bnet create ***");
    CHECK(RedactCommandText("bnetaccount password old new new") == "bnetaccount password ***");
    CHECK(RedactCommandText("account  set   password   Thrall  a b") == "account set password ***");

    CHECK(RedactCommandText("account set password") == "account set password");
    CHECK(RedactCommandText("account set seclevel Thrall 3") == "account set seclevel Thrall 3");
    CHECK(RedactCommandText("server motd Welcome") == "server motd Welcome");
    CHECK(RedactCommandText("account onlinelist") == "account onlinelist");
    CHECK(RedactCommandText("account") == "account");
}

TEST_CASE("The admin command handler collects every line it is sent, in order", "[admin]")
{
    AdminCommandHandler handler(7, "THRALL", SEC_ADMINISTRATOR, {});
    ChatHandler& chat = handler;

    chat.SendSysMessage("TrinityCore rev. 36dd67c79c");
    chat.SendSysMessage("Connected players: 3\nCharacters in world: 3\n");
    chat.SendSysMessage("first\r\n\r\nthird");
    chat.SendSysMessage("");

    CHECK(handler.GetOutput() == std::vector<std::string>{ "TrinityCore rev. 36dd67c79c", "Connected players: 3", "Characters in world: 3", "first", "",
        "third", "" });
}

TEST_CASE("The command list and a command result are written with the field names of admin_api.proto", "[admin]")
{
    CHECK(ToJson(AdminResponse{ .RequestId = "r", .Result = ListCommandsResponse{ .Commands = {
        CommandInfo{ .Name = "server info", .Help = "Syntax: .server info", .Permission = 725 } } } })
        == R"({"requestId":"r","listCommands":{"commands":[{"name":"server info","help":"Syntax: .server info","permission":725}]}})");
    CHECK(ToJson(AdminResponse{ .RequestId = "r", .Result = ListCommandsResponse{} }) == R"({"requestId":"r","listCommands":{"commands":[]}})");
    CHECK(ToJson(AdminResponse{ .RequestId = "r", .Result = RunCommandResponse{ .Command = "server info", .Success = true,
        .Output = { "TrinityCore rev. 36dd67c79c", "" } } })
        == R"({"requestId":"r","runCommand":{"command":"server info","success":true,"output":["TrinityCore rev. 36dd67c79c",""]}})");
    CHECK(ToJson(AdminResponse{ .RequestId = "r", .Result = RunCommandResponse{ .Command = "account set password" } })
        == R"({"requestId":"r","runCommand":{"command":"account set password","success":false,"output":[]}})");
}

TEST_CASE("The console command rejections name their detail with the enum names of admin_api.proto", "[admin]")
{
    CHECK(ToJson(Reject("r", RejectionCode::NotFound, RejectionDetail::CommandNotFound, "")).ends_with(R"("detail":"REJECTION_DETAIL_COMMAND_NOT_FOUND"}})"));
    CHECK(ToJson(Reject("r", RejectionCode::PermissionDenied, RejectionDetail::CommandNotPermitted, ""))
        .ends_with(R"("detail":"REJECTION_DETAIL_COMMAND_NOT_PERMITTED"}})"));
    CHECK(ToJson(Reject("r", RejectionCode::InvalidRequest, RejectionDetail::CommandNeedsCharacter, ""))
        .ends_with(R"("detail":"REJECTION_DETAIL_COMMAND_NEEDS_CHARACTER"}})"));
}

TEST_CASE("Listing and reloading tables need the content run permission", "[admin]")
{
    std::set<uint32> console = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_COMMAND_RAW, rbac::RBAC_PERM_ADMIN_CONTENT_VIEW };
    std::set<uint32> developer = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_CONTENT_RUN };

    for (Operation op : { Operation::ListReloadTables, Operation::ReloadTable })
    {
        CHECK(RequiredPermission(op) == 1118);
        CHECK_FALSE(CheckPermission(op, developer).has_value());
        Optional<Rejection> denied = CheckPermission(op, console);
        REQUIRE(denied.has_value());
        CHECK(denied->Code == RejectionCode::PermissionDenied);
        CHECK(denied->RequiredPermission == 1118);
    }

    CHECK(OperationName(Operation::ListReloadTables) == "listReloadTables");
    CHECK(OperationName(Operation::ReloadTable) == "reloadTable");
}

namespace
{
std::vector<std::string> TableNames(ListReloadTablesResponse const& list)
{
    std::vector<std::string> names;
    for (ReloadTableInfo const& table : list.Tables)
        names.push_back(table.Name);
    return names;
}
}

TEST_CASE("The reloadable tables are listed when the operator holds their reload permission, sorted by name", "[admin]")
{
    ListReloadTablesResponse list = ListReloadTables({ rbac::RBAC_PERM_ADMIN_CONTENT_RUN, 679, 639, 643, 9999 });

    REQUIRE(list.Tables.size() == 2);
    CHECK(list.Tables[0].Name == "creature_template");
    CHECK(list.Tables[0].Permission == 639);
    CHECK(list.Tables[0].NeedsEntries);
    CHECK(list.Tables[1].Name == "quest_template");
    CHECK(list.Tables[1].Permission == 679);
    CHECK_FALSE(list.Tables[1].NeedsEntries);

    CHECK(ListReloadTables({}).Tables.empty());
    CHECK(ListReloadTables({ rbac::RBAC_PERM_ADMIN_CONTENT_RUN, rbac::RBAC_PERM_COMMAND_RELOAD_ALL, rbac::RBAC_PERM_COMMAND_RELOAD_CONFIG,
        rbac::RBAC_PERM_COMMAND_RELOAD_RBAC }).Tables.empty());
}

TEST_CASE("The whitelist holds the tables the content pages read, only creature_template needs entries", "[admin]")
{
    std::set<uint32> everything;
    for (uint32 permission = 0; permission < 2000; ++permission)
        everything.insert(permission);

    ListReloadTablesResponse list = ListReloadTables(everything);
    CHECK(TableNames(list) == std::vector<std::string>{ "areatrigger_involvedrelation", "conditions", "creature_loot_template",
        "creature_onkill_reputation", "creature_questender", "creature_queststarter", "creature_template", "creature_template_locale",
        "creature_text", "creature_text_locale", "disenchant_loot_template", "fishing_loot_template", "gameobject_loot_template",
        "gameobject_questender", "gameobject_queststarter", "gameobject_template_locale", "gossip_menu", "gossip_menu_option",
        "gossip_menu_option_locale", "item_loot_template", "mail_loot_template", "milling_loot_template", "npc_spellclick_spells", "npc_vendor",
        "pickpocketing_loot_template", "prospecting_loot_template", "quest_greeting", "quest_locale", "quest_poi", "quest_template",
        "reference_loot_template", "skinning_loot_template", "smart_scripts", "spell_area", "spell_group", "spell_group_stack_rules",
        "spell_learn_spell", "spell_linked_spell", "spell_loot_template", "spell_pet_auras", "spell_proc", "spell_required",
        "spell_target_position", "spell_threats", "trainer" });

    for (ReloadTableInfo const& table : list.Tables)
        CHECK(table.NeedsEntries == (table.Name == "creature_template"));
}

namespace
{
std::string ReadSource(std::string const& path)
{
    std::ifstream file(TC_SOURCE_DIR "/" + path);
    REQUIRE(file.is_open());
    std::stringstream text;
    text << file.rdbuf();
    return text.str();
}
}

TEST_CASE("Every whitelisted table is a .reload command of cs_reload.cpp with the same permission", "[admin]")
{
    std::string const reload = ReadSource("src/server/scripts/Commands/cs_reload.cpp");
    std::string const rbacHeader = ReadSource("src/server/game/Accounts/RBAC.h");

    std::set<uint32> everything;
    for (uint32 permission = 0; permission < 2000; ++permission)
        everything.insert(permission);

    for (ReloadTableInfo const& table : ListReloadTables(everything).Tables)
    {
        CAPTURE(table.Name);
        std::smatch command;
        REQUIRE(std::regex_search(reload, command, std::regex("\\{ \"" + table.Name + "\",\\s+rbac::(\\w+),\\s+true,\\s+&(\\w+),")));
        std::smatch permission;
        REQUIRE(std::regex_search(rbacHeader, permission, std::regex("\\b" + command[1].str() + "\\s+=\\s+(\\d+)")));
        CHECK(table.Permission == std::stoul(permission[1].str()));

        std::smatch handler;
        REQUIRE(std::regex_search(reload, handler, std::regex("static bool " + command[2].str() + "\\(ChatHandler\\* handler, char const\\* (/\\*)?args")));
        CHECK(handler[1].matched != table.NeedsEntries);
    }
}

TEST_CASE("A ListReloadTables request has no fields and a ReloadTable request names the table, trimmed, and its entries", "[admin]")
{
    auto list = ParseAdminRequest(OperationJson("listReloadTables", "{}"));
    REQUIRE(std::holds_alternative<AdminRequest>(list));
    CHECK(std::get<AdminRequest>(list).Op == Operation::ListReloadTables);

    auto quest = ParseAdminRequest(OperationJson("reloadTable", R"({"table":" quest_template\t"})"));
    REQUIRE(std::holds_alternative<AdminRequest>(quest));
    CHECK(std::get<AdminRequest>(quest).Op == Operation::ReloadTable);
    CHECK(std::get<AdminRequest>(quest).ReloadTable.Table == "quest_template");
    CHECK(std::get<AdminRequest>(quest).ReloadTable.Entries.empty());

    auto creature = ParseAdminRequest(OperationJson("reload_table", R"({"table":"creature_template","entries":[3100,"6",3100]})"));
    REQUIRE(std::holds_alternative<AdminRequest>(creature));
    CHECK(std::get<AdminRequest>(creature).ReloadTable.Table == "creature_template");
    CHECK(std::get<AdminRequest>(creature).ReloadTable.Entries == std::vector<uint32>{ 3100, 6, 3100 });

    auto empty = ParseAdminRequest(OperationJson("reloadTable", "{}"));
    REQUIRE(std::holds_alternative<AdminRequest>(empty));
    CHECK(std::get<AdminRequest>(empty).ReloadTable.Table.empty());
    CHECK(std::get<AdminRequest>(empty).ReloadTable.Entries.empty());
}

TEST_CASE("A ReloadTable request whose table is no string or whose entries are no unsigned 32-bit numbers is invalid", "[admin]")
{
    for (std::string body : { R"({"table":7})", R"({"table":["quest_template"]})" })
    {
        Rejection rejection = RejectionOf(OperationJson("reloadTable", body));
        CHECK(rejection.Code == RejectionCode::InvalidRequest);
        CHECK(rejection.Message == "reloadTable.table must be a string");
    }

    for (std::string body : { R"({"table":"creature_template","entries":3100})", R"({"table":"creature_template","entries":[-1]})",
        R"({"table":"creature_template","entries":[1.5]})", R"({"table":"creature_template","entries":[4294967296]})",
        R"({"table":"creature_template","entries":["x"]})" })
    {
        Rejection rejection = RejectionOf(OperationJson("reloadTable", body));
        CHECK(rejection.Code == RejectionCode::InvalidRequest);
        CHECK(rejection.Message == "reloadTable.entries must list unsigned 32-bit entries");
    }
}

namespace
{
std::set<uint32> const ReloadGranted = { rbac::RBAC_PERM_ADMIN_CONTENT_RUN, rbac::RBAC_PERM_COMMAND_RELOAD_QUEST_TEMPLATE,
    rbac::RBAC_PERM_COMMAND_RELOAD_CREATURE_TEMPLATE, rbac::RBAC_PERM_COMMAND_RELOAD_ALL, rbac::RBAC_PERM_COMMAND_RELOAD_CONFIG,
    rbac::RBAC_PERM_COMMAND_RELOAD_RBAC, rbac::RBAC_PERM_COMMAND_RELOAD_AUCTIONS, rbac::RBAC_PERM_COMMAND_RELOAD_SUPPORT_SYSTEM,
    rbac::RBAC_PERM_COMMAND_RELOAD_TRINITY_STRING, rbac::RBAC_PERM_COMMAND_RELOAD_SPELL_SCRIPT_NAMES };

ResolvedCommand ReloadResolved(std::set<uint32> const& granted, std::string table, std::vector<uint32> entries = {})
{
    auto resolved = ResolveReloadTable({ .Table = std::move(table), .Entries = std::move(entries) }, granted);
    REQUIRE(std::holds_alternative<ResolvedCommand>(resolved));
    return std::get<ResolvedCommand>(resolved);
}

Rejection ReloadRejected(std::set<uint32> const& granted, std::string table, std::vector<uint32> entries = {})
{
    auto resolved = ResolveReloadTable({ .Table = std::move(table), .Entries = std::move(entries) }, granted);
    REQUIRE(std::holds_alternative<Rejection>(resolved));
    return std::get<Rejection>(resolved);
}
}

TEST_CASE("A whitelisted table reloads through its .reload command, creature_template with its entries", "[admin]")
{
    ResolvedCommand quest = ReloadResolved(ReloadGranted, "quest_template");
    CHECK(quest.Name == "reload quest_template");
    CHECK(quest.Arguments.empty());

    ResolvedCommand creature = ReloadResolved(ReloadGranted, "creature_template", { 3100, 6, 3100 });
    CHECK(creature.Name == "reload creature_template");
    CHECK(creature.Arguments == "3100 6 3100");
}

TEST_CASE("A table that is not on the whitelist cannot be reloaded, even when it is a .reload command the operator may run", "[admin]")
{
    for (std::string table : { "all", "config", "rbac", "auctions", "support", "trinity_string", "spell_script_names", "frobnicate", "",
        "Quest_Template", "quest", "quest_template ", "reload quest_template", "all quest" })
    {
        CAPTURE(table);
        Rejection rejection = ReloadRejected(ReloadGranted, table);
        CHECK(rejection.Code == RejectionCode::InvalidRequest);
        CHECK(rejection.Detail == RejectionDetail::TableNotReloadable);
        CHECK(rejection.RequiredPermission == 0);
        CHECK(rejection.Message == "the table \"" + table + "\" cannot be reloaded through the Admin-API");
    }

    CHECK(ReloadRejected({}, "config").Detail == RejectionDetail::TableNotReloadable);
    CHECK(ReloadRejected(ReloadGranted, "all", { 1 }).Detail == RejectionDetail::TableNotReloadable);
}

TEST_CASE("creature_template needs 1 to 50 entries greater than 0, every other table no entries", "[admin]")
{
    std::vector<uint32> fifty(50);
    std::iota(fifty.begin(), fifty.end(), 1);
    CHECK(ReloadResolved(ReloadGranted, "creature_template", fifty).Name == "reload creature_template");
    CHECK(ReloadResolved(ReloadGranted, "creature_template", { 4294967295 }).Arguments == "4294967295");

    std::vector<uint32> fiftyOne = fifty;
    fiftyOne.push_back(51);
    for (std::vector<uint32> entries : { std::vector<uint32>{}, std::vector<uint32>{ 0 }, std::vector<uint32>{ 3100, 0 }, fiftyOne })
    {
        Rejection rejection = ReloadRejected(ReloadGranted, "creature_template", entries);
        CHECK(rejection.Code == RejectionCode::InvalidRequest);
        CHECK(rejection.Detail == RejectionDetail::Unspecified);
        CHECK(rejection.Message == "reloadTable.entries must list 1 to 50 creature_template entries, each greater than 0");
    }

    for (std::vector<uint32> entries : { std::vector<uint32>{ 1 }, std::vector<uint32>{ 0 } })
    {
        Rejection rejection = ReloadRejected(ReloadGranted, "quest_template", entries);
        CHECK(rejection.Code == RejectionCode::InvalidRequest);
        CHECK(rejection.Detail == RejectionDetail::Unspecified);
        CHECK(rejection.Message == "reloadTable.entries must be empty for quest_template");
    }
}

TEST_CASE("An operator without the .reload permission of a whitelisted table cannot reload it", "[admin]")
{
    std::set<uint32> contentRunOnly = { rbac::RBAC_PERM_ADMIN_CONTENT_RUN, rbac::RBAC_PERM_COMMAND_RELOAD_ALL };

    Rejection quest = ReloadRejected(contentRunOnly, "quest_template");
    CHECK(quest.Code == RejectionCode::PermissionDenied);
    CHECK(quest.Detail == RejectionDetail::CommandNotPermitted);
    CHECK(quest.RequiredPermission == 679);
    CHECK(quest.Message == R"(the command "reload quest_template" needs permission 679)");

    Rejection loot = ReloadRejected(ReloadGranted, "creature_loot_template");
    CHECK(loot.Code == RejectionCode::PermissionDenied);
    CHECK(loot.RequiredPermission == 634);

    CHECK(ReloadRejected(contentRunOnly, "creature_template", { 3100 }).RequiredPermission == 639);
    CHECK(ReloadRejected(contentRunOnly, "creature_template").Detail == RejectionDetail::Unspecified);
    CHECK(ReloadRejected(contentRunOnly, "quest_template", { 1 }).Detail == RejectionDetail::Unspecified);
}

TEST_CASE("The table rejection names its detail with the enum name of admin_api.proto", "[admin]")
{
    CHECK(ToJson(Reject("r", RejectionCode::InvalidRequest, RejectionDetail::TableNotReloadable, ""))
        .ends_with(R"("detail":"REJECTION_DETAIL_TABLE_NOT_RELOADABLE"}})"));
}

TEST_CASE("The table list and a reload result are written with the field names of admin_api.proto", "[admin]")
{
    CHECK(ToJson(AdminResponse{ .RequestId = "r", .Result = ListReloadTablesResponse{ .Tables = {
        ReloadTableInfo{ .Name = "creature_template", .Permission = 639, .NeedsEntries = true },
        ReloadTableInfo{ .Name = "quest_template", .Permission = 679 } } } })
        == R"({"requestId":"r","listReloadTables":{"tables":[{"name":"creature_template","permission":639,"needsEntries":true},)"
           R"({"name":"quest_template","permission":679,"needsEntries":false}]}})");
    CHECK(ToJson(AdminResponse{ .RequestId = "r", .Result = ListReloadTablesResponse{} }) == R"({"requestId":"r","listReloadTables":{"tables":[]}})");
    CHECK(ToJson(AdminResponse{ .RequestId = "r", .Result = ReloadTableResponse{ .Table = "quest_template", .Success = true,
        .Output = { "DB table `quest_template` (quest definitions) reloaded." } } })
        == R"({"requestId":"r","reloadTable":{"table":"quest_template","success":true,"output":["DB table `quest_template` (quest definitions) reloaded."]}})");
    CHECK(ToJson(AdminResponse{ .RequestId = "r", .Result = ReloadTableResponse{ .Table = "creature_template" } })
        == R"({"requestId":"r","reloadTable":{"table":"creature_template","success":false,"output":[]}})");
}

TEST_CASE("The admin command handler also collects the lines a command broadcasts to the game masters", "[admin]")
{
    AdminCommandHandler handler(7, "DEVELOPER", SEC_ADMINISTRATOR, {});
    ChatHandler& chat = handler;

    chat.SendGlobalGMSysMessage("DB table `quest_template` (quest definitions) reloaded.");
    chat.SendSysMessage("Data GameObjects for quests reloaded.");
    chat.SendGlobalGMSysMessage("Criteria lists for quests reloaded.");

    CHECK(handler.GetOutput() == std::vector<std::string>{ "DB table `quest_template` (quest definitions) reloaded.",
        "Data GameObjects for quests reloaded.", "Criteria lists for quests reloaded." });
}

TEST_CASE("Reading a template needs the content view permission", "[admin]")
{
    std::set<uint32> viewer = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_CONTENT_VIEW };
    std::set<uint32> runner = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_CONTENT_RUN };

    CHECK(RequiredPermission(Operation::GetTemplate) == 1117);
    CHECK_FALSE(CheckPermission(Operation::GetTemplate, viewer).has_value());
    Optional<Rejection> denied = CheckPermission(Operation::GetTemplate, runner);
    REQUIRE(denied.has_value());
    CHECK(denied->Code == RejectionCode::PermissionDenied);
    CHECK(denied->RequiredPermission == 1117);
    CHECK(OperationName(Operation::GetTemplate) == "getTemplate");
}

TEST_CASE("A GetTemplate request names the kind by enum name or number and the id", "[admin]")
{
    auto quest = ParseAdminRequest(OperationJson("getTemplate", R"({"kind":"TEMPLATE_KIND_QUEST","id":783})"));
    REQUIRE(std::holds_alternative<AdminRequest>(quest));
    CHECK(std::get<AdminRequest>(quest).Op == Operation::GetTemplate);
    CHECK(std::get<AdminRequest>(quest).GetTemplate.Kind == TemplateKind::Quest);
    CHECK(std::get<AdminRequest>(quest).GetTemplate.Id == 783);

    auto item = ParseAdminRequest(OperationJson("get_template", R"({"kind":4,"id":"6948"})"));
    REQUIRE(std::holds_alternative<AdminRequest>(item));
    CHECK(std::get<AdminRequest>(item).GetTemplate.Kind == TemplateKind::Item);
    CHECK(std::get<AdminRequest>(item).GetTemplate.Id == 6948);
}

TEST_CASE("A GetTemplate request without a known kind or a positive id is invalid", "[admin]")
{
    for (std::string body : { R"({"id":783})", R"({"kind":"TEMPLATE_KIND_UNSPECIFIED","id":783})", R"({"kind":"TEMPLATE_KIND_SPELL","id":783})",
        R"({"kind":9,"id":783})" })
    {
        Rejection rejection = RejectionOf(OperationJson("getTemplate", body));
        CHECK(rejection.Code == RejectionCode::InvalidRequest);
        CHECK(rejection.Message == "getTemplate.kind must be TEMPLATE_KIND_QUEST, TEMPLATE_KIND_CREATURE, TEMPLATE_KIND_GAMEOBJECT or TEMPLATE_KIND_ITEM");
    }

    for (std::string body : { R"({"kind":"TEMPLATE_KIND_QUEST"})", R"({"kind":"TEMPLATE_KIND_QUEST","id":0})",
        R"({"kind":"TEMPLATE_KIND_QUEST","id":-1})", R"({"kind":"TEMPLATE_KIND_QUEST","id":"x"})" })
    {
        Rejection rejection = RejectionOf(OperationJson("getTemplate", body));
        CHECK(rejection.Code == RejectionCode::InvalidRequest);
        CHECK(rejection.Message == "getTemplate.id must be a positive unsigned 32-bit id");
    }
}

TEST_CASE("A GetTemplate response lists the loaded fields by name and value", "[admin]")
{
    std::string json = ToJson(AdminResponse{ .RequestId = "r", .Result = GetTemplateResponse{ .Kind = TemplateKind::Quest, .Id = 783, .Found = true,
        .Fields = { { .Name = "title", .Value = "A Threat Within" }, { .Name = "flags", .Value = "8" } } } });

    CHECK(json == R"({"requestId":"r","getTemplate":{"kind":"TEMPLATE_KIND_QUEST","id":783,"found":true,)"
        R"("fields":[{"name":"title","value":"A Threat Within"},{"name":"flags","value":"8"}]}})");
}

TEST_CASE("Reading a spell needs the content view permission", "[admin]")
{
    std::set<uint32> viewer = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_CONTENT_VIEW };
    std::set<uint32> runner = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_CONTENT_RUN };

    CHECK(RequiredPermission(Operation::GetSpellInfo) == 1117);
    CHECK_FALSE(CheckPermission(Operation::GetSpellInfo, viewer).has_value());
    Optional<Rejection> denied = CheckPermission(Operation::GetSpellInfo, runner);
    REQUIRE(denied.has_value());
    CHECK(denied->Code == RejectionCode::PermissionDenied);
    CHECK(denied->RequiredPermission == 1117);
    CHECK(OperationName(Operation::GetSpellInfo) == "getSpellInfo");
}

TEST_CASE("A GetSpellInfo request names the spell and optionally the difficulty", "[admin]")
{
    auto plain = ParseAdminRequest(OperationJson("getSpellInfo", R"({"spellId":13439})"));
    REQUIRE(std::holds_alternative<AdminRequest>(plain));
    CHECK(std::get<AdminRequest>(plain).Op == Operation::GetSpellInfo);
    CHECK(std::get<AdminRequest>(plain).GetSpellInfo.SpellId == 13439);
    CHECK(std::get<AdminRequest>(plain).GetSpellInfo.Difficulty == 0);

    auto heroic = ParseAdminRequest(OperationJson("get_spell_info", R"({"spell_id":"403196","difficulty":2})"));
    REQUIRE(std::holds_alternative<AdminRequest>(heroic));
    CHECK(std::get<AdminRequest>(heroic).GetSpellInfo.SpellId == 403196);
    CHECK(std::get<AdminRequest>(heroic).GetSpellInfo.Difficulty == 2);
}

TEST_CASE("A GetSpellInfo request without a positive spell id or with a bad difficulty is invalid", "[admin]")
{
    for (std::string body : { R"({})", R"({"spellId":0})", R"({"spellId":-1})", R"({"spellId":"x"})", R"({"difficulty":1})" })
    {
        Rejection rejection = RejectionOf(OperationJson("getSpellInfo", body));
        CHECK(rejection.Code == RejectionCode::InvalidRequest);
        CHECK(rejection.Message == "getSpellInfo.spellId must be a positive unsigned 32-bit id");
    }

    for (std::string body : { R"({"spellId":13439,"difficulty":-1})", R"({"spellId":13439,"difficulty":"x"})" })
    {
        Rejection rejection = RejectionOf(OperationJson("getSpellInfo", body));
        CHECK(rejection.Code == RejectionCode::InvalidRequest);
        CHECK(rejection.Message == "getSpellInfo.difficulty must be an unsigned 32-bit difficulty id");
    }
}

TEST_CASE("A GetSpellInfo response lists each field with its layer, source and the values below", "[admin]")
{
    std::string json = ToJson(AdminResponse{ .RequestId = "r", .Result = GetSpellInfoResponse{ .SpellId = 13439, .Difficulty = 0, .Found = true,
        .ProvenanceRecorded = true, .Fields = {
            { .Name = "castTimeMs", .Value = "1500", .Layer = SpellLayer::Classic, .Source = "classic_spell_info",
                .Below = { { .Layer = SpellLayer::Db2, .Source = "spell_cast_times", .Value = "0" } } },
            { .Name = "recoveryTime", .Value = "0", .Layer = SpellLayer::Db2, .Source = "spell_cooldowns" } } } });

    CHECK(json == R"({"requestId":"r","getSpellInfo":{"spellId":13439,"difficulty":0,"found":true,"provenanceRecorded":true,"fields":[)"
        R"({"name":"castTimeMs","value":"1500","layer":"SPELL_LAYER_CLASSIC","source":"classic_spell_info",)"
        R"("below":[{"layer":"SPELL_LAYER_DB2","source":"spell_cast_times","value":"0"}]},)"
        R"({"name":"recoveryTime","value":"0","layer":"SPELL_LAYER_DB2","source":"spell_cooldowns","below":[]}]}})");
}

TEST_CASE("A GetSpellInfo response for an unknown spell is not found and has no fields", "[admin]")
{
    std::string json = ToJson(AdminResponse{ .RequestId = "r", .Result = GetSpellInfoResponse{ .SpellId = 99999999 } });

    CHECK(json == R"({"requestId":"r","getSpellInfo":{"spellId":99999999,"difficulty":0,"found":false,"provenanceRecorded":false,"fields":[]}})");
}

namespace
{
std::string FieldValue(std::vector<TemplateField> const& fields, std::string_view name)
{
    auto field = std::ranges::find(fields, name, &TemplateField::Name);
    REQUIRE(field != fields.end());
    return field->Value;
}

std::vector<std::string> FieldNames(std::vector<TemplateField> const& fields)
{
    std::vector<std::string> names;
    for (TemplateField const& field : fields)
        names.push_back(field.Name);
    return names;
}
}

TEST_CASE("A loaded creature template is named like the creature page of the panel, difficulties in order", "[admin]")
{
    CreatureTemplate creature{};
    creature.Entry = 3100;
    creature.Name = "Elder Mottled Boar";
    creature.KillCredit[1] = 42;
    creature.faction = 7;
    creature.npcflag = 0x80000000ull << 4;
    creature.speed_walk = 1.0f;
    creature.speed_run = 1.14286f;
    creature.scale = 0.5f;
    creature.RegenHealth = true;
    creature.Models.emplace_back(1208, 1.0f, 1.0f);
    creature.difficultyStore[Difficulty(2)].LootID = 22;
    creature.difficultyStore[Difficulty(0)].LootID = 3100;
    creature.difficultyStore[Difficulty(0)].HealthModifier = 1.5f;

    std::vector<TemplateField> fields = CreatureTemplateFields(creature, "npc_boar");

    CHECK(FieldValue(fields, "name") == "Elder Mottled Boar");
    CHECK(FieldValue(fields, "killCredit2") == "42");
    CHECK(FieldValue(fields, "faction") == "7");
    CHECK(FieldValue(fields, "npcFlags") == "34359738368");
    CHECK(FieldValue(fields, "speedWalk") == "1");
    CHECK(FieldValue(fields, "speedRun") == "1.14286");
    CHECK(FieldValue(fields, "scale") == "0.5");
    CHECK(FieldValue(fields, "regenHealth") == "true");
    CHECK(FieldValue(fields, "scriptName") == "npc_boar");
    CHECK(FieldValue(fields, "difficulties[0].difficultyId") == "0");
    CHECK(FieldValue(fields, "difficulties[0].lootId") == "3100");
    CHECK(FieldValue(fields, "difficulties[0].healthModifier") == "1.5");
    CHECK(FieldValue(fields, "difficulties[1].difficultyId") == "2");
    CHECK(FieldValue(fields, "difficulties[1].lootId") == "22");
    CHECK(FieldValue(fields, "models[0].displayId") == "1208");
}

TEST_CASE("A loaded gameobject template lists every data field signed and its addon only when it has one", "[admin]")
{
    GameObjectTemplate gameObject{};
    gameObject.entry = 1731;
    gameObject.type = 3;
    gameObject.name = "Copper Vein";
    gameObject.size = 1.25f;
    gameObject.raw.data[0] = 38;
    gameObject.raw.data[34] = uint32(-1);

    std::vector<TemplateField> fields = GameObjectTemplateFields(gameObject, nullptr, "");

    CHECK(FieldValue(fields, "type") == "3");
    CHECK(FieldValue(fields, "name") == "Copper Vein");
    CHECK(FieldValue(fields, "size") == "1.25");
    CHECK(FieldValue(fields, "data[0]") == "38");
    CHECK(FieldValue(fields, "data[34]") == "-1");
    CHECK(std::ranges::none_of(FieldNames(fields), [](std::string const& name) { return name.starts_with("addon."); }));

    GameObjectTemplateAddon addon;
    addon.Faction = 94;
    addon.Maxgold = 500;
    fields = GameObjectTemplateFields(gameObject, &addon, "go_vein");
    CHECK(FieldValue(fields, "addon.faction") == "94");
    CHECK(FieldValue(fields, "addon.maxGold") == "500");
    CHECK(FieldValue(fields, "scriptName") == "go_vein");
}

TEST_CASE("Reading who holds a quest needs the content view and the character view permission, content view named first", "[admin]")
{
    std::set<uint32> both = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_CONTENT_VIEW, rbac::RBAC_PERM_ADMIN_CHAR_VIEW };
    std::set<uint32> contentOnly = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_CONTENT_VIEW };
    std::set<uint32> charOnly = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_CHAR_VIEW };
    std::set<uint32> neither = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_CONTENT_RUN };

    CHECK(RequiredPermission(Operation::GetQuestHolders) == 1117);
    CHECK_FALSE(CheckPermission(Operation::GetQuestHolders, both).has_value());
    CHECK_FALSE(CheckPermission(RequestOf("getQuestHolders", R"({"questId":783})"), both).has_value());

    for (auto [granted, missing] : { std::pair{ contentOnly, 1106u }, std::pair{ charOnly, 1117u }, std::pair{ neither, 1117u } })
    {
        Optional<Rejection> denied = CheckPermission(RequestOf("getQuestHolders", R"({"questId":783})"), granted);
        REQUIRE(denied.has_value());
        CHECK(denied->Code == RejectionCode::PermissionDenied);
        CHECK(denied->RequiredPermission == missing);
    }

    CHECK(OperationName(Operation::GetQuestHolders) == "getQuestHolders");
}

TEST_CASE("Templates, spells and live objects still need only the content view permission", "[admin]")
{
    std::set<uint32> contentOnly = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_CONTENT_VIEW };

    for (Operation op : { Operation::GetTemplate, Operation::GetSpellInfo, Operation::GetLiveObject })
        CHECK_FALSE(CheckPermission(op, contentOnly).has_value());
}

TEST_CASE("A GetQuestHolders request names the quest by its id", "[admin]")
{
    AdminRequest camel = RequestOf("getQuestHolders", R"({"questId":783})");
    CHECK(camel.Op == Operation::GetQuestHolders);
    CHECK(camel.GetQuestHolders.QuestId == 783);

    AdminRequest proto = RequestOf("get_quest_holders", R"({"quest_id":"26232"})");
    CHECK(proto.Op == Operation::GetQuestHolders);
    CHECK(proto.GetQuestHolders.QuestId == 26232);
}

TEST_CASE("A GetQuestHolders request without a positive quest id is invalid", "[admin]")
{
    for (std::string body : { R"({})", R"({"questId":0})", R"({"questId":-1})", R"({"questId":"x"})", R"({"questId":4294967296})" })
    {
        Rejection rejection = RejectionOf(OperationJson("getQuestHolders", body));
        CHECK(rejection.Code == RejectionCode::InvalidRequest);
        CHECK(rejection.Message == "getQuestHolders.questId must be a positive unsigned 32-bit id");
    }
}

TEST_CASE("A GetQuestHolders response lists each holder with where they are, the quest status, its timer and every objective", "[admin]")
{
    std::string json = ToJson(AdminResponse{ .RequestId = "r", .Result = GetQuestHoldersResponse{ .QuestId = 26232, .Found = true,
        .Title = "Lou's Parting Thoughts", .Holders = {
            { .Guid = 21, .Name = "Aelric", .AccountId = 5, .Level = 12, .Race = 1, .ClassId = 2, .MapId = 0, .ZoneId = 40,
                .Status = QuestHolderStatus::Incomplete, .TimerEndsAtUnix = 1796000000, .Objectives = {
                    { .ObjectiveId = 264394, .StorageIndex = 0, .Type = 0, .ObjectId = 42387, .Amount = 1, .Count = 0, .Complete = false,
                        .Description = "Thug slain" } } },
            { .Guid = 4294967298, .Name = "Brynja", .AccountId = 6, .Level = 13, .Race = 3, .ClassId = 1, .MapId = 0, .ZoneId = 40,
                .Status = QuestHolderStatus::Complete, .Objectives = {
                    { .ObjectiveId = 264394, .StorageIndex = 0, .Type = 0, .ObjectId = 42387, .Amount = 1, .Count = 1, .Complete = true,
                        .Description = "Thug slain" } } } } } });

    CHECK(json == R"({"requestId":"r","getQuestHolders":{"questId":26232,"found":true,"title":"Lou's Parting Thoughts","holders":[)"
        R"({"guid":"21","name":"Aelric","accountId":5,"level":12,"race":1,"classId":2,"mapId":0,"zoneId":40,)"
        R"("status":"QUEST_HOLDER_STATUS_INCOMPLETE","timerEndsAtUnix":"1796000000","objectives":[{"objectiveId":264394,"storageIndex":0,)"
        R"("type":0,"objectId":42387,"amount":1,"count":0,"complete":false,"description":"Thug slain"}]},)"
        R"({"guid":"4294967298","name":"Brynja","accountId":6,"level":13,"race":3,"classId":1,"mapId":0,"zoneId":40,)"
        R"("status":"QUEST_HOLDER_STATUS_COMPLETE","timerEndsAtUnix":"0","objectives":[{"objectiveId":264394,"storageIndex":0,)"
        R"("type":0,"objectId":42387,"amount":1,"count":1,"complete":true,"description":"Thug slain"}]}]}})");
    CHECK(HttpStatusFor(AdminResponse{ .RequestId = "r", .Result = GetQuestHoldersResponse{} }) == 200);
}

TEST_CASE("A GetQuestHolders response for an unknown quest is not found and has no holders", "[admin]")
{
    std::string json = ToJson(AdminResponse{ .RequestId = "r", .Result = GetQuestHoldersResponse{ .QuestId = 99999999 } });

    CHECK(json == R"({"requestId":"r","getQuestHolders":{"questId":99999999,"found":false,"title":"","holders":[]}})");
}

TEST_CASE("Quest holder statuses are written with the enum names of admin_api.proto", "[admin]")
{
    std::string proto = ReadAdminProto();
    std::string block = ProtoBlock(proto, "enum", "QuestHolderStatus");

    for (QuestHolderStatus status : { QuestHolderStatus::Unspecified, QuestHolderStatus::Incomplete, QuestHolderStatus::Complete,
        QuestHolderStatus::Failed })
    {
        rapidjson::Document document;
        document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = GetQuestHoldersResponse{ .Holders = { { .Status = status } } } }).c_str());
        std::string name = document["getQuestHolders"]["holders"][0]["status"].GetString();
        CHECK_THAT(block, Catch::Matchers::ContainsSubstring(name + " = " + std::to_string(uint32(status)) + ";"));
    }
}

TEST_CASE("A character holds a quest while it is in their log: incomplete, complete but not rewarded, or failed", "[admin]")
{
    CHECK(QuestHolderStatusOf(QUEST_STATUS_INCOMPLETE).value_or(QuestHolderStatus::Unspecified) == QuestHolderStatus::Incomplete);
    CHECK(QuestHolderStatusOf(QUEST_STATUS_COMPLETE).value_or(QuestHolderStatus::Unspecified) == QuestHolderStatus::Complete);
    CHECK(QuestHolderStatusOf(QUEST_STATUS_FAILED).value_or(QuestHolderStatus::Unspecified) == QuestHolderStatus::Failed);
    CHECK_FALSE(QuestHolderStatusOf(QUEST_STATUS_NONE).has_value());
    CHECK_FALSE(QuestHolderStatusOf(QUEST_STATUS_REWARDED).has_value());
}

TEST_CASE("A GetAuras or GetCooldowns request names the unit by character guid or by creature spawn", "[admin]")
{
    AdminRequest character = RequestOf("getAuras", R"({"unit":{"characterGuid":"42"}})");
    CHECK(character.Op == Operation::GetAuras);
    CHECK(character.GetAuras.Unit.CharacterGuid == 42);
    CHECK(character.GetAuras.Unit.IsCharacter());

    AdminRequest creature = RequestOf("get_cooldowns", R"({"unit":{"creature":{"kind":"SPAWN_KIND_CREATURE","spawn_id":"79911"}}})");
    CHECK(creature.Op == Operation::GetCooldowns);
    CHECK_FALSE(creature.GetCooldowns.Unit.IsCharacter());
    CHECK(creature.GetCooldowns.Unit.Creature.Kind == SpawnKind::Creature);
    CHECK(creature.GetCooldowns.Unit.Creature.SpawnId == 79911);

    AdminRequest temporary = RequestOf("getAuras", R"({"unit":{"creature":{"kind":1,"guid":"Creature-0-1-0-0-68-000000002A"}}})");
    CHECK(temporary.GetAuras.Unit.Creature.Guid.ToString() == "Creature-0-1-0-0-68-000000002A");
    CHECK_FALSE(temporary.GetAuras.Unit.Creature.IsPersistent());

    CHECK(OperationName(Operation::GetAuras) == "getAuras");
    CHECK(OperationName(Operation::GetCooldowns) == "getCooldowns");
}

TEST_CASE("A GetAuras or GetCooldowns request without a character guid or a creature spawn is invalid", "[admin]")
{
    for (std::string operation : { "getAuras", "getCooldowns" })
    {
        for (auto [body, message] : {
            std::pair{ R"({})", ".unit must name a characterGuid or a creature" },
            std::pair{ R"({"unit":{}})", ".unit must name a characterGuid or a creature" },
            std::pair{ R"({"unit":{"characterGuid":0}})", ".unit.characterGuid must be a positive character guid" },
            std::pair{ R"({"unit":{"characterGuid":"x"}})", ".unit.characterGuid must be a positive character guid" },
            std::pair{ R"({"unit":{"characterGuid":"42","creature":{"kind":1,"spawnId":5}}})", ".unit must name either a characterGuid or a creature" },
            std::pair{ R"({"unit":{"creature":{"kind":1}}})", ".unit.creature must name a spawnId or a guid" },
            std::pair{ R"({"unit":{"creature":{"kind":"SPAWN_KIND_GAME_OBJECT","spawnId":5}}})", ".unit.creature.kind must be SPAWN_KIND_CREATURE" } })
        {
            Rejection rejection = RejectionOf(OperationJson(operation, body));
            CHECK(rejection.Code == RejectionCode::InvalidRequest);
            CHECK(rejection.Message == operation + message);
        }
    }
}

TEST_CASE("Reading a creature's auras or cooldowns needs the content view permission, a character's also the character view permission", "[admin]")
{
    std::set<uint32> both = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_CONTENT_VIEW, rbac::RBAC_PERM_ADMIN_CHAR_VIEW };
    std::set<uint32> contentOnly = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_CONTENT_VIEW };
    std::set<uint32> charOnly = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_CHAR_VIEW };
    std::set<uint32> neither = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_CONTENT_RUN };

    for (std::string operation : { "getAuras", "getCooldowns" })
    {
        AdminRequest character = RequestOf(operation, R"({"unit":{"characterGuid":"42"}})");
        AdminRequest creature = RequestOf(operation, R"({"unit":{"creature":{"kind":1,"spawnId":5}}})");

        CHECK(RequiredPermission(character.Op) == 1117);
        CHECK_FALSE(CheckPermission(character, both).has_value());
        CHECK_FALSE(CheckPermission(creature, both).has_value());
        CHECK_FALSE(CheckPermission(creature, contentOnly).has_value());

        for (auto [request, granted, missing] : { std::tuple{ character, contentOnly, 1106u }, std::tuple{ character, charOnly, 1117u },
            std::tuple{ character, neither, 1117u }, std::tuple{ creature, charOnly, 1117u }, std::tuple{ creature, neither, 1117u } })
        {
            Optional<Rejection> denied = CheckPermission(request, granted);
            REQUIRE(denied.has_value());
            CHECK(denied->Code == RejectionCode::PermissionDenied);
            CHECK(denied->RequiredPermission == missing);
        }
    }
}

TEST_CASE("The GetAuras and GetCooldowns requests use the field names of admin_api.proto", "[admin]")
{
    std::string proto = ReadAdminProto();
    CHECK(ProtoJsonNames(ProtoBlock(proto, "message", "GetAurasRequest")) == std::vector<std::string>{ "unit" });
    CHECK(ProtoJsonNames(ProtoBlock(proto, "message", "GetCooldownsRequest")) == std::vector<std::string>{ "unit" });
    CHECK(ProtoJsonNames(ProtoBlock(proto, "message", "UnitRef")) == std::vector<std::string>{ "characterGuid", "creature" });
}

TEST_CASE("A GetAuras response names the unit and each aura with its time, stacks, caster and effects", "[admin]")
{
    std::string json = ToJson(AdminResponse{ .RequestId = "r", .Result = GetAurasResponse{
        .Unit = { .Guid = "Player-1-0000002A", .Name = "Aelric", .CharacterGuid = 42, .MapId = 0, .InstanceId = 0, .InWorld = true },
        .Auras = {
            { .SpellId = 139, .SpellName = "Renew", .CasterGuid = "Player-1-0000002B", .CasterName = "Brynja", .DurationMs = 11500,
                .MaxDurationMs = 15000, .Stacks = 1, .Charges = 0, .Passive = false, .Positive = true, .Slot = 3,
                .Effects = { { .EffectIndex = 0, .AuraType = 8, .Amount = 45, .BaseAmount = 40, .MiscValue = 0, .PeriodicTimerMs = 3000,
                    .TickNumber = 1 } } },
            { .SpellId = 20599, .SpellName = "Diplomacy", .DurationMs = -1, .MaxDurationMs = -1, .Passive = true, .Positive = true,
                .Slot = 255 } } } });

    CHECK(json == R"({"requestId":"r","getAuras":{"unit":{"guid":"Player-1-0000002A","name":"Aelric","entry":0,"characterGuid":"42",)"
        R"("mapId":0,"instanceId":0,"inWorld":true},"auras":[{"spellId":139,"spellName":"Renew","casterGuid":"Player-1-0000002B",)"
        R"("casterName":"Brynja","durationMs":11500,"maxDurationMs":15000,"stacks":1,"charges":0,"passive":false,"positive":true,"slot":3,)"
        R"("effects":[{"effectIndex":0,"auraType":8,"amount":45,"baseAmount":40,"miscValue":0,"periodicTimerMs":3000,"tickNumber":1}]},)"
        R"({"spellId":20599,"spellName":"Diplomacy","casterGuid":"","casterName":"","durationMs":-1,"maxDurationMs":-1,"stacks":0,)"
        R"("charges":0,"passive":true,"positive":true,"slot":255,"effects":[]}]}})");
    CHECK(HttpStatusFor(AdminResponse{ .RequestId = "r", .Result = GetAurasResponse{} }) == 200);
}

TEST_CASE("A GetCooldowns response names the unit, each spell cooldown and each charge category", "[admin]")
{
    std::string json = ToJson(AdminResponse{ .RequestId = "r", .Result = GetCooldownsResponse{
        .Unit = { .Guid = "Creature-0-1-0-0-68-000000002A", .Name = "Stormwind City Guard", .Entry = 68, .MapId = 0, .InWorld = true },
        .Cooldowns = {
            { .SpellId = 642, .SpellName = "Divine Shield", .ItemId = 0, .CategoryId = 0, .RemainingMs = 290000 },
            { .SpellId = 6262, .SpellName = "Healthstone", .ItemId = 5512, .CategoryId = 4, .RemainingMs = 0, .CategoryRemainingMs = 60000,
                .OnHold = true } },
        .Charges = { { .CategoryId = 1176, .ConsumedCharges = 1, .MaxCharges = 2, .NextChargeMs = 8000 } } } });

    CHECK(json == R"({"requestId":"r","getCooldowns":{"unit":{"guid":"Creature-0-1-0-0-68-000000002A","name":"Stormwind City Guard",)"
        R"("entry":68,"characterGuid":"0","mapId":0,"instanceId":0,"inWorld":true},"cooldowns":[{"spellId":642,"spellName":"Divine Shield",)"
        R"("itemId":0,"categoryId":0,"remainingMs":"290000","categoryRemainingMs":"0","onHold":false},{"spellId":6262,)"
        R"("spellName":"Healthstone","itemId":5512,"categoryId":4,"remainingMs":"0","categoryRemainingMs":"60000","onHold":true}],)"
        R"("charges":[{"categoryId":1176,"consumedCharges":1,"maxCharges":2,"nextChargeMs":"8000"}]}})");
    CHECK(HttpStatusFor(AdminResponse{ .RequestId = "r", .Result = GetCooldownsResponse{} }) == 200);
}

TEST_CASE("The GetAuras and GetCooldowns responses use the field names of admin_api.proto", "[admin]")
{
    std::string proto = ReadAdminProto();
    rapidjson::Document document;

    document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = GetAurasResponse{ .Auras = { ActiveAura{ .Effects = { ActiveAuraEffect{} } } } } }).c_str());
    CHECK(JsonKeys(document["getAuras"]) == ProtoJsonNames(ProtoBlock(proto, "message", "GetAurasResponse")));
    CHECK(JsonKeys(document["getAuras"]["unit"]) == ProtoJsonNames(ProtoBlock(proto, "message", "LiveUnit")));
    CHECK(JsonKeys(document["getAuras"]["auras"][0]) == ProtoJsonNames(ProtoBlock(proto, "message", "ActiveAura")));
    CHECK(JsonKeys(document["getAuras"]["auras"][0]["effects"][0]) == ProtoJsonNames(ProtoBlock(proto, "message", "AuraEffect")));

    document.Parse(ToJson(AdminResponse{ .RequestId = "r", .Result = GetCooldownsResponse{ .Cooldowns = { SpellCooldown{} },
        .Charges = { SpellChargeCooldown{} } } }).c_str());
    CHECK(JsonKeys(document["getCooldowns"]) == ProtoJsonNames(ProtoBlock(proto, "message", "GetCooldownsResponse")));
    CHECK(JsonKeys(document["getCooldowns"]["unit"]) == ProtoJsonNames(ProtoBlock(proto, "message", "LiveUnit")));
    CHECK(JsonKeys(document["getCooldowns"]["cooldowns"][0]) == ProtoJsonNames(ProtoBlock(proto, "message", "SpellCooldown")));
    CHECK(JsonKeys(document["getCooldowns"]["charges"][0]) == ProtoJsonNames(ProtoBlock(proto, "message", "SpellChargeCooldown")));
}

namespace
{
SpellHistory::TimePoint AtMs(int64 ms)
{
    return SpellHistory::TimePoint(SpellHistory::Duration(1796000000000 + ms));
}
}

TEST_CASE("A running spell cooldown reports what is left of it and of its category, an expired one is left out", "[admin]")
{
    SpellHistory::CooldownEntry entry{ .SpellId = 6262, .CooldownEnd = AtMs(120000), .ItemId = 5512, .CategoryId = 4, .CategoryEnd = AtMs(60000) };

    Optional<SpellCooldown> running = DescribeCooldown(entry, AtMs(0));
    REQUIRE(running.has_value());
    CHECK(running->SpellId == 6262);
    CHECK(running->ItemId == 5512);
    CHECK(running->CategoryId == 4);
    CHECK(running->RemainingMs == 120000);
    CHECK(running->CategoryRemainingMs == 60000);
    CHECK_FALSE(running->OnHold);

    Optional<SpellCooldown> categoryOver = DescribeCooldown(entry, AtMs(90000));
    REQUIRE(categoryOver.has_value());
    CHECK(categoryOver->RemainingMs == 30000);
    CHECK(categoryOver->CategoryRemainingMs == 0);

    CHECK_FALSE(DescribeCooldown(entry, AtMs(120000)).has_value());
}

TEST_CASE("A spell cooldown with only its category running reports 0 for the spell itself", "[admin]")
{
    SpellHistory::CooldownEntry entry{ .SpellId = 6262, .CooldownEnd = AtMs(-1000), .CategoryId = 4, .CategoryEnd = AtMs(60000) };

    Optional<SpellCooldown> cooldown = DescribeCooldown(entry, AtMs(0));
    REQUIRE(cooldown.has_value());
    CHECK(cooldown->RemainingMs == 0);
    CHECK(cooldown->CategoryRemainingMs == 60000);
}

TEST_CASE("A spell cooldown on hold waits for an event and is kept without a time", "[admin]")
{
    SpellHistory::CooldownEntry entry{ .SpellId = 5384, .CooldownEnd = AtMs(-5000), .OnHold = true };

    Optional<SpellCooldown> held = DescribeCooldown(entry, AtMs(0));
    REQUIRE(held.has_value());
    CHECK(held->OnHold);
    CHECK(held->RemainingMs == 0);
    CHECK(held->CategoryRemainingMs == 0);
}

TEST_CASE("A charge category reports its consumed charges, its maximum and when the next charge comes back", "[admin]")
{
    SpellHistory::ChargeEntryCollection consumed = { { AtMs(-4000), AtMs(8000) }, { AtMs(8000), AtMs(20000) } };

    Optional<SpellChargeCooldown> charges = DescribeCharges(1176, consumed, 3, AtMs(0));
    REQUIRE(charges.has_value());
    CHECK(charges->CategoryId == 1176);
    CHECK(charges->ConsumedCharges == 2);
    CHECK(charges->MaxCharges == 3);
    CHECK(charges->NextChargeMs == 8000);

    CHECK_FALSE(DescribeCharges(1176, {}, 3, AtMs(0)).has_value());
    CHECK_FALSE(DescribeCharges(1176, consumed, 3, AtMs(8000)).has_value());
}

TEST_CASE("Auras are listed by spell id, then by caster guid", "[admin]")
{
    std::vector<ActiveAura> auras = { { .SpellId = 139, .CasterGuid = "Player-1-0000002B" }, { .SpellId = 17, .CasterGuid = "Player-1-0000002A" },
        { .SpellId = 139, .CasterGuid = "Player-1-0000002A" }, { .SpellId = 17, .CasterGuid = "" } };

    SortAuras(auras);

    std::vector<std::pair<uint32, std::string>> order;
    for (ActiveAura const& aura : auras)
        order.emplace_back(aura.SpellId, aura.CasterGuid);
    CHECK(order == std::vector<std::pair<uint32, std::string>>{ { 17, "" }, { 17, "Player-1-0000002A" }, { 139, "Player-1-0000002A" },
        { 139, "Player-1-0000002B" } });
}

TEST_CASE("An aura without a slot reports slot 255, effect amounts are rounded into 32 bits", "[admin]")
{
    CHECK(ReportedAuraSlot(0) == 0);
    CHECK(ReportedAuraSlot(42) == 42);
    CHECK(ReportedAuraSlot(MAX_AURAS) == 255);

    CHECK(ReportedAuraAmount(45.4) == 45);
    CHECK(ReportedAuraAmount(-12.6) == -13);
    CHECK(ReportedAuraAmount(1e12) == std::numeric_limits<int32>::max());
    CHECK(ReportedAuraAmount(-1e12) == std::numeric_limits<int32>::min());
}

TEST_CASE("Only a creature that is in the world and alive has live auras and cooldowns, a corpse counts as no live creature", "[admin]")
{
    CHECK(IsLiveCreature(true, true));
    CHECK_FALSE(IsLiveCreature(true, false));
    CHECK_FALSE(IsLiveCreature(false, true));
    CHECK_FALSE(IsLiveCreature(false, false));
}

TEST_CASE("An AddonPush request names the character, the kind and the trimmed text and sender", "[admin]")
{
    auto parsed = ParseAdminRequest(OperationJson("addonPush", R"({"characterGuid":"7","kind":"ADDON_PUSH_KIND_TASK","text":"  Check ticket 12  ","from":" Ana "})"));
    REQUIRE(std::holds_alternative<AdminRequest>(parsed));
    AdminRequest const& request = std::get<AdminRequest>(parsed);
    CHECK(request.Op == Operation::AddonPush);
    CHECK(request.AddonPush.CharacterGuid == 7);
    CHECK(request.AddonPush.Kind == AddonPushKind::Task);
    CHECK(request.AddonPush.Text == "Check ticket 12");
    CHECK(request.AddonPush.From == "Ana");

    auto snake = ParseAdminRequest(OperationJson("addon_push", R"({"character_guid":7,"kind":1,"text":"Hi","from":"Ops"})"));
    REQUIRE(std::holds_alternative<AdminRequest>(snake));
    CHECK(std::get<AdminRequest>(snake).AddonPush.Kind == AddonPushKind::Message);

    auto longest = ParseAdminRequest(OperationJson("addonPush", R"({"characterGuid":7,"kind":1,"text":")" + std::string(500, 'a')
        + R"(","from":")" + std::string(64, 'b') + R"("})"));
    CHECK(std::holds_alternative<AdminRequest>(longest));
}

TEST_CASE("Security: an AddonPush without kind, with empty or too long text or sender, or with control bytes is rejected as invalid", "[admin][security]")
{
    std::vector<std::string> const bodies = {
        R"({"characterGuid":7,"text":"Hi","from":"Ops"})",
        R"({"characterGuid":7,"kind":"ADDON_PUSH_KIND_UNSPECIFIED","text":"Hi","from":"Ops"})",
        R"({"characterGuid":7,"kind":3,"text":"Hi","from":"Ops"})",
        R"({"characterGuid":7,"kind":1,"from":"Ops"})",
        R"({"characterGuid":7,"kind":1,"text":" \t ","from":"Ops"})",
        R"({"characterGuid":7,"kind":1,"text":")" + std::string(501, 'a') + R"(","from":"Ops"})",
        R"({"characterGuid":7,"kind":1,"text":")" + std::string(250, 'a') + "\xC3\xA4" + std::string(249, 'a') + R"(","from":"Ops"})",
        R"({"characterGuid":7,"kind":1,"text":"Hi"})",
        R"({"characterGuid":7,"kind":1,"text":"Hi","from":"  "})",
        R"({"characterGuid":7,"kind":1,"text":"Hi","from":")" + std::string(65, 'b') + R"("})",
        R"({"characterGuid":7,"kind":1,"text":"a\nb","from":"Ops"})",
        R"({"characterGuid":7,"kind":1,"text":"a\u0007b","from":"Ops"})",
        R"({"characterGuid":7,"kind":1,"text":"a\u007Fb","from":"Ops"})",
        R"({"characterGuid":7,"kind":1,"text":"Hi","from":"O\tps"})",
        "{\"characterGuid\":7,\"kind\":1,\"text\":\"\xC3\x28\",\"from\":\"Ops\"}",
        R"({"characterGuid":0,"kind":1,"text":"Hi","from":"Ops"})",
        R"({"kind":1,"text":"Hi","from":"Ops"})" };

    for (std::string const& body : bodies)
    {
        INFO(body);
        CHECK(RejectionOf(OperationJson("addonPush", body)).Code == RejectionCode::InvalidRequest);
    }
}

TEST_CASE("AddonPush needs the announce permission", "[admin][security]")
{
    std::set<uint32> announcer = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_ANNOUNCE };
    std::set<uint32> everythingElse = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_SERVER_VIEW, rbac::RBAC_PERM_ADMIN_SERVER_CONTROL,
        rbac::RBAC_PERM_ADMIN_CHAR_VIEW, rbac::RBAC_PERM_ADMIN_CHAR_MODIFY, rbac::RBAC_PERM_ADMIN_ITEM_GRANT, rbac::RBAC_PERM_ADMIN_SANCTION,
        rbac::RBAC_PERM_ADMIN_ROLES_MANAGE, rbac::RBAC_PERM_ADMIN_SERVER_DIAGNOSTICS, rbac::RBAC_PERM_ADMIN_ADDON_USE };

    CHECK_FALSE(CheckPermission(Operation::AddonPush, announcer).has_value());
    Optional<Rejection> denied = CheckPermission(Operation::AddonPush, everythingElse);
    REQUIRE(denied.has_value());
    CHECK(denied->Code == RejectionCode::PermissionDenied);
    CHECK(denied->RequiredPermission == 1120);

    CHECK(OperationName(Operation::AddonPush) == "addonPush");
}

TEST_CASE("An AddonPush answer names the character, and a push to a character without the addon is a conflict", "[admin]")
{
    CHECK(ToJson(AdminResponse{ .RequestId = "req-44", .Result = AddonPushResponse{ .CharacterName = "Ana" } })
        == R"({"requestId":"req-44","addonPush":{"characterName":"Ana"}})");

    std::string json = ToJson(Reject("req-45", RejectionCode::Conflict, RejectionDetail::AddonNotConnected, "Ana has no admin addon connected"));
    CHECK(json.find(R"("detail":"REJECTION_DETAIL_ADDON_NOT_CONNECTED")") != std::string::npos);
}

TEST_CASE("An AddonNotes request names the viewer, the character, the total and up to three notes with time, author and trimmed body", "[admin]")
{
    auto parsed = ParseAdminRequest(OperationJson("addonNotes", R"({"viewerGuid":"7","characterGuid":"42","total":5,"notes":[)"
        R"({"createdAtUnix":"1796022000","author":"ana@example.org","body":"  Warned for spam  "},)"
        R"({"createdAtUnix":1796021000,"author":"#12","body":"line one\nline two"}]})"));
    REQUIRE(std::holds_alternative<AdminRequest>(parsed));
    AdminRequest const& request = std::get<AdminRequest>(parsed);
    CHECK(request.Op == Operation::AddonNotes);
    CHECK(request.AddonNotes.ViewerGuid == 7);
    CHECK(request.AddonNotes.CharacterGuid == 42);
    CHECK(request.AddonNotes.Total == 5);
    REQUIRE(request.AddonNotes.Notes.size() == 2);
    CHECK(request.AddonNotes.Notes[0].CreatedAtUnix == 1796022000);
    CHECK(request.AddonNotes.Notes[0].Author == "ana@example.org");
    CHECK(request.AddonNotes.Notes[0].Body == "Warned for spam");
    CHECK(request.AddonNotes.Notes[1].Author == "#12");
    CHECK(request.AddonNotes.Notes[1].Body == "line one line two");

    auto snake = ParseAdminRequest(OperationJson("addon_notes", R"({"viewer_guid":7,"character_guid":42,"total":0})"));
    REQUIRE(std::holds_alternative<AdminRequest>(snake));
    CHECK(std::get<AdminRequest>(snake).AddonNotes.Notes.empty());

    auto longest = ParseAdminRequest(OperationJson("addonNotes", R"({"viewerGuid":7,"characterGuid":42,"total":3,"notes":[)"
        R"({"createdAtUnix":1,"author":")" + std::string(255, 'a') + R"(","body":")" + std::string(200, 'b') + R"("},)"
        R"({"createdAtUnix":2,"author":"b","body":"c"},{"createdAtUnix":3,"author":"d","body":"e"}]})"));
    CHECK(std::holds_alternative<AdminRequest>(longest));
}

TEST_CASE("Security: an AddonNotes request with more than three notes, a total below the notes, an empty or too long author or body is rejected as invalid", "[admin][security]")
{
    std::string const note = R"({"createdAtUnix":1,"author":"a","body":"b"})";
    std::vector<std::string> const bodies = {
        R"({"characterGuid":42,"total":0})",
        R"({"viewerGuid":0,"characterGuid":42,"total":0})",
        R"({"viewerGuid":7,"total":0})",
        R"({"viewerGuid":7,"characterGuid":42,"total":4,"notes":[)" + note + "," + note + "," + note + "," + note + "]}",
        R"({"viewerGuid":7,"characterGuid":42,"total":1,"notes":[)" + note + "," + note + "]}",
        R"({"viewerGuid":7,"characterGuid":42,"total":1,"notes":{}})",
        R"({"viewerGuid":7,"characterGuid":42,"total":1,"notes":[7]})",
        R"({"viewerGuid":7,"characterGuid":42,"total":1,"notes":[{"createdAtUnix":1,"author":" ","body":"b"}]})",
        R"({"viewerGuid":7,"characterGuid":42,"total":1,"notes":[{"createdAtUnix":1,"body":"b"}]})",
        R"({"viewerGuid":7,"characterGuid":42,"total":1,"notes":[{"createdAtUnix":1,"author":")" + std::string(256, 'a') + R"(","body":"b"}]})",
        R"({"viewerGuid":7,"characterGuid":42,"total":1,"notes":[{"createdAtUnix":1,"author":"a\tb","body":"b"}]})",
        R"({"viewerGuid":7,"characterGuid":42,"total":1,"notes":[{"createdAtUnix":1,"author":"a","body":"  "}]})",
        R"({"viewerGuid":7,"characterGuid":42,"total":1,"notes":[{"createdAtUnix":1,"author":"a","body":")" + std::string(201, 'b') + R"("}]})",
        "{\"viewerGuid\":7,\"characterGuid\":42,\"total\":1,\"notes\":[{\"createdAtUnix\":1,\"author\":\"a\",\"body\":\"\xC3\x28\"}]}",
        R"({"viewerGuid":7,"characterGuid":42,"total":1,"notes":[{"author":"a","body":"b"}]})",
        R"({"viewerGuid":7,"characterGuid":42,"total":1,"notes":[{"createdAtUnix":"9223372036854775808","author":"a","body":"b"}]})" };

    for (std::string const& body : bodies)
    {
        INFO(body);
        CHECK(RejectionOf(OperationJson("addonNotes", body)).Code == RejectionCode::InvalidRequest);
    }
}

TEST_CASE("AddonNotes needs the character view permission", "[admin][security]")
{
    std::set<uint32> viewer = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_CHAR_VIEW };
    std::set<uint32> everythingElse = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_SERVER_VIEW, rbac::RBAC_PERM_ADMIN_SERVER_CONTROL,
        rbac::RBAC_PERM_ADMIN_CHAR_VIEW_SENSITIVE, rbac::RBAC_PERM_ADMIN_CHAR_MODIFY, rbac::RBAC_PERM_ADMIN_SANCTION, rbac::RBAC_PERM_ADMIN_ANNOUNCE,
        rbac::RBAC_PERM_ADMIN_ADDON_USE };

    CHECK_FALSE(CheckPermission(Operation::AddonNotes, viewer).has_value());
    Optional<Rejection> denied = CheckPermission(Operation::AddonNotes, everythingElse);
    REQUIRE(denied.has_value());
    CHECK(denied->Code == RejectionCode::PermissionDenied);
    CHECK(denied->RequiredPermission == 1106);

    CHECK(OperationName(Operation::AddonNotes) == "addonNotes");
}

TEST_CASE("An AddonNotes answer names the viewer", "[admin]")
{
    CHECK(ToJson(AdminResponse{ .RequestId = "req-46", .Result = AddonNotesResponse{ .ViewerName = "Ana" } })
        == R"({"requestId":"req-46","addonNotes":{"viewerName":"Ana"}})");
}

TEST_CASE("An AddonInspect request names the viewer, the entity, its matrix rows and statuses and its findings", "[admin]")
{
    auto parsed = ParseAdminRequest(OperationJson("addonInspect", R"({"viewerGuid":"7","kind":"INSPECT_KIND_CREATURE","entry":299,"matrixRows":2,)"
        R"("matrixStatuses":[{"status":"ok","cells":5},{"status":"diff","cells":1}],"findingsKnown":true,"findings":4,"openFindings":1})"));
    REQUIRE(std::holds_alternative<AdminRequest>(parsed));
    AdminRequest const& request = std::get<AdminRequest>(parsed);
    CHECK(request.Op == Operation::AddonInspect);
    CHECK(request.AddonInspect.ViewerGuid == 7);
    CHECK(request.AddonInspect.Kind == InspectKind::Creature);
    CHECK(request.AddonInspect.Entry == 299);
    CHECK(request.AddonInspect.MatrixRows == 2);
    REQUIRE(request.AddonInspect.MatrixStatuses.size() == 2);
    CHECK(request.AddonInspect.MatrixStatuses[0].Status == "ok");
    CHECK(request.AddonInspect.MatrixStatuses[0].Cells == 5);
    CHECK(request.AddonInspect.MatrixStatuses[1].Status == "diff");
    CHECK(request.AddonInspect.MatrixStatuses[1].Cells == 1);
    CHECK(request.AddonInspect.FindingsKnown);
    CHECK(request.AddonInspect.Findings == 4);
    CHECK(request.AddonInspect.OpenFindings == 1);

    auto snake = ParseAdminRequest(OperationJson("addon_inspect", R"({"viewer_guid":7,"kind":"INSPECT_KIND_GAME_OBJECT","entry":1731})"));
    REQUIRE(std::holds_alternative<AdminRequest>(snake));
    AddonInspectRequest const& unknown = std::get<AdminRequest>(snake).AddonInspect;
    CHECK(unknown.Kind == InspectKind::GameObject);
    CHECK(unknown.Entry == 1731);
    CHECK(unknown.MatrixRows == 0);
    CHECK(unknown.MatrixStatuses.empty());
    CHECK_FALSE(unknown.FindingsKnown);

    std::string statuses;
    for (int i = 0; i < 16; ++i)
        statuses += std::string(statuses.empty() ? "" : ",") + R"({"status":")" + std::string(32, char('a' + i)) + R"(","cells":1})";
    auto longest = ParseAdminRequest(OperationJson("addonInspect", R"({"viewerGuid":7,"kind":1,"entry":299,"matrixStatuses":[)" + statuses + "]}"));
    CHECK(std::holds_alternative<AdminRequest>(longest));
}

TEST_CASE("An AddonInspect request for a quest carries INSPECT_KIND_QUEST and the quest id as entry", "[admin]")
{
    auto named = ParseAdminRequest(OperationJson("addonInspect", R"({"viewerGuid":"7","kind":"INSPECT_KIND_QUEST","entry":176,"matrixRows":1,)"
        R"("matrixStatuses":[{"status":"ok","cells":3}],"findingsKnown":true,"findings":2,"openFindings":0})"));
    REQUIRE(std::holds_alternative<AdminRequest>(named));
    AddonInspectRequest const& quest = std::get<AdminRequest>(named).AddonInspect;
    CHECK(quest.ViewerGuid == 7);
    CHECK(quest.Kind == InspectKind::Quest);
    CHECK(quest.Entry == 176);
    CHECK(quest.MatrixRows == 1);
    CHECK(quest.Findings == 2);

    auto numbered = ParseAdminRequest(OperationJson("addon_inspect", R"({"viewer_guid":7,"kind":3,"entry":176})"));
    REQUIRE(std::holds_alternative<AdminRequest>(numbered));
    CHECK(std::get<AdminRequest>(numbered).AddonInspect.Kind == InspectKind::Quest);

    CHECK(RejectionOf(OperationJson("addonInspect", R"({"viewerGuid":7,"kind":4,"entry":176})")).Code == RejectionCode::InvalidRequest);
    CHECK(RejectionOf(OperationJson("addonInspect", R"({"viewerGuid":7,"kind":"INSPECT_KIND_SPELL","entry":133})")).Code == RejectionCode::InvalidRequest);
}

TEST_CASE("Security: an AddonInspect request without viewer, kind or entry, or with a status that does not fit the INSPECTINFO list, is rejected as invalid", "[admin][security]")
{
    std::string statuses;
    for (int i = 0; i < 17; ++i)
        statuses += std::string(statuses.empty() ? "" : ",") + R"({"status":"s)" + std::to_string(i) + R"(","cells":1})";
    std::vector<std::string> const bodies = {
        R"({"kind":"INSPECT_KIND_CREATURE","entry":299})",
        R"({"viewerGuid":0,"kind":"INSPECT_KIND_CREATURE","entry":299})",
        R"({"viewerGuid":7,"entry":299})",
        R"({"viewerGuid":7,"kind":"INSPECT_KIND_UNSPECIFIED","entry":299})",
        R"({"viewerGuid":7,"kind":"INSPECT_KIND_PLAYER","entry":299})",
        R"({"viewerGuid":7,"kind":"SPAWN_KIND_CREATURE","entry":299})",
        R"({"viewerGuid":7,"kind":"INSPECT_KIND_CREATURE"})",
        R"({"viewerGuid":7,"kind":"INSPECT_KIND_CREATURE","entry":0})",
        R"({"viewerGuid":7,"kind":"INSPECT_KIND_CREATURE","entry":299,"matrixRows":-1})",
        R"({"viewerGuid":7,"kind":"INSPECT_KIND_CREATURE","entry":299,"matrixStatuses":{}})",
        R"({"viewerGuid":7,"kind":"INSPECT_KIND_CREATURE","entry":299,"matrixStatuses":[)" + statuses + "]}",
        R"({"viewerGuid":7,"kind":"INSPECT_KIND_CREATURE","entry":299,"matrixStatuses":["ok"]})",
        R"({"viewerGuid":7,"kind":"INSPECT_KIND_CREATURE","entry":299,"matrixStatuses":[{"cells":1}]})",
        R"({"viewerGuid":7,"kind":"INSPECT_KIND_CREATURE","entry":299,"matrixStatuses":[{"status":"","cells":1}]})",
        R"({"viewerGuid":7,"kind":"INSPECT_KIND_CREATURE","entry":299,"matrixStatuses":[{"status":")" + std::string(33, 'a') + R"(","cells":1}]})",
        R"({"viewerGuid":7,"kind":"INSPECT_KIND_CREATURE","entry":299,"matrixStatuses":[{"status":"ok,diff","cells":1}]})",
        R"({"viewerGuid":7,"kind":"INSPECT_KIND_CREATURE","entry":299,"matrixStatuses":[{"status":"ok:1","cells":1}]})",
        R"({"viewerGuid":7,"kind":"INSPECT_KIND_CREATURE","entry":299,"matrixStatuses":[{"status":"o\tk","cells":1}]})",
        "{\"viewerGuid\":7,\"kind\":\"INSPECT_KIND_CREATURE\",\"entry\":299,\"matrixStatuses\":[{\"status\":\"\xC3\x28\",\"cells\":1}]}",
        R"({"viewerGuid":7,"kind":"INSPECT_KIND_CREATURE","entry":299,"matrixStatuses":[{"status":"ok","cells":-1}]})",
        R"({"viewerGuid":7,"kind":"INSPECT_KIND_CREATURE","entry":299,"findingsKnown":"yes"})",
        R"({"viewerGuid":7,"kind":"INSPECT_KIND_CREATURE","entry":299,"findingsKnown":true,"findings":1,"openFindings":2})" };

    for (std::string const& body : bodies)
    {
        INFO(body);
        CHECK(RejectionOf(OperationJson("addonInspect", body)).Code == RejectionCode::InvalidRequest);
    }
}

TEST_CASE("AddonInspect needs the content view permission", "[admin][security]")
{
    std::set<uint32> viewer = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_CONTENT_VIEW };
    std::set<uint32> everythingElse = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_SERVER_VIEW, rbac::RBAC_PERM_ADMIN_SERVER_CONTROL,
        rbac::RBAC_PERM_ADMIN_CHAR_VIEW, rbac::RBAC_PERM_ADMIN_CHAR_VIEW_SENSITIVE, rbac::RBAC_PERM_ADMIN_CHAR_MODIFY, rbac::RBAC_PERM_ADMIN_SANCTION,
        rbac::RBAC_PERM_ADMIN_ANNOUNCE, rbac::RBAC_PERM_ADMIN_ADDON_USE };

    CHECK_FALSE(CheckPermission(Operation::AddonInspect, viewer).has_value());
    Optional<Rejection> denied = CheckPermission(Operation::AddonInspect, everythingElse);
    REQUIRE(denied.has_value());
    CHECK(denied->Code == RejectionCode::PermissionDenied);
    CHECK(denied->RequiredPermission == 1117);

    CHECK(OperationName(Operation::AddonInspect) == "addonInspect");
}

TEST_CASE("An AddonInspect answer names the viewer", "[admin]")
{
    CHECK(ToJson(AdminResponse{ .RequestId = "req-47", .Result = AddonInspectResponse{ .ViewerName = "Ana" } })
        == R"({"requestId":"req-47","addonInspect":{"viewerName":"Ana"}})");
}

TEST_CASE("Reloading the shop and cancelling a Gold Market listing need the shop permission", "[admin][security]")
{
    std::set<uint32> shop = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_SHOP };
    std::set<uint32> everythingElse = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_SERVER_VIEW, rbac::RBAC_PERM_ADMIN_SERVER_CONTROL,
        rbac::RBAC_PERM_ADMIN_CHAR_VIEW, rbac::RBAC_PERM_ADMIN_CHAR_MODIFY, rbac::RBAC_PERM_ADMIN_ITEM_GRANT, rbac::RBAC_PERM_ADMIN_COMMAND_RAW,
        rbac::RBAC_PERM_ADMIN_TICKETS, rbac::RBAC_PERM_ADMIN_CONTENT_RUN };

    for (Operation op : { Operation::ReloadShop, Operation::CancelGoldListing })
    {
        CHECK(RequiredPermission(op) == 1114);
        CHECK_FALSE(CheckPermission(op, shop).has_value());
        Optional<Rejection> denied = CheckPermission(op, everythingElse);
        REQUIRE(denied.has_value());
        CHECK(denied->Code == RejectionCode::PermissionDenied);
        CHECK(denied->RequiredPermission == 1114);
    }

    CHECK(OperationName(Operation::ReloadShop) == "reloadShop");
    CHECK(OperationName(Operation::CancelGoldListing) == "cancelGoldListing");
}

TEST_CASE("A ReloadShop request has no fields and a CancelGoldListing request names the listing", "[admin]")
{
    CHECK(RequestOf("reloadShop", "{}").Op == Operation::ReloadShop);
    CHECK(RequestOf("reload_shop", "{}").Op == Operation::ReloadShop);

    AdminRequest camel = RequestOf("cancelGoldListing", R"({"listingId":12})");
    CHECK(camel.Op == Operation::CancelGoldListing);
    CHECK(camel.CancelGoldListing.ListingId == 12);

    AdminRequest proto = RequestOf("cancel_gold_listing", R"({"listing_id":"4000"})");
    CHECK(proto.Op == Operation::CancelGoldListing);
    CHECK(proto.CancelGoldListing.ListingId == 4000);
}

TEST_CASE("A CancelGoldListing request without a positive listing id is invalid", "[admin]")
{
    for (std::string body : { R"({})", R"({"listingId":0})", R"({"listingId":-1})", R"({"listingId":"x"})", R"({"listingId":4294967296})" })
    {
        Rejection rejection = RejectionOf(OperationJson("cancelGoldListing", body));
        CHECK(rejection.Code == RejectionCode::InvalidRequest);
        CHECK(rejection.Message == "cancelGoldListing.listingId must be a positive unsigned 32-bit id");
    }
}

TEST_CASE("A ReloadShop answer counts the tabs and products, a CancelGoldListing answer names the listing, its seller and the gold mailed back", "[admin]")
{
    CHECK(ToJson(AdminResponse{ .RequestId = "req-48", .Result = ReloadShopResponse{ .Tabs = 4, .Products = 31 } })
        == R"({"requestId":"req-48","reloadShop":{"tabs":4,"products":31}})");
    CHECK(ToJson(AdminResponse{ .RequestId = "req-49",
        .Result = CancelGoldListingResponse{ .ListingId = 12, .SellerAccount = 5, .SellerGuid = 4294967301, .Gold = 150 } })
        == R"({"requestId":"req-49","cancelGoldListing":{"listingId":12,"sellerAccount":5,"sellerGuid":"4294967301","gold":150}})");
    CHECK(HttpStatusFor(AdminResponse{ .RequestId = "r", .Result = CancelGoldListingResponse{} }) == 200);
}

TEST_CASE("A Gold Market listing that is gone is not found and names its detail with the enum name of admin_api.proto", "[admin]")
{
    AdminResponse missing = Reject("r", RejectionCode::NotFound, RejectionDetail::GoldListingNotFound, "no such listing");
    CHECK(ToJson(missing).ends_with(R"("detail":"REJECTION_DETAIL_GOLD_LISTING_NOT_FOUND"}})"));
    CHECK(HttpStatusFor(missing) == 404);
}

TEST_CASE("An AddonTicketAnswer request names the viewer, the message id, the error and the fields in order", "[admin]")
{
    AdminRequest ok = RequestOf("addonTicketAnswer", R"({"viewerGuid":"7","messageId":12,)"
        R"("fields":[{"key":"id","value":"41"},{"key":"status","value":"open"},{"key":"assignee","value":"Ana, GM"}]})");
    CHECK(ok.Op == Operation::AddonTicketAnswer);
    CHECK(ok.AddonTicketAnswer.ViewerGuid == 7);
    CHECK(ok.AddonTicketAnswer.MessageId == 12);
    CHECK(ok.AddonTicketAnswer.Error.empty());
    REQUIRE(ok.AddonTicketAnswer.Fields.size() == 3);
    CHECK(ok.AddonTicketAnswer.Fields[0].Key == "id");
    CHECK(ok.AddonTicketAnswer.Fields[0].Value == "41");
    CHECK(ok.AddonTicketAnswer.Fields[2].Key == "assignee");
    CHECK(ok.AddonTicketAnswer.Fields[2].Value == "Ana, GM");

    AdminRequest error = RequestOf("addon_ticket_answer", R"({"viewer_guid":7,"message_id":65535,"error":"ticket_not_found"})");
    CHECK(error.Op == Operation::AddonTicketAnswer);
    CHECK(error.AddonTicketAnswer.MessageId == 65535);
    CHECK(error.AddonTicketAnswer.Error == "ticket_not_found");
    CHECK(error.AddonTicketAnswer.Fields.empty());

    AdminRequest denied = RequestOf("addonTicketAnswer", R"({"viewerGuid":7,"messageId":3,"error":"permission_denied","fields":[{"key":"perm","value":"1108"}]})");
    CHECK(denied.AddonTicketAnswer.Error == "permission_denied");
    REQUIRE(denied.AddonTicketAnswer.Fields.size() == 1);
    CHECK(denied.AddonTicketAnswer.Fields[0].Key == "perm");

    AdminRequest empty = RequestOf("addonTicketAnswer", R"({"viewerGuid":7,"messageId":4,"fields":[{"key":"count","value":"0"},{"key":"note"}]})");
    REQUIRE(empty.AddonTicketAnswer.Fields.size() == 2);
    CHECK(empty.AddonTicketAnswer.Fields[1].Value.empty());

    std::string full;
    for (int i = 1; i <= 21; ++i)
        full += std::string(full.empty() ? "" : ",") + R"({"key":"t)" + std::to_string(i) + R"(","value":"1,open,bug,1796022000,,Thrall,Hilfe"})";
    CHECK(RequestOf("addonTicketAnswer", R"({"viewerGuid":7,"messageId":5,"fields":[{"key":"count","value":"20"},)" + full + "]}")
        .AddonTicketAnswer.Fields.size() == 22);
}

TEST_CASE("Security: an AddonTicketAnswer request that the addon frame encoder could not send is rejected as invalid", "[admin][security]")
{
    std::string tooMany;
    for (int i = 1; i <= 40; ++i)
        tooMany += std::string(tooMany.empty() ? "" : ",") + R"({"key":"k)" + std::to_string(i) + R"(","value":")" + std::string(250, 'x') + R"("})";
    std::vector<std::string> const bodies = {
        R"({"messageId":1})",
        R"({"viewerGuid":0,"messageId":1})",
        R"({"viewerGuid":7})",
        R"({"viewerGuid":7,"messageId":0})",
        R"({"viewerGuid":7,"messageId":65536})",
        R"({"viewerGuid":7,"messageId":-1})",
        R"({"viewerGuid":7,"messageId":1,"error":7})",
        R"({"viewerGuid":7,"messageId":1,"error":"Ticket"})",
        R"({"viewerGuid":7,"messageId":1,"error":"not found"})",
        R"({"viewerGuid":7,"messageId":1,"error":")" + std::string(33, 'a') + R"("})",
        R"({"viewerGuid":7,"messageId":1,"fields":{}})",
        R"({"viewerGuid":7,"messageId":1,"fields":["id"]})",
        R"({"viewerGuid":7,"messageId":1,"fields":[{"value":"1"}]})",
        R"({"viewerGuid":7,"messageId":1,"fields":[{"key":"","value":"1"}]})",
        R"({"viewerGuid":7,"messageId":1,"fields":[{"key":"Id","value":"1"}]})",
        R"({"viewerGuid":7,"messageId":1,"fields":[{"key":"i-d","value":"1"}]})",
        R"({"viewerGuid":7,"messageId":1,"fields":[{"key":")" + std::string(33, 'k') + R"(","value":"1"}]})",
        R"({"viewerGuid":7,"messageId":1,"fields":[{"key":"id","value":1}]})",
        R"({"viewerGuid":7,"messageId":1,"fields":[{"key":"id","value":"1"},{"key":"id","value":"2"}]})",
        R"({"viewerGuid":7,"messageId":1,"error":"failed","fields":[{"key":"code","value":"x"}]})",
        R"({"viewerGuid":7,"messageId":1,"fields":[)" + tooMany + "]}" };

    for (std::string const& body : bodies)
    {
        INFO(body);
        CHECK(RejectionOf(OperationJson("addonTicketAnswer", body)).Code == RejectionCode::InvalidRequest);
    }
}

TEST_CASE("AddonTicketAnswer needs the tickets permission", "[admin][security]")
{
    std::set<uint32> tickets = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_TICKETS };
    std::set<uint32> everythingElse = { rbac::RBAC_PERM_ADMIN_PANEL_LOGIN, rbac::RBAC_PERM_ADMIN_SERVER_VIEW, rbac::RBAC_PERM_ADMIN_SERVER_CONTROL,
        rbac::RBAC_PERM_ADMIN_CHAR_VIEW, rbac::RBAC_PERM_ADMIN_CHAR_MODIFY, rbac::RBAC_PERM_ADMIN_SANCTION, rbac::RBAC_PERM_ADMIN_ADDON_USE,
        rbac::RBAC_PERM_ADMIN_CONTENT_VIEW, rbac::RBAC_PERM_ADMIN_SHOP };

    CHECK(RequiredPermission(Operation::AddonTicketAnswer) == 1113);
    CHECK_FALSE(CheckPermission(Operation::AddonTicketAnswer, tickets).has_value());
    Optional<Rejection> denied = CheckPermission(Operation::AddonTicketAnswer, everythingElse);
    REQUIRE(denied.has_value());
    CHECK(denied->Code == RejectionCode::PermissionDenied);
    CHECK(denied->RequiredPermission == 1113);

    CHECK(OperationName(Operation::AddonTicketAnswer) == "addonTicketAnswer");
}

TEST_CASE("An AddonTicketAnswer answer names the viewer, and a request that is no longer pending names its detail", "[admin]")
{
    CHECK(ToJson(AdminResponse{ .RequestId = "req-50", .Result = AddonTicketAnswerResponse{ .ViewerName = "Ana" } })
        == R"({"requestId":"req-50","addonTicketAnswer":{"viewerName":"Ana"}})");

    AdminResponse late = Reject("r", RejectionCode::Conflict, RejectionDetail::AddonRequestNotPending, "answered already");
    CHECK(ToJson(late).ends_with(R"("detail":"REJECTION_DETAIL_ADDON_REQUEST_NOT_PENDING"}})"));
    CHECK(HttpStatusFor(late) == 409);
}

TEST_CASE("An addon ticket requested event names the accounts, the viewer, the action, the ticket and the message id", "[admin]")
{
    Event list{ .RealmId = 1, .OccurredAtUnix = 1796022000, .Kind = AddonTicketRequestedEvent{ .BattlenetAccountId = 3, .GameAccountId = 5,
        .ViewerGuid = 18446744073709551615ull, .Action = AddonTicketAction::List, .TicketId = 0, .MessageId = 12 } };
    CHECK(ToJson(list) == R"({"realmId":1,"occurredAtUnix":"1796022000","addonTicketRequested":{"battlenetAccountId":3,"gameAccountId":5,)"
        R"("viewerGuid":"18446744073709551615","action":"ADDON_TICKET_ACTION_LIST","ticketId":0,"messageId":12}})");

    std::string proto = ReadAdminProto();
    std::string block = ProtoBlock(proto, "enum", "AddonTicketAction");
    for (AddonTicketAction action : { AddonTicketAction::Unspecified, AddonTicketAction::List, AddonTicketAction::Take, AddonTicketAction::Goto,
        AddonTicketAction::Close })
    {
        rapidjson::Document document;
        document.Parse(ToJson(Event{ .Kind = AddonTicketRequestedEvent{ .Action = action } }).c_str());
        std::string name = document["addonTicketRequested"]["action"].GetString();
        CHECK_THAT(block, Catch::Matchers::ContainsSubstring(name + " = " + std::to_string(uint32(action)) + ";"));
    }
}

TEST_CASE("A ticket created event names the ticket, its category, subject and character and how many sessions were notified", "[admin]")
{
    Event created{ .RealmId = 2, .OccurredAtUnix = 1796022000, .Kind = TicketCreatedEvent{ .TicketId = 41, .Category = "stuck",
        .Subject = "Hänge fest, bitte", .CharacterGuid = 4294967301, .CharacterName = "Thrall", .Notified = 2 } };
    CHECK(ToJson(created) == R"({"realmId":2,"occurredAtUnix":"1796022000","ticketCreated":{"ticketId":41,"category":"stuck",)"
        R"("subject":"Hänge fest, bitte","characterGuid":"4294967301","characterName":"Thrall","notified":2}})");
}
