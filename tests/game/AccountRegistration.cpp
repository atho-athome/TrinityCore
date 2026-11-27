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

#include "tc_catch2.h"

#include "AccountRegistration.h"
#include "ClientBuildInfo.h"
#include "CryptoHash.h"
#include "Util.h"

using namespace Trinity::AccountRegistration;

TEST_CASE("Sign-up: e-mail rule", "[AccountRegistration]")
{
    CHECK(IsValidEmail("player@example.com"));
    CHECK(IsValidEmail("PLAYER@LOCAL"));
    CHECK(IsValidEmail("a.b+c@sub.example.de"));
    CHECK_FALSE(IsValidEmail(""));
    CHECK_FALSE(IsValidEmail("player"));
    CHECK_FALSE(IsValidEmail("@example.com"));
    CHECK_FALSE(IsValidEmail("player@"));
    CHECK_FALSE(IsValidEmail("a@b@c"));
    CHECK_FALSE(IsValidEmail("pla yer@example.com"));
    CHECK_FALSE(IsValidEmail("player@example..com"));
    CHECK_FALSE(IsValidEmail("player@.com"));
    CHECK_FALSE(IsValidEmail("x'@example.com"));
    CHECK_FALSE(IsValidEmail(std::string(MaxEmailLength, 'a') + "@b"));
}

TEST_CASE("Sign-up: input checks in order", "[AccountRegistration]")
{
    Settings s;
    CHECK(CheckInput(s, "a@b.de", "password1", "") == Error::Disabled);
    s.Enabled = true;
    CHECK(CheckInput(s, "a@b.de", "password1", "") == Error::None);
    CHECK(CheckInput(s, "nope", "password1", "") == Error::BadEmail);
    CHECK(CheckInput(s, "a@b.de", "short", "") == Error::PasswordShort);
    CHECK(CheckInput(s, "a@b.de", std::string(MaxPasswordLength + 1, 'x'), "") == Error::PasswordLong);
    // the length counts characters, not bytes
    CHECK(CheckInput(s, "a@b.de", "äöüäöüä", "") == Error::PasswordShort);
    CHECK(CheckInput(s, "a@b.de", "äöüäöüäö", "") == Error::None);
    s.InviteCode = "forever";
    CHECK(CheckInput(s, "a@b.de", "password1", "") == Error::BadInvite);
    CHECK(CheckInput(s, "a@b.de", "password1", "Forever") == Error::BadInvite);
    CHECK(CheckInput(s, "a@b.de", "password1", "forever") == Error::None);
    CHECK(std::string(ErrorCode(Error::Exists)) == "exists");
    CHECK(std::string(ErrorCode(Error::RateLimited)) == "rate_limited");
}

TEST_CASE("Sign-up: JSON members of the request", "[AccountRegistration]")
{
    std::string const body = R"( { "email" : "a@b.de", "password":"p\"w\\dä😀", "remember": true, "n": 12, "invite":"x" } )";
    CHECK(JsonStringMember(body, "email") == "a@b.de");
    CHECK(JsonStringMember(body, "password") == "p\"w\\d\xc3\xa4\xf0\x9f\x98\x80");
    CHECK(JsonStringMember(body, "invite") == "x");
    CHECK_FALSE(JsonStringMember(body, "missing"));
    CHECK_FALSE(JsonStringMember(body, "remember"));     // not a string
    CHECK_FALSE(JsonStringMember("", "email"));
    CHECK_FALSE(JsonStringMember("[\"email\"]", "email"));
    CHECK_FALSE(JsonStringMember(R"({"email":"a@b.de")", "email"));       // not closed
    CHECK_FALSE(JsonStringMember(R"({"email":{"x":"y"}})", "email"));     // nested values refused
    CHECK_FALSE(JsonStringMember("{\"email\":\"a\nb\"}", "email"));       // raw control character
    CHECK(JsonStringMember("{}", "email") == std::nullopt);
}

TEST_CASE("Sign-up: limit per address and hour", "[AccountRegistration]")
{
    RateLimiter limiter;
    std::time_t const t = 1'800'000'000;
    CHECK(limiter.TryAcquire("10.0.0.1", t, 2));
    CHECK(limiter.TryAcquire("10.0.0.1", t + 10, 2));
    CHECK_FALSE(limiter.TryAcquire("10.0.0.1", t + 20, 2));
    CHECK(limiter.TryAcquire("10.0.0.2", t + 20, 2));            // another address
    CHECK_FALSE(limiter.TryAcquire("10.0.0.1", t + 3599, 2));
    CHECK(limiter.TryAcquire("10.0.0.1", t + 3601, 2));          // the first one is an hour old
    CHECK(limiter.TryAcquire("10.0.0.3", t, 0));                 // 0 = no limit
    CHECK(limiter.TryAcquire("10.0.0.3", t, 0));
}

TEST_CASE("Sign-up: the stored SRP data accept the password the player chose", "[AccountRegistration]")
{
    NewAccount a = MakeBnetAccount("Player@Example.com", "Secret-Passw0rd-longer-than-16");
    CHECK(a.Email == "PLAYER@EXAMPLE.COM");
    CHECK(a.GameAccountPassword == "SECRET-PASSW0RD-");

    // what the login checks: SRP6 v2 SHA-256 with the hex SHA-256 of the upper-case e-mail as user name
    std::string const srpUser = ByteArrayToHexStr(Trinity::Crypto::SHA256::GetDigestOf(std::string("PLAYER@EXAMPLE.COM")));
    Trinity::Crypto::SRP::BnetSRP6v2<Trinity::Crypto::SHA256> bnet(srpUser, a.BnetSalt, a.BnetVerifier);
    CHECK(bnet.CheckCredentials(srpUser, "Secret-Passw0rd-longer-than-16"));
    CHECK_FALSE(bnet.CheckCredentials(srpUser, "secret-passw0rd-longer-than-16"));

    auto [salt, verifier] = MakeGameAccount("7#1", a.GameAccountPassword);
    Trinity::Crypto::SRP::GruntSRP6 game("7#1", salt, verifier);
    CHECK(game.CheckCredentials("7#1", "SECRET-PASSW0RD-"));
    CHECK_FALSE(game.CheckCredentials("7#1", "SECRET-PASSW0RD"));
}

// build numbers overlap between Classic 1.60 and retail 12.x, so bnetserver tells them apart by the build_info major version
TEST_CASE("Client variant by major version", "[ClientBuild]")
{
    STATIC_REQUIRE(ClientBuild::IsClassicVersion(1));
    STATIC_REQUIRE(!ClientBuild::IsClassicVersion(11));
    STATIC_REQUIRE(!ClientBuild::IsClassicVersion(12));
    REQUIRE(ClientBuild::IsClassicBuild(0));    // no build_info row: the old Classic-only behaviour
}
