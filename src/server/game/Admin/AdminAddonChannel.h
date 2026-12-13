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

#ifndef TRINITYCORE_ADMIN_ADDON_CHANNEL_H
#define TRINITYCORE_ADMIN_ADDON_CHANNEL_H

#include "AdminAddonProtocol.h"
#include "AdminApi.h"
#include "AsyncCallbackProcessor.h"
#include "ObjectGuid.h"
#include "QueryCallback.h"
#include "SharedDefines.h"
#include <algorithm>
#include <deque>
#include <functional>
#include <future>
#include <limits>
#include <memory>
#include <set>
#include <variant>

class Player;
class WorldSession;

namespace Trinity::Admin::Addon
{
constexpr uint64 RateLimitBurst = 40;
constexpr uint64 RateLimitPerSecond = 20;
constexpr uint64 MicrosPerToken = 1000000;
constexpr std::size_t RememberedAnswers = 16;
constexpr std::chrono::seconds RepeatWindow{ 30 };
constexpr std::size_t MaxReasonBytes = 255;
constexpr std::size_t MaxListedReasonBytes = 80;
constexpr std::size_t ListedBans = 5;
constexpr std::size_t ListedMutes = 3;
constexpr uint32 MaxBanMinutes = std::numeric_limits<uint32>::max() / 60;
constexpr std::size_t MinSearchQueryBytes = 3;
constexpr std::size_t MaxSearchQueryBytes = 64;
constexpr std::size_t MaxSearchHits = 20;
constexpr uint64 SearchBurst = 8;
constexpr uint64 SearchPerSecond = 2;
constexpr std::size_t MaxNearbySpawns = 20;
constexpr uint32 MaxNearbyRadius = 250;
constexpr float InspectGameObjectRange = 30.0f;
constexpr std::size_t MaxPanelUrlBytes = 128;
constexpr std::chrono::seconds TicketAnswerTimeout{ 10 };
constexpr std::size_t MaxTicketSubjectBytes = 60;

enum class Route : uint8
{
    PassThrough,
    Drop,
    Channel
};

struct Sender
{
    ObjectGuid Guid;
    std::string_view Name;
    std::string_view Realm;
};

enum class ToolbarOp : uint8
{
    Gm,
    Invis,
    Fly,
    Speed,
    Appear,
    Summon,
    Unstuck
};

struct ToolbarRequest
{
    ToolbarOp Op = ToolbarOp::Gm;
    bool On = false;
    float Rate = 0.0f;
    std::string RateText;
    std::string Name;
};

enum class ToolbarOutcome : uint8
{
    Done,
    NotFound,
    NotOnline,
    HigherSecurity,
    Failed
};

struct ToolbarResult
{
    ToolbarOutcome Outcome = ToolbarOutcome::Failed;
    std::string Name;
};

enum class TargetOp : uint8
{
    CharInfo,
    Kick,
    Mute,
    Ban,
    Goto,
    Summon,
    GiveItem
};

struct TargetRequest
{
    TargetOp Op = TargetOp::CharInfo;
    std::string Name;
    std::string Reason;
    uint32 Minutes = 0;
    BanTarget Ban = BanTarget::Unspecified;
    uint32 ItemId = 0;
    uint32 Count = 0;
};

struct CharacterRef
{
    uint64 Guid = 0;
    std::string Name;
    uint32 AccountId = 0;
};

struct Actor
{
    uint32 GameAccountId = 0;
    uint32 BattlenetAccountId = 0;
    uint64 CharacterGuid = 0;
};

struct BanEntry
{
    bool Account = false;
    int64 Start = 0;
    int64 End = 0;
    bool Active = false;
    std::string By;
    std::string Reason;
};

struct MuteEntry
{
    int64 Start = 0;
    uint32 Minutes = 0;
    std::string By;
    std::string Reason;
};

struct CharacterInfo
{
    std::string Name;
    uint64 Guid = 0;
    uint32 Level = 0;
    uint32 Race = 0;
    uint32 Class = 0;
    bool Online = false;
    uint32 AccountId = 0;
    std::string AccountName;
    std::string BattleTag;
    uint32 Played = 0;
    uint32 LevelPlayed = 0;
    uint64 Money = 0;
    std::string Guild;
    uint32 Zone = 0;
    int64 MuteTime = 0;
    std::string MuteReason;
    std::string MuteBy;
    uint32 BanCount = 0;
    std::vector<BanEntry> Bans;
    uint32 MuteCount = 0;
    std::vector<MuteEntry> Mutes;
    std::string Email;
    std::string LastIp;
    int64 LastLogin = 0;
    bool IpBanned = false;
    std::string IpBanReason;
};

struct SearchQuery
{
    uint32 Entry = 0;
    std::string Text;
    std::wstring Needle;
};

struct ItemHit
{
    uint32 Entry = 0;
    uint32 Quality = 0;
    std::string Name;
};

struct CreatureHit
{
    uint32 Entry = 0;
    uint32 MinLevel = 0;
    uint32 MaxLevel = 0;
    std::string Name;
};

struct QuestHit
{
    uint32 Entry = 0;
    int32 Level = 0;
    std::string Name;
};

struct SpellHit
{
    uint32 Entry = 0;
    std::string Name;
};

struct Location
{
    uint32 MapId = 0;
    uint32 InstanceId = 0;
    float X = 0.0f;
    float Y = 0.0f;
    float Z = 0.0f;
    float Orientation = 0.0f;
    uint32 PhaseId = 0;
};

enum class SpawnPosition : uint8
{
    Self,
    Offset,
    Map
};

struct SpawnPlace
{
    SpawnPosition Position = SpawnPosition::Self;
    float Front = 0.0f;
    float Right = 0.0f;
    uint32 MapId = 0;
    float X = 0.0f;
    float Y = 0.0f;
};

struct DetachedAction
{
    std::future<AdminResponse> Response;
    std::function<AddonActionEvent(AdminResponse const&)> Audit;
};

struct InspectedEntity
{
    SpawnKind Kind = SpawnKind::Unspecified;
    uint64 GuidCounter = 0;
    GetLiveObjectResponse Live;
    std::vector<TemplateField> Template;
    uint32 MinLevel = 0;
    uint32 MaxLevel = 0;
    std::vector<uint32> QuestStarts;
    std::vector<uint32> QuestEnds;
    std::vector<ActiveAura> Auras;
};

enum class QuestProgress : uint8
{
    None,
    Incomplete,
    Complete,
    Failed,
    Rewarded
};

struct InspectedQuest
{
    uint32 Entry = 0;
    std::string Name;
    int32 Level = 0;
    uint32 MinLevel = 0;
    QuestProgress Status = QuestProgress::None;
    Optional<int64> TimerSeconds;
    std::vector<QuestObjectiveProgress> Objectives;
};

struct InspectedSpell
{
    uint32 Entry = 0;
    std::string Name;
    bool Provenance = false;
    std::vector<SpellInfoField> Fields;
    Optional<SpellCooldown> Cooldown;
    int64 CategoryRemainingMs = 0;
    Optional<SpellChargeCooldown> Charges;
};

struct NewTicket
{
    uint32 Id = 0;
    std::string Category;
    std::string Subject;
    uint64 CharacterGuid = 0;
    std::string CharacterName;
};

enum class TicketAnswerOutcome : uint8
{
    Sent,
    NotConnected,
    NotPending
};

struct RestartNotice
{
    uint32 InSeconds = 0;
    bool Restart = false;
    std::string Reason;
    bool Cancel = false;
};

TC_GAME_API Optional<ToolbarOp> ToolbarOpFromName(std::string_view op);

TC_GAME_API std::string_view ToolbarOpName(ToolbarOp op);

TC_GAME_API Optional<ToolbarRequest> ParseToolbarRequest(ToolbarOp op, Fields const& fields);

TC_GAME_API Optional<TargetOp> TargetOpFromName(std::string_view op);

TC_GAME_API std::string_view TargetOpName(TargetOp op);

TC_GAME_API Optional<TargetRequest> ParseTargetRequest(TargetOp op, Fields const& fields);

TC_GAME_API Optional<SearchQuery> ParseSearchQuery(Fields const& fields);

TC_GAME_API bool NameMatches(std::string_view name, SearchQuery const& query);

TC_GAME_API bool IsInspectable(bool ownedByPlayer, bool pet, bool inSenderPhase);

template <typename Hit>
void KeepLowestHit(std::vector<Hit>& hits, Hit hit)
{
    auto byEntry = [](Hit const& left, Hit const& right) { return left.Entry < right.Entry; };
    if (hits.size() <= MaxSearchHits)
    {
        hits.push_back(std::move(hit));
        std::ranges::push_heap(hits, byEntry);
        return;
    }

    if (hit.Entry >= hits.front().Entry)
        return;

    std::ranges::pop_heap(hits, byEntry);
    hits.back() = std::move(hit);
    std::ranges::push_heap(hits, byEntry);
}

TC_GAME_API Message ItemSearchMessage(uint16 id, std::vector<ItemHit> hits);

TC_GAME_API Message CreatureSearchMessage(uint16 id, std::vector<CreatureHit> hits);

TC_GAME_API Message QuestSearchMessage(uint16 id, std::vector<QuestHit> hits);

TC_GAME_API Message SpellSearchMessage(uint16 id, std::vector<SpellHit> hits);

TC_GAME_API Message NearbyMessage(uint16 id, ListSpawnsNearResponse const& response);

TC_GAME_API Message InspectNearMessage(uint16 id, ListSpawnsNearResponse const& response);

TC_GAME_API Optional<std::string> PanelBaseUrl(std::string_view configured);

TC_GAME_API std::pair<float, float> OffsetPoint(Location const& from, float front, float right);

TC_GAME_API Optional<float> OffsetGround(float feetZ, float front, float right, std::function<float(float z, float searchDistance)> const& groundBelow);

TC_GAME_API Location ClickedSpot(Location const& here, SpawnPlace const& place, float z);

TC_GAME_API Message CharInfoMessage(uint16 id, CharacterInfo const& info, bool sensitive, int64 now);

TC_GAME_API Message NotesMessage(AddonNotesRequest const& notes);

TC_GAME_API Message InspectMessage(uint16 id, InspectedEntity const& entity, std::size_t shownAuras = std::numeric_limits<std::size_t>::max());

TC_GAME_API Message InspectQuestMessage(uint16 id, InspectedQuest const& quest, std::size_t shownObjectives = std::numeric_limits<std::size_t>::max());

TC_GAME_API Message InspectSpellMessage(uint16 id, InspectedSpell const& spell, std::size_t shownFields = std::numeric_limits<std::size_t>::max());

TC_GAME_API std::string_view InspectKindName(InspectKind kind);

TC_GAME_API Message InspectInfoMessage(AddonInspectRequest const& inspect);

TC_GAME_API Message TicketAnswerMessage(AddonTicketAnswerRequest const& answer);

TC_GAME_API Message TicketNewMessage(NewTicket const& ticket);

TC_GAME_API ErrorCode RejectionError(Rejection const& rejection);

TC_GAME_API std::string_view PushKindName(AddonPushKind kind);

TC_GAME_API Message PushMessage(AddonPushKind kind, std::string_view text, std::string_view from);

TC_GAME_API Message RestartMessage(RestartNotice const& notice);

TC_GAME_API void BroadcastRestart(RestartNotice const& notice);

TC_GAME_API bool IsWhisperToSelf(ChatMsg type, std::string const& target, Optional<ObjectGuid> const& targetGuid, Sender const& sender);

TC_GAME_API bool IsAdminChannelMessage(std::string_view ruleset, std::string_view prefix);

TC_GAME_API Route RouteAddonMessage(std::string_view ruleset, std::string_view prefix, bool channelEnabled, bool whisperToSelf);

class TC_GAME_API Channel
{
public:
    class Session
    {
    public:
        virtual ~Session() = default;
        virtual bool HasPermission(uint32 permission) = 0;
        virtual std::set<uint32> Permissions() = 0;
        virtual void Send(std::string const& frame) = 0;
        virtual ToolbarResult RunToolbar(ToolbarRequest const& request) = 0;
        virtual Optional<RestartNotice> PendingRestart() = 0;
        virtual Actor Operator() = 0;
        virtual Optional<CharacterRef> FindCharacter(std::string const& name) = 0;
        virtual bool AuditAvailable() = 0;
        virtual std::future<AdminResponse> Submit(AdminRequest const& request) = 0;
        virtual void LoadCharacterInfo(CharacterRef const& character, std::function<void(Optional<CharacterInfo>)> done) = 0;
        virtual uint32 Security() = 0;
        virtual void LoadSecurity(CharacterRef const& character, std::function<void(uint32)> done) = 0;
        virtual void RunUnstuck(ToolbarRequest const& request, std::function<void(ToolbarResult)> done) = 0;
        virtual void Publish(EventKind const& event) = 0;
        virtual int64 Now() = 0;
        virtual void Detach(DetachedAction action) = 0;
        virtual std::vector<ItemHit> FindItems(SearchQuery const& query) = 0;
        virtual std::vector<CreatureHit> FindCreatures(SearchQuery const& query) = 0;
        virtual Optional<Location> Whereabouts() = 0;
        virtual std::variant<Location, ErrorCode> SpawnSpot(SpawnPlace const& place) = 0;
        virtual Optional<uint32> CreatureSpawnMap(uint64 spawnId) = 0;
        virtual bool IsAdminTemporary(ObjectGuid guid) = 0;
        virtual std::variant<InspectedEntity, ErrorCode> Inspect(SpawnKind kind) = 0;
        virtual std::vector<QuestHit> FindQuests(SearchQuery const& query) = 0;
        virtual std::vector<SpellHit> FindSpells(SearchQuery const& query) = 0;
        virtual Optional<InspectedQuest> InspectQuest(uint32 questId) = 0;
        virtual Optional<InspectedSpell> InspectSpell(uint32 spellId) = 0;
        virtual std::string PanelUrl() = 0;
        virtual uint32 RealmId() = 0;
    };

    explicit Channel(Session& session) : _session(session) { }
    ~Channel();

    Channel(Channel const&) = delete;
    Channel& operator=(Channel const&) = delete;

    void Receive(std::string_view frame, Clock::time_point now);
    void Update(Clock::time_point now);

    bool CanPush();
    bool Push(Message const& message);
    bool Push(Message const& message, uint32 permission);
    TicketAnswerOutcome AnswerTicket(Message const& answer, Clock::time_point now);

private:
    bool TakeToken(Clock::time_point now);
    bool Answer(Message const& request, Clock::time_point now);
    void SendError(ErrorCode code, uint16 id);
    void Send(std::vector<std::string> const& frames);
    Optional<Message> Run(Message const& request, Clock::time_point now);
    bool Reply(Message const& request, Message answer, Clock::time_point now);
    Optional<Message> RunTarget(Message const& request, TargetOp op);
    Optional<Message> RunUnstuck(Message const& request, ToolbarRequest const& toolbar);
    Message RunToolbar(Message const& request, ToolbarRequest const& toolbar);
    Message ToolbarAnswer(Message const& request, ToolbarRequest const& toolbar, ToolbarResult const& result);
    Optional<Message> UnstuckLoaded(Message const& request, ToolbarRequest const& toolbar, uint32 targetSecurity);
    Optional<Message> RunTicket(Message const& request, Clock::time_point now);
    template <typename Hit>
    Message RunSearch(Message const& request, Clock::time_point now, uint32 permission,
        std::vector<Hit> (Session::*find)(SearchQuery const&), Message (*answer)(uint16, std::vector<Hit>));
    bool TakeSearchToken(Clock::time_point now);
    Optional<Message> RunNearby(Message const& request, Clock::time_point now);
    Optional<Message> RunInspectNear(Message const& request, Clock::time_point now);
    Optional<Message> ListNearby(Message const& request, Clock::time_point now, uint32 permission, SpawnKind kind,
        Message (*answer)(uint16, ListSpawnsNearResponse const&));
    AdminRequest AdminRequestFor(Message const& request, Actor const& actor);
    Optional<Message> OpenSpawner(Message const& request, std::string_view action, bool parsed);
    Message RefuseSpawner(Message const& request, std::string_view action, std::string parameters, std::string_view reason, ErrorCode code);
    Message DenyPersistent(Message const& request, std::string_view action, std::string parameters, std::string_view reason);
    Optional<Message> RunSpawn(Message const& request, Clock::time_point now);
    Optional<Message> RunMoveSpawn(Message const& request);
    Optional<Message> RunDeleteSpawn(Message const& request);
    Message RunInspect(Message const& request, Clock::time_point now);
    Message RunInspectQuest(Message const& request, uint32 questId);
    Message RunInspectSpell(Message const& request, uint32 spellId);
    void PublishInspected(InspectKind kind, uint32 entry);
    void AuditSpawner(Message const& request, std::string_view action, std::string parameters, std::string_view reason, ErrorCode code);
    Message Finish(Message const& request, TargetRequest const& target, CharacterRef const& character, Actor const& actor,
        AdminResponse const& response);
    void Audit(Message const& request, TargetOp op, std::string_view targetName, uint64 targetGuid, std::string parameters,
        std::string_view reason, std::string_view result);
    void AuditRefusal(Message const& request, TargetOp op, ErrorCode code);

    struct RememberedAnswer
    {
        Message Request;
        Clock::time_point Received;
        std::vector<std::string> Frames;
        bool Caps = false;
    };

    struct LoadedInfo
    {
        bool Done = false;
        Optional<CharacterInfo> Info;
    };

    struct LoadedSecurity
    {
        bool Done = false;
        uint32 Level = 0;
    };

    struct RanUnstuck
    {
        bool Done = false;
        ToolbarResult Result;
    };

    struct Concluded
    {
        Message Answer;
        Optional<AddonActionEvent> Event;
    };

    struct InFlight
    {
        Message Request;
        std::function<Concluded(AdminResponse const&)> Conclude;
        bool Audited = false;
        TargetRequest Target;
        CharacterRef Character;
        Actor Operator;
        std::future<AdminResponse> Response;
        std::shared_ptr<LoadedInfo> Loaded;
        Optional<Clock::time_point> TicketDeadline;
        ToolbarRequest Toolbar;
        std::shared_ptr<LoadedSecurity> TargetSecurity;
        std::shared_ptr<RanUnstuck> Unstuck;
    };

    Session& _session;
    Reassembler _reassembler;
    std::deque<RememberedAnswer> _answers;
    std::vector<InFlight> _inFlight;
    uint32 _submitted = 0;
    uint64 _tokenMicros = RateLimitBurst * MicrosPerToken;
    Optional<Clock::time_point> _lastRefill;
    uint64 _searchTokenMicros = SearchBurst * MicrosPerToken;
    Optional<Clock::time_point> _lastSearchRefill;
    bool _rateLimitAnswered = false;
    bool _helloCompleted = false;
};

class TC_GAME_API WorldSessionChannel final : public Channel::Session
{
public:
    explicit WorldSessionChannel(WorldSession& session) : _worldSession(session), _channel(*this) { }

    void Receive(std::string_view frame) { _channel.Receive(frame, Clock::now()); }
    void Update();
    bool Push(Message const& message) { return _channel.Push(message); }
    bool Push(Message const& message, uint32 permission) { return _channel.Push(message, permission); }
    TicketAnswerOutcome AnswerTicket(Message const& answer) { return _channel.AnswerTicket(answer, Clock::now()); }

    bool HasPermission(uint32 permission) override;
    std::set<uint32> Permissions() override;
    void Send(std::string const& frame) override;
    ToolbarResult RunToolbar(ToolbarRequest const& request) override;
    Optional<RestartNotice> PendingRestart() override;
    Actor Operator() override;
    Optional<CharacterRef> FindCharacter(std::string const& name) override;
    bool AuditAvailable() override;
    std::future<AdminResponse> Submit(AdminRequest const& request) override;
    void LoadCharacterInfo(CharacterRef const& character, std::function<void(Optional<CharacterInfo>)> done) override;
    uint32 Security() override;
    void LoadSecurity(CharacterRef const& character, std::function<void(uint32)> done) override;
    void RunUnstuck(ToolbarRequest const& request, std::function<void(ToolbarResult)> done) override;
    void Publish(EventKind const& event) override;
    int64 Now() override;
    void Detach(DetachedAction action) override;
    std::vector<ItemHit> FindItems(SearchQuery const& query) override;
    std::vector<CreatureHit> FindCreatures(SearchQuery const& query) override;
    Optional<Location> Whereabouts() override;
    std::variant<Location, ErrorCode> SpawnSpot(SpawnPlace const& place) override;
    Optional<uint32> CreatureSpawnMap(uint64 spawnId) override;
    bool IsAdminTemporary(ObjectGuid guid) override;
    std::variant<InspectedEntity, ErrorCode> Inspect(SpawnKind kind) override;
    std::vector<QuestHit> FindQuests(SearchQuery const& query) override;
    std::vector<SpellHit> FindSpells(SearchQuery const& query) override;
    Optional<InspectedQuest> InspectQuest(uint32 questId) override;
    Optional<InspectedSpell> InspectSpell(uint32 spellId) override;
    std::string PanelUrl() override;
    uint32 RealmId() override;

private:
    ToolbarResult RunToolbarOn(Player* self, ToolbarRequest const& request);
    void LogToolbar(ToolbarRequest const& request, ToolbarResult const& result);

    WorldSession& _worldSession;
    QueryCallbackProcessor _queries;
    Channel _channel;
};
}

#endif
