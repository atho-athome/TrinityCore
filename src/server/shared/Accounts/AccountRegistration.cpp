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

#include "AccountRegistration.h"
#include "CryptoHash.h"
#include "StringFormat.h"
#include "Util.h"

namespace Trinity::AccountRegistration
{
char const* ErrorCode(Error error)
{
    switch (error)
    {
        case Error::None: return "ok";
        case Error::Disabled: return "disabled";
        case Error::BadRequest: return "bad_request";
        case Error::BadEmail: return "bad_email";
        case Error::PasswordShort: return "password_short";
        case Error::PasswordLong: return "password_long";
        case Error::BadInvite: return "bad_invite";
        case Error::RateLimited: return "rate_limited";
        case Error::Exists: return "exists";
    }
    return "bad_request";
}

bool IsValidEmail(std::string_view email)
{
    if (email.empty() || email.size() > MaxEmailLength)
        return false;
    for (char c : email)
        if (static_cast<unsigned char>(c) <= 0x20 || c == 0x7f || c == '"' || c == '\'' || c == '\\' || c == '<' || c == '>')
            return false;
    std::size_t const at = email.find('@');
    if (at == std::string_view::npos || at == 0 || email.find('@', at + 1) != std::string_view::npos)
        return false;
    // a domain without a dot is fine: LoginREST.DefaultAccountDomain makes "name@local"
    std::string_view const domain = email.substr(at + 1);
    return !domain.empty() && domain.front() != '.' && domain.back() != '.' && domain.find("..") == std::string_view::npos;
}

Error CheckInput(Settings const& settings, std::string_view email, std::string_view password, std::string_view invite)
{
    if (!settings.Enabled)
        return Error::Disabled;
    if (!settings.InviteCode.empty() && invite != settings.InviteCode)
        return Error::BadInvite;
    if (!IsValidEmail(email))
        return Error::BadEmail;
    std::string copy(password);
    std::size_t const length = utf8length(copy);
    if (length < settings.MinPasswordLength)
        return Error::PasswordShort;
    if (length > MaxPasswordLength)
        return Error::PasswordLong;
    return Error::None;
}

namespace
{
void AppendUtf8(std::string& out, uint32 cp)
{
    if (cp < 0x80)
        out += char(cp);
    else if (cp < 0x800)
    {
        out += char(0xC0 | (cp >> 6));
        out += char(0x80 | (cp & 0x3F));
    }
    else if (cp < 0x10000)
    {
        out += char(0xE0 | (cp >> 12));
        out += char(0x80 | ((cp >> 6) & 0x3F));
        out += char(0x80 | (cp & 0x3F));
    }
    else
    {
        out += char(0xF0 | (cp >> 18));
        out += char(0x80 | ((cp >> 12) & 0x3F));
        out += char(0x80 | ((cp >> 6) & 0x3F));
        out += char(0x80 | (cp & 0x3F));
    }
}

Optional<uint32> Hex4(std::string_view s, std::size_t pos)
{
    if (pos + 4 > s.size())
        return {};
    uint32 v = 0;
    for (std::size_t i = pos; i < pos + 4; ++i)
    {
        char c = s[i];
        v <<= 4;
        if (c >= '0' && c <= '9') v |= c - '0';
        else if (c >= 'a' && c <= 'f') v |= c - 'a' + 10;
        else if (c >= 'A' && c <= 'F') v |= c - 'A' + 10;
        else return {};
    }
    return v;
}

/// Reads a JSON string starting at the opening quote; `pos` ends after the closing quote.
Optional<std::string> ReadString(std::string_view json, std::size_t& pos)
{
    if (pos >= json.size() || json[pos] != '"')
        return {};
    std::string out;
    for (++pos; pos < json.size(); ++pos)
    {
        char c = json[pos];
        if (c == '"')
        {
            ++pos;
            return out;
        }
        if (static_cast<unsigned char>(c) < 0x20)
            return {};
        if (c != '\\')
        {
            out += c;
            continue;
        }
        if (++pos >= json.size())
            return {};
        switch (json[pos])
        {
            case '"': out += '"'; break;
            case '\\': out += '\\'; break;
            case '/': out += '/'; break;
            case 'b': out += '\b'; break;
            case 'f': out += '\f'; break;
            case 'n': out += '\n'; break;
            case 'r': out += '\r'; break;
            case 't': out += '\t'; break;
            case 'u':
            {
                Optional<uint32> cp = Hex4(json, pos + 1);
                if (!cp)
                    return {};
                pos += 4;
                if (*cp >= 0xD800 && *cp < 0xDC00 && pos + 2 < json.size() && json[pos + 1] == '\\' && json[pos + 2] == 'u')
                    if (Optional<uint32> low = Hex4(json, pos + 3); low && *low >= 0xDC00 && *low < 0xE000)
                    {
                        cp = 0x10000 + ((*cp - 0xD800) << 10) + (*low - 0xDC00);
                        pos += 6;
                    }
                AppendUtf8(out, *cp);
                break;
            }
            default:
                return {};
        }
    }
    return {};
}

void SkipSpace(std::string_view json, std::size_t& pos)
{
    while (pos < json.size() && (json[pos] == ' ' || json[pos] == '\t' || json[pos] == '\n' || json[pos] == '\r'))
        ++pos;
}

/// Skips a value that is not a string (number, true, false, null) up to the next ',' or '}'. Objects and arrays as
/// values are refused: launchers send flat objects.
bool SkipScalar(std::string_view json, std::size_t& pos)
{
    while (pos < json.size() && json[pos] != ',' && json[pos] != '}')
    {
        if (json[pos] == '{' || json[pos] == '[' || json[pos] == '"')
            return false;
        ++pos;
    }
    return true;
}
}

std::string JsonEscape(std::string_view s)
{
    std::string out;
    out.reserve(s.size());
    for (char c : s)
    {
        switch (c)
        {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            default:
                if (uint8(c) < 0x20)
                    out += Trinity::StringFormat("\\u{:04x}", uint8(c));
                else
                    out += c;
                break;
        }
    }
    return out;
}

Optional<std::string> JsonStringMember(std::string_view json, std::string_view name)
{
    std::size_t pos = 0;
    SkipSpace(json, pos);
    if (pos >= json.size() || json[pos] != '{')
        return {};
    ++pos;
    Optional<std::string> found;
    while (true)
    {
        SkipSpace(json, pos);
        if (pos < json.size() && json[pos] == '}')
            return found;
        Optional<std::string> key = ReadString(json, pos);
        if (!key)
            return {};
        SkipSpace(json, pos);
        if (pos >= json.size() || json[pos] != ':')
            return {};
        ++pos;
        SkipSpace(json, pos);
        if (pos < json.size() && json[pos] == '"')
        {
            Optional<std::string> value = ReadString(json, pos);
            if (!value)
                return {};
            if (*key == name)
                found = std::move(value);
        }
        else if (!SkipScalar(json, pos))
            return {};
        SkipSpace(json, pos);
        if (pos < json.size() && json[pos] == ',')
        {
            ++pos;
            continue;
        }
        if (pos < json.size() && json[pos] == '}')
            return found;
        return {};
    }
}

bool RateLimiter::TryAcquire(std::string const& address, std::time_t now, uint32 perHour)
{
    std::scoped_lock lock(_lock);
    std::deque<std::time_t>& recent = _recent[address];
    while (!recent.empty() && recent.front() <= now - 3600)
        recent.pop_front();
    if (perHour && recent.size() >= perHour)
        return false;
    recent.push_back(now);
    // forget addresses that have been quiet for an hour, so the map does not grow without end
    if (_recent.size() > 4096)
        std::erase_if(_recent, [now](auto const& entry) { return entry.second.empty() || entry.second.back() <= now - 3600; });
    return true;
}

NewAccount MakeBnetAccount(std::string email, std::string const& password)
{
    Utf8ToUpperOnlyLatin(email);
    std::string const srpUsername = ByteArrayToHexStr(Trinity::Crypto::SHA256::GetDigestOf(email));
    auto [salt, verifier] = Trinity::Crypto::SRP::SRP6::MakeRegistrationData<Trinity::Crypto::SRP::BnetSRP6v2<Trinity::Crypto::SHA256>>(srpUsername, password);

    std::string gamePassword = password.substr(0, GameAccountPasswordLength);
    Utf8ToUpperOnlyLatin(gamePassword);
    return { std::move(email), salt, std::move(verifier), std::move(gamePassword) };
}

std::pair<Trinity::Crypto::SRP::Salt, Trinity::Crypto::SRP::Verifier> MakeGameAccount(std::string const& name, std::string const& upperPassword)
{
    return Trinity::Crypto::SRP::SRP6::MakeRegistrationData<Trinity::Crypto::SRP::GruntSRP6>(name, upperPassword);
}
}
