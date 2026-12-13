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

#include "AdminApi.h"
#include "AdminAddonChannel.h"
#include "AdminJson.h"
#include "ChatCommandHelpers.h"
#include "Errors.h"
#include "Optional.h"
#include "RBAC.h"
#include "Util.h"
#include <algorithm>
#include <charconv>
#include <cmath>
#include <limits>
#include <map>
#include <numeric>
#include <span>
#include <tuple>

namespace Trinity::Admin
{
namespace
{
struct OperationField
{
    char const* JsonName;
    char const* ProtoName;
    Operation Op;
};

constexpr OperationField OperationFields[] =
{
    { "serverStatus", "server_status", Operation::ServerStatus },
    { "scheduleShutdown", "schedule_shutdown", Operation::ScheduleShutdown },
    { "cancelShutdown", "cancel_shutdown", Operation::CancelShutdown },
    { "listOnlinePlayers", "list_online_players", Operation::ListOnlinePlayers },
    { "getCharacter", "get_character", Operation::GetCharacter },
    { "getItemTooltips", "get_item_tooltips", Operation::GetItemTooltips },
    { "setAccountPermission", "set_account_permission", Operation::SetAccountPermission },
    { "giveItem", "give_item", Operation::GiveItem },
    { "sendMail", "send_mail", Operation::SendMail },
    { "teleport", "teleport", Operation::Teleport },
    { "teleportToPlayer", "teleport_to_player", Operation::TeleportToPlayer },
    { "summon", "summon", Operation::Summon },
    { "unstuck", "unstuck", Operation::Unstuck },
    { "setAtLoginFlags", "set_at_login_flags", Operation::SetAtLoginFlags },
    { "renameCharacter", "rename_character", Operation::RenameCharacter },
    { "kick", "kick", Operation::Kick },
    { "mute", "mute", Operation::Mute },
    { "ban", "ban", Operation::Ban },
    { "announce", "announce", Operation::Announce },
    { "spawnCreature", "spawn_creature", Operation::SpawnCreature },
    { "spawnGameObject", "spawn_game_object", Operation::SpawnGameObject },
    { "deleteSpawn", "delete_spawn", Operation::DeleteSpawn },
    { "moveSpawn", "move_spawn", Operation::MoveSpawn },
    { "listSpawnsNear", "list_spawns_near", Operation::ListSpawnsNear },
    { "listCommands", "list_commands", Operation::ListCommands },
    { "runCommand", "run_command", Operation::RunCommand },
    { "listReloadTables", "list_reload_tables", Operation::ListReloadTables },
    { "reloadTable", "reload_table", Operation::ReloadTable },
    { "getTemplate", "get_template", Operation::GetTemplate },
    { "getSpellInfo", "get_spell_info", Operation::GetSpellInfo },
    { "getLiveObject", "get_live_object", Operation::GetLiveObject },
    { "getQuestHolders", "get_quest_holders", Operation::GetQuestHolders },
    { "getAuras", "get_auras", Operation::GetAuras },
    { "getCooldowns", "get_cooldowns", Operation::GetCooldowns },
    { "addonPush", "addon_push", Operation::AddonPush },
    { "addonNotes", "addon_notes", Operation::AddonNotes },
    { "addonInspect", "addon_inspect", Operation::AddonInspect },
    { "reloadShop", "reload_shop", Operation::ReloadShop },
    { "cancelGoldListing", "cancel_gold_listing", Operation::CancelGoldListing },
    { "addonTicketAnswer", "addon_ticket_answer", Operation::AddonTicketAnswer }
};

struct ReloadableTable
{
    std::string_view Name;
    uint32 Permission;
    bool NeedsEntries;
};

constexpr ReloadableTable ReloadableTables[] =
{
    { "areatrigger_involvedrelation",  rbac::RBAC_PERM_COMMAND_RELOAD_AREATRIGGER_INVOLVEDRELATION, false },
    { "conditions",                    rbac::RBAC_PERM_COMMAND_RELOAD_CONDITIONS, false },
    { "creature_loot_template",        rbac::RBAC_PERM_COMMAND_RELOAD_CREATURE_LOOT_TEMPLATE, false },
    { "creature_onkill_reputation",    rbac::RBAC_PERM_COMMAND_RELOAD_CREATURE_ONKILL_REPUTATION, false },
    { "creature_questender",           rbac::RBAC_PERM_COMMAND_RELOAD_CREATURE_QUESTENDER, false },
    { "creature_queststarter",         rbac::RBAC_PERM_COMMAND_RELOAD_CREATURE_QUESTSTARTER, false },
    { "creature_template",             rbac::RBAC_PERM_COMMAND_RELOAD_CREATURE_TEMPLATE, true },
    { "creature_template_locale",      rbac::RBAC_PERM_COMMAND_RELOAD_CRETURE_TEMPLATE_LOCALE, false },
    { "creature_text",                 rbac::RBAC_PERM_COMMAND_RELOAD_CREATURE_TEXT, false },
    { "creature_text_locale",          rbac::RBAC_PERM_COMMAND_RELOAD_CRETURE_TEXT_LOCALE, false },
    { "disenchant_loot_template",      rbac::RBAC_PERM_COMMAND_RELOAD_DISENCHANT_LOOT_TEMPLATE, false },
    { "fishing_loot_template",         rbac::RBAC_PERM_COMMAND_RELOAD_FISHING_LOOT_TEMPLATE, false },
    { "gameobject_loot_template",      rbac::RBAC_PERM_COMMAND_RELOAD_GAMEOBJECT_QUEST_LOOT_TEMPLATE, false },
    { "gameobject_questender",         rbac::RBAC_PERM_COMMAND_RELOAD_GAMEOBJECT_QUESTENDER, false },
    { "gameobject_queststarter",       rbac::RBAC_PERM_COMMAND_RELOAD_GAMEOBJECT_QUESTSTARTER, false },
    { "gameobject_template_locale",    rbac::RBAC_PERM_COMMAND_RELOAD_GAMEOBJECT_TEMPLATE_LOCALE, false },
    { "gossip_menu",                   rbac::RBAC_PERM_COMMAND_RELOAD_GOSSIP_MENU, false },
    { "gossip_menu_option",            rbac::RBAC_PERM_COMMAND_RELOAD_GOSSIP_MENU_OPTION, false },
    { "gossip_menu_option_locale",     rbac::RBAC_PERM_COMMAND_RELOAD_GOSSIP_MENU_OPTION_LOCALE, false },
    { "item_loot_template",            rbac::RBAC_PERM_COMMAND_RELOAD_ITEM_LOOT_TEMPLATE, false },
    { "mail_loot_template",            rbac::RBAC_PERM_COMMAND_RELOAD_MAIL_LOOT_TEMPLATE, false },
    { "milling_loot_template",         rbac::RBAC_PERM_COMMAND_RELOAD_MILLING_LOOT_TEMPLATE, false },
    { "npc_spellclick_spells",         rbac::RBAC_PERM_COMMAND_RELOAD_NPC_SPELLCLICK_SPELLS, false },
    { "npc_vendor",                    rbac::RBAC_PERM_COMMAND_RELOAD_NPC_VENDOR, false },
    { "pickpocketing_loot_template",   rbac::RBAC_PERM_COMMAND_RELOAD_PICKPOCKETING_LOOT_TEMPLATE, false },
    { "prospecting_loot_template",     rbac::RBAC_PERM_COMMAND_RELOAD_PROSPECTING_LOOT_TEMPLATE, false },
    { "quest_greeting",                rbac::RBAC_PERM_COMMAND_RELOAD_QUEST_GREETING, false },
    { "quest_locale",                  rbac::RBAC_PERM_COMMAND_RELOAD_QUEST_TEMPLATE_LOCALE, false },
    { "quest_poi",                     rbac::RBAC_PERM_COMMAND_RELOAD_QUEST_POI, false },
    { "quest_template",                rbac::RBAC_PERM_COMMAND_RELOAD_QUEST_TEMPLATE, false },
    { "reference_loot_template",       rbac::RBAC_PERM_COMMAND_RELOAD_REFERENCE_LOOT_TEMPLATE, false },
    { "skinning_loot_template",        rbac::RBAC_PERM_COMMAND_RELOAD_SKINNING_LOOT_TEMPLATE, false },
    { "smart_scripts",                 rbac::RBAC_PERM_COMMAND_RELOAD_SMART_SCRIPTS, false },
    { "spell_area",                    rbac::RBAC_PERM_COMMAND_RELOAD_SPELL_AREA, false },
    { "spell_group",                   rbac::RBAC_PERM_COMMAND_RELOAD_SPELL_GROUP, false },
    { "spell_group_stack_rules",       rbac::RBAC_PERM_COMMAND_RELOAD_SPELL_GROUP_STACK_RULES, false },
    { "spell_learn_spell",             rbac::RBAC_PERM_COMMAND_RELOAD_SPELL_LEARN_SPELL, false },
    { "spell_linked_spell",            rbac::RBAC_PERM_COMMAND_RELOAD_SPELL_LINKED_SPELL, false },
    { "spell_loot_template",           rbac::RBAC_PERM_COMMAND_RELOAD_SPELL_LOOT_TEMPLATE, false },
    { "spell_pet_auras",               rbac::RBAC_PERM_COMMAND_RELOAD_SPELL_PET_AURAS, false },
    { "spell_proc",                    rbac::RBAC_PERM_COMMAND_RELOAD_SPELL_PROC, false },
    { "spell_required",                rbac::RBAC_PERM_COMMAND_RELOAD_SPELL_REQUIRED, false },
    { "spell_target_position",         rbac::RBAC_PERM_COMMAND_RELOAD_SPELL_TARGET_POSITION, false },
    { "spell_threats",                 rbac::RBAC_PERM_COMMAND_RELOAD_SPELL_THREATS, false },
    { "trainer",                       rbac::RBAC_PERM_COMMAND_RELOAD_TRAINER, false }
};

struct BanTargetName
{
    std::string_view Name;
    BanTarget Target;
};

constexpr BanTargetName BanTargetNames[] =
{
    { "BAN_TARGET_UNSPECIFIED", BanTarget::Unspecified },
    { "BAN_TARGET_ACCOUNT", BanTarget::Account },
    { "BAN_TARGET_CHARACTER", BanTarget::Character },
    { "BAN_TARGET_IP", BanTarget::Ip }
};

std::string_view BanTargetNameOf(BanTarget target)
{
    for (BanTargetName const& entry : BanTargetNames)
        if (entry.Target == target)
            return entry.Name;
    return BanTargetNames[0].Name;
}

Optional<BanTarget> ReadBanTarget(rapidjson::Value const* value)
{
    if (!value)
        return {};

    for (BanTargetName const& entry : BanTargetNames)
        if ((value->IsString() && std::string_view(value->GetString(), value->GetStringLength()) == entry.Name)
            || (value->IsUint() && value->GetUint() == uint32(entry.Target)))
            return entry.Target;

    return {};
}

struct TemplateKindName
{
    std::string_view Name;
    TemplateKind Kind;
};

constexpr TemplateKindName TemplateKindNames[] =
{
    { "TEMPLATE_KIND_UNSPECIFIED", TemplateKind::Unspecified },
    { "TEMPLATE_KIND_QUEST", TemplateKind::Quest },
    { "TEMPLATE_KIND_CREATURE", TemplateKind::Creature },
    { "TEMPLATE_KIND_GAMEOBJECT", TemplateKind::GameObject },
    { "TEMPLATE_KIND_ITEM", TemplateKind::Item }
};

std::string_view TemplateKindNameOf(TemplateKind kind)
{
    for (TemplateKindName const& entry : TemplateKindNames)
        if (entry.Kind == kind)
            return entry.Name;
    return TemplateKindNames[0].Name;
}

struct SpellLayerName
{
    std::string_view Name;
    SpellLayer Layer;
};

constexpr SpellLayerName SpellLayerNames[] =
{
    { "SPELL_LAYER_UNSPECIFIED", SpellLayer::Unspecified },
    { "SPELL_LAYER_DB2", SpellLayer::Db2 },
    { "SPELL_LAYER_HOTFIX", SpellLayer::Hotfix },
    { "SPELL_LAYER_SERVERSIDE", SpellLayer::Serverside },
    { "SPELL_LAYER_CORRECTION", SpellLayer::Correction },
    { "SPELL_LAYER_CLASSIC", SpellLayer::Classic }
};

std::string_view SpellLayerNameOf(SpellLayer layer)
{
    for (SpellLayerName const& entry : SpellLayerNames)
        if (entry.Layer == layer)
            return entry.Name;
    return SpellLayerNames[0].Name;
}

Optional<TemplateKind> ReadTemplateKind(rapidjson::Value const* value)
{
    if (!value)
        return {};

    for (TemplateKindName const& entry : TemplateKindNames)
        if ((value->IsString() && std::string_view(value->GetString(), value->GetStringLength()) == entry.Name)
            || (value->IsUint() && value->GetUint() == uint32(entry.Kind)))
            return entry.Kind;

    return {};
}

struct AnnounceTypeName
{
    std::string_view Name;
    AnnounceType Type;
};

constexpr AnnounceTypeName AnnounceTypeNames[] =
{
    { "ANNOUNCE_TYPE_UNSPECIFIED", AnnounceType::Unspecified },
    { "ANNOUNCE_TYPE_CHAT", AnnounceType::Chat },
    { "ANNOUNCE_TYPE_NOTIFY", AnnounceType::Notify },
    { "ANNOUNCE_TYPE_RAID_WARNING", AnnounceType::RaidWarning },
    { "ANNOUNCE_TYPE_LAUNCHER", AnnounceType::Launcher }
};

std::string_view AnnounceTypeNameOf(AnnounceType type)
{
    for (AnnounceTypeName const& entry : AnnounceTypeNames)
        if (entry.Type == type)
            return entry.Name;
    return AnnounceTypeNames[0].Name;
}

Optional<AnnounceType> ReadAnnounceType(rapidjson::Value const* value)
{
    if (!value)
        return {};

    for (AnnounceTypeName const& entry : AnnounceTypeNames)
        if ((value->IsString() && std::string_view(value->GetString(), value->GetStringLength()) == entry.Name)
            || (value->IsUint() && value->GetUint() == uint32(entry.Type)))
            return entry.Type;

    return {};
}

Optional<AddonPushKind> ReadAddonPushKind(rapidjson::Value const* value)
{
    if (!value)
        return {};

    for (AddonPushKind kind : { AddonPushKind::Unspecified, AddonPushKind::Message, AddonPushKind::Task })
        if ((value->IsString() && std::string_view(value->GetString(), value->GetStringLength()) == AddonPushKindName(kind))
            || (value->IsUint() && value->GetUint() == uint32(kind)))
            return kind;

    return {};
}

struct SpawnKindName
{
    std::string_view Name;
    SpawnKind Kind;
};

constexpr SpawnKindName SpawnKindNames[] =
{
    { "SPAWN_KIND_UNSPECIFIED", SpawnKind::Unspecified },
    { "SPAWN_KIND_CREATURE", SpawnKind::Creature },
    { "SPAWN_KIND_GAME_OBJECT", SpawnKind::GameObject }
};

std::string_view SpawnKindNameOf(SpawnKind kind)
{
    for (SpawnKindName const& entry : SpawnKindNames)
        if (entry.Kind == kind)
            return entry.Name;
    return SpawnKindNames[0].Name;
}

struct LiveStateName
{
    std::string_view Name;
    LiveState State;
};

constexpr LiveStateName LiveStateNames[] =
{
    { "LIVE_STATE_UNSPECIFIED", LiveState::Unspecified },
    { "LIVE_STATE_GRID_NOT_LOADED", LiveState::GridNotLoaded },
    { "LIVE_STATE_ALIVE", LiveState::Alive },
    { "LIVE_STATE_DEAD", LiveState::Dead },
    { "LIVE_STATE_RESPAWNING", LiveState::Respawning },
    { "LIVE_STATE_NOT_SPAWNED", LiveState::NotSpawned }
};

struct InspectKindName
{
    std::string_view Name;
    InspectKind Kind;
};

struct AddonTicketActionName
{
    std::string_view Name;
    AddonTicketAction Action;
};

constexpr AddonTicketActionName AddonTicketActionNames[] =
{
    { "ADDON_TICKET_ACTION_UNSPECIFIED", AddonTicketAction::Unspecified },
    { "ADDON_TICKET_ACTION_LIST", AddonTicketAction::List },
    { "ADDON_TICKET_ACTION_TAKE", AddonTicketAction::Take },
    { "ADDON_TICKET_ACTION_GOTO", AddonTicketAction::Goto },
    { "ADDON_TICKET_ACTION_CLOSE", AddonTicketAction::Close }
};

std::string_view AddonTicketActionNameOf(AddonTicketAction action)
{
    for (AddonTicketActionName const& entry : AddonTicketActionNames)
        if (entry.Action == action)
            return entry.Name;
    return AddonTicketActionNames[0].Name;
}

constexpr InspectKindName InspectKindNames[] =
{
    { "INSPECT_KIND_UNSPECIFIED", InspectKind::Unspecified },
    { "INSPECT_KIND_CREATURE", InspectKind::Creature },
    { "INSPECT_KIND_GAME_OBJECT", InspectKind::GameObject },
    { "INSPECT_KIND_QUEST", InspectKind::Quest }
};

std::string_view InspectKindNameOf(InspectKind kind)
{
    for (InspectKindName const& entry : InspectKindNames)
        if (entry.Kind == kind)
            return entry.Name;
    return InspectKindNames[0].Name;
}

std::string_view LiveStateNameOf(LiveState state)
{
    for (LiveStateName const& entry : LiveStateNames)
        if (entry.State == state)
            return entry.Name;
    return LiveStateNames[0].Name;
}

struct QuestHolderStatusName
{
    std::string_view Name;
    QuestHolderStatus Status;
};

constexpr QuestHolderStatusName QuestHolderStatusNames[] =
{
    { "QUEST_HOLDER_STATUS_UNSPECIFIED", QuestHolderStatus::Unspecified },
    { "QUEST_HOLDER_STATUS_INCOMPLETE", QuestHolderStatus::Incomplete },
    { "QUEST_HOLDER_STATUS_COMPLETE", QuestHolderStatus::Complete },
    { "QUEST_HOLDER_STATUS_FAILED", QuestHolderStatus::Failed }
};

std::string_view QuestHolderStatusNameOf(QuestHolderStatus status)
{
    for (QuestHolderStatusName const& entry : QuestHolderStatusNames)
        if (entry.Status == status)
            return entry.Name;
    return QuestHolderStatusNames[0].Name;
}

template <typename Entry>
Optional<decltype(Entry::Kind)> ReadKindOf(rapidjson::Value const* value, std::span<Entry const> names)
{
    if (!value)
        return {};

    for (Entry const& entry : names)
        if ((value->IsString() && std::string_view(value->GetString(), value->GetStringLength()) == entry.Name)
            || (value->IsUint() && value->GetUint() == uint32(entry.Kind)))
            return entry.Kind;

    return {};
}

Optional<SpawnKind> ReadSpawnKind(rapidjson::Value const* value)
{
    return ReadKindOf(value, std::span<SpawnKindName const>(SpawnKindNames));
}

Optional<InspectKind> ReadInspectKind(rapidjson::Value const* value)
{
    return ReadKindOf(value, std::span<InspectKindName const>(InspectKindNames));
}

struct AccountPermissionStateName
{
    char const* Name;
    AccountPermissionState State;
};

constexpr AccountPermissionStateName AccountPermissionStateNames[] =
{
    { "ACCOUNT_PERMISSION_STATE_UNSPECIFIED", AccountPermissionState::Unspecified },
    { "ACCOUNT_PERMISSION_STATE_GRANTED", AccountPermissionState::Granted },
    { "ACCOUNT_PERMISSION_STATE_DENIED", AccountPermissionState::Denied },
    { "ACCOUNT_PERMISSION_STATE_REVOKED", AccountPermissionState::Revoked }
};

std::string_view AccountPermissionStateNameOf(AccountPermissionState state)
{
    for (AccountPermissionStateName const& entry : AccountPermissionStateNames)
        if (entry.State == state)
            return entry.Name;

    return AccountPermissionStateNames[0].Name;
}

Optional<AccountPermissionState> ReadAccountPermissionState(rapidjson::Value const* value)
{
    if (!value)
        return {};

    if (value->IsString())
    {
        std::string_view name(value->GetString(), value->GetStringLength());
        for (AccountPermissionStateName const& entry : AccountPermissionStateNames)
            if (name == entry.Name)
                return entry.State;

        return {};
    }

    if (!value->IsUint())
        return {};

    for (AccountPermissionStateName const& entry : AccountPermissionStateNames)
        if (value->GetUint() == uint32(entry.State))
            return entry.State;

    return {};
}

std::string_view ItemDeliveryName(ItemDelivery delivery)
{
    switch (delivery)
    {
        case ItemDelivery::Bags: return "ITEM_DELIVERY_BAGS";
        case ItemDelivery::Mail: return "ITEM_DELIVERY_MAIL";
        case ItemDelivery::BagsAndMail: return "ITEM_DELIVERY_BAGS_AND_MAIL";
        default: return "ITEM_DELIVERY_UNSPECIFIED";
    }
}

std::string_view TrimWhitespace(std::string_view text)
{
    constexpr std::string_view Whitespace = " \t\n\v\f\r";
    std::size_t first = text.find_first_not_of(Whitespace);
    if (first == std::string_view::npos)
        return {};

    return text.substr(first, text.find_last_not_of(Whitespace) - first + 1);
}

Optional<std::string> ReadReason(rapidjson::Value const& body, std::string_view operation, std::string& reason)
{
    std::string const missing = std::string(operation) + ".reason must be given";
    rapidjson::Value const* value = FindField(body, "reason", "reason");
    if (!value || !value->IsString())
        return missing;

    std::string_view text = TrimWhitespace({ value->GetString(), value->GetStringLength() });
    if (text.empty())
        return missing;

    if (text.size() > MaxItemGrantReasonLength)
        return std::string(operation) + ".reason must be at most " + std::to_string(MaxItemGrantReasonLength) + " bytes";

    reason.assign(text);
    return {};
}

OperationField const* FindOperationField(std::string_view key)
{
    for (OperationField const& field : OperationFields)
        if (key == field.JsonName || key == field.ProtoName)
            return &field;

    return nullptr;
}
}

namespace
{
void WriteBody(JsonWriter& writer, ServerStatusResponse const& status)
{
    writer.Key("serverStatus");
    writer.StartObject();
    writer.Key("uptimeSeconds"); writer.Uint(status.UptimeSeconds);
    writer.Key("playersOnline"); writer.Uint(status.PlayersOnline);
    writer.Key("playersOnlineMax"); writer.Uint(status.PlayersOnlineMax);
    writer.Key("playersQueued"); writer.Uint(status.PlayersQueued);
    writer.Key("updateDiffAvgMs"); writer.Uint(status.UpdateDiffAvgMs);
    writer.Key("updateDiffMaxMs"); writer.Uint(status.UpdateDiffMaxMs);
    writer.Key("mapsLoaded"); writer.Uint(status.MapsLoaded);
    writer.Key("instancesLoaded"); writer.Uint(status.InstancesLoaded);
    writer.Key("build"); writer.Uint(status.Build);
    writer.Key("ruleset"); WriteString(writer, status.Ruleset);
    writer.Key("revision"); WriteString(writer, status.Revision);
    writer.Key("serverVersion"); WriteString(writer, status.ServerVersion);
    writer.Key("realmId"); writer.Uint(status.RealmId);
    writer.Key("shuttingDown"); writer.Bool(status.ShuttingDown);
    writer.Key("shutdownInSeconds"); writer.Uint(status.ShutdownInSeconds);
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, ScheduleShutdownResponse const& scheduled)
{
    writer.Key("scheduleShutdown");
    writer.StartObject();
    writer.Key("shutdownInSeconds"); writer.Uint(scheduled.ShutdownInSeconds);
    writer.Key("restart"); writer.Bool(scheduled.Restart);
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, CancelShutdownResponse const& cancelled)
{
    writer.Key("cancelShutdown");
    writer.StartObject();
    writer.Key("wasScheduled"); writer.Bool(cancelled.WasScheduled);
    writer.Key("secondsLeft"); writer.Uint(cancelled.SecondsLeft);
    writer.EndObject();
}

void WriteOnlinePlayer(JsonWriter& writer, OnlinePlayer const& player)
{
    writer.StartObject();
    writer.Key("guid"); WriteUInt64(writer, player.Guid);
    writer.Key("name"); WriteString(writer, player.Name);
    writer.Key("accountId"); writer.Uint(player.AccountId);
    writer.Key("level"); writer.Uint(player.Level);
    writer.Key("race"); writer.Uint(player.Race);
    writer.Key("classId"); writer.Uint(player.ClassId);
    writer.Key("gender"); writer.Uint(player.Gender);
    writer.Key("mapId"); writer.Uint(player.MapId);
    writer.Key("mapName"); WriteString(writer, player.MapName);
    writer.Key("zoneId"); writer.Uint(player.ZoneId);
    writer.Key("zoneName"); WriteString(writer, player.ZoneName);
    writer.Key("areaId"); writer.Uint(player.AreaId);
    writer.Key("areaName"); WriteString(writer, player.AreaName);
    writer.Key("instanceId"); writer.Uint(player.InstanceId);
    writer.Key("positionX"); writer.Double(player.PositionX);
    writer.Key("positionY"); writer.Double(player.PositionY);
    writer.Key("positionZ"); writer.Double(player.PositionZ);
    writer.Key("orientation"); writer.Double(player.Orientation);
    writer.Key("guildGuid"); WriteUInt64(writer, player.GuildGuid);
    writer.Key("guildName"); WriteString(writer, player.GuildName);
    writer.Key("groupLeaderGuid"); WriteUInt64(writer, player.GroupLeaderGuid);
    writer.Key("groupSize"); writer.Uint(player.GroupSize);
    writer.Key("money"); WriteUInt64(writer, player.Money);
    writer.Key("totalPlayedSeconds"); writer.Uint(player.TotalPlayedSeconds);
    writer.Key("levelPlayedSeconds"); writer.Uint(player.LevelPlayedSeconds);
    writer.Key("latencyMs"); writer.Uint(player.LatencyMs);
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, ListOnlinePlayersResponse const& online)
{
    writer.Key("listOnlinePlayers");
    writer.StartObject();
    writer.Key("players");
    writer.StartArray();
    for (OnlinePlayer const& player : online.Players)
        WriteOnlinePlayer(writer, player);
    writer.EndArray();
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, GetCharacterResponse const& character)
{
    writer.Key("getCharacter");
    writer.StartObject();
    writer.Key("online"); writer.Bool(character.Player.has_value());
    if (character.Player)
    {
        writer.Key("player");
        WriteOnlinePlayer(writer, *character.Player);
    }
    writer.EndObject();
}

void WriteItemTooltip(JsonWriter& writer, ItemTooltip const& item)
{
    writer.StartObject();
    writer.Key("itemId"); writer.Uint(item.ItemId);
    writer.Key("name"); WriteString(writer, item.Name);
    writer.Key("quality"); writer.Uint(item.Quality);
    writer.Key("itemLevel"); writer.Uint(item.ItemLevel);
    writer.Key("requiredLevel"); writer.Uint(item.RequiredLevel);
    writer.Key("itemClass"); writer.Uint(item.ItemClass);
    writer.Key("itemSubclass"); writer.Uint(item.ItemSubclass);
    writer.Key("inventoryType"); writer.Uint(item.InventoryType);
    writer.Key("bonding"); writer.Uint(item.Bonding);
    writer.Key("armor"); writer.Uint(item.Armor);
    writer.Key("damageMin"); writer.Double(item.DamageMin);
    writer.Key("damageMax"); writer.Double(item.DamageMax);
    writer.Key("delayMs"); writer.Uint(item.DelayMs);
    writer.Key("stats");
    writer.StartArray();
    for (ItemStat const& stat : item.Stats)
    {
        writer.StartObject();
        writer.Key("type"); writer.Int(stat.Type);
        writer.Key("value"); writer.Int(stat.Value);
        writer.EndObject();
    }
    writer.EndArray();
    writer.Key("spells");
    writer.StartArray();
    for (ItemSpell const& spell : item.Spells)
    {
        writer.StartObject();
        writer.Key("spellId"); writer.Uint(spell.SpellId);
        writer.Key("trigger"); writer.Uint(spell.Trigger);
        writer.Key("description"); WriteString(writer, spell.Description);
        writer.EndObject();
    }
    writer.EndArray();
    writer.Key("maxDurability"); writer.Uint(item.MaxDurability);
    writer.Key("containerSlots"); writer.Uint(item.ContainerSlots);
    writer.Key("maxStack"); writer.Uint(item.MaxStack);
    writer.Key("sellPrice"); WriteUInt64(writer, item.SellPrice);
    writer.Key("allowableClass"); writer.Int(item.AllowableClass);
    writer.Key("description"); WriteString(writer, item.Description);
    writer.Key("iconFileDataId"); writer.Uint(item.IconFileDataId);
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, GetItemTooltipsResponse const& tooltips)
{
    writer.Key("getItemTooltips");
    writer.StartObject();
    writer.Key("items");
    writer.StartArray();
    for (ItemTooltip const& item : tooltips.Items)
        WriteItemTooltip(writer, item);
    writer.EndArray();
    writer.Key("unknownItemIds");
    writer.StartArray();
    for (uint32 itemId : tooltips.UnknownItemIds)
        writer.Uint(itemId);
    writer.EndArray();
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, SetAccountPermissionResponse const& changed)
{
    writer.Key("setAccountPermission");
    writer.StartObject();
    writer.Key("previousState"); WriteString(writer, AccountPermissionStateNameOf(changed.PreviousState));
    writer.Key("sessionRefreshed"); writer.Bool(changed.SessionRefreshed);
    writer.EndObject();
}

void WriteMailIds(JsonWriter& writer, std::vector<uint64> const& mailIds)
{
    writer.Key("mailIds");
    writer.StartArray();
    for (uint64 mailId : mailIds)
        WriteUInt64(writer, mailId);
    writer.EndArray();
}

void WriteBody(JsonWriter& writer, GiveItemResponse const& given)
{
    writer.Key("giveItem");
    writer.StartObject();
    writer.Key("delivery"); WriteString(writer, ItemDeliveryName(given.Delivery));
    writer.Key("online"); writer.Bool(given.Online);
    writer.Key("countInBags"); writer.Uint(given.CountInBags);
    writer.Key("countMailed"); writer.Uint(given.CountMailed);
    WriteMailIds(writer, given.MailIds);
    writer.Key("saveFailed"); writer.Bool(given.SaveFailed);
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, SendMailResponse const& sent)
{
    writer.Key("sendMail");
    writer.StartObject();
    writer.Key("online"); writer.Bool(sent.Online);
    WriteMailIds(writer, sent.MailIds);
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, TeleportResult const& teleported)
{
    writer.Key(OperationName(teleported.Op).data());
    writer.StartObject();
    writer.Key("online"); writer.Bool(teleported.Moved.Online);
    writer.Key("mapId"); writer.Uint(teleported.Moved.MapId);
    writer.Key("positionX"); writer.Double(teleported.Moved.PositionX);
    writer.Key("positionY"); writer.Double(teleported.Moved.PositionY);
    writer.Key("positionZ"); writer.Double(teleported.Moved.PositionZ);
    writer.Key("orientation"); writer.Double(teleported.Moved.Orientation);
    writer.Key("zoneId"); writer.Uint(teleported.Moved.ZoneId);
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, SetAtLoginFlagsResponse const& flagged)
{
    writer.Key("setAtLoginFlags");
    writer.StartObject();
    writer.Key("online"); writer.Bool(flagged.Online);
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, RenameCharacterResponse const& renamed)
{
    writer.Key("renameCharacter");
    writer.StartObject();
    writer.Key("previousName"); WriteString(writer, renamed.PreviousName);
    writer.Key("newName"); WriteString(writer, renamed.NewName);
    writer.Key("online"); writer.Bool(renamed.Online);
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, KickResponse const& kicked)
{
    writer.Key("kick");
    writer.StartObject();
    writer.Key("characterName"); WriteString(writer, kicked.CharacterName);
    writer.Key("accountId"); writer.Uint(kicked.AccountId);
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, MuteResponse const& muted)
{
    writer.Key("mute");
    writer.StartObject();
    writer.Key("accountId"); writer.Uint(muted.AccountId);
    writer.Key("online"); writer.Bool(muted.Online);
    writer.Key("durationMinutes"); writer.Uint(muted.DurationMinutes);
    writer.Key("mutedUntilUnix"); WriteInt64(writer, muted.MutedUntilUnix);
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, BanResponse const& banned)
{
    writer.Key("ban");
    writer.StartObject();
    writer.Key("target"); WriteString(writer, BanTargetNameOf(banned.Target));
    writer.Key("accountId"); writer.Uint(banned.AccountId);
    writer.Key("characterName"); WriteString(writer, banned.CharacterName);
    writer.Key("ip"); WriteString(writer, banned.Ip);
    writer.Key("permanent"); writer.Bool(banned.Permanent);
    writer.Key("bannedAtUnix"); WriteInt64(writer, banned.BannedAtUnix);
    writer.Key("unbanAtUnix"); WriteInt64(writer, banned.UnbanAtUnix);
    writer.Key("sessionsKicked"); writer.Uint(banned.SessionsKicked);
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, AddonPushResponse const& pushed)
{
    writer.Key("addonPush");
    writer.StartObject();
    writer.Key("characterName"); WriteString(writer, pushed.CharacterName);
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, AddonNotesResponse const& delivered)
{
    writer.Key("addonNotes");
    writer.StartObject();
    writer.Key("viewerName"); WriteString(writer, delivered.ViewerName);
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, AddonInspectResponse const& delivered)
{
    writer.Key("addonInspect");
    writer.StartObject();
    writer.Key("viewerName"); WriteString(writer, delivered.ViewerName);
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, AddonTicketAnswerResponse const& delivered)
{
    writer.Key("addonTicketAnswer");
    writer.StartObject();
    writer.Key("viewerName"); WriteString(writer, delivered.ViewerName);
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, AnnounceResponse const& announced)
{
    writer.Key("announce");
    writer.StartObject();
    writer.Key("type"); WriteString(writer, AnnounceTypeNameOf(announced.Type));
    writer.Key("recipients"); writer.Uint(announced.Recipients);
    writer.Key("launcherAnnouncementId"); writer.Uint(announced.LauncherAnnouncementId);
    writer.Key("createdAtUnix"); WriteInt64(writer, announced.CreatedAtUnix);
    writer.Key("expiresAtUnix"); WriteInt64(writer, announced.ExpiresAtUnix);
    writer.EndObject();
}

void WriteSpawnInfo(JsonWriter& writer, SpawnInfo const& spawn)
{
    writer.StartObject();
    writer.Key("kind"); WriteString(writer, SpawnKindNameOf(spawn.Kind));
    writer.Key("entry"); writer.Uint(spawn.Entry);
    writer.Key("name"); WriteString(writer, spawn.Name);
    writer.Key("persistent"); writer.Bool(spawn.Persistent);
    writer.Key("spawnId"); WriteUInt64(writer, spawn.SpawnId);
    writer.Key("guid"); WriteString(writer, spawn.Guid);
    writer.Key("mapId"); writer.Uint(spawn.MapId);
    writer.Key("instanceId"); writer.Uint(spawn.InstanceId);
    writer.Key("positionX"); writer.Double(spawn.PositionX);
    writer.Key("positionY"); writer.Double(spawn.PositionY);
    writer.Key("positionZ"); writer.Double(spawn.PositionZ);
    writer.Key("orientation"); writer.Double(spawn.Orientation);
    writer.Key("phaseId"); writer.Uint(spawn.PhaseId);
    writer.Key("gridLoaded"); writer.Bool(spawn.GridLoaded);
    writer.Key("inWorld"); writer.Bool(spawn.InWorld);
    writer.Key("distance"); writer.Double(spawn.Distance);
    writer.Key("despawnAtUnix"); WriteInt64(writer, spawn.DespawnAtUnix);
    writer.Key("liveState"); WriteString(writer, LiveStateNameOf(spawn.State));
    writer.Key("respawnAtUnix"); WriteInt64(writer, spawn.RespawnAtUnix);
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, SpawnResult const& spawned)
{
    writer.Key(OperationName(spawned.Op).data());
    writer.StartObject();
    writer.Key("spawn"); WriteSpawnInfo(writer, spawned.Spawn);
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, DeleteSpawnResponse const& deleted)
{
    writer.Key("deleteSpawn");
    writer.StartObject();
    writer.Key("spawn"); WriteSpawnInfo(writer, deleted.Spawn);
    writer.Key("objectsRemoved"); writer.Uint(deleted.ObjectsRemoved);
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, GetLiveObjectResponse const& live)
{
    writer.Key("getLiveObject");
    writer.StartObject();
    writer.Key("spawn"); WriteSpawnInfo(writer, live.Spawn);
    writer.Key("health"); WriteUInt64(writer, live.Health);
    writer.Key("maxHealth"); WriteUInt64(writer, live.MaxHealth);
    writer.Key("phaseIds");
    writer.StartArray();
    for (uint32 phaseId : live.PhaseIds)
        writer.Uint(phaseId);
    writer.EndArray();
    writer.Key("aiName"); WriteString(writer, live.AiName);
    writer.Key("scriptName"); WriteString(writer, live.ScriptName);
    writer.Key("respawnDelaySeconds"); writer.Uint(live.RespawnDelaySeconds);
    writer.Key("gameObjectState"); writer.Uint(live.GameObjectState);
    writer.Key("lootState"); writer.Uint(live.LootState);
    writer.Key("loadedPositionX"); writer.Double(live.LoadedPositionX);
    writer.Key("loadedPositionY"); writer.Double(live.LoadedPositionY);
    writer.Key("loadedPositionZ"); writer.Double(live.LoadedPositionZ);
    writer.Key("loadedOrientation"); writer.Double(live.LoadedOrientation);
    writer.Key("loadedPhaseId"); writer.Uint(live.LoadedPhaseId);
    writer.EndObject();
}

void WriteQuestHolder(JsonWriter& writer, QuestHolder const& holder)
{
    writer.StartObject();
    writer.Key("guid"); WriteUInt64(writer, holder.Guid);
    writer.Key("name"); WriteString(writer, holder.Name);
    writer.Key("accountId"); writer.Uint(holder.AccountId);
    writer.Key("level"); writer.Uint(holder.Level);
    writer.Key("race"); writer.Uint(holder.Race);
    writer.Key("classId"); writer.Uint(holder.ClassId);
    writer.Key("mapId"); writer.Uint(holder.MapId);
    writer.Key("zoneId"); writer.Uint(holder.ZoneId);
    writer.Key("status"); WriteString(writer, QuestHolderStatusNameOf(holder.Status));
    writer.Key("timerEndsAtUnix"); WriteInt64(writer, holder.TimerEndsAtUnix);
    writer.Key("objectives");
    writer.StartArray();
    for (QuestObjectiveProgress const& objective : holder.Objectives)
    {
        writer.StartObject();
        writer.Key("objectiveId"); writer.Uint(objective.ObjectiveId);
        writer.Key("storageIndex"); writer.Int(objective.StorageIndex);
        writer.Key("type"); writer.Uint(objective.Type);
        writer.Key("objectId"); writer.Int(objective.ObjectId);
        writer.Key("amount"); writer.Int(objective.Amount);
        writer.Key("count"); writer.Int(objective.Count);
        writer.Key("complete"); writer.Bool(objective.Complete);
        writer.Key("description"); WriteString(writer, objective.Description);
        writer.EndObject();
    }
    writer.EndArray();
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, GetQuestHoldersResponse const& holders)
{
    writer.Key("getQuestHolders");
    writer.StartObject();
    writer.Key("questId"); writer.Uint(holders.QuestId);
    writer.Key("found"); writer.Bool(holders.Found);
    writer.Key("title"); WriteString(writer, holders.Title);
    writer.Key("holders");
    writer.StartArray();
    for (QuestHolder const& holder : holders.Holders)
        WriteQuestHolder(writer, holder);
    writer.EndArray();
    writer.EndObject();
}

void WriteLiveUnit(JsonWriter& writer, LiveUnit const& unit)
{
    writer.StartObject();
    writer.Key("guid"); WriteString(writer, unit.Guid);
    writer.Key("name"); WriteString(writer, unit.Name);
    writer.Key("entry"); writer.Uint(unit.Entry);
    writer.Key("characterGuid"); WriteUInt64(writer, unit.CharacterGuid);
    writer.Key("mapId"); writer.Uint(unit.MapId);
    writer.Key("instanceId"); writer.Uint(unit.InstanceId);
    writer.Key("inWorld"); writer.Bool(unit.InWorld);
    writer.EndObject();
}

void WriteActiveAura(JsonWriter& writer, ActiveAura const& aura)
{
    writer.StartObject();
    writer.Key("spellId"); writer.Uint(aura.SpellId);
    writer.Key("spellName"); WriteString(writer, aura.SpellName);
    writer.Key("casterGuid"); WriteString(writer, aura.CasterGuid);
    writer.Key("casterName"); WriteString(writer, aura.CasterName);
    writer.Key("durationMs"); writer.Int(aura.DurationMs);
    writer.Key("maxDurationMs"); writer.Int(aura.MaxDurationMs);
    writer.Key("stacks"); writer.Uint(aura.Stacks);
    writer.Key("charges"); writer.Uint(aura.Charges);
    writer.Key("passive"); writer.Bool(aura.Passive);
    writer.Key("positive"); writer.Bool(aura.Positive);
    writer.Key("slot"); writer.Uint(aura.Slot);
    writer.Key("effects");
    writer.StartArray();
    for (ActiveAuraEffect const& effect : aura.Effects)
    {
        writer.StartObject();
        writer.Key("effectIndex"); writer.Uint(effect.EffectIndex);
        writer.Key("auraType"); writer.Uint(effect.AuraType);
        writer.Key("amount"); writer.Int(effect.Amount);
        writer.Key("baseAmount"); writer.Int(effect.BaseAmount);
        writer.Key("miscValue"); writer.Int(effect.MiscValue);
        writer.Key("periodicTimerMs"); writer.Uint(effect.PeriodicTimerMs);
        writer.Key("tickNumber"); writer.Uint(effect.TickNumber);
        writer.EndObject();
    }
    writer.EndArray();
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, GetAurasResponse const& auras)
{
    writer.Key("getAuras");
    writer.StartObject();
    writer.Key("unit"); WriteLiveUnit(writer, auras.Unit);
    writer.Key("auras");
    writer.StartArray();
    for (ActiveAura const& aura : auras.Auras)
        WriteActiveAura(writer, aura);
    writer.EndArray();
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, GetCooldownsResponse const& cooldowns)
{
    writer.Key("getCooldowns");
    writer.StartObject();
    writer.Key("unit"); WriteLiveUnit(writer, cooldowns.Unit);
    writer.Key("cooldowns");
    writer.StartArray();
    for (SpellCooldown const& cooldown : cooldowns.Cooldowns)
    {
        writer.StartObject();
        writer.Key("spellId"); writer.Uint(cooldown.SpellId);
        writer.Key("spellName"); WriteString(writer, cooldown.SpellName);
        writer.Key("itemId"); writer.Uint(cooldown.ItemId);
        writer.Key("categoryId"); writer.Uint(cooldown.CategoryId);
        writer.Key("remainingMs"); WriteInt64(writer, cooldown.RemainingMs);
        writer.Key("categoryRemainingMs"); WriteInt64(writer, cooldown.CategoryRemainingMs);
        writer.Key("onHold"); writer.Bool(cooldown.OnHold);
        writer.EndObject();
    }
    writer.EndArray();
    writer.Key("charges");
    writer.StartArray();
    for (SpellChargeCooldown const& charge : cooldowns.Charges)
    {
        writer.StartObject();
        writer.Key("categoryId"); writer.Uint(charge.CategoryId);
        writer.Key("consumedCharges"); writer.Uint(charge.ConsumedCharges);
        writer.Key("maxCharges"); writer.Uint(charge.MaxCharges);
        writer.Key("nextChargeMs"); WriteInt64(writer, charge.NextChargeMs);
        writer.EndObject();
    }
    writer.EndArray();
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, ListSpawnsNearResponse const& list)
{
    writer.Key("listSpawnsNear");
    writer.StartObject();
    writer.Key("spawns");
    writer.StartArray();
    for (SpawnInfo const& spawn : list.Spawns)
        WriteSpawnInfo(writer, spawn);
    writer.EndArray();
    writer.Key("totalFound"); writer.Uint(list.TotalFound);
    writer.Key("truncated"); writer.Bool(list.Truncated);
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, ListCommandsResponse const& list)
{
    writer.Key("listCommands");
    writer.StartObject();
    writer.Key("commands");
    writer.StartArray();
    for (CommandInfo const& command : list.Commands)
    {
        writer.StartObject();
        writer.Key("name"); WriteString(writer, command.Name);
        writer.Key("help"); WriteString(writer, command.Help);
        writer.Key("permission"); writer.Uint(command.Permission);
        writer.EndObject();
    }
    writer.EndArray();
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, RunCommandResponse const& run)
{
    writer.Key("runCommand");
    writer.StartObject();
    writer.Key("command"); WriteString(writer, run.Command);
    writer.Key("success"); writer.Bool(run.Success);
    writer.Key("output");
    writer.StartArray();
    for (std::string const& line : run.Output)
        WriteString(writer, line);
    writer.EndArray();
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, ListReloadTablesResponse const& list)
{
    writer.Key("listReloadTables");
    writer.StartObject();
    writer.Key("tables");
    writer.StartArray();
    for (ReloadTableInfo const& table : list.Tables)
    {
        writer.StartObject();
        writer.Key("name"); WriteString(writer, table.Name);
        writer.Key("permission"); writer.Uint(table.Permission);
        writer.Key("needsEntries"); writer.Bool(table.NeedsEntries);
        writer.EndObject();
    }
    writer.EndArray();
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, ReloadTableResponse const& reload)
{
    writer.Key("reloadTable");
    writer.StartObject();
    writer.Key("table"); WriteString(writer, reload.Table);
    writer.Key("success"); writer.Bool(reload.Success);
    writer.Key("output");
    writer.StartArray();
    for (std::string const& line : reload.Output)
        WriteString(writer, line);
    writer.EndArray();
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, ReloadShopResponse const& reload)
{
    writer.Key("reloadShop");
    writer.StartObject();
    writer.Key("tabs"); writer.Uint(reload.Tabs);
    writer.Key("products"); writer.Uint(reload.Products);
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, CancelGoldListingResponse const& cancelled)
{
    writer.Key("cancelGoldListing");
    writer.StartObject();
    writer.Key("listingId"); writer.Uint(cancelled.ListingId);
    writer.Key("sellerAccount"); writer.Uint(cancelled.SellerAccount);
    writer.Key("sellerGuid"); WriteUInt64(writer, cancelled.SellerGuid);
    writer.Key("gold"); writer.Uint(cancelled.Gold);
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, GetTemplateResponse const& found)
{
    writer.Key("getTemplate");
    writer.StartObject();
    writer.Key("kind"); WriteString(writer, TemplateKindNameOf(found.Kind));
    writer.Key("id"); writer.Uint(found.Id);
    writer.Key("found"); writer.Bool(found.Found);
    writer.Key("fields");
    writer.StartArray();
    for (TemplateField const& field : found.Fields)
    {
        writer.StartObject();
        writer.Key("name"); WriteString(writer, field.Name);
        writer.Key("value"); WriteString(writer, field.Value);
        writer.EndObject();
    }
    writer.EndArray();
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, GetSpellInfoResponse const& found)
{
    writer.Key("getSpellInfo");
    writer.StartObject();
    writer.Key("spellId"); writer.Uint(found.SpellId);
    writer.Key("difficulty"); writer.Uint(found.Difficulty);
    writer.Key("found"); writer.Bool(found.Found);
    writer.Key("provenanceRecorded"); writer.Bool(found.ProvenanceRecorded);
    writer.Key("fields");
    writer.StartArray();
    for (SpellInfoField const& field : found.Fields)
    {
        writer.StartObject();
        writer.Key("name"); WriteString(writer, field.Name);
        writer.Key("value"); WriteString(writer, field.Value);
        writer.Key("layer"); WriteString(writer, SpellLayerNameOf(field.Layer));
        writer.Key("source"); WriteString(writer, field.Source);
        writer.Key("below");
        writer.StartArray();
        for (SpellLayerValue const& below : field.Below)
        {
            writer.StartObject();
            writer.Key("layer"); WriteString(writer, SpellLayerNameOf(below.Layer));
            writer.Key("source"); WriteString(writer, below.Source);
            writer.Key("value"); WriteString(writer, below.Value);
            writer.EndObject();
        }
        writer.EndArray();
        writer.EndObject();
    }
    writer.EndArray();
    writer.EndObject();
}

void WriteBody(JsonWriter& writer, Rejection const& rejection)
{
    WriteRejection(writer, rejection);
}
}

AdminResponse Reject(std::string requestId, RejectionCode code, std::string message)
{
    return { .RequestId = std::move(requestId), .Result = Rejection{ .Code = code, .Message = std::move(message) } };
}

AdminResponse Reject(std::string requestId, RejectionCode code, RejectionDetail detail, std::string message)
{
    return { .RequestId = std::move(requestId), .Result = Rejection{ .Code = code, .Message = std::move(message), .Detail = detail } };
}

std::string ToJson(AdminResponse const& response)
{
    rapidjson::StringBuffer buffer;
    JsonWriter writer(buffer);
    writer.StartObject();
    writer.Key("requestId");
    WriteString(writer, response.RequestId);
    std::visit([&writer](auto const& result) { WriteBody(writer, result); }, response.Result);
    writer.EndObject();
    return { buffer.GetString(), buffer.GetSize() };
}

uint32 HttpStatusFor(AdminResponse const& response)
{
    return HttpStatusFor(std::get_if<Rejection>(&response.Result));
}

std::string ToJson(HandshakeResponse const& response)
{
    rapidjson::StringBuffer buffer;
    JsonWriter writer(buffer);
    writer.StartObject();
    writer.Key("serverVersion");
    WriteApiVersion(writer, response.ServerVersion);
    writer.Key("serverBuild"); WriteString(writer, response.ServerBuild);
    writer.Key("realmId"); writer.Uint(response.RealmId);
    writer.EndObject();
    return { buffer.GetString(), buffer.GetSize() };
}

namespace
{
template <typename PlayerEvent>
void WritePlayerEvent(JsonWriter& writer, char const* key, PlayerEvent const& event)
{
    writer.Key(key);
    writer.StartObject();
    writer.Key("characterGuid"); WriteUInt64(writer, event.CharacterGuid);
    writer.Key("characterName"); WriteString(writer, event.CharacterName);
    writer.Key("accountId"); writer.Uint(event.AccountId);
    writer.Key("playersOnline"); writer.Uint(event.PlayersOnline);
    writer.EndObject();
}

void WriteKind(JsonWriter& writer, PlayerLoginEvent const& event)
{
    WritePlayerEvent(writer, "playerLogin", event);
}

void WriteKind(JsonWriter& writer, PlayerLogoutEvent const& event)
{
    WritePlayerEvent(writer, "playerLogout", event);
}

void WriteKind(JsonWriter& writer, ShutdownCountdownEvent const& event)
{
    writer.Key("shutdownCountdown");
    writer.StartObject();
    writer.Key("secondsLeft"); writer.Uint(event.SecondsLeft);
    writer.Key("restart"); writer.Bool(event.Restart);
    writer.Key("reason"); WriteString(writer, event.Reason);
    writer.EndObject();
}

void WriteKind(JsonWriter& writer, ShutdownCancelledEvent const&)
{
    writer.Key("shutdownCancelled");
    writer.StartObject();
    writer.EndObject();
}

void WriteKind(JsonWriter& writer, AddonActionEvent const& event)
{
    writer.Key("addonAction");
    writer.StartObject();
    writer.Key("battlenetAccountId"); writer.Uint(event.BattlenetAccountId);
    writer.Key("gameAccountId"); writer.Uint(event.GameAccountId);
    writer.Key("characterGuid"); WriteUInt64(writer, event.CharacterGuid);
    writer.Key("action"); WriteString(writer, event.Action);
    writer.Key("targetGuid"); WriteUInt64(writer, event.TargetGuid);
    writer.Key("targetName"); WriteString(writer, event.TargetName);
    writer.Key("parametersJson"); WriteString(writer, event.ParametersJson);
    writer.Key("reason"); WriteString(writer, event.Reason);
    writer.Key("result"); WriteString(writer, event.Result);
    writer.Key("messageId"); writer.Uint(event.MessageId);
    writer.EndObject();
}

void WriteKind(JsonWriter& writer, AddonCharacterViewedEvent const& event)
{
    writer.Key("addonCharacterViewed");
    writer.StartObject();
    writer.Key("battlenetAccountId"); writer.Uint(event.BattlenetAccountId);
    writer.Key("gameAccountId"); writer.Uint(event.GameAccountId);
    writer.Key("viewerGuid"); WriteUInt64(writer, event.ViewerGuid);
    writer.Key("characterGuid"); WriteUInt64(writer, event.CharacterGuid);
    writer.EndObject();
}

void WriteKind(JsonWriter& writer, AddonEntityInspectedEvent const& event)
{
    writer.Key("addonEntityInspected");
    writer.StartObject();
    writer.Key("battlenetAccountId"); writer.Uint(event.BattlenetAccountId);
    writer.Key("gameAccountId"); writer.Uint(event.GameAccountId);
    writer.Key("viewerGuid"); WriteUInt64(writer, event.ViewerGuid);
    writer.Key("kind"); WriteString(writer, InspectKindNameOf(event.Kind));
    writer.Key("entry"); writer.Uint(event.Entry);
    writer.EndObject();
}

void WriteKind(JsonWriter& writer, AddonTicketRequestedEvent const& event)
{
    writer.Key("addonTicketRequested");
    writer.StartObject();
    writer.Key("battlenetAccountId"); writer.Uint(event.BattlenetAccountId);
    writer.Key("gameAccountId"); writer.Uint(event.GameAccountId);
    writer.Key("viewerGuid"); WriteUInt64(writer, event.ViewerGuid);
    writer.Key("action"); WriteString(writer, AddonTicketActionNameOf(event.Action));
    writer.Key("ticketId"); writer.Uint(event.TicketId);
    writer.Key("messageId"); writer.Uint(event.MessageId);
    writer.EndObject();
}

void WriteKind(JsonWriter& writer, TicketCreatedEvent const& event)
{
    writer.Key("ticketCreated");
    writer.StartObject();
    writer.Key("ticketId"); writer.Uint(event.TicketId);
    writer.Key("category"); WriteString(writer, event.Category);
    writer.Key("subject"); WriteString(writer, event.Subject);
    writer.Key("characterGuid"); WriteUInt64(writer, event.CharacterGuid);
    writer.Key("characterName"); WriteString(writer, event.CharacterName);
    writer.Key("notified"); writer.Uint(event.Notified);
    writer.EndObject();
}
}

std::string ToJson(Event const& event)
{
    rapidjson::StringBuffer buffer;
    JsonWriter writer(buffer);
    writer.StartObject();
    writer.Key("realmId"); writer.Uint(event.RealmId);
    writer.Key("occurredAtUnix"); WriteInt64(writer, event.OccurredAtUnix);
    std::visit([&writer](auto const& kind) { WriteKind(writer, kind); }, event.Kind);
    writer.EndObject();
    return { buffer.GetString(), buffer.GetSize() };
}

namespace
{
Optional<std::string> ReadScheduleShutdown(rapidjson::Value const& body, ScheduleShutdownRequest& request)
{
    Optional<uint32> delay = ReadUInt32(FindField(body, "delaySeconds", "delay_seconds"));
    if (!delay || *delay < 1 || *delay > MaxShutdownDelaySeconds)
        return "scheduleShutdown.delaySeconds must be 1 to " + std::to_string(MaxShutdownDelaySeconds);

    request.DelaySeconds = *delay;

    if (rapidjson::Value const* restart = FindField(body, "restart", "restart"))
    {
        if (!restart->IsBool())
            return "scheduleShutdown.restart must be true or false";

        request.Restart = restart->GetBool();
    }

    if (rapidjson::Value const* reason = FindField(body, "reason", "reason"))
    {
        if (!reason->IsString())
            return "scheduleShutdown.reason must be text";

        if (reason->GetStringLength() > MaxShutdownReasonLength)
            return "scheduleShutdown.reason must be at most " + std::to_string(MaxShutdownReasonLength) + " bytes";

        request.Reason.assign(reason->GetString(), reason->GetStringLength());
    }

    return {};
}

Optional<std::string> ReadGetCharacter(rapidjson::Value const& body, GetCharacterRequest& request)
{
    Optional<uint64> guid = ReadUInt64(FindField(body, "guid", "guid"));
    if (!guid || !*guid)
        return "getCharacter.guid must be a positive character guid";

    request.Guid = *guid;
    return {};
}

Optional<std::string> ReadGetItemTooltips(rapidjson::Value const& body, GetItemTooltipsRequest& request)
{
    std::string const limits = "getItemTooltips.itemIds must list 1 to " + std::to_string(MaxItemTooltipIds) + " item ids";
    rapidjson::Value const* itemIds = FindField(body, "itemIds", "item_ids");
    if (!itemIds || !itemIds->IsArray())
        return limits;

    if (itemIds->Empty() || itemIds->Size() > MaxItemTooltipIds)
        return limits;

    for (rapidjson::Value const& value : itemIds->GetArray())
    {
        Optional<uint32> itemId = ReadUInt32(&value);
        if (!itemId)
            return "getItemTooltips.itemIds must hold unsigned 32-bit item ids";

        if (std::ranges::find(request.ItemIds, *itemId) == request.ItemIds.end())
            request.ItemIds.push_back(*itemId);
    }

    return {};
}

Optional<std::string> ReadSetAccountPermission(rapidjson::Value const& body, uint32 operatorAccountId, SetAccountPermissionRequest& request)
{
    Optional<uint32> gameAccountId = ReadUInt32(FindField(body, "gameAccountId", "game_account_id"));
    if (!gameAccountId || !*gameAccountId)
        return "setAccountPermission.gameAccountId must be a positive game account id";

    if (*gameAccountId == operatorAccountId)
        return "setAccountPermission.gameAccountId must not be the operator's own game account";

    Optional<uint32> permissionId = ReadUInt32(FindField(body, "permissionId", "permission_id"));
    if (!permissionId || *permissionId < MinManageablePermission || *permissionId > MaxManageablePermission)
        return "setAccountPermission.permissionId must be an admin permission " + std::to_string(MinManageablePermission) + " to "
            + std::to_string(MaxManageablePermission);

    Optional<AccountPermissionState> state = ReadAccountPermissionState(FindField(body, "state", "state"));
    if (!state || *state == AccountPermissionState::Unspecified)
        return "setAccountPermission.state must be ACCOUNT_PERMISSION_STATE_GRANTED, ACCOUNT_PERMISSION_STATE_DENIED or ACCOUNT_PERMISSION_STATE_REVOKED";

    rapidjson::Value const* reason = FindField(body, "reason", "reason");
    if (!reason || !reason->IsString())
        return "setAccountPermission.reason must be given";

    std::string_view text = TrimWhitespace({ reason->GetString(), reason->GetStringLength() });
    if (text.empty())
        return "setAccountPermission.reason must be given";

    if (text.size() > MaxPermissionChangeReasonLength)
        return "setAccountPermission.reason must be at most " + std::to_string(MaxPermissionChangeReasonLength) + " bytes";

    request.GameAccountId = *gameAccountId;
    request.PermissionId = *permissionId;
    request.State = *state;
    request.Reason.assign(text);
    return {};
}

Optional<std::string> ReadGiveItem(rapidjson::Value const& body, GiveItemRequest& request)
{
    Optional<uint64> guid = ReadUInt64(FindField(body, "characterGuid", "character_guid"));
    if (!guid || !*guid)
        return "giveItem.characterGuid must be a positive character guid";

    Optional<uint32> itemId = ReadUInt32(FindField(body, "itemId", "item_id"));
    if (!itemId || !*itemId)
        return "giveItem.itemId must be a positive item id";

    Optional<uint32> count = ReadUInt32(FindField(body, "count", "count"));
    if (!count || !*count)
        return "giveItem.count must be at least 1";

    if (Optional<std::string> invalid = ReadReason(body, "giveItem", request.Reason))
        return invalid;

    request.CharacterGuid = *guid;
    request.ItemId = *itemId;
    request.Count = *count;
    return {};
}

Optional<std::string> ReadMailItems(rapidjson::Value const* items, std::vector<ItemGrant>& grants)
{
    if (!items)
        return {};

    if (!items->IsArray())
        return "sendMail.items must be a list of items";

    for (rapidjson::SizeType i = 0; i < items->Size(); ++i)
    {
        rapidjson::Value const& item = (*items)[i];
        std::string const field = "sendMail.items[" + std::to_string(i) + "]";
        if (!item.IsObject())
            return field + " must be an object";

        Optional<uint32> itemId = ReadUInt32(FindField(item, "itemId", "item_id"));
        if (!itemId || !*itemId)
            return field + ".itemId must be a positive item id";

        Optional<uint32> count = ReadUInt32(FindField(item, "count", "count"));
        if (!count || !*count)
            return field + ".count must be at least 1";

        grants.push_back({ .ItemId = *itemId, .Count = *count });
    }

    return {};
}

Optional<std::string> ReadSendMail(rapidjson::Value const& body, SendMailRequest& request)
{
    Optional<uint64> guid = ReadUInt64(FindField(body, "characterGuid", "character_guid"));
    if (!guid || !*guid)
        return "sendMail.characterGuid must be a positive character guid";

    std::string const subjectLimits = "sendMail.subject must be 1 to " + std::to_string(MaxMailSubjectLength) + " bytes of text";
    rapidjson::Value const* subject = FindField(body, "subject", "subject");
    if (!subject || !subject->IsString())
        return subjectLimits;

    std::string_view subjectText = TrimWhitespace({ subject->GetString(), subject->GetStringLength() });
    if (subjectText.empty() || subjectText.size() > MaxMailSubjectLength)
        return subjectLimits;

    std::string_view bodyText;
    if (rapidjson::Value const* text = FindField(body, "body", "body"))
    {
        if (!text->IsString() || text->GetStringLength() > MaxMailBodyLength)
            return "sendMail.body must be at most " + std::to_string(MaxMailBodyLength) + " bytes of text";

        bodyText = { text->GetString(), text->GetStringLength() };
    }

    uint64 money = 0;
    if (rapidjson::Value const* value = FindField(body, "money", "money"))
    {
        Optional<uint64> copper = ReadUInt64(value);
        if (!copper || *copper > MaxMailMoney)
            return "sendMail.money must be 0 to " + std::to_string(MaxMailMoney) + " copper";

        money = *copper;
    }

    std::vector<ItemGrant> items;
    if (Optional<std::string> invalid = ReadMailItems(FindField(body, "items", "items"), items))
        return invalid;

    if (TrimWhitespace(bodyText).empty() && !money && items.empty())
        return "sendMail needs a body, money or items";

    if (Optional<std::string> invalid = ReadReason(body, "sendMail", request.Reason))
        return invalid;

    request.CharacterGuid = *guid;
    request.Subject.assign(subjectText);
    request.Body.assign(bodyText);
    request.Money = money;
    request.Items = std::move(items);
    return {};
}

Optional<uint64> ReadCharacterGuid(rapidjson::Value const& body, std::string_view operation, char const* jsonName, char const* protoName,
    std::string& invalid)
{
    Optional<uint64> guid = ReadUInt64(FindField(body, jsonName, protoName));
    if (!guid || !*guid)
    {
        invalid = std::string(operation) + "." + jsonName + " must be a positive character guid";
        return {};
    }

    return guid;
}

Optional<float> ReadFloat(rapidjson::Value const* value)
{
    if (!value)
        return 0.0f;

    double number = 0.0;
    if (value->IsNumber())
        number = value->GetDouble();
    else if (value->IsString())
    {
        std::string_view text(value->GetString(), value->GetStringLength());
        auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), number);
        if (error != std::errc() || end != text.data() + text.size() || text.empty())
            return {};
    }
    else
        return {};

    if (!std::isfinite(number) || std::fabs(number) > std::numeric_limits<float>::max())
        return {};

    return float(number);
}

Optional<std::string> ReadTeleport(rapidjson::Value const& body, TeleportRequest& request)
{
    std::string invalid;
    Optional<uint64> guid = ReadCharacterGuid(body, "teleport", "characterGuid", "character_guid", invalid);
    if (!guid)
        return invalid;

    uint32 mapId = 0;
    if (rapidjson::Value const* value = FindField(body, "mapId", "map_id"))
    {
        Optional<uint32> id = ReadUInt32(value);
        if (!id)
            return "teleport.mapId must be a map id";

        mapId = *id;
    }

    struct Coordinate
    {
        char const* JsonName;
        char const* ProtoName;
        float* Target;
    };

    for (Coordinate coordinate : { Coordinate{ "positionX", "position_x", &request.PositionX }, Coordinate{ "positionY", "position_y", &request.PositionY },
        Coordinate{ "positionZ", "position_z", &request.PositionZ }, Coordinate{ "orientation", "orientation", &request.Orientation } })
    {
        Optional<float> number = ReadFloat(FindField(body, coordinate.JsonName, coordinate.ProtoName));
        if (!number)
            return std::string("teleport.") + coordinate.JsonName + " must be a finite number";

        *coordinate.Target = *number;
    }

    if (Optional<std::string> missing = ReadReason(body, "teleport", request.Reason))
        return missing;

    request.CharacterGuid = *guid;
    request.MapId = mapId;
    return {};
}

Optional<std::string> ReadTeleportToPlayer(rapidjson::Value const& body, TeleportToPlayerRequest& request)
{
    std::string invalid;
    Optional<uint64> guid = ReadCharacterGuid(body, "teleportToPlayer", "characterGuid", "character_guid", invalid);
    if (!guid)
        return invalid;

    Optional<uint64> target = ReadCharacterGuid(body, "teleportToPlayer", "targetCharacterGuid", "target_character_guid", invalid);
    if (!target)
        return invalid;

    if (*target == *guid)
        return "teleportToPlayer.targetCharacterGuid must name another character";

    if (Optional<std::string> missing = ReadReason(body, "teleportToPlayer", request.Reason))
        return missing;

    request.CharacterGuid = *guid;
    request.TargetCharacterGuid = *target;
    return {};
}

template <typename Request>
Optional<std::string> ReadCharacterAndReason(rapidjson::Value const& body, std::string_view operation, Request& request)
{
    std::string invalid;
    Optional<uint64> guid = ReadCharacterGuid(body, operation, "characterGuid", "character_guid", invalid);
    if (!guid)
        return invalid;

    if (Optional<std::string> missing = ReadReason(body, operation, request.Reason))
        return missing;

    request.CharacterGuid = *guid;
    return {};
}

Optional<std::string> ReadSetAtLoginFlags(rapidjson::Value const& body, SetAtLoginFlagsRequest& request)
{
    std::string invalid;
    Optional<uint64> guid = ReadCharacterGuid(body, "setAtLoginFlags", "characterGuid", "character_guid", invalid);
    if (!guid)
        return invalid;

    bool rename = false;
    bool customize = false;
    for (auto [name, target] : { std::pair{ "rename", &rename }, std::pair{ "customize", &customize } })
    {
        rapidjson::Value const* value = FindField(body, name, name);
        if (!value)
            continue;

        if (!value->IsBool())
            return std::string("setAtLoginFlags.") + name + " must be true or false";

        *target = value->GetBool();
    }

    if (!rename && !customize)
        return "setAtLoginFlags needs rename, customize or both";

    if (Optional<std::string> missing = ReadReason(body, "setAtLoginFlags", request.Reason))
        return missing;

    request.CharacterGuid = *guid;
    request.Rename = rename;
    request.Customize = customize;
    return {};
}

Optional<std::string> ReadRenameCharacter(rapidjson::Value const& body, RenameCharacterRequest& request)
{
    std::string invalid;
    Optional<uint64> guid = ReadCharacterGuid(body, "renameCharacter", "characterGuid", "character_guid", invalid);
    if (!guid)
        return invalid;

    std::string const limits = "renameCharacter.newName must be 1 to " + std::to_string(MaxCharacterNameLength) + " bytes of text";
    rapidjson::Value const* name = FindField(body, "newName", "new_name");
    if (!name || !name->IsString())
        return limits;

    std::string_view text = TrimWhitespace({ name->GetString(), name->GetStringLength() });
    if (text.empty() || text.size() > MaxCharacterNameLength)
        return limits;

    if (Optional<std::string> missing = ReadReason(body, "renameCharacter", request.Reason))
        return missing;

    request.CharacterGuid = *guid;
    request.NewName.assign(text);
    return {};
}

Optional<std::string> ReadMute(rapidjson::Value const& body, MuteRequest& request)
{
    std::string invalid;
    Optional<uint64> guid = ReadCharacterGuid(body, "mute", "characterGuid", "character_guid", invalid);
    if (!guid)
        return invalid;

    Optional<uint32> minutes = ReadUInt32(FindField(body, "durationMinutes", "duration_minutes"));
    if (!minutes || *minutes < 1 || *minutes > MaxMuteMinutes)
        return "mute.durationMinutes must be 1 to " + std::to_string(MaxMuteMinutes);

    if (Optional<std::string> missing = ReadReason(body, "mute", request.Reason))
        return missing;

    request.CharacterGuid = *guid;
    request.DurationMinutes = *minutes;
    return {};
}

Optional<std::string> ReadBan(rapidjson::Value const& body, BanRequest& request)
{
    std::string invalid;
    Optional<uint64> guid = ReadCharacterGuid(body, "ban", "characterGuid", "character_guid", invalid);
    if (!guid)
        return invalid;

    Optional<BanTarget> target = ReadBanTarget(FindField(body, "target", "target"));
    if (!target || *target == BanTarget::Unspecified)
        return std::string("ban.target must be BAN_TARGET_ACCOUNT, BAN_TARGET_CHARACTER or BAN_TARGET_IP");

    uint32 duration = 0;
    if (rapidjson::Value const* field = FindField(body, "durationSeconds", "duration_seconds"); field && !field->IsNull())
    {
        Optional<uint32> seconds = ReadUInt32(field);
        if (!seconds)
            return std::string("ban.durationSeconds must be a number of seconds, 0 for a permanent ban");
        duration = *seconds;
    }

    if (Optional<std::string> missing = ReadReason(body, "ban", request.Reason))
        return missing;

    request.CharacterGuid = *guid;
    request.Target = *target;
    request.DurationSeconds = duration;
    return {};
}

Optional<std::string> ReadAnnounce(rapidjson::Value const& body, AnnounceRequest& request)
{
    Optional<AnnounceType> type = ReadAnnounceType(FindField(body, "type", "type"));
    if (!type || *type == AnnounceType::Unspecified)
        return std::string("announce.type must be ANNOUNCE_TYPE_CHAT, ANNOUNCE_TYPE_NOTIFY, ANNOUNCE_TYPE_RAID_WARNING or ANNOUNCE_TYPE_LAUNCHER");

    std::string const limits = "announce.text must be 1 to " + std::to_string(MaxAnnounceTextLength) + " characters of UTF-8 text";
    rapidjson::Value const* text = FindField(body, "text", "text");
    if (!text || !text->IsString())
        return limits;

    std::string trimmed(TrimWhitespace({ text->GetString(), text->GetStringLength() }));
    std::size_t length = utf8length(trimmed);
    if (!length || length > MaxAnnounceTextLength)
        return limits;

    uint32 duration = 0;
    if (rapidjson::Value const* field = FindField(body, "durationSeconds", "duration_seconds"); field && !field->IsNull())
    {
        Optional<uint32> seconds = ReadUInt32(field);
        if (!seconds)
            return std::string("announce.durationSeconds must be a number of seconds, 0 for the default of one day");
        duration = *seconds;
    }

    request.Type = *type;
    request.Text = std::move(trimmed);
    request.DurationSeconds = duration;
    return {};
}

Optional<std::string> ReadAddonPushText(rapidjson::Value const& body, char const* name, std::size_t maxBytes, std::string& text)
{
    std::string const limits = std::string("addonPush.") + name + " must be 1 to " + std::to_string(maxBytes) + " bytes of UTF-8 text without control characters";
    rapidjson::Value const* value = FindField(body, name, name);
    if (!value || !value->IsString())
        return limits;

    std::string trimmed(TrimWhitespace({ value->GetString(), value->GetStringLength() }));
    if (trimmed.empty() || trimmed.size() > maxBytes || !utf8length(trimmed))
        return limits;

    if (std::ranges::any_of(trimmed, [](char c) { return uint8(c) < 0x20 || uint8(c) == 0x7F; }))
        return limits;

    text = std::move(trimmed);
    return {};
}

Optional<std::string> ReadAddonPush(rapidjson::Value const& body, AddonPushRequest& request)
{
    std::string invalid;
    Optional<uint64> guid = ReadCharacterGuid(body, "addonPush", "characterGuid", "character_guid", invalid);
    if (!guid)
        return invalid;

    Optional<AddonPushKind> kind = ReadAddonPushKind(FindField(body, "kind", "kind"));
    if (!kind || *kind == AddonPushKind::Unspecified)
        return std::string("addonPush.kind must be ADDON_PUSH_KIND_MESSAGE or ADDON_PUSH_KIND_TASK");

    if (Optional<std::string> error = ReadAddonPushText(body, "text", MaxAddonPushTextBytes, request.Text))
        return error;

    if (Optional<std::string> error = ReadAddonPushText(body, "from", MaxAddonPushFromBytes, request.From))
        return error;

    request.CharacterGuid = *guid;
    request.Kind = *kind;
    return {};
}

Optional<std::string> ReadAddonNote(rapidjson::Value const& value, std::string const& field, AddonNote& note)
{
    if (!value.IsObject())
        return field + " must be an object";

    Optional<uint64> createdAt = ReadUInt64(FindField(value, "createdAtUnix", "created_at_unix"));
    if (!createdAt || *createdAt > uint64(std::numeric_limits<int64>::max()))
        return field + ".createdAtUnix must be a unix time";

    std::string const authorLimits = field + ".author must be 1 to " + std::to_string(MaxAddonNoteAuthorBytes)
        + " bytes of UTF-8 text without control characters";
    rapidjson::Value const* author = FindField(value, "author", "author");
    if (!author || !author->IsString())
        return authorLimits;

    std::string authorText(TrimWhitespace({ author->GetString(), author->GetStringLength() }));
    if (authorText.empty() || authorText.size() > MaxAddonNoteAuthorBytes || !utf8length(authorText)
        || std::ranges::any_of(authorText, [](char c) { return uint8(c) < 0x20 || uint8(c) == 0x7F; }))
        return authorLimits;

    std::string const bodyLimits = field + ".body must be 1 to " + std::to_string(MaxAddonNoteBodyBytes) + " bytes of UTF-8 text";
    rapidjson::Value const* body = FindField(value, "body", "body");
    if (!body || !body->IsString())
        return bodyLimits;

    std::string bodyText(TrimWhitespace({ body->GetString(), body->GetStringLength() }));
    if (bodyText.empty() || bodyText.size() > MaxAddonNoteBodyBytes || !utf8length(bodyText))
        return bodyLimits;

    std::ranges::replace_if(bodyText, [](char c) { return uint8(c) < 0x20 || uint8(c) == 0x7F; }, ' ');
    note = { .CreatedAtUnix = int64(*createdAt), .Author = std::move(authorText), .Body = std::move(bodyText) };
    return {};
}

Optional<std::string> ReadAddonNotes(rapidjson::Value const& body, AddonNotesRequest& request)
{
    std::string invalid;
    Optional<uint64> viewer = ReadCharacterGuid(body, "addonNotes", "viewerGuid", "viewer_guid", invalid);
    if (!viewer)
        return invalid;

    Optional<uint64> character = ReadCharacterGuid(body, "addonNotes", "characterGuid", "character_guid", invalid);
    if (!character)
        return invalid;

    Optional<uint32> total = ReadUInt32(FindField(body, "total", "total"));
    if (!total)
        return std::string("addonNotes.total must be the number of notes on the character");

    std::vector<AddonNote> notes;
    if (rapidjson::Value const* list = FindField(body, "notes", "notes"))
    {
        if (!list->IsArray() || list->Size() > MaxAddonNotes)
            return "addonNotes.notes must be a list of at most " + std::to_string(MaxAddonNotes) + " notes";

        for (rapidjson::SizeType i = 0; i < list->Size(); ++i)
        {
            AddonNote note;
            if (Optional<std::string> error = ReadAddonNote((*list)[i], "addonNotes.notes[" + std::to_string(i) + "]", note))
                return error;
            notes.push_back(std::move(note));
        }
    }

    if (*total < notes.size())
        return std::string("addonNotes.total must not be below the number of notes sent");

    request.ViewerGuid = *viewer;
    request.CharacterGuid = *character;
    request.Total = *total;
    request.Notes = std::move(notes);
    return {};
}

Optional<std::string> ReadOptionalReason(rapidjson::Value const& body, std::string_view operation, std::string& reason)
{
    rapidjson::Value const* value = FindField(body, "reason", "reason");
    if (!value || value->IsNull())
        return {};

    if (!value->IsString())
        return std::string(operation) + ".reason must be text";

    std::string_view text = TrimWhitespace({ value->GetString(), value->GetStringLength() });
    if (text.size() > MaxItemGrantReasonLength)
        return std::string(operation) + ".reason must be at most " + std::to_string(MaxItemGrantReasonLength) + " bytes";

    reason.assign(text);
    return {};
}

Optional<std::string> ReadOptionalUInt32(rapidjson::Value const& body, std::string_view operation, char const* jsonName, char const* protoName,
    uint32& target)
{
    rapidjson::Value const* value = FindField(body, jsonName, protoName);
    if (!value || value->IsNull())
        return {};

    Optional<uint32> number = ReadUInt32(value);
    if (!number)
        return std::string(operation) + "." + jsonName + " must be an unsigned 32-bit number";

    target = *number;
    return {};
}

Optional<std::string> ReadOptionalBool(rapidjson::Value const& body, std::string_view operation, char const* jsonName, char const* protoName,
    bool& target)
{
    rapidjson::Value const* value = FindField(body, jsonName, protoName);
    if (!value || value->IsNull())
        return {};

    if (!value->IsBool())
        return std::string(operation) + "." + jsonName + " must be true or false";

    target = value->GetBool();
    return {};
}

Optional<std::string> ReadAddonMatrixStatus(rapidjson::Value const& value, std::string const& field, AddonMatrixStatus& status)
{
    if (!value.IsObject())
        return field + " must be an object";

    std::string const statusLimits = field + ".status must be 1 to " + std::to_string(MaxAddonMatrixStatusBytes)
        + " bytes of UTF-8 text without control characters, commas or colons";
    rapidjson::Value const* text = FindField(value, "status", "status");
    if (!text || !text->IsString())
        return statusLimits;

    std::string statusText(TrimWhitespace({ text->GetString(), text->GetStringLength() }));
    if (statusText.empty() || statusText.size() > MaxAddonMatrixStatusBytes || !utf8length(statusText)
        || std::ranges::any_of(statusText, [](char c) { return uint8(c) < 0x20 || uint8(c) == 0x7F || c == ',' || c == ':'; }))
        return statusLimits;

    uint32 cells = 0;
    if (Optional<std::string> error = ReadOptionalUInt32(value, field, "cells", "cells", cells))
        return error;

    status = { .Status = std::move(statusText), .Cells = cells };
    return {};
}

Optional<std::string> ReadAddonInspect(rapidjson::Value const& body, AddonInspectRequest& request)
{
    std::string invalid;
    Optional<uint64> viewer = ReadCharacterGuid(body, "addonInspect", "viewerGuid", "viewer_guid", invalid);
    if (!viewer)
        return invalid;

    Optional<InspectKind> kind = ReadInspectKind(FindField(body, "kind", "kind"));
    if (!kind || *kind == InspectKind::Unspecified)
        return std::string("addonInspect.kind must be INSPECT_KIND_CREATURE, INSPECT_KIND_GAME_OBJECT or INSPECT_KIND_QUEST");

    Optional<uint32> entry = ReadUInt32(FindField(body, "entry", "entry"));
    if (!entry || !*entry)
        return std::string("addonInspect.entry must be the template entry of the inspected entity or the quest id");

    AddonInspectRequest parsed{ .ViewerGuid = *viewer, .Kind = *kind, .Entry = *entry };
    if (Optional<std::string> error = ReadOptionalUInt32(body, "addonInspect", "matrixRows", "matrix_rows", parsed.MatrixRows))
        return error;

    if (rapidjson::Value const* list = FindField(body, "matrixStatuses", "matrix_statuses"))
    {
        if (!list->IsArray() || list->Size() > MaxAddonMatrixStatuses)
            return "addonInspect.matrixStatuses must be a list of at most " + std::to_string(MaxAddonMatrixStatuses) + " statuses";

        for (rapidjson::SizeType i = 0; i < list->Size(); ++i)
        {
            AddonMatrixStatus status;
            if (Optional<std::string> error = ReadAddonMatrixStatus((*list)[i], "addonInspect.matrixStatuses[" + std::to_string(i) + "]", status))
                return error;
            parsed.MatrixStatuses.push_back(std::move(status));
        }
    }

    if (Optional<std::string> error = ReadOptionalBool(body, "addonInspect", "findingsKnown", "findings_known", parsed.FindingsKnown))
        return error;
    if (Optional<std::string> error = ReadOptionalUInt32(body, "addonInspect", "findings", "findings", parsed.Findings))
        return error;
    if (Optional<std::string> error = ReadOptionalUInt32(body, "addonInspect", "openFindings", "open_findings", parsed.OpenFindings))
        return error;
    if (parsed.OpenFindings > parsed.Findings)
        return std::string("addonInspect.openFindings must not be above findings");

    request = std::move(parsed);
    return {};
}

struct Coordinate
{
    char const* JsonName;
    char const* ProtoName;
    float* Target;
};

Optional<std::string> ReadCoordinates(rapidjson::Value const& body, std::string_view operation, std::initializer_list<Coordinate> coordinates)
{
    for (Coordinate coordinate : coordinates)
    {
        Optional<float> number = ReadFloat(FindField(body, coordinate.JsonName, coordinate.ProtoName));
        if (!number)
            return std::string(operation) + "." + coordinate.JsonName + " must be a finite number";

        *coordinate.Target = *number;
    }

    return {};
}

Optional<std::string> ReadSpawn(rapidjson::Value const& body, std::string_view operation, SpawnRequest& request)
{
    SpawnRequest spawn;
    Optional<uint32> entry = ReadUInt32(FindField(body, "entry", "entry"));
    if (!entry || !*entry)
        return std::string(operation) + ".entry must be a positive template entry";

    spawn.Entry = *entry;
    for (auto [jsonName, protoName, target] : { std::tuple{ "mapId", "map_id", &spawn.MapId }, std::tuple{ "instanceId", "instance_id", &spawn.InstanceId },
        std::tuple{ "phaseId", "phase_id", &spawn.PhaseId }, std::tuple{ "despawnAfterSeconds", "despawn_after_seconds", &spawn.DespawnAfterSeconds } })
        if (Optional<std::string> invalid = ReadOptionalUInt32(body, operation, jsonName, protoName, *target))
            return invalid;

    if (Optional<std::string> invalid = ReadCoordinates(body, operation, { { "positionX", "position_x", &spawn.PositionX },
        { "positionY", "position_y", &spawn.PositionY }, { "positionZ", "position_z", &spawn.PositionZ },
        { "orientation", "orientation", &spawn.Orientation } }))
        return invalid;

    if (Optional<std::string> invalid = ReadOptionalBool(body, operation, "persistent", "persistent", spawn.Persistent))
        return invalid;

    if (spawn.DespawnAfterSeconds > MaxSpawnDespawnSeconds)
        return std::string(operation) + ".despawnAfterSeconds must be 0 to " + std::to_string(MaxSpawnDespawnSeconds);

    if (spawn.Persistent && spawn.DespawnAfterSeconds)
        return std::string(operation) + ".despawnAfterSeconds must be 0 for a persistent spawn";

    if (spawn.Persistent && spawn.InstanceId)
        return std::string(operation) + ".instanceId must be 0 for a persistent spawn";

    if (Optional<std::string> invalid = ReadOptionalReason(body, operation, spawn.Reason))
        return invalid;

    request = std::move(spawn);
    return {};
}

Optional<std::string> ReadSpawnRefValue(rapidjson::Value const* value, std::string const& field, SpawnRef& ref)
{
    if (!value || !value->IsObject())
        return field + " must name a spawn";

    SpawnRef spawn;
    Optional<SpawnKind> kind = ReadSpawnKind(FindField(*value, "kind", "kind"));
    if (!kind || *kind == SpawnKind::Unspecified)
        return field + ".kind must be SPAWN_KIND_CREATURE or SPAWN_KIND_GAME_OBJECT";

    spawn.Kind = *kind;
    for (auto [jsonName, protoName, target] : { std::tuple{ "mapId", "map_id", &spawn.MapId }, std::tuple{ "instanceId", "instance_id", &spawn.InstanceId } })
        if (Optional<std::string> invalid = ReadOptionalUInt32(*value, field, jsonName, protoName, *target))
            return invalid;

    rapidjson::Value const* spawnId = FindField(*value, "spawnId", "spawn_id");
    rapidjson::Value const* guid = FindField(*value, "guid", "guid");
    if (spawnId && guid)
        return field + " must name either a spawnId or a guid";

    if (spawnId)
    {
        Optional<uint64> id = ReadUInt64(spawnId);
        if (!id || !*id)
            return field + ".spawnId must be a positive spawn id";

        spawn.SpawnId = *id;
    }
    else if (guid)
    {
        if (!guid->IsString())
            return field + ".guid must be an object guid as text";

        spawn.Guid = ObjectGuid::FromString({ guid->GetString(), guid->GetStringLength() });
        if (spawn.Guid.IsEmpty() || spawn.Guid == ObjectGuid::FromStringFailed)
            return field + ".guid must be an object guid like Creature-0-1-1-0-3100-0000001A2B";

        if (spawn.Kind == SpawnKind::Creature ? !spawn.Guid.IsCreatureOrVehicle() : !spawn.Guid.IsGameObject())
            return field + ".guid must name a " + (spawn.Kind == SpawnKind::Creature ? "creature" : "game object");

        if (spawn.Guid.GetMapId() != spawn.MapId)
            return field + ".guid is on map " + std::to_string(spawn.Guid.GetMapId()) + ", not on mapId " + std::to_string(spawn.MapId);
    }
    else
        return field + " must name a spawnId or a guid";

    ref = std::move(spawn);
    return {};
}

Optional<std::string> ReadSpawnRef(rapidjson::Value const& body, std::string_view operation, SpawnRef& ref)
{
    return ReadSpawnRefValue(FindField(body, "spawn", "spawn"), std::string(operation) + ".spawn", ref);
}

Optional<std::string> ReadUnitRef(rapidjson::Value const& body, std::string_view operation, UnitRef& ref)
{
    std::string const field = std::string(operation) + ".unit";
    rapidjson::Value const* value = FindField(body, "unit", "unit");
    if (!value || !value->IsObject())
        return field + " must name a characterGuid or a creature";

    rapidjson::Value const* characterGuid = FindField(*value, "characterGuid", "character_guid");
    rapidjson::Value const* creature = FindField(*value, "creature", "creature");
    if (characterGuid && creature)
        return field + " must name either a characterGuid or a creature";

    UnitRef unit;
    if (characterGuid)
    {
        Optional<uint64> guid = ReadUInt64(characterGuid);
        if (!guid || !*guid)
            return field + ".characterGuid must be a positive character guid";

        unit.CharacterGuid = *guid;
    }
    else if (creature)
    {
        if (Optional<std::string> invalid = ReadSpawnRefValue(creature, field + ".creature", unit.Creature))
            return invalid;

        if (unit.Creature.Kind != SpawnKind::Creature)
            return field + ".creature.kind must be SPAWN_KIND_CREATURE";
    }
    else
        return field + " must name a characterGuid or a creature";

    ref = std::move(unit);
    return {};
}

Optional<std::string> ReadDeleteSpawn(rapidjson::Value const& body, DeleteSpawnRequest& request)
{
    if (Optional<std::string> invalid = ReadSpawnRef(body, "deleteSpawn", request.Spawn))
        return invalid;

    return ReadOptionalReason(body, "deleteSpawn", request.Reason);
}

Optional<std::string> ReadMoveSpawn(rapidjson::Value const& body, MoveSpawnRequest& request)
{
    if (Optional<std::string> invalid = ReadSpawnRef(body, "moveSpawn", request.Spawn))
        return invalid;

    if (Optional<std::string> invalid = ReadCoordinates(body, "moveSpawn", { { "positionX", "position_x", &request.PositionX },
        { "positionY", "position_y", &request.PositionY }, { "positionZ", "position_z", &request.PositionZ },
        { "orientation", "orientation", &request.Orientation } }))
        return invalid;

    return ReadOptionalReason(body, "moveSpawn", request.Reason);
}

Optional<std::string> ReadGetLiveObject(rapidjson::Value const& body, GetLiveObjectRequest& request)
{
    return ReadSpawnRef(body, "getLiveObject", request.Spawn);
}

Optional<std::string> ReadListSpawnsNear(rapidjson::Value const& body, ListSpawnsNearRequest& request)
{
    ListSpawnsNearRequest list;
    uint32 limit = 0;
    for (auto [jsonName, protoName, target] : { std::tuple{ "mapId", "map_id", &list.MapId }, std::tuple{ "instanceId", "instance_id", &list.InstanceId },
        std::tuple{ "limit", "limit", &limit }, std::tuple{ "entry", "entry", &list.Entry } })
        if (Optional<std::string> invalid = ReadOptionalUInt32(body, "listSpawnsNear", jsonName, protoName, *target))
            return invalid;

    if (Optional<std::string> invalid = ReadCoordinates(body, "listSpawnsNear", { { "positionX", "position_x", &list.PositionX },
        { "positionY", "position_y", &list.PositionY }, { "positionZ", "position_z", &list.PositionZ }, { "radius", "radius", &list.Radius } }))
        return invalid;

    if (!(list.Radius > 0.0f) || list.Radius > MaxSpawnSearchRadius)
        return "listSpawnsNear.radius must be more than 0 and at most " + std::to_string(uint32(MaxSpawnSearchRadius)) + " yards";

    if (limit > MaxSpawnSearchResults)
        return "listSpawnsNear.limit must be 0 to " + std::to_string(MaxSpawnSearchResults);

    list.Limit = limit ? limit : DefaultSpawnSearchResults;

    if (rapidjson::Value const* value = FindField(body, "kind", "kind"); value && !value->IsNull())
    {
        Optional<SpawnKind> kind = ReadSpawnKind(value);
        if (!kind)
            return std::string("listSpawnsNear.kind must be SPAWN_KIND_UNSPECIFIED, SPAWN_KIND_CREATURE or SPAWN_KIND_GAME_OBJECT");

        list.Kind = *kind;
    }

    request = list;
    return {};
}

Optional<std::string> ReadRunCommand(rapidjson::Value const& body, RunCommandRequest& request)
{
    std::string const limits = "runCommand.text must be 1 to " + std::to_string(MaxCommandTextLength)
        + " bytes after trimming whitespace and one leading . or !";
    rapidjson::Value const* text = FindField(body, "text", "text");
    if (!text || !text->IsString())
        return limits;

    std::string_view command = TrimWhitespace({ text->GetString(), text->GetStringLength() });
    if (command.starts_with('.') || command.starts_with('!'))
        command = TrimWhitespace(command.substr(1));

    if (command.empty() || command.size() > MaxCommandTextLength)
        return limits;

    request.Text.assign(command);
    return {};
}

Optional<std::string> ReadReloadTable(rapidjson::Value const& body, ReloadTableRequest& request)
{
    if (rapidjson::Value const* table = FindField(body, "table", "table"))
    {
        if (!table->IsString())
            return std::string("reloadTable.table must be a string");

        request.Table.assign(TrimWhitespace({ table->GetString(), table->GetStringLength() }));
    }

    if (rapidjson::Value const* entries = FindField(body, "entries", "entries"))
    {
        std::string const invalid = "reloadTable.entries must list unsigned 32-bit entries";
        if (!entries->IsArray())
            return invalid;

        for (rapidjson::Value const& value : entries->GetArray())
        {
            Optional<uint32> entry = ReadUInt32(&value);
            if (!entry)
                return invalid;

            request.Entries.push_back(*entry);
        }
    }

    return {};
}

Optional<std::string> ReadGetTemplate(rapidjson::Value const& body, GetTemplateRequest& request)
{
    Optional<TemplateKind> kind = ReadTemplateKind(FindField(body, "kind", "kind"));
    if (!kind || *kind == TemplateKind::Unspecified)
        return std::string("getTemplate.kind must be TEMPLATE_KIND_QUEST, TEMPLATE_KIND_CREATURE, TEMPLATE_KIND_GAMEOBJECT or TEMPLATE_KIND_ITEM");

    Optional<uint32> id = ReadUInt32(FindField(body, "id", "id"));
    if (!id || *id == 0)
        return std::string("getTemplate.id must be a positive unsigned 32-bit id");

    request.Kind = *kind;
    request.Id = *id;
    return {};
}

Optional<std::string> ReadGetSpellInfo(rapidjson::Value const& body, GetSpellInfoRequest& request)
{
    Optional<uint32> spellId = ReadUInt32(FindField(body, "spellId", "spell_id"));
    if (!spellId || *spellId == 0)
        return std::string("getSpellInfo.spellId must be a positive unsigned 32-bit id");

    rapidjson::Value const* difficultyField = FindField(body, "difficulty", "difficulty");
    Optional<uint32> difficulty = difficultyField ? ReadUInt32(difficultyField) : Optional<uint32>(0);
    if (!difficulty)
        return std::string("getSpellInfo.difficulty must be an unsigned 32-bit difficulty id");

    request.SpellId = *spellId;
    request.Difficulty = *difficulty;
    return {};
}

Optional<std::string> ReadGetQuestHolders(rapidjson::Value const& body, GetQuestHoldersRequest& request)
{
    Optional<uint32> questId = ReadUInt32(FindField(body, "questId", "quest_id"));
    if (!questId || *questId == 0)
        return std::string("getQuestHolders.questId must be a positive unsigned 32-bit id");

    request.QuestId = *questId;
    return {};
}

Optional<std::string> ReadCancelGoldListing(rapidjson::Value const& body, CancelGoldListingRequest& request)
{
    Optional<uint32> listingId = ReadUInt32(FindField(body, "listingId", "listing_id"));
    if (!listingId || *listingId == 0)
        return std::string("cancelGoldListing.listingId must be a positive unsigned 32-bit id");

    request.ListingId = *listingId;
    return {};
}

Optional<std::string> ReadAddonField(rapidjson::Value const& value, std::string const& field, AddonField& parsed)
{
    if (!value.IsObject())
        return field + " must be an object";

    rapidjson::Value const* key = FindField(value, "key", "key");
    if (!key || !key->IsString() || !Addon::IsFieldKey({ key->GetString(), key->GetStringLength() }))
        return field + ".key must be 1 to 32 characters of a-z, 0-9 and _";

    rapidjson::Value const* text = FindField(value, "value", "value");
    if (text && !text->IsNull() && !text->IsString())
        return field + ".value must be text";

    parsed.Key.assign(key->GetString(), key->GetStringLength());
    if (text && text->IsString())
        parsed.Value.assign(text->GetString(), text->GetStringLength());
    return {};
}

Optional<std::string> ReadAddonTicketAnswer(rapidjson::Value const& body, AddonTicketAnswerRequest& request)
{
    std::string invalid;
    Optional<uint64> viewer = ReadCharacterGuid(body, "addonTicketAnswer", "viewerGuid", "viewer_guid", invalid);
    if (!viewer)
        return invalid;

    Optional<uint32> messageId = ReadUInt32(FindField(body, "messageId", "message_id"));
    if (!messageId || *messageId == 0 || *messageId > std::numeric_limits<uint16>::max())
        return std::string("addonTicketAnswer.messageId must be the id of the addon request, 1 to 65535");

    AddonTicketAnswerRequest parsed{ .ViewerGuid = *viewer, .MessageId = *messageId };
    if (rapidjson::Value const* error = FindField(body, "error", "error"); error && !error->IsNull())
    {
        if (!error->IsString())
            return std::string("addonTicketAnswer.error must be text");
        parsed.Error.assign(error->GetString(), error->GetStringLength());
        if (!parsed.Error.empty() && !Addon::IsFieldKey(parsed.Error))
            return std::string("addonTicketAnswer.error must be empty or an FCADM error code of 1 to 32 characters of a-z, 0-9 and _");
    }

    if (rapidjson::Value const* list = FindField(body, "fields", "fields"); list && !list->IsNull())
    {
        if (!list->IsArray())
            return std::string("addonTicketAnswer.fields must be a list of key and value pairs");

        for (rapidjson::SizeType i = 0; i < list->Size(); ++i)
        {
            AddonField field;
            if (Optional<std::string> error = ReadAddonField((*list)[i], "addonTicketAnswer.fields[" + std::to_string(i) + "]", field))
                return error;
            if (std::ranges::any_of(parsed.Fields, [&](AddonField const& seen) { return seen.Key == field.Key; })
                || (!parsed.Error.empty() && field.Key == "code"))
                return "addonTicketAnswer.fields[" + std::to_string(i) + "].key must not repeat a key of the answer";
            parsed.Fields.push_back(std::move(field));
        }
    }

    if (!Addon::Encode(Addon::TicketAnswerMessage(parsed)))
        return "addonTicketAnswer must fit into " + std::to_string(Addon::MaxParts) + " FCADM frames";

    request = std::move(parsed);
    return {};
}

Optional<std::string> ReadOperationBody(rapidjson::Value const& body, AdminRequest& request)
{
    switch (request.Op)
    {
        case Operation::ScheduleShutdown:
            return ReadScheduleShutdown(body, request.ScheduleShutdown);
        case Operation::GetCharacter:
            return ReadGetCharacter(body, request.GetCharacter);
        case Operation::GetItemTooltips:
            return ReadGetItemTooltips(body, request.GetItemTooltips);
        case Operation::SetAccountPermission:
            return ReadSetAccountPermission(body, request.Context.OperatorAccountId, request.SetAccountPermission);
        case Operation::GiveItem:
            return ReadGiveItem(body, request.GiveItem);
        case Operation::SendMail:
            return ReadSendMail(body, request.SendMail);
        case Operation::Teleport:
            return ReadTeleport(body, request.Teleport);
        case Operation::TeleportToPlayer:
            return ReadTeleportToPlayer(body, request.TeleportToPlayer);
        case Operation::Summon:
            return ReadCharacterAndReason(body, "summon", request.Summon);
        case Operation::Unstuck:
            return ReadCharacterAndReason(body, "unstuck", request.Unstuck);
        case Operation::SetAtLoginFlags:
            return ReadSetAtLoginFlags(body, request.SetAtLoginFlags);
        case Operation::RenameCharacter:
            return ReadRenameCharacter(body, request.RenameCharacter);
        case Operation::Kick:
            return ReadCharacterAndReason(body, "kick", request.Kick);
        case Operation::Mute:
            return ReadMute(body, request.Mute);
        case Operation::Ban:
            return ReadBan(body, request.Ban);
        case Operation::Announce:
            return ReadAnnounce(body, request.Announce);
        case Operation::SpawnCreature:
            return ReadSpawn(body, "spawnCreature", request.Spawn);
        case Operation::SpawnGameObject:
            return ReadSpawn(body, "spawnGameObject", request.Spawn);
        case Operation::DeleteSpawn:
            return ReadDeleteSpawn(body, request.DeleteSpawn);
        case Operation::MoveSpawn:
            return ReadMoveSpawn(body, request.MoveSpawn);
        case Operation::ListSpawnsNear:
            return ReadListSpawnsNear(body, request.ListSpawnsNear);
        case Operation::RunCommand:
            return ReadRunCommand(body, request.RunCommand);
        case Operation::ReloadTable:
            return ReadReloadTable(body, request.ReloadTable);
        case Operation::GetTemplate:
            return ReadGetTemplate(body, request.GetTemplate);
        case Operation::GetSpellInfo:
            return ReadGetSpellInfo(body, request.GetSpellInfo);
        case Operation::GetLiveObject:
            return ReadGetLiveObject(body, request.GetLiveObject);
        case Operation::GetQuestHolders:
            return ReadGetQuestHolders(body, request.GetQuestHolders);
        case Operation::GetAuras:
            return ReadUnitRef(body, "getAuras", request.GetAuras.Unit);
        case Operation::GetCooldowns:
            return ReadUnitRef(body, "getCooldowns", request.GetCooldowns.Unit);
        case Operation::AddonPush:
            return ReadAddonPush(body, request.AddonPush);
        case Operation::AddonNotes:
            return ReadAddonNotes(body, request.AddonNotes);
        case Operation::AddonInspect:
            return ReadAddonInspect(body, request.AddonInspect);
        case Operation::CancelGoldListing:
            return ReadCancelGoldListing(body, request.CancelGoldListing);
        case Operation::AddonTicketAnswer:
            return ReadAddonTicketAnswer(body, request.AddonTicketAnswer);
        default:
            return {};
    }
}
}

std::variant<AdminRequest, AdminResponse> ParseAdminRequest(std::string_view json)
{
    rapidjson::Document document;
    auto parsed = ParseRequestEnvelope(document, json, [](std::string_view key) { return FindOperationField(key) != nullptr; }, "worldserver");
    if (EnvelopeRejection* rejected = std::get_if<EnvelopeRejection>(&parsed))
        return AdminResponse{ .RequestId = std::move(rejected->RequestId), .Result = std::move(rejected->Reason) };

    RequestEnvelope& envelope = std::get<RequestEnvelope>(parsed);
    AdminRequest request;
    request.Context = std::move(envelope.Context);
    request.Op = FindOperationField(envelope.OperationKey)->Op;
    if (Optional<std::string> invalid = ReadOperationBody(*envelope.Body, request))
        return Reject(request.Context.RequestId, RejectionCode::InvalidRequest, std::move(*invalid));

    return request;
}

Optional<int64> LauncherAnnouncementExpiresAt(int64 now, uint32 durationSeconds)
{
    int64 expires = now + (durationSeconds ? durationSeconds : DefaultLauncherAnnouncementSeconds);
    if (expires > int64(std::numeric_limits<uint32>::max()))
        return {};

    return expires;
}

Optional<std::vector<PlannedMail>> PlanMails(std::vector<StackableGrant> const& grants, uint64 money)
{
    uint64 stackCount = 0;
    for (StackableGrant const& grant : grants)
    {
        uint32 maxStack = std::max<uint32>(grant.MaxStackSize, 1);
        stackCount += (uint64(grant.Count) + maxStack - 1) / maxStack;
    }

    if (stackCount > uint64(MaxMailsPerRequest) * MaxItemsPerMail)
        return {};

    std::vector<PlannedMail> mails(1);
    mails.front().Money = money;
    for (StackableGrant const& grant : grants)
    {
        uint32 maxStack = std::max<uint32>(grant.MaxStackSize, 1);
        for (uint32 left = grant.Count; left > 0;)
        {
            uint32 count = std::min(left, maxStack);
            if (mails.back().Stacks.size() == MaxItemsPerMail)
                mails.emplace_back();

            mails.back().Stacks.push_back({ .ItemId = grant.ItemId, .Count = count });
            left -= count;
        }
    }

    return mails;
}

namespace
{
using Trinity::Impl::ChatCommands::COMMAND_DELIMITER;

struct CommandTreeNode
{
    ConsoleCommand const* Command = nullptr;
    std::map<std::string_view, CommandTreeNode, StringCompareLessI_T> Children;
};

struct CommandMatch
{
    CommandTreeNode const* Node = nullptr;
    std::string_view Tail;
    std::vector<std::string_view> Candidates;
};

CommandTreeNode BuildCommandTree(std::vector<ConsoleCommand> const& commands)
{
    CommandTreeNode root;
    for (ConsoleCommand const& command : commands)
    {
        CommandTreeNode* node = &root;
        for (std::string_view token : Trinity::Tokenize(command.Name, COMMAND_DELIMITER, false))
            node = &node->Children[token];

        if (node != &root)
            node->Command = &command;
    }

    return root;
}

template <typename Usable>
bool IsVisible(CommandTreeNode const& node, Usable const& usable)
{
    if (node.Command && usable(*node.Command))
        return true;

    return std::ranges::any_of(node.Children, [&usable](auto const& child) { return IsVisible(child.second, usable); });
}

template <typename Usable>
CommandMatch MatchCommand(CommandTreeNode const& root, std::string_view text, Usable const& usable)
{
    CommandMatch match{ .Tail = text };
    CommandTreeNode const* node = &root;
    while (!match.Tail.empty())
    {
        auto [token, tail] = Trinity::Impl::ChatCommands::tokenize(match.Tail);
        std::vector<std::pair<std::string_view const, CommandTreeNode> const*> found;
        for (auto it = node->Children.lower_bound(token); it != node->Children.end() && StringStartsWithI(it->first, token); ++it)
            if (IsVisible(it->second, usable))
                found.push_back(&*it);

        if (found.empty())
            break;

        if (found.size() > 1 && !StringEqualI(found.front()->first, token))
        {
            for (auto const* candidate : found)
                match.Candidates.push_back(candidate->first);

            match.Node = nullptr;
            return match;
        }

        node = &found.front()->second;
        match.Node = node;
        match.Tail = tail;
    }

    return match;
}

constexpr std::string_view SecretCommands[] =
{
    "account set password", "account create", "account set 2fa", "account 2fa", "account password", "account email",
    "bnetaccount set password", "bnetaccount create", "bnetaccount password"
};

Rejection CommandNotFound(std::string message)
{
    return { .Code = RejectionCode::NotFound, .Message = std::move(message), .Detail = RejectionDetail::CommandNotFound };
}
}

std::string RedactCommandText(std::string_view text)
{
    std::vector<std::string_view> words = Trinity::Tokenize(text, COMMAND_DELIMITER, false);
    for (std::string_view secret : SecretCommands)
    {
        std::vector<std::string_view> secretWords = Trinity::Tokenize(secret, COMMAND_DELIMITER, false);
        if (words.size() <= secretWords.size())
            continue;

        if (!std::equal(secretWords.begin(), secretWords.end(), words.begin(), [](std::string_view word, std::string_view typed)
            {
                return StringStartsWithI(word, typed);
            }))
            continue;

        std::string redacted;
        for (std::size_t i = 0; i < secretWords.size(); ++i)
            redacted.append(words[i]).push_back(COMMAND_DELIMITER);

        return redacted.append("***");
    }

    return std::string(text);
}

ListReloadTablesResponse ListReloadTables(std::set<uint32> const& grantedPermissions)
{
    ListReloadTablesResponse list;
    for (ReloadableTable const& table : ReloadableTables)
        if (grantedPermissions.contains(table.Permission))
            list.Tables.push_back({ .Name = std::string(table.Name), .Permission = table.Permission, .NeedsEntries = table.NeedsEntries });

    return list;
}

std::string JoinReloadEntries(std::vector<uint32> const& entries)
{
    std::string joined;
    for (uint32 entry : entries)
        joined.append(joined.empty() ? "" : " ").append(std::to_string(entry));
    return joined;
}

std::variant<ResolvedCommand, Rejection> ResolveReloadTable(ReloadTableRequest const& request, std::set<uint32> const& grantedPermissions)
{
    auto table = std::ranges::find(ReloadableTables, std::string_view(request.Table), &ReloadableTable::Name);
    if (table == std::ranges::end(ReloadableTables))
        return Rejection{ .Code = RejectionCode::InvalidRequest, .Message = "the table \"" + request.Table + "\" cannot be reloaded through the Admin-API",
            .Detail = RejectionDetail::TableNotReloadable };

    if (table->NeedsEntries)
    {
        if (request.Entries.empty() || request.Entries.size() > MaxReloadEntries || std::ranges::find(request.Entries, 0u) != request.Entries.end())
            return Rejection{ .Code = RejectionCode::InvalidRequest, .Message = "reloadTable.entries must list 1 to " + std::to_string(MaxReloadEntries)
                + " " + request.Table + " entries, each greater than 0" };
    }
    else if (!request.Entries.empty())
        return Rejection{ .Code = RejectionCode::InvalidRequest, .Message = "reloadTable.entries must be empty for " + request.Table };

    std::string command = "reload " + request.Table;
    if (!grantedPermissions.contains(table->Permission))
        return Rejection{ .Code = RejectionCode::PermissionDenied, .Message = "the command \"" + command + "\" needs permission "
            + std::to_string(table->Permission), .RequiredPermission = table->Permission, .Detail = RejectionDetail::CommandNotPermitted };

    return ResolvedCommand{ .Name = std::move(command), .Arguments = JoinReloadEntries(request.Entries) };
}

ListCommandsResponse ListCommands(std::vector<ConsoleCommand> const& commands, std::set<uint32> const& grantedPermissions)
{
    ListCommandsResponse list;
    for (ConsoleCommand const& command : commands)
        if (command.Console && grantedPermissions.contains(command.Permission))
            list.Commands.push_back({ .Name = command.Name, .Help = command.Help, .Permission = command.Permission });

    std::ranges::sort(list.Commands, {}, &CommandInfo::Name);
    return list;
}

std::variant<ResolvedCommand, Rejection> ResolveCommand(std::vector<ConsoleCommand> const& commands, std::set<uint32> const& grantedPermissions,
    std::string_view text)
{
    while (text.starts_with(COMMAND_DELIMITER))
        text.remove_prefix(1);
    while (text.ends_with(COMMAND_DELIMITER))
        text.remove_suffix(1);

    CommandTreeNode const root = BuildCommandTree(commands);
    auto runnable = [&grantedPermissions](ConsoleCommand const& command) { return command.Console && grantedPermissions.contains(command.Permission); };

    CommandMatch match = MatchCommand(root, text, runnable);
    if (!match.Candidates.empty())
    {
        std::string candidates;
        for (std::string_view candidate : match.Candidates)
            candidates.append(candidates.empty() ? "" : ", ").append(candidate);

        return CommandNotFound("\"" + RedactCommandText(text) + "\" is ambiguous, it may mean " + candidates);
    }

    if (match.Node && match.Node->Command && runnable(*match.Node->Command))
        return ResolvedCommand{ .Name = match.Node->Command->Name, .Arguments = std::string(match.Tail) };

    CommandMatch any = MatchCommand(root, text, [](ConsoleCommand const&) { return true; });
    if (any.Node && any.Node->Command)
    {
        ConsoleCommand const& command = *any.Node->Command;
        if (!grantedPermissions.contains(command.Permission))
            return Rejection{ .Code = RejectionCode::PermissionDenied, .Message = "the command \"" + command.Name + "\" needs permission "
                + std::to_string(command.Permission), .RequiredPermission = command.Permission, .Detail = RejectionDetail::CommandNotPermitted };

        if (!command.Console)
            return Rejection{ .Code = RejectionCode::InvalidRequest, .Message = "the command \"" + command.Name
                + "\" needs a character in the game and cannot run from the console", .Detail = RejectionDetail::CommandNeedsCharacter };
    }

    return CommandNotFound("there is no command \"" + RedactCommandText(text) + "\"");
}

std::string_view AddonPushKindName(AddonPushKind kind)
{
    switch (kind)
    {
        case AddonPushKind::Message: return "ADDON_PUSH_KIND_MESSAGE";
        case AddonPushKind::Task: return "ADDON_PUSH_KIND_TASK";
        default: return "ADDON_PUSH_KIND_UNSPECIFIED";
    }
}

std::string_view OperationName(Operation op)
{
    for (OperationField const& field : OperationFields)
        if (field.Op == op)
            return field.JsonName;

    return "unknown";
}

uint32 RequiredPermission(Operation op)
{
    switch (op)
    {
        case Operation::ServerStatus:
            return rbac::RBAC_PERM_ADMIN_SERVER_VIEW;
        case Operation::ScheduleShutdown:
        case Operation::CancelShutdown:
            return rbac::RBAC_PERM_ADMIN_SERVER_CONTROL;
        case Operation::ListOnlinePlayers:
        case Operation::GetCharacter:
        case Operation::GetItemTooltips:
        case Operation::AddonNotes:
            return rbac::RBAC_PERM_ADMIN_CHAR_VIEW;
        case Operation::SetAccountPermission:
            return rbac::RBAC_PERM_ADMIN_ROLES_MANAGE;
        case Operation::GiveItem:
        case Operation::SendMail:
            return rbac::RBAC_PERM_ADMIN_ITEM_GRANT;
        case Operation::Teleport:
        case Operation::TeleportToPlayer:
        case Operation::Summon:
        case Operation::Unstuck:
        case Operation::SetAtLoginFlags:
        case Operation::RenameCharacter:
            return rbac::RBAC_PERM_ADMIN_CHAR_MODIFY;
        case Operation::Kick:
        case Operation::Mute:
        case Operation::Ban:
            return rbac::RBAC_PERM_ADMIN_SANCTION;
        case Operation::Announce:
        case Operation::AddonPush:
            return rbac::RBAC_PERM_ADMIN_ANNOUNCE;
        case Operation::SpawnCreature:
        case Operation::SpawnGameObject:
        case Operation::DeleteSpawn:
        case Operation::MoveSpawn:
        case Operation::ListSpawnsNear:
            return rbac::RBAC_PERM_ADMIN_WORLD_SPAWN;
        case Operation::ListCommands:
        case Operation::RunCommand:
            return rbac::RBAC_PERM_ADMIN_COMMAND_RAW;
        case Operation::ListReloadTables:
        case Operation::ReloadTable:
            return rbac::RBAC_PERM_ADMIN_CONTENT_RUN;
        case Operation::GetTemplate:
        case Operation::GetSpellInfo:
        case Operation::GetLiveObject:
        case Operation::GetQuestHolders:
        case Operation::GetAuras:
        case Operation::GetCooldowns:
        case Operation::AddonInspect:
            return rbac::RBAC_PERM_ADMIN_CONTENT_VIEW;
        case Operation::ReloadShop:
        case Operation::CancelGoldListing:
            return rbac::RBAC_PERM_ADMIN_SHOP;
        case Operation::AddonTicketAnswer:
            return rbac::RBAC_PERM_ADMIN_TICKETS;
    }

    return 0;
}

LiveState DeriveLiveState(LiveObjectCondition object, bool gridLoaded, int64 respawnAtUnix)
{
    switch (object)
    {
        case LiveObjectCondition::Alive:
            return LiveState::Alive;
        case LiveObjectCondition::Corpse:
            return LiveState::Dead;
        case LiveObjectCondition::Despawned:
            return respawnAtUnix ? LiveState::Respawning : LiveState::NotSpawned;
        case LiveObjectCondition::Absent:
            break;
    }

    if (!gridLoaded)
        return LiveState::GridNotLoaded;

    return respawnAtUnix ? LiveState::Respawning : LiveState::NotSpawned;
}

int64 ReportedRespawnAtUnix(LiveState state, int64 respawnAtUnix)
{
    return state == LiveState::Respawning || state == LiveState::GridNotLoaded ? respawnAtUnix : 0;
}

Optional<Rejection> CheckPermission(Operation op, std::set<uint32> const& grantedPermissions)
{
    uint32 required = RequiredPermission(op);
    if (required && grantedPermissions.contains(required))
    {
        if (op == Operation::GetQuestHolders && !grantedPermissions.contains(rbac::RBAC_PERM_ADMIN_CHAR_VIEW))
            return PermissionDenied(rbac::RBAC_PERM_ADMIN_CHAR_VIEW);

        return {};
    }

    if (op == Operation::ListSpawnsNear && grantedPermissions.contains(rbac::RBAC_PERM_ADMIN_CONTENT_VIEW))
        return {};

    return PermissionDenied(required);
}

std::set<uint32> OperatorPermissions(Optional<std::set<uint32>> const& granted, std::function<std::set<uint32>()> const& loadFromDb)
{
    if (granted)
        return *granted;
    return loadFromDb();
}

Optional<Rejection> CheckPermission(AdminRequest const& request, std::set<uint32> const& grantedPermissions)
{
    if (Optional<Rejection> denied = CheckPermission(request.Op, grantedPermissions))
        return denied;

    bool persistent = false;
    switch (request.Op)
    {
        case Operation::SpawnCreature:
        case Operation::SpawnGameObject:
            persistent = request.Spawn.Persistent;
            break;
        case Operation::DeleteSpawn:
            persistent = request.DeleteSpawn.Spawn.IsPersistent();
            break;
        case Operation::MoveSpawn:
            persistent = request.MoveSpawn.Spawn.IsPersistent();
            break;
        default:
            break;
    }

    if (persistent && !grantedPermissions.contains(rbac::RBAC_PERM_ADMIN_WORLD_SPAWN_PERSISTENT))
        return PermissionDenied(rbac::RBAC_PERM_ADMIN_WORLD_SPAWN_PERSISTENT);

    bool character = (request.Op == Operation::GetAuras && request.GetAuras.Unit.IsCharacter())
        || (request.Op == Operation::GetCooldowns && request.GetCooldowns.Unit.IsCharacter());
    if (character && !grantedPermissions.contains(rbac::RBAC_PERM_ADMIN_CHAR_VIEW))
        return PermissionDenied(rbac::RBAC_PERM_ADMIN_CHAR_VIEW);

    return {};
}

UpdateDiffWindow::UpdateDiffWindow(std::size_t capacity) : _capacity(std::max<std::size_t>(capacity, 1)), _next(0)
{
    _diffs.reserve(_capacity);
}

void UpdateDiffWindow::Add(uint32 diff)
{
    if (_diffs.size() < _capacity)
        _diffs.push_back(diff);
    else
        _diffs[_next] = diff;

    _next = (_next + 1) % _capacity;
}

uint32 UpdateDiffWindow::Average() const
{
    if (_diffs.empty())
        return 0;

    uint64 sum = std::accumulate(_diffs.begin(), _diffs.end(), uint64(0));
    return uint32((sum + _diffs.size() / 2) / _diffs.size());
}

uint32 UpdateDiffWindow::Max() const
{
    if (_diffs.empty())
        return 0;

    return *std::ranges::max_element(_diffs);
}
}
