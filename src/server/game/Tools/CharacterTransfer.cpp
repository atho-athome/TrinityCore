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

#include "CharacterTransfer.h"
#include "CharacterCache.h"
#include "Config.h"
#include "DatabaseEnv.h"
#include "GameTime.h"
#include "Guild.h"
#include "GuildMgr.h"
#include "Log.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "PlayerDump.h"
#include "RealmList.h"
#include "StringFormat.h"
#include "World.h"
#include "WorldSession.h"
#include <string_view>
#include <unordered_set>

namespace CharacterTransfer
{
namespace
{
    constexpr uint32 PollIntervalMs = 10 * IN_MILLISECONDS;
    constexpr std::size_t IndexRowsPerInsert = 500;

    bool Enabled = false;
    uint32 IndexIntervalMs = 0;
    uint32 PollTimer = 0;
    uint32 IndexTimer = 0;

    // pending transfers whose game account had no session at the last poll: exported at the next one, so that the save of a
    // character that has just logged out is in the database first
    std::unordered_set<uint32> IdleSeen;

    uint32 Realm()
    {
        return sRealmList->GetCurrentRealmId().Realm;
    }

    uint32 Now()
    {
        return uint32(GameTime::GetGameTime());
    }

    std::string Escaped(std::string text)
    {
        LoginDatabase.EscapeString(text);
        return text;
    }

    void SetStatus(uint32 id, std::string_view status, std::string_view error = {})
    {
        LoginDatabase.DirectPExecute("UPDATE battlenet_character_transfers SET status = '{}', error = '{}', updated = {} WHERE id = {}",
            status, error, Now(), id);
    }

    void IndexCharacter(ObjectGuid::LowType guid, uint32 account, std::string const& name, uint8 race, uint8 playerClass, uint8 level)
    {
        LoginDatabase.DirectPExecute("REPLACE INTO battlenet_character_index (realm_id, guid, account_id, name, race, class, level) "
            "VALUES ({}, {}, {}, '{}', {}, {}, {})", Realm(), guid, account, Escaped(name), race, playerClass, level);
    }

    void UnindexCharacter(ObjectGuid::LowType guid)
    {
        LoginDatabase.DirectPExecute("DELETE FROM battlenet_character_index WHERE realm_id = {} AND guid = {}", Realm(), guid);
    }

    void SyncIndex()
    {
        LoginDatabaseTransaction trans = LoginDatabase.BeginTransaction();
        trans->PAppend("DELETE FROM battlenet_character_index WHERE realm_id = {}", Realm());

        std::size_t count = 0;
        if (QueryResult result = CharacterDatabase.Query("SELECT guid, account, name, race, class, level FROM characters WHERE deleteDate IS NULL AND account <> 0"))
        {
            std::string values;
            std::size_t rows = 0;
            auto flush = [&]
            {
                if (!rows)
                    return;
                trans->Append(("INSERT INTO battlenet_character_index (realm_id, guid, account_id, name, race, class, level) VALUES " + values).c_str());
                values.clear();
                rows = 0;
            };

            do
            {
                Field* fields = result->Fetch();
                if (rows)
                    values += ',';
                values += Trinity::StringFormat("({},{},{},'{}',{},{},{})", Realm(), fields[0].GetUInt64(), fields[1].GetUInt32(),
                    Escaped(fields[2].GetString()), fields[3].GetUInt8(), fields[4].GetUInt8(), fields[5].GetUInt8());
                ++count;
                if (++rows == IndexRowsPerInsert)
                    flush();
            } while (result->NextRow());
            flush();
        }

        trans->PAppend("REPLACE INTO battlenet_character_transfer_realms (realm_id, updated) VALUES ({}, {})", Realm(), Now());
        LoginDatabase.DirectCommitTransaction(trans);
        TC_LOG_DEBUG("misc", "CharacterTransfer: indexed {} characters of realm {}", count, Realm());
    }

    struct Job
    {
        uint32 Id = 0;
        uint32 Account = 0;
        uint32 SourceRealm = 0;
        ObjectGuid::LowType SourceGuid = 0;
        uint32 TargetRealm = 0;
        std::string Name;
        std::string Status;
        std::string Error;
    };

    bool NameTaken(std::string const& name)
    {
        CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_CHECK_NAME);
        stmt->setString(0, name);
        return CharacterDatabase.Query(stmt) != nullptr;
    }

    // Links an unlinked (exported) character back to its account, under a forced rename when its name was taken meanwhile.
    void Relink(Job const& job)
    {
        QueryResult result = CharacterDatabase.PQuery("SELECT race, class, level FROM characters WHERE guid = {} AND deleteDate IS NOT NULL "
            "AND deleteInfos_Account = {}", job.SourceGuid, job.Account);
        if (!result)
            return;

        bool const rename = NameTaken(job.Name);
        // as CHAR_UPD_RESTORE_DELETE_INFO, which is only prepared for the async connection
        std::string name = job.Name;
        CharacterDatabase.EscapeString(name);
        CharacterDatabase.DirectPExecute("UPDATE characters SET name = '{}', account = {}, deleteDate = NULL, deleteInfos_Name = NULL, "
            "deleteInfos_Account = NULL WHERE deleteDate IS NOT NULL AND guid = {}", name, job.Account, job.SourceGuid);
        if (rename)
            CharacterDatabase.DirectPExecute("UPDATE characters SET at_login = at_login | {} WHERE guid = {}", uint32(AT_LOGIN_RENAME), job.SourceGuid);

        sCharacterCache->UpdateCharacterInfoDeleted(ObjectGuid::Create<HighGuid::Player>(job.SourceGuid), false, job.Name);
        sWorld->UpdateRealmCharCount(job.Account);
        IndexCharacter(job.SourceGuid, job.Account, job.Name, (*result)[0].GetUInt8(), (*result)[1].GetUInt8(), (*result)[2].GetUInt8());
    }

    // Why a character cannot leave this realm, or empty.
    std::string_view ExportBlocker(Job const& job)
    {
        QueryResult character = CharacterDatabase.PQuery("SELECT account FROM characters WHERE guid = {} AND deleteDate IS NULL", job.SourceGuid);
        if (!character || (*character)[0].GetUInt32() != job.Account)
            return "character_not_found";

        if (CharacterDatabase.PQuery("SELECT 1 FROM auctionhouse WHERE owner = {0} OR bidder = {0} LIMIT 1", job.SourceGuid))
            return "auctions";

        ObjectGuid const guid = ObjectGuid::Create<HighGuid::Player>(job.SourceGuid);
        if (ObjectGuid::LowType guildId = sCharacterCache->GetCharacterGuildIdByGuid(guid))
            if (Guild* guild = sGuildMgr->GetGuildById(guildId))
                if (guild->GetLeaderGUID() == guid)
                    return "guild_master";

        return {};
    }

    void Export(Job const& job)
    {
        if (sWorld->FindSession(job.Account))
        {
            // wait until the account has left the game
            IdleSeen.erase(job.Id);
            return;
        }
        if (IdleSeen.insert(job.Id).second)
            return;
        IdleSeen.erase(job.Id);

        // claim it; the launcher can only cancel while it is pending
        LoginDatabase.DirectPExecute("UPDATE battlenet_character_transfers SET status = 'exporting', updated = {} WHERE id = {} AND status = 'pending'",
            Now(), job.Id);
        QueryResult claimed = LoginDatabase.PQuery("SELECT status FROM battlenet_character_transfers WHERE id = {}", job.Id);
        if (!claimed || (*claimed)[0].GetStringView() != "exporting")
            return;

        if (std::string_view blocker = ExportBlocker(job); !blocker.empty())
        {
            SetStatus(job.Id, "failed", blocker);
            return;
        }

        std::string dump;
        if (PlayerDumpWriter().WriteDumpToString(dump, job.SourceGuid) != DUMP_SUCCESS)
        {
            SetStatus(job.Id, "failed", "export_failed");
            return;
        }

        // unlink: the character disappears from the account here but can be linked back until the target has it
        // as CHAR_UPD_DELETE_INFO, which is only prepared for the async connection; it has to be done before the job says exported
        CharacterDatabase.DirectPExecute("UPDATE characters SET deleteInfos_Name = name, deleteInfos_Account = account, deleteDate = UNIX_TIMESTAMP(), "
            "name = NULL, account = 0 WHERE guid = {}", job.SourceGuid);
        sCharacterCache->UpdateCharacterInfoDeleted(ObjectGuid::Create<HighGuid::Player>(job.SourceGuid), true, "");
        sWorld->UpdateRealmCharCount(job.Account);
        UnindexCharacter(job.SourceGuid);

        LoginDatabase.DirectPExecute("UPDATE battlenet_character_transfers SET status = 'exported', dump = '{}', updated = {} WHERE id = {}",
            Escaped(std::move(dump)), Now(), job.Id);
        TC_LOG_INFO("misc", "CharacterTransfer: exported character {} ({}) of account {} for realm {} (transfer {})", job.Name, job.SourceGuid,
            job.Account, job.TargetRealm, job.Id);
    }

    void Import(Job const& job)
    {
        QueryResult result = LoginDatabase.PQuery("SELECT dump FROM battlenet_character_transfers WHERE id = {} AND status = 'exported'", job.Id);
        if (!result || (*result)[0].IsNull())
        {
            SetStatus(job.Id, "import_failed", "import_failed");
            return;
        }

        bool const renamed = NameTaken(job.Name);
        ObjectGuid::LowType const guid = sObjectMgr->GetGenerator<HighGuid::Player>().GetNextAfterMaxUsed();
        switch (PlayerDumpReader().LoadDumpFromString((*result)[0].GetString(), job.Account, job.Name, guid))
        {
            case DUMP_SUCCESS:
                break;
            case DUMP_TOO_MANY_CHARS:
                SetStatus(job.Id, "import_failed", "too_many_characters");
                return;
            default:
                SetStatus(job.Id, "import_failed", "import_failed");
                return;
        }

        LoginDatabase.DirectPExecute("UPDATE battlenet_character_transfers SET status = 'imported', target_guid = {}, error = '{}', updated = {} WHERE id = {}",
            guid, renamed ? "renamed" : "", Now(), job.Id);
        if (CharacterCacheEntry const* entry = sCharacterCache->GetCharacterCacheByGuid(ObjectGuid::Create<HighGuid::Player>(guid)))
            IndexCharacter(guid, job.Account, entry->Name, entry->Race, entry->Class, entry->Level);
        TC_LOG_INFO("misc", "CharacterTransfer: imported character {} of account {} from realm {} as {} (transfer {})", job.Name, job.Account,
            job.SourceRealm, guid, job.Id);
    }

    void Poll()
    {
        QueryResult result = LoginDatabase.PQuery("SELECT id, account_id, source_realm_id, source_guid, target_realm_id, name, status, error "
            "FROM battlenet_character_transfers WHERE (source_realm_id = {0} AND status IN ('pending','exporting','imported','import_failed')) "
            "OR (target_realm_id = {0} AND status = 'exported') ORDER BY id", Realm());
        if (!result)
        {
            IdleSeen.clear();
            return;
        }

        std::unordered_set<uint32> pending;
        do
        {
            Field* fields = result->Fetch();
            Job job{ fields[0].GetUInt32(), fields[1].GetUInt32(), fields[2].GetUInt32(), fields[3].GetUInt64(), fields[4].GetUInt32(),
                fields[5].GetString(), fields[6].GetString(), fields[7].GetString() };

            if (job.Status == "pending")
            {
                pending.insert(job.Id);
                Export(job);
            }
            else if (job.Status == "exporting")
            {
                // left behind by a crash during the export: link the character back if it got that far and try again
                Relink(job);
                SetStatus(job.Id, "pending");
            }
            else if (job.Status == "exported")
                Import(job);
            else if (job.Status == "imported")
            {
                Player::DeleteFromDB(ObjectGuid::Create<HighGuid::Player>(job.SourceGuid), 0, false, true);
                SetStatus(job.Id, "done", job.Error);
                TC_LOG_INFO("misc", "CharacterTransfer: transfer {} of {} to realm {} done", job.Id, job.Name, job.TargetRealm);
            }
            else if (job.Status == "import_failed")
            {
                Relink(job);
                SetStatus(job.Id, "failed", job.Error);
                TC_LOG_INFO("misc", "CharacterTransfer: transfer {} of {} failed on realm {} ({}), linked back", job.Id, job.Name, job.TargetRealm, job.Error);
            }
        } while (result->NextRow());

        // forget cancelled or vanished ones
        std::erase_if(IdleSeen, [&](uint32 id) { return !pending.contains(id); });
    }
}

void OnStartup()
{
    Enabled = sConfigMgr->GetBoolDefault("CharacterTransfer.Enable", true);
    IndexIntervalMs = std::max(sConfigMgr->GetIntDefault("CharacterTransfer.IndexInterval", 300), 30) * IN_MILLISECONDS;
    if (!Enabled)
    {
        // the launcher must not offer this realm as source or target
        LoginDatabase.DirectPExecute("DELETE FROM battlenet_character_transfer_realms WHERE realm_id = {}", Realm());
        LoginDatabase.DirectPExecute("DELETE FROM battlenet_character_index WHERE realm_id = {}", Realm());
        return;
    }

    SyncIndex();
    PollTimer = 0;
    IndexTimer = 0;
}

void Update(uint32 diff)
{
    if (!Enabled)
        return;

    PollTimer += diff;
    if (PollTimer >= PollIntervalMs)
    {
        PollTimer = 0;
        Poll();
    }

    IndexTimer += diff;
    if (IndexTimer >= IndexIntervalMs)
    {
        IndexTimer = 0;
        SyncIndex();
    }
}
}
