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
#include <map>
#include "AdminApi.h"
#include "AdminSpawns.h"
#include "RBAC.h"
#include "Ruleset.h"
#include "StringFormat.h"
#include <filesystem>
#include <fstream>

using Trinity::Admin::AdminRequest;
using Trinity::Admin::AdminResponse;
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

    Actor Who{ .GameAccountId = 5, .BattlenetAccountId = 3, .CharacterGuid = 9 };
    std::vector<CharacterRef> Characters{ { .Guid = 9, .Name = "Gm", .AccountId = 5 }, { .Guid = 42, .Name = "Thrall", .AccountId = 7 } };
    bool Audit = true;
    std::vector<AdminRequest> Submitted;
    std::vector<std::promise<AdminResponse>> Answers;
    std::vector<std::pair<CharacterRef, std::function<void(Optional<CharacterInfo>)>>> Loads;
    std::vector<Trinity::Admin::EventKind> Events;
    int64 Unix = 1796022000;

    Actor Operator() override { return Who; }

    Optional<CharacterRef> FindCharacter(std::string const& name) override
    {
        for (CharacterRef const& character : Characters)
            if (character.Name == name)
                return character;
        return {};
    }

    bool AuditAvailable() override { return Audit; }

    std::future<AdminResponse> Submit(AdminRequest const& request) override
    {
        Submitted.push_back(request);
        return Answers.emplace_back().get_future();
    }

    void LoadCharacterInfo(CharacterRef const& character, std::function<void(Optional<CharacterInfo>)> done) override
    {
        Loads.emplace_back(character, std::move(done));
    }

    uint32 Level = 2;
    std::map<uint32, uint32> OnlineSecurity{ { 5, 2 }, { 7, 0 } };
    std::vector<std::pair<CharacterRef, std::function<void(uint32)>>> SecurityLoads;

    uint32 Security() override { return Level; }

    void LoadSecurity(CharacterRef const& character, std::function<void(uint32)> done) override
    {
        auto online = OnlineSecurity.find(character.AccountId);
        if (online != OnlineSecurity.end())
        {
            done(online->second);
            return;
        }
        SecurityLoads.emplace_back(character, std::move(done));
    }

    bool DeferUnstuck = false;
    std::vector<std::function<void(ToolbarResult)>> UnstuckRuns;

    void RunUnstuck(ToolbarRequest const& request, std::function<void(ToolbarResult)> done) override
    {
        Toolbar.push_back(request);
        if (DeferUnstuck)
        {
            UnstuckRuns.push_back(std::move(done));
            return;
        }
        done(Result);
    }

    void Publish(Trinity::Admin::EventKind const& event) override { Events.push_back(event); }

    int64 Now() override { return Unix; }

    std::vector<DetachedAction> Detached;

    void Detach(DetachedAction action) override { Detached.push_back(std::move(action)); }

    std::vector<ItemHit> Items;
    std::vector<SearchQuery> Searches;

    std::vector<ItemHit> FindItems(SearchQuery const& query) override
    {
        Searches.push_back(query);
        return Items;
    }

    std::vector<CreatureHit> Creatures;
    std::vector<SearchQuery> CreatureSearches;

    std::vector<CreatureHit> FindCreatures(SearchQuery const& query) override
    {
        CreatureSearches.push_back(query);
        std::vector<CreatureHit> hits;
        for (CreatureHit const& creature : Creatures)
            if (query.Entry ? creature.Entry == query.Entry : NameMatches(creature.Name, query))
                KeepLowestHit(hits, creature);
        return hits;
    }

    Optional<Location> Here = Location{ .MapId = 0, .InstanceId = 0, .X = -9460.0f, .Y = 62.5f, .Z = 56.8f, .Orientation = 1.5f, .PhaseId = 0 };

    Optional<Location> Whereabouts() override { return Here; }

    float Ground = 56.75f;
    Optional<ErrorCode> SpotRefused;

    std::variant<Location, ErrorCode> SpawnSpot(SpawnPlace const& place) override
    {
        if (!Here)
            return ErrorCode::Failed;
        if (SpotRefused)
            return *SpotRefused;

        switch (place.Position)
        {
            case SpawnPosition::Offset:
            {
                auto [x, y] = OffsetPoint(*Here, place.Front, place.Right);
                return Location{ .MapId = Here->MapId, .InstanceId = Here->InstanceId, .X = x, .Y = y, .Z = Ground, .Orientation = Here->Orientation,
                    .PhaseId = Here->PhaseId };
            }
            case SpawnPosition::Map:
                return ClickedSpot(*Here, place, Ground);
            default:
                return *Here;
        }
    }

    std::map<uint64, uint32> SpawnMaps{ { 3110567, 0 }, { 80211, 1 } };

    Optional<uint32> CreatureSpawnMap(uint64 spawnId) override
    {
        auto itr = SpawnMaps.find(spawnId);
        if (itr == SpawnMaps.end())
            return {};
        return itr->second;
    }

    std::set<ObjectGuid> NotAdminMade;

    bool IsAdminTemporary(ObjectGuid guid) override { return !NotAdminMade.contains(guid); }

    std::variant<InspectedEntity, ErrorCode> Inspected = ErrorCode::NoTarget;
    std::vector<Trinity::Admin::SpawnKind> Inspects;

    std::variant<InspectedEntity, ErrorCode> Inspect(Trinity::Admin::SpawnKind kind) override
    {
        Inspects.push_back(kind);
        return Inspected;
    }

    std::vector<QuestHit> Quests;
    std::vector<SearchQuery> QuestSearches;

    std::vector<QuestHit> FindQuests(SearchQuery const& query) override
    {
        QuestSearches.push_back(query);
        std::vector<QuestHit> hits;
        for (QuestHit const& quest : Quests)
            if (query.Entry ? quest.Entry == query.Entry : NameMatches(quest.Name, query))
                KeepLowestHit(hits, quest);
        return hits;
    }

    std::vector<SpellHit> Spells;
    std::vector<SearchQuery> SpellSearches;

    std::vector<SpellHit> FindSpells(SearchQuery const& query) override
    {
        SpellSearches.push_back(query);
        std::vector<SpellHit> hits;
        for (SpellHit const& spell : Spells)
            if (query.Entry ? spell.Entry == query.Entry : NameMatches(spell.Name, query))
                KeepLowestHit(hits, spell);
        return hits;
    }

    Optional<InspectedQuest> Quest;
    std::vector<uint32> QuestInspects;

    Optional<InspectedQuest> InspectQuest(uint32 questId) override
    {
        QuestInspects.push_back(questId);
        return Quest;
    }

    Optional<InspectedSpell> Spell;
    std::vector<uint32> SpellInspects;

    Optional<InspectedSpell> InspectSpell(uint32 spellId) override
    {
        SpellInspects.push_back(spellId);
        return Spell;
    }

    std::string Panel;

    std::string PanelUrl() override { return Panel; }
    uint32 RealmId() override { return 3; }

    void Answer(std::size_t index, decltype(AdminResponse::Result) result)
    {
        Answers.at(index).set_value(AdminResponse{ .RequestId = Submitted.at(index).Context.RequestId, .Result = std::move(result) });
    }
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

FakeSession Sanctioner()
{
    FakeSession session = Toolbar();
    session.Granted.insert(rbac::RBAC_PERM_ADMIN_SANCTION);
    return session;
}

FakeSession Granter()
{
    FakeSession session = Gm();
    session.Granted.insert(rbac::RBAC_PERM_ADMIN_ITEM_GRANT);
    return session;
}

FakeSession Spawner()
{
    FakeSession session = Gm();
    session.Granted.insert(rbac::RBAC_PERM_ADMIN_WORLD_SPAWN);
    return session;
}

FakeSession Persister()
{
    FakeSession session = Spawner();
    session.Granted.insert(rbac::RBAC_PERM_ADMIN_WORLD_SPAWN_PERSISTENT);
    return session;
}

Trinity::Admin::AddonActionEvent const& ActionEvent(FakeSession const& session, std::size_t index)
{
    REQUIRE(session.Events.size() > index);
    Trinity::Admin::AddonActionEvent const* event = std::get_if<Trinity::Admin::AddonActionEvent>(&session.Events[index]);
    REQUIRE(event);
    return *event;
}

CharacterInfo FullRecord()
{
    CharacterInfo info{ .Name = "Thrall", .Guid = 42, .Level = 80, .Race = 2, .Class = 7, .Online = true, .AccountId = 7,
        .AccountName = "THRALL", .BattleTag = "Thrall#1234", .Played = 360000, .LevelPlayed = 3600, .Money = 12345678, .Guild = "Horde; Elite",
        .Zone = 1637, .MuteTime = 1796025600, .MuteReason = "spam", .MuteBy = "Ana", .BanCount = 6, .MuteCount = 4,
        .Email = "thrall@example.org", .LastIp = "10.0.0.7", .LastLogin = 1796000000, .IpBanned = true, .IpBanReason = "proxy" };
    for (int i = 0; i < 5; ++i)
        info.Bans.push_back({ .Account = i % 2 == 0, .Start = 1796000000 - i, .End = i == 0 ? 0 : 1796100000, .Active = i == 0,
            .By = "Ana, the GM", .Reason = std::string(100, char('a' + i)) });
    for (int i = 0; i < 3; ++i)
        info.Mutes.push_back({ .Start = 1795000000 + i, .Minutes = 60, .By = "Bo", .Reason = "caps, again" });
    return info;
}

InspectedEntity YoungWolf()
{
    using namespace Trinity::Admin;
    InspectedEntity wolf{ .Kind = SpawnKind::Creature, .GuidCounter = 12345, .MinLevel = 2, .MaxLevel = 3, .QuestEnds = { 33 } };
    wolf.Live.Spawn = { .Kind = SpawnKind::Creature, .Entry = 299, .Name = "Junger Wolf", .Persistent = true, .SpawnId = 48012,
        .Guid = "Creature-0-1-0-12-299-0000003039", .MapId = 0, .PositionX = -8913.25f, .PositionY = -133.5f, .PositionZ = 80.53f, .InWorld = true,
        .State = LiveState::Alive };
    wolf.Live.Health = 42;
    wolf.Live.MaxHealth = 55;
    wolf.Live.PhaseIds = { 0 };
    wolf.Live.AiName = "SmartAI";
    wolf.Live.ScriptName = "npc_young_wolf";
    wolf.Live.RespawnDelaySeconds = 120;
    wolf.Live.LoadedPositionX = -8910.0f;
    wolf.Live.LoadedPositionY = -130.0f;
    wolf.Live.LoadedPositionZ = 80.5f;
    wolf.Template = { { "entry", "299" }, { "name", "Junger Wolf" }, { "faction", "32" }, { "npcFlags", "0" }, { "type", "1" } };
    wolf.Auras = {
        { .SpellId = 6788, .SpellName = "Passive Aura; Test", .DurationMs = -1, .MaxDurationMs = -1, .Stacks = 1, .Passive = true, .Positive = true },
        { .SpellId = 7353, .SpellName = "Gemütliches Feuer", .DurationMs = 1500, .MaxDurationMs = 30000, .Stacks = 1, .Positive = true },
        { .SpellId = 11971, .SpellName = "Rüstung zerreißen, Stufe 1", .DurationMs = 24500, .MaxDurationMs = 30000, .Stacks = 5, .Positive = false } };
    return wolf;
}

InspectedEntity CopperVein()
{
    using namespace Trinity::Admin;
    InspectedEntity vein{ .Kind = SpawnKind::GameObject, .GuidCounter = 900, .QuestStarts = { 5 } };
    vein.Live.Spawn = { .Kind = SpawnKind::GameObject, .Entry = 1731, .Name = "Kupferader", .Persistent = true, .SpawnId = 5021,
        .MapId = 0, .PositionX = -9001.1f, .PositionY = -80.0f, .PositionZ = 88.0f, .InWorld = true, .State = LiveState::Alive };
    vein.Live.PhaseIds = { 0 };
    vein.Live.RespawnDelaySeconds = 300;
    vein.Live.GameObjectState = 1;
    vein.Live.LootState = 1;
    vein.Live.LoadedPositionX = -9001.1f;
    vein.Live.LoadedPositionY = -80.0f;
    vein.Live.LoadedPositionZ = 88.0f;
    vein.Template = { { "entry", "1731" }, { "type", "3" }, { "displayId", "310" }, { "name", "Kupferader" } };
    return vein;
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

    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|CAPS|api=1.26;proto=1;perms=1100,1101,1106,1117;realm=3" });
}

TEST_CASE("HELLO from an addon that speaks a newer protocol still gets protocol 1", "[admin][addon]")
{
    FakeSession session = Gm();
    Channel channel(session);

    channel.Receive("v1|2|1/1|HELLO|addon=0.2.0;proto=2", Start);

    CHECK(session.Sent == std::vector<std::string>{ "v1|2|1/1|CAPS|api=1.26;proto=1;perms=1100,1101,1106,1117;realm=3" });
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

    CHECK(session.Sent == std::vector<std::string>{ "v1|10|1/1|CAPS|api=1.26;proto=1;perms=1100,1101,1106,1117;realm=3" });
}

TEST_CASE("A repeated request id gets the stored answer again without running the request again", "[admin][addon]")
{
    FakeSession session = Gm();
    Channel channel(session);

    channel.Receive("v1|11|1/1|HELLO|addon=0.1.0;proto=1", Start);
    session.Granted.erase(rbac::RBAC_PERM_ADMIN_CHAR_VIEW);
    channel.Receive("v1|11|1/1|HELLO|addon=0.1.0;proto=1", Start);

    CHECK(session.Sent == std::vector<std::string>{ "v1|11|1/1|CAPS|api=1.26;proto=1;perms=1100,1101,1106,1117;realm=3",
        "v1|11|1/1|CAPS|api=1.26;proto=1;perms=1100,1101,1106,1117;realm=3" });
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

    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|CAPS|api=1.26;proto=1;perms=1100,1101,1106,1117;realm=3",
        "v1|1|1/1|ERR|code=unknown_op", "v1|1|1/1|CAPS|api=1.26;proto=1;perms=1100,1101,1117;realm=3" });
}

TEST_CASE("A stored answer is sent again only within 30 seconds of the original request", "[admin][addon]")
{
    FakeSession session = Gm();
    Channel channel(session);

    channel.Receive("v1|1|1/1|HELLO|addon=0.1.0;proto=1", Start);
    session.Granted.erase(rbac::RBAC_PERM_ADMIN_CHAR_VIEW);
    channel.Receive("v1|1|1/1|HELLO|addon=0.1.0;proto=1", Start + std::chrono::milliseconds(29999));
    channel.Receive("v1|1|1/1|HELLO|addon=0.1.0;proto=1", Start + std::chrono::seconds(30));

    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|CAPS|api=1.26;proto=1;perms=1100,1101,1106,1117;realm=3",
        "v1|1|1/1|CAPS|api=1.26;proto=1;perms=1100,1101,1106,1117;realm=3", "v1|1|1/1|CAPS|api=1.26;proto=1;perms=1100,1101,1117;realm=3" });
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

    CHECK(session.Sent == std::vector<std::string>{ "v1|2|1/1|CAPS|api=1.26;proto=1;perms=1100,1101,1106,1117;realm=3",
        "v1|1|1/1|CAPS|api=1.26;proto=1;perms=1100,1101,1117;realm=3" });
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
    channel.Receive("v1|9|1/1|UNSTUCK|name=Thrall", Start);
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
    CHECK((session.Toolbar[8].Op == ToolbarOp::Unstuck && session.Toolbar[8].Name == "Thrall"));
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
    session.Result.Name = "Thrall";
    channel.Receive("v1|7|1/1|UNSTUCK|name=Thrall", Start);
    session.Result.Name = "Gm";
    channel.Receive("v1|8|1/1|UNSTUCK|", Start);

    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|OK|on=1", "v1|2|1/1|OK|on=0", "v1|3|1/1|OK|on=1", "v1|4|1/1|OK|rate=2.50",
        "v1|5|1/1|OK|name=Ana", "v1|6|1/1|OK|name=Ana", "v1|7|1/1|OK|name=Thrall", "v1|8|1/1|OK|name=Gm" });
}

TEST_CASE("A toolbar operation that could not run is answered with not_found, not_online, higher_security or failed", "[admin][addon]")
{
    FakeSession session = Toolbar();
    Channel channel(session);

    session.Result = { .Outcome = ToolbarOutcome::NotFound };
    channel.Receive("v1|1|1/1|APPEAR|name=Nobody", Start);
    session.Result = { .Outcome = ToolbarOutcome::NotOnline };
    channel.Receive("v1|2|1/1|SUMMON|name=Ana", Start);
    session.Result = { .Outcome = ToolbarOutcome::Failed };
    channel.Receive("v1|3|1/1|SPEED|rate=2", Start);
    session.Result = { .Outcome = ToolbarOutcome::HigherSecurity };
    channel.Receive("v1|4|1/1|UNSTUCK|name=Thrall", Start);

    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|ERR|code=not_found", "v1|2|1/1|ERR|code=not_online", "v1|3|1/1|ERR|code=failed",
        "v1|4|1/1|ERR|code=higher_security" });
}

TEST_CASE("UNSTUCK of an unknown character is answered with not_found without loading a security level", "[admin][addon]")
{
    FakeSession session = Toolbar();
    Channel channel(session);

    channel.Receive("v1|1|1/1|UNSTUCK|name=Nobody", Start);

    CHECK(session.SecurityLoads.empty());
    CHECK(session.Toolbar.empty());
    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|ERR|code=not_found" });
}

TEST_CASE("UNSTUCK of an online character with a higher security level is answered with higher_security at once and not run", "[admin][addon][security]")
{
    FakeSession session = Toolbar();
    session.OnlineSecurity[7] = 3;
    Channel channel(session);

    channel.Receive("v1|1|1/1|UNSTUCK|name=Thrall", Start);

    CHECK(session.SecurityLoads.empty());
    CHECK(session.Toolbar.empty());
    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|ERR|code=higher_security" });
}

TEST_CASE("UNSTUCK of an offline character answers only after its account's security level has loaded", "[admin][addon]")
{
    FakeSession session = Toolbar();
    session.OnlineSecurity.erase(7);
    Channel channel(session);

    channel.Receive("v1|1|1/1|UNSTUCK|name=Thrall", Start);
    channel.Update(Start);

    REQUIRE(session.SecurityLoads.size() == 1);
    CHECK(session.SecurityLoads[0].first.AccountId == 7);
    CHECK(session.Toolbar.empty());
    CHECK(session.Sent.empty());

    session.Result.Name = "Thrall";
    session.SecurityLoads[0].second(2);
    CHECK(session.Sent.empty());
    channel.Update(Start);

    REQUIRE(session.Toolbar.size() == 1);
    CHECK((session.Toolbar[0].Op == ToolbarOp::Unstuck && session.Toolbar[0].Name == "Thrall"));
    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|OK|name=Thrall" });
}

TEST_CASE("UNSTUCK of an offline character with a lower security level runs after the load", "[admin][addon]")
{
    FakeSession session = Toolbar();
    session.OnlineSecurity.erase(7);
    Channel channel(session);

    channel.Receive("v1|1|1/1|UNSTUCK|name=Thrall", Start);
    REQUIRE(session.SecurityLoads.size() == 1);
    session.Result.Name = "Thrall";
    session.SecurityLoads[0].second(0);
    channel.Update(Start);

    CHECK(session.Toolbar.size() == 1);
    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|OK|name=Thrall" });
}

TEST_CASE("UNSTUCK of an offline character with a higher security level is answered with higher_security after the load and not run", "[admin][addon][security]")
{
    FakeSession session = Toolbar();
    session.OnlineSecurity.erase(7);
    Channel channel(session);

    channel.Receive("v1|1|1/1|UNSTUCK|name=Thrall", Start);
    REQUIRE(session.SecurityLoads.size() == 1);
    session.SecurityLoads[0].second(3);
    channel.Update(Start);

    CHECK(session.Toolbar.empty());
    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|ERR|code=higher_security" });
}

TEST_CASE("UNSTUCK compares the loaded security level with the operator's level when the load completes", "[admin][addon][security]")
{
    FakeSession session = Toolbar();
    session.OnlineSecurity.erase(7);
    Channel channel(session);

    channel.Receive("v1|1|1/1|UNSTUCK|name=Thrall", Start);
    REQUIRE(session.SecurityLoads.size() == 1);
    session.Level = 1;
    session.SecurityLoads[0].second(2);
    channel.Update(Start);

    CHECK(session.Toolbar.empty());
    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|ERR|code=higher_security" });
}

TEST_CASE("A security level that loads after the channel is gone is dropped", "[admin][addon]")
{
    FakeSession session = Toolbar();
    session.OnlineSecurity.erase(7);
    {
        Channel channel(session);
        channel.Receive("v1|1|1/1|UNSTUCK|name=Thrall", Start);
    }

    REQUIRE(session.SecurityLoads.size() == 1);
    session.SecurityLoads[0].second(0);

    CHECK(session.Toolbar.empty());
    CHECK(session.Sent.empty());
    CHECK(session.Detached.empty());
}

TEST_CASE("UNSTUCK of an offline character answers only after the session has run it", "[admin][addon]")
{
    FakeSession session = Toolbar();
    session.OnlineSecurity.erase(7);
    session.DeferUnstuck = true;
    Channel channel(session);

    channel.Receive("v1|1|1/1|UNSTUCK|name=Thrall", Start);
    REQUIRE(session.SecurityLoads.size() == 1);
    session.SecurityLoads[0].second(0);
    channel.Update(Start);

    REQUIRE(session.UnstuckRuns.size() == 1);
    CHECK(session.Toolbar.size() == 1);
    CHECK(session.Sent.empty());

    channel.Receive("v1|1|1/1|UNSTUCK|name=Thrall", Start);
    channel.Update(Start);
    CHECK(session.UnstuckRuns.size() == 1);
    CHECK(session.Sent.empty());

    session.UnstuckRuns[0]({ .Outcome = ToolbarOutcome::Done, .Name = "Thrall" });
    CHECK(session.Sent.empty());
    channel.Update(Start);

    CHECK(session.Toolbar.size() == 1);
    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|OK|name=Thrall" });
}

TEST_CASE("UNSTUCK of an offline character whose run fails is answered with the outcome of the run", "[admin][addon]")
{
    FakeSession session = Toolbar();
    session.OnlineSecurity.erase(7);
    session.DeferUnstuck = true;
    Channel channel(session);

    channel.Receive("v1|1|1/1|UNSTUCK|name=Thrall", Start);
    session.SecurityLoads[0].second(0);
    channel.Update(Start);
    REQUIRE(session.UnstuckRuns.size() == 1);
    session.UnstuckRuns[0]({ .Outcome = ToolbarOutcome::Failed });
    channel.Update(Start);

    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|ERR|code=failed" });
}

TEST_CASE("An UNSTUCK run that ends after the channel is gone is dropped", "[admin][addon]")
{
    FakeSession session = Toolbar();
    session.OnlineSecurity.erase(7);
    session.DeferUnstuck = true;
    {
        Channel channel(session);
        channel.Receive("v1|1|1/1|UNSTUCK|name=Thrall", Start);
        session.SecurityLoads[0].second(0);
        channel.Update(Start);
    }

    REQUIRE(session.UnstuckRuns.size() == 1);
    session.UnstuckRuns[0]({ .Outcome = ToolbarOutcome::Done, .Name = "Thrall" });

    CHECK(session.Sent.empty());
    CHECK(session.Detached.empty());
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

TEST_CASE("Target panel actions without their permission are answered with permission_denied and the permission, are not run and are audited", "[admin][addon][security]")
{
    FakeSession session = Gm();
    session.Granted.erase(rbac::RBAC_PERM_ADMIN_CHAR_VIEW);
    Channel channel(session);

    channel.Receive("v1|1|1/1|CHARINFO|name=Thrall", Start);
    channel.Receive("v1|2|1/1|KICK|name=Thrall;reason=x", Start);
    channel.Receive("v1|3|1/1|MUTE|name=Thrall;minutes=5;reason=x", Start);
    channel.Receive("v1|4|1/1|BAN|name=Thrall;target=account;minutes=5;reason=x", Start);
    channel.Receive("v1|5|1/1|TPGOTO|name=Thrall;reason=x", Start);
    channel.Receive("v1|6|1/1|TPSUMMON|name=Thrall;reason=x", Start);

    CHECK(session.Submitted.empty());
    CHECK(session.Loads.empty());
    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|ERR|code=permission_denied;perm=1106",
        "v1|2|1/1|ERR|code=permission_denied;perm=1111", "v1|3|1/1|ERR|code=permission_denied;perm=1111",
        "v1|4|1/1|ERR|code=permission_denied;perm=1111", "v1|5|1/1|ERR|code=permission_denied;perm=1108",
        "v1|6|1/1|ERR|code=permission_denied;perm=1108" });
    REQUIRE(session.Events.size() == 5);
    CHECK(ActionEvent(session, 0).Action == "kick");
    CHECK(ActionEvent(session, 0).Result == "permission_denied");
    CHECK(ActionEvent(session, 0).TargetName == "Thrall");
    CHECK(ActionEvent(session, 0).MessageId == 2);
    CHECK(ActionEvent(session, 1).Action == "mute");
    CHECK(ActionEvent(session, 2).Action == "ban");
    CHECK(ActionEvent(session, 3).Action == "goto");
    CHECK(ActionEvent(session, 4).Action == "summon");
    CHECK(ActionEvent(session, 4).Result == "permission_denied");
}

TEST_CASE("Security: target panel requests without a reason, with a bad reason, a permanent ban or a missing, extra or out-of-range field are answered with invalid and are not run", "[admin][addon][security]")
{
    std::vector<std::string> const requests = { "CHARINFO|", "CHARINFO|name=", "CHARINFO|name=Thrall;reason=x", "KICK|name=Thrall",
        "KICK|name=Thrall;reason=", "KICK|name=Thrall;reason=%20%09",
        "KICK|name=Thrall;reason=a%0Ab", "KICK|name=Thrall;reason=a%7Fb", "KICK|name=Thrall;reason=%C3%28", "KICK|reason=x",
        "KICK|name=;reason=x", "KICK|name=Thrall;reason=x;minutes=5", "KICK|name=Thrall;reason=x;nam=Thrall", "MUTE|name=Thrall;reason=x",
        "MUTE|name=Thrall;minutes=0;reason=x", "MUTE|name=Thrall;minutes=525601;reason=x", "MUTE|name=Thrall;minutes=-5;reason=x",
        "MUTE|name=Thrall;minutes=5m;reason=x", "MUTE|name=Thrall;minutes=+5;reason=x", "MUTE|name=Thrall;minutes=5", "BAN|name=Thrall;target=account;reason=x",
        "BAN|name=Thrall;target=account;minutes=0;reason=x", "BAN|name=Thrall;target=account;minutes=;reason=x",
        "BAN|name=Thrall;target=account;minutes=71582789;reason=x", "BAN|name=Thrall;target=realm;minutes=5;reason=x",
        "BAN|name=Thrall;minutes=5;reason=x", "BAN|name=Thrall;target=account;minutes=5", "TPGOTO|name=Thrall",
        "TPGOTO|name=Thrall;reason=x;on=1", "TPSUMMON|name=Thrall", "TPSUMMON|reason=x" };

    for (std::string const& request : requests)
    {
        INFO(request);
        FakeSession session = Sanctioner();
        Channel channel(session);

        channel.Receive("v1|9|1/1|" + request, Start);

        CHECK(session.Submitted.empty());
        CHECK(session.Loads.empty());
        CHECK(session.Sent == std::vector<std::string>{ "v1|9|1/1|ERR|code=invalid" });
    }

    FakeSession session = Sanctioner();
    Channel channel(session);
    Optional<std::vector<std::string>> frames = Encode(Message{ .Id = 9, .Op = "KICK", .Payload = { { "name", "Thrall" }, { "reason", std::string(256, 'r') } } });
    REQUIRE(frames.has_value());
    REQUIRE(frames->size() == 2);
    for (std::string const& frame : *frames)
        channel.Receive(frame, Start);

    CHECK(session.Submitted.empty());
    CHECK(session.Sent == std::vector<std::string>{ "v1|9|1/1|ERR|code=invalid" });
}

TEST_CASE("An invalid target panel action is audited with invalid, the given name, the resolved guid and the trimmed reason", "[admin][addon][security]")
{
    FakeSession session = Sanctioner();
    Channel channel(session);

    channel.Receive("v1|1|1/1|MUTE|name=Thrall;minutes=0;reason= spam ", Start);
    channel.Receive("v1|2|1/1|BAN|name=Nobody;target=realm;minutes=5;reason=bot", Start);
    channel.Receive("v1|3|1/1|TPGOTO|name=Thrall", Start);
    channel.Receive("v1|4|1/1|TPSUMMON|reason=x", Start);
    channel.Receive("v1|5|1/1|CHARINFO|name=Thrall;reason=x", Start);

    CHECK(session.Submitted.empty());
    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|ERR|code=invalid", "v1|2|1/1|ERR|code=invalid", "v1|3|1/1|ERR|code=invalid",
        "v1|4|1/1|ERR|code=invalid", "v1|5|1/1|ERR|code=invalid" });
    REQUIRE(session.Events.size() == 4);
    Trinity::Admin::AddonActionEvent const& mute = ActionEvent(session, 0);
    CHECK(mute.Action == "mute");
    CHECK(mute.Result == "invalid");
    CHECK(mute.TargetName == "Thrall");
    CHECK(mute.TargetGuid == 42);
    CHECK(mute.Reason == "spam");
    CHECK(mute.ParametersJson == "{}");
    CHECK(mute.MessageId == 1);
    CHECK(ActionEvent(session, 1).Action == "ban");
    CHECK(ActionEvent(session, 1).TargetName == "Nobody");
    CHECK(ActionEvent(session, 1).TargetGuid == 0);
    CHECK(ActionEvent(session, 1).Reason == "bot");
    CHECK(ActionEvent(session, 2).Action == "goto");
    CHECK(ActionEvent(session, 2).Reason.empty());
    CHECK(ActionEvent(session, 3).Action == "summon");
    CHECK(ActionEvent(session, 3).TargetName.empty());
    CHECK(ActionEvent(session, 3).TargetGuid == 0);
    CHECK(ActionEvent(session, 3).Result == "invalid");
}

TEST_CASE("Every target panel operation name maps to its operation and back", "[admin][addon]")
{
    for (std::string_view name : { "CHARINFO", "KICK", "MUTE", "BAN", "TPGOTO", "TPSUMMON", "GIVEITEM" })
    {
        INFO(name);
        Optional<TargetOp> op = TargetOpFromName(name);
        REQUIRE(op.has_value());
        CHECK(TargetOpName(*op) == name);
    }
    CHECK_FALSE(TargetOpFromName("SUMMON").has_value());
    CHECK_FALSE(TargetOpFromName("kick").has_value());
}

TEST_CASE("Target panel requests carry the trimmed reason, the minutes and the ban target", "[admin][addon]")
{
    Optional<TargetRequest> mute = ParseTargetRequest(TargetOp::Mute, { { "name", "Thrall" }, { "minutes", "525600" }, { "reason", "  spam \t" } });
    REQUIRE(mute.has_value());
    CHECK(mute->Name == "Thrall");
    CHECK(mute->Minutes == 525600);
    CHECK(mute->Reason == "spam");

    Optional<TargetRequest> ban = ParseTargetRequest(TargetOp::Ban, { { "reason", "bot" }, { "minutes", "71582788" }, { "target", "ip" }, { "name", "Thrall" } });
    REQUIRE(ban.has_value());
    CHECK(ban->Ban == Trinity::Admin::BanTarget::Ip);
    CHECK(ban->Minutes == 71582788);

    CHECK(ParseTargetRequest(TargetOp::Ban, { { "name", "T" }, { "target", "character" }, { "minutes", "1" }, { "reason", std::string(255, 'r') } })->Ban
        == Trinity::Admin::BanTarget::Character);
    CHECK(ParseTargetRequest(TargetOp::Kick, { { "name", "T" }, { "reason", "\xC3\xA4" } }).has_value());
}

TEST_CASE("A target panel action for an unknown character is answered with not_found, is not run and is audited", "[admin][addon]")
{
    FakeSession session = Sanctioner();
    Channel channel(session);

    channel.Receive("v1|1|1/1|KICK|name=Nobody;reason=x", Start);
    channel.Receive("v1|2|1/1|CHARINFO|name=Nobody", Start);

    CHECK(session.Submitted.empty());
    CHECK(session.Loads.empty());
    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|ERR|code=not_found", "v1|2|1/1|ERR|code=not_found" });
    REQUIRE(session.Events.size() == 1);
    CHECK(ActionEvent(session, 0).Result == "not_found");
    CHECK(ActionEvent(session, 0).TargetGuid == 0);
    CHECK(ActionEvent(session, 0).TargetName == "Nobody");
    CHECK(ActionEvent(session, 0).Reason == "x");
}

TEST_CASE("Security: without an audit stream every target panel action is answered with unavailable and not run; CHARINFO still works", "[admin][addon][security]")
{
    FakeSession session = Sanctioner();
    session.Audit = false;
    Channel channel(session);

    channel.Receive("v1|1|1/1|KICK|name=Thrall;reason=x", Start);
    channel.Receive("v1|2|1/1|MUTE|name=Thrall;minutes=5;reason=x", Start);
    channel.Receive("v1|3|1/1|BAN|name=Thrall;target=account;minutes=5;reason=x", Start);
    channel.Receive("v1|4|1/1|TPGOTO|name=Thrall;reason=x", Start);
    channel.Receive("v1|5|1/1|TPSUMMON|name=Thrall;reason=x", Start);
    channel.Receive("v1|6|1/1|CHARINFO|name=Thrall", Start);

    CHECK(session.Submitted.empty());
    CHECK(session.Events.empty());
    CHECK(session.Loads.size() == 1);
    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|ERR|code=unavailable", "v1|2|1/1|ERR|code=unavailable",
        "v1|3|1/1|ERR|code=unavailable", "v1|4|1/1|ERR|code=unavailable", "v1|5|1/1|ERR|code=unavailable" });
}

TEST_CASE("Target panel actions run as the operator's game account through the Admin API operations", "[admin][addon]")
{
    FakeSession session = Sanctioner();
    Channel channel(session);

    channel.Receive("v1|1|1/1|KICK|name=Thrall;reason=%20afk bot ", Start);
    channel.Receive("v1|2|1/1|MUTE|name=Thrall;minutes=30;reason=spam", Start);
    channel.Receive("v1|3|1/1|BAN|name=Thrall;target=character;minutes=1440;reason=bot", Start);
    channel.Receive("v1|4|1/1|TPGOTO|name=Thrall;reason=ticket 7", Start);
    channel.Receive("v1|5|1/1|TPSUMMON|name=Thrall;reason=ticket 8", Start);

    CHECK(session.Sent.empty());
    REQUIRE(session.Submitted.size() == 5);
    for (AdminRequest const& request : session.Submitted)
    {
        CHECK(request.Context.OperatorAccountId == 5);
        CHECK(Trinity::Admin::IsValidRequestId(request.Context.RequestId));
    }
    CHECK(session.Submitted[0].Context.RequestId != session.Submitted[1].Context.RequestId);
    CHECK(session.Submitted[0].Op == Trinity::Admin::Operation::Kick);
    CHECK(session.Submitted[0].Kick.CharacterGuid == 42);
    CHECK(session.Submitted[0].Kick.Reason == "afk bot");
    CHECK(session.Submitted[1].Op == Trinity::Admin::Operation::Mute);
    CHECK(session.Submitted[1].Mute.CharacterGuid == 42);
    CHECK(session.Submitted[1].Mute.DurationMinutes == 30);
    CHECK(session.Submitted[1].Mute.Reason == "spam");
    CHECK(session.Submitted[2].Op == Trinity::Admin::Operation::Ban);
    CHECK(session.Submitted[2].Ban.CharacterGuid == 42);
    CHECK(session.Submitted[2].Ban.Target == Trinity::Admin::BanTarget::Character);
    CHECK(session.Submitted[2].Ban.DurationSeconds == 86400);
    CHECK(session.Submitted[2].Ban.Reason == "bot");
    CHECK(session.Submitted[3].Op == Trinity::Admin::Operation::TeleportToPlayer);
    CHECK(session.Submitted[3].TeleportToPlayer.CharacterGuid == 9);
    CHECK(session.Submitted[3].TeleportToPlayer.TargetCharacterGuid == 42);
    CHECK(session.Submitted[3].TeleportToPlayer.Reason == "ticket 7");
    CHECK(session.Submitted[4].Op == Trinity::Admin::Operation::Summon);
    CHECK(session.Submitted[4].Summon.CharacterGuid == 42);
    CHECK(session.Submitted[4].Summon.Reason == "ticket 8");
}

TEST_CASE("A target panel action is answered with OK once its operation finished, and audited with the panel's parameters", "[admin][addon]")
{
    using namespace Trinity::Admin;
    FakeSession session = Sanctioner();
    Channel channel(session);

    channel.Receive("v1|1|1/1|KICK|name=Thrall;reason=afk", Start);
    channel.Receive("v1|2|1/1|MUTE|name=Thrall;minutes=30;reason=spam", Start);
    channel.Receive("v1|3|1/1|BAN|name=Thrall;target=ip;minutes=60;reason=bot", Start);
    channel.Receive("v1|4|1/1|TPGOTO|name=Thrall;reason=t", Start);
    channel.Receive("v1|5|1/1|TPSUMMON|name=Thrall;reason=t", Start);
    channel.Update(Start);
    CHECK(session.Sent.empty());
    CHECK(session.Events.empty());

    session.Answer(0, KickResponse{ .CharacterName = "Thrall", .AccountId = 7 });
    session.Answer(1, MuteResponse{ .AccountId = 7, .Online = false, .DurationMinutes = 30, .MutedUntilUnix = 0 });
    session.Answer(2, BanResponse{ .Target = BanTarget::Ip, .AccountId = 7, .CharacterName = "Thrall", .Ip = "10.0.0.7",
        .BannedAtUnix = 1796022000, .UnbanAtUnix = 1796025600, .SessionsKicked = 2 });
    session.Answer(3, TeleportResult{ .Op = Operation::TeleportToPlayer, .Moved = { .Online = true, .ZoneId = 1637 } });
    session.Answer(4, TeleportResult{ .Op = Operation::Summon, .Moved = { .Online = false, .ZoneId = 12 } });
    channel.Update(Start);

    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|OK|name=Thrall", "v1|2|1/1|OK|name=Thrall;minutes=30;online=0",
        "v1|3|1/1|OK|name=Thrall;target=ip;until=1796025600;kicked=2", "v1|4|1/1|OK|name=Thrall", "v1|5|1/1|OK|name=Thrall" });
    REQUIRE(session.Events.size() == 5);
    AddonActionEvent const& kick = ActionEvent(session, 0);
    CHECK(kick.BattlenetAccountId == 3);
    CHECK(kick.GameAccountId == 5);
    CHECK(kick.CharacterGuid == 9);
    CHECK(kick.Action == "kick");
    CHECK(kick.TargetGuid == 42);
    CHECK(kick.TargetName == "Thrall");
    CHECK(kick.ParametersJson == R"({"characterName":"Thrall"})");
    CHECK(kick.Reason == "afk");
    CHECK(kick.Result == "success");
    CHECK(kick.MessageId == 1);
    CHECK(ActionEvent(session, 1).ParametersJson == R"({"durationMinutes":30,"online":false,"accountId":7})");
    CHECK(ActionEvent(session, 2).ParametersJson
        == R"({"banTarget":"ip","durationSeconds":3600,"permanent":false,"accountId":7,"sessionsKicked":2,"ip":"10.0.0.7"})");
    CHECK(ActionEvent(session, 3).Action == "goto");
    CHECK(ActionEvent(session, 3).ParametersJson == R"({"targetGuid":42,"online":true,"zoneId":1637})");
    CHECK(ActionEvent(session, 4).Action == "summon");
    CHECK(ActionEvent(session, 4).ParametersJson == R"({"characterName":"Thrall","online":false,"zoneId":12})");
}

TEST_CASE("Security: the banned IP is only in the BAN answer of a session with ADMIN_CHAR_VIEW_SENSITIVE", "[admin][addon][security]")
{
    using namespace Trinity::Admin;
    FakeSession session = Sanctioner();
    Channel channel(session);
    BanResponse const banned{ .Target = BanTarget::Ip, .AccountId = 7, .CharacterName = "Thrall", .Ip = "10.0.0.7",
        .BannedAtUnix = 1796022000, .UnbanAtUnix = 1796025600, .SessionsKicked = 1 };

    channel.Receive("v1|1|1/1|BAN|name=Thrall;target=ip;minutes=60;reason=bot", Start);
    session.Answer(0, banned);
    channel.Update(Start);
    session.Granted.insert(rbac::RBAC_PERM_ADMIN_CHAR_VIEW_SENSITIVE);
    channel.Receive("v1|2|1/1|BAN|name=Thrall;target=ip;minutes=60;reason=bot", Start);
    session.Answer(1, banned);
    channel.Update(Start);

    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|OK|name=Thrall;target=ip;until=1796025600;kicked=1",
        "v1|2|1/1|OK|name=Thrall;target=ip;until=1796025600;kicked=1;ip=10.0.0.7" });
}

TEST_CASE("A refused target panel action is answered with the matching error and audited with it", "[admin][addon]")
{
    using namespace Trinity::Admin;
    FakeSession session = Sanctioner();
    Channel channel(session);

    channel.Receive("v1|1|1/1|KICK|name=Thrall;reason=x", Start);
    channel.Receive("v1|2|1/1|BAN|name=Thrall;target=account;minutes=5;reason=x", Start);
    session.Answer(0, Rejection{ .Code = RejectionCode::Conflict, .Detail = RejectionDetail::CharacterNotOnline });
    session.Answer(1, Rejection{ .Code = RejectionCode::Conflict, .Detail = RejectionDetail::AlreadyBanned });
    channel.Update(Start);

    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|ERR|code=not_online", "v1|2|1/1|ERR|code=already_banned" });
    CHECK(ActionEvent(session, 0).Result == "not_online");
    CHECK(ActionEvent(session, 0).ParametersJson == "{}");
    CHECK(ActionEvent(session, 1).Result == "already_banned");
    CHECK(ActionEvent(session, 1).ParametersJson == R"({"banTarget":"account","durationSeconds":300,"permanent":false})");
}

TEST_CASE("Security: an action still running when the channel goes away is handed over and audited once it finishes", "[admin][addon][security]")
{
    using namespace Trinity::Admin;
    FakeSession session = Sanctioner();
    {
        Channel channel(session);
        channel.Receive("v1|1|1/1|BAN|name=Thrall;target=account;minutes=60;reason=bot", Start);
        channel.Receive("v1|2|1/1|KICK|name=Thrall;reason=afk", Start);
        channel.Receive("v1|3|1/1|CHARINFO|name=Thrall", Start);
        session.Who.CharacterGuid = 0;
    }

    REQUIRE(session.Detached.size() == 2);
    CHECK(session.Events.empty());
    CHECK(session.Detached[0].Response.wait_for(std::chrono::seconds::zero()) == std::future_status::timeout);

    session.Answer(0, BanResponse{ .Target = BanTarget::Account, .AccountId = 7, .CharacterName = "Thrall", .UnbanAtUnix = 1796025600 });
    session.Answer(1, Rejection{ .Code = RejectionCode::Conflict, .Detail = RejectionDetail::CharacterNotOnline });

    AddonActionEvent const ban = session.Detached[0].Audit(session.Detached[0].Response.get());
    CHECK(ban.BattlenetAccountId == 3);
    CHECK(ban.GameAccountId == 5);
    CHECK(ban.CharacterGuid == 9);
    CHECK(ban.Action == "ban");
    CHECK(ban.TargetGuid == 42);
    CHECK(ban.TargetName == "Thrall");
    CHECK(ban.Reason == "bot");
    CHECK(ban.Result == "success");
    CHECK(ban.MessageId == 1);
    CHECK(ban.ParametersJson == R"({"banTarget":"account","durationSeconds":3600,"permanent":false,"accountId":7,"sessionsKicked":0})");

    AddonActionEvent const kick = session.Detached[1].Audit(session.Detached[1].Response.get());
    CHECK(kick.Action == "kick");
    CHECK(kick.CharacterGuid == 9);
    CHECK(kick.Result == "not_online");
    CHECK(kick.MessageId == 2);

    CHECK(session.Sent.empty());
    CHECK(session.Events.empty());
}

TEST_CASE("Admin API refusals map to FCADM error codes", "[admin][addon]")
{
    using namespace Trinity::Admin;
    auto code = [](RejectionCode rejection, RejectionDetail detail = RejectionDetail::Unspecified)
    {
        return ErrorCodeName(RejectionError(Rejection{ .Code = rejection, .Detail = detail }));
    };

    CHECK(code(RejectionCode::PermissionDenied) == "permission_denied");
    CHECK(code(RejectionCode::NotFound, RejectionDetail::CharacterNotFound) == "not_found");
    CHECK(code(RejectionCode::NotFound, RejectionDetail::TargetCharacterNotFound) == "not_found");
    CHECK(code(RejectionCode::NotFound, RejectionDetail::AccountNotFound) == "not_found");
    CHECK(code(RejectionCode::Conflict, RejectionDetail::CharacterNotOnline) == "not_online");
    CHECK(code(RejectionCode::Unavailable, RejectionDetail::CharacterNotOnline) == "not_online");
    CHECK(code(RejectionCode::Conflict, RejectionDetail::TargetNotInWorld) == "not_online");
    CHECK(code(RejectionCode::Conflict, RejectionDetail::AlreadyBanned) == "already_banned");
    CHECK(code(RejectionCode::Conflict, RejectionDetail::IpNotKnown) == "ip_not_known");
    CHECK(code(RejectionCode::InvalidRequest) == "invalid");
    CHECK(code(RejectionCode::InvalidRequest, RejectionDetail::InvalidDestination) == "failed");
    CHECK(code(RejectionCode::Conflict, RejectionDetail::OperatorNotInWorld) == "failed");
    CHECK(code(RejectionCode::Conflict, RejectionDetail::InstanceGroupMismatch) == "failed");
    CHECK(code(RejectionCode::Unavailable) == "unavailable");
    CHECK(code(RejectionCode::Internal) == "unavailable");
    CHECK(code(RejectionCode::NotFound, RejectionDetail::ItemNotFound) == "item_not_found");
    CHECK(code(RejectionCode::PermissionDenied, RejectionDetail::TargetHigherSecurity) == "higher_security");
}

TEST_CASE("Security: a target action on a character with a higher security level is answered with higher_security and audited so", "[admin][addon][security]")
{
    using namespace Trinity::Admin;
    FakeSession session = Sanctioner();
    Channel channel(session);

    channel.Receive("v1|1|1/1|KICK|name=Thrall;reason=x", Start);
    channel.Receive("v1|2|1/1|TPGOTO|name=Thrall;reason=x", Start);
    for (std::size_t i = 0; i < 2; ++i)
        session.Answer(i, Rejection{ .Code = RejectionCode::PermissionDenied, .Detail = RejectionDetail::TargetHigherSecurity });
    channel.Update(Start);

    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|ERR|code=higher_security", "v1|2|1/1|ERR|code=higher_security" });
    REQUIRE(session.Events.size() == 2);
    CHECK(ActionEvent(session, 0).Result == "higher_security");
    CHECK(ActionEvent(session, 1).Result == "higher_security");
}

TEST_CASE("A refusal for a missing permission from the Admin API names the permission", "[admin][addon][security]")
{
    using namespace Trinity::Admin;
    FakeSession session = Sanctioner();
    Channel channel(session);

    channel.Receive("v1|1|1/1|KICK|name=Thrall;reason=x", Start);
    session.Answer(0, Rejection{ .Code = RejectionCode::PermissionDenied, .RequiredPermission = 1111 });
    channel.Update(Start);

    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|ERR|code=permission_denied;perm=1111" });
}

TEST_CASE("Going to or summoning oneself is answered with failed and not run", "[admin][addon]")
{
    FakeSession session = Sanctioner();
    Channel channel(session);

    channel.Receive("v1|1|1/1|TPGOTO|name=Gm;reason=x", Start);
    channel.Receive("v1|2|1/1|TPSUMMON|name=Gm;reason=x", Start);

    CHECK(session.Submitted.empty());
    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|ERR|code=failed", "v1|2|1/1|ERR|code=failed" });
    CHECK(ActionEvent(session, 1).Result == "failed");
}

TEST_CASE("Security: a repeat of a target panel request that is still running is dropped; once answered the repeat gets the stored answer", "[admin][addon][security]")
{
    FakeSession session = Sanctioner();
    Channel channel(session);

    channel.Receive("v1|1|1/1|KICK|name=Thrall;reason=x", Start);
    channel.Receive("v1|1|1/1|KICK|name=Thrall;reason=x", Start + std::chrono::seconds(1));
    channel.Receive("v1|2|1/1|CHARINFO|name=Thrall", Start);
    channel.Receive("v1|2|1/1|CHARINFO|name=Thrall", Start);
    CHECK(session.Submitted.size() == 1);
    CHECK(session.Loads.size() == 1);
    CHECK(session.Sent.empty());

    session.Answer(0, Trinity::Admin::KickResponse{ .CharacterName = "Thrall", .AccountId = 7 });
    channel.Update(Start + std::chrono::seconds(2));
    channel.Receive("v1|1|1/1|KICK|name=Thrall;reason=x", Start + std::chrono::seconds(3));

    CHECK(session.Submitted.size() == 1);
    CHECK(session.Events.size() == 1);
    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|OK|name=Thrall", "v1|1|1/1|OK|name=Thrall" });
}

TEST_CASE("CHARINFO loads the character and is answered once the record is there, and tells the Admin API who looked", "[admin][addon]")
{
    FakeSession session = Gm();
    Channel channel(session);

    channel.Receive("v1|1|1/1|CHARINFO|name=Thrall", Start);
    REQUIRE(session.Loads.size() == 1);
    CHECK(session.Loads[0].first.Guid == 42);
    channel.Update(Start);
    CHECK(session.Sent.empty());

    session.Loads[0].second(CharacterInfo{ .Name = "Thrall", .Guid = 42, .Level = 10, .AccountId = 7 });
    CHECK(session.Sent.empty());
    channel.Update(Start);

    REQUIRE(session.Sent.size() == 1);
    CHECK(session.Sent[0].starts_with("v1|1|1/1|OK|name=Thrall;guid=42;level=10;"));
    REQUIRE(session.Events.size() == 1);
    auto const* viewed = std::get_if<Trinity::Admin::AddonCharacterViewedEvent>(&session.Events[0]);
    REQUIRE(viewed);
    CHECK(viewed->BattlenetAccountId == 3);
    CHECK(viewed->GameAccountId == 5);
    CHECK(viewed->ViewerGuid == 9);
    CHECK(viewed->CharacterGuid == 42);
}

TEST_CASE("CHARINFO for a character whose record cannot be loaded is answered with not_found", "[admin][addon]")
{
    FakeSession session = Gm();
    Channel channel(session);

    channel.Receive("v1|1|1/1|CHARINFO|name=Thrall", Start);
    session.Loads[0].second({});
    channel.Update(Start);

    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|ERR|code=not_found" });
    CHECK(session.Events.empty());
}

TEST_CASE("Security: CHARINFO has e-mail, last IP, last login and the IP ban only for a session with ADMIN_CHAR_VIEW_SENSITIVE", "[admin][addon][security]")
{
    FakeSession session = Gm();
    Channel channel(session);

    channel.Receive("v1|1|1/1|CHARINFO|name=Thrall", Start);
    session.Loads[0].second(FullRecord());
    channel.Update(Start);
    session.Granted.insert(rbac::RBAC_PERM_ADMIN_CHAR_VIEW_SENSITIVE);
    channel.Receive("v1|2|1/1|CHARINFO|name=Thrall", Start);
    session.Loads[1].second(FullRecord());
    channel.Update(Start);

    Reassembler reassembler;
    std::vector<Message> answers;
    for (std::string const& frame : session.Sent)
    {
        Reassembler::Result result = reassembler.Add(frame, Start);
        if (Message const* message = std::get_if<Message>(&result))
            answers.push_back(*message);
    }
    REQUIRE(answers.size() == 2);
    for (std::string_view key : { "email", "lastip", "lastlogin", "ipban", "ipbanreason" })
    {
        INFO(key);
        CHECK_FALSE(FindField(answers[0].Payload, key).has_value());
        CHECK(FindField(answers[1].Payload, key).has_value());
    }
    CHECK(answers[1].Payload == CharInfoMessage(2, FullRecord(), true, 1796022000).Payload);
}

TEST_CASE("The largest CHARINFO answer is split into several frames, at most 32, and comes back whole", "[admin][addon]")
{
    CharacterInfo info = FullRecord();
    info.Name = std::string(12, 'N');
    info.AccountName = std::string(32, 'A');
    info.BattleTag = std::string(32, 'B');
    info.Guild = std::string(24, ';');
    info.MuteReason = std::string(255, '%');
    info.MuteBy = std::string(32, '=');
    info.Email = std::string(255, '@');
    info.IpBanReason = std::string(255, '|');
    info.LastIp = "255.255.255.255";
    for (BanEntry& ban : info.Bans)
    {
        ban.By = std::string(32, ';');
        ban.Reason = std::string(255, '%');
    }
    for (MuteEntry& mute : info.Mutes)
    {
        mute.By = std::string(32, ';');
        mute.Reason = std::string(255, '%');
    }
    Message const answer = CharInfoMessage(7, info, true, 1796022000);

    Optional<std::vector<std::string>> frames = Encode(answer);
    REQUIRE(frames.has_value());
    CHECK(frames->size() > 1);
    CHECK(frames->size() <= 32);

    Reassembler reassembler;
    Reassembler::Result result = Reassembler::Pending{};
    for (std::string const& frame : *frames)
        result = reassembler.Add(frame, Start);
    Message const* whole = std::get_if<Message>(&result);
    REQUIRE(whole);
    CHECK(whole->Payload == answer.Payload);
}

TEST_CASE("CHARINFO fields: online zone, mute end or minutes of a mute that starts at the next login, newest five bans and three mutes with reasons cut to 80 bytes", "[admin][addon]")
{
    CharacterInfo info = FullRecord();
    info.Bans[1].Reason = std::string(79, 'x') + "\xC3\xA4" + "tail";
    Message const answer = CharInfoMessage(3, info, false, 1796022000);

    CHECK(answer.Op == "OK");
    std::vector<std::string> keys;
    for (auto const& field : answer.Payload)
        keys.push_back(field.first);
    CHECK(keys == std::vector<std::string>{ "name", "guid", "level", "race", "class", "online", "acc", "accname", "btag", "played", "lplayed",
        "gold", "guild", "zone", "mute", "mutereason", "muteby", "bans", "ban1", "ban2", "ban3", "ban4", "ban5", "mutes", "mute1", "mute2",
        "mute3" });
    CHECK(FindField(answer.Payload, "online") == "1");
    CHECK(FindField(answer.Payload, "gold") == "12345678");
    CHECK(FindField(answer.Payload, "zone") == "1637");
    CHECK(FindField(answer.Payload, "mute") == "1796025600");
    CHECK(FindField(answer.Payload, "bans") == "6");
    CHECK(FindField(answer.Payload, "ban1") == "a,1796000000,0,1,Ana  the GM," + std::string(80, 'a'));
    CHECK(FindField(answer.Payload, "ban2") == "c,1795999999,1796100000,0,Ana  the GM," + std::string(79, 'x'));
    CHECK(FindField(answer.Payload, "mutes") == "4");
    CHECK(FindField(answer.Payload, "mute1") == "1795000000,60,Bo,caps, again");

    info.Online = false;
    info.MuteTime = -2700;
    info.Guild.clear();
    info.BattleTag.clear();
    info.Bans.clear();
    info.BanCount = 0;
    Message const offline = CharInfoMessage(3, info, false, 1796022000);
    CHECK(FindField(offline.Payload, "online") == "0");
    CHECK_FALSE(FindField(offline.Payload, "zone").has_value());
    CHECK_FALSE(FindField(offline.Payload, "guild").has_value());
    CHECK_FALSE(FindField(offline.Payload, "btag").has_value());
    CHECK(FindField(offline.Payload, "mute") == "45");
    CHECK(FindField(offline.Payload, "mutepending") == "1");
    CHECK(FindField(offline.Payload, "mutereason") == "spam");
    CHECK(FindField(offline.Payload, "bans") == "0");
    CHECK_FALSE(FindField(offline.Payload, "ban1").has_value());

    info.MuteTime = 1796000000;
    Message const expired = CharInfoMessage(3, info, false, 1796022000);
    CHECK(FindField(expired.Payload, "mute") == "0");
    CHECK_FALSE(FindField(expired.Payload, "mutepending").has_value());
    CHECK_FALSE(FindField(expired.Payload, "mutereason").has_value());
    CHECK_FALSE(FindField(expired.Payload, "muteby").has_value());
}

TEST_CASE("NOTES is a server message with id 0: character guid, total and up to three notes as time, author and body", "[admin][addon]")
{
    Trinity::Admin::AddonNotesRequest notes{ .ViewerGuid = 9, .CharacterGuid = 42, .Total = 5, .Notes = {
        { .CreatedAtUnix = 1796022000, .Author = "ana@example.org", .Body = "Warned; twice" }, { .CreatedAtUnix = 1796000000, .Author = "#12", .Body = "ok" } } };

    Message const message = NotesMessage(notes);

    CHECK(message.Id == 0);
    CHECK(message.Op == "NOTES");
    Optional<std::vector<std::string>> frames = Encode(message);
    REQUIRE(frames.has_value());
    CHECK(*frames == std::vector<std::string>{ "v1|0|1/1|NOTES|guid=42;total=5;n1=1796022000,ana@example.org,Warned%3B twice;n2=1796000000,#12,ok" });
}

TEST_CASE("ITEMSEARCH without ADMIN_ITEM_GRANT is answered with permission_denied and perm 1109, searches nothing and is not audited", "[admin][addon][security]")
{
    FakeSession session = Gm();
    Channel channel(session);

    channel.Receive("v1|1|1/1|ITEMSEARCH|q=Donnerzorn", Start);

    CHECK(session.Searches.empty());
    CHECK(session.Events.empty());
    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|ERR|code=permission_denied;perm=1109" });
}

TEST_CASE("Security: ITEMSEARCH with a missing, extra, empty, too short, too long or out-of-range query or a control byte is answered with invalid and searches nothing", "[admin][addon][security]")
{
    std::vector<std::string> const requests = { "ITEMSEARCH|", "ITEMSEARCH|q=", "ITEMSEARCH|q=%20%20%20", "ITEMSEARCH|q=ab",
        "ITEMSEARCH|q=%20ab%20", "ITEMSEARCH|q=0", "ITEMSEARCH|q=4294967296", "ITEMSEARCH|q=12345678901", "ITEMSEARCH|q=" + std::string(65, 'a'),
        "ITEMSEARCH|q=abc%0Adef", "ITEMSEARCH|q=abc%7F", "ITEMSEARCH|q=%C3%28abc", "ITEMSEARCH|q=abc;name=x", "ITEMSEARCH|query=abc" };

    for (std::string const& request : requests)
    {
        INFO(request);
        FakeSession session = Granter();
        Channel channel(session);

        channel.Receive("v1|9|1/1|" + request, Start);

        CHECK(session.Searches.empty());
        CHECK(session.Events.empty());
        CHECK(session.Sent == std::vector<std::string>{ "v1|9|1/1|ERR|code=invalid" });
    }
}

TEST_CASE("ITEMSEARCH looks up digits as an item entry and other text of 3 to 64 bytes, trimmed, as part of a name", "[admin][addon]")
{
    FakeSession session = Granter();
    Channel channel(session);

    channel.Receive("v1|1|1/1|ITEMSEARCH|q=19019", Start);
    channel.Receive("v1|2|1/1|ITEMSEARCH|q=4294967295", Start);
    channel.Receive("v1|3|1/1|ITEMSEARCH|q=%20Donnerzorn%09", Start);
    channel.Receive("v1|4|1/1|ITEMSEARCH|q=" + std::string(64, 'a'), Start);
    channel.Receive("v1|5|1/1|ITEMSEARCH|q=%C3%A4ra", Start);
    channel.Receive("v1|6|1/1|ITEMSEARCH|q=12a", Start);

    REQUIRE(session.Searches.size() == 6);
    CHECK(session.Searches[0].Entry == 19019);
    CHECK(session.Searches[1].Entry == 4294967295);
    CHECK(session.Searches[2].Entry == 0);
    CHECK(session.Searches[2].Text == "Donnerzorn");
    CHECK(session.Searches[3].Text == std::string(64, 'a'));
    CHECK(session.Searches[4].Text == "\xC3\xA4ra");
    CHECK(session.Searches[5].Entry == 0);
    CHECK(session.Searches[5].Text == "12a");
}

TEST_CASE("ITEMSEARCH answers the hits by entry ascending as entry, quality and name, at most 20 with more=1 beyond that, and needs no audit stream", "[admin][addon]")
{
    FakeSession session = Granter();
    session.Audit = false;
    Channel channel(session);

    session.Items = { { .Entry = 19019, .Quality = 5, .Name = "Thunderfury, Blessed Blade of the Windseeker" },
        { .Entry = 17182, .Quality = 5, .Name = "Sulfuras, Hand of Ragnaros" } };
    channel.Receive("v1|1|1/1|ITEMSEARCH|q=Donnerzorn", Start);

    session.Items.clear();
    channel.Receive("v1|2|1/1|ITEMSEARCH|q=Nichts", Start);

    for (uint32 entry = 30; entry > 9; --entry)
        session.Items.push_back({ .Entry = entry, .Quality = entry % 8, .Name = "Item " + std::to_string(entry) });
    channel.Receive("v1|3|1/1|ITEMSEARCH|q=Item", Start);

    session.Items.pop_back();
    channel.Receive("v1|4|1/1|ITEMSEARCH|q=Item", Start);

    CHECK(session.Events.empty());
    REQUIRE(session.Sent.size() == 6);
    CHECK(session.Sent[0] == "v1|1|1/1|OK|count=2;i1=17182,5,Sulfuras, Hand of Ragnaros;i2=19019,5,Thunderfury, Blessed Blade of the Windseeker");
    CHECK(session.Sent[1] == "v1|2|1/1|OK|count=0");

    Reassembler reassembler;
    Optional<Message> more;
    for (std::string const& frame : { session.Sent[2], session.Sent[3] })
    {
        Reassembler::Result result = reassembler.Add(frame, Start);
        if (Message const* message = std::get_if<Message>(&result))
            more = *message;
    }
    REQUIRE(more.has_value());
    REQUIRE(more->Payload.size() == 22);
    CHECK(more->Payload[0] == Trinity::Admin::Addon::Field{ "count", "20" });
    CHECK(more->Payload[1] == Trinity::Admin::Addon::Field{ "more", "1" });
    CHECK(more->Payload[2] == Trinity::Admin::Addon::Field{ "i1", "10,2,Item 10" });
    CHECK(more->Payload[21] == Trinity::Admin::Addon::Field{ "i20", "29,5,Item 29" });

    CHECK(session.Sent[4].starts_with("v1|4|1/2|OK|count=20;i1=11,3,Item 11;"));
    CHECK(session.Sent[5].ends_with(";i20=30,6,Item 30"));
}

TEST_CASE("An item name matches a search text anywhere in it, in any case, umlauts included", "[admin][addon]")
{
    auto matches = [](std::string_view name, std::string_view text)
    {
        Optional<SearchQuery> query = ParseSearchQuery({ { "q", std::string(text) } });
        REQUIRE(query.has_value());
        return NameMatches(name, *query);
    };

    CHECK(matches("Donnerzorn, gesegnete Klinge des Windsuchers", "donnerZORN"));
    CHECK(matches("Donnerzorn, gesegnete Klinge des Windsuchers", "klinge des"));
    CHECK(matches("\xC3\x84ra der Schatten", "\xC3\xA4ra"));
    CHECK_FALSE(matches("Sulfuras, Hand von Ragnaros", "Donnerzorn"));
    CHECK_FALSE(matches("Sulfuras", "Sulfuras, Hand"));
}

TEST_CASE("GIVEITEM without ADMIN_ITEM_GRANT is answered with permission_denied and perm 1109, is not run and is audited", "[admin][addon][security]")
{
    FakeSession session = Sanctioner();
    Channel channel(session);

    channel.Receive("v1|1|1/1|GIVEITEM|name=Thrall;item=19019;count=1;reason=x", Start);

    CHECK(session.Submitted.empty());
    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|ERR|code=permission_denied;perm=1109" });
    REQUIRE(session.Events.size() == 1);
    CHECK(ActionEvent(session, 0).Action == "give_item");
    CHECK(ActionEvent(session, 0).Result == "permission_denied");
    CHECK(ActionEvent(session, 0).TargetName == "Thrall");
    CHECK(ActionEvent(session, 0).TargetGuid == 42);
    CHECK(ActionEvent(session, 0).ParametersJson == "{}");
}

TEST_CASE("Security: GIVEITEM with a missing, extra or out-of-range field, a signed count or a bad reason is answered with invalid, is not run and is audited with {}", "[admin][addon][security]")
{
    std::vector<std::string> const requests = { "GIVEITEM|name=Thrall;item=19019;count=1", "GIVEITEM|item=19019;count=1;reason=x",
        "GIVEITEM|name=;item=19019;count=1;reason=x", "GIVEITEM|name=Thrall;count=1;reason=x", "GIVEITEM|name=Thrall;item=19019;reason=x",
        "GIVEITEM|name=Thrall;item=0;count=1;reason=x", "GIVEITEM|name=Thrall;item=4294967296;count=1;reason=x",
        "GIVEITEM|name=Thrall;item=abc;count=1;reason=x", "GIVEITEM|name=Thrall;item=19019;count=0;reason=x",
        "GIVEITEM|name=Thrall;item=19019;count=+1;reason=x", "GIVEITEM|name=Thrall;item=19019;count=-1;reason=x",
        "GIVEITEM|name=Thrall;item=19019;count=1.5;reason=x", "GIVEITEM|name=Thrall;item=19019;count=4294967296;reason=x",
        "GIVEITEM|name=Thrall;item=19019;count=1;reason=%20", "GIVEITEM|name=Thrall;item=19019;count=1;reason=a%0Ab",
        "GIVEITEM|name=Thrall;item=19019;count=1;reason=x;minutes=5" };

    for (std::string const& request : requests)
    {
        INFO(request);
        FakeSession session = Granter();
        Channel channel(session);

        channel.Receive("v1|9|1/1|" + request, Start);

        CHECK(session.Submitted.empty());
        CHECK(session.Sent == std::vector<std::string>{ "v1|9|1/1|ERR|code=invalid" });
        REQUIRE(session.Events.size() == 1);
        CHECK(ActionEvent(session, 0).Action == "give_item");
        CHECK(ActionEvent(session, 0).Result == "invalid");
        CHECK(ActionEvent(session, 0).ParametersJson == "{}");
    }
}

TEST_CASE("Security: without an audit stream GIVEITEM is answered with unavailable and not run", "[admin][addon][security]")
{
    FakeSession session = Granter();
    session.Audit = false;
    Channel channel(session);

    channel.Receive("v1|1|1/1|GIVEITEM|name=Thrall;item=19019;count=1;reason=x", Start);

    CHECK(session.Submitted.empty());
    CHECK(session.Events.empty());
    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|ERR|code=unavailable" });
}

TEST_CASE("GIVEITEM runs the Admin API GiveItem as the operator's game account with the character, item, count and trimmed reason", "[admin][addon]")
{
    FakeSession session = Granter();
    Channel channel(session);

    channel.Receive("v1|1|1/1|GIVEITEM|name=Thrall;item=4294967295;count=4294967295;reason=%20Ersatz f\xC3\xBCr Bug%3B Ticket #12 ", Start);

    CHECK(session.Sent.empty());
    REQUIRE(session.Submitted.size() == 1);
    AdminRequest const& request = session.Submitted[0];
    CHECK(request.Context.OperatorAccountId == 5);
    CHECK(Trinity::Admin::IsValidRequestId(request.Context.RequestId));
    CHECK(request.Op == Trinity::Admin::Operation::GiveItem);
    CHECK(request.GiveItem.CharacterGuid == 42);
    CHECK(request.GiveItem.ItemId == 4294967295);
    CHECK(request.GiveItem.Count == 4294967295);
    CHECK(request.GiveItem.Reason == "Ersatz f\xC3\xBCr Bug; Ticket #12");
}

TEST_CASE("GIVEITEM is answered with the name, item, count and the counts in the bags and by mail, and audited like the panel's item grant", "[admin][addon]")
{
    using namespace Trinity::Admin;
    FakeSession session = Granter();
    Channel channel(session);

    channel.Receive("v1|43|1/1|GIVEITEM|name=Thrall;item=19019;count=2;reason=Ersatz", Start);
    channel.Receive("v1|44|1/1|GIVEITEM|name=Thrall;item=2589;count=40;reason=Ersatz", Start);
    channel.Receive("v1|45|1/1|GIVEITEM|name=Thrall;item=2589;count=3;reason=Ersatz", Start);
    session.Answer(0, GiveItemResponse{ .Delivery = ItemDelivery::BagsAndMail, .Online = true, .CountInBags = 1, .CountMailed = 1,
        .MailIds = { 77 } });
    session.Answer(1, GiveItemResponse{ .Delivery = ItemDelivery::Mail, .Online = false, .CountInBags = 0, .CountMailed = 40,
        .MailIds = { 78, 18446744073709551615ull } });
    session.Answer(2, GiveItemResponse{ .Delivery = ItemDelivery::Bags, .Online = true, .CountInBags = 3, .CountMailed = 0 });
    channel.Update(Start);

    CHECK(session.Sent == std::vector<std::string>{ "v1|43|1/1|OK|name=Thrall;item=19019;count=2;bags=1;mailed=1",
        "v1|44|1/1|OK|name=Thrall;item=2589;count=40;bags=0;mailed=40", "v1|45|1/1|OK|name=Thrall;item=2589;count=3;bags=3;mailed=0" });
    REQUIRE(session.Events.size() == 3);
    AddonActionEvent const& given = ActionEvent(session, 0);
    CHECK(given.BattlenetAccountId == 3);
    CHECK(given.GameAccountId == 5);
    CHECK(given.CharacterGuid == 9);
    CHECK(given.Action == "give_item");
    CHECK(given.TargetGuid == 42);
    CHECK(given.TargetName == "Thrall");
    CHECK(given.Reason == "Ersatz");
    CHECK(given.Result == "success");
    CHECK(given.MessageId == 43);
    CHECK(given.ParametersJson == R"({"itemId":19019,"count":2,"delivery":"bagsAndMail","countInBags":1,"countMailed":1,"mailIds":[77]})");
    CHECK(ActionEvent(session, 1).ParametersJson
        == R"({"itemId":2589,"count":40,"delivery":"mail","countInBags":0,"countMailed":40,"mailIds":[78,18446744073709551615]})");
    CHECK(ActionEvent(session, 2).ParametersJson == R"({"itemId":2589,"count":3,"delivery":"bags","countInBags":3,"countMailed":0,"mailIds":[]})");
}

TEST_CASE("GIVEITEM whose items were given but not saved is answered with saved=0 and audited as a success with saveFailed", "[admin][addon]")
{
    using namespace Trinity::Admin;
    FakeSession session = Granter();
    Channel channel(session);

    channel.Receive("v1|7|1/1|GIVEITEM|name=Thrall;item=19019;count=2;reason=Ersatz", Start);
    session.Answer(0, GiveItemResponse{ .Delivery = ItemDelivery::Bags, .Online = true, .CountInBags = 2, .SaveFailed = true });
    channel.Update(Start);

    CHECK(session.Sent == std::vector<std::string>{ "v1|7|1/1|OK|name=Thrall;item=19019;count=2;bags=2;mailed=0;saved=0" });
    REQUIRE(session.Events.size() == 1);
    CHECK(ActionEvent(session, 0).Result == "success");
    CHECK(ActionEvent(session, 0).ParametersJson
        == R"({"itemId":19019,"count":2,"delivery":"bags","countInBags":2,"countMailed":0,"mailIds":[],"saveFailed":true})");
}

TEST_CASE("Security: ITEMSEARCH answers are not stored, so a retried GIVEITEM after 16 searches gets its stored answer and is not run twice", "[admin][addon][security]")
{
    using namespace Trinity::Admin;
    FakeSession session = Granter();
    Channel channel(session);

    channel.Receive("v1|1|1/1|GIVEITEM|name=Thrall;item=19019;count=1;reason=Ersatz", Start);
    session.Answer(0, GiveItemResponse{ .Delivery = ItemDelivery::Bags, .Online = true, .CountInBags = 1, .CountMailed = 0 });
    channel.Update(Start);
    REQUIRE(session.Sent == std::vector<std::string>{ "v1|1|1/1|OK|name=Thrall;item=19019;count=1;bags=1;mailed=0" });

    for (uint16 id = 2; id < 2 + RememberedAnswers; ++id)
        channel.Receive("v1|" + std::to_string(id) + "|1/1|ITEMSEARCH|q=Donnerzorn", Start + std::chrono::seconds(id));
    CHECK(session.Searches.size() == RememberedAnswers);

    session.Sent.clear();
    channel.Receive("v1|1|1/1|GIVEITEM|name=Thrall;item=19019;count=1;reason=Ersatz", Start + std::chrono::seconds(25));

    CHECK(session.Submitted.size() == 1);
    CHECK(session.Events.size() == 1);
    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|OK|name=Thrall;item=19019;count=1;bags=1;mailed=0" });
}

TEST_CASE("A repeated ITEMSEARCH is searched again", "[admin][addon]")
{
    FakeSession session = Granter();
    Channel channel(session);

    channel.Receive("v1|1|1/1|ITEMSEARCH|q=Donnerzorn", Start);
    session.Items = { { .Entry = 19019, .Quality = 5, .Name = "Donnerzorn" } };
    channel.Receive("v1|1|1/1|ITEMSEARCH|q=Donnerzorn", Start + std::chrono::seconds(1));

    CHECK(session.Searches.size() == 2);
    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|OK|count=0", "v1|1|1/1|OK|count=1;i1=19019,5,Donnerzorn" });
}

TEST_CASE("Security: ITEMSEARCH allows bursts of 8 and 2 searches per second, answers more with rate_limited and searches nothing for them", "[admin][addon][security]")
{
    FakeSession session = Granter();
    Channel channel(session);

    for (uint16 id = 1; id <= 10; ++id)
        channel.Receive("v1|" + std::to_string(id) + "|1/1|ITEMSEARCH|q=Donnerzorn", Start);
    CHECK(session.Searches.size() == SearchBurst);
    REQUIRE(session.Sent.size() == 10);
    CHECK(session.Sent[7] == "v1|8|1/1|OK|count=0");
    CHECK(session.Sent[8] == "v1|9|1/1|ERR|code=rate_limited");
    CHECK(session.Sent[9] == "v1|10|1/1|ERR|code=rate_limited");

    channel.Receive("v1|11|1/1|ITEMSEARCH|q=Donnerzorn", Start + std::chrono::milliseconds(499));
    CHECK(session.Sent.back() == "v1|11|1/1|ERR|code=rate_limited");
    channel.Receive("v1|12|1/1|ITEMSEARCH|q=Donnerzorn", Start + std::chrono::milliseconds(500));
    CHECK(session.Sent.back() == "v1|12|1/1|OK|count=0");
    CHECK(session.Searches.size() == SearchBurst + 1);
}

TEST_CASE("Security: ITEMSEARCH requests refused with permission_denied or invalid take no search token", "[admin][addon][security]")
{
    FakeSession session = Granter();
    Channel channel(session);

    for (uint16 id = 1; id <= 20; ++id)
        channel.Receive("v1|" + std::to_string(id) + "|1/1|ITEMSEARCH|q=ab", Start);
    channel.Receive("v1|21|1/1|ITEMSEARCH|q=Donnerzorn", Start);

    CHECK(session.Searches.size() == 1);
    CHECK(session.Sent.back() == "v1|21|1/1|OK|count=0");
}

TEST_CASE("Security: an item search keeps only the 21 lowest entries however many items match", "[admin][addon][security]")
{
    std::vector<ItemHit> hits;
    for (uint32 entry = 100000; entry > 0; --entry)
        KeepLowestHit(hits, { .Entry = entry, .Quality = 1, .Name = "Item" });
    for (uint32 entry = 200000; entry > 100000; --entry)
        KeepLowestHit(hits, { .Entry = entry, .Quality = 1, .Name = "Item" });

    REQUIRE(hits.size() == MaxSearchHits + 1);
    std::vector<uint32> entries;
    for (ItemHit const& hit : hits)
        entries.push_back(hit.Entry);
    std::ranges::sort(entries);
    for (uint32 i = 0; i < entries.size(); ++i)
        CHECK(entries[i] == i + 1);

    Message message = ItemSearchMessage(1, hits);
    CHECK(FindField(message.Payload, "count") == "20");
    CHECK(FindField(message.Payload, "more") == "1");
    CHECK(FindField(message.Payload, "i20") == "20,1,Item");
}

TEST_CASE("A refused GIVEITEM is answered with not_found, item_not_found, invalid, failed or unavailable and audited with the item and count", "[admin][addon]")
{
    using namespace Trinity::Admin;
    FakeSession session = Granter();
    Channel channel(session);

    channel.Receive("v1|1|1/1|GIVEITEM|name=Nobody;item=19019;count=2;reason=x", Start);
    channel.Receive("v1|2|1/1|GIVEITEM|name=Thrall;item=999999;count=2;reason=x", Start);
    channel.Receive("v1|3|1/1|GIVEITEM|name=Thrall;item=2589;count=4294967295;reason=x", Start);
    channel.Receive("v1|4|1/1|GIVEITEM|name=Thrall;item=19019;count=2;reason=x", Start);
    channel.Receive("v1|5|1/1|GIVEITEM|name=Thrall;item=19019;count=3;reason=x", Start);
    channel.Receive("v1|6|1/1|GIVEITEM|name=Thrall;item=19019;count=4;reason=x", Start);
    REQUIRE(session.Submitted.size() == 5);
    session.Answer(0, Rejection{ .Code = RejectionCode::NotFound, .Detail = RejectionDetail::ItemNotFound });
    session.Answer(1, Rejection{ .Code = RejectionCode::InvalidRequest });
    session.Answer(2, Rejection{ .Code = RejectionCode::Internal });
    session.Answer(3, Rejection{ .Code = RejectionCode::Unavailable });
    session.Answer(4, Rejection{ .Code = RejectionCode::NotFound, .Detail = RejectionDetail::CharacterNotFound });
    channel.Update(Start);

    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|ERR|code=not_found", "v1|2|1/1|ERR|code=item_not_found",
        "v1|3|1/1|ERR|code=invalid", "v1|4|1/1|ERR|code=failed", "v1|5|1/1|ERR|code=unavailable", "v1|6|1/1|ERR|code=not_found" });
    REQUIRE(session.Events.size() == 6);
    CHECK(ActionEvent(session, 0).Result == "not_found");
    CHECK(ActionEvent(session, 0).TargetName == "Nobody");
    CHECK(ActionEvent(session, 0).TargetGuid == 0);
    CHECK(ActionEvent(session, 0).ParametersJson == R"({"itemId":19019,"count":2})");
    CHECK(ActionEvent(session, 1).Action == "give_item");
    CHECK(ActionEvent(session, 1).Result == "item_not_found");
    CHECK(ActionEvent(session, 1).TargetGuid == 42);
    CHECK(ActionEvent(session, 1).ParametersJson == R"({"itemId":999999,"count":2})");
    CHECK(ActionEvent(session, 2).Result == "invalid");
    CHECK(ActionEvent(session, 2).ParametersJson == R"({"itemId":2589,"count":4294967295})");
    CHECK(ActionEvent(session, 3).Result == "failed");
    CHECK(ActionEvent(session, 4).Result == "unavailable");
    CHECK(ActionEvent(session, 5).Result == "not_found");
    CHECK(ActionEvent(session, 5).ParametersJson == R"({"itemId":19019,"count":4})");
}

TEST_CASE("NPCSEARCH without ADMIN_WORLD_SPAWN is answered with permission_denied and perm 1110, searches nothing and is not audited", "[admin][addon][security]")
{
    FakeSession session = Granter();
    Channel channel(session);

    channel.Receive("v1|1|1/1|NPCSEARCH|q=Hogger", Start);

    CHECK(session.CreatureSearches.empty());
    CHECK(session.Events.empty());
    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|ERR|code=permission_denied;perm=1110" });
}

TEST_CASE("Security: NPCSEARCH with a missing, extra, empty, too short, too long or out-of-range query or a control byte is answered with invalid and searches nothing", "[admin][addon][security]")
{
    std::vector<std::string> const requests = { "NPCSEARCH|", "NPCSEARCH|q=", "NPCSEARCH|q=ab", "NPCSEARCH|q=0", "NPCSEARCH|q=4294967296",
        "NPCSEARCH|q=" + std::string(65, 'a'), "NPCSEARCH|q=abc%0Adef", "NPCSEARCH|q=abc;name=x", "NPCSEARCH|query=abc" };

    for (std::string const& request : requests)
    {
        INFO(request);
        FakeSession session = Spawner();
        Channel channel(session);

        channel.Receive("v1|9|1/1|" + request, Start);

        CHECK(session.CreatureSearches.empty());
        CHECK(session.Sent == std::vector<std::string>{ "v1|9|1/1|ERR|code=invalid" });
    }
}

TEST_CASE("NPCSEARCH looks up digits as a creature entry and other text as part of a name", "[admin][addon]")
{
    FakeSession session = Spawner();
    session.Creatures = { { .Entry = 448, .MinLevel = 11, .MaxLevel = 11, .Name = "Hogger" },
        { .Entry = 4480, .MinLevel = 30, .MaxLevel = 30, .Name = "Kodo 448" },
        { .Entry = 11502, .MinLevel = 63, .MaxLevel = 63, .Name = "Ragnaros" },
        { .Entry = 46254, .MinLevel = 24, .MaxLevel = 24, .Name = "Hogger, der Ausbrecher" } };
    Channel channel(session);

    channel.Receive("v1|1|1/1|NPCSEARCH|q=448", Start);
    channel.Receive("v1|2|1/1|NPCSEARCH|q=%20hOGGER%20", Start);

    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|OK|count=1;c1=448,11,11,Hogger",
        "v1|2|1/1|OK|count=2;c1=448,11,11,Hogger;c2=46254,24,24,Hogger, der Ausbrecher" });
}

TEST_CASE("NPCSEARCH answers the hits by entry ascending as entry, levels and name, at most 20 with more=1 beyond that, and needs no audit stream", "[admin][addon]")
{
    FakeSession session = Spawner();
    session.Audit = false;
    Channel channel(session);

    session.Creatures = { { .Entry = 46254, .MinLevel = 24, .MaxLevel = 24, .Name = "Hogger, der Ausbrecher" },
        { .Entry = 448, .MinLevel = 11, .MaxLevel = 11, .Name = "Hogger" } };
    channel.Receive("v1|51|1/1|NPCSEARCH|q=Hogger", Start);

    session.Creatures.clear();
    for (uint32 entry = 30; entry > 9; --entry)
        session.Creatures.push_back({ .Entry = entry, .MinLevel = 1, .MaxLevel = 2, .Name = "Nnn" });
    channel.Receive("v1|52|1/1|NPCSEARCH|q=NNN", Start);

    CHECK(session.Events.empty());
    REQUIRE(session.Sent.size() == 3);
    CHECK(session.Sent[0] == "v1|51|1/1|OK|count=2;c1=448,11,11,Hogger;c2=46254,24,24,Hogger, der Ausbrecher");

    Reassembler reassembler;
    Optional<Message> more;
    for (std::string const& frame : { session.Sent[1], session.Sent[2] })
    {
        Reassembler::Result result = reassembler.Add(frame, Start);
        if (Message const* message = std::get_if<Message>(&result))
            more = *message;
    }
    REQUIRE(more.has_value());
    REQUIRE(more->Payload.size() == 22);
    CHECK(more->Payload[0] == Trinity::Admin::Addon::Field{ "count", "20" });
    CHECK(more->Payload[1] == Trinity::Admin::Addon::Field{ "more", "1" });
    CHECK(more->Payload[2] == Trinity::Admin::Addon::Field{ "c1", "10,1,2,Nnn" });
    CHECK(more->Payload[21] == Trinity::Admin::Addon::Field{ "c20", "29,1,2,Nnn" });
}

TEST_CASE("Security: a creature search keeps only the 21 lowest entries however many creatures match", "[admin][addon][security]")
{
    std::vector<CreatureHit> hits;
    for (uint32 entry = 1000; entry > 0; --entry)
        KeepLowestHit(hits, { .Entry = entry, .Name = "N" });

    REQUIRE(hits.size() == MaxSearchHits + 1);
    CHECK(std::ranges::max(hits, {}, &CreatureHit::Entry).Entry == 21);
}

TEST_CASE("Security: ITEMSEARCH and NPCSEARCH share one search bucket of 8 and NPCSEARCH answers are not stored", "[admin][addon][security]")
{
    FakeSession session = Spawner();
    session.Granted.insert(rbac::RBAC_PERM_ADMIN_ITEM_GRANT);
    Channel channel(session);

    for (uint16 id = 1; id <= 4; ++id)
        channel.Receive("v1|" + std::to_string(id) + "|1/1|ITEMSEARCH|q=Donnerzorn", Start);
    for (uint16 id = 5; id <= 9; ++id)
        channel.Receive("v1|5|1/1|NPCSEARCH|q=Hogger", Start);

    CHECK(session.Searches.size() == 4);
    CHECK(session.CreatureSearches.size() == 4);
    REQUIRE(session.Sent.size() == 9);
    CHECK(session.Sent[7] == "v1|5|1/1|OK|count=0");
    CHECK(session.Sent[8] == "v1|5|1/1|ERR|code=rate_limited");
}

TEST_CASE("NEARBY needs ADMIN_WORLD_SPAWN and a radius of 1 to 250 yards as its only field", "[admin][addon]")
{
    FakeSession denied = Gm();
    Channel deniedChannel(denied);
    deniedChannel.Receive("v1|1|1/1|NEARBY|radius=30", Start);
    REQUIRE(denied.Sent.size() == 1);
    CHECK(denied.Sent[0] == "v1|1|1/1|ERR|code=permission_denied;perm=1110");

    FakeSession session = Spawner();
    Channel channel(session);
    for (std::string_view payload : { "radius=0", "radius=251", "radius=-5", "radius=2.5", "radius=", "radius=30;entry=448", "" })
        channel.Receive("v1|2|1/1|NEARBY|" + std::string(payload), Start);

    CHECK(session.Submitted.empty());
    REQUIRE(session.Sent.size() == 7);
    for (std::string const& sent : session.Sent)
        CHECK(sent == "v1|2|1/1|ERR|code=invalid");
}

TEST_CASE("NEARBY lists the creature spawns around the sender nearest first as spawnid, guid, entry, distance, state and name", "[admin][addon]")
{
    using namespace Trinity::Admin;

    FakeSession session = Spawner();
    session.Audit = false;
    session.Here = Location{ .MapId = 1, .InstanceId = 7, .X = 100.0f, .Y = 200.0f, .Z = 30.0f, .Orientation = 2.0f };
    Channel channel(session);

    channel.Receive("v1|55|1/1|NEARBY|radius=30", Start);
    REQUIRE(session.Submitted.size() == 1);
    ListSpawnsNearRequest const& list = session.Submitted[0].ListSpawnsNear;
    CHECK(session.Submitted[0].Op == Operation::ListSpawnsNear);
    CHECK(session.Submitted[0].Context.OperatorAccountId == 5);
    CHECK(list.MapId == 1);
    CHECK(list.InstanceId == 7);
    CHECK(list.PositionX == 100.0f);
    CHECK(list.PositionY == 200.0f);
    CHECK(list.PositionZ == 30.0f);
    CHECK(list.Radius == 30.0f);
    CHECK(list.Kind == SpawnKind::Creature);
    CHECK(list.Limit == 20);
    CHECK(list.Entry == 0);

    session.Answer(0, ListSpawnsNearResponse{ .Spawns = {
        { .Kind = SpawnKind::Creature, .Entry = 448, .Name = "Hogger", .Persistent = true, .SpawnId = 3110567,
            .Guid = "Creature-0-1-0-12-448-0000000017", .InWorld = true, .Distance = 4.2f, .State = LiveState::Alive },
        { .Kind = SpawnKind::Creature, .Entry = 448, .Name = "Hogger", .Guid = "Creature-0-1-0-12-448-0000000042", .InWorld = true,
            .Distance = 11.0f, .State = LiveState::Alive },
        { .Kind = SpawnKind::Creature, .Entry = 46254, .Name = "Hogger, der Ausbrecher", .Persistent = true, .SpawnId = 80211,
            .Distance = 27.94f, .State = LiveState::GridNotLoaded } }, .TotalFound = 3 });
    channel.Update(Start);

    CHECK(session.Events.empty());
    REQUIRE(session.Sent.size() == 1);
    CHECK(session.Sent[0] == "v1|55|1/1|OK|count=3;s1=3110567,Creature-0-1-0-12-448-0000000017,448,4.2,alive,Hogger;"
        "s2=0,Creature-0-1-0-12-448-0000000042,448,11.0,alive,Hogger;s3=80211,,46254,27.9,grid_not_loaded,Hogger, der Ausbrecher");
}

TEST_CASE("NEARBY names every live state", "[admin][addon]")
{
    using namespace Trinity::Admin;

    FakeSession session = Spawner();
    Channel channel(session);
    channel.Receive("v1|3|1/1|NEARBY|radius=250", Start);
    REQUIRE(session.Submitted.size() == 1);

    session.Answer(0, ListSpawnsNearResponse{ .Spawns = {
        { .Entry = 1, .Name = "A", .Persistent = true, .SpawnId = 1, .Distance = 1.0f, .State = LiveState::Dead },
        { .Entry = 2, .Name = "B", .Persistent = true, .SpawnId = 2, .Distance = 2.0f, .State = LiveState::Respawning },
        { .Entry = 3, .Name = "C", .Persistent = true, .SpawnId = 3, .Distance = 3.0f, .State = LiveState::NotSpawned },
        { .Entry = 4, .Name = "D", .Persistent = true, .SpawnId = 4, .Distance = 4.0f, .State = LiveState::Unspecified } },
        .TotalFound = 4 });
    channel.Update(Start);

    REQUIRE(session.Sent.size() == 1);
    CHECK(session.Sent[0] == "v1|3|1/1|OK|count=4;s1=1,,1,1.0,dead,A;s2=2,,2,2.0,respawning,B;s3=3,,3,3.0,not_spawned,C;"
        "s4=4,,4,4.0,not_spawned,D");
}

TEST_CASE("NEARBY sends more=1 when ListSpawnsNear cut the list at 20 spawns, not when exactly 20 are in the radius", "[admin][addon]")
{
    using namespace Trinity::Admin;

    auto answer = [](uint32 totalFound)
    {
        FakeSession session = Spawner();
        Channel channel(session);
        channel.Receive("v1|3|1/1|NEARBY|radius=250", Start);
        REQUIRE(session.Submitted.size() == 1);

        ListSpawnsNearResponse list{ .TotalFound = totalFound, .Truncated = totalFound > session.Submitted[0].ListSpawnsNear.Limit };
        for (uint32 i = 1; i <= session.Submitted[0].ListSpawnsNear.Limit; ++i)
            list.Spawns.push_back({ .Entry = i, .Name = "N", .Persistent = true, .SpawnId = i, .Distance = float(i), .State = LiveState::Alive });
        session.Answer(0, std::move(list));
        channel.Update(Start);

        Reassembler reassembler;
        Optional<Message> answered;
        for (std::string const& frame : session.Sent)
        {
            Reassembler::Result result = reassembler.Add(frame, Start);
            if (Message const* message = std::get_if<Message>(&result))
                answered = *message;
        }
        REQUIRE(answered.has_value());
        return answered->Payload;
    };

    Fields const cut = answer(57);
    REQUIRE(cut.size() == 22);
    CHECK(cut[0] == Trinity::Admin::Addon::Field{ "count", "20" });
    CHECK(cut[1] == Trinity::Admin::Addon::Field{ "more", "1" });
    CHECK(cut[21] == Trinity::Admin::Addon::Field{ "s20", "20,,20,20.0,alive,N" });

    Fields const all = answer(20);
    REQUIRE(all.size() == 21);
    CHECK(all[0] == Trinity::Admin::Addon::Field{ "count", "20" });
    CHECK(all[1] == Trinity::Admin::Addon::Field{ "s1", "1,,1,1.0,alive,N" });
}

TEST_CASE("NEARBY fails when the sender is not in the world and is not run", "[admin][addon]")
{
    FakeSession session = Spawner();
    session.Here.reset();
    Channel channel(session);

    channel.Receive("v1|4|1/1|NEARBY|radius=30", Start);

    CHECK(session.Submitted.empty());
    REQUIRE(session.Sent.size() == 1);
    CHECK(session.Sent[0] == "v1|4|1/1|ERR|code=failed");
}

TEST_CASE("Security: NEARBY shares the search bucket with ITEMSEARCH and NPCSEARCH and its answers are not stored", "[admin][addon][security]")
{
    using namespace Trinity::Admin;

    FakeSession session = Spawner();
    Channel channel(session);

    channel.Receive("v1|1|1/1|NEARBY|radius=30", Start);
    session.Answer(0, ListSpawnsNearResponse{});
    channel.Update(Start);
    channel.Receive("v1|1|1/1|NEARBY|radius=30", Start);
    CHECK(session.Submitted.size() == 2);

    for (uint16 id = 2; id <= 7; ++id)
        channel.Receive("v1|" + std::to_string(id) + "|1/1|NPCSEARCH|q=Hogger", Start);
    channel.Receive("v1|8|1/1|NEARBY|radius=30", Start);

    CHECK(session.Submitted.size() == 2);
    REQUIRE(session.Sent.size() == 8);
    CHECK(session.Sent[0] == "v1|1|1/1|OK|count=0");
    CHECK(session.Sent[7] == "v1|8|1/1|ERR|code=rate_limited");
}

TEST_CASE("A NEARBY still running when the session ends is dropped, not audited later", "[admin][addon]")
{
    FakeSession session = Spawner();
    {
        Channel channel(session);
        channel.Receive("v1|1|1/1|NEARBY|radius=30", Start);
        REQUIRE(session.Submitted.size() == 1);
    }

    CHECK(session.Detached.empty());
}

TEST_CASE("SPAWN needs ADMIN_WORLD_SPAWN and audits the refusal without parameters", "[admin][addon][audit]")
{
    FakeSession session = Gm();
    Channel channel(session);

    channel.Receive("v1|52|1/1|SPAWN|entry=448;persistent=0;reason= Event ", Start);

    CHECK(session.Submitted.empty());
    REQUIRE(session.Sent.size() == 1);
    CHECK(session.Sent[0] == "v1|52|1/1|ERR|code=permission_denied;perm=1110");
    Trinity::Admin::AddonActionEvent const& event = ActionEvent(session, 0);
    CHECK(event.Action == "spawn");
    CHECK(event.TargetGuid == 0);
    CHECK(event.TargetName.empty());
    CHECK(event.ParametersJson == "{}");
    CHECK(event.Reason == "Event");
    CHECK(event.Result == "permission_denied");
    CHECK(event.MessageId == 52);
    CHECK(event.GameAccountId == 5);
    CHECK(event.CharacterGuid == 9);
}

TEST_CASE("SPAWN is not run without an audit stream", "[admin][addon][audit]")
{
    FakeSession session = Spawner();
    session.Audit = false;
    Channel channel(session);

    channel.Receive("v1|52|1/1|SPAWN|entry=448;persistent=0;reason=Event", Start);

    CHECK(session.Submitted.empty());
    CHECK(session.Events.empty());
    REQUIRE(session.Sent.size() == 1);
    CHECK(session.Sent[0] == "v1|52|1/1|ERR|code=unavailable");
}

TEST_CASE("SPAWN takes exactly entry, persistent, reason and either no position, front and right, or map, x and y", "[admin][addon][audit]")
{
    FakeSession session = Persister();
    Channel channel(session);

    std::string_view const invalid[] = {
        "entry=448;persistent=0",
        "entry=448;persistent=0;reason=   ",
        "entry=0;persistent=0;reason=Event",
        "entry=4x8;persistent=0;reason=Event",
        "entry=448;persistent=2;reason=Event",
        "entry=448;reason=Event",
        "entry=448;persistent=0;reason=Event;front=5",
        "entry=448;persistent=0;reason=Event;front=0;right=0",
        "entry=448;persistent=0;reason=Event;front=0.0;right=-0",
        "entry=448;persistent=0;reason=Event;front=101;right=0",
        "entry=448;persistent=0;reason=Event;front=5;right=-100.5",
        "entry=448;persistent=0;reason=Event;front=.5;right=0",
        "entry=448;persistent=0;reason=Event;front=5.;right=0",
        "entry=448;persistent=0;reason=Event;front=+5;right=0",
        "entry=448;persistent=0;reason=Event;front=1e1;right=0",
        "entry=448;persistent=0;reason=Event;map=0;x=1",
        "entry=448;persistent=0;reason=Event;map=-1;x=1;y=2",
        "entry=448;persistent=0;reason=Event;map=0;x=1;y=2;front=5",
        "entry=448;persistent=0;reason=Event;map=0;x=1,5;y=2",
        "entry=448;persistent=0;reason=Event;map=0;x=1;y=",
        "entry=448;persistent=0;reason=Event;front=5;right=2;x=1",
        "entry=448;persistent=0;reason=Event;guid=Creature-0-1-0-12-448-0000000042",
    };
    for (std::string_view payload : invalid)
        channel.Receive("v1|52|1/1|SPAWN|" + std::string(payload), Start);

    CHECK(session.Submitted.empty());
    REQUIRE(session.Sent.size() == std::size(invalid));
    REQUIRE(session.Events.size() == std::size(invalid));
    for (std::size_t i = 0; i < std::size(invalid); ++i)
    {
        INFO(invalid[i]);
        CHECK(session.Sent[i] == "v1|52|1/1|ERR|code=invalid");
        CHECK(ActionEvent(session, i).Action == "spawn");
        CHECK(ActionEvent(session, i).ParametersJson == "{}");
        CHECK(ActionEvent(session, i).Result == "invalid");
    }
}

TEST_CASE("SPAWN places the creature at the sender, that many yards in front of and to the right of the sender, or at a world map click", "[admin][addon]")
{
    FakeSession session = Spawner();
    session.Here = Location{ .MapId = 0, .InstanceId = 3, .X = -9460.0f, .Y = 62.5f, .Z = 56.5f, .Orientation = 0.0f, .PhaseId = 169 };
    session.Ground = 57.25f;
    Channel channel(session);

    channel.Receive("v1|52|1/1|SPAWN|entry=448;persistent=0;reason=Event%3B Ticket #12", Start);
    channel.Receive("v1|53|1/1|SPAWN|entry=448;persistent=0;reason=Event;front=5;right=-2.5", Start);
    channel.Receive("v1|54|1/1|SPAWN|entry=448;persistent=0;reason=Event;map=530;x=-9465.52;y=64", Start);
    channel.Receive("v1|55|1/1|SPAWN|entry=448;persistent=0;reason=Event;front=-100;right=0", Start);

    REQUIRE(session.Submitted.size() == 4);
    auto spot = [&](std::size_t i)
    {
        Trinity::Admin::SpawnRequest const& spawn = session.Submitted[i].Spawn;
        return Trinity::StringFormat("map {} instance {} at {} {} {} facing {} phase {}", spawn.MapId, spawn.InstanceId, spawn.PositionX, spawn.PositionY,
            spawn.PositionZ, spawn.Orientation, spawn.PhaseId);
    };
    CHECK(spot(0) == "map 0 instance 3 at -9460 62.5 56.5 facing 0 phase 169");
    CHECK(session.Submitted[0].Spawn.Reason == "Event; Ticket #12");
    CHECK(spot(1) == "map 0 instance 3 at -9455 65 57.25 facing 0 phase 169");
    CHECK(spot(2) == "map 530 instance 0 at -9465.52 64 57.25 facing 0 phase 0");
    CHECK(spot(3) == "map 0 instance 3 at -9560 62.5 57.25 facing 0 phase 169");
}

TEST_CASE("An offset spawn lies that many yards in front of and to the right of the sender", "[admin][addon]")
{
    Location const facingNorth{ .X = 100.0f, .Y = 200.0f, .Orientation = 0.0f };
    std::pair<float, float> const ahead = OffsetPoint(facingNorth, 5.0f, 2.0f);
    CHECK(ahead.first == Catch::Approx(105.0f));
    CHECK(ahead.second == Catch::Approx(198.0f));

    Location const facingWest{ .X = 100.0f, .Y = 200.0f, .Orientation = float(M_PI / 2) };
    std::pair<float, float> const left = OffsetPoint(facingWest, 5.0f, -2.0f);
    CHECK(left.first == Catch::Approx(98.0f));
    CHECK(left.second == Catch::Approx(205.0f));
}

TEST_CASE("An offset spawn finds ground above the sender's feet uphill and keeps the floor nearest to the feet indoors", "[admin][addon]")
{
    constexpr float None = -200000.0f;
    auto layers = [](std::vector<float> surfaces)
    {
        return [surfaces = std::move(surfaces)](float z, float searchDistance)
        {
            float found = None;
            for (float const surface : surfaces)
                if (surface <= z && surface >= z - searchDistance && surface > found)
                    found = surface;
            return found;
        };
    };

    Optional<float> const uphill = OffsetGround(50.0f, 20.0f, 0.0f, layers({ 53.0f }));
    REQUIRE(uphill);
    CHECK(*uphill == 53.0f);

    Optional<float> const steep = OffsetGround(50.0f, 0.0f, -100.0f, layers({ 145.0f }));
    REQUIRE(steep);
    CHECK(*steep == 145.0f);

    Optional<float> const overCave = OffsetGround(50.0f, 20.0f, 5.0f, layers({ 30.0f, 53.0f }));
    REQUIRE(overCave);
    CHECK(*overCave == 53.0f);

    Optional<float> const indoors = OffsetGround(50.0f, 10.0f, 0.0f, layers({ 50.0f, 55.0f, 58.0f }));
    REQUIRE(indoors);
    CHECK(*indoors == 50.0f);

    Optional<float> const downhill = OffsetGround(50.0f, -30.0f, 0.0f, layers({ 30.0f }));
    REQUIRE(downhill);
    CHECK(*downhill == 30.0f);

    CHECK_FALSE(OffsetGround(50.0f, 20.0f, 0.0f, layers({})));
    CHECK_FALSE(OffsetGround(50.0f, 10.0f, 0.0f, layers({ 80.0f })));
}

TEST_CASE("A world map click on the sender's map spawns in the sender's instance and phase, on another map in its base map without phase", "[admin][addon]")
{
    Location const here{ .MapId = 0, .InstanceId = 3, .X = -9460.0f, .Y = 62.5f, .Z = 56.8f, .Orientation = 1.5f, .PhaseId = 169 };

    Location const own = ClickedSpot(here, SpawnPlace{ .Position = SpawnPosition::Map, .MapId = 0, .X = -9400.0f, .Y = 40.0f }, 60.25f);
    CHECK(own.MapId == 0);
    CHECK(own.InstanceId == 3);
    CHECK(own.PhaseId == 169);
    CHECK(own.X == -9400.0f);
    CHECK(own.Y == 40.0f);
    CHECK(own.Z == 60.25f);
    CHECK(own.Orientation == 0.0f);

    Location const other = ClickedSpot(here, SpawnPlace{ .Position = SpawnPosition::Map, .MapId = 1, .X = 1600.0f, .Y = -4400.0f }, 10.5f);
    CHECK(other.MapId == 1);
    CHECK(other.InstanceId == 0);
    CHECK(other.PhaseId == 0);
    CHECK(other.X == 1600.0f);
    CHECK(other.Y == -4400.0f);
    CHECK(other.Z == 10.5f);
    CHECK(other.Orientation == 0.0f);
}

TEST_CASE("SPAWN persistent=1 needs ADMIN_WORLD_SPAWN_PERSISTENT and audits the known parameters", "[admin][addon][audit]")
{
    FakeSession session = Spawner();
    Channel channel(session);

    channel.Receive("v1|54|1/1|SPAWN|entry=448;persistent=1;reason=Neuer Spawn;map=0;x=-9465.5;y=64.25", Start);

    CHECK(session.Submitted.empty());
    REQUIRE(session.Sent.size() == 1);
    CHECK(session.Sent[0] == "v1|54|1/1|ERR|code=permission_denied;perm=1121");
    Trinity::Admin::AddonActionEvent const& event = ActionEvent(session, 0);
    CHECK(event.Action == "spawn");
    CHECK(event.ParametersJson == R"({"kind":"creature","entry":448,"persistent":true,"position":"map","mapId":0,"x":-9465.5,"y":64.25})");
    CHECK(event.Reason == "Neuer Spawn");
    CHECK(event.Result == "permission_denied");
}

TEST_CASE("SPAWN answers and audits a spot without ground or off the allowed maps", "[admin][addon][audit]")
{
    FakeSession session = Spawner();
    Channel channel(session);

    session.SpotRefused = ErrorCode::NoGround;
    channel.Receive("v1|53|1/1|SPAWN|entry=448;persistent=0;reason=Event;front=5;right=-2.5", Start);
    session.SpotRefused = ErrorCode::Invalid;
    channel.Receive("v1|54|1/1|SPAWN|entry=448;persistent=0;reason=Event;map=36;x=1;y=2", Start);

    CHECK(session.Submitted.empty());
    REQUIRE(session.Sent.size() == 2);
    CHECK(session.Sent[0] == "v1|53|1/1|ERR|code=no_ground");
    CHECK(session.Sent[1] == "v1|54|1/1|ERR|code=invalid");
    CHECK(ActionEvent(session, 0).ParametersJson
        == R"({"kind":"creature","entry":448,"persistent":false,"position":"offset","front":5.0,"right":-2.5})");
    CHECK(ActionEvent(session, 0).Result == "no_ground");
    CHECK(ActionEvent(session, 1).ParametersJson
        == R"({"kind":"creature","entry":448,"persistent":false,"position":"map","mapId":36,"x":1.0,"y":2.0})");
    CHECK(ActionEvent(session, 1).Result == "invalid");
}

TEST_CASE("SPAWN spawns a temporary creature at the spot via SpawnCreature and answers its guid", "[admin][addon][audit]")
{
    using namespace Trinity::Admin;

    FakeSession session = Spawner();
    session.Here = Location{ .MapId = 0, .InstanceId = 0, .X = -9460.0f, .Y = 62.5f, .Z = 56.8f, .Orientation = 0.0f, .PhaseId = 169 };
    Channel channel(session);

    channel.Receive("v1|53|1/1|SPAWN|entry=448;persistent=0;reason= Event ;front=5;right=-2.5", Start);

    REQUIRE(session.Submitted.size() == 1);
    AdminRequest const& admin = session.Submitted[0];
    CHECK(admin.Op == Operation::SpawnCreature);
    CHECK(admin.Context.OperatorAccountId == 5);
    CHECK(admin.Spawn.Entry == 448);
    CHECK(admin.Spawn.MapId == 0);
    CHECK(admin.Spawn.InstanceId == 0);
    CHECK(admin.Spawn.PositionX == -9455.0f);
    CHECK(admin.Spawn.PositionY == 65.0f);
    CHECK(admin.Spawn.PositionZ == 56.75f);
    CHECK(admin.Spawn.Orientation == 0.0f);
    CHECK(admin.Spawn.PhaseId == 169);
    CHECK_FALSE(admin.Spawn.Persistent);
    CHECK(admin.Spawn.Reason == "Event");
    CHECK(session.Sent.empty());

    session.Answer(0, SpawnResult{ .Op = Operation::SpawnCreature, .Spawn = { .Kind = SpawnKind::Creature, .Entry = 448, .Name = "Hogger",
        .Guid = "Creature-0-1-0-12-448-0000000042", .MapId = 0, .PositionX = -9455.1f, .PositionY = 61.25f, .PositionZ = 56.91f,
        .InWorld = true } });
    channel.Update(Start);

    REQUIRE(session.Sent.size() == 1);
    CHECK(session.Sent[0] == "v1|53|1/1|OK|entry=448;name=Hogger;guid=Creature-0-1-0-12-448-0000000042;map=0;x=-9455.10;y=61.25;z=56.91");
    AddonActionEvent const& event = ActionEvent(session, 0);
    CHECK(event.Action == "spawn");
    CHECK(event.TargetGuid == 0);
    CHECK(event.TargetName.empty());
    CHECK(event.ParametersJson == R"({"kind":"creature","entry":448,"persistent":false,"position":"offset","front":5.0,"right":-2.5,)"
        R"("mapId":0,"instanceId":0,"x":-9455.0,"y":65.0,"z":56.75,"orientation":0.0,"guid":"Creature-0-1-0-12-448-0000000042","inWorld":true})");
    CHECK(event.Reason == "Event");
    CHECK(event.Result == "success");
    CHECK(event.MessageId == 53);
}

TEST_CASE("SPAWN persistent=1 answers the spawn id of the new creature row", "[admin][addon][audit]")
{
    using namespace Trinity::Admin;

    FakeSession session = Persister();
    session.Ground = 57.0f;
    Channel channel(session);

    channel.Receive("v1|54|1/1|SPAWN|entry=448;persistent=1;reason=Neuer Spawn;map=0;x=-9465.5;y=64.25", Start);
    REQUIRE(session.Submitted.size() == 1);
    CHECK(session.Submitted[0].Spawn.Persistent);

    session.Answer(0, SpawnResult{ .Op = Operation::SpawnCreature, .Spawn = { .Kind = SpawnKind::Creature, .Entry = 448, .Name = "Hogger",
        .Persistent = true, .SpawnId = 3110567, .MapId = 0, .PositionX = -9465.52f, .PositionY = 64.37f, .PositionZ = 57.03f } });
    channel.Update(Start);

    REQUIRE(session.Sent.size() == 1);
    CHECK(session.Sent[0] == "v1|54|1/1|OK|entry=448;name=Hogger;spawnid=3110567;map=0;x=-9465.52;y=64.37;z=57.03");
    CHECK(ActionEvent(session, 0).ParametersJson == R"({"kind":"creature","entry":448,"persistent":true,"position":"map",)"
        R"("mapId":0,"instanceId":0,"x":-9465.5,"y":64.25,"z":57.0,"orientation":0.0,"spawnId":3110567,"inWorld":false})");
    CHECK(ActionEvent(session, 0).Result == "success");
}

TEST_CASE("SPAWN answers the Admin-API refusals with the spawner error codes and audits them", "[admin][addon][audit]")
{
    using namespace Trinity::Admin;

    auto refused = [](Rejection rejection)
    {
        FakeSession session = Persister();
        Channel channel(session);
        channel.Receive("v1|52|1/1|SPAWN|entry=448;persistent=0;reason=Event", Start);
        REQUIRE(session.Submitted.size() == 1);
        session.Answer(0, std::move(rejection));
        channel.Update(Start);
        REQUIRE(session.Sent.size() == 1);
        CHECK(ActionEvent(session, 0).ParametersJson == R"({"kind":"creature","entry":448,"persistent":false,"position":"self",)"
            R"("mapId":0,"instanceId":0,"x":-9460.0,"y":62.5,"z":56.79999923706055,"orientation":1.5})");
        CHECK(session.Sent[0] == "v1|52|1/1|ERR|code=" + ActionEvent(session, 0).Result
            + (ActionEvent(session, 0).Result == "permission_denied" ? ";perm=1121" : ""));
        return ActionEvent(session, 0).Result;
    };

    CHECK(refused({ .Code = RejectionCode::NotFound, .Detail = RejectionDetail::EntryNotFound }) == "creature_not_found");
    CHECK(refused({ .Code = RejectionCode::InvalidRequest, .Detail = RejectionDetail::EntryNotSpawnable }) == "invalid");
    CHECK(refused({ .Code = RejectionCode::InvalidRequest, .Detail = RejectionDetail::MapNotPersistent }) == "map_not_persistent");
    CHECK(refused({ .Code = RejectionCode::Conflict, .Detail = RejectionDetail::GridNotLoaded }) == "grid_not_loaded");
    CHECK(refused({ .Code = RejectionCode::InvalidRequest, .Detail = RejectionDetail::InvalidDestination }) == "no_ground");
    CHECK(refused({ .Code = RejectionCode::NotFound, .Detail = RejectionDetail::InstanceNotFound }) == "failed");
    CHECK(refused({ .Code = RejectionCode::InvalidRequest }) == "failed");
    CHECK(refused({ .Code = RejectionCode::Internal }) == "failed");
    CHECK(refused({ .Code = RejectionCode::Unavailable }) == "unavailable");
    CHECK(refused({ .Code = RejectionCode::PermissionDenied, .RequiredPermission = 1121 }) == "permission_denied");
}

TEST_CASE("Security: a SPAWN on the world map of another map shares the search bucket, one on the sender's map does not", "[admin][addon][security]")
{
    FakeSession session = Spawner();
    Channel channel(session);

    for (uint16 id = 1; id <= 6; ++id)
        channel.Receive("v1|" + std::to_string(id) + "|1/1|SPAWN|entry=448;persistent=0;reason=Test;map=1;x=1600.5;y=-4400.25", Start);
    channel.Receive("v1|7|1/1|NPCSEARCH|q=Hogger", Start);
    channel.Receive("v1|8|1/1|SPAWN|entry=448;persistent=0;reason=Test;map=1;x=1600.5;y=-4400.25", Start);
    channel.Receive("v1|9|1/1|SPAWN|entry=448;persistent=0;reason=Test;map=1;x=1600.5;y=-4400.25", Start);
    channel.Receive("v1|10|1/1|SPAWN|entry=448;persistent=0;reason=Test;map=0;x=-9460.5;y=62.25", Start);
    channel.Receive("v1|11|1/1|SPAWN|entry=448;persistent=0;reason=Test;front=5;right=0", Start);
    channel.Receive("v1|12|1/1|NPCSEARCH|q=Hogger", Start);

    REQUIRE(session.Submitted.size() == 9);
    CHECK(session.Submitted[7].Spawn.MapId == 0);
    REQUIRE(session.Sent.size() == 3);
    CHECK(session.Sent[0] == "v1|7|1/1|OK|count=0");
    CHECK(session.Sent[1] == "v1|9|1/1|ERR|code=rate_limited");
    CHECK(session.Sent[2] == "v1|12|1/1|ERR|code=rate_limited");
}

TEST_CASE("Security: a SPAWN refused as rate_limited runs when the addon retries the same frame", "[admin][addon][security]")
{
    FakeSession session = Spawner();
    Channel channel(session);

    for (uint16 id = 1; id <= 9; ++id)
        channel.Receive("v1|" + std::to_string(id) + "|1/1|SPAWN|entry=448;persistent=0;reason=Test;map=1;x=1600.5;y=-4400.25", Start);

    REQUIRE(session.Submitted.size() == 8);
    REQUIRE(session.Sent.size() == 1);
    CHECK(session.Sent[0] == "v1|9|1/1|ERR|code=rate_limited");

    channel.Receive("v1|9|1/1|SPAWN|entry=448;persistent=0;reason=Test;map=1;x=1600.5;y=-4400.25", Start + std::chrono::seconds(5));

    REQUIRE(session.Submitted.size() == 9);
    CHECK(session.Submitted[8].Spawn.MapId == 1);
    CHECK(session.Sent.size() == 1);
}

TEST_CASE("A SPAWN still running when the session ends is audited when it finishes", "[admin][addon][audit]")
{
    using namespace Trinity::Admin;

    FakeSession session = Spawner();
    {
        Channel channel(session);
        channel.Receive("v1|52|1/1|SPAWN|entry=448;persistent=0;reason=Event", Start);
        REQUIRE(session.Submitted.size() == 1);
    }

    REQUIRE(session.Detached.size() == 1);
    session.Answer(0, SpawnResult{ .Spawn = { .Entry = 448, .Name = "Hogger", .Guid = "Creature-0-1-0-12-448-0000000042", .InWorld = true } });
    AddonActionEvent event = session.Detached[0].Audit(session.Detached[0].Response.get());
    CHECK(event.Action == "spawn");
    CHECK(event.Result == "success");
    CHECK(event.ParametersJson.ends_with(R"("guid":"Creature-0-1-0-12-448-0000000042","inWorld":true})"));
}

TEST_CASE("MOVESPAWN and DELSPAWN need ADMIN_WORLD_SPAWN and an audit stream", "[admin][addon][audit]")
{
    FakeSession session = Gm();
    Channel channel(session);
    channel.Receive("v1|56|1/1|MOVESPAWN|guid=Creature-0-1-0-12-448-0000000042;reason=Steht im Weg", Start);
    channel.Receive("v1|57|1/1|DELSPAWN|spawnid=3110567;reason=Doppelt", Start);

    CHECK(session.Submitted.empty());
    REQUIRE(session.Sent.size() == 2);
    CHECK(session.Sent[0] == "v1|56|1/1|ERR|code=permission_denied;perm=1110");
    CHECK(session.Sent[1] == "v1|57|1/1|ERR|code=permission_denied;perm=1110");
    CHECK(ActionEvent(session, 0).Action == "move_spawn");
    CHECK(ActionEvent(session, 0).ParametersJson == "{}");
    CHECK(ActionEvent(session, 0).Reason == "Steht im Weg");
    CHECK(ActionEvent(session, 0).Result == "permission_denied");
    CHECK(ActionEvent(session, 1).Action == "delete_spawn");
    CHECK(ActionEvent(session, 1).Result == "permission_denied");

    FakeSession unaudited = Persister();
    unaudited.Audit = false;
    Channel unauditedChannel(unaudited);
    unauditedChannel.Receive("v1|56|1/1|MOVESPAWN|guid=Creature-0-1-0-12-448-0000000042;reason=Steht im Weg", Start);
    unauditedChannel.Receive("v1|57|1/1|DELSPAWN|spawnid=3110567;reason=Doppelt", Start);

    CHECK(unaudited.Submitted.empty());
    CHECK(unaudited.Events.empty());
    REQUIRE(unaudited.Sent.size() == 2);
    CHECK(unaudited.Sent[0] == "v1|56|1/1|ERR|code=unavailable");
    CHECK(unaudited.Sent[1] == "v1|57|1/1|ERR|code=unavailable");
}

TEST_CASE("MOVESPAWN and DELSPAWN take exactly a spawnid or a creature guid and a reason", "[admin][addon][audit]")
{
    FakeSession session = Persister();
    Channel channel(session);

    std::string_view const invalid[] = {
        "spawnid=3110567",
        "spawnid=3110567;reason= ",
        "spawnid=0;reason=Doppelt",
        "spawnid=-1;reason=Doppelt",
        "spawnid=31x;reason=Doppelt",
        "spawnid=123456789012345678901;reason=Doppelt",
        "guid=;reason=Doppelt",
        "guid=Hogger;reason=Doppelt",
        "guid=Player-1-0000002A;reason=Doppelt",
        "guid=GameObject-0-1-0-12-1617-0000000042;reason=Doppelt",
        "spawnid=3110567;guid=Creature-0-1-0-12-448-0000000042;reason=Doppelt",
        "spawnid=3110567;reason=Doppelt;radius=5",
    };
    for (std::string_view payload : invalid)
    {
        channel.Receive("v1|56|1/1|MOVESPAWN|" + std::string(payload), Start);
        channel.Receive("v1|57|1/1|DELSPAWN|" + std::string(payload), Start);
    }

    CHECK(session.Submitted.empty());
    REQUIRE(session.Sent.size() == 2 * std::size(invalid));
    for (std::size_t i = 0; i < std::size(invalid); ++i)
    {
        INFO(invalid[i]);
        CHECK(session.Sent[2 * i] == "v1|56|1/1|ERR|code=invalid");
        CHECK(session.Sent[2 * i + 1] == "v1|57|1/1|ERR|code=invalid");
        CHECK(ActionEvent(session, 2 * i).Action == "move_spawn");
        CHECK(ActionEvent(session, 2 * i).ParametersJson == "{}");
        CHECK(ActionEvent(session, 2 * i).Result == "invalid");
        CHECK(ActionEvent(session, 2 * i + 1).Action == "delete_spawn");
        CHECK(ActionEvent(session, 2 * i + 1).Result == "invalid");
    }
}

TEST_CASE("MOVESPAWN and DELSPAWN of a persistent spawn need ADMIN_WORLD_SPAWN_PERSISTENT", "[admin][addon][audit]")
{
    FakeSession session = Spawner();
    Channel channel(session);

    channel.Receive("v1|56|1/1|MOVESPAWN|spawnid=3110567;reason=Steht im Weg", Start);
    channel.Receive("v1|57|1/1|DELSPAWN|spawnid=3110567;reason=Doppelt", Start);

    CHECK(session.Submitted.empty());
    REQUIRE(session.Sent.size() == 2);
    CHECK(session.Sent[0] == "v1|56|1/1|ERR|code=permission_denied;perm=1121");
    CHECK(session.Sent[1] == "v1|57|1/1|ERR|code=permission_denied;perm=1121");
    CHECK(ActionEvent(session, 0).ParametersJson == R"({"kind":"creature","spawnId":3110567})");
    CHECK(ActionEvent(session, 0).Result == "permission_denied");
    CHECK(ActionEvent(session, 1).ParametersJson == R"({"kind":"creature","spawnId":3110567})");
    CHECK(ActionEvent(session, 1).Result == "permission_denied");
}

TEST_CASE("MOVESPAWN moves a temporary creature on the sender's map to the sender via MoveSpawn", "[admin][addon][audit]")
{
    using namespace Trinity::Admin;

    FakeSession session = Spawner();
    session.Here = Location{ .MapId = 0, .InstanceId = 3, .X = -9460.0f, .Y = 62.5f, .Z = 56.75f, .Orientation = 1.5f };
    Channel channel(session);

    channel.Receive("v1|56|1/1|MOVESPAWN|guid=Creature-0-1-0-12-448-0000000042;reason=Steht im Weg", Start);

    REQUIRE(session.Submitted.size() == 1);
    AdminRequest const& admin = session.Submitted[0];
    CHECK(admin.Op == Operation::MoveSpawn);
    CHECK(admin.MoveSpawn.Spawn.Kind == SpawnKind::Creature);
    CHECK(admin.MoveSpawn.Spawn.SpawnId == 0);
    CHECK(admin.MoveSpawn.Spawn.Guid.ToString() == "Creature-0-1-0-12-448-0000000042");
    CHECK(admin.MoveSpawn.Spawn.MapId == 0);
    CHECK(admin.MoveSpawn.Spawn.InstanceId == 3);
    CHECK(admin.MoveSpawn.PositionX == -9460.0f);
    CHECK(admin.MoveSpawn.PositionY == 62.5f);
    CHECK(admin.MoveSpawn.PositionZ == 56.75f);
    CHECK(admin.MoveSpawn.Orientation == 1.5f);
    CHECK(admin.MoveSpawn.Reason == "Steht im Weg");

    session.Answer(0, SpawnResult{ .Op = Operation::MoveSpawn, .Spawn = { .Kind = SpawnKind::Creature, .Entry = 448, .Name = "Hogger",
        .Guid = "Creature-0-1-0-12-448-0000000042", .MapId = 0, .InstanceId = 3, .PositionX = -9460.0f, .PositionY = 62.5f, .PositionZ = 56.8f,
        .InWorld = true } });
    channel.Update(Start);

    REQUIRE(session.Sent.size() == 1);
    CHECK(session.Sent[0] == "v1|56|1/1|OK|guid=Creature-0-1-0-12-448-0000000042;x=-9460.00;y=62.50;z=56.80");
    AddonActionEvent const& event = ActionEvent(session, 0);
    CHECK(event.Action == "move_spawn");
    CHECK(event.TargetGuid == 0);
    CHECK(event.TargetName.empty());
    CHECK(event.ParametersJson == R"({"kind":"creature","guid":"Creature-0-1-0-12-448-0000000042","mapId":0,"instanceId":3,)"
        R"("x":-9460.0,"y":62.5,"z":56.75,"orientation":1.5,"inWorld":true})");
    CHECK(event.Reason == "Steht im Weg");
    CHECK(event.Result == "success");
}

TEST_CASE("MOVESPAWN of a persistent spawn needs the sender on its map and answers spawn_not_found for an unknown one", "[admin][addon][audit]")
{
    using namespace Trinity::Admin;

    FakeSession session = Persister();
    Channel channel(session);

    channel.Receive("v1|1|1/1|MOVESPAWN|spawnid=80211;reason=Hier", Start);
    channel.Receive("v1|2|1/1|MOVESPAWN|spawnid=999;reason=Hier", Start);
    session.Here.reset();
    channel.Receive("v1|3|1/1|MOVESPAWN|spawnid=3110567;reason=Hier", Start);

    CHECK(session.Submitted.empty());
    REQUIRE(session.Sent.size() == 3);
    CHECK(session.Sent[0] == "v1|1|1/1|ERR|code=failed");
    CHECK(session.Sent[1] == "v1|2|1/1|ERR|code=spawn_not_found");
    CHECK(session.Sent[2] == "v1|3|1/1|ERR|code=failed");
    CHECK(ActionEvent(session, 0).ParametersJson == R"({"kind":"creature","spawnId":80211,"mapId":0,"instanceId":0,)"
        R"("x":-9460.0,"y":62.5,"z":56.79999923706055,"orientation":1.5})");
    CHECK(ActionEvent(session, 0).Result == "failed");
    CHECK(ActionEvent(session, 1).Result == "spawn_not_found");
    CHECK(ActionEvent(session, 2).ParametersJson == R"({"kind":"creature","spawnId":3110567})");
    CHECK(ActionEvent(session, 2).Result == "failed");

    session.Here = Location{ .MapId = 0, .X = 1.0f, .Y = 2.0f, .Z = 3.0f, .Orientation = 0.5f };
    channel.Receive("v1|4|1/1|MOVESPAWN|spawnid=3110567;reason=Hier", Start);
    REQUIRE(session.Submitted.size() == 1);
    CHECK(session.Submitted[0].MoveSpawn.Spawn.SpawnId == 3110567);
    CHECK(session.Submitted[0].MoveSpawn.Spawn.Kind == SpawnKind::Creature);

    session.Answer(0, SpawnResult{ .Op = Operation::MoveSpawn, .Spawn = { .Kind = SpawnKind::Creature, .Entry = 448, .Persistent = true,
        .SpawnId = 3110567, .PositionX = 1.0f, .PositionY = 2.0f, .PositionZ = 3.0f } });
    channel.Update(Start);
    REQUIRE(session.Sent.size() == 4);
    CHECK(session.Sent[3] == "v1|4|1/1|OK|spawnid=3110567;x=1.00;y=2.00;z=3.00");
    CHECK(ActionEvent(session, 3).ParametersJson == R"({"kind":"creature","spawnId":3110567,"mapId":0,"instanceId":0,)"
        R"("x":1.0,"y":2.0,"z":3.0,"orientation":0.5,"inWorld":false})");
}

TEST_CASE("MOVESPAWN of a temporary creature from another map answers failed without asking the Admin-API", "[admin][addon][audit]")
{
    FakeSession session = Spawner();
    session.Here = Location{ .MapId = 1, .InstanceId = 0, .X = 1600.0f, .Y = -4400.0f, .Z = 10.5f, .Orientation = 0.5f };
    Channel channel(session);

    channel.Receive("v1|56|1/1|MOVESPAWN|guid=Creature-0-1-0-12-448-0000000042;reason=Steht im Weg", Start);

    CHECK(session.Submitted.empty());
    REQUIRE(session.Sent.size() == 1);
    CHECK(session.Sent[0] == "v1|56|1/1|ERR|code=failed");
    CHECK(ActionEvent(session, 0).ParametersJson == R"({"kind":"creature","guid":"Creature-0-1-0-12-448-0000000042","mapId":1,)"
        R"("instanceId":0,"x":1600.0,"y":-4400.0,"z":10.5,"orientation":0.5})");
    CHECK(ActionEvent(session, 0).Result == "failed");

    channel.Receive("v1|57|1/1|MOVESPAWN|guid=Creature-0-1-1-12-448-0000000042;reason=Steht im Weg", Start);
    REQUIRE(session.Submitted.size() == 1);
    CHECK(session.Submitted[0].MoveSpawn.Spawn.MapId == 1);
}

TEST_CASE("MOVESPAWN answers the Admin-API refusals with the spawner error codes", "[admin][addon][audit]")
{
    using namespace Trinity::Admin;

    auto refused = [](Rejection rejection)
    {
        FakeSession session = Spawner();
        Channel channel(session);
        channel.Receive("v1|56|1/1|MOVESPAWN|guid=Creature-0-1-0-12-448-0000000042;reason=Weg", Start);
        REQUIRE(session.Submitted.size() == 1);
        session.Answer(0, std::move(rejection));
        channel.Update(Start);
        REQUIRE(session.Sent.size() == 1);
        CHECK(session.Sent[0] == "v1|56|1/1|ERR|code=" + ActionEvent(session, 0).Result);
        CHECK(ActionEvent(session, 0).ParametersJson.find("inWorld") == std::string::npos);
        return ActionEvent(session, 0).Result;
    };

    CHECK(refused({ .Code = RejectionCode::NotFound, .Detail = RejectionDetail::SpawnNotFound }) == "spawn_not_found");
    CHECK(refused({ .Code = RejectionCode::Conflict, .Detail = RejectionDetail::SpawnNotManageable }) == "failed");
    CHECK(refused({ .Code = RejectionCode::Conflict, .Detail = RejectionDetail::GridNotLoaded }) == "grid_not_loaded");
    CHECK(refused({ .Code = RejectionCode::InvalidRequest, .Detail = RejectionDetail::InvalidDestination }) == "no_ground");
    CHECK(refused({ .Code = RejectionCode::NotFound, .Detail = RejectionDetail::InstanceNotFound }) == "failed");
}

TEST_CASE("DELSPAWN deletes a persistent spawn or a temporary creature on the sender's map via DeleteSpawn", "[admin][addon][audit]")
{
    using namespace Trinity::Admin;

    FakeSession session = Persister();
    session.Here = Location{ .MapId = 0, .InstanceId = 4, .X = 1.0f, .Y = 2.0f, .Z = 3.0f };
    Channel channel(session);

    channel.Receive("v1|57|1/1|DELSPAWN|spawnid=3110567;reason=Doppelt", Start);
    channel.Receive("v1|58|1/1|DELSPAWN|guid=Creature-0-1-0-12-448-0000000042;reason=Weg damit", Start);

    REQUIRE(session.Submitted.size() == 2);
    CHECK(session.Submitted[0].Op == Operation::DeleteSpawn);
    CHECK(session.Submitted[0].DeleteSpawn.Spawn.Kind == SpawnKind::Creature);
    CHECK(session.Submitted[0].DeleteSpawn.Spawn.SpawnId == 3110567);
    CHECK(session.Submitted[0].DeleteSpawn.Reason == "Doppelt");
    CHECK(session.Submitted[1].DeleteSpawn.Spawn.Guid.ToString() == "Creature-0-1-0-12-448-0000000042");
    CHECK(session.Submitted[0].DeleteSpawn.Spawn.MapId == 0);
    CHECK(session.Submitted[0].DeleteSpawn.Spawn.InstanceId == 0);
    CHECK(session.Submitted[1].DeleteSpawn.Spawn.MapId == 0);
    CHECK(session.Submitted[1].DeleteSpawn.Spawn.InstanceId == 4);

    session.Answer(0, DeleteSpawnResponse{ .Spawn = { .Kind = SpawnKind::Creature, .Entry = 448, .Persistent = true, .SpawnId = 3110567 },
        .ObjectsRemoved = 1 });
    session.Answer(1, Rejection{ .Code = RejectionCode::NotFound, .Detail = RejectionDetail::SpawnNotFound });
    channel.Update(Start);

    REQUIRE(session.Sent.size() == 2);
    CHECK(session.Sent[0] == "v1|57|1/1|OK|spawnid=3110567;entry=448;removed=1");
    CHECK(session.Sent[1] == "v1|58|1/1|ERR|code=spawn_not_found");
    CHECK(ActionEvent(session, 0).Action == "delete_spawn");
    CHECK(ActionEvent(session, 0).ParametersJson == R"({"kind":"creature","spawnId":3110567,"entry":448,"objectsRemoved":1})");
    CHECK(ActionEvent(session, 0).Reason == "Doppelt");
    CHECK(ActionEvent(session, 0).Result == "success");
    CHECK(ActionEvent(session, 1).ParametersJson == R"({"kind":"creature","guid":"Creature-0-1-0-12-448-0000000042"})");
    CHECK(ActionEvent(session, 1).Reason == "Weg damit");
    CHECK(ActionEvent(session, 1).Result == "spawn_not_found");
}

TEST_CASE("DELSPAWN of a temporary creature fails when the sender is not in the world", "[admin][addon][audit]")
{
    FakeSession session = Spawner();
    session.Here.reset();
    Channel channel(session);

    channel.Receive("v1|58|1/1|DELSPAWN|guid=Creature-0-1-0-12-448-0000000042;reason=Weg damit", Start);

    CHECK(session.Submitted.empty());
    REQUIRE(session.Sent.size() == 1);
    CHECK(session.Sent[0] == "v1|58|1/1|ERR|code=failed");
    CHECK(ActionEvent(session, 0).ParametersJson == R"({"kind":"creature","guid":"Creature-0-1-0-12-448-0000000042"})");
    CHECK(ActionEvent(session, 0).Result == "failed");
}

TEST_CASE("Security: DELSPAWN only deletes spawns on the sender's map and answers spawn_not_found for an unknown one", "[admin][addon][audit][security]")
{
    FakeSession session = Persister();
    session.Here = Location{ .MapId = 1, .InstanceId = 4, .X = 1.0f, .Y = 2.0f, .Z = 3.0f };
    Channel channel(session);

    channel.Receive("v1|1|1/1|DELSPAWN|spawnid=3110567;reason=Weg", Start);
    channel.Receive("v1|2|1/1|DELSPAWN|spawnid=999;reason=Weg", Start);
    session.Here.reset();
    channel.Receive("v1|3|1/1|DELSPAWN|spawnid=80211;reason=Weg", Start);

    CHECK(session.Submitted.empty());
    REQUIRE(session.Sent.size() == 3);
    CHECK(session.Sent[0] == "v1|1|1/1|ERR|code=failed");
    CHECK(session.Sent[1] == "v1|2|1/1|ERR|code=spawn_not_found");
    CHECK(session.Sent[2] == "v1|3|1/1|ERR|code=failed");
    CHECK(ActionEvent(session, 0).ParametersJson == R"({"kind":"creature","spawnId":3110567})");
    CHECK(ActionEvent(session, 0).Result == "failed");
    CHECK(ActionEvent(session, 1).Result == "spawn_not_found");
    CHECK(ActionEvent(session, 2).Result == "failed");

    session.Here = Location{ .MapId = 1, .InstanceId = 4, .X = 1.0f, .Y = 2.0f, .Z = 3.0f };
    channel.Receive("v1|5|1/1|DELSPAWN|spawnid=80211;reason=Weg", Start);
    REQUIRE(session.Submitted.size() == 1);
    CHECK(session.Submitted[0].DeleteSpawn.Spawn.SpawnId == 80211);
}

TEST_CASE("Security: MOVESPAWN and DELSPAWN by guid only reach creatures the Admin-API spawned, not script summons", "[admin][addon][audit][security]")
{
    FakeSession session = Spawner();
    ObjectGuid const scripted = ObjectGuid::FromString("Creature-0-1-0-12-448-0000000042");
    REQUIRE(scripted != ObjectGuid::FromStringFailed);
    session.NotAdminMade.insert(scripted);
    Channel channel(session);

    channel.Receive("v1|1|1/1|MOVESPAWN|guid=Creature-0-1-0-12-448-0000000042;reason=Weg", Start);
    channel.Receive("v1|2|1/1|DELSPAWN|guid=Creature-0-1-0-12-448-0000000042;reason=Weg", Start);

    CHECK(session.Submitted.empty());
    REQUIRE(session.Sent.size() == 2);
    CHECK(session.Sent[0] == "v1|1|1/1|ERR|code=failed");
    CHECK(session.Sent[1] == "v1|2|1/1|ERR|code=failed");
    CHECK(ActionEvent(session, 0).Action == "move_spawn");
    CHECK(ActionEvent(session, 0).Result == "failed");
    CHECK(ActionEvent(session, 1).Action == "delete_spawn");
    CHECK(ActionEvent(session, 1).Result == "failed");

    channel.Receive("v1|3|1/1|DELSPAWN|guid=Creature-0-1-0-12-448-0000000043;reason=Weg", Start);
    REQUIRE(session.Submitted.size() == 1);
    CHECK(session.Submitted[0].DeleteSpawn.Spawn.Guid.ToString() == "Creature-0-1-0-12-448-0000000043");
}

TEST_CASE("Security: the Admin-API remembers its temporary creatures and forgets despawned ones once the list grows", "[admin][security]")
{
    using Trinity::Admin::TemporaryCreatures;

    auto guid = [](uint64 counter) { return ObjectGuidFactory::CreateWorldObject(HighGuid::Creature, 0, 1, 0, 12, 448, counter); };

    TemporaryCreatures temporaries;
    std::set<ObjectGuid> alive;
    auto isAlive = [&alive](ObjectGuid g, uint32) { return alive.contains(g); };

    temporaries.Add(guid(1), 0, isAlive);
    CHECK(temporaries.Contains(guid(1)));
    CHECK_FALSE(temporaries.Contains(guid(2)));
    temporaries.Remove(guid(1));
    CHECK_FALSE(temporaries.Contains(guid(1)));

    alive.insert(guid(7));
    for (uint64 counter = 1; counter <= TemporaryCreatures::PruneAt; ++counter)
        temporaries.Add(guid(counter), 0, isAlive);
    CHECK(temporaries.Size() == TemporaryCreatures::PruneAt);

    temporaries.Add(guid(5000), 0, isAlive);
    CHECK(temporaries.Size() == 2);
    CHECK(temporaries.Contains(guid(7)));
    CHECK(temporaries.Contains(guid(5000)));
}

TEST_CASE("A DELSPAWN still running when the session ends is audited when it finishes", "[admin][addon][audit]")
{
    using namespace Trinity::Admin;

    FakeSession session = Persister();
    {
        Channel channel(session);
        channel.Receive("v1|57|1/1|DELSPAWN|spawnid=3110567;reason=Doppelt", Start);
        REQUIRE(session.Submitted.size() == 1);
    }

    REQUIRE(session.Detached.size() == 1);
    session.Answer(0, DeleteSpawnResponse{ .Spawn = { .Entry = 448, .Persistent = true, .SpawnId = 3110567 }, .ObjectsRemoved = 2 });
    AddonActionEvent event = session.Detached[0].Audit(session.Detached[0].Response.get());
    CHECK(event.Action == "delete_spawn");
    CHECK(event.ParametersJson == R"({"kind":"creature","spawnId":3110567,"entry":448,"objectsRemoved":2})");
    CHECK(event.Result == "success");
}

TEST_CASE("The OK to INSPECT for a creature carries its spawn, live and server values, quests and auras as in the test vector", "[admin][addon]")
{
    Optional<std::vector<std::string>> frames = Encode(InspectMessage(30, YoungWolf()));

    REQUIRE(frames.has_value());
    CHECK(*frames == std::vector<std::string>{
        "v1|30|1/2|OK|kind=creature;entry=299;name=Junger Wolf;guid=12345;spawnid=48012;map=0;x=-8913.25;y=-133.50;z=80.53;state=alive;hp=42;"
        "maxhp=55;level=2-3;faction=32;npcflag=0;dbpos=0,-8910.00,-130.00,80.50;respawn=120;phase=0;ai=SmartAI;script=npc_young_wolf",
        "v1|30|2/2|OK|;qend=33;auras=3;a1=6788,1,-1,-1,p,Passive Aura%3B Test;a2=7353,1,1500,30000,,Gemütliches Feuer;"
        "a3=11971,5,24500,30000,h,Rüstung zerreißen, Stufe 1" });
}

TEST_CASE("The OK to INSPECT for a gameobject carries type, display, its state and loot state and no creature values", "[admin][addon]")
{
    Optional<std::vector<std::string>> frames = Encode(InspectMessage(31, CopperVein()));

    REQUIRE(frames.has_value());
    CHECK(*frames == std::vector<std::string>{ "v1|31|1/1|OK|kind=gameobject;entry=1731;name=Kupferader;guid=900;spawnid=5021;map=0;x=-9001.10;"
        "y=-80.00;z=88.00;state=alive;type=3;display=310;dbpos=0,-9001.10,-80.00,88.00;respawn=300;phase=0;gostate=1;lootstate=1;qstart=5;auras=0" });
}

TEST_CASE("The OK to INSPECT for a temporary spawn has spawnid 0 and no DB position or respawn time; equal levels are one number", "[admin][addon]")
{
    InspectedEntity wolf = YoungWolf();
    wolf.Live.Spawn.Persistent = false;
    wolf.Live.Spawn.SpawnId = 0;
    wolf.Live.Spawn.State = Trinity::Admin::LiveState::Dead;
    wolf.Live.PhaseIds = { 169, 170 };
    wolf.Live.AiName.clear();
    wolf.Live.ScriptName.clear();
    wolf.MinLevel = 60;
    wolf.MaxLevel = 60;
    wolf.QuestStarts = { 7, 3 };
    wolf.QuestEnds.clear();
    wolf.Auras.clear();

    Message const message = InspectMessage(30, wolf);

    CHECK(EncodePayload(message.Payload) == "kind=creature;entry=299;name=Junger Wolf;guid=12345;spawnid=0;map=0;x=-8913.25;y=-133.50;z=80.53;"
        "state=dead;hp=42;maxhp=55;level=60;faction=32;npcflag=0;phase=169,170;qstart=3,7;auras=0");
}

TEST_CASE("INSPECT without ADMIN_CONTENT_VIEW is answered with permission_denied and perm 1117 and inspects nothing", "[admin][addon][security]")
{
    FakeSession session = Gm();
    session.Granted.erase(rbac::RBAC_PERM_ADMIN_CONTENT_VIEW);
    session.Inspected = YoungWolf();
    Channel channel(session);

    channel.Receive("v1|30|1/1|INSPECT|kind=creature", Start);

    CHECK(session.Inspects.empty());
    CHECK(session.Events.empty());
    CHECK(session.Sent == std::vector<std::string>{ "v1|30|1/1|ERR|code=permission_denied;perm=1117" });
}

TEST_CASE("Security: INSPECT with a missing, unknown, empty or extra field is answered with invalid and inspects nothing", "[admin][addon][security]")
{
    for (std::string_view payload : { "", "kind=", "kind=npc", "kind=Creature", "kind=player", "type=creature",
        "kind=gameobject;entry=1731" })
    {
        INFO(payload);
        FakeSession session = Gm();
        session.Inspected = YoungWolf();
        Channel channel(session);

        channel.Receive("v1|30|1/1|INSPECT|" + std::string(payload), Start);

        CHECK(session.Inspects.empty());
        CHECK(session.Events.empty());
        CHECK(session.Sent == std::vector<std::string>{ "v1|30|1/1|ERR|code=invalid" });
    }
}

TEST_CASE("INSPECT without a creature target or a gameobject nearby is answered with no_target and tells the Admin API nothing", "[admin][addon]")
{
    FakeSession session = Gm();
    Channel channel(session);

    channel.Receive("v1|30|1/1|INSPECT|kind=creature", Start);
    channel.Receive("v1|31|1/1|INSPECT|kind=gameobject", Start);

    CHECK(session.Inspects == std::vector<Trinity::Admin::SpawnKind>{ Trinity::Admin::SpawnKind::Creature, Trinity::Admin::SpawnKind::GameObject });
    CHECK(session.Events.empty());
    CHECK(session.Sent == std::vector<std::string>{ "v1|30|1/1|ERR|code=no_target", "v1|31|1/1|ERR|code=no_target" });
}

TEST_CASE("Security: INSPECT only inspects objects in the phase of the GM that no player owns and that are no pets", "[admin][addon][security]")
{
    CHECK(IsInspectable(false, false, true));
    CHECK_FALSE(IsInspectable(true, false, true));
    CHECK_FALSE(IsInspectable(false, true, true));
    CHECK_FALSE(IsInspectable(false, false, false));
}

TEST_CASE("INSPECT is answered with the inspected entity and tells the Admin API who inspected which entity", "[admin][addon]")
{
    using Trinity::Admin::SpawnKind;

    FakeSession session = Gm();
    session.Inspected = CopperVein();
    Channel channel(session);

    channel.Receive("v1|31|1/1|INSPECT|kind=gameobject", Start);

    CHECK(session.Inspects == std::vector<SpawnKind>{ SpawnKind::GameObject });
    REQUIRE(session.Sent.size() == 1);
    CHECK(session.Sent[0].starts_with("v1|31|1/1|OK|kind=gameobject;entry=1731;name=Kupferader;guid=900;"));
    REQUIRE(session.Events.size() == 1);
    auto const* inspected = std::get_if<Trinity::Admin::AddonEntityInspectedEvent>(&session.Events[0]);
    REQUIRE(inspected);
    CHECK(inspected->BattlenetAccountId == 3);
    CHECK(inspected->GameAccountId == 5);
    CHECK(inspected->ViewerGuid == 9);
    CHECK(inspected->Kind == Trinity::Admin::InspectKind::GameObject);
    CHECK(inspected->Entry == 1731);
}

TEST_CASE("An INSPECT answer that does not fit into 32 parts even without auras is answered with too_large and tells the Admin API nothing", "[admin][addon]")
{
    InspectedEntity wolf = YoungWolf();
    wolf.Auras.assign(300, { .SpellId = 6788, .SpellName = std::string(200, 'x'), .DurationMs = -1, .MaxDurationMs = -1, .Stacks = 1 });
    for (uint32 quest = 100000; quest < 103000; ++quest)
        wolf.QuestStarts.push_back(quest);
    FakeSession session = Gm();
    session.Inspected = wolf;
    Channel channel(session);

    channel.Receive("v1|30|1/1|INSPECT|kind=creature", Start);

    CHECK(session.Events.empty());
    CHECK(session.Sent == std::vector<std::string>{ "v1|30|1/1|ERR|code=too_large" });
}

TEST_CASE("INSPECTINFO is a server message with id 0: kind, entry, matrix rows and statuses and the findings when they are known", "[admin][addon]")
{
    using namespace Trinity::Admin;

    AddonInspectRequest known{ .ViewerGuid = 9, .Kind = InspectKind::Creature, .Entry = 299, .MatrixRows = 2,
        .MatrixStatuses = { { .Status = "ok", .Cells = 5 }, { .Status = "diff", .Cells = 1 } }, .FindingsKnown = true, .Findings = 4, .OpenFindings = 1 };
    AddonInspectRequest unknown{ .ViewerGuid = 9, .Kind = InspectKind::GameObject, .Entry = 1731 };

    Message const message = InspectInfoMessage(known);

    CHECK(message.Id == 0);
    CHECK(message.Op == "INSPECTINFO");
    Optional<std::vector<std::string>> withFindings = Encode(message);
    Optional<std::vector<std::string>> blank = Encode(InspectInfoMessage(unknown));

    REQUIRE(withFindings.has_value());
    REQUIRE(blank.has_value());
    CHECK(*withFindings == std::vector<std::string>{ "v1|0|1/1|INSPECTINFO|kind=creature;entry=299;rows=2;matrix=ok:5,diff:1;findings=4;open=1" });
    CHECK(*blank == std::vector<std::string>{ "v1|0|1/1|INSPECTINFO|kind=gameobject;entry=1731;rows=0" });
}

TEST_CASE("INSPECTINFO reaches only a session that completed HELLO and still holds ADMIN_ADDON_USE", "[admin][addon][security]")
{
    FakeSession session = Gm();
    Channel channel(session);
    Message const info = InspectInfoMessage({ .ViewerGuid = 9, .Kind = Trinity::Admin::InspectKind::GameObject, .Entry = 1731 });

    CHECK_FALSE(channel.Push(info));
    channel.Receive("v1|1|1/1|HELLO|addon=0.1.0;proto=1", Start);
    CHECK(channel.Push(info));
    session.Granted.erase(rbac::RBAC_PERM_ADMIN_ADDON_USE);
    CHECK_FALSE(channel.Push(info));

    CHECK(session.Sent.size() == 2);
    CHECK(session.Sent[1] == "v1|0|1/1|INSPECTINFO|kind=gameobject;entry=1731;rows=0");
}

TEST_CASE("Security: INSPECT answers are not stored, so a retried GIVEITEM after 16 inspections gets its stored answer and is not run twice", "[admin][addon][security]")
{
    using namespace Trinity::Admin;
    FakeSession session = Granter();
    session.Inspected = YoungWolf();
    Channel channel(session);

    channel.Receive("v1|1|1/1|GIVEITEM|name=Thrall;item=19019;count=1;reason=Ersatz", Start);
    session.Answer(0, GiveItemResponse{ .Delivery = ItemDelivery::Bags, .Online = true, .CountInBags = 1, .CountMailed = 0 });
    channel.Update(Start);
    REQUIRE(session.Sent == std::vector<std::string>{ "v1|1|1/1|OK|name=Thrall;item=19019;count=1;bags=1;mailed=0" });

    for (uint16 id = 2; id < 2 + RememberedAnswers; ++id)
        channel.Receive("v1|" + std::to_string(id) + "|1/1|INSPECT|kind=creature", Start + std::chrono::seconds(id));
    CHECK(session.Inspects.size() == RememberedAnswers);

    session.Sent.clear();
    channel.Receive("v1|1|1/1|GIVEITEM|name=Thrall;item=19019;count=1;reason=Ersatz", Start + std::chrono::seconds(25));

    CHECK(session.Submitted.size() == 1);
    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|OK|name=Thrall;item=19019;count=1;bags=1;mailed=0" });
}

TEST_CASE("A repeated INSPECT is inspected again and answers the current state", "[admin][addon]")
{
    FakeSession session = Gm();
    Channel channel(session);

    channel.Receive("v1|30|1/1|INSPECT|kind=creature", Start);
    session.Inspected = YoungWolf();
    channel.Receive("v1|30|1/1|INSPECT|kind=creature", Start + std::chrono::seconds(1));

    CHECK(session.Inspects.size() == 2);
    REQUIRE(session.Sent.size() == 3);
    CHECK(session.Sent[0] == "v1|30|1/1|ERR|code=no_target");
    CHECK(session.Sent[1].starts_with("v1|30|1/2|OK|kind=creature;entry=299;"));
    CHECK(session.Sent[2].starts_with("v1|30|2/2|"));
}

TEST_CASE("Security: INSPECT shares the search bucket of 8 with ITEMSEARCH, answers more with rate_limited and inspects nothing for them", "[admin][addon][security]")
{
    FakeSession session = Granter();
    Channel channel(session);

    for (uint16 id = 1; id <= 4; ++id)
        channel.Receive("v1|" + std::to_string(id) + "|1/1|ITEMSEARCH|q=Donnerzorn", Start);
    for (uint16 id = 5; id <= 10; ++id)
        channel.Receive("v1|" + std::to_string(id) + "|1/1|INSPECT|kind=creature", Start);

    CHECK(session.Searches.size() == 4);
    CHECK(session.Inspects.size() == 4);
    REQUIRE(session.Sent.size() == 10);
    CHECK(session.Sent[7] == "v1|8|1/1|ERR|code=no_target");
    CHECK(session.Sent[8] == "v1|9|1/1|ERR|code=rate_limited");
    CHECK(session.Sent[9] == "v1|10|1/1|ERR|code=rate_limited");

    channel.Receive("v1|11|1/1|INSPECT|kind=creature", Start + std::chrono::milliseconds(500));
    CHECK(session.Inspects.size() == 5);
    CHECK(session.Sent.back() == "v1|11|1/1|ERR|code=no_target");
}

TEST_CASE("Security: INSPECT requests refused with permission_denied or invalid take no search token", "[admin][addon][security]")
{
    FakeSession session = Gm();
    Channel channel(session);

    for (uint16 id = 1; id <= 10; ++id)
        channel.Receive("v1|" + std::to_string(id) + "|1/1|INSPECT|kind=npc", Start);
    session.Granted.erase(rbac::RBAC_PERM_ADMIN_CONTENT_VIEW);
    for (uint16 id = 11; id <= 20; ++id)
        channel.Receive("v1|" + std::to_string(id) + "|1/1|INSPECT|kind=creature", Start);
    session.Granted.insert(rbac::RBAC_PERM_ADMIN_CONTENT_VIEW);
    for (uint16 id = 21; id <= 28; ++id)
        channel.Receive("v1|" + std::to_string(id) + "|1/1|INSPECT|kind=creature", Start);

    CHECK(session.Inspects.size() == SearchBurst);
    CHECK(session.Sent.back() == "v1|28|1/1|ERR|code=no_target");
}

TEST_CASE("Security: an INSPECT answer with more auras than fit into 32 parts counts all auras, carries the first ones that fit and tells the Admin API", "[admin][addon][security]")
{
    InspectedEntity wolf = YoungWolf();
    wolf.Auras.clear();
    for (uint32 i = 0; i < 300; ++i)
        wolf.Auras.push_back({ .SpellId = 10000 + i, .SpellName = std::string(40, 'x'), .DurationMs = 5000, .MaxDurationMs = 10000, .Stacks = 1, .Positive = true });
    FakeSession session = Gm();
    session.Inspected = wolf;
    Channel channel(session);

    channel.Receive("v1|30|1/1|INSPECT|kind=creature", Start);

    REQUIRE(session.Sent.size() == MaxParts);
    CHECK(session.Sent[0].starts_with("v1|30|1/32|OK|kind=creature;entry=299;"));
    std::string data;
    for (std::string const& frame : session.Sent)
    {
        std::size_t start = 0;
        for (int bar = 0; bar < 4; ++bar)
            start = frame.find('|', start) + 1;
        data += frame.substr(start);
    }
    Optional<Fields> fields = DecodePayload(data);
    REQUIRE(fields.has_value());
    CHECK(FindField(*fields, "auras") == "300");
    std::string const first = "10000,1,5000,10000,," + std::string(40, 'x');
    CHECK(FindField(*fields, "a1") == std::string_view(first));
    std::size_t shown = 0;
    while (FindField(*fields, "a" + std::to_string(shown + 1)))
        ++shown;
    CHECK(shown > 100);
    CHECK(shown < 300);
    CHECK(Encode(InspectMessage(30, wolf, shown)).has_value());
    CHECK_FALSE(Encode(InspectMessage(30, wolf, shown + 1)).has_value());
    REQUIRE(session.Events.size() == 1);
    CHECK(std::holds_alternative<Trinity::Admin::AddonEntityInspectedEvent>(session.Events[0]));
}

namespace
{
InspectedQuest WantedHogger()
{
    InspectedQuest quest{ .Entry = 176, .Name = "Gesucht: Hogger", .Level = 10, .MinLevel = 7, .Status = QuestProgress::Incomplete };
    quest.Objectives = {
        { .ObjectiveId = 1, .StorageIndex = 0, .Amount = 1, .Count = 0, .Description = "Hoggers Klaue" },
        { .ObjectiveId = 2, .StorageIndex = 1, .Amount = 5, .Count = 3, .Description = "Gnolle getötet; Westfall, Elwynn" } };
    return quest;
}

InspectedSpell Fireball()
{
    InspectedSpell spell{ .Entry = 133, .Name = "Feuerball", .Provenance = true };
    spell.Fields = {
        { .Name = "effects[1].applyAuraName", .Value = "3", .Layer = SpellLayer::Serverside, .Source = "serverside_spell_effect" },
        { .Name = "castTimeMs", .Value = "3500", .Layer = SpellLayer::Classic, .Source = "classic_spell_info" },
        { .Name = "spellIconId", .Value = "185", .Layer = SpellLayer::Db2 },
        { .Name = "durationMs", .Value = "8000", .Layer = SpellLayer::Db2 },
        { .Name = "recoveryTime", .Value = "0", .Layer = SpellLayer::Hotfix, .Source = "hotfix_data" },
        { .Name = "rangeMax", .Value = "35", .Layer = SpellLayer::Db2 },
        { .Name = "schoolMask", .Value = "4", .Layer = SpellLayer::Db2 },
        { .Name = "powerCosts[0].powerType", .Value = "0", .Layer = SpellLayer::Db2 },
        { .Name = "manaCost", .Value = "30", .Layer = SpellLayer::Classic, .Source = "classic_spell_cost" },
        { .Name = "effects[0].effect", .Value = "2", .Layer = SpellLayer::Db2 },
        { .Name = "effects[0].basePoints", .Value = "13", .Layer = SpellLayer::Correction, .Source = "spell_misc" } };
    spell.Cooldown = Trinity::Admin::SpellCooldown{ .SpellId = 133, .RemainingMs = 1500 };
    spell.Charges = Trinity::Admin::SpellChargeCooldown{ .CategoryId = 1, .ConsumedCharges = 1, .MaxCharges = 2, .NextChargeMs = 9000 };
    return spell;
}

Fields Reassembled(std::vector<std::string> const& frames)
{
    std::string data;
    for (std::string const& frame : frames)
    {
        std::size_t start = 0;
        for (int bar = 0; bar < 4; ++bar)
            start = frame.find('|', start) + 1;
        data += frame.substr(start);
    }
    Optional<Fields> fields = DecodePayload(data);
    REQUIRE(fields.has_value());
    return *fields;
}

std::vector<std::string> VectorFrames(std::string_view name)
{
    std::ifstream in((std::filesystem::path(TC_SOURCE_DIR) / "src" / "server" / "game" / "Admin" / "proto" / "addon-protocol-vectors.txt").string(),
        std::ios::binary);
    std::vector<std::string> frames;
    std::string line;
    bool inside = false;
    while (std::getline(in, line))
    {
        if (line == "encode " + std::string(name))
            inside = true;
        else if (inside && line == "end")
            break;
        else if (inside && line.starts_with("frame "))
            frames.push_back(line.substr(6));
    }
    return frames;
}
}

TEST_CASE("HELLO is answered with CAPS that carries panel only when Admin.Addon.PanelUrl is set and the realm id always", "[admin][addon]")
{
    FakeSession session = Gm();
    session.Panel = "https://admin.forever.lan";
    Channel channel(session);

    channel.Receive("v1|1|1/1|HELLO|addon=0.1.0;proto=1", Start);
    session.Panel.clear();
    channel.Receive("v1|2|1/1|HELLO|addon=0.1.0;proto=1", Start);

    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|CAPS|api=1.26;proto=1;perms=1100,1101,1106,1117;panel=https://admin.forever.lan;realm=3",
        "v1|2|1/1|CAPS|api=1.26;proto=1;perms=1100,1101,1106,1117;realm=3" });
}

TEST_CASE("Security: Admin.Addon.PanelUrl must be an http or https URL of at most 128 bytes without control bytes, spaces or bars", "[admin][addon][security]")
{
    CHECK(PanelBaseUrl("") == std::string());
    CHECK(PanelBaseUrl("https://admin.forever.lan") == std::string("https://admin.forever.lan"));
    CHECK(PanelBaseUrl("http://10.0.0.5:8080/admin//") == std::string("http://10.0.0.5:8080/admin"));
    std::string const longest = "https://" + std::string(MaxPanelUrlBytes - 8, 'a');
    CHECK(PanelBaseUrl(longest) == longest);

    for (std::string const& invalid : { std::string("admin.forever.lan"), std::string("ftp://admin.forever.lan"), std::string("javascript:alert(1)"),
        std::string("HTTPS://admin.forever.lan"), std::string("https://"), std::string("https:///"), longest + "a",
        std::string("https://admin forever.lan"), std::string("https://admin.forever.lan|x"), std::string("https://admin\x7F.lan"),
        std::string("https://admin\n.lan"), std::string("https://admin\t.lan") })
    {
        INFO(invalid);
        CHECK_FALSE(PanelBaseUrl(invalid).has_value());
    }
}

TEST_CASE("The QUESTSEARCH, SPELLSEARCH, INSPECT kind=quest/spell and INSPECTNEAR answers match the test vectors", "[admin][addon]")
{
    using namespace Trinity::Admin;

    Optional<std::vector<std::string>> quests = Encode(QuestSearchMessage(60, { { .Entry = 26510, .Level = -1, .Name = "Hogger, der Ausbrecher" },
        { .Entry = 176, .Level = 10, .Name = "Gesucht: Hogger" } }));
    Optional<std::vector<std::string>> spells = Encode(SpellSearchMessage(61, { { .Entry = 143, .Name = "Feuerball, Rang 2" },
        { .Entry = 133, .Name = "Feuerball" } }));
    Optional<std::vector<std::string>> quest = Encode(InspectQuestMessage(62, WantedHogger()));
    Optional<std::vector<std::string>> spell = Encode(InspectSpellMessage(63, Fireball()));
    Optional<std::vector<std::string>> near = Encode(InspectNearMessage(64, ListSpawnsNearResponse{ .Spawns = {
        { .Kind = SpawnKind::Creature, .Entry = 448, .Name = "Hogger", .Persistent = true, .SpawnId = 3110567,
            .Guid = "Creature-0-1-0-12-448-0000000017", .InWorld = true, .Distance = 4.2f, .State = LiveState::Alive },
        { .Kind = SpawnKind::GameObject, .Entry = 1731, .Name = "Kupferader, Ader", .Persistent = true, .SpawnId = 5021,
            .Guid = "GameObject-0-1-0-12-1731-0000000384", .InWorld = true, .Distance = 9.8f, .State = LiveState::Alive } }, .TotalFound = 2 }));

    REQUIRE(quests.has_value());
    REQUIRE(spells.has_value());
    REQUIRE(quest.has_value());
    REQUIRE(spell.has_value());
    REQUIRE(near.has_value());
    CHECK(*quests == VectorFrames("questsearch_answer"));
    CHECK(*spells == VectorFrames("spellsearch_answer"));
    CHECK(*quest == VectorFrames("ok_inspect_quest"));
    CHECK(*spell == VectorFrames("ok_inspect_spell"));
    CHECK(*near == VectorFrames("inspectnear_answer"));
    CHECK_FALSE(VectorFrames("ok_inspect_spell").empty());
}

TEST_CASE("The OK to INSPECT kind=quest carries the timer while one runs and no progress unless the quest is in the log", "[admin][addon]")
{
    InspectedQuest quest = WantedHogger();
    quest.Name.clear();
    quest.Level = -1;
    quest.TimerSeconds = 95;
    quest.Status = QuestProgress::Failed;
    Optional<std::vector<std::string>> failed = Encode(InspectQuestMessage(5, quest));
    quest.TimerSeconds.reset();
    quest.Status = QuestProgress::Rewarded;
    Optional<std::vector<std::string>> rewarded = Encode(InspectQuestMessage(6, quest));
    quest.Status = QuestProgress::None;
    quest.Objectives.clear();
    Optional<std::vector<std::string>> none = Encode(InspectQuestMessage(7, quest));

    REQUIRE(failed.has_value());
    REQUIRE(rewarded.has_value());
    REQUIRE(none.has_value());
    CHECK(*failed == std::vector<std::string>{ "v1|5|1/1|OK|kind=quest;entry=176;level=-1;minlevel=7;status=failed;timer=95;objectives=2;"
        "o1=0,1,Hoggers Klaue;o2=3,5,Gnolle getötet%3B Westfall, Elwynn" });
    CHECK(*rewarded == std::vector<std::string>{ "v1|6|1/1|OK|kind=quest;entry=176;level=-1;minlevel=7;status=rewarded;objectives=2;"
        "o1=0,1,Hoggers Klaue;o2=0,5,Gnolle getötet%3B Westfall, Elwynn" });
    CHECK(*none == std::vector<std::string>{ "v1|7|1/1|OK|kind=quest;entry=176;level=-1;minlevel=7;status=none;objectives=0" });
}

TEST_CASE("The OK to INSPECT kind=spell leaves out empty layers, sends -1 for a cooldown on hold and the category cooldown", "[admin][addon]")
{
    InspectedSpell spell{ .Entry = 6788, .Name = "Geschwächte Seele" };
    spell.Fields = { { .Name = "durationMs", .Value = "15000" }, { .Name = "effects[0].triggerSpell", .Value = "0" } };
    spell.Cooldown = Trinity::Admin::SpellCooldown{ .SpellId = 6788, .RemainingMs = 4000, .OnHold = true };
    spell.CategoryRemainingMs = 2500;
    Optional<std::vector<std::string>> onHold = Encode(InspectSpellMessage(8, spell));
    spell.Cooldown = Trinity::Admin::SpellCooldown{ .SpellId = 6788 };
    spell.CategoryRemainingMs = 0;
    Optional<std::vector<std::string>> ready = Encode(InspectSpellMessage(9, spell));

    REQUIRE(onHold.has_value());
    REQUIRE(ready.has_value());
    CHECK(*onHold == std::vector<std::string>{ "v1|8|1/1|OK|kind=spell;entry=6788;name=Geschwächte Seele;provenance=0;f1=durationMs,,,15000;"
        "f2=effects[0].triggerSpell,,,0;cooldown=-1;catcooldown=2500" });
    CHECK(*ready == std::vector<std::string>{ "v1|9|1/1|OK|kind=spell;entry=6788;name=Geschwächte Seele;provenance=0;f1=durationMs,,,15000;"
        "f2=effects[0].triggerSpell,,,0" });
}

TEST_CASE("QUESTSEARCH and SPELLSEARCH need ADMIN_CONTENT_VIEW and search nothing without it", "[admin][addon][security]")
{
    FakeSession session = Gm();
    session.Granted.erase(rbac::RBAC_PERM_ADMIN_CONTENT_VIEW);
    session.Quests = { { .Entry = 176, .Level = 10, .Name = "Gesucht: Hogger" } };
    Channel channel(session);

    channel.Receive("v1|1|1/1|QUESTSEARCH|q=Hogger", Start);
    channel.Receive("v1|2|1/1|SPELLSEARCH|q=Feuerball", Start);

    CHECK(session.QuestSearches.empty());
    CHECK(session.SpellSearches.empty());
    CHECK(session.Events.empty());
    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|ERR|code=permission_denied;perm=1117",
        "v1|2|1/1|ERR|code=permission_denied;perm=1117" });
}

TEST_CASE("Security: QUESTSEARCH and SPELLSEARCH with a missing, extra, empty, too short, too long or out-of-range query or a control byte are answered with invalid and search nothing", "[admin][addon][security]")
{
    for (std::string_view op : { "QUESTSEARCH", "SPELLSEARCH" })
        for (std::string_view payload : { "", "q=", "q=ab", "q=%20%20ab%20%20", "q=Hogger;x=1", "name=Hogger", "q=4294967296", "q=0",
            "q=Hog%01ger" })
        {
            INFO(op << " " << payload);
            FakeSession session = Gm();
            Channel channel(session);

            channel.Receive("v1|3|1/1|" + std::string(op) + "|" + std::string(payload), Start);

            CHECK(session.QuestSearches.empty());
            CHECK(session.SpellSearches.empty());
            CHECK(session.Sent == std::vector<std::string>{ "v1|3|1/1|ERR|code=invalid" });
        }

    FakeSession session = Gm();
    Channel channel(session);
    channel.Receive("v1|4|1/1|QUESTSEARCH|q=" + std::string(65, 'a'), Start);
    channel.Receive("v1|5|1/1|SPELLSEARCH|q=" + std::string(64, 'a'), Start);
    CHECK(session.QuestSearches.empty());
    CHECK(session.SpellSearches.size() == 1);
    CHECK(session.Sent == std::vector<std::string>{ "v1|4|1/1|ERR|code=invalid", "v1|5|1/1|OK|count=0" });
}

TEST_CASE("QUESTSEARCH answers quest hits by id ascending as id, level and name, at most 20 with more=1 beyond that", "[admin][addon]")
{
    FakeSession session = Gm();
    for (uint32 entry = 30; entry >= 1; --entry)
        session.Quests.push_back({ .Entry = entry, .Level = entry == 3 ? -1 : int32(entry), .Name = "Hogger " + std::to_string(entry) });
    Channel channel(session);

    channel.Receive("v1|6|1/1|QUESTSEARCH|q=%20%20hogger%20", Start);
    channel.Receive("v1|7|1/1|QUESTSEARCH|q=3", Start);

    REQUIRE(session.QuestSearches.size() == 2);
    CHECK(session.QuestSearches[0].Text == "hogger");
    CHECK(session.QuestSearches[1].Entry == 3);
    REQUIRE(session.Sent.size() > 2);
    CHECK(session.Sent.back() == "v1|7|1/1|OK|count=1;q1=3,-1,Hogger 3");
    session.Sent.pop_back();
    CHECK(session.Sent[0].starts_with("v1|6|1/"));
    Fields const fields = Reassembled(session.Sent);
    CHECK(FindField(fields, "count") == std::string_view("20"));
    CHECK(FindField(fields, "more") == std::string_view("1"));
    CHECK(FindField(fields, "q1") == std::string_view("1,1,Hogger 1"));
    CHECK(FindField(fields, "q3") == std::string_view("3,-1,Hogger 3"));
    CHECK(FindField(fields, "q20") == std::string_view("20,20,Hogger 20"));
    CHECK_FALSE(FindField(fields, "q21"));
    CHECK(session.Events.empty());
}

TEST_CASE("SPELLSEARCH answers spell hits by id ascending as id and name, at most 20 with more=1 beyond that", "[admin][addon]")
{
    FakeSession session = Gm();
    for (uint32 entry = 21; entry >= 1; --entry)
        session.Spells.push_back({ .Entry = entry * 100, .Name = "Feuerball, Rang " + std::to_string(entry) });
    Channel channel(session);

    channel.Receive("v1|8|1/1|SPELLSEARCH|q=FEUERBALL", Start);
    channel.Receive("v1|9|1/1|SPELLSEARCH|q=133", Start);

    REQUIRE(session.Sent.size() > 2);
    CHECK(session.Sent.back() == "v1|9|1/1|OK|count=0");
    session.Sent.pop_back();
    CHECK(session.Sent[0].starts_with("v1|8|1/"));
    Fields const fields = Reassembled(session.Sent);
    CHECK(FindField(fields, "count") == std::string_view("20"));
    CHECK(FindField(fields, "more") == std::string_view("1"));
    CHECK(FindField(fields, "s1") == std::string_view("100,Feuerball, Rang 1"));
    CHECK(FindField(fields, "s20") == std::string_view("2000,Feuerball, Rang 20"));
    CHECK_FALSE(FindField(fields, "s21"));
}

TEST_CASE("Security: QUESTSEARCH, SPELLSEARCH, INSPECTNEAR and INSPECT kind=quest/spell share the search bucket of 8 with ITEMSEARCH", "[admin][addon][security]")
{
    FakeSession session = Granter();
    session.Quest = WantedHogger();
    session.Spell = Fireball();
    Channel channel(session);

    channel.Receive("v1|1|1/1|ITEMSEARCH|q=Donnerzorn", Start);
    channel.Receive("v1|2|1/1|QUESTSEARCH|q=Hogger", Start);
    channel.Receive("v1|3|1/1|SPELLSEARCH|q=Feuerball", Start);
    channel.Receive("v1|4|1/1|INSPECT|kind=quest;id=176", Start);
    channel.Receive("v1|5|1/1|INSPECT|kind=spell;id=133", Start);
    channel.Receive("v1|6|1/1|INSPECTNEAR|radius=30", Start);
    channel.Receive("v1|7|1/1|QUESTSEARCH|q=Hogger", Start);
    channel.Receive("v1|8|1/1|SPELLSEARCH|q=Feuerball", Start);

    for (std::string_view request : { "QUESTSEARCH|q=Hogger", "SPELLSEARCH|q=Feuerball", "INSPECT|kind=quest;id=176",
        "INSPECT|kind=spell;id=133", "INSPECTNEAR|radius=30", "ITEMSEARCH|q=Donnerzorn" })
    {
        session.Sent.clear();
        channel.Receive("v1|9|1/1|" + std::string(request), Start);
        CHECK(session.Sent == std::vector<std::string>{ "v1|9|1/1|ERR|code=rate_limited" });
    }

    CHECK(session.Searches.size() == 1);
    CHECK(session.QuestSearches.size() == 2);
    CHECK(session.SpellSearches.size() == 2);
    CHECK(session.QuestInspects == std::vector<uint32>{ 176 });
    CHECK(session.SpellInspects == std::vector<uint32>{ 133 });
    CHECK(session.Submitted.size() == 1);
    CHECK(session.Events.size() == 1);

    session.Sent.clear();
    channel.Receive("v1|10|1/1|SPELLSEARCH|q=Feuerball", Start + std::chrono::milliseconds(500));
    CHECK(session.Sent == std::vector<std::string>{ "v1|10|1/1|OK|count=0" });
}

TEST_CASE("Security: QUESTSEARCH, SPELLSEARCH, INSPECTNEAR and INSPECT kind=quest/spell refused with permission_denied or invalid take no search token", "[admin][addon][security]")
{
    FakeSession session = Gm();
    session.Granted.erase(rbac::RBAC_PERM_ADMIN_CONTENT_VIEW);
    Channel channel(session);

    for (uint16 id = 1; id <= 4; ++id)
    {
        channel.Receive("v1|" + std::to_string(id) + "|1/1|QUESTSEARCH|q=Hogger", Start);
        channel.Receive("v1|" + std::to_string(id) + "|1/1|INSPECTNEAR|radius=30", Start);
        channel.Receive("v1|" + std::to_string(id) + "|1/1|INSPECT|kind=spell;id=133", Start);
    }
    session.Granted.insert(rbac::RBAC_PERM_ADMIN_CONTENT_VIEW);
    for (uint16 id = 5; id <= 8; ++id)
    {
        channel.Receive("v1|" + std::to_string(id) + "|1/1|SPELLSEARCH|q=ab", Start);
        channel.Receive("v1|" + std::to_string(id) + "|1/1|INSPECTNEAR|radius=0", Start);
        channel.Receive("v1|" + std::to_string(id) + "|1/1|INSPECT|kind=quest;id=0", Start);
    }
    for (uint16 id = 11; id <= 18; ++id)
        channel.Receive("v1|" + std::to_string(id) + "|1/1|QUESTSEARCH|q=Hogger", Start);

    CHECK(session.QuestSearches.size() == SearchBurst);
    CHECK(session.Sent.back() == "v1|18|1/1|OK|count=0");
}

TEST_CASE("Security: QUESTSEARCH, SPELLSEARCH and INSPECTNEAR answers are not stored, so a retried GIVEITEM gets its stored answer and is not run twice", "[admin][addon][security]")
{
    using namespace Trinity::Admin;
    FakeSession session = Granter();
    Channel channel(session);

    channel.Receive("v1|1|1/1|GIVEITEM|name=Thrall;item=19019;count=1;reason=Ersatz", Start);
    session.Answer(0, GiveItemResponse{ .Delivery = ItemDelivery::Bags, .Online = true, .CountInBags = 1, .CountMailed = 0 });
    channel.Update(Start);
    REQUIRE(session.Sent == std::vector<std::string>{ "v1|1|1/1|OK|name=Thrall;item=19019;count=1;bags=1;mailed=0" });

    std::size_t const nearby = 6;
    for (uint16 id = 2; id < 2 + RememberedAnswers; ++id)
    {
        Clock::time_point const at = Start + std::chrono::seconds(id);
        if (id % 3 == 0)
            channel.Receive("v1|" + std::to_string(id) + "|1/1|QUESTSEARCH|q=Hogger", at);
        else if (id % 3 == 1)
            channel.Receive("v1|" + std::to_string(id) + "|1/1|SPELLSEARCH|q=Feuerball", at);
        else
        {
            channel.Receive("v1|" + std::to_string(id) + "|1/1|INSPECTNEAR|radius=30", at);
            session.Answer(session.Submitted.size() - 1, ListSpawnsNearResponse{});
            channel.Update(at);
        }
    }
    CHECK(session.QuestSearches.size() + session.SpellSearches.size() + (session.Submitted.size() - 1) == RememberedAnswers);
    CHECK(session.Submitted.size() - 1 == nearby);

    session.Sent.clear();
    channel.Receive("v1|1|1/1|GIVEITEM|name=Thrall;item=19019;count=1;reason=Ersatz", Start + std::chrono::seconds(25));

    CHECK(session.Submitted.size() == 1 + nearby);
    CHECK(session.Sent == std::vector<std::string>{ "v1|1|1/1|OK|name=Thrall;item=19019;count=1;bags=1;mailed=0" });
}

TEST_CASE("A repeated QUESTSEARCH, SPELLSEARCH or INSPECT kind=quest is run again and answers the current state", "[admin][addon]")
{
    FakeSession session = Gm();
    Channel channel(session);

    channel.Receive("v1|30|1/1|QUESTSEARCH|q=Hogger", Start);
    channel.Receive("v1|31|1/1|INSPECT|kind=quest;id=176", Start);
    session.Quests = { { .Entry = 176, .Level = 10, .Name = "Gesucht: Hogger" } };
    session.Quest = WantedHogger();
    channel.Receive("v1|30|1/1|QUESTSEARCH|q=Hogger", Start + std::chrono::seconds(1));
    channel.Receive("v1|31|1/1|INSPECT|kind=quest;id=176", Start + std::chrono::seconds(1));
    channel.Receive("v1|32|1/1|SPELLSEARCH|q=Feuerball", Start + std::chrono::seconds(1));
    channel.Receive("v1|32|1/1|SPELLSEARCH|q=Feuerball", Start + std::chrono::seconds(1));

    CHECK(session.QuestSearches.size() == 2);
    CHECK(session.QuestInspects.size() == 2);
    CHECK(session.SpellSearches.size() == 2);
    REQUIRE(session.Sent.size() == 6);
    CHECK(session.Sent[0] == "v1|30|1/1|OK|count=0");
    CHECK(session.Sent[1] == "v1|31|1/1|ERR|code=quest_not_found");
    CHECK(session.Sent[2] == "v1|30|1/1|OK|count=1;q1=176,10,Gesucht: Hogger");
    CHECK(session.Sent[3].starts_with("v1|31|1/1|OK|kind=quest;entry=176;"));
}

TEST_CASE("Security: INSPECT kind=quest or spell without exactly an id of 1 to 4294967295 is answered with invalid and reads nothing", "[admin][addon][security]")
{
    for (std::string_view payload : { "kind=quest", "kind=spell", "kind=quest;id=", "kind=quest;id=0", "kind=spell;id=-1", "kind=spell;id=+5",
        "kind=quest;id=4294967296", "kind=quest;id=1e3", "kind=quest;id= 176", "kind=quest;id=176;x=1", "kind=spell;entry=133", "id=176",
        "kind=creature;id=299", "kind=gameobject;id=1731", "kind=Quest;id=176", "kind=item;id=19019" })
    {
        INFO(payload);
        FakeSession session = Gm();
        session.Quest = WantedHogger();
        session.Spell = Fireball();
        session.Inspected = YoungWolf();
        Channel channel(session);

        channel.Receive("v1|40|1/1|INSPECT|" + std::string(payload), Start);

        CHECK(session.QuestInspects.empty());
        CHECK(session.SpellInspects.empty());
        CHECK(session.Inspects.empty());
        CHECK(session.Events.empty());
        CHECK(session.Sent == std::vector<std::string>{ "v1|40|1/1|ERR|code=invalid" });
    }

    FakeSession session = Gm();
    Channel channel(session);
    channel.Receive("v1|41|1/1|INSPECT|kind=spell;id=4294967295", Start);
    CHECK(session.SpellInspects == std::vector<uint32>{ 4294967295u });
}

TEST_CASE("INSPECT kind=quest or spell without ADMIN_CONTENT_VIEW is answered with permission_denied and perm 1117 and reads nothing", "[admin][addon][security]")
{
    FakeSession session = Gm();
    session.Granted.erase(rbac::RBAC_PERM_ADMIN_CONTENT_VIEW);
    session.Quest = WantedHogger();
    session.Spell = Fireball();
    Channel channel(session);

    channel.Receive("v1|42|1/1|INSPECT|kind=quest;id=176", Start);
    channel.Receive("v1|43|1/1|INSPECT|kind=spell;id=133", Start);

    CHECK(session.QuestInspects.empty());
    CHECK(session.SpellInspects.empty());
    CHECK(session.Events.empty());
    CHECK(session.Sent == std::vector<std::string>{ "v1|42|1/1|ERR|code=permission_denied;perm=1117",
        "v1|43|1/1|ERR|code=permission_denied;perm=1117" });
}

TEST_CASE("INSPECT of an unknown quest or spell is answered with quest_not_found or spell_not_found and tells the Admin API nothing", "[admin][addon]")
{
    FakeSession session = Gm();
    Channel channel(session);

    channel.Receive("v1|44|1/1|INSPECT|kind=quest;id=999999", Start);
    channel.Receive("v1|45|1/1|INSPECT|kind=spell;id=999999", Start);

    CHECK(session.QuestInspects == std::vector<uint32>{ 999999 });
    CHECK(session.SpellInspects == std::vector<uint32>{ 999999 });
    CHECK(session.Events.empty());
    CHECK(session.Sent == std::vector<std::string>{ "v1|44|1/1|ERR|code=quest_not_found", "v1|45|1/1|ERR|code=spell_not_found" });
}

TEST_CASE("INSPECT kind=quest answers the quest and tells the Admin API who inspected it as INSPECT_KIND_QUEST with the quest id", "[admin][addon]")
{
    FakeSession session = Gm();
    session.Quest = WantedHogger();
    Channel channel(session);

    channel.Receive("v1|62|1/1|INSPECT|kind=quest;id=176", Start);

    CHECK(session.QuestInspects == std::vector<uint32>{ 176 });
    CHECK(session.Sent == VectorFrames("ok_inspect_quest"));
    REQUIRE(session.Events.size() == 1);
    auto const* inspected = std::get_if<Trinity::Admin::AddonEntityInspectedEvent>(&session.Events[0]);
    REQUIRE(inspected);
    CHECK(inspected->BattlenetAccountId == 3);
    CHECK(inspected->GameAccountId == 5);
    CHECK(inspected->ViewerGuid == 9);
    CHECK(inspected->Kind == Trinity::Admin::InspectKind::Quest);
    CHECK(inspected->Entry == 176);
}

TEST_CASE("INSPECT kind=spell answers the spell and publishes no event", "[admin][addon]")
{
    FakeSession session = Gm();
    session.Spell = Fireball();
    Channel channel(session);

    channel.Receive("v1|63|1/1|INSPECT|kind=spell;id=133", Start);

    CHECK(session.SpellInspects == std::vector<uint32>{ 133 });
    CHECK(session.Sent == VectorFrames("ok_inspect_spell"));
    CHECK(session.Events.empty());
}

TEST_CASE("Security: an INSPECT kind=spell answer that does not fit into 32 parts leaves out trailing f fields until it fits and is never too_large", "[admin][addon][security]")
{
    InspectedSpell spell = Fireball();
    for (SpellInfoField& field : spell.Fields)
        field.Value = std::string(800, 'v');
    FakeSession session = Gm();
    session.Spell = spell;
    Channel channel(session);

    channel.Receive("v1|63|1/1|INSPECT|kind=spell;id=133", Start);

    REQUIRE(session.Sent.size() > 1);
    CHECK(session.Sent.size() <= MaxParts);
    CHECK(session.Sent[0].starts_with("v1|63|1/"));
    Fields const fields = Reassembled(session.Sent);
    std::size_t shown = 0;
    while (FindField(fields, "f" + std::to_string(shown + 1)))
        ++shown;
    CHECK(shown > 0);
    CHECK(shown < 10);
    std::string const first = "castTimeMs,classic,classic_spell_info," + std::string(800, 'v');
    CHECK(FindField(fields, "f1") == std::string_view(first));
    CHECK(FindField(fields, "charges") == std::string_view("1,2,9000"));
    CHECK(Encode(InspectSpellMessage(63, spell, shown)).has_value());
    CHECK_FALSE(Encode(InspectSpellMessage(63, spell, shown + 1)).has_value());
    CHECK(session.Events.empty());
}

TEST_CASE("Security: an INSPECT kind=quest answer that does not fit into 32 parts leaves out trailing o fields until it fits and keeps the total instead of too_large", "[admin][addon][security]")
{
    InspectedQuest quest = WantedHogger();
    quest.TimerSeconds = 95;
    for (uint32 objective = 3; objective <= 12; ++objective)
        quest.Objectives.push_back({ .ObjectiveId = objective, .StorageIndex = int8(objective - 1), .Amount = 1,
            .Description = std::string(900, 'd') });
    FakeSession session = Gm();
    session.Quest = quest;
    Channel channel(session);

    channel.Receive("v1|62|1/1|INSPECT|kind=quest;id=176", Start);

    REQUIRE(session.Sent.size() > 1);
    CHECK(session.Sent.size() <= MaxParts);
    CHECK(session.Sent[0].starts_with("v1|62|1/"));
    Fields const fields = Reassembled(session.Sent);
    std::size_t shown = 0;
    while (FindField(fields, "o" + std::to_string(shown + 1)))
        ++shown;
    CHECK(shown > 2);
    CHECK(shown < 12);
    CHECK(FindField(fields, "objectives") == std::string_view("12"));
    CHECK(FindField(fields, "timer") == std::string_view("95"));
    CHECK(FindField(fields, "o1") == std::string_view("0,1,Hoggers Klaue"));
    CHECK(Encode(InspectQuestMessage(62, quest, shown)).has_value());
    CHECK_FALSE(Encode(InspectQuestMessage(62, quest, shown + 1)).has_value());
    CHECK(session.Events.size() == 1);
}

TEST_CASE("INSPECTINFO for a quest names kind quest and the quest id as entry", "[admin][addon]")
{
    Optional<std::vector<std::string>> frames = Encode(InspectInfoMessage({ .ViewerGuid = 9, .Kind = Trinity::Admin::InspectKind::Quest,
        .Entry = 176, .MatrixRows = 1, .FindingsKnown = true, .Findings = 0, .OpenFindings = 0 }));

    REQUIRE(frames.has_value());
    CHECK(*frames == std::vector<std::string>{ "v1|0|1/1|INSPECTINFO|kind=quest;entry=176;rows=1;findings=0;open=0" });
}

TEST_CASE("INSPECTNEAR needs ADMIN_CONTENT_VIEW, not ADMIN_WORLD_SPAWN, and a radius of 1 to 250 yards as its only field", "[admin][addon][security]")
{
    FakeSession denied = Spawner();
    denied.Granted.erase(rbac::RBAC_PERM_ADMIN_CONTENT_VIEW);
    Channel deniedChannel(denied);
    deniedChannel.Receive("v1|1|1/1|INSPECTNEAR|radius=30", Start);
    CHECK(denied.Submitted.empty());
    CHECK(denied.Sent == std::vector<std::string>{ "v1|1|1/1|ERR|code=permission_denied;perm=1117" });

    FakeSession session = Gm();
    Channel channel(session);
    for (std::string_view payload : { "radius=0", "radius=251", "radius=-5", "radius=2.5", "radius=", "radius=30;kind=c", "" })
        channel.Receive("v1|2|1/1|INSPECTNEAR|" + std::string(payload), Start);

    CHECK(session.Submitted.empty());
    REQUIRE(session.Sent.size() == 7);
    for (std::string const& sent : session.Sent)
        CHECK(sent == "v1|2|1/1|ERR|code=invalid");
}

TEST_CASE("INSPECTNEAR lists creature and gameobject spawns around the sender nearest first with c or g in front", "[admin][addon]")
{
    using namespace Trinity::Admin;

    FakeSession session = Gm();
    session.Here = Location{ .MapId = 0, .InstanceId = 0, .X = -9000.0f, .Y = -80.0f, .Z = 88.0f };
    Channel channel(session);

    channel.Receive("v1|64|1/1|INSPECTNEAR|radius=30", Start);
    REQUIRE(session.Submitted.size() == 1);
    ListSpawnsNearRequest const& list = session.Submitted[0].ListSpawnsNear;
    CHECK(session.Submitted[0].Op == Operation::ListSpawnsNear);
    CHECK(list.MapId == 0);
    CHECK(list.PositionX == -9000.0f);
    CHECK(list.Radius == 30.0f);
    CHECK(list.Kind == SpawnKind::Unspecified);
    CHECK(list.Limit == 20);
    CHECK(list.Entry == 0);

    session.Answer(0, ListSpawnsNearResponse{ .Spawns = {
        { .Kind = SpawnKind::Creature, .Entry = 448, .Name = "Hogger", .Persistent = true, .SpawnId = 3110567,
            .Guid = "Creature-0-1-0-12-448-0000000017", .InWorld = true, .Distance = 4.2f, .State = LiveState::Alive },
        { .Kind = SpawnKind::GameObject, .Entry = 1731, .Name = "Kupferader, Ader", .Persistent = true, .SpawnId = 5021,
            .Guid = "GameObject-0-1-0-12-1731-0000000384", .InWorld = true, .Distance = 9.8f, .State = LiveState::Alive } },
        .TotalFound = 2 });
    channel.Update(Start);

    CHECK(session.Events.empty());
    CHECK(session.Sent == VectorFrames("inspectnear_answer"));
}

TEST_CASE("INSPECTNEAR sends more=1 when ListSpawnsNear cut the list at 20 spawns", "[admin][addon]")
{
    using namespace Trinity::Admin;

    FakeSession session = Gm();
    Channel channel(session);

    channel.Receive("v1|65|1/1|INSPECTNEAR|radius=250", Start);
    ListSpawnsNearResponse response{ .TotalFound = 21, .Truncated = true };
    for (uint32 i = 0; i < 20; ++i)
        response.Spawns.push_back({ .Kind = i % 2 ? SpawnKind::GameObject : SpawnKind::Creature, .Entry = 100 + i, .Name = "N",
            .Persistent = true, .SpawnId = 1 + i, .Distance = float(i), .State = LiveState::Alive });
    session.Answer(0, response);
    channel.Update(Start);

    Fields const fields = Reassembled(session.Sent);
    CHECK(FindField(fields, "count") == std::string_view("20"));
    CHECK(FindField(fields, "more") == std::string_view("1"));
    CHECK(FindField(fields, "s1") == std::string_view("c,1,,100,0.0,alive,N"));
    CHECK(FindField(fields, "s2") == std::string_view("g,2,,101,1.0,alive,N"));
    CHECK(FindField(fields, "s20") == std::string_view("g,20,,119,19.0,alive,N"));
}

namespace
{
FakeSession TicketHandler()
{
    FakeSession session = Gm();
    session.Granted.insert(rbac::RBAC_PERM_ADMIN_TICKETS);
    return session;
}

Trinity::Admin::AddonTicketRequestedEvent const& TicketEvent(FakeSession const& session, std::size_t index)
{
    REQUIRE(session.Events.size() > index);
    Trinity::Admin::AddonTicketRequestedEvent const* event = std::get_if<Trinity::Admin::AddonTicketRequestedEvent>(&session.Events[index]);
    REQUIRE(event);
    return *event;
}

Message TicketAnswer(uint32 messageId, std::string error, std::vector<Trinity::Admin::AddonField> fields)
{
    return TicketAnswerMessage({ .ViewerGuid = 9, .MessageId = messageId, .Error = std::move(error), .Fields = std::move(fields) });
}
}

TEST_CASE("TICKETS, TICKETTAKE, TICKETGOTO and TICKETCLOSE are published as addon_ticket_requested and wait for the admin-server", "[admin][addon]")
{
    using Trinity::Admin::AddonTicketAction;

    FakeSession session = TicketHandler();
    Channel channel(session);

    channel.Receive(VectorFrames("tickets_request").at(0), Start);
    channel.Receive("v1|71|1/1|TICKETTAKE|id=41", Start);
    channel.Receive("v1|72|1/1|TICKETGOTO|id=4294967295", Start);
    channel.Receive("v1|73|1/1|TICKETCLOSE|id=1", Start);
    channel.Update(Start + std::chrono::seconds(9));

    CHECK(session.Sent.empty());
    CHECK(session.Submitted.empty());
    REQUIRE(session.Events.size() == 4);
    Trinity::Admin::AddonTicketRequestedEvent const& list = TicketEvent(session, 0);
    CHECK(list.BattlenetAccountId == 3);
    CHECK(list.GameAccountId == 5);
    CHECK(list.ViewerGuid == 9);
    CHECK(list.Action == AddonTicketAction::List);
    CHECK(list.TicketId == 0);
    CHECK(list.MessageId == 70);
    CHECK(TicketEvent(session, 1).Action == AddonTicketAction::Take);
    CHECK(TicketEvent(session, 1).TicketId == 41);
    CHECK(TicketEvent(session, 1).MessageId == 71);
    CHECK(TicketEvent(session, 2).Action == AddonTicketAction::Goto);
    CHECK(TicketEvent(session, 2).TicketId == 4294967295u);
    CHECK(TicketEvent(session, 3).Action == AddonTicketAction::Close);
    CHECK(TicketEvent(session, 3).TicketId == 1);
}

TEST_CASE("Security: ticket operations need ADMIN_TICKETS, exactly their fields and an audit stream, and publish nothing otherwise", "[admin][addon][security]")
{
    FakeSession denied = Gm();
    Channel deniedChannel(denied);
    deniedChannel.Receive("v1|1|1/1|TICKETS|", Start);
    deniedChannel.Receive("v1|2|1/1|TICKETTAKE|id=41", Start);
    CHECK(denied.Events.empty());
    CHECK(denied.Sent == std::vector<std::string>{ "v1|1|1/1|ERR|code=permission_denied;perm=1113", "v1|2|1/1|ERR|code=permission_denied;perm=1113" });

    FakeSession session = TicketHandler();
    Channel channel(session);
    std::vector<std::string> const invalid = { "TICKETS|id=1", "TICKETTAKE|", "TICKETTAKE|id=0", "TICKETTAKE|id=4294967296", "TICKETTAKE|id=-1",
        "TICKETTAKE|id=+1", "TICKETTAKE|id=1.0", "TICKETTAKE|id= 1", "TICKETTAKE|id=", "TICKETGOTO|id=1;x=2", "TICKETCLOSE|ticket=1",
        "TICKETCLOSE|id=12345678901" };
    uint16 id = 10;
    for (std::string const& request : invalid)
        channel.Receive("v1|" + std::to_string(id++) + "|1/1|" + request, Start);
    CHECK(session.Events.empty());
    REQUIRE(session.Sent.size() == invalid.size());
    for (std::size_t i = 0; i < invalid.size(); ++i)
        CHECK(session.Sent[i] == "v1|" + std::to_string(10 + i) + "|1/1|ERR|code=invalid");

    FakeSession unaudited = TicketHandler();
    unaudited.Audit = false;
    Channel unauditedChannel(unaudited);
    unauditedChannel.Receive("v1|3|1/1|TICKETS|", Start);
    unauditedChannel.Receive("v1|4|1/1|TICKETCLOSE|id=41", Start);
    CHECK(unaudited.Events.empty());
    CHECK(unaudited.Sent == std::vector<std::string>{ "v1|3|1/1|ERR|code=unavailable", "v1|4|1/1|ERR|code=unavailable" });
}

TEST_CASE("Security: ticket requests share the search bucket of 8 and 2 per second, and one over it is rate_limited and publishes nothing", "[admin][addon][security]")
{
    FakeSession session = TicketHandler();
    Channel channel(session);

    for (uint16 id = 1; id <= 10; ++id)
        channel.Receive("v1|" + std::to_string(id) + "|1/1|TICKETTAKE|id=" + std::to_string(id), Start);
    CHECK(session.Events.size() == SearchBurst);
    CHECK(session.Sent == std::vector<std::string>{ "v1|9|1/1|ERR|code=rate_limited", "v1|10|1/1|ERR|code=rate_limited" });

    channel.Receive("v1|11|1/1|TICKETS|", Start + std::chrono::milliseconds(499));
    CHECK(session.Sent.back() == "v1|11|1/1|ERR|code=rate_limited");
    channel.Receive("v1|12|1/1|TICKETGOTO|id=4", Start + std::chrono::milliseconds(500));
    CHECK(session.Events.size() == SearchBurst + 1);
    CHECK(session.Sent.size() == 3);

    channel.Receive("v1|13|1/1|QUESTSEARCH|q=Donnerzorn", Start + std::chrono::milliseconds(500));
    CHECK(session.Sent.back() == "v1|13|1/1|ERR|code=rate_limited");
}

TEST_CASE("The admin-server's answer to a pending ticket request is sent with the request's id, and only once", "[admin][addon]")
{
    FakeSession session = TicketHandler();
    Channel channel(session);
    channel.Receive("v1|1|1/1|HELLO|addon=0.1.0;proto=1", Start);
    session.Sent.clear();

    channel.Receive("v1|70|1/1|TICKETS|", Start);
    channel.Receive("v1|71|1/1|TICKETTAKE|id=41", Start);

    CHECK(channel.AnswerTicket(TicketAnswer(70, "", { { "count", "2" },
        { "t1", "41,open,stuck,1796022000,,Thrall,Hänge fest, bitte helfen" },
        { "t2", "38,answered,bug,1796000000,Ana,,Quest 176: Ziel fehlt, Belohnung auch" } }), Start + std::chrono::seconds(1)) == TicketAnswerOutcome::Sent);
    CHECK(channel.AnswerTicket(TicketAnswer(71, "ticket_closed", {}), Start + std::chrono::seconds(1)) == TicketAnswerOutcome::Sent);
    CHECK(channel.AnswerTicket(TicketAnswer(71, "", { { "id", "41" } }), Start + std::chrono::seconds(2)) == TicketAnswerOutcome::NotPending);
    CHECK(channel.AnswerTicket(TicketAnswer(99, "", {}), Start + std::chrono::seconds(2)) == TicketAnswerOutcome::NotPending);
    channel.Update(Start + std::chrono::seconds(20));

    std::vector<std::string> expected = VectorFrames("tickets_answer");
    expected.push_back("v1|71|1/1|ERR|code=ticket_closed");
    CHECK(session.Sent == expected);
}

TEST_CASE("A ticket request that the admin-server does not answer within 10 seconds is answered unavailable, and a late answer is not pending", "[admin][addon]")
{
    FakeSession session = TicketHandler();
    Channel channel(session);
    channel.Receive("v1|1|1/1|HELLO|addon=0.1.0;proto=1", Start);
    session.Sent.clear();

    channel.Receive("v1|72|1/1|TICKETGOTO|id=41", Start);
    channel.Update(Start + std::chrono::milliseconds(9999));
    CHECK(session.Sent.empty());
    channel.Update(Start + std::chrono::seconds(10));
    CHECK(session.Sent == std::vector<std::string>{ "v1|72|1/1|ERR|code=unavailable" });

    CHECK(channel.AnswerTicket(TicketAnswer(72, "", { { "id", "41" }, { "map", "0" }, { "x", "1.0" }, { "y", "2.0" }, { "z", "3.0" } }),
        Start + std::chrono::seconds(11)) == TicketAnswerOutcome::NotPending);
    CHECK(session.Sent.size() == 1);
}

TEST_CASE("An answer to a ticket request reaches only a session that completed HELLO and still holds ADMIN_ADDON_USE", "[admin][addon][security]")
{
    FakeSession session = TicketHandler();
    Channel channel(session);

    channel.Receive("v1|70|1/1|TICKETS|", Start);
    CHECK(channel.AnswerTicket(TicketAnswer(70, "", { { "count", "0" } }), Start) == TicketAnswerOutcome::NotConnected);
    channel.Receive("v1|1|1/1|HELLO|addon=0.1.0;proto=1", Start);
    session.Granted.erase(rbac::RBAC_PERM_ADMIN_ADDON_USE);
    CHECK(channel.AnswerTicket(TicketAnswer(70, "", { { "count", "0" } }), Start) == TicketAnswerOutcome::NotConnected);
    session.Granted.insert(rbac::RBAC_PERM_ADMIN_ADDON_USE);
    CHECK(channel.AnswerTicket(TicketAnswer(70, "", { { "count", "0" } }), Start) == TicketAnswerOutcome::Sent);
    CHECK(session.Sent.back() == "v1|70|1/1|OK|count=0");
}

TEST_CASE("Security: a repeat of a pending ticket request is dropped; answers to TICKETTAKE, TICKETGOTO and TICKETCLOSE are stored, TICKETS lists again", "[admin][addon][security]")
{
    FakeSession session = TicketHandler();
    Channel channel(session);
    channel.Receive("v1|1|1/1|HELLO|addon=0.1.0;proto=1", Start);
    session.Sent.clear();

    channel.Receive("v1|71|1/1|TICKETTAKE|id=41", Start);
    channel.Receive("v1|71|1/1|TICKETTAKE|id=41", Start + std::chrono::seconds(1));
    channel.Receive("v1|70|1/1|TICKETS|", Start);
    channel.Receive("v1|70|1/1|TICKETS|", Start + std::chrono::seconds(1));
    CHECK(session.Events.size() == 2);
    CHECK(session.Sent.empty());

    REQUIRE(channel.AnswerTicket(TicketAnswer(71, "", { { "id", "41" }, { "status", "open" }, { "assignee", "Ana" } }), Start + std::chrono::seconds(2))
        == TicketAnswerOutcome::Sent);
    REQUIRE(channel.AnswerTicket(TicketAnswer(70, "", { { "count", "0" } }), Start + std::chrono::seconds(2)) == TicketAnswerOutcome::Sent);
    channel.Receive("v1|71|1/1|TICKETTAKE|id=41", Start + std::chrono::seconds(3));
    channel.Receive("v1|70|1/1|TICKETS|", Start + std::chrono::seconds(3));

    CHECK(session.Sent == std::vector<std::string>{ "v1|71|1/1|OK|id=41;status=open;assignee=Ana", "v1|70|1/1|OK|count=0",
        "v1|71|1/1|OK|id=41;status=open;assignee=Ana" });
    REQUIRE(session.Events.size() == 3);
    CHECK(TicketEvent(session, 2).Action == Trinity::Admin::AddonTicketAction::List);
}

TEST_CASE("Security: a ticket request reusing the id of another pending ticket request is invalid, so an answer reaches only the request it was meant for", "[admin][addon][security]")
{
    FakeSession session = TicketHandler();
    Channel channel(session);
    channel.Receive("v1|1|1/1|HELLO|addon=0.1.0;proto=1", Start);
    session.Sent.clear();

    channel.Receive("v1|70|1/1|TICKETTAKE|id=41", Start);
    channel.Receive("v1|70|1/1|TICKETCLOSE|id=41", Start);
    channel.Receive("v1|70|1/1|TICKETTAKE|id=42", Start);
    channel.Receive("v1|70|1/1|TICKETS|", Start);
    REQUIRE(session.Events.size() == 1);
    CHECK(TicketEvent(session, 0).Action == Trinity::Admin::AddonTicketAction::Take);
    CHECK(session.Sent == std::vector<std::string>{ "v1|70|1/1|ERR|code=invalid", "v1|70|1/1|ERR|code=invalid",
        "v1|70|1/1|ERR|code=invalid" });

    REQUIRE(channel.AnswerTicket(TicketAnswer(70, "", { { "id", "41" }, { "status", "open" }, { "assignee", "Ana" } }), Start)
        == TicketAnswerOutcome::Sent);
    CHECK(session.Sent.back() == "v1|70|1/1|OK|id=41;status=open;assignee=Ana");
    CHECK(channel.AnswerTicket(TicketAnswer(70, "", { { "id", "41" }, { "status", "closed" } }), Start) == TicketAnswerOutcome::NotPending);

    channel.Receive("v1|70|1/1|TICKETGOTO|id=41", Start + std::chrono::seconds(1));
    CHECK(session.Events.size() == 2);
}

TEST_CASE("Security: an answer to a ticket request whose sender lost ADMIN_TICKETS while it waited is permission_denied and lists nothing", "[admin][addon][security]")
{
    FakeSession session = TicketHandler();
    Channel channel(session);
    channel.Receive("v1|1|1/1|HELLO|addon=0.1.0;proto=1", Start);
    session.Sent.clear();

    channel.Receive("v1|70|1/1|TICKETS|", Start);
    session.Granted.erase(rbac::RBAC_PERM_ADMIN_TICKETS);
    CHECK(channel.AnswerTicket(TicketAnswer(70, "", { { "count", "1" }, { "t1", "41,open,stuck,1796022000,,Thrall,Hilfe" } }), Start)
        == TicketAnswerOutcome::Sent);
    CHECK(session.Sent == std::vector<std::string>{ "v1|70|1/1|ERR|code=permission_denied;perm=1113" });
    CHECK(channel.AnswerTicket(TicketAnswer(70, "", { { "count", "0" } }), Start) == TicketAnswerOutcome::NotPending);
}

TEST_CASE("An answer that the encoder cannot fit is answered too_large", "[admin][addon]")
{
    FakeSession session = TicketHandler();
    Channel channel(session);
    channel.Receive("v1|1|1/1|HELLO|addon=0.1.0;proto=1", Start);
    session.Sent.clear();

    channel.Receive("v1|70|1/1|TICKETS|", Start);
    std::vector<Trinity::Admin::AddonField> fields;
    for (int i = 1; i <= 40; ++i)
        fields.push_back({ "t" + std::to_string(i), std::string(200, 'x') });
    CHECK(channel.AnswerTicket(TicketAnswer(70, "", std::move(fields)), Start) == TicketAnswerOutcome::Sent);
    CHECK(session.Sent == std::vector<std::string>{ "v1|70|1/1|ERR|code=too_large" });
}

TEST_CASE("TICKETNEW is a server message with id 0: id, category, the character when there is one and the subject cut to 60 bytes", "[admin][addon]")
{
    Optional<std::vector<std::string>> frames = Encode(TicketNewMessage({ .Id = 42, .Category = "player", .Subject = "Spieler beleidigt; bitte prüfen",
        .CharacterGuid = 42, .CharacterName = "Thrall" }));
    REQUIRE(frames.has_value());
    CHECK(*frames == VectorFrames("ticketnew"));

    Message const anonymous = TicketNewMessage({ .Id = 7, .Category = "account", .Subject = std::string(59, 'a') + "ü" + "b" });
    CHECK(anonymous.Id == 0);
    CHECK(anonymous.Op == "TICKETNEW");
    CHECK(anonymous.Payload == Fields{ { "id", "7" }, { "category", "account" }, { "subject", std::string(59, 'a') } });

    Message const exact = TicketNewMessage({ .Id = 8, .Category = "bug", .Subject = std::string(60, 's') + "t" });
    CHECK(FindField(exact.Payload, "subject") == std::string_view(std::string(60, 's')));
}

TEST_CASE("TICKETNEW reaches only a session that completed HELLO and holds ADMIN_ADDON_USE and ADMIN_TICKETS", "[admin][addon][security]")
{
    Message const created = TicketNewMessage({ .Id = 42, .Category = "bug", .Subject = "Hilfe" });

    FakeSession session = TicketHandler();
    Channel channel(session);
    CHECK_FALSE(channel.Push(created, rbac::RBAC_PERM_ADMIN_TICKETS));
    channel.Receive("v1|1|1/1|HELLO|addon=0.1.0;proto=1", Start);
    CHECK(channel.Push(created, rbac::RBAC_PERM_ADMIN_TICKETS));
    session.Granted.erase(rbac::RBAC_PERM_ADMIN_TICKETS);
    CHECK_FALSE(channel.Push(created, rbac::RBAC_PERM_ADMIN_TICKETS));

    CHECK(session.Sent.size() == 2);
    CHECK(session.Sent[1] == "v1|0|1/1|TICKETNEW|id=42;category=bug;subject=Hilfe");
}
