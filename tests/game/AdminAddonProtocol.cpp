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

#include "AdminAddonProtocol.h"
#include "StringFormat.h"
#include "Util.h"
#include <filesystem>
#include <fstream>

using namespace Trinity::Admin::Addon;

namespace
{
struct Vector
{
    std::string Kind;
    std::string Name;
    uint16 Id = 0;
    std::string Op;
    Fields Payload;
    std::vector<std::string> Frames;
    std::string Code;
};

std::vector<Vector> LoadVectors()
{
    std::ifstream in((std::filesystem::path(TC_SOURCE_DIR) / "src" / "server" / "game" / "Admin" / "proto" / "addon-protocol-vectors.txt").string(),
        std::ios::binary);
    REQUIRE(in);

    std::vector<Vector> vectors;
    Optional<Vector> current;
    std::string line;
    while (std::getline(in, line))
    {
        if (line.empty() || line[0] == '#')
            continue;

        std::size_t space = line.find(' ');
        std::string keyword = line.substr(0, space);
        std::string rest = space == std::string::npos ? std::string() : line.substr(space + 1);
        if (!current)
        {
            REQUIRE((keyword == "encode" || keyword == "decode" || keyword == "error"));
            current.emplace();
            current->Kind = keyword;
            current->Name = rest;
        }
        else if (keyword == "end")
        {
            vectors.push_back(std::move(*current));
            current.reset();
        }
        else if (keyword == "id")
            current->Id = uint16(std::stoul(rest));
        else if (keyword == "op")
            current->Op = rest;
        else if (keyword == "frame")
            current->Frames.push_back(rest);
        else if (keyword == "code")
            current->Code = rest;
        else if (keyword == "field" || keyword == "fieldhex")
        {
            std::size_t equals = rest.find('=');
            REQUIRE(equals != std::string::npos);
            std::string value = rest.substr(equals + 1);
            if (keyword == "fieldhex")
            {
                std::vector<uint8> bytes = HexStrToByteVector(value);
                value.assign(bytes.begin(), bytes.end());
            }
            current->Payload.emplace_back(rest.substr(0, equals), value);
        }
        else
            FAIL("unknown line in the test vectors: " << line);
    }
    REQUIRE_FALSE(current.has_value());
    return vectors;
}

std::vector<Vector> VectorsOfKind(std::string_view kind)
{
    std::vector<Vector> result;
    for (Vector& vector : LoadVectors())
        if (vector.Kind == kind)
            result.push_back(std::move(vector));
    return result;
}
}

TEST_CASE("The FCADM test vectors are all there", "[admin][addon]")
{
    CHECK(VectorsOfKind("encode").size() == 53);
    CHECK(VectorsOfKind("decode").size() == 2);
    CHECK(VectorsOfKind("error").size() == 32);
}

TEST_CASE("Encoding the fields of every encode vector gives exactly its frames", "[admin][addon]")
{
    for (Vector const& vector : VectorsOfKind("encode"))
    {
        INFO("vector " << vector.Name);
        Optional<std::vector<std::string>> frames = Encode(Message{ .Id = vector.Id, .Op = vector.Op, .Payload = vector.Payload });
        REQUIRE(frames.has_value());
        CHECK(*frames == vector.Frames);
    }
}

namespace
{
Reassembler::Result Receive(std::vector<std::string> const& frames)
{
    Reassembler reassembler;
    Clock::time_point const now{};
    Reassembler::Result result = Reassembler::Pending{};
    for (std::size_t i = 0; i < frames.size(); ++i)
    {
        result = reassembler.Add(frames[i], now);
        if (i + 1 < frames.size())
            REQUIRE(std::holds_alternative<Reassembler::Pending>(result));
    }
    return result;
}

void CheckMessage(Reassembler::Result const& result, Vector const& vector)
{
    Message const* message = std::get_if<Message>(&result);
    REQUIRE(message);
    CHECK(message->Id == vector.Id);
    CHECK(message->Op == vector.Op);
    CHECK(message->Payload == vector.Payload);
}
}

TEST_CASE("Decoding the frames of every encode vector gives back its id, op and fields", "[admin][addon]")
{
    for (Vector const& vector : VectorsOfKind("encode"))
    {
        INFO("vector " << vector.Name);
        CheckMessage(Receive(vector.Frames), vector);
    }
}

TEST_CASE("Every decode vector decodes to its id, op and fields", "[admin][addon]")
{
    for (Vector const& vector : VectorsOfKind("decode"))
    {
        INFO("vector " << vector.Name);
        CheckMessage(Receive(vector.Frames), vector);
    }
}

TEST_CASE("Every error vector is reported with its error code", "[admin][addon]")
{
    for (Vector const& vector : VectorsOfKind("error"))
    {
        INFO("vector " << vector.Name);
        Reassembler::Result result = Receive(vector.Frames);
        Error const* error = std::get_if<Error>(&result);
        REQUIRE(error);
        CHECK(ErrorCodeName(error->Code) == vector.Code);
    }
}

TEST_CASE("An incomplete message is discarded after 10 seconds", "[admin][addon]")
{
    Reassembler reassembler;
    Clock::time_point const start{};

    CHECK(std::holds_alternative<Reassembler::Pending>(reassembler.Add("v1|50|1/2|ECHO|a=1", start)));
    CHECK(std::holds_alternative<Reassembler::Pending>(reassembler.Add("v1|50|2/2|ECHO|", start + std::chrono::seconds(10))));
    CHECK(reassembler.IncompleteCount() == 1);

    CHECK(std::holds_alternative<Reassembler::Pending>(reassembler.Add("v1|51|1/2|ECHO|a=1", start + std::chrono::seconds(20))));
    Reassembler::Result result = reassembler.Add("v1|51|2/2|ECHO|;b=2", start + std::chrono::milliseconds(29999));
    Message const* message = std::get_if<Message>(&result);
    REQUIRE(message);
    CHECK(message->Payload == Fields{ { "a", "1" }, { "b", "2" } });
}

TEST_CASE("A fifth incomplete message discards the oldest one", "[admin][addon]")
{
    Reassembler reassembler;
    Clock::time_point const start{};

    for (uint32 id = 60; id < 65; ++id)
        CHECK(std::holds_alternative<Reassembler::Pending>(reassembler.Add(Trinity::StringFormat("v1|{}|1/2|ECHO|a=1", id), start + std::chrono::milliseconds(id))));
    CHECK(reassembler.IncompleteCount() == 4);

    CHECK(std::holds_alternative<Reassembler::Pending>(reassembler.Add("v1|60|2/2|ECHO|", start + std::chrono::seconds(1))));
    CHECK(std::holds_alternative<Message>(reassembler.Add("v1|62|2/2|ECHO|", start + std::chrono::seconds(1))));
}

TEST_CASE("An unreadable frame is reported with id 0, a readable id is kept", "[admin][addon]")
{
    Reassembler reassembler;
    Reassembler::Result garbage = reassembler.Add("hello there", {});
    REQUIRE(std::holds_alternative<Error>(garbage));
    CHECK(std::get<Error>(garbage).Id == 0);

    Reassembler::Result badTotal = reassembler.Add("v1|77|1/33|HELLO|", {});
    REQUIRE(std::holds_alternative<Error>(badTotal));
    CHECK(std::get<Error>(badTotal).Code == ErrorCode::BadFrame);
    CHECK(std::get<Error>(badTotal).Id == 77);
}

TEST_CASE("A message that needs more than 32 parts is not encoded", "[admin][addon]")
{
    CHECK(Encode(Message{ .Id = 1, .Op = "LIST", .Payload = { { "rows", std::string(32 * 230, 'x') } } }).has_value());
    CHECK_FALSE(Encode(Message{ .Id = 1, .Op = "LIST", .Payload = { { "rows", std::string(32 * 240, 'x') } } }).has_value());
}

TEST_CASE("A value of invalid UTF-8 longer than a frame is still split into frames of at most 255 bytes", "[admin][addon][security]")
{
    std::string const value(600, '\x80');
    Optional<std::vector<std::string>> frames = Encode(Message{ .Id = 1, .Op = "ECHO", .Payload = { { "a", value } } });
    REQUIRE(frames.has_value());
    REQUIRE(frames->size() >= 3);

    Reassembler reassembler;
    Reassembler::Result result;
    for (std::string const& frame : *frames)
    {
        CHECK(frame.size() <= MaxFrameBytes);
        result = reassembler.Add(frame, {});
    }

    REQUIRE(std::holds_alternative<Message>(result));
    CHECK(std::get<Message>(result).Payload == Fields{ { "a", value } });
}
