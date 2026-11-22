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

#include "BattleTag.h"
#include "DatabaseEnv.h"
#include "Log.h"
#include "Random.h"

namespace Trinity::BattleTag
{
std::string Read(uint32 accountId)
{
    if (QueryResult result = LoginDatabase.PQuery("SELECT battle_tag FROM battlenet_accounts WHERE id = {}", accountId))
        if (!(*result)[0].IsNull())
            return (*result)[0].GetString();
    return {};
}

// battle_tag has a unique key, so when another account takes the same tag at the same moment the UPDATE does nothing and the
// next try draws again.
std::string Assign(uint32 accountId, std::string const& name, bool onlyIfEmpty)
{
    if (!IsValidName(name))     // letters and digits only, so nothing to escape
        return {};

    for (uint32 attempt = 0; attempt < 5; ++attempt)
    {
        std::unordered_set<uint32> taken;
        if (QueryResult result = LoginDatabase.PQuery("SELECT battle_tag FROM battlenet_accounts WHERE battle_tag LIKE '{}#%'", name))
        {
            do
            {
                if (Optional<uint32> number = NumberOf((*result)[0].GetStringView()))
                    taken.insert(*number);
            } while (result->NextRow());
        }

        Optional<uint32> number = DrawNumber(taken, [](uint32 min, uint32 max) { return urand(min, max); });
        if (!number)
            return {};

        std::string const tag = Make(name, *number);
        LoginDatabase.DirectPExecute("UPDATE IGNORE battlenet_accounts SET battle_tag = '{}' WHERE id = {}{}", tag, accountId,
            onlyIfEmpty ? " AND (battle_tag IS NULL OR battle_tag = '')" : "");
        std::string const now = Read(accountId);
        if (now == tag)
        {
            TC_LOG_INFO("network.rpc", "Battle.net account {}: BattleTag set to '{}'", accountId, tag);
            return tag;
        }
        if (onlyIfEmpty && !now.empty())
            return {};
    }
    return {};
}
}
