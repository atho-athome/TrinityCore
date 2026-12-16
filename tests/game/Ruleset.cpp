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
#include "ClassicOpcodes.h"
#include "CombatRules.h"
#include "CreatureRules.h"
#include "DuelPackets.h"
#include "ForeverCombatRules.h"
#include "ForeverCreatureRules.h"
#include "ForeverItemRules.h"
#include "ForeverMeleeRules.h"
#include "ForeverProgressionRules.h"
#include "ForeverResistRules.h"
#include "ForeverSpellDataRules.h"
#include "ForeverSpellMechanicsRules.h"
#include "ForeverSpellRules.h"
#include "ForeverStatRules.h"
#include "ItemRules.h"
#include "ItemTemplate.h"
#include "MeleeRules.h"
#include "Opcodes.h"
#include "ProgressionRules.h"
#include "QueryPackets.h"
#include "QuestDef.h"
#include "ResistRules.h"
#include "RetailCreatureRules.h"
#include "RetailItemRules.h"
#include "RetailMeleeRules.h"
#include "RetailProgressionRules.h"
#include "RetailResistRules.h"
#include "RetailSpellDataRules.h"
#include "RetailSpellMechanicsRules.h"
#include "RetailSpellRules.h"
#include "RetailStatRules.h"
#include "Ruleset.h"
#include "SpellDataRules.h"
#include "SpellInfo.h"
#include "SpellMechanicsRules.h"
#include "SpellPackets.h"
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

    SECTION("the retail ruleset speaks upstream's protocol: no opcode translation, nothing blocked or stubbed")
    {
        CHECK(sRuleset.GetClientProtocol() == ClientProtocol::Classic);
        CHECK(ClassicOpcodes::IsClassicClient());
        uint32 const classicAuthChallenge = ClassicOpcodes::TranslateServerOpcode(SMSG_AUTH_CHALLENGE);
        CHECK(classicAuthChallenge != uint32(SMSG_AUTH_CHALLENGE));

        REQUIRE(SelectRuleset(RetailRulesetName));
        CHECK(sRuleset.GetClientProtocol() == ClientProtocol::Retail);
        CHECK_FALSE(ClassicOpcodes::IsClassicClient());
        CHECK_FALSE(ClassicOpcodes::IsBuild70291OrLater());
        CHECK_FALSE(ClassicOpcodes::IsBuild70425OrLater());
        for (uint32 opcode : { uint32(SMSG_AUTH_CHALLENGE), uint32(SMSG_COMPRESSED_PACKET), uint32(SMSG_UPDATE_OBJECT) })
        {
            CHECK(ClassicOpcodes::TranslateServerOpcode(opcode) == opcode);
            CHECK(ClassicOpcodes::TranslateServerOpcode(opcode, 70790) == opcode);
            CHECK_FALSE(ClassicOpcodes::IsServerOpcodeBlocked(opcode, 70790));
            CHECK(ClassicOpcodes::GetServerStubPayload(opcode) == nullptr);
        }
        for (uint32 opcode : { uint32(CMSG_AUTH_SESSION), uint32(CMSG_ENUM_CHARACTERS), uint32(CMSG_HOTFIX_REQUEST) })
        {
            CHECK(ClassicOpcodes::TranslateClientOpcode(opcode) == opcode);
            CHECK(ClassicOpcodes::TranslateClientOpcode(opcode, 70790) == opcode);
        }

        REQUIRE(SelectRuleset(ForeverRulesetName));
        CHECK(ClassicOpcodes::IsClassicClient());
        CHECK(ClassicOpcodes::TranslateServerOpcode(SMSG_AUTH_CHALLENGE) == classicAuthChallenge);
    }

    SECTION("the handler table follows the client protocol: upstream's entries in retail, the fork's in forever")
    {
        auto checkForever = []
        {
            opcodeTable.Initialize();
            REQUIRE(opcodeTable[CMSG_BATTLE_PAY_GET_PRODUCT_LIST]);
            CHECK(opcodeTable[CMSG_BATTLE_PAY_GET_PRODUCT_LIST]->Status == STATUS_AUTHED);
            REQUIRE(opcodeTable[CMSG_BUY_STABLE_SLOT]);
            CHECK(opcodeTable[CMSG_BUY_STABLE_SLOT]->Status == STATUS_LOGGEDIN);
            REQUIRE(opcodeTable[CMSG_GENERATE_SSO_TOKEN]);
            CHECK(std::string_view(opcodeTable[CMSG_GENERATE_SSO_TOKEN]->Name) == "CMSG_GENERATE_SSO_TOKEN");
            REQUIRE(opcodeTable[SMSG_ENCOUNTER_START]);
            CHECK(opcodeTable[SMSG_ENCOUNTER_START]->Status == STATUS_NEVER);
            CHECK(opcodeTable[SMSG_RECENT_ALLY_LIST] != nullptr);
        };

        checkForever();

        REQUIRE(SelectRuleset(RetailRulesetName));
        opcodeTable.Initialize();
        REQUIRE(opcodeTable[CMSG_BATTLE_PAY_GET_PRODUCT_LIST]);
        CHECK(opcodeTable[CMSG_BATTLE_PAY_GET_PRODUCT_LIST]->Status == STATUS_IGNORED);
        REQUIRE(opcodeTable[CMSG_BUY_STABLE_SLOT]);
        CHECK(opcodeTable[CMSG_BUY_STABLE_SLOT]->Status == STATUS_UNHANDLED);
        REQUIRE(opcodeTable[CMSG_SET_AMMO]);
        CHECK(opcodeTable[CMSG_SET_AMMO]->Status == STATUS_UNHANDLED);
        REQUIRE(opcodeTable[CMSG_BATTLE_PAY_OPEN_CHECKOUT]);
        CHECK(std::string_view(opcodeTable[CMSG_BATTLE_PAY_OPEN_CHECKOUT]->Name) == "CMSG_BATTLE_PAY_OPEN_CHECKOUT");
        CHECK(opcodeTable[CMSG_BATTLE_PAY_OPEN_CHECKOUT]->Status == STATUS_IGNORED);
        REQUIRE(opcodeTable[CMSG_LFG_LIST_JOIN]);
        CHECK(opcodeTable[CMSG_LFG_LIST_JOIN]->Status == STATUS_UNHANDLED);
        REQUIRE(opcodeTable[SMSG_ENCOUNTER_START]);
        CHECK(opcodeTable[SMSG_ENCOUNTER_START]->Status == STATUS_UNHANDLED);
        CHECK(opcodeTable[SMSG_RECENT_ALLY_LIST] == nullptr);

        // retail creature query response: uint32 id, Allow bit (flushed)
        {
            WorldPackets::Query::QueryCreatureResponse response;
            response.CreatureID = 0x01020304;
            WorldPacket const* packet = response.Write();
            REQUIRE(packet->size() == 5);
            CHECK((*packet)[0] == 0x04);
            CHECK((*packet)[4] == 0x00);
        }

        REQUIRE(SelectRuleset(ForeverRulesetName));
        checkForever();

        // Classic creature query response: 6 bit count 1 (flushed), uint32 id, result byte 1 (no stats)
        {
            WorldPackets::Query::QueryCreatureResponse response;
            response.CreatureID = 0x01020304;
            WorldPacket const* packet = response.Write();
            REQUIRE(packet->size() == 6);
            CHECK((*packet)[0] == 0x04);
            CHECK((*packet)[1] == 0x04);
            CHECK((*packet)[5] == 0x01);
        }
    }

    SECTION("a registered ruleset can reuse built-in rule groups")
    {
        bool const added = RegisterRuleset("test-mixed", []
        {
            return std::make_unique<Ruleset>("test-mixed", std::make_unique<ForeverCombatRules>(), std::make_unique<ForeverStatRules>(), std::make_unique<RetailSpellRules>(),
                std::make_unique<RetailResistRules>(), std::make_unique<ForeverSpellDataRules>(), std::make_unique<RetailCreatureRules>(), std::make_unique<ForeverItemRules>(),
                std::make_unique<ForeverSpellMechanicsRules>(), std::make_unique<RetailMeleeRules>(), std::make_unique<ForeverProgressionRules>());
        });
        CHECK_FALSE(RegisterRuleset("test-mixed", nullptr));
        if (added)
        {
            REQUIRE(SelectRuleset("test-mixed"));
            CHECK(sRuleset.GetName() == "test-mixed");
            CHECK(dynamic_cast<ForeverCombatRules const*>(&sRuleset.Combat()) != nullptr);
            CHECK(dynamic_cast<RetailSpellRules const*>(&sRuleset.Spells()) != nullptr);
            CHECK(dynamic_cast<RetailResistRules const*>(&sRuleset.Resists()) != nullptr);
            CHECK(dynamic_cast<ForeverSpellDataRules const*>(&sRuleset.SpellData()) != nullptr);
            CHECK(dynamic_cast<RetailCreatureRules const*>(&sRuleset.Creatures()) != nullptr);
            CHECK(dynamic_cast<ForeverItemRules const*>(&sRuleset.Items()) != nullptr);
            CHECK(dynamic_cast<ForeverSpellMechanicsRules const*>(&sRuleset.SpellMechanics()) != nullptr);
            CHECK(dynamic_cast<RetailMeleeRules const*>(&sRuleset.Melee()) != nullptr);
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

TEST_CASE("Spell data rules: classic fixups only in forever", "[Ruleset]")
{
    ForeverSpellDataRules const forever;
    RetailSpellDataRules const retail;

    CHECK(forever.ClassicSpellData());
    CHECK(forever.ClassicDiminishing());
    CHECK(forever.GameObjectSpellsUseOwnerLevel());
    CHECK(forever.TraitAchievementsAccountWide());
    CHECK(forever.CapsTraitCurrencyAtSourcedMax());

    CHECK_FALSE(retail.ClassicSpellData());
    CHECK_FALSE(retail.ClassicDiminishing());
    CHECK_FALSE(retail.GameObjectSpellsUseOwnerLevel());
    CHECK_FALSE(retail.AddsRangedSlotCastTime());
    CHECK_FALSE(retail.TraitAchievementsAccountWide());
    CHECK_FALSE(retail.CapsTraitCurrencyAtSourcedMax());
}

TEST_CASE("Creature rules: creature damage and pets", "[Ruleset]")
{
    ForeverCreatureRules const forever;
    RetailCreatureRules const retail;

    SECTION("creature weapon damage range around the base damage")
    {
        float minDamage = 0.0f, maxDamage = 0.0f;
        forever.BaseWeaponDamage(100.0f, minDamage, maxDamage);
        CHECK(minDamage == 100.0f * 0.86f);
        CHECK(maxDamage == 100.0f * 1.14f);
        retail.BaseWeaponDamage(100.0f, minDamage, maxDamage);
        CHECK(minDamage == 100.0f);
        CHECK(maxDamage == 150.0f);
    }

    SECTION("attack power: only aura changes at 14 per dps (forever), all of it at 3.5 per dps (retail)")
    {
        CHECK(forever.AttackPowerDamage(170.0f, 100.0f) == 5.0f);
        CHECK(forever.AttackPowerDamage(100.0f, 100.0f) == 0.0f);
        CHECK(retail.AttackPowerDamage(70.0f, 100.0f) == 20.0f);
        CHECK(forever.PetAttackPowerPerDps() == 14.0f);
        CHECK(retail.PetAttackPowerPerDps() == 3.5f);
    }

    SECTION("vanilla trainer, totem and pet rules are forever only")
    {
        CHECK(forever.TalentResetMinLevel() == 10);
        CHECK(retail.TalentResetMinLevel() == 15);
        CHECK(forever.OnlyFactionAlignedCreaturesArePvP());
        CHECK_FALSE(retail.OnlyFactionAlignedCreaturesArePvP());
        CHECK(forever.PlayerTotemsTakePlayerLevel());
        CHECK_FALSE(retail.PlayerTotemsTakePlayerLevel());
        CHECK_FALSE(forever.PetsScaleWithOwner());
        CHECK(retail.PetsScaleWithOwner());
        CHECK(forever.PetsKeepCreatureAttackSpeed());
        CHECK_FALSE(retail.PetsKeepCreatureAttackSpeed());
        CHECK(forever.HunterPetHappinessAndLoyalty());
        CHECK_FALSE(retail.HunterPetHappinessAndLoyalty());
    }

    SECTION("fork pet and AI script behaviour is forever only")
    {
        CHECK(forever.AIScriptFixes());
        CHECK_FALSE(retail.AIScriptFixes());
        CHECK(forever.PetsCatchUpWithOwner());
        CHECK_FALSE(retail.PetsCatchUpWithOwner());
        CHECK(forever.PetMoveToActsAsStay());
        CHECK_FALSE(retail.PetMoveToActsAsStay());
        CHECK(forever.HunterPetFollowPosition());
        CHECK_FALSE(retail.HunterPetFollowPosition());
        CHECK(forever.HunterPetScaleOverWholeLevelRange());
        CHECK_FALSE(retail.HunterPetScaleOverWholeLevelRange());
        CHECK(forever.LoadsNewestUnslottedPet());
        CHECK_FALSE(retail.LoadsNewestUnslottedPet());
    }

    SECTION("respawn, fleeing and pet speed behaviour is forever only")
    {
        CHECK(forever.RespawnWaitsForCorpse());
        CHECK_FALSE(retail.RespawnWaitsForCorpse());
        CHECK(forever.FleeStepsInWorldAngle());
        CHECK_FALSE(retail.FleeStepsInWorldAngle());
        CHECK(forever.PetCatchUpSpeedHysteresis());
        CHECK_FALSE(retail.PetCatchUpSpeedHysteresis());
    }
}

TEST_CASE("Item rules: random stats, auctions, procs", "[Ruleset]")
{
    ForeverItemRules const forever;
    RetailItemRules const retail;

    SECTION("ranged weapons take the fifth RandPropPoints column in forever, the two-hand or wand column in retail")
    {
        CHECK(forever.RangedRandomPropertyIndex(INVTYPE_RANGED, ITEM_SUBCLASS_WEAPON_BOW) == 4);
        CHECK(forever.RangedRandomPropertyIndex(INVTYPE_RANGEDRIGHT, ITEM_SUBCLASS_WEAPON_WAND) == 4);
        CHECK(retail.RangedRandomPropertyIndex(INVTYPE_RANGED, ITEM_SUBCLASS_WEAPON_BOW) == 0);
        CHECK(retail.RangedRandomPropertyIndex(INVTYPE_THROWN, ITEM_SUBCLASS_WEAPON_THROWN) == 0);
        CHECK(retail.RangedRandomPropertyIndex(INVTYPE_RANGEDRIGHT, ITEM_SUBCLASS_WEAPON_WAND) == 3);
        CHECK(retail.RangedRandomPropertyIndex(INVTYPE_RANGEDRIGHT, ITEM_SUBCLASS_WEAPON_GUN) == 0);
    }

    SECTION("auction deposit per period: forever DepositRate% of the sell price, retail 15% rounded up to silver, at least 1 silver")
    {
        CHECK(forever.ItemAuctionDeposit(1000, 5) == 50);
        CHECK(forever.ItemAuctionDeposit(1, 5) == 1);
        CHECK(forever.CommodityAuctionDeposit(1000, 20, 25) == 5000);
        CHECK(retail.ItemAuctionDeposit(1000, 5) == 200);
        CHECK(retail.ItemAuctionDeposit(1, 5) == 100);
        CHECK(retail.CommodityAuctionDeposit(1000, 20, 25) == 3000);
    }

    SECTION("thrown weapon skill and the Shadow Oil proc cooldown are forever only")
    {
        CHECK(forever.ThrownWeaponSkill() == 176);
        CHECK(retail.ThrownWeaponSkill() == 0);
        CHECK(forever.CombatEnchantProcCooldown(25) == 10s);
        CHECK(forever.CombatEnchantProcCooldown(26) == 0ms);
        CHECK(retail.CombatEnchantProcCooldown(25) == 0ms);
    }

    SECTION("auction durations: forever 2, 8 or 24 hours, retail 12, 24 or 48 hours")
    {
        CHECK(forever.MinAuctionTime() == 7200u);
        CHECK(retail.MinAuctionTime() == 43200u);
        CHECK(forever.IsValidAuctionRunTime(120));
        CHECK(forever.IsValidAuctionRunTime(480));
        CHECK(forever.IsValidAuctionRunTime(1440));
        CHECK_FALSE(forever.IsValidAuctionRunTime(240));
        CHECK_FALSE(forever.IsValidAuctionRunTime(2880));
        CHECK(retail.IsValidAuctionRunTime(720));
        CHECK(retail.IsValidAuctionRunTime(1440));
        CHECK(retail.IsValidAuctionRunTime(2880));
        CHECK_FALSE(retail.IsValidAuctionRunTime(120));
        CHECK_FALSE(retail.IsValidAuctionRunTime(480));
    }

    SECTION("whole silver prices, legacy item stats and new bag equipping are retail or forever only")
    {
        CHECK_FALSE(forever.AuctionPricesInWholeSilver());
        CHECK(retail.AuctionPricesInWholeSilver());
        CHECK(forever.SpellHealingDamageAndBlockValueStats());
        CHECK_FALSE(retail.SpellHealingDamageAndBlockValueStats());
        CHECK(retail.AutoEquipNewBags());
        CHECK(forever.RecastEquipSpellsOnResurrect());
        CHECK_FALSE(retail.RecastEquipSpellsOnResurrect());
        CHECK(forever.ReappliesZoneLimitedEquipSpells());
        CHECK_FALSE(retail.ReappliesZoneLimitedEquipSpells());
        CHECK(forever.VendorPricesRoundUp());
        CHECK_FALSE(retail.VendorPricesRoundUp());
    }

    SECTION("reputation price factor: forever 10% off from Honored on, retail 5% per rank above Neutral")
    {
        CHECK(forever.ReputationPriceFactor(REP_FRIENDLY) == 1.0f);
        CHECK(forever.ReputationPriceFactor(REP_HONORED) == 0.9f);
        CHECK(forever.ReputationPriceFactor(REP_EXALTED) == 0.9f);
        CHECK(retail.ReputationPriceFactor(REP_NEUTRAL) == 1.0f);
        CHECK(retail.ReputationPriceFactor(REP_HONORED) == Catch::Approx(0.9f));
        CHECK(retail.ReputationPriceFactor(REP_REVERED) == Catch::Approx(0.85f));
        CHECK(retail.ReputationPriceFactor(REP_EXALTED) == Catch::Approx(0.8f));
    }
}

TEST_CASE("Stat rules: resurrect powers and haste regen", "[Ruleset]")
{
    ForeverStatRules const forever;
    RetailStatRules const retail;

    CHECK(forever.ResurrectSetsFixedPowers());
    CHECK_FALSE(retail.ResurrectSetsFixedPowers());
    CHECK_FALSE(forever.PowerRegenAffectedByHaste());
    CHECK(retail.PowerRegenAffectedByHaste());
}

TEST_CASE("Spell mechanics rules: procs per minute and power cost on a miss", "[Ruleset]")
{
    ForeverSpellMechanicsRules const forever;
    RetailSpellMechanicsRules const retail;

    SECTION("procs per minute: forever keeps the fraction, retail rounds down")
    {
        CHECK(forever.PPMChance(1500, 1.0f) == Catch::Approx(2.5f));
        CHECK(retail.PPMChance(1500, 1.0f) == 2.0f);
        CHECK(forever.PPMChance(3000, 1.0f) == Catch::Approx(5.0f));
        CHECK(retail.PPMChance(3000, 1.0f) == 5.0f);
    }

    SECTION("a missed ability pays a fifth of its rage, energy or focus and no combo points (forever) or its full cost (retail)")
    {
        SpellPowerCost energy{ POWER_ENERGY, 35 };
        CHECK(forever.PaysPowerCostOnMiss(energy));
        CHECK(energy.Amount == 7);

        SpellPowerCost mana{ POWER_MANA, 100 };
        CHECK(forever.PaysPowerCostOnMiss(mana));
        CHECK(mana.Amount == 100);

        SpellPowerCost comboPoints{ POWER_COMBO_POINTS, 5 };
        CHECK_FALSE(forever.PaysPowerCostOnMiss(comboPoints));

        SpellPowerCost retailEnergy{ POWER_ENERGY, 35 };
        CHECK(retail.PaysPowerCostOnMiss(retailEnergy));
        CHECK(retailEnergy.Amount == 35);
        SpellPowerCost retailComboPoints{ POWER_COMBO_POINTS, 5 };
        CHECK(retail.PaysPowerCostOnMiss(retailComboPoints));
    }

    SECTION("pushback and global cooldown")
    {
        CHECK_FALSE(forever.PushbackHasHitLimit());
        CHECK(retail.PushbackHasHitLimit());
        CHECK_FALSE(forever.GlobalCooldownScalesWithHaste());
        CHECK(retail.GlobalCooldownScalesWithHaste());
    }

    SECTION("encounters, ammo, warrior Overpower window and hunter pet teaching are Classic only")
    {
        CHECK(retail.EnforcesCombatResurrectionLimit());
        CHECK(forever.AllowsReleaseDuringEncounter());
        CHECK_FALSE(retail.AllowsReleaseDuringEncounter());
        CHECK(forever.RangedShotsUseAmmo());
        CHECK_FALSE(retail.RangedShotsUseAmmo());
        CHECK(forever.WarriorComboPointIsOverpowerWindow());
        CHECK_FALSE(retail.WarriorComboPointIsOverpowerWindow());
        CHECK(forever.HunterPetsTeachWildSpells());
        CHECK_FALSE(retail.HunterPetsTeachWildSpells());
    }

    SECTION("fork casting, cooldown, profession and aura fixes are forever only")
    {
        CHECK(forever.EncounterResetEndsEncounter());
        CHECK_FALSE(retail.EncounterResetEndsEncounter());
        CHECK(forever.CasterStatesCheckedIndependently());
        CHECK_FALSE(retail.CasterStatesCheckedIndependently());
        CHECK(forever.TrapSpellsSkipRangeCheck());
        CHECK_FALSE(retail.TrapSpellsSkipRangeCheck());
        CHECK(forever.ChargePathLimitedByRealLength());
        CHECK_FALSE(retail.ChargePathLimitedByRealLength());
        CHECK(forever.OnHoldCooldownAlwaysReplaced());
        CHECK_FALSE(retail.OnHoldCooldownAlwaysReplaced());
        CHECK(forever.EmptyPickPocketSendsLootError());
        CHECK_FALSE(retail.EmptyPickPocketSendsLootError());
        CHECK(forever.SkinningIgnoresMissingContentTuning());
        CHECK_FALSE(retail.SkinningIgnoresMissingContentTuning());
        CHECK(forever.DispelImmunityMatchesDispelMask());
        CHECK_FALSE(retail.DispelImmunityMatchesDispelMask());
        CHECK(forever.UncrittableTicksIgnoreCritTaken());
        CHECK_FALSE(retail.UncrittableTicksIgnoreCritTaken());
    }

    SECTION("threat, landing interrupts and diminishing returns")
    {
        CHECK(forever.NoInitialThreatSpellsThreaten());
        CHECK_FALSE(retail.NoInitialThreatSpellsThreaten());
        CHECK(forever.GroundInterruptSparesNewAuras());
        CHECK_FALSE(retail.GroundInterruptSparesNewAuras());
        CHECK(forever.DiminishingResetMs() == 15000);
        CHECK(retail.DiminishingResetMs() == 18000);
    }
}

TEST_CASE("Melee rules: damage rounding, attack power, speed bonuses", "[Ruleset]")
{
    ForeverMeleeRules const forever;
    RetailMeleeRules const retail;

    SECTION("melee damage rounds (forever) or truncates (retail), never below 0")
    {
        CHECK(forever.RoundMeleeDamage(10.5f) == 11);
        CHECK(forever.RoundMeleeDamage(10.4f) == 10);
        CHECK(retail.RoundMeleeDamage(10.9f) == 10);
        CHECK(forever.RoundMeleeDamage(-3.0f) == 0);
        CHECK(retail.RoundMeleeDamage(-3.0f) == 0);
    }

    SECTION("an equal weapon damage range rolls that damage")
    {
        CHECK(forever.RollWeaponDamage(7.0f, 7.0f) == 7);
        CHECK(retail.RollWeaponDamage(7.0f, 7.0f) == 7);
        uint32 const rolled = forever.RollWeaponDamage(1.2f, 1.6f);
        CHECK((rolled == 1 || rolled == 2));
    }

    SECTION("14 (forever) or 3.5 (retail) attack power per damage per second")
    {
        CHECK(forever.AttackPowerPerDps() == 14.0f);
        CHECK(retail.AttackPowerPerDps() == 3.5f);
    }

    SECTION("the main speed aura multiplies the stacking bonus (forever) or adds to it (retail)")
    {
        CHECK(forever.CombineSpeedBonuses(60.0f, 7.12f, 0.0f) == Catch::Approx(1.0712f * 1.6f));
        CHECK(retail.CombineSpeedBonuses(60.0f, 7.0f, 0.0f) == Catch::Approx(1.67f));
        CHECK(forever.CombineSpeedBonuses(0.0f, 0.0f, 40.0f) == Catch::Approx(1.4f));
        CHECK(retail.CombineSpeedBonuses(0.0f, 0.0f, 40.0f) == Catch::Approx(1.4f));
    }

    SECTION("defensive state lasts 5 s (forever) or 4 s (retail)")
    {
        CHECK(forever.DefensiveStateDuration() == 5000);
        CHECK(retail.DefensiveStateDuration() == 4000);
    }

    SECTION("melee range and target selection fixes are forever only")
    {
        CHECK(forever.ReactiveTimerKeepsDefensiveState());
        CHECK_FALSE(retail.ReactiveTimerKeepsDefensiveState());
        CHECK(forever.MeleeRangeHeightFromBodies());
        CHECK_FALSE(retail.MeleeRangeHeightFromBodies());
        CHECK(forever.NearbyTargetsMustBeAttackable());
        CHECK_FALSE(retail.NearbyTargetsMustBeAttackable());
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
        // Forever: multiplier = 1 + Reinforce points / 100, positive points are less loss (25 Nov 2026 hotfix)
        CHECK(forever.DurabilityLossPct(1.0, 1.0f) == 1.0);
        CHECK(forever.DurabilityLossPct(1.0, 1.25f) == 0.75);
        CHECK(forever.DurabilityLossPct(1.0, 0.5f) == 1.5);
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
        CHECK(forever.LowLevelTalentResetOnlyWhenNeeded());
        CHECK_FALSE(retail.LowLevelTalentResetOnlyWhenNeeded());
        CHECK_FALSE(forever.CanLearnSpell(403196));
        CHECK(retail.CanLearnSpell(403196));
        CHECK(retail.GetBattlegroundMarks(489) == nullptr);
        REQUIRE(forever.GetBattlegroundMarks(489) != nullptr);
        CHECK(forever.GetBattlegroundMarks(489)->Win == 24951);
    }

    SECTION("fishing catch chance")
    {
        int32 chance = 0;
        CHECK(forever.IsFishCaught(100, 100, 5, chance));
        CHECK(chance == 5);
        CHECK_FALSE(forever.IsFishCaught(100, 100, 6, chance));
        CHECK_FALSE(forever.IsFishCaught(99, 100, 1, chance));
        CHECK(chance == 4);
        CHECK(retail.IsFishCaught(100, 100, 100, chance));
        CHECK(chance == 100);
        CHECK(retail.IsFishCaught(50, 100, 25, chance));
        CHECK(chance == 25);
        CHECK_FALSE(retail.IsFishCaught(50, 100, 26, chance));
        CHECK(retail.IsFishCaught(1, 100, 1, chance));
        CHECK(chance == 1);
    }

    SECTION("group, world and fishing switches")
    {
        CHECK(forever.PartyKillXpIsPersonal());
        CHECK_FALSE(retail.PartyKillXpIsPersonal());
        CHECK(forever.BattlegroundKillsGiveHonor());
        CHECK_FALSE(retail.BattlegroundKillsGiveHonor());
        CHECK(forever.LearnedSkillStartsAtOne());
        CHECK_FALSE(retail.LearnedSkillStartsAtOne());
        CHECK(forever.GossipHelloCreditsTalkTo());
        CHECK_FALSE(retail.GossipHelloCreditsTalkTo());
        CHECK(forever.UiMapListsOnlyClassicQuests());
        CHECK_FALSE(retail.UiMapListsOnlyClassicQuests());
        CHECK_FALSE(forever.FishingNeedsAreaContentTuning());
        CHECK(retail.FishingNeedsAreaContentTuning());
        CHECK(forever.FishingSkillUpOnCatchOnly());
        CHECK_FALSE(retail.FishingSkillUpOnCatchOnly());
        CHECK_FALSE(forever.FishingPoolAlwaysCatches());
        CHECK(retail.FishingPoolAlwaysCatches());
        CHECK(forever.FailedFishingCastLosesFish());
        CHECK_FALSE(retail.FailedFishingCastLosesFish());
        CHECK(forever.FishEscapeEndsFishing());
        CHECK_FALSE(retail.FishEscapeEndsFishing());
        CHECK(forever.MailAttachmentsAlwaysDelayed());
        CHECK_FALSE(retail.MailAttachmentsAlwaysDelayed());
        CHECK(forever.BankTabsAfterFirstUnlockBagSlots());
        CHECK_FALSE(retail.BankTabsAfterFirstUnlockBagSlots());
        CHECK_FALSE(retail.SharedCorpseLoot());
        CHECK_FALSE(forever.MeetingStonesSummon());
        CHECK(retail.MeetingStonesSummon());
        CHECK(forever.RecentInstanceIgnoresResetSchedule());
        CHECK_FALSE(retail.RecentInstanceIgnoresResetSchedule());
        CHECK_FALSE(forever.EncounterBlocksDungeonEntry());
        CHECK(retail.EncounterBlocksDungeonEntry());
        CHECK_FALSE(retail.MountIndoorsRules());
        CHECK(forever.ExplorationLevelWithoutContentTuning());
        CHECK_FALSE(retail.ExplorationLevelWithoutContentTuning());
        CHECK(forever.BreathTimerMs() == 60000);
        CHECK(retail.BreathTimerMs() == 180000);
        CHECK(forever.ConditionedGossipTextWins());
        CHECK_FALSE(retail.ConditionedGossipTextWins());
        CHECK(forever.ClassTrainerHidesOtherClasses());
        CHECK_FALSE(retail.ClassTrainerHidesOtherClasses());
        CHECK(forever.UnownedTrapUsesFullRadius());
        CHECK_FALSE(retail.UnownedTrapUsesFullRadius());
        CHECK(forever.ChestsOpenSeveralTimes());
        CHECK_FALSE(retail.ChestsOpenSeveralTimes());
        CHECK(forever.KillXpMeasuresEachGroupAlone());
        CHECK_FALSE(retail.KillXpMeasuresEachGroupAlone());
        CHECK(forever.VendorOptionNeedsItems());
        CHECK_FALSE(retail.VendorOptionNeedsItems());
        CHECK(forever.GossipOptionCastsItemSpell());
        CHECK_FALSE(retail.GossipOptionCastsItemSpell());
        CHECK(forever.QuestChestsOfferQuestStarters());
        CHECK_FALSE(retail.QuestChestsOfferQuestStarters());
        CHECK(forever.FishingUnknownAreaDespawnsBobber());
        CHECK_FALSE(retail.FishingUnknownAreaDespawnsBobber());
        CHECK(forever.LearnedFormSpellAppliesInForm());
        CHECK_FALSE(retail.LearnedFormSpellAppliesInForm());
        CHECK(forever.PrimaryProfessionSlotPerSkill());
        CHECK_FALSE(retail.PrimaryProfessionSlotPerSkill());
        CHECK(forever.PrimaryProfessionsWithoutRaceClassInfo());
        CHECK_FALSE(retail.PrimaryProfessionsWithoutRaceClassInfo());
        CHECK(forever.TeachingSpellFitsByTaughtSpells());
        CHECK_FALSE(retail.TeachingSpellFitsByTaughtSpells());
        CHECK(forever.QuestMoneyObjectiveSpentOnTurnIn());
        CHECK_FALSE(retail.QuestMoneyObjectiveSpentOnTurnIn());
        CHECK(forever.QuestSourceItemGivenWhenMissing());
        CHECK_FALSE(retail.QuestSourceItemGivenWhenMissing());
        CHECK(forever.TrapPlayerCastBySelf());
        CHECK_FALSE(retail.TrapPlayerCastBySelf());
        CHECK(forever.ChestShowsLootToLaterOpeners());
        CHECK_FALSE(retail.ChestShowsLootToLaterOpeners());
        CHECK(forever.ControlZoneCaptureTimeCapped());
        CHECK_FALSE(retail.ControlZoneCaptureTimeCapped());
        CHECK(forever.FreeForAllLootCountsUnlootedItems());
        CHECK_FALSE(retail.FreeForAllLootCountsUnlootedItems());
        CHECK(forever.StartsWithoutFlightPaths());
        CHECK_FALSE(retail.StartsWithoutFlightPaths());
        CHECK_FALSE(retail.DungeonCarryBlocksKillXp());
        CHECK_FALSE(retail.InstanceAttunementIgnored());
        CHECK(retail.QuestLogSize() == MAX_QUEST_LOG_SIZE);
    }

    SECTION("fork trainer, party, instance, battleground and world PvP behaviour is forever only")
    {
        CHECK(forever.TrainerBuyAcceptsGossipTrainer());
        CHECK_FALSE(retail.TrainerBuyAcceptsGossipTrainer());
        CHECK(forever.ClassTrainerTeachesOwnClassOnly());
        CHECK_FALSE(retail.ClassTrainerTeachesOwnClassOnly());
        CHECK(forever.BindingGivesHearthstone());
        CHECK_FALSE(retail.BindingGivesHearthstone());
        CHECK(forever.PartyLeaderSetsLootMethod());
        CHECK_FALSE(retail.PartyLeaderSetsLootMethod());
        CHECK(forever.PartyFromRaidResetsSubGroups());
        CHECK_FALSE(retail.PartyFromRaidResetsSubGroups());
        CHECK(forever.SavedPlayerOverridesGroupInstanceOwner());
        CHECK_FALSE(retail.SavedPlayerOverridesGroupInstanceOwner());
        CHECK(forever.AccountSecuredGivesBagSlots());
        CHECK_FALSE(retail.AccountSecuredGivesBagSlots());
        CHECK(forever.FallingOutOfWorldReturnsToGraveyard());
        CHECK_FALSE(retail.FallingOutOfWorldReturnsToGraveyard());
        CHECK(forever.OpenWorldPlayerKillsGiveHonor());
        CHECK_FALSE(retail.OpenWorldPlayerKillsGiveHonor());
        CHECK(forever.BattlegroundCountsPlayersInsideAsInvited());
        CHECK_FALSE(retail.BattlegroundCountsPlayersInsideAsInvited());
    }
}

TEST_CASE("Update fields: retail writes upstream's layout", "[Ruleset][UpdateFields]")
{
    SECTION("StablePetInfo create: Classic loyalty layout, retail upstream's Specialization layout")
    {
        UF::StablePetInfo pet;
        ByteBuffer classic, retail;
        pet.WriteCreate(classic, nullptr, nullptr);
        CHECK(SelectRuleset(RetailRulesetName));
        pet.WriteCreate(retail, nullptr, nullptr);
        REQUIRE(SelectRuleset(ForeverRulesetName));
        CHECK(classic.size() == 39);
        CHECK(retail.size() == 26);
    }

    SECTION("StablePetInfo mask: Classic bits are dropped, Specialization is upstream bit 8")
    {
        UF::StablePetInfo::Mask mask;
        mask.Set(0);
        mask.Set(9);
        CHECK_FALSE(UF::StablePetInfo::GetRetailMask(mask).IsAnySet());
        mask.Set(2);
        mask.Set(13);
        UF::StablePetInfo::RetailMask retail = UF::StablePetInfo::GetRetailMask(mask);
        CHECK(retail[0]);
        CHECK(retail[2]);
        CHECK(retail[8]);
    }

    SECTION("ActivePlayerData mask: bank bag slots 7..9, the key ring and NumStableSlots are dropped, later bits move down")
    {
        UF::ActivePlayerData::Mask mask;
        mask.Set(163);
        mask.Set(164 + 70);
        mask.Set(164 + 120);    // key ring slot
        mask.Set(134);
        mask.Set(437);
        CHECK_FALSE(UF::ActivePlayerData::GetRetailMask(mask).IsAnySet());
        mask.Set(164 + 72);
        mask.Set(308);          // RestInfo group
        UF::ActivePlayerData::RetailMask retail = UF::ActivePlayerData::GetRetailMask(mask);
        CHECK(retail[163]);
        CHECK(retail[164 + 69]);
        CHECK(retail[269]);
        CHECK_FALSE(retail[134]);
        CHECK(UF::ActivePlayerData::RetailInvSlotIndex(68) == 68);
        CHECK(UF::ActivePlayerData::RetailInvSlotIndex(69) == 72);
        CHECK(UF::ActivePlayerData::RetailInvSlotIndex(UF::ActivePlayerData::RetailInvSlotCount - 1) == 107);  // PLAYER_SLOT_END - 1
    }

    SECTION("UnitData mask: the Classic training points and combo target bits are dropped with their otherwise empty groups")
    {
        UF::UnitData::Mask mask;
        mask.Set(64);
        mask.Set(231);
        mask.Set(128);
        mask.Set(230);
        CHECK_FALSE(UF::UnitData::GetRetailMask(mask).IsAnySet());
        mask.Set(70);
        UF::UnitData::Mask retail = UF::UnitData::GetRetailMask(mask);
        CHECK(retail[64]);
        CHECK(retail[70]);
        CHECK_FALSE(retail[231]);
        CHECK_FALSE(retail[128]);
    }
}

TEST_CASE("Protocol packets: retail writes upstream's layout", "[Ruleset][Protocol]")
{
    SECTION("DuelWinner: Classic 24 bit terminated names, retail 6 bit lengths without terminators")
    {
        auto build = []()
        {
            WorldPackets::Duel::DuelWinner winner;
            winner.BeatenName = "Ab";
            winner.WinnerName = "C";
            winner.BeatenVirtualRealmAddress = 1;
            winner.WinnerVirtualRealmAddress = 2;
            WorldPacket const* data = winner.Write();
            return std::vector<uint8>(data->data(), data->data() + data->size());
        };

        std::vector<uint8> classic = build();
        CHECK(SelectRuleset(RetailRulesetName));
        std::vector<uint8> retail = build();
        REQUIRE(SelectRuleset(ForeverRulesetName));

        CHECK(classic.size() == 20);
        REQUIRE(retail.size() == 13);
        CHECK(retail[0] == 0x08);
        CHECK(retail[1] == 0x10); // 000010 000001 0 + padding
        CHECK(retail[2] == 1);
        CHECK(retail[6] == 2);
        CHECK(retail[10] == 'A');
        CHECK(retail[11] == 'b');
        CHECK(retail[12] == 'C');
    }

    SECTION("SetActionButton: Classic uint16 index, retail uint8 index")
    {
        auto read = []()
        {
            WorldPacket packet(CMSG_SET_ACTION_BUTTON);
            packet << uint64(0x1234);
            packet << uint8(200);
            packet << uint8(1);
            WorldPackets::Spells::SetActionButton button(std::move(packet));
            button.Read();
            return std::pair<uint64, uint16>(button.Action, button.Index);
        };

        std::pair<uint64, uint16> classic = read();
        CHECK(SelectRuleset(RetailRulesetName));
        std::pair<uint64, uint16> retail = read();
        REQUIRE(SelectRuleset(ForeverRulesetName));

        CHECK(classic.first == 0x1234);
        CHECK(retail.first == 0x1234);
        CHECK(classic.second == 456);
        CHECK(retail.second == 200);
    }
}
