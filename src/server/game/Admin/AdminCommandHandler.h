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

#ifndef TRINITYCORE_ADMIN_COMMAND_HANDLER_H
#define TRINITYCORE_ADMIN_COMMAND_HANDLER_H

#include "Chat.h"
#include <set>
#include <string>
#include <vector>

namespace Trinity::Admin
{
class TC_GAME_API AdminCommandHandler : public ChatHandler
{
public:
    AdminCommandHandler(uint32 accountId, std::string accountName, AccountTypes security, std::set<uint32> permissions);

    char const* GetTrinityString(uint32 entry) const override;
    void SendSysMessage(std::string_view str, bool escapeCharacters) override;
    using ChatHandler::SendSysMessage;
    void SendGlobalGMSysMessage(char const* str) override;
    bool HasPermission(uint32 permission) const override;
    bool HasConsoleSecurity() const override { return false; }
    AccountTypes GetSecurity() const override { return _security; }
    uint32 GetAccountId() const override { return _accountId; }
    std::string GetCommandAuthor(std::string_view /*consoleAuthor*/) const override { return _accountName; }
    std::string GetNameLink() const override;
    bool needReportToTarget(Player* chr) const override;
    LocaleConstant GetSessionDbcLocale() const override;
    LocaleConstant GetSessionDbLocaleIndex() const override;

    std::vector<std::string> const& GetOutput() const { return _output; }

private:
    uint32 _accountId;
    std::string _accountName;
    AccountTypes _security;
    std::set<uint32> _permissions;
    std::vector<std::string> _output;
};
}

#endif
