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

#include "RealmList.h"
#include "BattlenetRpcErrorCodes.h"
#include "Config.h"
#include "CryptoRandom.h"
#include "DatabaseEnv.h"
#include "DeadlineTimer.h"
#include "Log.h"
#include "MapUtils.h"
#include "ProtobufJSON.h"
#include "Resolver.h"
#include "StringConvert.h"
#include "Util.h"
#include "RealmList.pb.h"
#include "advstd.h"
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/post.hpp>
#include <zlib.h>

namespace
{
bool CompressJson(std::string const& json, std::vector<uint8>* compressed)
{
    uLong uncompressedLength = uLong(json.length() + 1);
    uLong compressedLength = compressBound(uLong(json.length()));
    compressed->resize(compressedLength + 4);
    memcpy(compressed->data(), &uncompressedLength, sizeof(uncompressedLength));

    if (compress(compressed->data() + 4, &compressedLength, reinterpret_cast<uint8 const*>(json.data()), uncompressedLength) != Z_OK)
    {
        compressed->clear();
        return false;
    }

    compressed->resize(compressedLength + 4);   // trim excess bytes
    return true;
}
}

RealmList::RealmList() : _updateInterval(0), _lastUpdateTime(0)
{
}

RealmList::~RealmList() = default;

RealmList* RealmList::Instance()
{
    static RealmList instance;
    return &instance;
}

// Load the realm list from the database
void RealmList::Initialize(Trinity::Asio::IoContext& ioContext, uint32 updateInterval)
{
    _updateInterval = updateInterval;
    _updateTimer = std::make_unique<Trinity::Asio::DeadlineTimer>(ioContext);
    _resolver = std::make_unique<Trinity::Net::Resolver>(ioContext);

    ClientBuild::LoadBuildInfo();
    // Get the content of the realmlist table in the database
    UpdateRealms();
}

void RealmList::Close()
{
    _updateInterval = 0;
    _updateTimer->cancel();
}

void RealmList::UpdateRealm(Realm& realm, Battlenet::RealmHandle const& id, uint32 build, std::string const& name,
    std::vector<boost::asio::ip::address>&& addresses,
    uint16 port, uint8 icon, RealmFlags flag, uint8 timezone, AccountTypes allowedSecurityLevel,
    RealmPopulationState population)
{
    realm.Id = id;
    realm.Build = build;
    if (realm.Name != name)
        realm.SetName(name);
    realm.Type = icon;
    realm.Flags = flag;
    realm.Timezone = timezone;
    realm.AllowedSecurityLevel = allowedSecurityLevel;
    realm.PopulationLevel = population;
    realm.Addresses = std::move(addresses);
    realm.Port = port;
}

void RealmList::UpdateRealms()
{
    TC_LOG_DEBUG("realmlist", "Updating Realm List...");

    LoginDatabasePreparedStatement *stmt = LoginDatabase.GetPreparedStatement(LOGIN_SEL_REALMLIST);
    PreparedQueryResult result = LoginDatabase.Query(stmt);

    std::map<Battlenet::RealmHandle, std::string> existingRealms;
    for (auto const& p : _realms)
        existingRealms[p.first] = p.second->Name;

    std::unordered_set<std::string> newSubRegions;
    std::unordered_set<std::string> newRetailSubRegions;
    RealmMap newRealms;

    // Circle through results and add them to the realm map
    if (result)
    {
        do
        {
            Field* fields = result->Fetch();
            uint32 realmId = fields[0].GetUInt32();
            std::string name = fields[1].GetString();
            std::vector<boost::asio::ip::address> addresses;

            for (std::size_t i = 0; i < 4; ++i)
            {
                if (Optional<std::string_view> addressStr = fields[2 + i].GetStringViewOrNull())
                {
                    for (boost::asio::ip::tcp::endpoint const& endpoint : _resolver->ResolveAll(*addressStr, ""))
                    {
                        boost::asio::ip::address address = endpoint.address();
                        if (advstd::ranges::contains(addresses, address))
                            continue;

                        addresses.push_back(std::move(address));
                    }
                }
            }

            if (addresses.empty())
            {
                TC_LOG_ERROR("realmlist", "Could not resolve any address for realm \"{}\" id {}", name, realmId);
                continue;
            }

            uint16 port = fields[6].GetUInt16();
            uint8 icon = fields[7].GetUInt8();
            if (icon == REALM_TYPE_FFA_PVP)
                icon = REALM_TYPE_PVP;
            if (icon >= MAX_CLIENT_REALM_TYPE)
                icon = REALM_TYPE_NORMAL;
            RealmFlags flag = ConvertLegacyRealmFlags(Trinity::Legacy::RealmFlags(fields[8].GetUInt8()));
            uint8 timezone = fields[9].GetUInt8();
            uint8 allowedSecurityLevel = fields[10].GetUInt8();
            RealmPopulationState pop = ConvertLegacyPopulationState(Trinity::Legacy::RealmFlags(fields[8].GetUInt8()), fields[11].GetFloat());
            uint32 build = fields[12].GetUInt32();
            uint8 region = fields[13].GetUInt8();
            uint8 battlegroup = fields[14].GetUInt8();

            Battlenet::RealmHandle id{ region, battlegroup, realmId };

            UpdateRealm(*newRealms.try_emplace(id, std::make_shared<Realm>()).first->second, id, build, name, std::move(addresses), port, icon,
                flag, timezone, (allowedSecurityLevel <= SEC_ADMINISTRATOR ? AccountTypes(allowedSecurityLevel) : SEC_ADMINISTRATOR), pop);
            newRealms[id]->ContentSetId = fields[15].GetUInt32();
            newRealms[id]->LegacyFlags = fields[8].GetUInt8();
            newRealms[id]->Population = fields[11].GetFloat();

            newSubRegions.insert(id.GetSubRegionAddress(true));
            newRetailSubRegions.insert(Battlenet::RealmHandle{ region, battlegroup, 0 }.GetAddressString());

            auto buildAddressesLogText = [&]
            {
                std::string text;
                for (boost::asio::ip::address const& address : newRealms[id]->Addresses)
                {
                    text += address.to_string();
                    text += ' ';
                }
                return text;
            };

            if (!existingRealms.erase(id))
                TC_LOG_INFO("realmlist", "Added realm \"{}\" at {}(port {}).", name, buildAddressesLogText(), port);
            else
                TC_LOG_DEBUG("realmlist", "Updating realm \"{}\" at {}(port {}).", name, buildAddressesLogText(), port);
        }
        while (result->NextRow());
    }

    for (auto itr = existingRealms.begin(); itr != existingRealms.end(); ++itr)
        TC_LOG_INFO("realmlist", "Removed realm \"{}\".", itr->second);

    {
        std::scoped_lock lock(_realmsMutex);

        _subRegions.swap(newSubRegions);
        _retailSubRegions.swap(newRetailSubRegions);
        _realms.swap(newRealms);
        _removedRealms.swap(existingRealms);
        _lastUpdateTime = time(nullptr);

        if (_currentRealmId)
            if (std::shared_ptr<Realm> realm = Trinity::Containers::MapGetValuePtr(_realms, *_currentRealmId))
                _currentRealmId = realm->Id;    // fill other fields of realm id
    }

    if (_updateInterval)
    {
        _updateTimer->expires_after(std::chrono::seconds(_updateInterval));
        _updateTimer->async_wait([this](boost::system::error_code const& error)
        {
            if (error)
                return;

            UpdateRealms();
        });
    }
}

std::shared_ptr<Realm const> RealmList::GetRealm(Battlenet::RealmHandle const& id) const
{
    std::shared_lock lock(_realmsMutex);
    return Trinity::Containers::MapGetValuePtr(_realms, id);
}

std::vector<std::shared_ptr<Realm const>> RealmList::GetRealms() const
{
    std::shared_lock lock(_realmsMutex);
    std::vector<std::shared_ptr<Realm const>> realms;
    realms.reserve(_realms.size());
    for (auto const& [id, realm] : _realms)
        realms.push_back(realm);

    return realms;
}

time_t RealmList::GetLastUpdateTime() const
{
    std::shared_lock lock(_realmsMutex);
    return _lastUpdateTime;
}

std::future<void> RealmList::UpdateRealmsNow()
{
    std::shared_ptr<std::promise<void>> updated = std::make_shared<std::promise<void>>();
    std::future<void> future = updated->get_future();
    if (!_updateTimer)
    {
        updated->set_value();
        return future;
    }

    boost::asio::post(_updateTimer->get_executor(), [this, updated]
    {
        UpdateRealms();
        updated->set_value();
    });
    return future;
}

Battlenet::RealmHandle RealmList::GetCurrentRealmId() const
{
    return _currentRealmId ? *_currentRealmId : Battlenet::RealmHandle();
}

void RealmList::SetCurrentRealmId(Battlenet::RealmHandle const& id)
{
    _currentRealmId = id;
}

std::shared_ptr<Realm const> RealmList::GetCurrentRealm() const
{
    if (_currentRealmId)
        return GetRealm(*_currentRealmId);
    return nullptr;
}

std::vector<std::string> RealmList::GetSubRegions() const
{
    std::shared_lock lock(_realmsMutex);
    return { _subRegions.begin(), _subRegions.end() };
}

std::vector<std::string> RealmList::GetSubRegions(uint32 clientBuild) const
{
    if (ClientBuild::IsClassicBuild(clientBuild))
        return GetSubRegions();

    std::shared_lock lock(_realmsMutex);
    return { _retailSubRegions.begin(), _retailSubRegions.end() };
}

Optional<Battlenet::RealmHandle> RealmList::GetFirstRealmId() const
{
    std::shared_lock lock(_realmsMutex);
    if (_realms.empty())
        return {};

    return _realms.begin()->first;
}

// A realm lists for and lets in clients of its own build. Realm.AlsoAcceptBuilds (default empty) adds client builds that use the same game data and
// protocol as the realm's build, e.g. a realm on 70532 that 70575 clients may also join.
std::vector<uint32> const& RealmList::GetAlsoAcceptedBuilds()
{
    static std::vector<uint32> const alsoAccepted = []()
    {
        std::vector<uint32> builds;
        std::string const configured = sConfigMgr->GetStringDefault("Realm.AlsoAcceptBuilds", "");
        for (std::string_view token : Trinity::Tokenize(configured, ',', false))
            if (Optional<uint32> build = Trinity::StringTo<uint32>(token))
                builds.push_back(*build);
        // a listed build needs its auth build_info row too (sql/custom/auth/*_auth_classic_<build>.sql): without it the login of that
        // client fails although the realm lists it. A repack that turns the auth updates off never gets the row (2026-11-14).
        for (uint32 build : builds)
            if (!ClientBuild::GetBuildInfo(build))
                TC_LOG_ERROR("realmlist", "Realm.AlsoAcceptBuilds lists {} but auth.build_info has no row for it: clients of that build cannot log in. "
                    "Let the auth updates run (Updates.EnableDatabases includes 1) so sql/custom/auth is applied, or add the row.", build);
        return builds;
    }();

    return alsoAccepted;
}

static bool RealmAcceptsBuild(Realm const& realm, uint32 clientBuild)
{
    if (realm.Build == clientBuild)
        return true;

    // the list is shared by every realm: an also-accepted build never opens a realm of the other client variant (Classic vs retail)
    ClientBuild::Info const* realmBuildInfo = ClientBuild::GetBuildInfo(realm.Build);
    ClientBuild::Info const* clientBuildInfo = ClientBuild::GetBuildInfo(clientBuild);
    if (realmBuildInfo && clientBuildInfo
        && ClientBuild::IsClassicVersion(realmBuildInfo->MajorVersion) != ClientBuild::IsClassicVersion(clientBuildInfo->MajorVersion))
        return false;

    return std::ranges::find(RealmList::GetAlsoAcceptedBuilds(), clientBuild) != RealmList::GetAlsoAcceptedBuilds().end();
}

void RealmList::FillRealmEntry(Realm const& realm, uint32 clientBuild, AccountTypes accountSecurityLevel, JSON::RealmList::RealmEntry* realmEntry) const
{
    realmEntry->set_wowrealmaddress(realm.Id.GetAddress());
    realmEntry->set_cfgtimezonesid(1);
    if (accountSecurityLevel >= realm.AllowedSecurityLevel || realm.PopulationLevel == RealmPopulationState::Offline)
        realmEntry->set_populationstate(AsUnderlyingType(realm.PopulationLevel));
    else
        realmEntry->set_populationstate(AsUnderlyingType(RealmPopulationState::Locked));

    realmEntry->set_cfgcategoriesid(realm.Timezone);

    // a client of an also-accepted build is shown its own version, so its realm list does not see a mismatch
    JSON::RealmList::ClientVersion* version = realmEntry->mutable_version();
    uint32 const shownBuild = RealmAcceptsBuild(realm, clientBuild) ? clientBuild : realm.Build;
    if (ClientBuild::Info const* buildInfo = ClientBuild::GetBuildInfo(shownBuild))
    {
        version->set_versionmajor(buildInfo->MajorVersion);
        version->set_versionminor(buildInfo->MinorVersion);
        version->set_versionrevision(buildInfo->BugfixVersion);
        version->set_versionbuild(buildInfo->Build);
    }
    else
    {
        version->set_versionmajor(6);
        version->set_versionminor(2);
        version->set_versionrevision(4);
        version->set_versionbuild(shownBuild);
    }

    RealmFlags flag = realm.Flags;
    if (!RealmAcceptsBuild(realm, clientBuild))
        flag |= RealmFlags::VersionMismatch;

    realmEntry->set_cfgrealmsid(realm.Id.Realm);
    realmEntry->set_flags(AsUnderlyingType(flag));
    realmEntry->set_name(realm.Name);
    realmEntry->set_cfgconfigsid(realm.GetConfigId());
    realmEntry->set_cfglanguagesid(1);
    // Classic (1.60+) clients only list realms whose content set matches the selected super district (Cfg_SuperDistrict.ContentSetID)
    if (ClientBuild::IsClassicBuild(clientBuild))
        realmEntry->set_cfgcontentsetid(realm.ContentSetId ? realm.ContentSetId : sConfigMgr->GetIntDefault("Realm.CfgContentSetID", 0));
    else
        realmEntry->set_cfgcontentsetid(0);
    realmEntry->set_usebleepchance(0.0f);
}

// Classic (1.60+) JamJSONRealmEntry has a superDistrictID (Cfg_SuperDistrict, the realm's ruleset) after cfgContentSetID, which
// TrinityCore's RealmList.proto does not have. The client uses it as the player's super district, e.g. Legacy Points
// (TraitCurrencySource.SuperDistrictSetID) only count on PvP/Normal/Roleplay; with no value every source gives 0.
static std::string AddClassicRealmEntryFields(std::string json)
{
    constexpr std::string_view key = R"("cfgContentSetID":)";
    for (std::size_t pos = json.find(key); pos != std::string::npos; pos = json.find(key, pos))
    {
        std::size_t start = pos + key.size();
        std::size_t end = json.find_first_not_of("0123456789", start);
        if (end == std::string::npos)
            break;

        // the ruleset follows from the realm's season (realmlist.contentSetId)
        uint32 superDistrictId = GetClassicSuperDistrictForContentSet(Trinity::StringTo<uint32>(std::string_view(json).substr(start, end - start)).value_or(0));
        if (!superDistrictId)
            superDistrictId = sConfigMgr->GetIntDefault("Realm.SuperDistrictID", 2);

        std::string const superDistrict = Trinity::StringFormat(R"(,"superDistrictID":{})", superDistrictId);
        json.insert(end, superDistrict);
        pos = end + superDistrict.size();
    }
    return json;
}

Optional<Battlenet::RealmHandle> RealmList::GetRealmIdForContentSet(uint32 contentSetId) const
{
    std::shared_lock lock(_realmsMutex);
    for (auto const& [id, realm] : _realms)
        if (realm->ContentSetId == contentSetId && realm->PopulationLevel != RealmPopulationState::Offline)
            return id;

    return {};
}

uint32 RealmList::GetCurrentRealmSuperDistrict() const
{
    uint32 contentSetId = 0;
    if (std::shared_ptr<Realm const> realm = GetCurrentRealm())
        contentSetId = realm->ContentSetId;
    if (!contentSetId)
        contentSetId = sConfigMgr->GetIntDefault("Realm.CfgContentSetID", 137);

    if (uint32 superDistrictId = GetClassicSuperDistrictForContentSet(contentSetId))
        return superDistrictId;

    return sConfigMgr->GetIntDefault("Realm.SuperDistrictID", 2);
}

std::string RealmList::GetClassicSuperDistrictListEntries() const
{
    std::string entries, allEntries;
    for (uint32 superDistrictId = 1; superDistrictId <= 5; ++superDistrictId)
    {
        std::string entry = Trinity::StringFormat(R"({{"superDistrictID":{},"disallowLogin":false,"holdDownUntilTime":0}})", superDistrictId);
        allEntries += (allEntries.empty() ? "" : ",") + entry;

        // only offer rulesets with a realm, like the real Classic realm list
        if (uint32 contentSetId = GetClassicContentSetForSuperDistrict(superDistrictId))
            if (GetRealmIdForContentSet(contentSetId))
                entries += (entries.empty() ? "" : ",") + entry;
    }
    return entries.empty() ? allEntries : entries;
}

uint32 RealmList::GetCurrentRealmContentSet() const
{
    if (std::shared_ptr<Realm const> realm = GetCurrentRealm())
        if (realm->ContentSetId)
            return realm->ContentSetId;

    return sConfigMgr->GetIntDefault("Realm.CfgContentSetID", 137);
}

std::string RealmList::GetRealmEntryJSON(Battlenet::RealmHandle const& id, uint32 build, AccountTypes accountSecurityLevel) const
{
    if (std::shared_ptr<Realm const> realm = GetRealm(id))
    {
        if (realm->PopulationLevel != RealmPopulationState::Offline && RealmAcceptsBuild(*realm, build) && accountSecurityLevel >= realm->AllowedSecurityLevel)
        {
            JSON::RealmList::RealmEntry realmEntry;
            FillRealmEntry(*realm, build, accountSecurityLevel, &realmEntry);
            if (!ClientBuild::IsClassicBuild(build))
                return JSON::Serialize(realmEntry);

            return AddClassicRealmEntryFields(JSON::Serialize(realmEntry));
        }
    }

    return { };
}

std::vector<uint8> RealmList::GetRealmList(uint32 build, AccountTypes accountSecurityLevel, std::string const& subRegion) const
{
    bool const classicClient = ClientBuild::IsClassicBuild(build);
    JSON::RealmList::RealmListUpdates realmList;
    {
        std::shared_lock lock(_realmsMutex);
        for (auto const& [_, realm] : _realms)
        {
            if (realm->Id.GetSubRegionAddress(classicClient) != subRegion)
                continue;

            JSON::RealmList::RealmListUpdatePart* state = realmList.add_updates();
            FillRealmEntry(*realm, build, accountSecurityLevel, state->mutable_update());
            state->set_deleting(false);
        }

        for (auto const& [id, _] : _removedRealms)
        {
            if (id.GetSubRegionAddress(classicClient) != subRegion)
                continue;

            JSON::RealmList::RealmListUpdatePart* state = realmList.add_updates();
            state->set_wowrealmaddress(id.GetAddress());
            state->set_deleting(true);
        }
    }

    std::string json = "JSONRealmListUpdates:" + (classicClient ? AddClassicRealmEntryFields(JSON::Serialize(realmList)) : JSON::Serialize(realmList));
    TC_LOG_DEBUG("session.rpc", "RealmList::GetRealmList build {} subRegion '{}': {}", build, subRegion, json);
    std::vector<uint8> compressed;
    CompressJson(json, &compressed);
    return compressed;
}

RealmJoinResult RealmList::JoinRealm(uint32 realmAddress, uint32 build, ClientBuild::VariantId const& buildVariant, boost::asio::ip::address const& clientAddress,
    std::array<uint8, 32> const& clientSecret, LocaleConstant locale, std::string const& os, Minutes timezoneOffset, std::string const& accountName,
    AccountTypes accountSecurityLevel) const
{
    if (std::shared_ptr<Realm const> realm = GetRealm(realmAddress))
    {
        // retail clients: upstream answers a wrong build like a closed realm
        if (!ClientBuild::IsClassicBuild(build) && !RealmAcceptsBuild(*realm, build))
            return { .Result = ERROR_USER_SERVER_NOT_PERMITTED_ON_REALM };

        if (realm->PopulationLevel == RealmPopulationState::Offline || accountSecurityLevel < realm->AllowedSecurityLevel)
            return { .Result = ERROR_USER_SERVER_NOT_PERMITTED_ON_REALM };

        // a wrong client build gets its own answer (version mismatch), so a client can tell it apart from a closed realm
        if (!RealmAcceptsBuild(*realm, build))
        {
            std::string accepted = std::to_string(realm->Build);
            for (uint32 alsoAccepted : GetAlsoAcceptedBuilds())
                accepted += ", " + std::to_string(alsoAccepted);

            TC_LOG_INFO("realmlist", "Account {} tried to join realm {} with client build {}; the realm accepts builds {}.",
                accountName, realm->Name, build, accepted);
            return { .Result = ERROR_USER_SERVER_VERSION_MISMATCH };
        }

        boost::asio::ip::address addressForClient = realm->GetAddressForClient(clientAddress);

        JSON::RealmList::RealmListServerIPAddresses serverAddresses;
        JSON::RealmList::RealmIPAddressFamily* addressFamily = serverAddresses.add_families();
        addressFamily->set_family(addressForClient.is_v6() ? 2 : 1);

        JSON::RealmList::IPAddress* address = addressFamily->add_addresses();
        address->set_ip(addressForClient.to_string());
        address->set_port(realm->Port);

        std::string json = "JSONRealmListServerIPAddresses:" + JSON::Serialize(serverAddresses);
        std::vector<uint8> serverAddressesCompressed;

        if (!CompressJson(json, &serverAddressesCompressed))
            return { .Result = ERROR_UTIL_SERVER_FAILED_TO_SERIALIZE_RESPONSE };

        std::vector<uint8> serverSecret(32);
        Trinity::Crypto::GetRandomBytes(serverSecret);

        std::array<uint8, 64> keyData;
        auto keyDestItr = keyData.begin();
        keyDestItr = std::ranges::copy(clientSecret, keyDestItr).out;
        keyDestItr = std::ranges::copy(serverSecret, keyDestItr).out;

        LoginDatabasePreparedStatement* stmt = LoginDatabase.GetPreparedStatement(LOGIN_UPD_BNET_GAME_ACCOUNT_LOGIN_INFO);
        stmt->setBinary(0, keyData);
        stmt->setString(1, clientAddress.to_string());
        stmt->setUInt32(2, build);
        stmt->setUInt8(3, locale);
        stmt->setString(4, os);
        stmt->setInt16(5, timezoneOffset.count());
        stmt->setString(6, accountName);
        LoginDatabase.DirectExecute(stmt);

        JSON::RealmList::RealmJoinTicket joinTicket;
        joinTicket.set_gameaccount(accountName);
        joinTicket.set_platform(buildVariant.Platform);
        joinTicket.set_clientarch(buildVariant.Arch);
        joinTicket.set_type(buildVariant.Type);

        std::string joinTicketJson = JSON::Serialize(joinTicket);

        return {
            .Result = ERROR_OK,
            .JoinTicket = { joinTicketJson.begin(), joinTicketJson.end() },
            .ServerAddresses = std::move(serverAddressesCompressed),
            .JoinSecret = std::move(serverSecret)
        };
    }

    return { .Result = ERROR_UTIL_SERVER_UNKNOWN_REALM };
}
