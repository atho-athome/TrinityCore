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

#include "AdminCommandHandler.h"
#include "Language.h"
#include "ObjectMgr.h"
#include "Util.h"
#include "World.h"

namespace Trinity::Admin
{
AdminCommandHandler::AdminCommandHandler(uint32 accountId, std::string accountName, AccountTypes security, std::set<uint32> permissions)
    : _accountId(accountId), _accountName(std::move(accountName)), _security(security), _permissions(std::move(permissions))
{
}

char const* AdminCommandHandler::GetTrinityString(uint32 entry) const
{
    return sObjectMgr->GetTrinityStringForDBCLocale(entry);
}

void AdminCommandHandler::SendSysMessage(std::string_view str, bool /*escapeCharacters*/)
{
    if (str.ends_with('\n'))
        str.remove_suffix(1);

    for (std::string_view line : Trinity::Tokenize(str, '\n', true))
    {
        if (line.ends_with('\r'))
            line.remove_suffix(1);

        _output.emplace_back(line);
    }
}

void AdminCommandHandler::SendGlobalGMSysMessage(char const* str)
{
    ChatHandler::SendGlobalGMSysMessage(str);
    SendSysMessage(str, false);
}

bool AdminCommandHandler::HasPermission(uint32 permission) const
{
    return _permissions.contains(permission);
}

std::string AdminCommandHandler::GetNameLink() const
{
    return GetTrinityString(LANG_CONSOLE_COMMAND);
}

bool AdminCommandHandler::needReportToTarget(Player* /*chr*/) const
{
    return true;
}

LocaleConstant AdminCommandHandler::GetSessionDbcLocale() const
{
    return sWorld->GetDefaultDbcLocale();
}

LocaleConstant AdminCommandHandler::GetSessionDbLocaleIndex() const
{
    return sObjectMgr->GetDBCLocaleIndex();
}
}
