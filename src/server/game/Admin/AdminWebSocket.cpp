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

#include "AdminWebSocket.h"
#include "Base64.h"
#include "CryptoHash.h"
#include "Optional.h"
#include "Util.h"
#include <algorithm>

namespace Trinity::Admin::WebSocket
{
namespace
{
constexpr std::string_view AcceptGuid = "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";
constexpr std::size_t MaxControlPayload = 125;

std::string_view Trim(std::string_view text)
{
    while (!text.empty() && (text.front() == ' ' || text.front() == '\t'))
        text.remove_prefix(1);

    while (!text.empty() && (text.back() == ' ' || text.back() == '\t'))
        text.remove_suffix(1);

    return text;
}

bool HasToken(std::string_view list, std::string_view token)
{
    while (!list.empty())
    {
        std::size_t comma = list.find(',');
        if (StringEqualI(Trim(list.substr(0, comma)), token))
            return true;

        if (comma == std::string_view::npos)
            break;

        list.remove_prefix(comma + 1);
    }

    return false;
}

struct Frame
{
    Opcode Op = Opcode::Continuation;
    std::vector<uint8> Payload;
};

enum class DecodeStatus : uint8
{
    Incomplete,
    Complete,
    Invalid,
    TooBig
};

bool IsControl(Opcode opcode)
{
    return (uint8(opcode) & 0x8) != 0;
}

bool IsKnown(Opcode opcode)
{
    switch (opcode)
    {
        case Opcode::Continuation:
        case Opcode::Text:
        case Opcode::Binary:
        case Opcode::Close:
        case Opcode::Ping:
        case Opcode::Pong:
            return true;
    }

    return false;
}

DecodeStatus DecodeClientFrame(std::span<uint8 const> data, Frame& frame, std::size_t& consumed)
{
    if (data.size() < 2)
        return DecodeStatus::Incomplete;

    bool fin = (data[0] & 0x80) != 0;
    Opcode opcode = Opcode(data[0] & 0x0F);
    bool masked = (data[1] & 0x80) != 0;
    uint64 length = data[1] & 0x7F;

    if ((data[0] & 0x70) != 0 || !IsKnown(opcode) || !masked)
        return DecodeStatus::Invalid;

    if (IsControl(opcode) && (!fin || length > MaxControlPayload))
        return DecodeStatus::Invalid;

    std::size_t header = 2;
    if (length >= 126)
    {
        std::size_t extended = length == 126 ? 2 : 8;
        if (data.size() < header + extended)
            return DecodeStatus::Incomplete;

        length = 0;
        for (std::size_t i = 0; i < extended; ++i)
            length = (length << 8) | data[header + i];

        header += extended;
    }

    if (length > MaxClientPayload)
        return DecodeStatus::TooBig;

    if (data.size() < header + 4 + length)
        return DecodeStatus::Incomplete;

    std::span<uint8 const> mask = data.subspan(header, 4);
    std::span<uint8 const> payload = data.subspan(header + 4, std::size_t(length));

    frame.Op = opcode;
    frame.Payload.resize(payload.size());
    for (std::size_t i = 0; i < payload.size(); ++i)
        frame.Payload[i] = payload[i] ^ mask[i % 4];

    consumed = header + 4 + payload.size();
    return DecodeStatus::Complete;
}

void Append(std::vector<uint8>& target, std::vector<uint8> const& bytes)
{
    target.insert(target.end(), bytes.begin(), bytes.end());
}
}

bool IsUpgradeRequest(UpgradeRequest const& request)
{
    if (!HasToken(request.Upgrade, "websocket") || !HasToken(request.Connection, "upgrade") || Trim(request.Version) != "13")
        return false;

    Optional<std::vector<uint8>> nonce = Trinity::Encoding::Base64::Decode(Trim(request.Key));
    return nonce && nonce->size() == 16;
}

std::string AcceptKey(std::string_view key)
{
    Trinity::Crypto::SHA1::Digest digest = Trinity::Crypto::SHA1::GetDigestOf(Trim(key), AcceptGuid);
    return Trinity::Encoding::Base64::Encode(std::vector<uint8>(digest.begin(), digest.end()));
}

std::string UpgradeResponse(std::string_view key)
{
    std::string response = "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: ";
    response += AcceptKey(key);
    response += "\r\n\r\n";
    return response;
}

std::vector<uint8> EncodeFrame(Opcode opcode, std::span<uint8 const> payload)
{
    uint8 header[10] = { uint8(0x80 | uint8(opcode)) };
    std::size_t headerSize = 2;

    if (payload.size() < 126)
        header[1] = uint8(payload.size());
    else if (payload.size() <= 0xFFFF)
    {
        header[1] = 126;
        header[2] = uint8(payload.size() >> 8);
        header[3] = uint8(payload.size());
        headerSize = 4;
    }
    else
    {
        header[1] = 127;
        for (std::size_t i = 0; i < 8; ++i)
            header[2 + i] = uint8(uint64(payload.size()) >> (56 - 8 * i));

        headerSize = 10;
    }

    std::vector<uint8> frame(headerSize + payload.size());
    std::copy_n(header, headerSize, frame.begin());
    std::ranges::copy(payload, frame.begin() + headerSize);
    return frame;
}

std::vector<uint8> EncodeText(std::string_view text)
{
    return EncodeFrame(Opcode::Text, { reinterpret_cast<uint8 const*>(text.data()), text.size() });
}

std::vector<uint8> EncodeTexts(std::span<std::string const> texts)
{
    std::vector<uint8> frames;
    for (std::string const& text : texts)
        Append(frames, EncodeText(text));

    return frames;
}

std::vector<uint8> EncodeClose(uint16 code)
{
    uint8 payload[2] = { uint8(code >> 8), uint8(code) };
    return EncodeFrame(Opcode::Close, payload);
}

ClientData HandleClientData(std::span<uint8 const> data)
{
    ClientData result;
    while (result.Consumed < data.size())
    {
        Frame frame;
        std::size_t consumed = 0;
        switch (DecodeClientFrame(data.subspan(result.Consumed), frame, consumed))
        {
            case DecodeStatus::Incomplete:
                return result;
            case DecodeStatus::Invalid:
                Append(result.Reply, EncodeClose(CloseProtocolError));
                result.Close = true;
                break;
            case DecodeStatus::TooBig:
                Append(result.Reply, EncodeClose(CloseMessageTooBig));
                result.Close = true;
                break;
            case DecodeStatus::Complete:
                result.Consumed += consumed;
                if (frame.Op == Opcode::Ping)
                    Append(result.Reply, EncodeFrame(Opcode::Pong, frame.Payload));
                else if (frame.Op == Opcode::Close)
                {
                    if (frame.Payload.size() >= 2)
                        frame.Payload.resize(2);
                    else
                        frame.Payload.clear();

                    Append(result.Reply, EncodeFrame(Opcode::Close, frame.Payload));
                    result.Close = true;
                }
                break;
        }

        if (result.Close)
        {
            result.Consumed = data.size();
            break;
        }
    }

    return result;
}
}
