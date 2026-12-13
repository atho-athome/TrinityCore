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

#ifndef TRINITYCORE_ADMIN_API_H
#define TRINITYCORE_ADMIN_API_H

#include "AdminProtocol.h"
#include "Define.h"
#include "ObjectGuid.h"
#include "Optional.h"
#include "SpellProvenance.h"
#include <functional>
#include <set>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace Trinity::Admin
{
constexpr uint32 MaxShutdownDelaySeconds = 86400;
constexpr std::size_t MaxShutdownReasonLength = 255;
constexpr std::size_t MaxItemTooltipIds = 256;
constexpr std::size_t MaxPermissionChangeReasonLength = 255;
constexpr uint32 MinManageablePermission = 1100;
constexpr uint32 MaxManageablePermission = 1199;
constexpr std::size_t MaxItemGrantReasonLength = 255;
constexpr std::size_t MaxMailSubjectLength = 128;
constexpr std::size_t MaxMailBodyLength = 8000;
constexpr uint64 MaxMailMoney = 99999999999ULL;
constexpr std::size_t MaxItemsPerMail = 16;
constexpr std::size_t MaxMailsPerRequest = 1000;
constexpr std::size_t MaxCharacterNameLength = 48;
constexpr uint32 MaxMuteMinutes = 525600;
constexpr std::size_t MaxAnnounceTextLength = 255;
constexpr std::size_t MaxAddonPushTextBytes = 500;
constexpr std::size_t MaxAddonPushFromBytes = 64;
constexpr std::size_t MaxAddonNotes = 3;
constexpr std::size_t MaxAddonNoteAuthorBytes = 255;
constexpr std::size_t MaxAddonNoteBodyBytes = 200;
constexpr std::size_t MaxAddonMatrixStatuses = 16;
constexpr std::size_t MaxAddonMatrixStatusBytes = 32;
constexpr uint32 DefaultLauncherAnnouncementSeconds = 86400;
constexpr uint32 MaxSpawnDespawnSeconds = 604800;
constexpr float MaxSpawnSearchRadius = 250.0f;
constexpr uint32 DefaultSpawnSearchResults = 100;
constexpr uint32 MaxSpawnSearchResults = 500;
constexpr std::size_t MaxCommandTextLength = 255;
constexpr std::size_t MaxReloadEntries = 50;

constexpr ApiVersion CurrentApiVersion = { .Major = 1, .Minor = 26 };

struct HandshakeResponse
{
    ApiVersion ServerVersion;
    std::string ServerBuild;
    uint32 RealmId = 0;
};

enum class Operation : uint8
{
    ServerStatus,
    ScheduleShutdown,
    CancelShutdown,
    ListOnlinePlayers,
    GetCharacter,
    GetItemTooltips,
    SetAccountPermission,
    GiveItem,
    SendMail,
    Teleport,
    TeleportToPlayer,
    Summon,
    Unstuck,
    SetAtLoginFlags,
    RenameCharacter,
    Kick,
    Mute,
    Ban,
    Announce,
    SpawnCreature,
    SpawnGameObject,
    DeleteSpawn,
    MoveSpawn,
    ListSpawnsNear,
    ListCommands,
    RunCommand,
    ListReloadTables,
    ReloadTable,
    GetTemplate,
    GetSpellInfo,
    GetLiveObject,
    GetQuestHolders,
    GetAuras,
    GetCooldowns,
    AddonPush,
    AddonNotes,
    AddonInspect,
    ReloadShop,
    CancelGoldListing,
    AddonTicketAnswer
};

enum class BanTarget : uint32
{
    Unspecified = 0,
    Account = 1,
    Character = 2,
    Ip = 3
};

enum class AddonPushKind : uint32
{
    Unspecified = 0,
    Message = 1,
    Task = 2
};

enum class AnnounceType : uint32
{
    Unspecified = 0,
    Chat = 1,
    Notify = 2,
    RaidWarning = 3,
    Launcher = 4
};

enum class SpawnKind : uint32
{
    Unspecified = 0,
    Creature = 1,
    GameObject = 2
};

enum class InspectKind : uint32
{
    Unspecified = 0,
    Creature = 1,
    GameObject = 2,
    Quest = 3
};

enum class AccountPermissionState : uint8
{
    Unspecified = 0,
    Granted     = 1,
    Denied      = 2,
    Revoked     = 3
};

struct ScheduleShutdownRequest
{
    uint32 DelaySeconds = 0;
    bool Restart = false;
    std::string Reason;
};

struct GetCharacterRequest
{
    uint64 Guid = 0;
};

struct GetItemTooltipsRequest
{
    std::vector<uint32> ItemIds;
};

struct SetAccountPermissionRequest
{
    uint32 GameAccountId = 0;
    uint32 PermissionId = 0;
    AccountPermissionState State = AccountPermissionState::Unspecified;
    std::string Reason;
};

enum class ItemDelivery : uint8
{
    Unspecified = 0,
    Bags        = 1,
    Mail        = 2,
    BagsAndMail = 3
};

struct GiveItemRequest
{
    uint64 CharacterGuid = 0;
    uint32 ItemId = 0;
    uint32 Count = 0;
    std::string Reason;
};

struct ItemGrant
{
    uint32 ItemId = 0;
    uint32 Count = 0;
};

struct SendMailRequest
{
    uint64 CharacterGuid = 0;
    std::string Subject;
    std::string Body;
    uint64 Money = 0;
    std::vector<ItemGrant> Items;
    std::string Reason;
};

struct TeleportRequest
{
    uint64 CharacterGuid = 0;
    uint32 MapId = 0;
    float PositionX = 0.0f;
    float PositionY = 0.0f;
    float PositionZ = 0.0f;
    float Orientation = 0.0f;
    std::string Reason;
};

struct TeleportToPlayerRequest
{
    uint64 CharacterGuid = 0;
    uint64 TargetCharacterGuid = 0;
    std::string Reason;
};

struct SummonRequest
{
    uint64 CharacterGuid = 0;
    std::string Reason;
};

struct UnstuckRequest
{
    uint64 CharacterGuid = 0;
    std::string Reason;
};

struct SetAtLoginFlagsRequest
{
    uint64 CharacterGuid = 0;
    bool Rename = false;
    bool Customize = false;
    std::string Reason;
};

struct RenameCharacterRequest
{
    uint64 CharacterGuid = 0;
    std::string NewName;
    std::string Reason;
};

struct KickRequest
{
    uint64 CharacterGuid = 0;
    std::string Reason;
};

struct MuteRequest
{
    uint64 CharacterGuid = 0;
    uint32 DurationMinutes = 0;
    std::string Reason;
};

struct BanRequest
{
    uint64 CharacterGuid = 0;
    BanTarget Target = BanTarget::Unspecified;
    uint32 DurationSeconds = 0;
    std::string Reason;
};

struct AnnounceRequest
{
    AnnounceType Type = AnnounceType::Unspecified;
    std::string Text;
    uint32 DurationSeconds = 0;
};

struct SpawnRequest
{
    uint32 Entry = 0;
    uint32 MapId = 0;
    uint32 InstanceId = 0;
    float PositionX = 0.0f;
    float PositionY = 0.0f;
    float PositionZ = 0.0f;
    float Orientation = 0.0f;
    bool Persistent = false;
    uint32 PhaseId = 0;
    uint32 DespawnAfterSeconds = 0;
    std::string Reason;
};

struct SpawnRef
{
    SpawnKind Kind = SpawnKind::Unspecified;
    uint64 SpawnId = 0;
    ObjectGuid Guid;
    uint32 MapId = 0;
    uint32 InstanceId = 0;

    bool IsPersistent() const { return SpawnId != 0; }
};

struct GetLiveObjectRequest
{
    SpawnRef Spawn;
};

struct DeleteSpawnRequest
{
    SpawnRef Spawn;
    std::string Reason;
};

struct MoveSpawnRequest
{
    SpawnRef Spawn;
    float PositionX = 0.0f;
    float PositionY = 0.0f;
    float PositionZ = 0.0f;
    float Orientation = 0.0f;
    std::string Reason;
};

struct ListSpawnsNearRequest
{
    uint32 MapId = 0;
    uint32 InstanceId = 0;
    float PositionX = 0.0f;
    float PositionY = 0.0f;
    float PositionZ = 0.0f;
    float Radius = 0.0f;
    uint32 Limit = DefaultSpawnSearchResults;
    SpawnKind Kind = SpawnKind::Unspecified;
    uint32 Entry = 0;
};

struct RunCommandRequest
{
    std::string Text;
};

struct ReloadTableRequest
{
    std::string Table;
    std::vector<uint32> Entries;
};

struct CancelGoldListingRequest
{
    uint32 ListingId = 0;
};

enum class TemplateKind : uint32
{
    Unspecified = 0,
    Quest = 1,
    Creature = 2,
    GameObject = 3,
    Item = 4
};

struct GetTemplateRequest
{
    TemplateKind Kind = TemplateKind::Unspecified;
    uint32 Id = 0;
};

struct GetSpellInfoRequest
{
    uint32 SpellId = 0;
    uint32 Difficulty = 0;
};

struct GetQuestHoldersRequest
{
    uint32 QuestId = 0;
};

struct UnitRef
{
    uint64 CharacterGuid = 0;
    SpawnRef Creature;

    bool IsCharacter() const { return CharacterGuid != 0; }
};

struct GetAurasRequest
{
    UnitRef Unit;
};

struct GetCooldownsRequest
{
    UnitRef Unit;
};

struct AddonPushRequest
{
    uint64 CharacterGuid = 0;
    AddonPushKind Kind = AddonPushKind::Unspecified;
    std::string Text;
    std::string From;
};

struct AddonNote
{
    int64 CreatedAtUnix = 0;
    std::string Author;
    std::string Body;
};

struct AddonNotesRequest
{
    uint64 ViewerGuid = 0;
    uint64 CharacterGuid = 0;
    uint32 Total = 0;
    std::vector<AddonNote> Notes;
};

struct AddonMatrixStatus
{
    std::string Status;
    uint32 Cells = 0;
};

struct AddonInspectRequest
{
    uint64 ViewerGuid = 0;
    InspectKind Kind = InspectKind::Unspecified;
    uint32 Entry = 0;
    uint32 MatrixRows = 0;
    std::vector<AddonMatrixStatus> MatrixStatuses;
    bool FindingsKnown = false;
    uint32 Findings = 0;
    uint32 OpenFindings = 0;
};

enum class AddonTicketAction : uint32
{
    Unspecified = 0,
    List        = 1,
    Take        = 2,
    Goto        = 3,
    Close       = 4
};

struct AddonField
{
    std::string Key;
    std::string Value;
};

struct AddonTicketAnswerRequest
{
    uint64 ViewerGuid = 0;
    uint32 MessageId = 0;
    std::string Error;
    std::vector<AddonField> Fields;
};

struct AdminRequest
{
    RequestContext Context;
    Operation Op = Operation::ServerStatus;
    ScheduleShutdownRequest ScheduleShutdown;
    GetCharacterRequest GetCharacter;
    GetItemTooltipsRequest GetItemTooltips;
    SetAccountPermissionRequest SetAccountPermission;
    GiveItemRequest GiveItem;
    SendMailRequest SendMail;
    TeleportRequest Teleport;
    TeleportToPlayerRequest TeleportToPlayer;
    SummonRequest Summon;
    UnstuckRequest Unstuck;
    SetAtLoginFlagsRequest SetAtLoginFlags;
    RenameCharacterRequest RenameCharacter;
    KickRequest Kick;
    MuteRequest Mute;
    BanRequest Ban;
    AnnounceRequest Announce;
    SpawnRequest Spawn;
    DeleteSpawnRequest DeleteSpawn;
    MoveSpawnRequest MoveSpawn;
    ListSpawnsNearRequest ListSpawnsNear;
    RunCommandRequest RunCommand;
    ReloadTableRequest ReloadTable;
    GetTemplateRequest GetTemplate;
    GetSpellInfoRequest GetSpellInfo;
    GetLiveObjectRequest GetLiveObject;
    GetQuestHoldersRequest GetQuestHolders;
    GetAurasRequest GetAuras;
    GetCooldownsRequest GetCooldowns;
    AddonPushRequest AddonPush;
    AddonNotesRequest AddonNotes;
    AddonInspectRequest AddonInspect;
    CancelGoldListingRequest CancelGoldListing;
    AddonTicketAnswerRequest AddonTicketAnswer;
};

struct StackableGrant
{
    uint32 ItemId = 0;
    uint32 Count = 0;
    uint32 MaxStackSize = 1;
};

struct PlannedMail
{
    std::vector<ItemGrant> Stacks;
    uint64 Money = 0;
};

struct ServerStatusResponse
{
    uint32 UptimeSeconds = 0;
    uint32 PlayersOnline = 0;
    uint32 PlayersOnlineMax = 0;
    uint32 PlayersQueued = 0;
    uint32 UpdateDiffAvgMs = 0;
    uint32 UpdateDiffMaxMs = 0;
    uint32 MapsLoaded = 0;
    uint32 InstancesLoaded = 0;
    uint32 Build = 0;
    std::string Ruleset;
    std::string Revision;
    std::string ServerVersion;
    uint32 RealmId = 0;
    bool ShuttingDown = false;
    uint32 ShutdownInSeconds = 0;
};

struct ScheduleShutdownResponse
{
    uint32 ShutdownInSeconds = 0;
    bool Restart = false;
};

struct CancelShutdownResponse
{
    bool WasScheduled = false;
    uint32 SecondsLeft = 0;
};

struct OnlinePlayer
{
    uint64 Guid = 0;
    std::string Name;
    uint32 AccountId = 0;
    uint32 Level = 0;
    uint32 Race = 0;
    uint32 ClassId = 0;
    uint32 Gender = 0;
    uint32 MapId = 0;
    std::string MapName;
    uint32 ZoneId = 0;
    std::string ZoneName;
    uint32 AreaId = 0;
    std::string AreaName;
    uint32 InstanceId = 0;
    float PositionX = 0.0f;
    float PositionY = 0.0f;
    float PositionZ = 0.0f;
    float Orientation = 0.0f;
    uint64 GuildGuid = 0;
    std::string GuildName;
    uint64 GroupLeaderGuid = 0;
    uint32 GroupSize = 0;
    uint64 Money = 0;
    uint32 TotalPlayedSeconds = 0;
    uint32 LevelPlayedSeconds = 0;
    uint32 LatencyMs = 0;
};

struct ListOnlinePlayersResponse
{
    std::vector<OnlinePlayer> Players;
};

struct GetCharacterResponse
{
    Optional<OnlinePlayer> Player;
};

struct ItemStat
{
    int32 Type = 0;
    int32 Value = 0;
};

struct ItemSpell
{
    uint32 SpellId = 0;
    uint32 Trigger = 0;
    std::string Description;
};

struct ItemTooltip
{
    uint32 ItemId = 0;
    std::string Name;
    uint32 Quality = 0;
    uint32 ItemLevel = 0;
    uint32 RequiredLevel = 0;
    uint32 ItemClass = 0;
    uint32 ItemSubclass = 0;
    uint32 InventoryType = 0;
    uint32 Bonding = 0;
    uint32 Armor = 0;
    float DamageMin = 0.0f;
    float DamageMax = 0.0f;
    uint32 DelayMs = 0;
    std::vector<ItemStat> Stats;
    std::vector<ItemSpell> Spells;
    uint32 MaxDurability = 0;
    uint32 ContainerSlots = 0;
    uint32 MaxStack = 0;
    uint64 SellPrice = 0;
    int32 AllowableClass = 0;
    std::string Description;
    uint32 IconFileDataId = 0;
};

struct GetItemTooltipsResponse
{
    std::vector<ItemTooltip> Items;
    std::vector<uint32> UnknownItemIds;
};

struct SetAccountPermissionResponse
{
    AccountPermissionState PreviousState = AccountPermissionState::Revoked;
    bool SessionRefreshed = false;
};

struct GiveItemResponse
{
    ItemDelivery Delivery = ItemDelivery::Unspecified;
    bool Online = false;
    uint32 CountInBags = 0;
    uint32 CountMailed = 0;
    std::vector<uint64> MailIds;
    bool SaveFailed = false;
};

struct SendMailResponse
{
    bool Online = false;
    std::vector<uint64> MailIds;
};

struct TeleportResponse
{
    bool Online = false;
    uint32 MapId = 0;
    float PositionX = 0.0f;
    float PositionY = 0.0f;
    float PositionZ = 0.0f;
    float Orientation = 0.0f;
    uint32 ZoneId = 0;
};

struct TeleportResult
{
    Operation Op = Operation::Teleport;
    TeleportResponse Moved;
};

struct SetAtLoginFlagsResponse
{
    bool Online = false;
};

struct RenameCharacterResponse
{
    std::string PreviousName;
    std::string NewName;
    bool Online = false;
};

struct KickResponse
{
    std::string CharacterName;
    uint32 AccountId = 0;
};

struct MuteResponse
{
    uint32 AccountId = 0;
    bool Online = false;
    uint32 DurationMinutes = 0;
    int64 MutedUntilUnix = 0;
};

struct BanResponse
{
    BanTarget Target = BanTarget::Unspecified;
    uint32 AccountId = 0;
    std::string CharacterName;
    std::string Ip;
    bool Permanent = false;
    int64 BannedAtUnix = 0;
    int64 UnbanAtUnix = 0;
    uint32 SessionsKicked = 0;
};

struct AnnounceResponse
{
    AnnounceType Type = AnnounceType::Unspecified;
    uint32 Recipients = 0;
    uint32 LauncherAnnouncementId = 0;
    int64 CreatedAtUnix = 0;
    int64 ExpiresAtUnix = 0;
};

enum class LiveState : uint8
{
    Unspecified = 0,
    GridNotLoaded = 1,
    Alive = 2,
    Dead = 3,
    Respawning = 4,
    NotSpawned = 5
};

enum class LiveObjectCondition : uint8
{
    Absent,
    Alive,
    Corpse,
    Despawned
};

struct SpawnInfo
{
    SpawnKind Kind = SpawnKind::Unspecified;
    uint32 Entry = 0;
    std::string Name;
    bool Persistent = false;
    uint64 SpawnId = 0;
    std::string Guid;
    uint32 MapId = 0;
    uint32 InstanceId = 0;
    float PositionX = 0.0f;
    float PositionY = 0.0f;
    float PositionZ = 0.0f;
    float Orientation = 0.0f;
    uint32 PhaseId = 0;
    bool GridLoaded = false;
    bool InWorld = false;
    float Distance = 0.0f;
    int64 DespawnAtUnix = 0;
    LiveState State = LiveState::Unspecified;
    int64 RespawnAtUnix = 0;
};

struct SpawnResult
{
    Operation Op = Operation::SpawnCreature;
    SpawnInfo Spawn;
};

struct DeleteSpawnResponse
{
    SpawnInfo Spawn;
    uint32 ObjectsRemoved = 0;
};

struct GetLiveObjectResponse
{
    SpawnInfo Spawn;
    uint64 Health = 0;
    uint64 MaxHealth = 0;
    std::vector<uint32> PhaseIds;
    std::string AiName;
    std::string ScriptName;
    uint32 RespawnDelaySeconds = 0;
    uint32 GameObjectState = 0;
    uint32 LootState = 0;
    float LoadedPositionX = 0.0f;
    float LoadedPositionY = 0.0f;
    float LoadedPositionZ = 0.0f;
    float LoadedOrientation = 0.0f;
    uint32 LoadedPhaseId = 0;
};

struct ListSpawnsNearResponse
{
    std::vector<SpawnInfo> Spawns;
    uint32 TotalFound = 0;
    bool Truncated = false;
};

struct CommandInfo
{
    std::string Name;
    std::string Help;
    uint32 Permission = 0;
};

struct ListCommandsResponse
{
    std::vector<CommandInfo> Commands;
};

struct RunCommandResponse
{
    std::string Command;
    bool Success = false;
    std::vector<std::string> Output;
};

struct ConsoleCommand
{
    std::string Name;
    std::string Help;
    uint32 Permission = 0;
    bool Console = false;
};

struct ResolvedCommand
{
    std::string Name;
    std::string Arguments;
};

struct ReloadTableInfo
{
    std::string Name;
    uint32 Permission = 0;
    bool NeedsEntries = false;
};

struct ListReloadTablesResponse
{
    std::vector<ReloadTableInfo> Tables;
};

struct ReloadTableResponse
{
    std::string Table;
    bool Success = false;
    std::vector<std::string> Output;
};

struct TemplateField
{
    std::string Name;
    std::string Value;
};

struct GetTemplateResponse
{
    TemplateKind Kind = TemplateKind::Unspecified;
    uint32 Id = 0;
    bool Found = false;
    std::vector<TemplateField> Fields;
};

struct GetSpellInfoResponse
{
    uint32 SpellId = 0;
    uint32 Difficulty = 0;
    bool Found = false;
    bool ProvenanceRecorded = false;
    std::vector<SpellInfoField> Fields;
};

enum class QuestHolderStatus : uint8
{
    Unspecified = 0,
    Incomplete = 1,
    Complete = 2,
    Failed = 3
};

struct QuestObjectiveProgress
{
    uint32 ObjectiveId = 0;
    int32 StorageIndex = 0;
    uint32 Type = 0;
    int32 ObjectId = 0;
    int32 Amount = 0;
    int32 Count = 0;
    bool Complete = false;
    std::string Description;
};

struct QuestHolder
{
    uint64 Guid = 0;
    std::string Name;
    uint32 AccountId = 0;
    uint32 Level = 0;
    uint32 Race = 0;
    uint32 ClassId = 0;
    uint32 MapId = 0;
    uint32 ZoneId = 0;
    QuestHolderStatus Status = QuestHolderStatus::Unspecified;
    int64 TimerEndsAtUnix = 0;
    std::vector<QuestObjectiveProgress> Objectives;
};

struct GetQuestHoldersResponse
{
    uint32 QuestId = 0;
    bool Found = false;
    std::string Title;
    std::vector<QuestHolder> Holders;
};

struct LiveUnit
{
    std::string Guid;
    std::string Name;
    uint32 Entry = 0;
    uint64 CharacterGuid = 0;
    uint32 MapId = 0;
    uint32 InstanceId = 0;
    bool InWorld = false;
};

struct ActiveAuraEffect
{
    uint32 EffectIndex = 0;
    uint32 AuraType = 0;
    int32 Amount = 0;
    int32 BaseAmount = 0;
    int32 MiscValue = 0;
    uint32 PeriodicTimerMs = 0;
    uint32 TickNumber = 0;
};

struct ActiveAura
{
    uint32 SpellId = 0;
    std::string SpellName;
    std::string CasterGuid;
    std::string CasterName;
    int32 DurationMs = 0;
    int32 MaxDurationMs = 0;
    uint32 Stacks = 0;
    uint32 Charges = 0;
    bool Passive = false;
    bool Positive = false;
    uint32 Slot = 0;
    std::vector<ActiveAuraEffect> Effects;
};

struct GetAurasResponse
{
    LiveUnit Unit;
    std::vector<ActiveAura> Auras;
};

struct SpellCooldown
{
    uint32 SpellId = 0;
    std::string SpellName;
    uint32 ItemId = 0;
    uint32 CategoryId = 0;
    int64 RemainingMs = 0;
    int64 CategoryRemainingMs = 0;
    bool OnHold = false;
};

struct SpellChargeCooldown
{
    uint32 CategoryId = 0;
    uint32 ConsumedCharges = 0;
    uint32 MaxCharges = 0;
    int64 NextChargeMs = 0;
};

struct GetCooldownsResponse
{
    LiveUnit Unit;
    std::vector<SpellCooldown> Cooldowns;
    std::vector<SpellChargeCooldown> Charges;
};

struct AddonPushResponse
{
    std::string CharacterName;
};

struct AddonNotesResponse
{
    std::string ViewerName;
};

struct AddonInspectResponse
{
    std::string ViewerName;
};

struct ReloadShopResponse
{
    uint32 Tabs = 0;
    uint32 Products = 0;
};

struct CancelGoldListingResponse
{
    uint32 ListingId = 0;
    uint32 SellerAccount = 0;
    uint64 SellerGuid = 0;
    uint32 Gold = 0;
};

struct AddonTicketAnswerResponse
{
    std::string ViewerName;
};

struct AdminResponse
{
    std::string RequestId;
    std::variant<Rejection, ServerStatusResponse, ScheduleShutdownResponse, CancelShutdownResponse, ListOnlinePlayersResponse,
        GetCharacterResponse, GetItemTooltipsResponse, SetAccountPermissionResponse, GiveItemResponse, SendMailResponse, TeleportResult,
        SetAtLoginFlagsResponse, RenameCharacterResponse, KickResponse, MuteResponse, BanResponse, AnnounceResponse, SpawnResult, DeleteSpawnResponse,
        ListSpawnsNearResponse, ListCommandsResponse, RunCommandResponse, ListReloadTablesResponse, ReloadTableResponse,
        GetTemplateResponse, GetSpellInfoResponse, GetLiveObjectResponse, GetQuestHoldersResponse, GetAurasResponse,
        GetCooldownsResponse, AddonPushResponse, AddonNotesResponse, AddonInspectResponse, ReloadShopResponse,
        CancelGoldListingResponse, AddonTicketAnswerResponse> Result;
};

struct PlayerLoginEvent
{
    uint64 CharacterGuid = 0;
    std::string CharacterName;
    uint32 AccountId = 0;
    uint32 PlayersOnline = 0;
};

struct PlayerLogoutEvent
{
    uint64 CharacterGuid = 0;
    std::string CharacterName;
    uint32 AccountId = 0;
    uint32 PlayersOnline = 0;
};

struct ShutdownCountdownEvent
{
    uint32 SecondsLeft = 0;
    bool Restart = false;
    std::string Reason;
};

struct ShutdownCancelledEvent
{
};

struct AddonActionEvent
{
    uint32 BattlenetAccountId = 0;
    uint32 GameAccountId = 0;
    uint64 CharacterGuid = 0;
    std::string Action;
    uint64 TargetGuid = 0;
    std::string TargetName;
    std::string ParametersJson;
    std::string Reason;
    std::string Result;
    uint32 MessageId = 0;
};

struct AddonCharacterViewedEvent
{
    uint32 BattlenetAccountId = 0;
    uint32 GameAccountId = 0;
    uint64 ViewerGuid = 0;
    uint64 CharacterGuid = 0;
};

struct AddonEntityInspectedEvent
{
    uint32 BattlenetAccountId = 0;
    uint32 GameAccountId = 0;
    uint64 ViewerGuid = 0;
    InspectKind Kind = InspectKind::Unspecified;
    uint32 Entry = 0;
};

struct AddonTicketRequestedEvent
{
    uint32 BattlenetAccountId = 0;
    uint32 GameAccountId = 0;
    uint64 ViewerGuid = 0;
    AddonTicketAction Action = AddonTicketAction::Unspecified;
    uint32 TicketId = 0;
    uint32 MessageId = 0;
};

struct TicketCreatedEvent
{
    uint32 TicketId = 0;
    std::string Category;
    std::string Subject;
    uint64 CharacterGuid = 0;
    std::string CharacterName;
    uint32 Notified = 0;
};

using EventKind = std::variant<PlayerLoginEvent, PlayerLogoutEvent, ShutdownCountdownEvent, ShutdownCancelledEvent, AddonActionEvent,
    AddonCharacterViewedEvent, AddonEntityInspectedEvent, AddonTicketRequestedEvent, TicketCreatedEvent>;

struct Event
{
    uint32 RealmId = 0;
    int64 OccurredAtUnix = 0;
    EventKind Kind;
};

class TC_GAME_API UpdateDiffWindow
{
public:
    explicit UpdateDiffWindow(std::size_t capacity = 300);

    void Add(uint32 diff);
    uint32 Average() const;
    uint32 Max() const;

private:
    std::vector<uint32> _diffs;
    std::size_t _capacity;
    std::size_t _next;
};

TC_GAME_API AdminResponse Reject(std::string requestId, RejectionCode code, std::string message);
TC_GAME_API AdminResponse Reject(std::string requestId, RejectionCode code, RejectionDetail detail, std::string message);

TC_GAME_API std::variant<AdminRequest, AdminResponse> ParseAdminRequest(std::string_view json);

TC_GAME_API std::string ToJson(AdminResponse const& response);
TC_GAME_API std::string ToJson(HandshakeResponse const& response);
TC_GAME_API std::string ToJson(Event const& event);
TC_GAME_API uint32 HttpStatusFor(AdminResponse const& response);

TC_GAME_API Optional<std::vector<PlannedMail>> PlanMails(std::vector<StackableGrant> const& grants, uint64 money);
TC_GAME_API Optional<int64> LauncherAnnouncementExpiresAt(int64 now, uint32 durationSeconds);

TC_GAME_API std::string RedactCommandText(std::string_view text);
TC_GAME_API ListCommandsResponse ListCommands(std::vector<ConsoleCommand> const& commands, std::set<uint32> const& grantedPermissions);
TC_GAME_API ListReloadTablesResponse ListReloadTables(std::set<uint32> const& grantedPermissions);
TC_GAME_API std::string JoinReloadEntries(std::vector<uint32> const& entries);
TC_GAME_API std::variant<ResolvedCommand, Rejection> ResolveReloadTable(ReloadTableRequest const& request, std::set<uint32> const& grantedPermissions);
TC_GAME_API std::variant<ResolvedCommand, Rejection> ResolveCommand(std::vector<ConsoleCommand> const& commands, std::set<uint32> const& grantedPermissions,
    std::string_view text);

TC_GAME_API std::string_view OperationName(Operation op);
TC_GAME_API std::string_view AddonPushKindName(AddonPushKind kind);
TC_GAME_API LiveState DeriveLiveState(LiveObjectCondition object, bool gridLoaded, int64 respawnAtUnix);
TC_GAME_API int64 ReportedRespawnAtUnix(LiveState state, int64 respawnAtUnix);

TC_GAME_API uint32 RequiredPermission(Operation op);
TC_GAME_API Optional<Rejection> CheckPermission(Operation op, std::set<uint32> const& grantedPermissions);
TC_GAME_API Optional<Rejection> CheckPermission(AdminRequest const& request, std::set<uint32> const& grantedPermissions);
TC_GAME_API std::set<uint32> OperatorPermissions(Optional<std::set<uint32>> const& granted, std::function<std::set<uint32>()> const& loadFromDb);
}

#endif
