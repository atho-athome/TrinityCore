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

#ifndef TRINITY_ACCOUNT_REGISTRATION_H
#define TRINITY_ACCOUNT_REGISTRATION_H

#include "Define.h"
#include "Optional.h"
#include "SRP6.h"
#include <ctime>
#include <deque>
#include <mutex>
#include <string>
#include <string_view>
#include <unordered_map>

// Account sign-up from a launcher (bnetserver POST /bnetserver/register/): the checks and data the bnetserver needs,
// apart from the database, so they can be tested.
namespace Trinity::AccountRegistration
{
    // Same limits as Battlenet::AccountMgr (MAX_BNET_EMAIL_STR, MAX_BNET_PASS_STR) and AccountMgr (MAX_PASS_STR)
    constexpr std::size_t MaxEmailLength = 320;
    constexpr std::size_t MaxPasswordLength = 128;
    constexpr std::size_t GameAccountPasswordLength = 16;

    enum class Error : uint8
    {
        None,
        Disabled,
        BadRequest,
        BadEmail,
        PasswordShort,
        PasswordLong,
        BadInvite,
        RateLimited,
        Exists,
    };

    /// The code a launcher gets in {"error": "..."}.
    TC_SHARED_API char const* ErrorCode(Error error);

    struct Settings
    {
        bool Enabled = false;
        uint32 MinPasswordLength = 8;
        uint32 PerIpPerHour = 3;
        std::string InviteCode;     // empty: no code needed
    };

    /// One "@", something on both sides, no spaces, quotes or control characters ("name@local" is fine).
    TC_SHARED_API bool IsValidEmail(std::string_view email);

    /// Everything about the input that can be checked without the database.
    TC_SHARED_API Error CheckInput(Settings const& settings, std::string_view email, std::string_view password, std::string_view invite);

    /// The value of a top-level string member of a JSON object ({"email":"a@b.de",...}), with JSON escapes decoded.
    /// Not a general JSON parser: enough for the flat objects launchers send.
    TC_SHARED_API Optional<std::string> JsonStringMember(std::string_view json, std::string_view name);

    /// s as the inside of a JSON string ('"', '\\' and control characters escaped; UTF-8 passes as it is).
    TC_SHARED_API std::string JsonEscape(std::string_view s);

    /// Sign-ups per address and hour. Thread safe (the REST service runs several threads).
    class TC_SHARED_API RateLimiter
    {
    public:
        /// True when `address` may sign up now; counts the sign-up when it may.
        bool TryAcquire(std::string const& address, std::time_t now, uint32 perHour);

    private:
        std::mutex _lock;
        std::unordered_map<std::string, std::deque<std::time_t>> _recent;
    };

    struct NewAccount
    {
        std::string Email;                 // upper case, as Battlenet::AccountMgr stores it
        Trinity::Crypto::SRP::Salt BnetSalt;
        Trinity::Crypto::SRP::Verifier BnetVerifier;
        std::string GameAccountPassword;   // upper case, at most 16 characters (the game account's own password)
    };

    /// The battle.net account's SRP data, computed exactly as Battlenet::AccountMgr::CreateBattlenetAccount does
    /// (SRP6 v2 with SHA-256, user name = hex SHA-256 of the upper-case e-mail).
    TC_SHARED_API NewAccount MakeBnetAccount(std::string email, std::string const& password);

    /// The game account "<id>#1"'s SRP data, as AccountMgr::CreateAccount computes it.
    TC_SHARED_API std::pair<Trinity::Crypto::SRP::Salt, Trinity::Crypto::SRP::Verifier> MakeGameAccount(std::string const& name, std::string const& upperPassword);
}

#endif
