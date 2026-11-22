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
#include "CombatRules.h"
#include "ForeverCombatRules.h"
#include "ForeverStatRules.h"
#include "Ruleset.h"
#include "StatRules.h"

using namespace Trinity::Rules;

TEST_CASE("Ruleset registry", "[Ruleset]")
{
    SECTION("forever is active by default and both built-in rulesets exist")
    {
        CHECK(sRuleset.GetName() == ForeverRulesetName);
        std::vector<std::string> names = GetRulesetNames();
        CHECK(std::ranges::find(names, ForeverRulesetName) != names.end());
        CHECK(std::ranges::find(names, RetailRulesetName) != names.end());
    }

    SECTION("selecting switches the active ruleset, case-insensitively, and unknown names keep the current one")
    {
        REQUIRE(SelectRuleset("Retail"));
        CHECK(sRuleset.GetName() == RetailRulesetName);
        CHECK_FALSE(SelectRuleset("no-such-rules"));
        CHECK(sRuleset.GetName() == RetailRulesetName);
        REQUIRE(SelectRuleset(ForeverRulesetName));
        CHECK(sRuleset.GetName() == ForeverRulesetName);
    }

    SECTION("a registered ruleset can reuse built-in rule groups")
    {
        bool const added = RegisterRuleset("test-mixed", []
        {
            return std::make_unique<Ruleset>("test-mixed", std::make_unique<ForeverCombatRules>(), std::make_unique<ForeverStatRules>());
        });
        CHECK_FALSE(RegisterRuleset("test-mixed", nullptr));
        if (added)
        {
            REQUIRE(SelectRuleset("test-mixed"));
            CHECK(sRuleset.GetName() == "test-mixed");
            CHECK(dynamic_cast<ForeverCombatRules const*>(&sRuleset.Combat()) != nullptr);
        }
        REQUIRE(SelectRuleset(ForeverRulesetName));
    }
}
