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

#include "DBUpdater.h"
#include <boost/filesystem.hpp>
#include <fstream>
#include <sstream>

TEST_CASE("DBUpdater statement split: strings, comments and plain ;", "[DBUpdaterSplit]")
{
    std::vector<std::string> const statements = DBUpdaterSql::SplitStatements(
        "-- comment; with ;\nSELECT 'a;b', `c;d`; # x;\n/* y; */ SELECT \"e\"\";\";\n/*!40101 SET @a=1 */;\n");
    REQUIRE(statements.size() == 3);
    CHECK(statements[0].find("SELECT 'a;b', `c;d`;") != std::string::npos);
    CHECK(statements[1].find("SELECT \"e\"\";\";") != std::string::npos);
    CHECK(statements[2].find("/*!40101 SET @a=1 */;") != std::string::npos);
}

TEST_CASE("DBUpdater statement split: DELIMITER directive", "[DBUpdaterSplit]")
{
    std::vector<std::string> const statements = DBUpdaterSql::SplitStatements(
        "DROP PROCEDURE IF EXISTS p;\n"
        "\n"
        "DELIMITER ;;\n"
        "CREATE PROCEDURE p() BEGIN\n"
        "  IF 1 THEN\n"
        "    SELECT 1;\n"
        "  END IF;\n"
        "END;;\n"
        "\n"
        "delimiter ;\n"
        "CALL p();\n"
        "DROP PROCEDURE IF EXISTS p;\n");
    REQUIRE(statements.size() == 4);
    CHECK(statements[0].find("DROP PROCEDURE IF EXISTS p;") != std::string::npos);
    // the whole compound statement, ended by one `;` instead of the `;;` delimiter, and no DELIMITER line anywhere
    CHECK(statements[1].find("CREATE PROCEDURE p() BEGIN") != std::string::npos);
    CHECK(statements[1].find("SELECT 1;") != std::string::npos);
    CHECK(statements[1].find("END IF;") != std::string::npos);
    CHECK(statements[1].substr(statements[1].find_last_not_of(" \t\r\n") - 3) == "END;");
    CHECK(statements[2].find("CALL p();") != std::string::npos);
    CHECK(statements[3].find("DROP PROCEDURE IF EXISTS p;") != std::string::npos);
    for (std::string const& statement : statements)
    {
        CHECK(statement.find("DELIMITER") == std::string::npos);
        CHECK(statement.find("delimiter") == std::string::npos);
    }
}

TEST_CASE("DBUpdater statement split: upstream characters 2026_10_05_00", "[DBUpdaterSplit]")
{
    boost::filesystem::path const file = boost::filesystem::path(TC_SOURCE_DIR) / "sql" / "updates" / "characters" / "master" / "2026_10_05_00_characters.sql";
    std::ifstream in(file.string());
    REQUIRE(in.is_open());
    std::stringstream text;
    text << in.rdbuf();

    std::vector<std::string> const statements = DBUpdaterSql::SplitStatements(text.str());
    // DROP PROCEDURE, CREATE PROCEDURE, CALL, DROP PROCEDURE, ALTER, UPDATE, ALTER, ALTER
    REQUIRE(statements.size() == 8);
    CHECK(statements[1].find("CREATE PROCEDURE characters_2026_10_05_00() BEGIN") != std::string::npos);
    CHECK(statements[1].find("END IF;") != std::string::npos);
    CHECK(statements[2].find("CALL characters_2026_10_05_00();") != std::string::npos);
}
