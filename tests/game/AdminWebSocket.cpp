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

#include "AdminWebSocket.h"

using namespace Trinity::Admin::WebSocket;

namespace
{
using Bytes = std::vector<uint8>;

Bytes MaskedFrame(uint8 firstByte, std::string_view payload)
{
    static constexpr uint8 mask[4] = { 0x37, 0xfa, 0x21, 0x3d };

    std::size_t lengthSize = payload.size() < 126 ? 1 : 3;
    Bytes frame(1 + lengthSize + 4 + payload.size());
    frame[0] = firstByte;
    if (payload.size() < 126)
        frame[1] = uint8(0x80 | payload.size());
    else
    {
        frame[1] = 0x80 | 126;
        frame[2] = uint8(payload.size() >> 8);
        frame[3] = uint8(payload.size());
    }

    std::size_t offset = 1 + lengthSize;
    for (std::size_t i = 0; i < 4; ++i)
        frame[offset + i] = mask[i];

    for (std::size_t i = 0; i < payload.size(); ++i)
        frame[offset + 4 + i] = uint8(payload[i]) ^ mask[i % 4];

    return frame;
}

Bytes operator+(Bytes left, Bytes const& right)
{
    left.insert(left.end(), right.begin(), right.end());
    return left;
}
}

TEST_CASE("The WebSocket accept key is the one of RFC 6455", "[admin]")
{
    CHECK(AcceptKey("dGhlIHNhbXBsZSBub25jZQ==") == "s3pPLMBiTxaQ9kYGzzhZRbK+xOo=");
}

TEST_CASE("The upgrade answer switches protocols and carries the accept key", "[admin]")
{
    CHECK(UpgradeResponse("dGhlIHNhbXBsZSBub25jZQ==") == "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\n"
        "Connection: Upgrade\r\nSec-WebSocket-Accept: s3pPLMBiTxaQ9kYGzzhZRbK+xOo=\r\n\r\n");
}

TEST_CASE("A WebSocket upgrade needs the upgrade headers, version 13 and a 16 byte key", "[admin]")
{
    UpgradeRequest request{ .Upgrade = "websocket", .Connection = "Upgrade", .Version = "13", .Key = "dGhlIHNhbXBsZSBub25jZQ==" };
    CHECK(IsUpgradeRequest(request));

    UpgradeRequest mixedCase = request;
    mixedCase.Upgrade = "WebSocket";
    mixedCase.Connection = "keep-alive, upgrade";
    CHECK(IsUpgradeRequest(mixedCase));

    UpgradeRequest plainGet{};
    CHECK_FALSE(IsUpgradeRequest(plainGet));

    UpgradeRequest otherProtocol = request;
    otherProtocol.Upgrade = "h2c";
    CHECK_FALSE(IsUpgradeRequest(otherProtocol));

    UpgradeRequest noConnection = request;
    noConnection.Connection = "keep-alive";
    CHECK_FALSE(IsUpgradeRequest(noConnection));

    UpgradeRequest oldVersion = request;
    oldVersion.Version = "8";
    CHECK_FALSE(IsUpgradeRequest(oldVersion));

    UpgradeRequest shortKey = request;
    shortKey.Key = "c2hvcnQ=";
    CHECK_FALSE(IsUpgradeRequest(shortKey));

    UpgradeRequest noKey = request;
    noKey.Key = "";
    CHECK_FALSE(IsUpgradeRequest(noKey));
}

TEST_CASE("A text frame from the server is one unmasked final frame", "[admin]")
{
    CHECK(EncodeText("Hello") == Bytes{ 0x81, 0x05, 0x48, 0x65, 0x6c, 0x6c, 0x6f });
}

TEST_CASE("Several texts become one text frame each, in order", "[admin]")
{
    std::vector<std::string> texts = { "Hi", "", "abc" };

    CHECK(EncodeTexts(texts) == Bytes{ 0x81, 0x02, 'H', 'i', 0x81, 0x00, 0x81, 0x03, 'a', 'b', 'c' });
    CHECK(EncodeTexts({}).empty());
}

TEST_CASE("Longer server frames use the 16 bit and 64 bit payload lengths", "[admin]")
{
    Bytes medium = EncodeText(std::string(300, 'x'));
    REQUIRE(medium.size() == 304);
    CHECK(Bytes(medium.begin(), medium.begin() + 4) == Bytes{ 0x81, 126, 0x01, 0x2c });

    Bytes large = EncodeText(std::string(70000, 'x'));
    REQUIRE(large.size() == 70010);
    CHECK(Bytes(large.begin(), large.begin() + 10) == Bytes{ 0x81, 127, 0, 0, 0, 0, 0, 0x01, 0x11, 0x70 });
}

TEST_CASE("A close frame from the server carries its status code", "[admin]")
{
    CHECK(EncodeClose(1000) == Bytes{ 0x88, 0x02, 0x03, 0xe8 });
}

TEST_CASE("A client ping is answered with a pong of the same payload", "[admin]")
{
    Bytes ping = { 0x89, 0x85, 0x37, 0xfa, 0x21, 0x3d, 0x7f, 0x9f, 0x4d, 0x51, 0x58 };

    ClientData result = HandleClientData(ping);

    CHECK(result.Consumed == ping.size());
    CHECK(result.Reply == Bytes{ 0x8a, 0x05, 0x48, 0x65, 0x6c, 0x6c, 0x6f });
    CHECK_FALSE(result.Close);
}

TEST_CASE("Client text, binary, continuation and pong frames are read and ignored", "[admin]")
{
    Bytes data = MaskedFrame(0x01, "Hel") + MaskedFrame(0x80, "lo") + MaskedFrame(0x82, std::string(300, 'x')) + MaskedFrame(0x8a, "");

    ClientData result = HandleClientData(data);

    CHECK(result.Consumed == data.size());
    CHECK(result.Reply.empty());
    CHECK_FALSE(result.Close);
}

TEST_CASE("An incomplete client frame waits for the rest and keeps the frames before it", "[admin]")
{
    Bytes ping = MaskedFrame(0x89, "one");
    Bytes second = MaskedFrame(0x89, "two");

    for (std::size_t cut = 0; cut < second.size(); ++cut)
    {
        Bytes data = ping + Bytes(second.begin(), second.begin() + cut);
        ClientData result = HandleClientData(data);
        CHECK(result.Consumed == ping.size());
        CHECK(result.Reply == Bytes{ 0x8a, 0x03, 'o', 'n', 'e' });
        CHECK_FALSE(result.Close);
    }

    Bytes longFrame = MaskedFrame(0x82, std::string(300, 'x'));
    longFrame.resize(3);
    CHECK(HandleClientData(longFrame).Consumed == 0);
}

TEST_CASE("A client close frame is echoed with its status code and ends the stream", "[admin]")
{
    Bytes data = MaskedFrame(0x88, std::string("\x03\xe9", 2) + "bye") + MaskedFrame(0x89, "late");

    ClientData result = HandleClientData(data);

    CHECK(result.Consumed == data.size());
    CHECK(result.Reply == Bytes{ 0x88, 0x02, 0x03, 0xe9 });
    CHECK(result.Close);

    ClientData bare = HandleClientData(MaskedFrame(0x88, ""));
    CHECK(bare.Reply == Bytes{ 0x88, 0x00 });
    CHECK(bare.Close);
}

TEST_CASE("Client frames that break the protocol close the stream with 1002", "[admin]")
{
    Bytes protocolError = { 0x88, 0x02, 0x03, 0xea };

    Bytes unmasked = { 0x81, 0x05, 0x48, 0x65, 0x6c, 0x6c, 0x6f };
    Bytes reservedBit = MaskedFrame(0xc1, "x");
    Bytes unknownOpcode = MaskedFrame(0x83, "x");
    Bytes fragmentedPing = MaskedFrame(0x09, "x");
    Bytes longPing = MaskedFrame(0x89, std::string(126, 'x'));

    for (Bytes const& data : { unmasked, reservedBit, unknownOpcode, fragmentedPing, longPing })
    {
        ClientData result = HandleClientData(data);
        CHECK(result.Reply == protocolError);
        CHECK(result.Close);
        CHECK(result.Consumed == data.size());
    }
}

TEST_CASE("A client frame over the payload limit closes the stream with 1009 before its payload arrives", "[admin]")
{
    CHECK(HandleClientData(MaskedFrame(0x82, std::string(MaxClientPayload, 'x'))).Reply.empty());

    Bytes tooBig = MaskedFrame(0x82, std::string(MaxClientPayload + 1, 'x'));
    tooBig.resize(4);

    ClientData result = HandleClientData(tooBig);

    CHECK(result.Reply == Bytes{ 0x88, 0x02, 0x03, 0xf1 });
    CHECK(result.Close);

    Bytes huge = { 0x82, 0xff, 0x7f, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff };
    CHECK(HandleClientData(huge).Reply == Bytes{ 0x88, 0x02, 0x03, 0xf1 });
}

TEST_CASE("A stream is idle once no frame arrived for the whole limit", "[admin]")
{
    IdleTimer::Clock::time_point start{};
    IdleTimer idle(std::chrono::seconds(60), start);

    CHECK_FALSE(idle.IsExpired(start));
    CHECK_FALSE(idle.IsExpired(start + std::chrono::seconds(59)));
    CHECK(idle.IsExpired(start + std::chrono::seconds(60)));
}

TEST_CASE("A frame starts the idle time of a stream again", "[admin]")
{
    IdleTimer::Clock::time_point start{};
    IdleTimer idle(std::chrono::seconds(60), start);

    idle.Touch(start + std::chrono::seconds(45));

    CHECK_FALSE(idle.IsExpired(start + std::chrono::seconds(104)));
    CHECK(idle.IsExpired(start + std::chrono::seconds(105)));
}
