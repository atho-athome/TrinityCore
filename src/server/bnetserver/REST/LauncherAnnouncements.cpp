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

#include "LauncherAnnouncements.h"
#include "AccountRegistration.h"
#include "DatabaseEnv.h"
#include "StringFormat.h"
#include <ctime>

namespace Battlenet::LauncherAnnouncements
{
Reply List()
{
    using Trinity::AccountRegistration::JsonEscape;

    LoginDatabasePreparedStatement* stmt = LoginDatabase.GetPreparedStatement(LOGIN_SEL_LAUNCHER_ANNOUNCEMENTS_ACTIVE);
    stmt->setUInt32(0, uint32(time(nullptr)));
    stmt->setUInt32(1, MaxListed);

    std::string announcements;
    if (PreparedQueryResult result = LoginDatabase.Query(stmt))
    {
        do
        {
            Field* fields = result->Fetch();
            announcements += Trinity::StringFormat(R"({}{{"id":{},"text":"{}","author":"{}","created":{},"expires":{}}})",
                announcements.empty() ? "" : ",", fields[0].GetUInt32(), JsonEscape(fields[1].GetString()), JsonEscape(fields[2].GetString()),
                fields[3].GetUInt32(), fields[4].GetUInt32());
        } while (result->NextRow());
    }

    return { 200, Trinity::StringFormat(R"({{"announcements":[{}]}})", announcements) };
}
}
