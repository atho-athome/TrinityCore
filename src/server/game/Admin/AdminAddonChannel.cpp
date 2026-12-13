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

#include "AdminAddonChannel.h"
#include "AccountMgr.h"
#include "AdminApi.h"
#include "AdminJson.h"
#include "AdminQuests.h"
#include "AdminService.h"
#include "AdminSpawns.h"
#include "AdminSpells.h"
#include "AdminTemplates.h"
#include "AdminUnits.h"
#include "CellImpl.h"
#include "CharacterCache.h"
#include "ChatPackets.h"
#include "CreatureData.h"
#include "DB2Stores.h"
#include "DatabaseEnv.h"
#include "GameObject.h"
#include "GameTime.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Group.h"
#include "Language.h"
#include "Log.h"
#include "Map.h"
#include "MapManager.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "RBAC.h"
#include "QuestDef.h"
#include "RealmList.h"
#include "Ruleset.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringConvert.h"
#include "StringFormat.h"
#include "TerrainMgr.h"
#include "Util.h"
#include "World.h"
#include "WorldSession.h"
#include <algorithm>
#include <cmath>

namespace Trinity::Admin::Addon
{
namespace
{
Message ErrorMessage(ErrorCode code, uint16 id)
{
    return Message{ .Id = id, .Op = "ERR", .Payload = { { "code", std::string(ErrorCodeName(code)) } } };
}

Message PermissionDenied(uint16 id, uint32 permission)
{
    Message message = ErrorMessage(ErrorCode::PermissionDenied, id);
    message.Payload.emplace_back("perm", std::to_string(permission));
    return message;
}

constexpr std::pair<ToolbarOp, std::string_view> ToolbarOpNames[] = { { ToolbarOp::Gm, "GM" }, { ToolbarOp::Invis, "INVIS" },
    { ToolbarOp::Fly, "FLY" }, { ToolbarOp::Speed, "SPEED" }, { ToolbarOp::Appear, "APPEAR" }, { ToolbarOp::Summon, "SUMMON" },
    { ToolbarOp::Unstuck, "UNSTUCK" } };

constexpr std::pair<TargetOp, std::string_view> TargetOpNames[] = { { TargetOp::CharInfo, "CHARINFO" }, { TargetOp::Kick, "KICK" },
    { TargetOp::Mute, "MUTE" }, { TargetOp::Ban, "BAN" }, { TargetOp::Goto, "TPGOTO" }, { TargetOp::Summon, "TPSUMMON" },
    { TargetOp::GiveItem, "GIVEITEM" } };

constexpr uint32 MaxMuteMinutes = 525600;

std::string_view TrimSpaces(std::string_view text)
{
    constexpr std::string_view Whitespace = " \t\n\v\f\r";
    std::size_t first = text.find_first_not_of(Whitespace);
    if (first == std::string_view::npos)
        return {};

    return text.substr(first, text.find_last_not_of(Whitespace) - first + 1);
}

bool AllDigits(std::string_view text)
{
    return std::ranges::all_of(text, [](char c) { return c >= '0' && c <= '9'; });
}

std::string_view GivenReason(Fields const& fields)
{
    return TrimSpaces(FindField(fields, "reason").value_or(""));
}

Optional<std::string> ReadReason(std::string_view raw)
{
    std::string reason(TrimSpaces(raw));
    if (reason.empty() || reason.size() > MaxReasonBytes)
        return {};

    if (std::ranges::any_of(reason, [](char c) { return uint8(c) < 0x20 || uint8(c) == 0x7F; }))
        return {};

    std::string checked = reason;
    utf8length(checked);
    if (checked.empty())
        return {};

    return reason;
}

Optional<uint32> ReadNumber(std::string_view text, uint32 max)
{
    if (text.empty() || text.size() > 10 || !AllDigits(text))
        return {};

    Optional<uint64> number = Trinity::StringTo<uint64>(text);
    if (!number || *number < 1 || *number > max)
        return {};

    return uint32(*number);
}

Optional<Trinity::Admin::BanTarget> ReadBanTarget(std::string_view text)
{
    if (text == "account")
        return Trinity::Admin::BanTarget::Account;
    if (text == "character")
        return Trinity::Admin::BanTarget::Character;
    if (text == "ip")
        return Trinity::Admin::BanTarget::Ip;
    return {};
}

std::string_view BanTargetName(Trinity::Admin::BanTarget target)
{
    switch (target)
    {
        case Trinity::Admin::BanTarget::Account:
            return "account";
        case Trinity::Admin::BanTarget::Character:
            return "character";
        case Trinity::Admin::BanTarget::Ip:
            return "ip";
        default:
            return "";
    }
}

std::vector<std::string_view> TargetKeys(TargetOp op)
{
    switch (op)
    {
        case TargetOp::CharInfo:
            return { "name" };
        case TargetOp::Kick:
        case TargetOp::Goto:
        case TargetOp::Summon:
            return { "name", "reason" };
        case TargetOp::Mute:
            return { "name", "minutes", "reason" };
        case TargetOp::Ban:
            return { "name", "target", "minutes", "reason" };
        case TargetOp::GiveItem:
            return { "name", "item", "count", "reason" };
    }
    return {};
}

uint32 TargetPermission(TargetOp op)
{
    switch (op)
    {
        case TargetOp::CharInfo:
            return rbac::RBAC_PERM_ADMIN_CHAR_VIEW;
        case TargetOp::Goto:
        case TargetOp::Summon:
            return rbac::RBAC_PERM_ADMIN_CHAR_MODIFY;
        case TargetOp::GiveItem:
            return rbac::RBAC_PERM_ADMIN_ITEM_GRANT;
        default:
            return rbac::RBAC_PERM_ADMIN_SANCTION;
    }
}

std::string_view ActionName(TargetOp op)
{
    switch (op)
    {
        case TargetOp::Kick:
            return "kick";
        case TargetOp::Mute:
            return "mute";
        case TargetOp::Ban:
            return "ban";
        case TargetOp::Goto:
            return "goto";
        case TargetOp::Summon:
            return "summon";
        case TargetOp::GiveItem:
            return "give_item";
        default:
            return "charinfo";
    }
}

std::string_view DeliveryName(Trinity::Admin::ItemDelivery delivery)
{
    switch (delivery)
    {
        case Trinity::Admin::ItemDelivery::Bags:
            return "bags";
        case Trinity::Admin::ItemDelivery::Mail:
            return "mail";
        case Trinity::Admin::ItemDelivery::BagsAndMail:
            return "bagsAndMail";
        default:
            return "";
    }
}

std::string ListedText(std::string_view text, std::size_t maxBytes)
{
    if (text.size() <= maxBytes)
        return std::string(text);

    std::size_t cut = maxBytes;
    while (cut > 0 && (uint8(text[cut]) & 0xC0) == 0x80)
        --cut;
    return std::string(text.substr(0, cut));
}

std::string ListedName(std::string_view text)
{
    std::string name(text);
    std::ranges::replace(name, ',', ' ');
    return name;
}

std::string ParametersJson(std::function<void(Trinity::Admin::JsonWriter&)> const& write)
{
    rapidjson::StringBuffer buffer;
    Trinity::Admin::JsonWriter writer(buffer);
    writer.StartObject();
    write(writer);
    writer.EndObject();
    return std::string(buffer.GetString(), buffer.GetSize());
}

void WriteItemGrant(Trinity::Admin::JsonWriter& writer, TargetRequest const& target)
{
    writer.Key("itemId");
    writer.Uint(target.ItemId);
    writer.Key("count");
    writer.Uint(target.Count);
}

std::string AdminPermissionList(std::set<uint32> const& permissions)
{
    std::string list;
    for (uint32 permission : permissions)
    {
        if (permission < MinManageablePermission || permission > MaxManageablePermission)
            continue;

        if (!list.empty())
            list += ',';
        list += std::to_string(permission);
    }
    return list;
}
}

Optional<ToolbarOp> ToolbarOpFromName(std::string_view op)
{
    for (auto const& [value, name] : ToolbarOpNames)
        if (name == op)
            return value;
    return {};
}

std::string_view ToolbarOpName(ToolbarOp op)
{
    for (auto const& [value, name] : ToolbarOpNames)
        if (value == op)
            return name;
    return "";
}

Optional<ToolbarRequest> ParseToolbarRequest(ToolbarOp op, Fields const& fields)
{
    ToolbarRequest request{ .Op = op };
    switch (op)
    {
        case ToolbarOp::Gm:
        case ToolbarOp::Invis:
        case ToolbarOp::Fly:
        {
            if (fields.size() != 1 || fields[0].first != "on" || (fields[0].second != "0" && fields[0].second != "1"))
                return {};
            request.On = fields[0].second == "1";
            return request;
        }
        case ToolbarOp::Speed:
        {
            if (fields.size() != 1 || fields[0].first != "rate")
                return {};
            std::string const& text = fields[0].second;
            std::string_view whole = std::string_view(text).substr(0, text.find('.'));
            std::string_view fraction = whole.size() < text.size() ? std::string_view(text).substr(whole.size() + 1) : std::string_view();
            if (whole.empty() || !AllDigits(whole) || (whole.size() < text.size() && fraction.empty())
                || !AllDigits(fraction))
                return {};
            Optional<float> rate = Trinity::StringTo<float>(text);
            if (!rate || *rate < 0.1f || *rate > 50.0f)
                return {};
            request.Rate = *rate;
            request.RateText = text;
            return request;
        }
        case ToolbarOp::Appear:
        case ToolbarOp::Summon:
        case ToolbarOp::Unstuck:
        {
            if (op == ToolbarOp::Unstuck && fields.empty())
                return request;
            if (fields.size() != 1 || fields[0].first != "name" || fields[0].second.empty())
                return {};
            request.Name = fields[0].second;
            return request;
        }
    }
    return {};
}

Optional<TargetOp> TargetOpFromName(std::string_view op)
{
    for (auto const& [value, name] : TargetOpNames)
        if (name == op)
            return value;
    return {};
}

std::string_view TargetOpName(TargetOp op)
{
    for (auto const& [value, name] : TargetOpNames)
        if (value == op)
            return name;
    return "";
}

Optional<TargetRequest> ParseTargetRequest(TargetOp op, Fields const& fields)
{
    std::vector<std::string_view> const keys = TargetKeys(op);
    if (fields.size() != keys.size())
        return {};

    for (std::string_view key : keys)
        if (std::ranges::count_if(fields, [key](Field const& field) { return field.first == key; }) != 1)
            return {};

    TargetRequest request{ .Op = op, .Name = std::string(*FindField(fields, "name")) };
    if (request.Name.empty())
        return {};

    if (op == TargetOp::CharInfo)
        return request;

    Optional<std::string> reason = ReadReason(*FindField(fields, "reason"));
    if (!reason)
        return {};
    request.Reason = std::move(*reason);

    if (op == TargetOp::Mute || op == TargetOp::Ban)
    {
        Optional<uint32> minutes = ReadNumber(*FindField(fields, "minutes"), op == TargetOp::Mute ? MaxMuteMinutes : MaxBanMinutes);
        if (!minutes)
            return {};
        request.Minutes = *minutes;
    }

    if (op == TargetOp::Ban)
    {
        Optional<Trinity::Admin::BanTarget> target = ReadBanTarget(*FindField(fields, "target"));
        if (!target)
            return {};
        request.Ban = *target;
    }

    if (op == TargetOp::GiveItem)
    {
        Optional<uint32> item = ReadNumber(*FindField(fields, "item"), std::numeric_limits<uint32>::max());
        Optional<uint32> count = ReadNumber(*FindField(fields, "count"), std::numeric_limits<uint32>::max());
        if (!item || !count)
            return {};
        request.ItemId = *item;
        request.Count = *count;
    }

    return request;
}

Optional<SearchQuery> ParseSearchQuery(Fields const& fields)
{
    if (fields.size() != 1 || fields[0].first != "q")
        return {};

    std::string_view text = TrimSpaces(fields[0].second);
    if (text.empty() || text.size() > MaxSearchQueryBytes)
        return {};

    if (AllDigits(text))
    {
        Optional<uint32> entry = ReadNumber(text, std::numeric_limits<uint32>::max());
        if (!entry)
            return {};
        return SearchQuery{ .Entry = *entry };
    }

    if (text.size() < MinSearchQueryBytes || std::ranges::any_of(text, [](char c) { return uint8(c) < 0x20 || uint8(c) == 0x7F; }))
        return {};

    SearchQuery query{ .Text = std::string(text) };
    if (!Utf8toWStr(query.Text, query.Needle) || query.Needle.empty())
        return {};

    wstrToLower(query.Needle);
    return query;
}

bool NameMatches(std::string_view name, SearchQuery const& query)
{
    return Utf8FitTo(name, query.Needle);
}

namespace
{
template <typename Hit, typename Format>
Message SearchMessage(uint16 id, std::vector<Hit> hits, char prefix, Format format)
{
    std::ranges::sort(hits, {}, &Hit::Entry);
    std::size_t const count = std::min(hits.size(), MaxSearchHits);

    Message message{ .Id = id, .Op = "OK", .Payload = { { "count", std::to_string(count) } } };
    if (hits.size() > MaxSearchHits)
        message.Payload.emplace_back("more", "1");
    for (std::size_t i = 0; i < count; ++i)
        message.Payload.emplace_back(prefix + std::to_string(i + 1), format(hits[i]));
    return message;
}
}

Message ItemSearchMessage(uint16 id, std::vector<ItemHit> hits)
{
    return SearchMessage(id, std::move(hits), 'i', [](ItemHit const& hit) { return Trinity::StringFormat("{},{},{}", hit.Entry, hit.Quality, hit.Name); });
}

Message CreatureSearchMessage(uint16 id, std::vector<CreatureHit> hits)
{
    return SearchMessage(id, std::move(hits), 'c', [](CreatureHit const& hit)
    {
        return Trinity::StringFormat("{},{},{},{}", hit.Entry, hit.MinLevel, hit.MaxLevel, hit.Name);
    });
}

Message QuestSearchMessage(uint16 id, std::vector<QuestHit> hits)
{
    return SearchMessage(id, std::move(hits), 'q', [](QuestHit const& hit) { return Trinity::StringFormat("{},{},{}", hit.Entry, hit.Level, hit.Name); });
}

Message SpellSearchMessage(uint16 id, std::vector<SpellHit> hits)
{
    return SearchMessage(id, std::move(hits), 's', [](SpellHit const& hit) { return Trinity::StringFormat("{},{}", hit.Entry, hit.Name); });
}

namespace
{
std::string_view LiveStateName(Trinity::Admin::LiveState state)
{
    switch (state)
    {
        case Trinity::Admin::LiveState::Alive:
            return "alive";
        case Trinity::Admin::LiveState::Dead:
            return "dead";
        case Trinity::Admin::LiveState::Respawning:
            return "respawning";
        case Trinity::Admin::LiveState::GridNotLoaded:
            return "grid_not_loaded";
        default:
            return "not_spawned";
    }
}
}

std::pair<float, float> OffsetPoint(Location const& from, float front, float right)
{
    float const cosine = std::cos(from.Orientation);
    float const sine = std::sin(from.Orientation);
    return { from.X + front * cosine + right * sine, from.Y + front * sine - right * cosine };
}

Optional<float> OffsetGround(float feetZ, float front, float right, std::function<float(float z, float searchDistance)> const& groundBelow)
{
    constexpr float ClimbMargin = 2.0f;

    float const rise = std::hypot(front, right) + ClimbMargin;
    Optional<float> nearest;
    for (float const ground : { groundBelow(feetZ + Z_OFFSET_FIND_HEIGHT, DEFAULT_HEIGHT_SEARCH), groundBelow(feetZ + rise, rise + DEFAULT_HEIGHT_SEARCH) })
        if (ground > INVALID_HEIGHT && (!nearest || std::fabs(ground - feetZ) < std::fabs(*nearest - feetZ)))
            nearest = ground;
    return nearest;
}

Location ClickedSpot(Location const& here, SpawnPlace const& place, float z)
{
    if (place.MapId == here.MapId)
        return Location{ .MapId = here.MapId, .InstanceId = here.InstanceId, .X = place.X, .Y = place.Y, .Z = z, .PhaseId = here.PhaseId };
    return Location{ .MapId = place.MapId, .InstanceId = 0, .X = place.X, .Y = place.Y, .Z = z };
}

namespace
{
Message SpawnListMessage(uint16 id, ListSpawnsNearResponse const& response, bool withKind)
{
    std::size_t const count = std::min(response.Spawns.size(), MaxNearbySpawns);
    Message message{ .Id = id, .Op = "OK", .Payload = { { "count", std::to_string(count) } } };
    if (response.Truncated || response.Spawns.size() > MaxNearbySpawns)
        message.Payload.emplace_back("more", "1");
    for (std::size_t i = 0; i < count; ++i)
    {
        Trinity::Admin::SpawnInfo const& spawn = response.Spawns[i];
        std::string item = Trinity::StringFormat("{},{},{},{:.1f},{},{}", spawn.Persistent ? spawn.SpawnId : 0, spawn.InWorld ? spawn.Guid : "",
            spawn.Entry, spawn.Distance, LiveStateName(spawn.State), spawn.Name);
        if (withKind)
            item.insert(0, spawn.Kind == Trinity::Admin::SpawnKind::GameObject ? "g," : "c,");
        message.Payload.emplace_back("s" + std::to_string(i + 1), std::move(item));
    }
    return message;
}
}

Message NearbyMessage(uint16 id, ListSpawnsNearResponse const& response)
{
    return SpawnListMessage(id, response, false);
}

Message InspectNearMessage(uint16 id, ListSpawnsNearResponse const& response)
{
    return SpawnListMessage(id, response, true);
}

Optional<std::string> PanelBaseUrl(std::string_view configured)
{
    if (configured.empty())
        return std::string();

    std::size_t const scheme = configured.starts_with("https://") ? 8 : configured.starts_with("http://") ? 7 : 0;
    if (!scheme || configured.size() > MaxPanelUrlBytes)
        return {};
    if (std::ranges::any_of(configured, [](char c) { return uint8(c) <= 0x20 || uint8(c) == 0x7F || c == '|'; }))
        return {};

    while (configured.ends_with('/'))
        configured.remove_suffix(1);
    if (configured.size() <= scheme)
        return {};
    return std::string(configured);
}

Message CharInfoMessage(uint16 id, CharacterInfo const& info, bool sensitive, int64 now)
{
    Message message{ .Id = id, .Op = "OK" };
    auto add = [&](std::string_view key, std::string value) { message.Payload.emplace_back(std::string(key), std::move(value)); };
    auto addText = [&](std::string_view key, std::string const& value)
    {
        if (!value.empty())
            add(key, value);
    };

    add("name", info.Name);
    add("guid", std::to_string(info.Guid));
    add("level", std::to_string(info.Level));
    add("race", std::to_string(info.Race));
    add("class", std::to_string(info.Class));
    add("online", info.Online ? "1" : "0");
    add("acc", std::to_string(info.AccountId));
    addText("accname", info.AccountName);
    addText("btag", info.BattleTag);
    add("played", std::to_string(info.Played));
    add("lplayed", std::to_string(info.LevelPlayed));
    add("gold", std::to_string(info.Money));
    addText("guild", info.Guild);
    if (info.Online)
        add("zone", std::to_string(info.Zone));

    if (info.MuteTime > now || info.MuteTime < 0)
    {
        if (info.MuteTime > now)
            add("mute", std::to_string(info.MuteTime));
        else
        {
            add("mute", std::to_string((-info.MuteTime + MINUTE - 1) / MINUTE));
            add("mutepending", "1");
        }
        addText("mutereason", info.MuteReason);
        addText("muteby", info.MuteBy);
    }
    else
        add("mute", "0");

    add("bans", std::to_string(info.BanCount));
    for (std::size_t i = 0; i < std::min(info.Bans.size(), ListedBans); ++i)
    {
        BanEntry const& ban = info.Bans[i];
        add("ban" + std::to_string(i + 1), Trinity::StringFormat("{},{},{},{},{},{}", ban.Account ? "a" : "c", ban.Start, ban.End,
            ban.Active ? 1 : 0, ListedName(ban.By), ListedText(ban.Reason, MaxListedReasonBytes)));
    }

    add("mutes", std::to_string(info.MuteCount));
    for (std::size_t i = 0; i < std::min(info.Mutes.size(), ListedMutes); ++i)
    {
        MuteEntry const& mute = info.Mutes[i];
        add("mute" + std::to_string(i + 1), Trinity::StringFormat("{},{},{},{}", mute.Start, mute.Minutes, ListedName(mute.By),
            ListedText(mute.Reason, MaxListedReasonBytes)));
    }

    if (sensitive)
    {
        addText("email", info.Email);
        addText("lastip", info.LastIp);
        if (info.LastLogin > 0)
            add("lastlogin", std::to_string(info.LastLogin));
        add("ipban", info.IpBanned ? "1" : "0");
        if (info.IpBanned)
            addText("ipbanreason", info.IpBanReason);
    }

    return message;
}

Message NotesMessage(AddonNotesRequest const& notes)
{
    Message message{ .Id = 0, .Op = "NOTES", .Payload = { { "guid", std::to_string(notes.CharacterGuid) }, { "total", std::to_string(notes.Total) } } };
    for (std::size_t i = 0; i < std::min<std::size_t>(notes.Notes.size(), Trinity::Admin::MaxAddonNotes); ++i)
    {
        AddonNote const& note = notes.Notes[i];
        message.Payload.emplace_back("n" + std::to_string(i + 1), Trinity::StringFormat("{},{},{}", note.CreatedAtUnix, ListedName(note.Author), note.Body));
    }
    return message;
}

namespace
{
void AddText(Fields& fields, std::string_view key, std::string_view value)
{
    if (!value.empty())
        fields.emplace_back(key, value);
}

std::string TemplateValue(std::vector<Trinity::Admin::TemplateField> const& fields, std::string_view name)
{
    auto itr = std::ranges::find(fields, name, &Trinity::Admin::TemplateField::Name);
    return itr != fields.end() ? itr->Value : std::string();
}

std::string IdList(std::vector<uint32> ids)
{
    std::ranges::sort(ids);
    std::string list;
    for (uint32 id : ids)
    {
        if (!list.empty())
            list += ',';
        list += std::to_string(id);
    }
    return list;
}

std::string AuraFlags(Trinity::Admin::ActiveAura const& aura)
{
    std::string flags;
    if (aura.Passive)
        flags += 'p';
    if (!aura.Positive)
        flags += 'h';
    return flags;
}

Trinity::Admin::InspectKind InspectKindOf(Trinity::Admin::SpawnKind kind)
{
    return kind == Trinity::Admin::SpawnKind::GameObject ? Trinity::Admin::InspectKind::GameObject : Trinity::Admin::InspectKind::Creature;
}

Optional<Trinity::Admin::SpawnKind> SpawnKindFromName(std::string_view name)
{
    if (name == "creature")
        return Trinity::Admin::SpawnKind::Creature;
    if (name == "gameobject")
        return Trinity::Admin::SpawnKind::GameObject;
    return {};
}

std::string_view QuestProgressName(QuestProgress status)
{
    switch (status)
    {
        case QuestProgress::Incomplete:
            return "incomplete";
        case QuestProgress::Complete:
            return "complete";
        case QuestProgress::Failed:
            return "failed";
        case QuestProgress::Rewarded:
            return "rewarded";
        default:
            return "none";
    }
}

std::string_view SpellLayerName(SpellLayer layer)
{
    switch (layer)
    {
        case SpellLayer::Db2:
            return "db2";
        case SpellLayer::Hotfix:
            return "hotfix";
        case SpellLayer::Serverside:
            return "serverside";
        case SpellLayer::Correction:
            return "correction";
        case SpellLayer::Classic:
            return "classic";
        default:
            return "";
    }
}

std::vector<std::string> InspectedSpellFieldNames()
{
    std::vector<std::string> names = { "castTimeMs", "durationMs", "recoveryTime", "categoryRecoveryTime", "categoryId", "chargeCategoryId", "rangeMin",
        "rangeMax", "schoolMask", "powerCosts[0].powerType", "powerCosts[0].manaCost", "manaCost", "manaCostPct" };
    for (uint32 effect = 0; effect < 3; ++effect)
        for (std::string_view field : { "effect", "applyAuraName", "basePoints", "triggerSpell" })
            names.push_back(Trinity::StringFormat("effects[{}].{}", effect, field));
    return names;
}
}

std::string_view InspectKindName(Trinity::Admin::InspectKind kind)
{
    switch (kind)
    {
        case Trinity::Admin::InspectKind::GameObject:
            return "gameobject";
        case Trinity::Admin::InspectKind::Quest:
            return "quest";
        default:
            return "creature";
    }
}

Message InspectMessage(uint16 id, InspectedEntity const& entity, std::size_t shownAuras)
{
    Trinity::Admin::GetLiveObjectResponse const& live = entity.Live;
    Trinity::Admin::SpawnInfo const& spawn = live.Spawn;
    bool const creature = entity.Kind == Trinity::Admin::SpawnKind::Creature;
    uint64 const spawnId = spawn.Persistent ? spawn.SpawnId : 0;

    Message message{ .Id = id, .Op = "OK", .Payload = { { "kind", std::string(InspectKindName(InspectKindOf(entity.Kind))) },
        { "entry", std::to_string(spawn.Entry) } } };
    AddText(message.Payload, "name", spawn.Name);
    message.Payload.emplace_back("guid", std::to_string(entity.GuidCounter));
    message.Payload.emplace_back("spawnid", std::to_string(spawnId));
    message.Payload.emplace_back("map", std::to_string(spawn.MapId));
    message.Payload.emplace_back("x", Trinity::StringFormat("{:.2f}", spawn.PositionX));
    message.Payload.emplace_back("y", Trinity::StringFormat("{:.2f}", spawn.PositionY));
    message.Payload.emplace_back("z", Trinity::StringFormat("{:.2f}", spawn.PositionZ));
    message.Payload.emplace_back("state", LiveStateName(spawn.State));
    if (creature)
    {
        message.Payload.emplace_back("hp", std::to_string(live.Health));
        message.Payload.emplace_back("maxhp", std::to_string(live.MaxHealth));
        message.Payload.emplace_back("level", entity.MinLevel == entity.MaxLevel ? std::to_string(entity.MinLevel)
            : Trinity::StringFormat("{}-{}", entity.MinLevel, entity.MaxLevel));
        AddText(message.Payload, "faction", TemplateValue(entity.Template, "faction"));
        AddText(message.Payload, "npcflag", TemplateValue(entity.Template, "npcFlags"));
    }
    else
    {
        AddText(message.Payload, "type", TemplateValue(entity.Template, "type"));
        AddText(message.Payload, "display", TemplateValue(entity.Template, "displayId"));
    }
    if (spawnId)
    {
        message.Payload.emplace_back("dbpos", Trinity::StringFormat("{},{:.2f},{:.2f},{:.2f}", spawn.MapId, live.LoadedPositionX, live.LoadedPositionY,
            live.LoadedPositionZ));
        message.Payload.emplace_back("respawn", std::to_string(live.RespawnDelaySeconds));
    }
    AddText(message.Payload, "phase", IdList(live.PhaseIds));
    if (!creature)
    {
        message.Payload.emplace_back("gostate", std::to_string(live.GameObjectState));
        message.Payload.emplace_back("lootstate", std::to_string(live.LootState));
    }
    AddText(message.Payload, "ai", live.AiName);
    AddText(message.Payload, "script", live.ScriptName);
    AddText(message.Payload, "qstart", IdList(entity.QuestStarts));
    AddText(message.Payload, "qend", IdList(entity.QuestEnds));
    message.Payload.emplace_back("auras", std::to_string(entity.Auras.size()));
    for (std::size_t i = 0; i < std::min(shownAuras, entity.Auras.size()); ++i)
    {
        Trinity::Admin::ActiveAura const& aura = entity.Auras[i];
        message.Payload.emplace_back("a" + std::to_string(i + 1), Trinity::StringFormat("{},{},{},{},{},{}", aura.SpellId, aura.Stacks, aura.DurationMs,
            aura.MaxDurationMs, AuraFlags(aura), aura.SpellName));
    }
    return message;
}

Message InspectQuestMessage(uint16 id, InspectedQuest const& quest, std::size_t shownObjectives)
{
    Message message{ .Id = id, .Op = "OK", .Payload = { { "kind", "quest" }, { "entry", std::to_string(quest.Entry) } } };
    AddText(message.Payload, "name", quest.Name);
    message.Payload.emplace_back("level", std::to_string(quest.Level));
    message.Payload.emplace_back("minlevel", std::to_string(quest.MinLevel));
    message.Payload.emplace_back("status", QuestProgressName(quest.Status));
    if (quest.TimerSeconds)
        message.Payload.emplace_back("timer", std::to_string(*quest.TimerSeconds));
    message.Payload.emplace_back("objectives", std::to_string(quest.Objectives.size()));
    bool const progressing = quest.Status == QuestProgress::Incomplete || quest.Status == QuestProgress::Complete
        || quest.Status == QuestProgress::Failed;
    for (std::size_t i = 0; i < std::min(quest.Objectives.size(), shownObjectives); ++i)
    {
        Trinity::Admin::QuestObjectiveProgress const& objective = quest.Objectives[i];
        message.Payload.emplace_back("o" + std::to_string(i + 1), Trinity::StringFormat("{},{},{}", progressing ? objective.Count : 0,
            objective.Amount, objective.Description));
    }
    return message;
}

Message InspectSpellMessage(uint16 id, InspectedSpell const& spell, std::size_t shownFields)
{
    Message message{ .Id = id, .Op = "OK", .Payload = { { "kind", "spell" }, { "entry", std::to_string(spell.Entry) } } };
    AddText(message.Payload, "name", spell.Name);
    message.Payload.emplace_back("provenance", spell.Provenance ? "1" : "0");
    std::size_t shown = 0;
    for (std::string const& name : InspectedSpellFieldNames())
    {
        if (shown >= shownFields)
            break;
        auto field = std::ranges::find(spell.Fields, name, &SpellInfoField::Name);
        if (field == spell.Fields.end())
            continue;
        ++shown;
        message.Payload.emplace_back("f" + std::to_string(shown), Trinity::StringFormat("{},{},{},{}", field->Name, SpellLayerName(field->Layer),
            field->Source, field->Value));
    }
    if (spell.Cooldown && spell.Cooldown->OnHold)
        message.Payload.emplace_back("cooldown", "-1");
    else if (spell.Cooldown && spell.Cooldown->RemainingMs > 0)
        message.Payload.emplace_back("cooldown", std::to_string(spell.Cooldown->RemainingMs));
    if (spell.CategoryRemainingMs > 0)
        message.Payload.emplace_back("catcooldown", std::to_string(spell.CategoryRemainingMs));
    if (spell.Charges)
        message.Payload.emplace_back("charges", Trinity::StringFormat("{},{},{}", spell.Charges->ConsumedCharges, spell.Charges->MaxCharges,
            spell.Charges->NextChargeMs));
    return message;
}

Message InspectInfoMessage(AddonInspectRequest const& inspect)
{
    Message message{ .Id = 0, .Op = "INSPECTINFO", .Payload = {
        { "kind", std::string(InspectKindName(inspect.Kind)) },
        { "entry", std::to_string(inspect.Entry) },
        { "rows", std::to_string(inspect.MatrixRows) } } };
    std::string matrix;
    for (Trinity::Admin::AddonMatrixStatus const& status : inspect.MatrixStatuses)
        matrix += Trinity::StringFormat("{}{}:{}", matrix.empty() ? "" : ",", status.Status, status.Cells);
    AddText(message.Payload, "matrix", matrix);
    if (inspect.FindingsKnown)
    {
        message.Payload.emplace_back("findings", std::to_string(inspect.Findings));
        message.Payload.emplace_back("open", std::to_string(inspect.OpenFindings));
    }
    return message;
}

Message TicketAnswerMessage(AddonTicketAnswerRequest const& answer)
{
    Message message{ .Id = uint16(answer.MessageId), .Op = answer.Error.empty() ? "OK" : "ERR" };
    if (!answer.Error.empty())
        message.Payload.emplace_back("code", answer.Error);
    for (Trinity::Admin::AddonField const& field : answer.Fields)
        message.Payload.emplace_back(field.Key, field.Value);
    return message;
}

Message TicketNewMessage(NewTicket const& ticket)
{
    Message message{ .Id = 0, .Op = "TICKETNEW", .Payload = { { "id", std::to_string(ticket.Id) }, { "category", ticket.Category } } };
    if (!ticket.CharacterName.empty())
        message.Payload.emplace_back("character", ticket.CharacterName);
    message.Payload.emplace_back("subject", ListedText(ticket.Subject, MaxTicketSubjectBytes));
    return message;
}

ErrorCode RejectionError(Rejection const& rejection)
{
    using Trinity::Admin::RejectionCode;
    using Trinity::Admin::RejectionDetail;

    switch (rejection.Detail)
    {
        case RejectionDetail::CharacterNotOnline:
        case RejectionDetail::TargetNotInWorld:
            return ErrorCode::NotOnline;
        case RejectionDetail::AlreadyBanned:
            return ErrorCode::AlreadyBanned;
        case RejectionDetail::IpNotKnown:
            return ErrorCode::IpNotKnown;
        case RejectionDetail::ItemNotFound:
            return ErrorCode::ItemNotFound;
        case RejectionDetail::TargetHigherSecurity:
            return ErrorCode::HigherSecurity;
        default:
            break;
    }

    switch (rejection.Code)
    {
        case RejectionCode::PermissionDenied:
            return ErrorCode::PermissionDenied;
        case RejectionCode::NotFound:
            return ErrorCode::NotFound;
        case RejectionCode::InvalidRequest:
            return rejection.Detail == RejectionDetail::Unspecified ? ErrorCode::Invalid : ErrorCode::Failed;
        case RejectionCode::Unavailable:
        case RejectionCode::Internal:
            return ErrorCode::Unavailable;
        default:
            return ErrorCode::Failed;
    }
}

std::string_view PushKindName(AddonPushKind kind)
{
    return kind == AddonPushKind::Task ? "task" : "message";
}

Message PushMessage(AddonPushKind kind, std::string_view text, std::string_view from)
{
    return Message{ .Id = 0, .Op = "PUSH", .Payload = { { "kind", std::string(PushKindName(kind)) }, { "text", std::string(text) }, { "from", std::string(from) } } };
}

Message RestartMessage(RestartNotice const& notice)
{
    Message message{ .Id = 0, .Op = "RESTART", .Payload = { { "in", std::to_string(notice.Cancel ? 0 : notice.InSeconds) },
        { "restart", notice.Restart && !notice.Cancel ? "1" : "0" }, { "reason", notice.Cancel ? std::string() : notice.Reason } } };
    if (notice.Cancel)
        message.Payload.emplace_back("cancel", "1");
    return message;
}

bool IsWhisperToSelf(ChatMsg type, std::string const& target, Optional<ObjectGuid> const& targetGuid, Sender const& sender)
{
    if (type != CHAT_MSG_WHISPER)
        return false;

    if (targetGuid && !targetGuid->IsEmpty())
        return *targetGuid == sender.Guid;

    ExtendedPlayerName name = ExtractExtendedPlayerName(target);
    if (!normalizePlayerName(name.Name) || name.Name != sender.Name)
        return false;

    return name.Realm.empty() || name.Realm == sender.Realm;
}

bool IsAdminChannelMessage(std::string_view ruleset, std::string_view prefix)
{
    return ruleset == Trinity::Rules::ForeverRulesetName && IsChannelPrefix(prefix);
}

Route RouteAddonMessage(std::string_view ruleset, std::string_view prefix, bool channelEnabled, bool whisperToSelf)
{
    if (!IsAdminChannelMessage(ruleset, prefix))
        return Route::PassThrough;

    if (!channelEnabled || !whisperToSelf)
        return Route::Drop;

    return Route::Channel;
}

namespace
{
struct Settled
{
    Message Answer;
    AddonActionEvent Event;
};

AddonActionEvent ActionEvent(Message const& request, Actor const& actor, std::string_view action, std::string_view targetName, uint64 targetGuid,
    std::string parameters, std::string_view reason, std::string_view result)
{
    return AddonActionEvent{ .BattlenetAccountId = actor.BattlenetAccountId, .GameAccountId = actor.GameAccountId,
        .CharacterGuid = actor.CharacterGuid, .Action = std::string(action), .TargetGuid = targetGuid, .TargetName = std::string(targetName),
        .ParametersJson = std::move(parameters), .Reason = std::string(reason), .Result = std::string(result), .MessageId = request.Id };
}

AddonActionEvent ActionEvent(Message const& request, Actor const& actor, TargetOp op, std::string_view targetName, uint64 targetGuid,
    std::string parameters, std::string_view reason, std::string_view result)
{
    return ActionEvent(request, actor, ActionName(op), targetName, targetGuid, std::move(parameters), reason, result);
}

struct SpawnOrder
{
    uint32 Entry = 0;
    bool Persistent = false;
    SpawnPlace Place;
    std::string Reason;
};

bool HasExactly(Fields const& fields, std::initializer_list<std::string_view> keys)
{
    return fields.size() == keys.size() && std::ranges::all_of(keys, [&](std::string_view key)
    {
        return std::ranges::count_if(fields, [key](Field const& field) { return field.first == key; }) == 1;
    });
}

Optional<float> ReadDecimal(std::string_view text)
{
    constexpr std::size_t MaxDecimalBytes = 16;
    if (text.empty() || text.size() > MaxDecimalBytes)
        return {};

    std::string_view rest = text.starts_with('-') ? text.substr(1) : text;
    std::size_t const point = rest.find('.');
    std::string_view const whole = rest.substr(0, point);
    std::string_view const fraction = point == std::string_view::npos ? std::string_view() : rest.substr(point + 1);
    if (whole.empty() || !AllDigits(whole))
        return {};
    if (point != std::string_view::npos && (fraction.empty() || !AllDigits(fraction)))
        return {};

    Optional<float> value = Trinity::StringTo<float>(text);
    if (!value || !std::isfinite(*value))
        return {};
    return *value;
}

Optional<SpawnOrder> ParseSpawnOrder(Fields const& fields)
{
    SpawnOrder order;
    if (HasExactly(fields, { "entry", "persistent", "reason" }))
        order.Place.Position = SpawnPosition::Self;
    else if (HasExactly(fields, { "entry", "persistent", "reason", "front", "right" }))
        order.Place.Position = SpawnPosition::Offset;
    else if (HasExactly(fields, { "entry", "persistent", "reason", "map", "x", "y" }))
        order.Place.Position = SpawnPosition::Map;
    else
        return {};

    Optional<uint32> entry = ReadNumber(*FindField(fields, "entry"), std::numeric_limits<uint32>::max());
    std::string_view const persistent = *FindField(fields, "persistent");
    Optional<std::string> reason = ReadReason(*FindField(fields, "reason"));
    if (!entry || (persistent != "0" && persistent != "1") || !reason)
        return {};

    order.Entry = *entry;
    order.Persistent = persistent == "1";
    order.Reason = std::move(*reason);

    if (order.Place.Position == SpawnPosition::Offset)
    {
        constexpr float MaxOffset = 100.0f;
        Optional<float> front = ReadDecimal(*FindField(fields, "front"));
        Optional<float> right = ReadDecimal(*FindField(fields, "right"));
        if (!front || !right || std::fabs(*front) > MaxOffset || std::fabs(*right) > MaxOffset || (*front == 0.0f && *right == 0.0f))
            return {};
        order.Place.Front = *front;
        order.Place.Right = *right;
    }
    else if (order.Place.Position == SpawnPosition::Map)
    {
        std::string_view const map = *FindField(fields, "map");
        Optional<uint32> mapId = !map.empty() && map.size() <= 10 && AllDigits(map)
            ? Trinity::StringTo<uint32>(map) : Optional<uint32>();
        Optional<float> x = ReadDecimal(*FindField(fields, "x"));
        Optional<float> y = ReadDecimal(*FindField(fields, "y"));
        if (!mapId || !x || !y)
            return {};
        order.Place.MapId = *mapId;
        order.Place.X = *x;
        order.Place.Y = *y;
    }

    return order;
}

std::string_view SpawnPositionName(SpawnPosition position)
{
    switch (position)
    {
        case SpawnPosition::Offset:
            return "offset";
        case SpawnPosition::Map:
            return "map";
        default:
            return "self";
    }
}

void WriteMapPoint(Trinity::Admin::JsonWriter& writer, uint32 mapId, Optional<uint32> instanceId, float x, float y)
{
    writer.Key("mapId");
    writer.Uint(mapId);
    if (instanceId)
    {
        writer.Key("instanceId");
        writer.Uint(*instanceId);
    }
    writer.Key("x");
    writer.Double(x);
    writer.Key("y");
    writer.Double(y);
}

void WriteSpot(Trinity::Admin::JsonWriter& writer, Location const& spot)
{
    WriteMapPoint(writer, spot.MapId, spot.InstanceId, spot.X, spot.Y);
    writer.Key("z");
    writer.Double(spot.Z);
    writer.Key("orientation");
    writer.Double(spot.Orientation);
}

struct SpawnKey
{
    bool Persistent = false;
    uint64 SpawnId = 0;
    std::string Guid;

    static SpawnKey Of(Trinity::Admin::SpawnInfo const& spawn)
    {
        return { .Persistent = spawn.Persistent, .SpawnId = spawn.SpawnId, .Guid = spawn.Persistent ? std::string() : spawn.Guid };
    }

    Field AsField() const
    {
        if (Persistent)
            return { "spawnid", std::to_string(SpawnId) };
        return { "guid", Guid };
    }

    void Write(Trinity::Admin::JsonWriter& writer) const
    {
        if (Persistent)
        {
            writer.Key("spawnId");
            writer.Uint64(SpawnId);
        }
        else
        {
            writer.Key("guid");
            WriteString(writer, Guid);
        }
    }
};

std::string SpawnParameters(SpawnOrder const& order, Location const* spot, Trinity::Admin::SpawnInfo const* spawned)
{
    return ParametersJson([&](Trinity::Admin::JsonWriter& writer)
    {
        writer.Key("kind");
        WriteString(writer, "creature");
        writer.Key("entry");
        writer.Uint(order.Entry);
        writer.Key("persistent");
        writer.Bool(order.Persistent);
        writer.Key("position");
        WriteString(writer, SpawnPositionName(order.Place.Position));
        if (order.Place.Position == SpawnPosition::Offset)
        {
            writer.Key("front");
            writer.Double(order.Place.Front);
            writer.Key("right");
            writer.Double(order.Place.Right);
        }
        if (spot)
            WriteSpot(writer, *spot);
        else if (order.Place.Position == SpawnPosition::Map)
            WriteMapPoint(writer, order.Place.MapId, {}, order.Place.X, order.Place.Y);
        if (spawned)
        {
            SpawnKey::Of(*spawned).Write(writer);
            writer.Key("inWorld");
            writer.Bool(spawned->InWorld);
        }
    });
}

ErrorCode SpawnerError(Rejection const& rejection)
{
    using Trinity::Admin::RejectionCode;
    using Trinity::Admin::RejectionDetail;

    switch (rejection.Detail)
    {
        case RejectionDetail::EntryNotFound:
            return ErrorCode::CreatureNotFound;
        case RejectionDetail::EntryNotSpawnable:
            return ErrorCode::Invalid;
        case RejectionDetail::MapNotPersistent:
            return ErrorCode::MapNotPersistent;
        case RejectionDetail::GridNotLoaded:
            return ErrorCode::GridNotLoaded;
        case RejectionDetail::InvalidDestination:
            return ErrorCode::NoGround;
        case RejectionDetail::SpawnNotFound:
            return ErrorCode::SpawnNotFound;
        default:
            break;
    }

    switch (rejection.Code)
    {
        case RejectionCode::PermissionDenied:
            return ErrorCode::PermissionDenied;
        case RejectionCode::Unavailable:
            return ErrorCode::Unavailable;
        default:
            return ErrorCode::Failed;
    }
}

Message SpawnerRefusal(uint16 id, Rejection const& rejection, ErrorCode code)
{
    if (code == ErrorCode::PermissionDenied)
        return PermissionDenied(id, rejection.RequiredPermission ? rejection.RequiredPermission : rbac::RBAC_PERM_ADMIN_WORLD_SPAWN);
    return ErrorMessage(code, id);
}

Settled SpawnerFailure(Message const& request, Actor const& actor, std::string_view action, std::string parameters, std::string_view reason,
    AdminResponse const& response, std::string_view what)
{
    Rejection const* rejection = std::get_if<Rejection>(&response.Result);
    Rejection const refusal = rejection ? *rejection : Rejection{ .Code = Trinity::Admin::RejectionCode::Internal };
    ErrorCode const code = SpawnerError(refusal);
    if (rejection)
        TC_LOG_DEBUG("server.admin.addon", "FCADM: account {} could not {}: {}", actor.GameAccountId, what, rejection->Message);
    return { SpawnerRefusal(request.Id, refusal, code), ActionEvent(request, actor, action, "", 0, std::move(parameters), reason, ErrorCodeName(code)) };
}

struct SpawnTarget
{
    uint64 SpawnId = 0;
    ObjectGuid Guid;
    std::string Reason;

    SpawnKey Key() const
    {
        if (SpawnId)
            return { .Persistent = true, .SpawnId = SpawnId };
        return { .Guid = Guid.ToString() };
    }
};

Optional<SpawnTarget> ParseSpawnTarget(Fields const& fields)
{
    SpawnTarget target;
    if (HasExactly(fields, { "spawnid", "reason" }))
    {
        std::string_view const text = *FindField(fields, "spawnid");
        if (text.empty() || text.size() > 20 || !AllDigits(text))
            return {};
        Optional<uint64> spawnId = Trinity::StringTo<uint64>(text);
        if (!spawnId || *spawnId == 0)
            return {};
        target.SpawnId = *spawnId;
    }
    else if (HasExactly(fields, { "guid", "reason" }))
    {
        ObjectGuid const guid = ObjectGuid::FromString(*FindField(fields, "guid"));
        if (guid == ObjectGuid::FromStringFailed || !guid.IsCreatureOrVehicle())
            return {};
        target.Guid = guid;
    }
    else
        return {};

    Optional<std::string> reason = ReadReason(*FindField(fields, "reason"));
    if (!reason)
        return {};
    target.Reason = std::move(*reason);
    return target;
}

void WriteSpawnTarget(Trinity::Admin::JsonWriter& writer, SpawnTarget const& target)
{
    writer.Key("kind");
    WriteString(writer, "creature");
    target.Key().Write(writer);
}

std::string MoveParameters(SpawnTarget const& target, Location const* spot, Trinity::Admin::SpawnInfo const* moved)
{
    return ParametersJson([&](Trinity::Admin::JsonWriter& writer)
    {
        WriteSpawnTarget(writer, target);
        if (spot)
            WriteSpot(writer, *spot);
        if (moved)
        {
            writer.Key("inWorld");
            writer.Bool(moved->InWorld);
        }
    });
}

std::string DeleteParameters(SpawnTarget const& target, Trinity::Admin::DeleteSpawnResponse const* deleted)
{
    return ParametersJson([&](Trinity::Admin::JsonWriter& writer)
    {
        WriteSpawnTarget(writer, target);
        if (deleted)
        {
            writer.Key("entry");
            writer.Uint(deleted->Spawn.Entry);
            writer.Key("objectsRemoved");
            writer.Uint(deleted->ObjectsRemoved);
        }
    });
}

std::string Coordinate(float value)
{
    return Trinity::StringFormat("{:.2f}", value);
}

Settled Settle(Message const& request, TargetRequest const& target, CharacterRef const& character, Actor const& actor,
    AdminResponse const& response, bool sensitive)
{
    using namespace Trinity::Admin;

    if (Rejection const* rejection = std::get_if<Rejection>(&response.Result))
    {
        ErrorCode code = RejectionError(*rejection);
        if (target.Op == TargetOp::GiveItem && rejection->Code == RejectionCode::Internal)
            code = ErrorCode::Failed;
        std::string parameters = "{}";
        if (target.Op == TargetOp::Mute)
            parameters = ParametersJson([&](JsonWriter& writer)
            {
                writer.Key("durationMinutes");
                writer.Uint(target.Minutes);
            });
        else if (target.Op == TargetOp::Ban)
            parameters = ParametersJson([&](JsonWriter& writer)
            {
                writer.Key("banTarget");
                WriteString(writer, BanTargetName(target.Ban));
                writer.Key("durationSeconds");
                writer.Uint(target.Minutes * uint32(MINUTE));
                writer.Key("permanent");
                writer.Bool(false);
            });
        else if (target.Op == TargetOp::Goto)
            parameters = ParametersJson([&](JsonWriter& writer)
            {
                writer.Key("targetGuid");
                writer.Uint64(character.Guid);
            });
        else if (target.Op == TargetOp::GiveItem)
            parameters = ParametersJson([&](JsonWriter& writer) { WriteItemGrant(writer, target); });

        TC_LOG_DEBUG("server.admin.addon", "FCADM: account {} could not run {} on {} ({}): {}", actor.GameAccountId,
            TargetOpName(target.Op), character.Name, character.Guid, rejection->Message);

        AddonActionEvent event = ActionEvent(request, actor, target.Op, character.Name, character.Guid, std::move(parameters), target.Reason,
            ErrorCodeName(code));
        if (code == ErrorCode::PermissionDenied)
            return { PermissionDenied(request.Id, rejection->RequiredPermission ? rejection->RequiredPermission : TargetPermission(target.Op)),
                std::move(event) };
        return { ErrorMessage(code, request.Id), std::move(event) };
    }

    Message ok{ .Id = request.Id, .Op = "OK" };
    std::string parameters = "{}";
    std::string name = character.Name;
    if (KickResponse const* kick = std::get_if<KickResponse>(&response.Result))
    {
        if (!kick->CharacterName.empty())
            name = kick->CharacterName;
        ok.Payload.emplace_back("name", name);
        parameters = ParametersJson([&](JsonWriter& writer)
        {
            writer.Key("characterName");
            WriteString(writer, name);
        });
    }
    else if (MuteResponse const* mute = std::get_if<MuteResponse>(&response.Result))
    {
        ok.Payload = { { "name", name }, { "minutes", std::to_string(mute->DurationMinutes) }, { "online", mute->Online ? "1" : "0" } };
        parameters = ParametersJson([&](JsonWriter& writer)
        {
            writer.Key("durationMinutes");
            writer.Uint(mute->DurationMinutes);
            writer.Key("online");
            writer.Bool(mute->Online);
            writer.Key("accountId");
            writer.Uint(mute->AccountId);
        });
    }
    else if (BanResponse const* ban = std::get_if<BanResponse>(&response.Result))
    {
        if (!ban->CharacterName.empty())
            name = ban->CharacterName;
        ok.Payload = { { "name", name }, { "target", std::string(BanTargetName(ban->Target)) }, { "until", std::to_string(ban->UnbanAtUnix) },
            { "kicked", std::to_string(ban->SessionsKicked) } };
        if (!ban->Ip.empty() && sensitive)
            ok.Payload.emplace_back("ip", ban->Ip);
        parameters = ParametersJson([&](JsonWriter& writer)
        {
            writer.Key("banTarget");
            WriteString(writer, BanTargetName(ban->Target));
            writer.Key("durationSeconds");
            writer.Uint(target.Minutes * uint32(MINUTE));
            writer.Key("permanent");
            writer.Bool(ban->Permanent);
            writer.Key("accountId");
            writer.Uint(ban->AccountId);
            writer.Key("sessionsKicked");
            writer.Uint(ban->SessionsKicked);
            if (!ban->Ip.empty())
            {
                writer.Key("ip");
                WriteString(writer, ban->Ip);
            }
        });
    }
    else if (TeleportResult const* teleport = std::get_if<TeleportResult>(&response.Result))
    {
        ok.Payload.emplace_back("name", name);
        parameters = ParametersJson([&](JsonWriter& writer)
        {
            if (target.Op == TargetOp::Goto)
            {
                writer.Key("targetGuid");
                writer.Uint64(character.Guid);
            }
            else
            {
                writer.Key("characterName");
                WriteString(writer, name);
            }
            writer.Key("online");
            writer.Bool(teleport->Moved.Online);
            writer.Key("zoneId");
            writer.Uint(teleport->Moved.ZoneId);
        });
    }
    else if (GiveItemResponse const* given = std::get_if<GiveItemResponse>(&response.Result))
    {
        ok.Payload = { { "name", name }, { "item", std::to_string(target.ItemId) }, { "count", std::to_string(target.Count) },
            { "bags", std::to_string(given->CountInBags) }, { "mailed", std::to_string(given->CountMailed) } };
        if (given->SaveFailed)
            ok.Payload.emplace_back("saved", "0");
        parameters = ParametersJson([&](JsonWriter& writer)
        {
            WriteItemGrant(writer, target);
            writer.Key("delivery");
            WriteString(writer, DeliveryName(given->Delivery));
            writer.Key("countInBags");
            writer.Uint(given->CountInBags);
            writer.Key("countMailed");
            writer.Uint(given->CountMailed);
            writer.Key("mailIds");
            writer.StartArray();
            for (uint64 mailId : given->MailIds)
                writer.Uint64(mailId);
            writer.EndArray();
            if (given->SaveFailed)
            {
                writer.Key("saveFailed");
                writer.Bool(true);
            }
        });
    }
    else
    {
        return { ErrorMessage(ErrorCode::Failed, request.Id),
            ActionEvent(request, actor, target.Op, character.Name, character.Guid, "{}", target.Reason, ErrorCodeName(ErrorCode::Failed)) };
    }

    TC_LOG_INFO("server.admin", "FCADM: account {} ran {} on {} ({}): {}", actor.GameAccountId, TargetOpName(target.Op), name,
        character.Guid, target.Reason);
    return { std::move(ok), ActionEvent(request, actor, target.Op, name, character.Guid, std::move(parameters), target.Reason, "success") };
}
}

void Channel::Receive(std::string_view frame, Clock::time_point now)
{
    if (!_session.HasPermission(rbac::RBAC_PERM_ADMIN_ADDON_USE))
    {
        TC_LOG_DEBUG("server.admin.addon", "FCADM frame dropped: the session lacks ADMIN_ADDON_USE");
        return;
    }

    if (!TakeToken(now))
    {
        if (!_rateLimitAnswered)
        {
            _rateLimitAnswered = true;
            SendError(ErrorCode::RateLimited, ReadableId(frame));
        }
        return;
    }

    _rateLimitAnswered = false;

    if (ReadableId(frame) == 0)
    {
        SendError(ErrorCode::BadFrame, 0);
        return;
    }

    Reassembler::Result result = _reassembler.Add(frame, now);
    if (Error const* error = std::get_if<Error>(&result))
    {
        SendError(error->Code, error->Id);
        return;
    }

    if (Message const* request = std::get_if<Message>(&result))
    {
        if (std::ranges::any_of(_inFlight, [&](InFlight const& running)
        {
            return running.Request.Id == request->Id && running.Request.Op == request->Op && running.Request.Payload == request->Payload;
        }))
            return;

        auto remembered = std::ranges::find_if(_answers, [&](RememberedAnswer const& answer)
        {
            return answer.Request.Id == request->Id && answer.Request.Op == request->Op && answer.Request.Payload == request->Payload
                && now - answer.Received < RepeatWindow;
        });
        bool caps = false;
        if (remembered != _answers.end())
        {
            Send(remembered->Frames);
            caps = remembered->Caps;
        }
        else
            caps = Answer(*request, now);

        if (caps)
            if (Optional<RestartNotice> restart = _session.PendingRestart())
                Push(RestartMessage(*restart));
    }
}

bool Channel::CanPush()
{
    return _helloCompleted && _session.HasPermission(rbac::RBAC_PERM_ADMIN_ADDON_USE);
}

bool Channel::Push(Message const& message)
{
    if (!CanPush())
        return false;

    Optional<std::vector<std::string>> frames = Encode(message);
    if (!frames)
        return false;

    Send(*frames);
    return true;
}

bool Channel::Push(Message const& message, uint32 permission)
{
    return _session.HasPermission(permission) && Push(message);
}

TicketAnswerOutcome Channel::AnswerTicket(Message const& answer, Clock::time_point now)
{
    if (!CanPush())
        return TicketAnswerOutcome::NotConnected;

    auto pending = std::ranges::find_if(_inFlight, [&](InFlight const& running)
    {
        return running.TicketDeadline && running.Request.Id == answer.Id;
    });
    if (pending == _inFlight.end())
        return TicketAnswerOutcome::NotPending;

    Message const request = std::move(pending->Request);
    _inFlight.erase(pending);
    if (!_session.HasPermission(rbac::RBAC_PERM_ADMIN_TICKETS))
        Reply(request, PermissionDenied(request.Id, rbac::RBAC_PERM_ADMIN_TICKETS), now);
    else
        Reply(request, answer, now);
    return TicketAnswerOutcome::Sent;
}

namespace
{
bool TakeBucketToken(uint64& tokenMicros, Optional<Clock::time_point>& lastRefill, Clock::time_point now, uint64 burst, uint64 perSecond)
{
    uint64 const capacityMicros = burst * MicrosPerToken;

    if (lastRefill && now > *lastRefill)
    {
        uint64 elapsed = uint64(std::chrono::duration_cast<std::chrono::microseconds>(now - *lastRefill).count());
        tokenMicros = std::min(capacityMicros, tokenMicros + std::min(elapsed, capacityMicros) * perSecond);
    }
    if (!lastRefill || now > *lastRefill)
        lastRefill = now;

    if (tokenMicros < MicrosPerToken)
        return false;

    tokenMicros -= MicrosPerToken;
    return true;
}

constexpr std::string_view UnstoredSearchOps[] = { "ITEMSEARCH", "NPCSEARCH", "NEARBY", "INSPECT", "QUESTSEARCH", "SPELLSEARCH", "INSPECTNEAR", "TICKETS" };

std::size_t LargestFitting(std::size_t all, std::function<Message(std::size_t)> const& build)
{
    std::size_t fitting = 0;
    std::size_t tooMany = all;
    while (tooMany - fitting > 1)
    {
        std::size_t const middle = fitting + (tooMany - fitting) / 2;
        if (Encode(build(middle)))
            fitting = middle;
        else
            tooMany = middle;
    }
    return fitting;
}

bool IsUnstoredSearch(std::string_view op)
{
    return std::ranges::find(UnstoredSearchOps, op) != std::ranges::end(UnstoredSearchOps);
}
}

bool Channel::TakeToken(Clock::time_point now)
{
    return TakeBucketToken(_tokenMicros, _lastRefill, now, RateLimitBurst, RateLimitPerSecond);
}

Optional<Message> Channel::Run(Message const& request, Clock::time_point now)
{
    if (request.Op == "HELLO")
    {
        Optional<std::string_view> proto = FindField(request.Payload, "proto");
        Optional<uint32> protoVersion = proto ? Trinity::StringTo<uint32>(*proto) : Optional<uint32>();
        if (!FindField(request.Payload, "addon") || !protoVersion || *protoVersion < 1)
            return ErrorMessage(ErrorCode::BadPayload, request.Id);

        _helloCompleted = true;
        Message caps{ .Id = request.Id, .Op = "CAPS", .Payload = {
            { "api", Trinity::StringFormat("{}.{}", CurrentApiVersion.Major, CurrentApiVersion.Minor) },
            { "proto", std::to_string(ProtocolVersion) },
            { "perms", AdminPermissionList(_session.Permissions()) } } };
        AddText(caps.Payload, "panel", _session.PanelUrl());
        caps.Payload.emplace_back("realm", std::to_string(_session.RealmId()));
        return caps;
    }

    if (Optional<TargetOp> op = TargetOpFromName(request.Op))
        return RunTarget(request, *op);

    if (request.Op == "ITEMSEARCH")
        return RunSearch(request, now, rbac::RBAC_PERM_ADMIN_ITEM_GRANT, &Session::FindItems, ItemSearchMessage);

    if (request.Op == "NPCSEARCH")
        return RunSearch(request, now, rbac::RBAC_PERM_ADMIN_WORLD_SPAWN, &Session::FindCreatures, CreatureSearchMessage);

    if (request.Op == "NEARBY")
        return RunNearby(request, now);

    if (request.Op == "SPAWN")
        return RunSpawn(request, now);

    if (request.Op == "MOVESPAWN")
        return RunMoveSpawn(request);

    if (request.Op == "DELSPAWN")
        return RunDeleteSpawn(request);

    if (request.Op == "INSPECT")
        return RunInspect(request, now);

    if (request.Op == "QUESTSEARCH")
        return RunSearch(request, now, rbac::RBAC_PERM_ADMIN_CONTENT_VIEW, &Session::FindQuests, QuestSearchMessage);

    if (request.Op == "SPELLSEARCH")
        return RunSearch(request, now, rbac::RBAC_PERM_ADMIN_CONTENT_VIEW, &Session::FindSpells, SpellSearchMessage);

    if (request.Op == "INSPECTNEAR")
        return RunInspectNear(request, now);

    if (request.Op == "TICKETS" || request.Op == "TICKETTAKE" || request.Op == "TICKETGOTO" || request.Op == "TICKETCLOSE")
        return RunTicket(request, now);

    if (Optional<ToolbarOp> op = ToolbarOpFromName(request.Op))
    {
        if (!_session.HasPermission(rbac::RBAC_PERM_ADMIN_CHAR_MODIFY))
            return PermissionDenied(request.Id, rbac::RBAC_PERM_ADMIN_CHAR_MODIFY);

        Optional<ToolbarRequest> toolbar = ParseToolbarRequest(*op, request.Payload);
        if (!toolbar)
            return ErrorMessage(ErrorCode::Invalid, request.Id);

        if (toolbar->Op == ToolbarOp::Unstuck && !toolbar->Name.empty())
            return RunUnstuck(request, *toolbar);

        return RunToolbar(request, *toolbar);
    }

    return ErrorMessage(ErrorCode::UnknownOp, request.Id);
}

Message Channel::RunToolbar(Message const& request, ToolbarRequest const& toolbar)
{
    return ToolbarAnswer(request, toolbar, _session.RunToolbar(toolbar));
}

Message Channel::ToolbarAnswer(Message const& request, ToolbarRequest const& toolbar, ToolbarResult const& result)
{
    switch (result.Outcome)
    {
        case ToolbarOutcome::Done:
            break;
        case ToolbarOutcome::NotFound:
            return ErrorMessage(ErrorCode::NotFound, request.Id);
        case ToolbarOutcome::NotOnline:
            return ErrorMessage(ErrorCode::NotOnline, request.Id);
        case ToolbarOutcome::HigherSecurity:
            return ErrorMessage(ErrorCode::HigherSecurity, request.Id);
        case ToolbarOutcome::Failed:
            return ErrorMessage(ErrorCode::Failed, request.Id);
    }

    Message ok{ .Id = request.Id, .Op = "OK" };
    switch (toolbar.Op)
    {
        case ToolbarOp::Gm:
        case ToolbarOp::Invis:
        case ToolbarOp::Fly:
            ok.Payload.emplace_back("on", toolbar.On ? "1" : "0");
            break;
        case ToolbarOp::Speed:
            ok.Payload.emplace_back("rate", toolbar.RateText);
            break;
        case ToolbarOp::Appear:
        case ToolbarOp::Summon:
        case ToolbarOp::Unstuck:
            ok.Payload.emplace_back("name", result.Name);
            break;
    }
    return ok;
}

Optional<Message> Channel::RunUnstuck(Message const& request, ToolbarRequest const& toolbar)
{
    Optional<CharacterRef> character = _session.FindCharacter(toolbar.Name);
    if (!character)
        return ErrorMessage(ErrorCode::NotFound, request.Id);

    std::shared_ptr<LoadedSecurity> loaded = std::make_shared<LoadedSecurity>();
    _session.LoadSecurity(*character, [loaded](uint32 level)
    {
        loaded->Level = level;
        loaded->Done = true;
    });
    if (loaded->Done)
        return UnstuckLoaded(request, toolbar, loaded->Level);

    _inFlight.push_back({ .Request = request, .Toolbar = toolbar, .TargetSecurity = std::move(loaded) });
    return {};
}

Optional<Message> Channel::UnstuckLoaded(Message const& request, ToolbarRequest const& toolbar, uint32 targetSecurity)
{
    if (targetSecurity > _session.Security())
        return ErrorMessage(ErrorCode::HigherSecurity, request.Id);

    std::shared_ptr<RanUnstuck> ran = std::make_shared<RanUnstuck>();
    _session.RunUnstuck(toolbar, [ran](ToolbarResult result)
    {
        ran->Result = std::move(result);
        ran->Done = true;
    });
    if (ran->Done)
        return ToolbarAnswer(request, toolbar, ran->Result);

    _inFlight.push_back({ .Request = request, .Toolbar = toolbar, .Unstuck = std::move(ran) });
    return {};
}

bool Channel::Answer(Message const& request, Clock::time_point now)
{
    Optional<Message> answer = Run(request, now);
    if (!answer)
        return false;

    return Reply(request, std::move(*answer), now);
}

bool Channel::Reply(Message const& request, Message answer, Clock::time_point now)
{
    Optional<std::vector<std::string>> frames = Encode(answer);
    if (!frames)
    {
        answer = ErrorMessage(ErrorCode::TooLarge, request.Id);
        frames = Encode(answer);
    }

    bool caps = answer.Op == "CAPS";
    bool rateLimited = answer.Op == "ERR" && !answer.Payload.empty() && answer.Payload.front().second == ErrorCodeName(ErrorCode::RateLimited);
    if (!IsUnstoredSearch(request.Op) && !rateLimited)
    {
        if (_answers.size() >= RememberedAnswers)
            _answers.pop_front();
        _answers.push_back({ .Request = request, .Received = now, .Frames = *frames, .Caps = caps });
    }

    Send(*frames);
    return caps;
}

Optional<Message> Channel::RunTarget(Message const& request, TargetOp op)
{
    uint32 const permission = TargetPermission(op);
    if (!_session.HasPermission(permission))
    {
        if (op != TargetOp::CharInfo)
            AuditRefusal(request, op, ErrorCode::PermissionDenied);
        return PermissionDenied(request.Id, permission);
    }

    if (op != TargetOp::CharInfo && !_session.AuditAvailable())
    {
        TC_LOG_WARN("server.admin", "FCADM: account {} cannot run {}: no Admin API event stream is listening to audit it",
            _session.Operator().GameAccountId, TargetOpName(op));
        return ErrorMessage(ErrorCode::Unavailable, request.Id);
    }

    Optional<TargetRequest> target = ParseTargetRequest(op, request.Payload);
    if (!target)
    {
        if (op != TargetOp::CharInfo)
            AuditRefusal(request, op, ErrorCode::Invalid);
        return ErrorMessage(ErrorCode::Invalid, request.Id);
    }

    Optional<CharacterRef> character = _session.FindCharacter(target->Name);
    if (!character)
    {
        if (op != TargetOp::CharInfo)
            Audit(request, op, target->Name, 0, op == TargetOp::GiveItem
                ? ParametersJson([&](Trinity::Admin::JsonWriter& writer) { WriteItemGrant(writer, *target); }) : "{}",
                target->Reason, ErrorCodeName(ErrorCode::NotFound));
        return ErrorMessage(ErrorCode::NotFound, request.Id);
    }

    Actor const actor = _session.Operator();
    if ((op == TargetOp::Goto || op == TargetOp::Summon) && character->Guid == actor.CharacterGuid)
    {
        Audit(request, op, character->Name, character->Guid, op == TargetOp::Goto ? ParametersJson([&](Trinity::Admin::JsonWriter& writer)
        {
            writer.Key("targetGuid");
            writer.Uint64(character->Guid);
        }) : "{}", target->Reason, ErrorCodeName(ErrorCode::Failed));
        return ErrorMessage(ErrorCode::Failed, request.Id);
    }

    if (op == TargetOp::CharInfo)
    {
        std::shared_ptr<LoadedInfo> loaded = std::make_shared<LoadedInfo>();
        _session.LoadCharacterInfo(*character, [loaded](Optional<CharacterInfo> info)
        {
            loaded->Info = std::move(info);
            loaded->Done = true;
        });
        _inFlight.push_back({ .Request = request, .Target = std::move(*target), .Character = std::move(*character), .Loaded = std::move(loaded) });
        return {};
    }

    AdminRequest admin{ .Context = { .OperatorAccountId = actor.GameAccountId,
        .RequestId = Trinity::StringFormat("addon:{}:{}:{}", actor.GameAccountId, request.Id, ++_submitted) } };
    switch (op)
    {
        case TargetOp::Kick:
            admin.Op = Trinity::Admin::Operation::Kick;
            admin.Kick = { .CharacterGuid = character->Guid, .Reason = target->Reason };
            break;
        case TargetOp::Mute:
            admin.Op = Trinity::Admin::Operation::Mute;
            admin.Mute = { .CharacterGuid = character->Guid, .DurationMinutes = target->Minutes, .Reason = target->Reason };
            break;
        case TargetOp::Ban:
            admin.Op = Trinity::Admin::Operation::Ban;
            admin.Ban = { .CharacterGuid = character->Guid, .Target = target->Ban, .DurationSeconds = target->Minutes * uint32(MINUTE),
                .Reason = target->Reason };
            break;
        case TargetOp::Goto:
            admin.Op = Trinity::Admin::Operation::TeleportToPlayer;
            admin.TeleportToPlayer = { .CharacterGuid = actor.CharacterGuid, .TargetCharacterGuid = character->Guid, .Reason = target->Reason };
            break;
        case TargetOp::Summon:
            admin.Op = Trinity::Admin::Operation::Summon;
            admin.Summon = { .CharacterGuid = character->Guid, .Reason = target->Reason };
            break;
        case TargetOp::GiveItem:
            admin.Op = Trinity::Admin::Operation::GiveItem;
            admin.GiveItem = { .CharacterGuid = character->Guid, .ItemId = target->ItemId, .Count = target->Count, .Reason = target->Reason };
            break;
        default:
            break;
    }

    std::future<AdminResponse> response = _session.Submit(admin);
    _inFlight.push_back({ .Request = request, .Target = std::move(*target), .Character = std::move(*character), .Operator = actor,
        .Response = std::move(response) });
    return {};
}

template <typename Hit>
Message Channel::RunSearch(Message const& request, Clock::time_point now, uint32 permission,
    std::vector<Hit> (Session::*find)(SearchQuery const&), Message (*answer)(uint16, std::vector<Hit>))
{
    if (!_session.HasPermission(permission))
        return PermissionDenied(request.Id, permission);

    Optional<SearchQuery> query = ParseSearchQuery(request.Payload);
    if (!query)
        return ErrorMessage(ErrorCode::Invalid, request.Id);

    if (!TakeSearchToken(now))
        return ErrorMessage(ErrorCode::RateLimited, request.Id);

    return answer(request.Id, (_session.*find)(*query));
}

bool Channel::TakeSearchToken(Clock::time_point now)
{
    return TakeBucketToken(_searchTokenMicros, _lastSearchRefill, now, SearchBurst, SearchPerSecond);
}

AdminRequest Channel::AdminRequestFor(Message const& request, Actor const& actor)
{
    return AdminRequest{ .Context = { .OperatorAccountId = actor.GameAccountId,
        .RequestId = Trinity::StringFormat("addon:{}:{}:{}", actor.GameAccountId, request.Id, ++_submitted) } };
}

void Channel::AuditSpawner(Message const& request, std::string_view action, std::string parameters, std::string_view reason, ErrorCode code)
{
    if (!_session.AuditAvailable())
        return;

    _session.Publish(ActionEvent(request, _session.Operator(), action, "", 0, std::move(parameters), reason, ErrorCodeName(code)));
}

Optional<Message> Channel::OpenSpawner(Message const& request, std::string_view action, bool parsed)
{
    if (!_session.HasPermission(rbac::RBAC_PERM_ADMIN_WORLD_SPAWN))
    {
        AuditSpawner(request, action, "{}", GivenReason(request.Payload), ErrorCode::PermissionDenied);
        return PermissionDenied(request.Id, rbac::RBAC_PERM_ADMIN_WORLD_SPAWN);
    }

    if (!_session.AuditAvailable())
    {
        TC_LOG_WARN("server.admin", "FCADM: account {} cannot run {}: no Admin API event stream is listening to audit it",
            _session.Operator().GameAccountId, request.Op);
        return ErrorMessage(ErrorCode::Unavailable, request.Id);
    }

    if (!parsed)
        return RefuseSpawner(request, action, "{}", GivenReason(request.Payload), ErrorCode::Invalid);

    return {};
}

Message Channel::RefuseSpawner(Message const& request, std::string_view action, std::string parameters, std::string_view reason, ErrorCode code)
{
    AuditSpawner(request, action, std::move(parameters), reason, code);
    return ErrorMessage(code, request.Id);
}

Message Channel::DenyPersistent(Message const& request, std::string_view action, std::string parameters, std::string_view reason)
{
    AuditSpawner(request, action, std::move(parameters), reason, ErrorCode::PermissionDenied);
    return PermissionDenied(request.Id, rbac::RBAC_PERM_ADMIN_WORLD_SPAWN_PERSISTENT);
}

Optional<Message> Channel::RunSpawn(Message const& request, Clock::time_point now)
{
    constexpr std::string_view Action = "spawn";
    Optional<SpawnOrder> order = ParseSpawnOrder(request.Payload);
    if (Optional<Message> refused = OpenSpawner(request, Action, order.has_value()))
        return refused;

    if (order->Persistent && !_session.HasPermission(rbac::RBAC_PERM_ADMIN_WORLD_SPAWN_PERSISTENT))
        return DenyPersistent(request, Action, SpawnParameters(*order, nullptr, nullptr), order->Reason);

    if (order->Place.Position == SpawnPosition::Map)
    {
        Optional<Location> here = _session.Whereabouts();
        if (here && here->MapId != order->Place.MapId && !TakeSearchToken(now))
            return ErrorMessage(ErrorCode::RateLimited, request.Id);
    }

    std::variant<Location, ErrorCode> found = _session.SpawnSpot(order->Place);
    if (ErrorCode const* code = std::get_if<ErrorCode>(&found))
        return RefuseSpawner(request, Action, SpawnParameters(*order, nullptr, nullptr), order->Reason, *code);

    Location const spot = std::get<Location>(found);
    Actor const actor = _session.Operator();
    AdminRequest admin = AdminRequestFor(request, actor);
    admin.Op = Trinity::Admin::Operation::SpawnCreature;
    admin.Spawn = { .Entry = order->Entry, .MapId = spot.MapId, .InstanceId = spot.InstanceId, .PositionX = spot.X, .PositionY = spot.Y,
        .PositionZ = spot.Z, .Orientation = spot.Orientation, .Persistent = order->Persistent, .PhaseId = spot.PhaseId, .Reason = order->Reason };

    _inFlight.push_back({ .Request = request, .Conclude = [request, actor, order = *order, spot](AdminResponse const& response) -> Concluded
    {
        if (SpawnResult const* result = std::get_if<SpawnResult>(&response.Result))
        {
            Trinity::Admin::SpawnInfo const& spawn = result->Spawn;
            Message ok{ .Id = request.Id, .Op = "OK", .Payload = { { "entry", std::to_string(spawn.Entry) }, { "name", spawn.Name } } };
            ok.Payload.push_back(SpawnKey::Of(spawn).AsField());
            ok.Payload.insert(ok.Payload.end(), { { "map", std::to_string(spawn.MapId) }, { "x", Coordinate(spawn.PositionX) },
                { "y", Coordinate(spawn.PositionY) }, { "z", Coordinate(spawn.PositionZ) } });
            TC_LOG_INFO("server.admin", "FCADM: account {} spawned creature {} on map {}: {}", actor.GameAccountId, spawn.Entry, spawn.MapId,
                order.Reason);
            return { std::move(ok), ActionEvent(request, actor, "spawn", "", 0, SpawnParameters(order, &spot, &spawn), order.Reason, "success") };
        }

        Settled failed = SpawnerFailure(request, actor, "spawn", SpawnParameters(order, &spot, nullptr), order.Reason, response,
            Trinity::StringFormat("spawn creature {}", order.Entry));
        return { std::move(failed.Answer), std::move(failed.Event) };
    }, .Audited = true, .Response = _session.Submit(admin) });
    return {};
}

Optional<Message> Channel::RunMoveSpawn(Message const& request)
{
    constexpr std::string_view Action = "move_spawn";
    Optional<SpawnTarget> target = ParseSpawnTarget(request.Payload);
    if (Optional<Message> refused = OpenSpawner(request, Action, target.has_value()))
        return refused;

    if (target->SpawnId && !_session.HasPermission(rbac::RBAC_PERM_ADMIN_WORLD_SPAWN_PERSISTENT))
        return DenyPersistent(request, Action, MoveParameters(*target, nullptr, nullptr), target->Reason);

    Optional<Location> here = _session.Whereabouts();
    if (!here)
        return RefuseSpawner(request, Action, MoveParameters(*target, nullptr, nullptr), target->Reason, ErrorCode::Failed);

    if (target->SpawnId)
    {
        Optional<uint32> spawnMap = _session.CreatureSpawnMap(target->SpawnId);
        if (!spawnMap)
            return RefuseSpawner(request, Action, MoveParameters(*target, &*here, nullptr), target->Reason, ErrorCode::SpawnNotFound);
        if (*spawnMap != here->MapId)
            return RefuseSpawner(request, Action, MoveParameters(*target, &*here, nullptr), target->Reason, ErrorCode::Failed);
    }
    else if (target->Guid.GetMapId() != here->MapId || !_session.IsAdminTemporary(target->Guid))
        return RefuseSpawner(request, Action, MoveParameters(*target, &*here, nullptr), target->Reason, ErrorCode::Failed);

    Actor const actor = _session.Operator();
    AdminRequest admin = AdminRequestFor(request, actor);
    admin.Op = Trinity::Admin::Operation::MoveSpawn;
    admin.MoveSpawn = { .Spawn = { .Kind = Trinity::Admin::SpawnKind::Creature, .SpawnId = target->SpawnId, .Guid = target->Guid,
        .MapId = here->MapId, .InstanceId = here->InstanceId }, .PositionX = here->X, .PositionY = here->Y, .PositionZ = here->Z,
        .Orientation = here->Orientation, .Reason = target->Reason };

    _inFlight.push_back({ .Request = request, .Conclude = [request, actor, target = *target, here = *here](AdminResponse const& response) -> Concluded
    {
        Field const key = target.Key().AsField();
        if (SpawnResult const* moved = std::get_if<SpawnResult>(&response.Result))
        {
            Message ok{ .Id = request.Id, .Op = "OK", .Payload = { key, { "x", Coordinate(moved->Spawn.PositionX) },
                { "y", Coordinate(moved->Spawn.PositionY) }, { "z", Coordinate(moved->Spawn.PositionZ) } } };
            TC_LOG_INFO("server.admin", "FCADM: account {} moved creature spawn {}: {}", actor.GameAccountId, key.second, target.Reason);
            return { std::move(ok), ActionEvent(request, actor, "move_spawn", "", 0, MoveParameters(target, &here, &moved->Spawn), target.Reason,
                "success") };
        }

        Settled failed = SpawnerFailure(request, actor, "move_spawn", MoveParameters(target, &here, nullptr), target.Reason, response,
            Trinity::StringFormat("change creature spawn {}", key.second));
        return { std::move(failed.Answer), std::move(failed.Event) };
    }, .Audited = true, .Response = _session.Submit(admin) });
    return {};
}

Optional<Message> Channel::RunDeleteSpawn(Message const& request)
{
    constexpr std::string_view Action = "delete_spawn";
    Optional<SpawnTarget> target = ParseSpawnTarget(request.Payload);
    if (Optional<Message> refused = OpenSpawner(request, Action, target.has_value()))
        return refused;

    if (target->SpawnId && !_session.HasPermission(rbac::RBAC_PERM_ADMIN_WORLD_SPAWN_PERSISTENT))
        return DenyPersistent(request, Action, DeleteParameters(*target, nullptr), target->Reason);

    Optional<Location> here = _session.Whereabouts();
    if (!here)
        return RefuseSpawner(request, Action, DeleteParameters(*target, nullptr), target->Reason, ErrorCode::Failed);

    if (target->SpawnId)
    {
        Optional<uint32> spawnMap = _session.CreatureSpawnMap(target->SpawnId);
        if (!spawnMap)
            return RefuseSpawner(request, Action, DeleteParameters(*target, nullptr), target->Reason, ErrorCode::SpawnNotFound);
        if (*spawnMap != here->MapId)
            return RefuseSpawner(request, Action, DeleteParameters(*target, nullptr), target->Reason, ErrorCode::Failed);
    }
    else if (!_session.IsAdminTemporary(target->Guid))
        return RefuseSpawner(request, Action, DeleteParameters(*target, nullptr), target->Reason, ErrorCode::Failed);

    Actor const actor = _session.Operator();
    AdminRequest admin = AdminRequestFor(request, actor);
    admin.Op = Trinity::Admin::Operation::DeleteSpawn;
    admin.DeleteSpawn = { .Spawn = { .Kind = Trinity::Admin::SpawnKind::Creature, .SpawnId = target->SpawnId, .Guid = target->Guid,
        .MapId = target->SpawnId ? 0 : here->MapId, .InstanceId = target->SpawnId ? 0 : here->InstanceId }, .Reason = target->Reason };

    _inFlight.push_back({ .Request = request, .Conclude = [request, actor, target = *target](AdminResponse const& response) -> Concluded
    {
        Field const key = target.Key().AsField();
        if (DeleteSpawnResponse const* deleted = std::get_if<DeleteSpawnResponse>(&response.Result))
        {
            Message ok{ .Id = request.Id, .Op = "OK", .Payload = { key, { "entry", std::to_string(deleted->Spawn.Entry) },
                { "removed", std::to_string(deleted->ObjectsRemoved) } } };
            TC_LOG_INFO("server.admin", "FCADM: account {} deleted creature spawn {}: {}", actor.GameAccountId, key.second, target.Reason);
            return { std::move(ok), ActionEvent(request, actor, "delete_spawn", "", 0, DeleteParameters(target, deleted), target.Reason, "success") };
        }

        Settled failed = SpawnerFailure(request, actor, "delete_spawn", DeleteParameters(target, nullptr), target.Reason, response,
            Trinity::StringFormat("change creature spawn {}", key.second));
        return { std::move(failed.Answer), std::move(failed.Event) };
    }, .Audited = true, .Response = _session.Submit(admin) });
    return {};
}

Optional<Message> Channel::RunNearby(Message const& request, Clock::time_point now)
{
    return ListNearby(request, now, rbac::RBAC_PERM_ADMIN_WORLD_SPAWN, Trinity::Admin::SpawnKind::Creature, NearbyMessage);
}

Optional<Message> Channel::RunInspectNear(Message const& request, Clock::time_point now)
{
    return ListNearby(request, now, rbac::RBAC_PERM_ADMIN_CONTENT_VIEW, Trinity::Admin::SpawnKind::Unspecified, InspectNearMessage);
}

Optional<Message> Channel::ListNearby(Message const& request, Clock::time_point now, uint32 permission, SpawnKind kind,
    Message (*answer)(uint16, ListSpawnsNearResponse const&))
{
    if (!_session.HasPermission(permission))
        return PermissionDenied(request.Id, permission);

    if (request.Payload.size() != 1 || request.Payload[0].first != "radius")
        return ErrorMessage(ErrorCode::Invalid, request.Id);

    Optional<uint32> radius = ReadNumber(request.Payload[0].second, MaxNearbyRadius);
    if (!radius)
        return ErrorMessage(ErrorCode::Invalid, request.Id);

    if (!TakeSearchToken(now))
        return ErrorMessage(ErrorCode::RateLimited, request.Id);

    Optional<Location> here = _session.Whereabouts();
    if (!here)
        return ErrorMessage(ErrorCode::Failed, request.Id);

    AdminRequest admin = AdminRequestFor(request, _session.Operator());
    admin.Op = Trinity::Admin::Operation::ListSpawnsNear;
    admin.ListSpawnsNear = { .MapId = here->MapId, .InstanceId = here->InstanceId, .PositionX = here->X, .PositionY = here->Y,
        .PositionZ = here->Z, .Radius = float(*radius), .Limit = uint32(MaxNearbySpawns), .Kind = kind };

    _inFlight.push_back({ .Request = request, .Conclude = [id = request.Id, permission, answer](AdminResponse const& response) -> Concluded
    {
        if (ListSpawnsNearResponse const* list = std::get_if<ListSpawnsNearResponse>(&response.Result))
            return { answer(id, *list), {} };
        if (Rejection const* rejection = std::get_if<Rejection>(&response.Result);
            rejection && rejection->Code == Trinity::Admin::RejectionCode::PermissionDenied)
            return { PermissionDenied(id, rejection->RequiredPermission ? rejection->RequiredPermission : permission), {} };
        return { ErrorMessage(ErrorCode::Failed, id), {} };
    }, .Response = _session.Submit(admin) });
    return {};
}

Message Channel::RunInspect(Message const& request, Clock::time_point now)
{
    if (!_session.HasPermission(rbac::RBAC_PERM_ADMIN_CONTENT_VIEW))
        return PermissionDenied(request.Id, rbac::RBAC_PERM_ADMIN_CONTENT_VIEW);

    Optional<std::string_view> kindName = FindField(request.Payload, "kind");
    if (!kindName)
        return ErrorMessage(ErrorCode::Invalid, request.Id);

    bool const byId = *kindName == "quest" || *kindName == "spell";
    Optional<Trinity::Admin::SpawnKind> kind = SpawnKindFromName(*kindName);
    if (!byId && (!kind || request.Payload.size() != 1))
        return ErrorMessage(ErrorCode::Invalid, request.Id);
    if (byId && (request.Payload.size() != 2 || !FindField(request.Payload, "id")))
        return ErrorMessage(ErrorCode::Invalid, request.Id);

    Optional<uint32> id;
    if (byId)
    {
        id = ReadNumber(*FindField(request.Payload, "id"), std::numeric_limits<uint32>::max());
        if (!id)
            return ErrorMessage(ErrorCode::Invalid, request.Id);
    }

    if (!TakeSearchToken(now))
        return ErrorMessage(ErrorCode::RateLimited, request.Id);

    if (*kindName == "quest")
        return RunInspectQuest(request, *id);
    if (*kindName == "spell")
        return RunInspectSpell(request, *id);

    std::variant<InspectedEntity, ErrorCode> inspected = _session.Inspect(*kind);
    if (ErrorCode const* error = std::get_if<ErrorCode>(&inspected))
        return ErrorMessage(*error, request.Id);

    InspectedEntity const& entity = std::get<InspectedEntity>(inspected);
    Message answer = InspectMessage(request.Id, entity);
    if (!Encode(answer) && Encode(InspectMessage(request.Id, entity, 0)))
        answer = InspectMessage(request.Id, entity, LargestFitting(entity.Auras.size(), [&](std::size_t shown)
        {
            return InspectMessage(request.Id, entity, shown);
        }));
    if (Encode(answer))
        PublishInspected(InspectKindOf(*kind), entity.Live.Spawn.Entry);
    return answer;
}

Message Channel::RunInspectQuest(Message const& request, uint32 questId)
{
    Optional<InspectedQuest> quest = _session.InspectQuest(questId);
    if (!quest)
        return ErrorMessage(ErrorCode::QuestNotFound, request.Id);

    Message answer = InspectQuestMessage(request.Id, *quest);
    if (!Encode(answer))
        answer = InspectQuestMessage(request.Id, *quest, LargestFitting(quest->Objectives.size(), [&](std::size_t shown)
        {
            return InspectQuestMessage(request.Id, *quest, shown);
        }));
    if (Encode(answer))
        PublishInspected(Trinity::Admin::InspectKind::Quest, quest->Entry);
    return answer;
}

Message Channel::RunInspectSpell(Message const& request, uint32 spellId)
{
    Optional<InspectedSpell> spell = _session.InspectSpell(spellId);
    if (!spell)
        return ErrorMessage(ErrorCode::SpellNotFound, request.Id);

    Message answer = InspectSpellMessage(request.Id, *spell);
    if (!Encode(answer))
        answer = InspectSpellMessage(request.Id, *spell, LargestFitting(spell->Fields.size(), [&](std::size_t shown)
        {
            return InspectSpellMessage(request.Id, *spell, shown);
        }));
    return answer;
}

Optional<Message> Channel::RunTicket(Message const& request, Clock::time_point now)
{
    using Trinity::Admin::AddonTicketAction;

    if (!_session.HasPermission(rbac::RBAC_PERM_ADMIN_TICKETS))
        return PermissionDenied(request.Id, rbac::RBAC_PERM_ADMIN_TICKETS);

    AddonTicketAction action = AddonTicketAction::List;
    uint32 ticketId = 0;
    if (request.Op == "TICKETS")
    {
        if (!request.Payload.empty())
            return ErrorMessage(ErrorCode::Invalid, request.Id);
    }
    else
    {
        action = request.Op == "TICKETTAKE" ? AddonTicketAction::Take : request.Op == "TICKETGOTO" ? AddonTicketAction::Goto : AddonTicketAction::Close;
        Optional<uint32> id = HasExactly(request.Payload, { "id" }) ? ReadNumber(*FindField(request.Payload, "id"), std::numeric_limits<uint32>::max())
            : Optional<uint32>();
        if (!id)
            return ErrorMessage(ErrorCode::Invalid, request.Id);
        ticketId = *id;
    }

    if (!_session.AuditAvailable())
    {
        TC_LOG_WARN("server.admin", "FCADM: account {} cannot run {}: no Admin API event stream is listening to answer it",
            _session.Operator().GameAccountId, request.Op);
        return ErrorMessage(ErrorCode::Unavailable, request.Id);
    }

    if (std::ranges::any_of(_inFlight, [&](InFlight const& running) { return running.TicketDeadline && running.Request.Id == request.Id; }))
        return ErrorMessage(ErrorCode::Invalid, request.Id);

    if (!TakeSearchToken(now))
        return ErrorMessage(ErrorCode::RateLimited, request.Id);

    Actor const actor = _session.Operator();
    _session.Publish(Trinity::Admin::AddonTicketRequestedEvent{ .BattlenetAccountId = actor.BattlenetAccountId,
        .GameAccountId = actor.GameAccountId, .ViewerGuid = actor.CharacterGuid, .Action = action, .TicketId = ticketId, .MessageId = request.Id });
    _inFlight.push_back({ .Request = request, .Operator = actor, .TicketDeadline = now + TicketAnswerTimeout });
    return {};
}

void Channel::PublishInspected(Trinity::Admin::InspectKind kind, uint32 entry)
{
    Actor const actor = _session.Operator();
    _session.Publish(Trinity::Admin::AddonEntityInspectedEvent{ .BattlenetAccountId = actor.BattlenetAccountId,
        .GameAccountId = actor.GameAccountId, .ViewerGuid = actor.CharacterGuid, .Kind = kind, .Entry = entry });
}

void Channel::Update(Clock::time_point now)
{
    for (std::size_t i = 0; i < _inFlight.size();)
    {
        InFlight& running = _inFlight[i];
        bool ready = running.TicketDeadline ? now >= *running.TicketDeadline
            : running.Loaded ? running.Loaded->Done
            : running.TargetSecurity ? running.TargetSecurity->Done
            : running.Unstuck ? running.Unstuck->Done
            : !running.Response.valid() || running.Response.wait_for(std::chrono::seconds::zero()) == std::future_status::ready;
        if (!ready)
        {
            ++i;
            continue;
        }

        InFlight finished = std::move(running);
        _inFlight.erase(_inFlight.begin() + i);

        Message answer;
        if (finished.TicketDeadline)
            answer = ErrorMessage(ErrorCode::Unavailable, finished.Request.Id);
        else if (finished.TargetSecurity)
        {
            Optional<Message> loaded = UnstuckLoaded(finished.Request, finished.Toolbar, finished.TargetSecurity->Level);
            if (!loaded)
                continue;
            answer = std::move(*loaded);
        }
        else if (finished.Unstuck)
            answer = ToolbarAnswer(finished.Request, finished.Toolbar, finished.Unstuck->Result);
        else if (finished.Loaded)
        {
            if (finished.Loaded->Info)
            {
                Actor const actor = _session.Operator();
                _session.Publish(Trinity::Admin::AddonCharacterViewedEvent{ .BattlenetAccountId = actor.BattlenetAccountId,
                    .GameAccountId = actor.GameAccountId, .ViewerGuid = actor.CharacterGuid, .CharacterGuid = finished.Character.Guid });
                answer = CharInfoMessage(finished.Request.Id, *finished.Loaded->Info, _session.HasPermission(rbac::RBAC_PERM_ADMIN_CHAR_VIEW_SENSITIVE),
                    _session.Now());
            }
            else
                answer = ErrorMessage(ErrorCode::NotFound, finished.Request.Id);
        }
        else
        {
            AdminResponse response = finished.Response.valid() ? finished.Response.get()
                : AdminResponse{ .Result = Rejection{ .Code = Trinity::Admin::RejectionCode::Unavailable } };
            if (finished.Conclude)
            {
                Concluded concluded = finished.Conclude(response);
                if (concluded.Event && _session.AuditAvailable())
                    _session.Publish(std::move(*concluded.Event));
                answer = std::move(concluded.Answer);
            }
            else
                answer = Finish(finished.Request, finished.Target, finished.Character, finished.Operator, response);
        }

        Reply(finished.Request, std::move(answer), now);
    }
}

Message Channel::Finish(Message const& request, TargetRequest const& target, CharacterRef const& character, Actor const& actor,
    AdminResponse const& response)
{
    Settled settled = Settle(request, target, character, actor, response, _session.HasPermission(rbac::RBAC_PERM_ADMIN_CHAR_VIEW_SENSITIVE));
    if (_session.AuditAvailable())
        _session.Publish(std::move(settled.Event));
    return std::move(settled.Answer);
}

Channel::~Channel()
{
    for (InFlight& running : _inFlight)
    {
        if (running.Loaded || !running.Response.valid())
            continue;

        if (running.Conclude)
        {
            if (!running.Audited)
                continue;

            _session.Detach({ .Response = std::move(running.Response), .Audit = [conclude = running.Conclude](AdminResponse const& response)
            {
                return conclude(response).Event.value_or(AddonActionEvent{});
            } });
            continue;
        }

        _session.Detach({ .Response = std::move(running.Response), .Audit = [request = running.Request, target = running.Target,
            character = running.Character, actor = running.Operator](AdminResponse const& response)
        {
            return Settle(request, target, character, actor, response, false).Event;
        } });
    }
}

void Channel::AuditRefusal(Message const& request, TargetOp op, ErrorCode code)
{
    std::string name(FindField(request.Payload, "name").value_or(""));
    Optional<CharacterRef> character = name.empty() ? Optional<CharacterRef>() : _session.FindCharacter(name);
    Audit(request, op, name, character ? character->Guid : 0, "{}", GivenReason(request.Payload),
        ErrorCodeName(code));
}

void Channel::Audit(Message const& request, TargetOp op, std::string_view targetName, uint64 targetGuid, std::string parameters,
    std::string_view reason, std::string_view result)
{
    if (!_session.AuditAvailable())
        return;

    _session.Publish(ActionEvent(request, _session.Operator(), op, targetName, targetGuid, std::move(parameters), reason, result));
}

void Channel::SendError(ErrorCode code, uint16 id)
{
    if (Optional<std::vector<std::string>> frames = Encode(ErrorMessage(code, id)))
        Send(*frames);
}

void Channel::Send(std::vector<std::string> const& frames)
{
    for (std::string const& frame : frames)
        _session.Send(frame);
}

bool WorldSessionChannel::HasPermission(uint32 permission)
{
    return _worldSession.HasPermission(permission);
}

std::set<uint32> WorldSessionChannel::Permissions()
{
    if (rbac::RBACData const* rbac = _worldSession.GetRBACData())
        return rbac->GetPermissions();
    return {};
}

void WorldSessionChannel::Send(std::string const& frame)
{
    Player* player = _worldSession.GetPlayer();
    if (!player)
        return;

    WorldPackets::Chat::Chat packet;
    packet.Initialize(CHAT_MSG_WHISPER, LANG_ADDON, player, player, frame, 0, "", DEFAULT_LOCALE, Prefix);
    _worldSession.SendPacket(packet.Write());
}
}

namespace Trinity::Admin::Addon
{
namespace
{
constexpr uint32 GmInvisibleAura = 37800;

struct PendingShutdown
{
    bool Restart = false;
    std::string Reason;
};

PendingShutdown& LastShutdown()
{
    static PendingShutdown shutdown;
    return shutdown;
}

std::string ToolbarFields(ToolbarRequest const& request)
{
    switch (request.Op)
    {
        case ToolbarOp::Gm:
        case ToolbarOp::Invis:
        case ToolbarOp::Fly:
            return request.On ? "on=1" : "on=0";
        case ToolbarOp::Speed:
            return "rate=" + request.RateText;
        default:
            return request.Name.empty() ? std::string() : "name=" + request.Name;
    }
}

bool IsReady(Player const* player)
{
    return player && player->IsInWorld() && !player->IsBeingTeleported();
}

ToolbarResult Done(std::string name = {})
{
    return { .Outcome = ToolbarOutcome::Done, .Name = std::move(name) };
}

ToolbarResult Outcome(ToolbarOutcome outcome)
{
    return { .Outcome = outcome };
}

void StopFlightOrRemember(Player* player)
{
    if (player->IsInFlight())
        player->FinishTaxiFlight();
    else
        player->SaveRecallPosition();
}

void JoinBattleground(Player* moved, Player const* anchor)
{
    if (moved->GetBattlegroundId() && moved->GetBattlegroundId() != anchor->GetBattlegroundId())
        moved->LeaveBattleground(false, true);

    if (anchor->GetMap()->IsBattlegroundOrArena())
    {
        moved->SetBattlegroundId(anchor->GetBattlegroundId(), anchor->GetBattlegroundTypeId(), BATTLEGROUND_QUEUE_NONE);
        if (!moved->GetMap()->IsBattlegroundOrArena())
            moved->SetBattlegroundEntryPoint();
    }
}

bool MoveBeside(Player* moved, Player* anchor, TeleportToOptions options)
{
    float x, y, z;
    anchor->GetClosePoint(x, y, z, moved->GetCombatReach(), 1.0f);
    if (std::fabs(z - anchor->GetPositionZ()) > 2.0f)
        z = anchor->GetPositionZ();

    if (!moved->TeleportTo(anchor->GetMapId(), x, y, z, moved->GetAbsoluteAngle(anchor), options, anchor->GetInstanceId()))
        return false;

    PhasingHandler::InheritPhaseShift(moved, anchor);
    moved->UpdateObjectVisibility();
    return true;
}

ToolbarResult Appear(Player* self, Player* target)
{
    Map* map = target->GetMap();
    if (map->IsBattlegroundOrArena() && !self->IsGameMaster())
        return Outcome(ToolbarOutcome::Failed);

    if (map->IsDungeon())
    {
        if (self->GetGroup() ? self->GetGroup() != target->GetGroup() : !self->IsGameMaster())
            return Outcome(ToolbarOutcome::Failed);

        if (map->IsRaid())
        {
            self->SetRaidDifficultyID(target->GetRaidDifficultyID());
            self->SetLegacyRaidDifficultyID(target->GetLegacyRaidDifficultyID());
        }
        else
            self->SetDungeonDifficultyID(target->GetDungeonDifficultyID());
    }

    JoinBattleground(self, target);
    StopFlightOrRemember(self);
    if (!MoveBeside(self, target, TELE_TO_GM_MODE))
        return Outcome(ToolbarOutcome::Failed);

    return Done(target->GetName());
}

ToolbarResult Summon(Player* self, Player* target)
{
    Map* map = self->GetMap();
    if (map->IsBattlegroundOrArena() && !self->IsGameMaster())
        return Outcome(ToolbarOutcome::Failed);

    if (map->IsDungeon())
    {
        Map const* targetMap = target->GetMap();
        Player* leader = nullptr;
        if (Group* group = target->GetGroup())
            leader = ObjectAccessor::GetPlayer(map, group->GetLeaderGUID());

        bool sameMap = targetMap->GetId() == map->GetId();
        bool targetInside = sameMap && targetMap->GetInstanceId() == map->GetInstanceId();
        bool leaderInside = leader && leader->GetMapId() == map->GetId() && leader->GetInstanceId() == map->GetInstanceId();
        if ((!leaderInside && !targetInside) || (sameMap && !targetInside))
            return Outcome(ToolbarOutcome::Failed);
    }

    JoinBattleground(target, self);
    StopFlightOrRemember(target);
    if (!MoveBeside(target, self, TELE_TO_NONE))
        return Outcome(ToolbarOutcome::Failed);

    return Done(target->GetName());
}

ToolbarResult Unstuck(Player* target, std::string const& name)
{
    if (!IsReady(target) || target->IsInCombat() || target->IsInFlight())
        return Outcome(ToolbarOutcome::Failed);

    if (!target->TeleportTo(target->m_homebind))
        return Outcome(ToolbarOutcome::Failed);

    return Done(name);
}

ToolbarResult Unstuck(ObjectGuid guid, std::string const& name, PreparedQueryResult const& homebind)
{
    CharacterCacheEntry const* character = sCharacterCache->GetCharacterCacheByGuid(guid);
    if (!character || character->IsDeleted)
        return Outcome(ToolbarOutcome::NotFound);

    if (!homebind)
        return Outcome(ToolbarOutcome::Failed);

    ::Field* fields = homebind->Fetch();
    CharacterDatabaseTransaction direct;
    Player::SavePositionInDB(WorldLocation(fields[0].GetUInt16(), fields[2].GetFloat(), fields[3].GetFloat(), fields[4].GetFloat(),
        fields[5].GetFloat()), fields[1].GetUInt16(), guid, direct);
    return Done(name);
}

CharacterCacheEntry const* ToolbarTarget(Player const* self, ToolbarRequest const& request)
{
    std::string name = request.Op == ToolbarOp::Unstuck && request.Name.empty() ? self->GetName() : request.Name;
    if (!normalizePlayerName(name))
        return nullptr;

    ObjectGuid guid = sCharacterCache->GetCharacterGuidByName(name);
    CharacterCacheEntry const* character = guid.IsEmpty() ? nullptr : sCharacterCache->GetCharacterCacheByGuid(guid);
    if (!character || character->IsDeleted)
        return nullptr;

    return character;
}
}

void BroadcastRestart(RestartNotice const& notice)
{
    LastShutdown() = notice.Cancel ? PendingShutdown{} : PendingShutdown{ .Restart = notice.Restart, .Reason = notice.Reason };

    Message message = RestartMessage(notice);
    for (auto const& [accountId, session] : sWorld->GetAllSessions())
        if (WorldSessionChannel* channel = session->GetAdminAddonChannel())
            channel->Push(message);
}

ToolbarResult WorldSessionChannel::RunToolbar(ToolbarRequest const& request)
{
    Player* self = _worldSession.GetPlayer();
    if (!IsReady(self))
        return Outcome(ToolbarOutcome::Failed);

    ToolbarResult result = RunToolbarOn(self, request);
    LogToolbar(request, result);
    return result;
}

void WorldSessionChannel::LogToolbar(ToolbarRequest const& request, ToolbarResult const& result)
{
    Player const* self = _worldSession.GetPlayer();
    std::string selfName = self ? self->GetName() : std::string();
    uint64 selfGuid = self ? self->GetGUID().GetCounter() : 0;
    if (result.Outcome == ToolbarOutcome::Done)
        TC_LOG_INFO("server.admin", "FCADM: account {} character {} ({}) ran {} {}", _worldSession.GetAccountId(), selfName, selfGuid,
            ToolbarOpName(request.Op), ToolbarFields(request));
    else
        TC_LOG_DEBUG("server.admin.addon", "FCADM: account {} character {} could not run {} {}", _worldSession.GetAccountId(), selfName,
            ToolbarOpName(request.Op), ToolbarFields(request));
}

void WorldSessionChannel::RunUnstuck(ToolbarRequest const& request, std::function<void(ToolbarResult)> done)
{
    Player const* self = _worldSession.GetPlayer();
    CharacterCacheEntry const* character = IsReady(self) ? ToolbarTarget(self, request) : nullptr;
    if (!character || ObjectAccessor::FindConnectedPlayer(character->Guid))
    {
        done(RunToolbar(request));
        return;
    }

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_ADMIN_ADDON_HOMEBIND);
    stmt->setUInt64(0, character->Guid.GetCounter());
    _queries.AddCallback(CharacterDatabase.AsyncQuery(stmt).WithPreparedCallback(
        [this, request, guid = character->Guid, name = character->Name, done = std::move(done)](PreparedQueryResult homebind)
    {
        if (ObjectAccessor::FindConnectedPlayer(guid))
        {
            done(RunToolbar(request));
            return;
        }

        ToolbarResult result = Unstuck(guid, name, homebind);
        LogToolbar(request, result);
        done(std::move(result));
    }));
}

ToolbarResult WorldSessionChannel::RunToolbarOn(Player* self, ToolbarRequest const& request)
{
    switch (request.Op)
    {
        case ToolbarOp::Gm:
            self->SetGameMaster(request.On);
            self->UpdateTriggerVisibility();
            _worldSession.SendNotification(request.On ? LANG_GM_ON : LANG_GM_OFF);
            return Done();
        case ToolbarOp::Invis:
            if (request.On)
                self->AddAura(GmInvisibleAura, self);
            else if (self->HasAura(GmInvisibleAura))
                self->RemoveAurasDueToSpell(GmInvisibleAura);
            self->SetGMVisible(!request.On);
            self->UpdateObjectVisibility();
            _worldSession.SendNotification(request.On ? LANG_INVISIBLE_INVISIBLE : LANG_INVISIBLE_VISIBLE);
            return Done();
        case ToolbarOp::Fly:
            self->SetCanFly(request.On);
            self->SetCanTransitionBetweenSwimAndFly(request.On);
            return Done();
        case ToolbarOp::Speed:
            if (self->IsInFlight())
                return Outcome(ToolbarOutcome::Failed);
            for (UnitMoveType type : { MOVE_WALK, MOVE_RUN, MOVE_SWIM, MOVE_FLIGHT, MOVE_RUN_BACK, MOVE_SWIM_BACK, MOVE_FLIGHT_BACK })
                self->SetSpeedRate(type, request.Rate);
            return Done();
        default:
            break;
    }

    CharacterCacheEntry const* character = ToolbarTarget(self, request);
    if (!character)
        return Outcome(ToolbarOutcome::NotFound);

    ObjectGuid guid = character->Guid;
    if (request.Op == ToolbarOp::Unstuck)
    {
        Player* target = ObjectAccessor::FindConnectedPlayer(guid);
        if (!target)
            return Outcome(ToolbarOutcome::NotOnline);
        if (target->GetSession()->GetSecurity() > _worldSession.GetSecurity())
            return Outcome(ToolbarOutcome::HigherSecurity);
        return Unstuck(target, character->Name);
    }

    if (guid == self->GetGUID())
        return Outcome(ToolbarOutcome::Failed);

    Player* target = ObjectAccessor::FindPlayer(guid);
    if (!target)
        return Outcome(ToolbarOutcome::NotOnline);

    if (target->GetSession()->GetSecurity() > _worldSession.GetSecurity())
        return Outcome(ToolbarOutcome::HigherSecurity);

    if (!IsReady(target))
        return Outcome(ToolbarOutcome::Failed);

    return request.Op == ToolbarOp::Appear ? Appear(self, target) : Summon(self, target);
}

Optional<RestartNotice> WorldSessionChannel::PendingRestart()
{
    if (!sWorld->IsShuttingDown())
        return {};

    PendingShutdown const& shutdown = LastShutdown();
    return RestartNotice{ .InSeconds = sWorld->GetShutDownTimeLeft(), .Restart = shutdown.Restart, .Reason = shutdown.Reason };
}

void WorldSessionChannel::Update()
{
    _queries.ProcessReadyCallbacks();
    _channel.Update(Clock::now());
}

Actor WorldSessionChannel::Operator()
{
    Player const* player = _worldSession.GetPlayer();
    return { .GameAccountId = _worldSession.GetAccountId(), .BattlenetAccountId = _worldSession.GetBattlenetAccountId(),
        .CharacterGuid = player ? player->GetGUID().GetCounter() : 0 };
}

Optional<CharacterRef> WorldSessionChannel::FindCharacter(std::string const& name)
{
    std::string normalized = name;
    if (!normalizePlayerName(normalized))
        return {};

    ObjectGuid guid = sCharacterCache->GetCharacterGuidByName(normalized);
    CharacterCacheEntry const* character = guid.IsEmpty() ? nullptr : sCharacterCache->GetCharacterCacheByGuid(guid);
    if (!character || character->IsDeleted)
        return {};

    return CharacterRef{ .Guid = guid.GetCounter(), .Name = character->Name, .AccountId = character->AccountId };
}

bool WorldSessionChannel::AuditAvailable()
{
    return sAdminService.IsRunning() && sAdminService.GetEvents().HasSubscribers();
}

std::future<AdminResponse> WorldSessionChannel::Submit(AdminRequest const& request)
{
    return sAdminService.Submit(request, uint8(_worldSession.GetSecurity()), Permissions());
}

void WorldSessionChannel::Publish(EventKind const& event)
{
    sAdminService.Publish(event);
}

int64 WorldSessionChannel::Now()
{
    return int64(GameTime::GetGameTime());
}

void WorldSessionChannel::Detach(DetachedAction action)
{
    sAdminService.Detach(std::move(action));
}

std::vector<ItemHit> WorldSessionChannel::FindItems(SearchQuery const& query)
{
    LocaleConstant const locale = _worldSession.GetSessionDbcLocale();
    auto hit = [locale](ItemTemplate const& item)
    {
        return ItemHit{ .Entry = item.GetId(), .Quality = item.GetQuality(), .Name = item.GetName(locale) };
    };

    std::vector<ItemHit> hits;
    if (query.Entry)
    {
        if (ItemTemplate const* item = sObjectMgr->GetItemTemplate(query.Entry))
            hits.push_back(hit(*item));
        return hits;
    }

    for (auto const& [entry, item] : sObjectMgr->GetItemTemplateStore())
        if (NameMatches(item.GetName(locale), query))
            KeepLowestHit(hits, hit(item));
    return hits;
}

Optional<Location> WorldSessionChannel::Whereabouts()
{
    Player* player = _worldSession.GetPlayer();
    if (!player || !player->IsInWorld() || player->IsBeingTeleported())
        return {};

    uint32 phaseId = 0;
    for (PhaseShift::PhaseRef const& phase : player->GetPhaseShift().GetPhases())
    {
        if (!phase.IsPersonal())
        {
            phaseId = phase.Id;
            break;
        }
    }

    return Location{ .MapId = player->GetMapId(), .InstanceId = player->GetInstanceId(), .X = player->GetPositionX(), .Y = player->GetPositionY(),
        .Z = player->GetPositionZ(), .Orientation = player->GetOrientation(), .PhaseId = phaseId };
}

Optional<uint32> WorldSessionChannel::CreatureSpawnMap(uint64 spawnId)
{
    CreatureData const* data = sObjectMgr->GetCreatureData(spawnId);
    if (!data)
        return {};
    return data->mapId;
}

bool WorldSessionChannel::IsAdminTemporary(ObjectGuid guid)
{
    return Trinity::Admin::IsAdminTemporaryCreature(guid);
}

std::variant<Location, ErrorCode> WorldSessionChannel::SpawnSpot(SpawnPlace const& place)
{
    constexpr float ClickSearchDistance = MAX_HEIGHT * 2.0f;

    Player* player = _worldSession.GetPlayer();
    Optional<Location> here = Whereabouts();
    if (!player || !here)
        return ErrorCode::Failed;

    switch (place.Position)
    {
        case SpawnPosition::Self:
            return *here;
        case SpawnPosition::Offset:
        {
            auto [x, y] = OffsetPoint(*here, place.Front, place.Right);
            if (!MapManager::IsValidMapCoord(here->MapId, x, y))
                return ErrorCode::NoGround;

            Optional<float> const z = OffsetGround(here->Z, place.Front, place.Right, [player, x, y](float probeZ, float searchDistance)
            {
                return player->GetMap()->GetHeight(player->GetPhaseShift(), x, y, probeZ, true, searchDistance);
            });
            if (!z)
                return ErrorCode::NoGround;

            return Location{ .MapId = here->MapId, .InstanceId = here->InstanceId, .X = x, .Y = y, .Z = *z, .Orientation = here->Orientation,
                .PhaseId = here->PhaseId };
        }
        case SpawnPosition::Map:
        {
            if (!MapManager::IsValidMapCoord(place.MapId, place.X, place.Y))
                return sMapStore.LookupEntry(place.MapId) ? ErrorCode::NoGround : ErrorCode::Invalid;

            if (place.MapId == here->MapId)
            {
                float const z = player->GetMap()->GetHeight(player->GetPhaseShift(), place.X, place.Y, MAX_HEIGHT, true, ClickSearchDistance);
                if (z <= INVALID_HEIGHT)
                    return ErrorCode::NoGround;

                return ClickedSpot(*here, place, z);
            }

            MapEntry const* map = sMapStore.LookupEntry(place.MapId);
            if (!map || !map->IsWorldMap() || map->IsGarrison() || sObjectMgr->IsTransportMap(place.MapId))
                return ErrorCode::Invalid;

            std::shared_ptr<TerrainInfo> terrain = sTerrainMgr.LoadTerrain(place.MapId);
            if (!terrain)
                return ErrorCode::NoGround;

            float const z = terrain->GetStaticHeight(PhasingHandler::GetEmptyPhaseShift(), place.MapId, place.X, place.Y, MAX_HEIGHT, true,
                ClickSearchDistance);
            if (z <= INVALID_HEIGHT)
                return ErrorCode::NoGround;

            return ClickedSpot(*here, place, z);
        }
    }

    return ErrorCode::Invalid;
}

namespace
{
std::pair<uint32, uint32> TemplateLevels(CreatureTemplate const& creature)
{
    if (CreatureDifficulty const* difficulty = creature.GetDifficulty(DIFFICULTY_NONE))
        if (Optional<ContentTuningLevels> levels = sDB2Manager.GetContentTuningData(difficulty->ContentTuningID, {}))
            return { uint32(std::max<int16>(levels->MinLevel, 0)), uint32(std::max<int16>(levels->MaxLevel, 0)) };
    return { 0, 0 };
}
}

std::vector<CreatureHit> WorldSessionChannel::FindCreatures(SearchQuery const& query)
{
    LocaleConstant const locale = _worldSession.GetSessionDbLocaleIndex();
    auto nameOf = [locale](CreatureTemplate const& creature) -> std::string const&
    {
        if (CreatureLocale const* localized = sObjectMgr->GetCreatureLocale(creature.Entry))
            if (localized->Name.size() > std::size_t(locale) && !localized->Name[locale].empty())
                return localized->Name[locale];
        return creature.Name;
    };
    auto hit = [&nameOf](CreatureTemplate const& creature)
    {
        auto [minLevel, maxLevel] = TemplateLevels(creature);
        return CreatureHit{ .Entry = creature.Entry, .MinLevel = minLevel, .MaxLevel = maxLevel, .Name = nameOf(creature) };
    };

    std::vector<CreatureHit> hits;
    if (query.Entry)
    {
        if (CreatureTemplate const* creature = sObjectMgr->GetCreatureTemplate(query.Entry))
            hits.push_back(hit(*creature));
        return hits;
    }

    for (auto const& [entry, creature] : sObjectMgr->GetCreatureTemplates())
        if (NameMatches(nameOf(creature), query))
            KeepLowestHit(hits, hit(creature));
    return hits;
}

uint32 WorldSessionChannel::Security()
{
    return uint32(_worldSession.GetSecurity());
}

void WorldSessionChannel::LoadSecurity(CharacterRef const& character, std::function<void(uint32)> done)
{
    if (WorldSession* session = sWorld->FindSession(character.AccountId))
    {
        done(uint32(session->GetSecurity()));
        return;
    }

    _queries.AddCallback(AccountMgr::GetSecurityAsync(character.AccountId, RealmId(),
        [accountId = character.AccountId, done = std::move(done)](uint32 level)
    {
        WorldSession* session = sWorld->FindSession(accountId);
        done(session ? uint32(session->GetSecurity()) : level);
    }));
}

void WorldSessionChannel::LoadCharacterInfo(CharacterRef const& character, std::function<void(Optional<CharacterInfo>)> done)
{
    std::shared_ptr<CharacterInfo> info = std::make_shared<CharacterInfo>();
    info->Guid = character.Guid;

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_ADMIN_ADDON_CHARACTER);
    stmt->setUInt64(0, character.Guid);
    _queries.AddCallback(CharacterDatabase.AsyncQuery(stmt)
        .WithChainingPreparedCallback([info, done](QueryCallback& callback, PreparedQueryResult result)
        {
            if (!result)
            {
                done({});
                return;
            }

            ::Field* fields = result->Fetch();
            info->Name = fields[0].GetString();
            info->Level = fields[1].GetUInt8();
            info->Race = fields[2].GetUInt8();
            info->Class = fields[3].GetUInt8();
            info->Money = fields[4].GetUInt64();
            info->Played = fields[5].GetUInt32();
            info->LevelPlayed = fields[6].GetUInt32();
            info->AccountId = fields[7].GetUInt32();
            info->Guild = fields[8].IsNull() ? std::string() : fields[8].GetString();
            info->BanCount = uint32(fields[9].GetUInt64());

            CharacterDatabasePreparedStatement* bans = CharacterDatabase.GetPreparedStatement(CHAR_SEL_ADMIN_ADDON_CHARACTER_BANS);
            bans->setUInt64(0, info->Guid);
            callback.SetNextQuery(CharacterDatabase.AsyncQuery(bans));
        })
        .WithChainingPreparedCallback([info](QueryCallback& callback, PreparedQueryResult result)
        {
            if (result)
            {
                do
                {
                    ::Field* fields = result->Fetch();
                    int64 start = fields[0].GetInt64();
                    int64 end = fields[1].GetInt64();
                    info->Bans.push_back({ .Account = false, .Start = start, .End = end == start ? 0 : end, .Active = fields[2].GetInt64() != 0,
                        .By = fields[3].GetString(), .Reason = fields[4].GetString() });
                } while (result->NextRow());
            }

            LoginDatabasePreparedStatement* account = LoginDatabase.GetPreparedStatement(LOGIN_SEL_ADMIN_ADDON_ACCOUNT);
            account->setUInt32(0, info->AccountId);
            callback.SetNextQuery(LoginDatabase.AsyncQuery(account));
        })
        .WithChainingPreparedCallback([info](QueryCallback& callback, PreparedQueryResult result)
        {
            if (result)
            {
                ::Field* fields = result->Fetch();
                info->AccountName = fields[0].GetString();
                info->Email = fields[1].GetString();
                info->LastIp = fields[2].GetString();
                info->LastLogin = fields[3].GetInt64();
                info->MuteTime = fields[4].GetInt64();
                info->MuteReason = fields[5].GetString();
                info->MuteBy = fields[6].GetString();
                info->BattleTag = fields[7].GetString();
                info->BanCount += uint32(fields[8].GetUInt64());
                info->MuteCount = uint32(fields[9].GetUInt64());
                info->IpBanned = !fields[10].IsNull();
                info->IpBanReason = info->IpBanned ? fields[10].GetString() : std::string();
            }

            LoginDatabasePreparedStatement* bans = LoginDatabase.GetPreparedStatement(LOGIN_SEL_ADMIN_ADDON_ACCOUNT_BANS);
            bans->setUInt32(0, info->AccountId);
            callback.SetNextQuery(LoginDatabase.AsyncQuery(bans));
        })
        .WithChainingPreparedCallback([info](QueryCallback& callback, PreparedQueryResult result)
        {
            if (result)
            {
                do
                {
                    ::Field* fields = result->Fetch();
                    int64 start = fields[0].GetUInt32();
                    int64 end = fields[1].GetUInt32();
                    info->Bans.push_back({ .Account = true, .Start = start, .End = end == start ? 0 : end, .Active = fields[2].GetInt64() != 0,
                        .By = fields[3].GetString(), .Reason = fields[4].GetString() });
                } while (result->NextRow());
            }

            std::ranges::stable_sort(info->Bans, std::ranges::greater(), &BanEntry::Start);
            if (info->Bans.size() > ListedBans)
                info->Bans.resize(ListedBans);

            LoginDatabasePreparedStatement* mutes = LoginDatabase.GetPreparedStatement(LOGIN_SEL_ADMIN_ADDON_ACCOUNT_MUTES);
            mutes->setUInt32(0, info->AccountId);
            callback.SetNextQuery(LoginDatabase.AsyncQuery(mutes));
        })
        .WithChainingPreparedCallback([info, done](QueryCallback&, PreparedQueryResult result)
        {
            if (result)
            {
                do
                {
                    ::Field* fields = result->Fetch();
                    info->Mutes.push_back({ .Start = fields[0].GetUInt32(), .Minutes = fields[1].GetUInt32(), .By = fields[2].GetString(),
                        .Reason = fields[3].GetString() });
                } while (result->NextRow());
            }

            if (Player* player = ObjectAccessor::FindConnectedPlayer(ObjectGuid::Create<HighGuid::Player>(info->Guid)))
            {
                info->Online = player->IsInWorld();
                info->Level = player->GetLevel();
                info->Money = player->GetMoney();
                info->Played = player->GetTotalPlayedTime();
                info->LevelPlayed = player->GetLevelPlayedTime();
                info->Zone = player->GetZoneId();
                if (WorldSession const* session = player->GetSession())
                    if (session->m_muteTime != 0)
                        info->MuteTime = session->m_muteTime;
            }

            done(std::move(*info));
        }));
}

namespace
{
class InspectableGameObjectCheck
{
public:
    InspectableGameObjectCheck(Player const& sender, float range) : _sender(sender), _range(range) { }

    bool operator()(GameObject const* gameObject)
    {
        if (!IsInspectable(gameObject->GetOwnerGUID().IsPlayer(), false, _sender.InSamePhase(gameObject))
            || !gameObject->CheckPrivateObjectOwnerVisibility(&_sender) || !_sender.IsWithinDist(gameObject, _range))
            return false;

        _range = _sender.GetDistance(gameObject);
        return true;
    }

private:
    Player const& _sender;
    float _range;
};

GameObject* NearestInspectableGameObject(Player const& sender)
{
    GameObject* nearest = nullptr;
    InspectableGameObjectCheck check(sender, InspectGameObjectRange);
    Trinity::GameObjectLastSearcher searcher(&sender, nearest, check);
    Cell::VisitGridObjects(&sender, searcher, InspectGameObjectRange);
    return nearest;
}
}

bool IsInspectable(bool ownedByPlayer, bool pet, bool inSenderPhase)
{
    return !ownedByPlayer && !pet && inSenderPhase;
}

std::variant<InspectedEntity, ErrorCode> WorldSessionChannel::Inspect(SpawnKind kind)
{
    Player* player = _worldSession.GetPlayer();
    if (!player || !player->IsInWorld())
        return ErrorCode::NoTarget;

    WorldObject* object = nullptr;
    if (kind == SpawnKind::Creature)
    {
        Creature* creature = ObjectAccessor::GetCreature(*player, player->GetTarget());
        if (creature && creature->IsInWorld() && IsInspectable(creature->GetOwnerGUID().IsPlayer(), creature->IsPet(), player->InSamePhase(creature)))
            object = creature;
    }
    else if (kind == SpawnKind::GameObject)
        object = NearestInspectableGameObject(*player);

    if (!object)
        return ErrorCode::NoTarget;

    InspectedEntity entity{ .Kind = kind, .GuidCounter = object->GetGUID().GetCounter(), .Live = LiveObjectOf(kind, *object, player->GetMap()) };
    if (Creature* creature = object->ToCreature())
    {
        CreatureTemplate const* info = creature->GetCreatureTemplate();
        entity.Template = CreatureTemplateFields(*info, sObjectMgr->GetScriptName(info->ScriptID));
        std::tie(entity.MinLevel, entity.MaxLevel) = TemplateLevels(*info);
        for (uint32 questId : sObjectMgr->GetCreatureQuestRelations(info->Entry))
            entity.QuestStarts.push_back(questId);
        for (uint32 questId : sObjectMgr->GetCreatureQuestInvolvedRelations(info->Entry))
            entity.QuestEnds.push_back(questId);
        if (IsLiveCreature(creature->IsInWorld(), creature->IsAlive()))
            entity.Auras = DescribeAuras(*creature);
    }
    else if (GameObject* gameObject = object->ToGameObject())
    {
        GameObjectTemplate const* info = gameObject->GetGOInfo();
        entity.Template = GameObjectTemplateFields(*info, sObjectMgr->GetGameObjectTemplateAddon(info->entry), sObjectMgr->GetScriptName(info->ScriptId));
        for (uint32 questId : sObjectMgr->GetGOQuestRelations(info->entry))
            entity.QuestStarts.push_back(questId);
        for (uint32 questId : sObjectMgr->GetGOQuestInvolvedRelations(info->entry))
            entity.QuestEnds.push_back(questId);
    }
    return entity;
}

namespace
{
int32 TemplateQuestLevel(Quest const& quest)
{
    return quest.GetClassicQuestLevel() > 0 ? quest.GetClassicQuestLevel() : -1;
}

uint32 TemplateQuestMinLevel(Quest const& quest)
{
    if (quest.GetClassicMinLevel() > 0)
        return uint32(quest.GetClassicMinLevel());
    if (Optional<ContentTuningLevels> levels = sDB2Manager.GetContentTuningData(quest.GetContentTuningId(), {}))
        return uint32(std::max<int16>(levels->MinLevel, 0));
    return 0;
}

std::string LocalizedText(std::string const& text, std::vector<std::string> const* localized, LocaleConstant locale)
{
    if (localized)
        if (std::string_view value = ObjectMgr::GetLocaleString(*localized, locale); !value.empty())
            return std::string(value);
    return text;
}

std::string QuestTitle(Quest const& quest, LocaleConstant locale)
{
    QuestTemplateLocale const* localized = sObjectMgr->GetQuestLocale(quest.GetQuestId());
    return LocalizedText(quest.GetLogTitle(), localized ? &localized->LogTitle : nullptr, locale);
}

std::string LocalizedSpellName(SpellInfo const& spell, LocaleConstant locale)
{
    if (!spell.SpellName)
        return {};
    if (char const* name = (*spell.SpellName)[locale]; name && *name)
        return name;
    return (*spell.SpellName)[DEFAULT_LOCALE];
}

QuestProgress QuestProgressOf(QuestStatus status)
{
    switch (status)
    {
        case QUEST_STATUS_INCOMPLETE:
            return QuestProgress::Incomplete;
        case QUEST_STATUS_COMPLETE:
            return QuestProgress::Complete;
        case QUEST_STATUS_FAILED:
            return QuestProgress::Failed;
        case QUEST_STATUS_REWARDED:
            return QuestProgress::Rewarded;
        default:
            return QuestProgress::None;
    }
}
}

std::vector<QuestHit> WorldSessionChannel::FindQuests(SearchQuery const& query)
{
    LocaleConstant const locale = _worldSession.GetSessionDbLocaleIndex();
    auto hit = [](Quest const& quest, std::string name)
    {
        return QuestHit{ .Entry = quest.GetQuestId(), .Level = TemplateQuestLevel(quest), .Name = std::move(name) };
    };

    std::vector<QuestHit> hits;
    if (query.Entry)
    {
        if (Quest const* quest = sObjectMgr->GetQuestTemplate(query.Entry))
            hits.push_back(hit(*quest, QuestTitle(*quest, locale)));
        return hits;
    }

    for (auto const& [id, quest] : sObjectMgr->GetQuestTemplates())
        if (std::string title = QuestTitle(*quest, locale); NameMatches(title, query))
            KeepLowestHit(hits, hit(*quest, std::move(title)));
    return hits;
}

std::vector<SpellHit> WorldSessionChannel::FindSpells(SearchQuery const& query)
{
    LocaleConstant const locale = _worldSession.GetSessionDbcLocale();
    std::vector<SpellHit> hits;
    if (query.Entry)
    {
        if (SpellInfo const* spell = sSpellMgr->GetSpellInfo(query.Entry, DIFFICULTY_NONE))
            hits.push_back({ .Entry = spell->Id, .Name = LocalizedSpellName(*spell, locale) });
        return hits;
    }

    sSpellMgr->ForEachSpellInfo([&](SpellInfo const* spell)
    {
        if (spell->Difficulty != DIFFICULTY_NONE)
            return;
        std::string name = LocalizedSpellName(*spell, locale);
        if (!name.empty() && NameMatches(name, query))
            KeepLowestHit(hits, { .Entry = spell->Id, .Name = std::move(name) });
    });
    return hits;
}

Optional<InspectedQuest> WorldSessionChannel::InspectQuest(uint32 questId)
{
    Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
    if (!quest)
        return {};

    LocaleConstant const locale = _worldSession.GetSessionDbLocaleIndex();
    InspectedQuest inspected{ .Entry = questId, .Name = QuestTitle(*quest, locale), .Level = TemplateQuestLevel(*quest),
        .MinLevel = TemplateQuestMinLevel(*quest) };

    Player* player = _worldSession.GetPlayer();
    if (player)
    {
        inspected.Status = QuestProgressOf(player->GetQuestStatus(questId));
        QuestLogProgress progress = DescribeQuestProgress(*player, *quest);
        inspected.Objectives = std::move(progress.Objectives);
        if (progress.TimerEndsAtUnix)
            inspected.TimerSeconds = std::max<int64>(progress.TimerEndsAtUnix - int64(GameTime::GetGameTime()), 0);
    }
    else
        for (QuestObjective const& objective : quest->GetObjectives())
            inspected.Objectives.push_back({ .ObjectiveId = objective.ID, .StorageIndex = objective.StorageIndex, .Type = objective.Type,
                .ObjectId = objective.ObjectID, .Amount = objective.Amount, .Description = objective.Description });

    for (QuestObjectiveProgress& objective : inspected.Objectives)
    {
        QuestObjectivesLocale const* localized = sObjectMgr->GetQuestObjectivesLocale(objective.ObjectiveId);
        objective.Description = LocalizedText(objective.Description, localized ? &localized->Description : nullptr, locale);
    }
    return inspected;
}

Optional<InspectedSpell> WorldSessionChannel::InspectSpell(uint32 spellId)
{
    SpellInfo const* spell = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
    if (!spell)
        return {};

    InspectedSpell inspected{ .Entry = spellId, .Name = LocalizedSpellName(*spell, _worldSession.GetSessionDbcLocale()), .Provenance = SpellProvenanceRecorded(),
        .Fields = DescribeSpellFields(*spell) };

    Player* player = _worldSession.GetPlayer();
    if (!player)
        return inspected;

    SpellHistory const* history = player->GetSpellHistory();
    SpellHistory::TimePoint now = time_point_cast<SpellHistory::Duration>(GameTime::GetTime<SpellHistory::Clock>());
    auto const& cooldowns = history->GetSpellCooldowns();
    if (auto cooldown = cooldowns.find(spellId); cooldown != cooldowns.end())
        inspected.Cooldown = DescribeCooldown(cooldown->second, now);
    inspected.CategoryRemainingMs = std::max<int64>(history->GetRemainingCategoryCooldown(spell).count(), 0);
    if (spell->ChargeCategoryId)
    {
        auto const& charges = history->GetConsumedCharges();
        if (auto consumed = charges.find(spell->ChargeCategoryId); consumed != charges.end())
            inspected.Charges = DescribeCharges(spell->ChargeCategoryId, consumed->second, history->GetMaxCharges(spell->ChargeCategoryId), now);
    }
    return inspected;
}

std::string WorldSessionChannel::PanelUrl()
{
    return sWorld->GetAddonPanelUrl();
}

uint32 WorldSessionChannel::RealmId()
{
    return sRealmList->GetCurrentRealmId().Realm;
}
}
