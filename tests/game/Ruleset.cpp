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
#include "ForeverProgressionRules.h"
#include "ForeverResistRules.h"
#include "ForeverSpellRules.h"
#include "ForeverStatRules.h"
#include "ProgressionRules.h"
#include "RetailProgressionRules.h"
#include "RetailResistRules.h"
#include "RetailSpellRules.h"
#include "ResistRules.h"
#include "Ruleset.h"
#include "SpellRules.h"
#include "StatRules.h"
#include "Unit.h"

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
            return std::make_unique<Ruleset>("test-mixed", std::make_unique<ForeverCombatRules>(), std::make_unique<ForeverStatRules>(), std::make_unique<RetailSpellRules>(),
                std::make_unique<RetailResistRules>(), std::make_unique<ForeverProgressionRules>());
        });
        CHECK_FALSE(RegisterRuleset("test-mixed", nullptr));
        if (added)
        {
            REQUIRE(SelectRuleset("test-mixed"));
            CHECK(sRuleset.GetName() == "test-mixed");
            CHECK(dynamic_cast<ForeverCombatRules const*>(&sRuleset.Combat()) != nullptr);
            CHECK(dynamic_cast<RetailSpellRules const*>(&sRuleset.Spells()) != nullptr);
            CHECK(dynamic_cast<RetailResistRules const*>(&sRuleset.Resists()) != nullptr);
            CHECK(dynamic_cast<ForeverProgressionRules const*>(&sRuleset.Progression()) != nullptr);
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

TEST_CASE("Resist rules: spell hit table and partial resists", "[Ruleset]")
{
    ForeverResistRules const forever;
    RetailResistRules const retail;

    SECTION("base spell hit chance against creatures and players")
    {
        // forever (VMaNGOS): 96 / 95 / 94 / 83 / 72, never below 22
        CHECK(forever.BaseSpellHitChance(0, false) == 96.0f);
        CHECK(forever.BaseSpellHitChance(2, false) == 94.0f);
        CHECK(forever.BaseSpellHitChance(3, false) == 83.0f);
        CHECK(forever.BaseSpellHitChance(3, true) == 87.0f);
        CHECK(forever.BaseSpellHitChance(20, false) == 22.0f);
        CHECK(forever.BaseSpellHitChance(-5, false) == 101.0f);
        // retail (upstream)
        CHECK(retail.BaseSpellHitChance(0, false) == 94.0f);
        CHECK(retail.BaseSpellHitChance(3, false) == 85.0f);
        CHECK(retail.BaseSpellHitChance(4, false) == 74.0f);
        CHECK(retail.BaseSpellHitChance(2, true) == 94.0f);
        CHECK(retail.BaseSpellHitChance(-5, false) == 102.0f);
    }

    SECTION("hit chance bounds")
    {
        CHECK(forever.ClampSpellHitChance(120.0f) == 99.0f);
        CHECK(forever.ClampSpellHitChance(0.0f) == 1.0f);
        CHECK(retail.ClampSpellHitChance(120.0f) == 100.0f);
        CHECK(retail.ClampSpellHitChance(-5.0f) == 0.0f);
    }

    SECTION("a partial resist takes at most 75% (forever) or the whole hit (retail)")
    {
        CHECK(forever.ResistedDamage(1000, 3) == 300.0f);
        CHECK(forever.ResistedDamage(1000, 10) == 750.0f);
        CHECK(retail.ResistedDamage(1000, 10) == 1000.0f);
        CHECK(retail.ResistedDamage(1000, 3) == 300.0f);
        CHECK(forever.NegativeResistAddsDamage());
        CHECK(forever.AuraAllowsBlockingSpells());
        CHECK_FALSE(retail.AuraAllowsBlockingSpells());
        CHECK_FALSE(retail.NegativeResistAddsDamage());
    }

    SECTION("binary and ground tick rolls: forever only")
    {
        CHECK_FALSE(forever.TakesPartialResist(nullptr, ClassicResistRoll::Binary));
        CHECK(forever.TakesPartialResist(nullptr, ClassicResistRoll::Spell));
        CHECK(forever.ResistShare(nullptr, false, ClassicResistRoll::TenthShare) == 0.1f);
        CHECK(forever.ResistShare(nullptr, true, ClassicResistRoll::Spell) == 1.0f);
        CHECK(retail.TakesPartialResist(nullptr, ClassicResistRoll::Binary));
        CHECK(retail.ResistShare(nullptr, true, ClassicResistRoll::TenthShare) == 1.0f);
    }
}

TEST_CASE("Progression rules: kill XP levels, durability loss and skill-ups", "[Ruleset]")
{
    ForeverProgressionRules const forever;
    RetailProgressionRules const retail;

    SECTION("gray level and zero difference")
    {
        CHECK(forever.GrayLevel(5) == 0);
        CHECK(forever.GrayLevel(30) == 22);
        CHECK(forever.GrayLevel(60) == 47);
        CHECK(retail.GrayLevel(6) == 0);
        CHECK(retail.GrayLevel(20) == 12);
        CHECK(retail.GrayLevel(60) == 50);
        CHECK(forever.ZeroDifference(5) == 5);
        CHECK(retail.ZeroDifference(5) == 6);
        CHECK(retail.ZeroDifference(3) == 5);
    }

    SECTION("dungeon carry block only in forever")
    {
        CHECK(forever.BlocksDungeonCarry(60, 40));
        CHECK_FALSE(forever.BlocksDungeonCarry(52, 40));
        CHECK_FALSE(retail.BlocksDungeonCarry(60, 40));
    }

    SECTION("durability loss aura multiplier")
    {
        CHECK(forever.DurabilityLossPct(0.1, 0.5f) == 0.05);
        CHECK(retail.DurabilityLossPct(0.1, 0.5f) == 0.2);
    }

    SECTION("fishing skill-ups")
    {
        uint8 steps = 0;
        CHECK(forever.FishingSkillUpChance(50, steps) == 1000);
        CHECK(forever.FishingSkillUpChance(150, steps) == 250);
        CHECK(steps == 0);
        CHECK(retail.FishingSkillUpChance(50, steps) == 1000);
        CHECK(steps == 0);
        CHECK(retail.FishingSkillUpChance(100, steps) == 0);
        CHECK(steps == 1);
        CHECK(retail.FishingSkillUpChance(100, steps) == 1000);
        CHECK(steps == 0);
    }

    SECTION("gather skill ranks without a gameobject")
    {
        uint32 yellow = 0, green = 0, gray = 0;
        forever.GatherSkillRanks(100, nullptr, yellow, green, gray);
        CHECK(yellow == 125);
        CHECK(green == 150);
        CHECK(gray == 200);
        retail.GatherSkillRanks(100, nullptr, yellow, green, gray);
        CHECK(yellow == 130);
        CHECK(green == 160);
        CHECK(gray == 190);
    }

    SECTION("talents and spells")
    {
        CHECK(forever.FirstTalentLevel() == 10);
        CHECK(retail.FirstTalentLevel() == 15);
        CHECK_FALSE(forever.CanLearnSpell(403196));
        CHECK(retail.CanLearnSpell(403196));
        CHECK(retail.GetBattlegroundMarks(489) == nullptr);
        REQUIRE(forever.GetBattlegroundMarks(489) != nullptr);
        CHECK(forever.GetBattlegroundMarks(489)->Win == 24951);
    }
}
