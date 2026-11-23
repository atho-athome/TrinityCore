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
#include "ForeverSpellRules.h"
#include "ForeverStatRules.h"
#include "RetailSpellRules.h"
#include "Ruleset.h"
#include "SpellRules.h"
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
            return std::make_unique<Ruleset>("test-mixed", std::make_unique<ForeverCombatRules>(), std::make_unique<ForeverStatRules>(), std::make_unique<RetailSpellRules>());
        });
        CHECK_FALSE(RegisterRuleset("test-mixed", nullptr));
        if (added)
        {
            REQUIRE(SelectRuleset("test-mixed"));
            CHECK(sRuleset.GetName() == "test-mixed");
            CHECK(dynamic_cast<ForeverCombatRules const*>(&sRuleset.Combat()) != nullptr);
            CHECK(dynamic_cast<RetailSpellRules const*>(&sRuleset.Spells()) != nullptr);
        }
        REQUIRE(SelectRuleset(ForeverRulesetName));
    }
}

TEST_CASE("Spell rules: crit size and rounding", "[Ruleset]")
{
    ForeverSpellRules const forever;
    RetailSpellRules const retail;

    SECTION("spell crits do 150% (forever) or 200% (retail)")
    {
        CHECK(forever.SpellCritDamage(101) == 151);
        CHECK(retail.SpellCritDamage(101) == 202);
        CHECK(forever.SpellCritHealingBonus(101) == 50);
        CHECK(retail.SpellCritHealingBonus(101) == 101);
    }

    SECTION("a whole amount never changes, a fraction rounds to a neighbour (forever) or down (retail)")
    {
        for (int i = 0; i < 100; ++i)
        {
            CHECK(forever.RoundAmount(20.0) == 20);
            int32 const rounded = forever.RoundAmount(20.8);
            CHECK((rounded == 20 || rounded == 21));
        }
        CHECK(retail.RoundAmount(20.8) == 20);
        CHECK(forever.RoundAmount(-3.5) == 0);
        CHECK(retail.RoundAmount(-3.5) == 0);
    }

    SECTION("variance: retail truncates the variance part like upstream")
    {
        CHECK(retail.VariedAmount(100, 0.055f) == 105);
        CHECK(retail.VariedAmount(100, -0.055f) == 95);
        CHECK(forever.VariedAmount(100, 0.0f) == 100);
    }
}
