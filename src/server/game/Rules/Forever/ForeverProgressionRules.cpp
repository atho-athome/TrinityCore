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

#include "ForeverProgressionRules.h"
#include "Creature.h"
#include "Formulas.h"
#include "GameObjectData.h"
#include "Map.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "SharedDefines.h"
#include "SpellMgr.h"
#include "World.h"
#include <algorithm>
#include <cmath>

namespace Trinity::Rules
{
    // Classic 1.60 (vanilla, VMaNGOS Formulas.h): gray at level 5 and below, L - 5 - L / 10 up to 39, then L - 1 - L / 5
    // (level 60: 47 and below is gray)
    uint8 ForeverProgressionRules::GrayLevel(uint8 pl_level) const
    {
        uint8 level;

        if (pl_level <= 5)
            level = 0;
        else if (pl_level <= 39)
            level = pl_level - 5 - pl_level / 10;
        else
            level = pl_level - 1 - pl_level / 5;

        return level;
    }

    uint8 ForeverProgressionRules::ZeroDifference(uint8 pl_level) const
    {
        uint8 diff;

        if (pl_level < 8)                               // Classic 1.60 (vanilla): 5 below level 8 (retail: below 4)
            diff = 5;
        else if (pl_level < 10)
            diff = 6;
        else if (pl_level < 12)
            diff = 7;
        else if (pl_level < 16)
            diff = 8;
        else if (pl_level < 20)
            diff = 9;
        else if (pl_level < 30)
            diff = 11;
        else if (pl_level < 40)
            diff = 12;
        else if (pl_level < 45)
            diff = 13;
        else if (pl_level < 50)
            diff = 14;
        else if (pl_level < 55)
            diff = 15;
        else if (pl_level < 60)
            diff = 16;
        else
            diff = 17;

        return diff;
    }

    uint32 ForeverProgressionRules::KillBaseGain(uint8 pl_level, uint8 mob_level) const
    {
        uint32 baseGain;

        // Classic 1.60 (vanilla, VMaNGOS Formulas.h): mobs of the player's level or higher give the player's base (5 * level + 45)
        // * (1 + 0.05 * diff, at most 4); lower mobs give (ZD + mob - player) / ZD of the player's base.
        // Classic.ForeverKillXp: lower mobs give it of the LOWER MOB's own base instead. The Azeroth project (Sakhwoow/WoWForever,
        // GPL-2) reports that 97 of 146 official Forever sniffed kills match this and 57 the vanilla one; the kills are not published.
        // forever-bugs #138 matches it exactly (player 10, mob 5, rested: 40 = 2 * 70 * 2/7, vanilla 54) and Blizzard called it intended.
        float const playerBase = pl_level * 5.0f + 45.0f;
        float const lowerMobBase = sWorld->getBoolConfig(CONFIG_CLASSIC_FOREVER_KILL_XP) ? mob_level * 5.0f + 45.0f : playerBase;
        if (mob_level >= pl_level)
        {
            uint8 nLevelDiff = mob_level - pl_level;
            if (nLevelDiff > 4)
                nLevelDiff = 4;

            baseGain = uint32(round(playerBase * (1 + 0.05f * nLevelDiff)));
        }
        else
        {
            uint8 gray_level = Trinity::XP::GetGrayLevel(pl_level);
            if (mob_level > gray_level)
            {
                uint8 ZD = Trinity::XP::GetZeroDifference(pl_level);
                baseGain = uint32(round(lowerMobBase * (ZD + mob_level - pl_level) / float(ZD)));
            }
            else
                baseGain = 0;
        }

        return baseGain;
    }

    void ForeverProgressionRules::ApplyCreatureKillXpMods(Player const& /*player*/, Creature const& creature, uint32& /*gain*/, float& xpMod) const
    {
        // Classic 1.60: no retail "lower expansion creature" 10% xp rule: every vanilla creature is expansion 0,
        // so it cut all kill xp from level 30 on

        if (creature.IsElite())
        {
            // Classic 1.60 (vanilla, VMaNGOS): elites give 2.5x in 5 player dungeons, 2x elsewhere (raids included)
            if (creature.GetMap()->IsNonRaidDungeon())
                xpMod *= 2.5f;
            else
                xpMod *= 2.0f;
        }

        // Classic 1.60: kill experience in 5 player dungeons (Rate.XP.DungeonKill), as a share of the Classic Era value
        // this formula gives. Blizzard (Kaivax, November 10 2026): the November 8 hotfix "took dungeon kill XP from 40%
        // of the values in Classic Era to 60%", so the default is 0.6
        if (creature.GetMap()->IsNonRaidDungeon())
            xpMod *= sWorld->getRate(RATE_XP_DUNGEON_KILL);
    }

    // Classic 1.60 (WoW Forever hotfixes of November 13 and 14 2026): nobody in a party gets kill experience in a 5 player dungeon
    // while its highest level member is more than 12 levels above the enemy, so a level 60 can't carry low characters through a
    // dungeon for experience (a level 60 still blocks a level 47 enemy, not a level 48 one). Open world and raids are not affected.
    bool ForeverProgressionRules::BlocksDungeonCarry(uint8 maxPartyLevel, uint8 victimLevel) const
    {
        static constexpr uint8 DungeonCarryLevelGap = 12;
        return maxPartyLevel > victimLevel + DungeonCarryLevelGap;
    }

    uint32 ForeverProgressionRules::QuestXp(Player const& player, uint32 questLevel, uint32 xp, float xpMultiplier, int32 /*expansion*/) const
    {
        // WoW Forever 1.60 (ForeverDB quest pages "Seen at several levels", 3644 quests): full XP up to
        // 5 levels above the quest, then 80% (+6) and 60% (+7), and never less than 50% from +8 on (452 captures at +8 and above
        // fit 0.5, none fits vanilla's 0.4 / 0.2 / 0.1). The product is rounded half up to steps of 5 (up to 100), 10 (up to
        // 500), 25 (up to 1000) and 50 above, which reproduces all 2670 confirmed ForeverDB base values (vanilla rounded up).
        int32 levelsAbove = int32(player.GetLevel()) - int32(questLevel);
        double factor = levelsAbove <= 5 ? 1.0 : levelsAbove == 6 ? 0.8 : levelsAbove == 7 ? 0.6 : 0.5;
        double raw = double(xp) * xpMultiplier * factor;
        double step = raw <= 100.0 ? 5.0 : raw <= 500.0 ? 10.0 : raw <= 1000.0 ? 25.0 : 50.0;
        return uint32(std::floor(raw / step + 0.5) * step);
    }

    // Classic 1.60: the Zephras quests reward both the Windshapers (Horde) and the High Order (Alliance); the official beta only
    // raised the player's side (sniff 70205: a Horde player got the Windshapers' +50s only)
    bool ForeverProgressionRules::QuestReputationSkipsOtherSide() const
    {
        return true;
    }

    // Classic 1.60: AreaTable has no ContentTuningID, the area level is ExplorationLevel; an area without a level gives 0 experience
    // (sniffs of the official beta: level 6 area 55 XP, level 0 area 0)
    bool ForeverProgressionRules::ExplorationLevelWithoutContentTuning() const
    {
        return true;
    }

    // Classic 1.60 (vanilla): class base health per level (retail: 0, all health from stamina)
    uint32 ForeverProgressionRules::LevelBaseHealth(PlayerLevelInfo const& info) const
    {
        return info.baseHealth;
    }

    // Classic 1.60: the first talent point comes at level 10, not at 15 as on retail
    int32 ForeverProgressionRules::FirstTalentLevel() const
    {
        return MIN_SPECIALIZATION_LEVEL;
    }

    // Classic 1.60: talents are a trait config (C_ClassTalents)
    bool ForeverProgressionRules::TalentResetClearsTraitConfig() const
    {
        return true;
    }

    bool ForeverProgressionRules::LowLevelTalentResetOnlyWhenNeeded() const
    {
        return true;
    }

    // Classic 1.60: profession child lines (e.g. First Aid 129 -> 2942) copy the profession, skill-ups go to the profession itself
    bool ForeverProgressionRules::ProfessionChildLinesMirrorParent() const
    {
        return true;
    }

    void ForeverProgressionRules::GatherSkillRanks(uint32 redLevel, GameObjectTemplate const* goInfo, uint32& yellowLevel, uint32& greenLevel, uint32& grayLevel) const
    {
        // Classic 1.60 (vanilla, VMaNGOS UpdateGatherSkill): yellow 25, green 50, gray 100 points above the required skill
        // (retail 30 / 60 / 90)
        yellowLevel = redLevel + 25;
        greenLevel = redLevel + 50;
        grayLevel = redLevel + 100;

        // The object's own trivial skill range (gameobject_template Data23 / Data24 of a chest) is the one its tooltip is coloured with
        // (2026_11_12_00); the green rank lies half way, as on the tooltip. Without the range the classic ranks above stay as they are.
        if (goInfo)
        {
            if (goInfo->GetTrivialSkillLow() || goInfo->GetTrivialSkillHigh())
            {
                if (goInfo->GetTrivialSkillLow())
                    yellowLevel = goInfo->GetTrivialSkillLow();

                if (goInfo->GetTrivialSkillHigh())
                    grayLevel = goInfo->GetTrivialSkillHigh();

                greenLevel = (yellowLevel + grayLevel) / 2;
            }
        }
    }

    // Classic 1.60 (vanilla, VMaNGOS): picking a lock raises Lockpicking like a gathering skill
    bool ForeverProgressionRules::LockpickingIsGathering() const
    {
        return true;
    }

    int32 ForeverProgressionRules::FishingSkillUpChance(uint32 skillValue, uint8& /*fishingSteps*/) const
    {
        // Classic 1.60 (vanilla, VMaNGOS UpdateFishingSkill): called on a catch only; 100% below 75 skill, then 2500 / (skill - 50)%
        // (the retail step counter is not used)
        int32 chance = skillValue < 75 ? 100 : int32(2500 / (skillValue - 50));
        return chance * 10;
    }

    // Classic 1.60 Legacy perk Working Overtime 1225451: higher chance of a skill increase from any primary, secondary or class-based
    // tradeskill (aura 657, percent of the chance)
    bool ForeverProgressionRules::AuraRaisesTradeskillChance() const
    {
        return true;
    }

    // Classic 1.60: Riding teaches every race's riding spell (Horse Riding, Mechanostrider Piloting... dummies under skill 762):
    // the mount items require that spell (ItemSparse.RequiredAbility), and any race may use any mount here (MountCapability hotfix)
    bool ForeverProgressionRules::RidingTeachesAllRaces() const
    {
        return true;
    }

    bool ForeverProgressionRules::CanLearnSpell(uint32 spellId) const
    {
        // Classic 1.60: Devastate 403196 is only the damage that Sunder Armor triggers with the Rune of Devastate (the client marks it
        // never learned). Keep it out of the spellbook, also for characters that already have it saved, so it never sits on a bar.
        return spellId != 403196;
    }

    // Classic 1.60: a spell listed under several skill lines is one ability those lines share, so learning it does not open
    // the lines the player lacks. Languages 1293657 sits under Common 98 and Orcish 109 (AutomaticCharLevel in both): every
    // character learns it from its own language and was then given the other faction's language at 1/300 through
    // SkillRaceClassInfo 49 (Orcish for Alliance) or 41 (Common for Horde), both Availability 0. On the official realm
    // those lines show 0/0 (70938 login sniffs, 18 and 19 Nov 2026). The other such spells are pet abilities.
    bool ForeverProgressionRules::SharedAbilityOpensSkillLines() const
    {
        return false;
    }

    // Classic 1.60: a weapon spell taught by a weapon master (Two-Handed Maces 199, Two-Handed Axes 197 for a shaman) opens its
    // weapon skill when the race and class may have it. These spells carry no skill effect and those skills are not given at
    // creation, so the spell was in the spellbook but the weapon could not be equipped ("you don't know how to use it").
    // Pick Lock 1804 is the same for Lockpicking 633: no skill effect, and its SkillRaceClassInfo 601 has Availability 0, so
    // rogues had Pick Lock but no Lockpicking ("insufficient skill" on every lock).
    // Beast Training 5149 is the same for its skill line 261 (SkillRaceClassInfo 32, hunters, Availability 0): hunters had
    // the spell but not the skill, so the client refused to open the Beast Training window.
    bool ForeverProgressionRules::LearnedSpellOpensSkill(uint32 skillLine) const
    {
        return IsWeaponSkill(skillLine) || skillLine == SKILL_LOCKPICKING || skillLine == SKILL_BEAST_TRAINING;
    }

    // Classic 1.60 Legacy talent Reinforce 1225497 ("You take 20% less durability loss when you die") is the only aura 338 in the
    // 71139 client. Its rank points come from TraitDefinition 141628 (the one TraitNodeEntry 136865 links), curve 97574:
    // +8/+16/+24/+32/+40 per rank, and positive points are LESS loss (hotfix 2025-11-25: 8/16/24/32/40%). The old unlinked
    // definition 135523 had -8..-40. Multiplying by the multiplier (1 + points/100) made the talent raise the loss.
    double ForeverProgressionRules::DurabilityLossPct(double percent, float auraMultiplier) const
    {
        double reduction = double(auraMultiplier) - 1.0;   // points / 100 (only Reinforce carries aura 338)
        percent *= std::clamp(1.0 - reduction, 0.0, 2.0);
        return percent;
    }

    // Classic 1.60 (VMaNGOS Player.cpp): the passive ranks 20707, 20762..20765. The retail family flag (0x1000000) is not on them; the client
    // data has 0x4000000 in the second mask, so the flag check never matched and a Soulstone never resurrected.
    bool ForeverProgressionRules::IsSoulstoneAura(uint32 dummyId) const
    {
        return dummyId == 20707 || (dummyId >= 20762 && dummyId <= 20765);
    }

    // Classic 1.60 (vanilla, Classic Era): 1 minute of breath; 3 minutes came with patch 3.0.2. The Forever client's Undead
    // Underwater Breathing 5227 is still "300% longer than normal", the vanilla 4 minutes.
    int32 ForeverProgressionRules::BreathTimerMs() const
    {
        return MINUTE * IN_MILLISECONDS;
    }

    // Classic 1.60: a player who falls below the map is put back at the graveyard, alive
    bool ForeverProgressionRules::FallingOutOfWorldReturnsToGraveyard() const
    {
        return true;
    }

    // Classic 1.60: honor is the Honor currency (1792). The PvP quartermasters (Lady Palanseer 12792, Brave Stonehide
    // 12793, Sergeant Thunderhorn 14581) price their goods in it through ItemExtendedCost (11575-11706: 1792 plus marks),
    // so honor that only fed the retail honor level bar could never be spent.
    bool ForeverProgressionRules::HonorIsCurrency() const
    {
        return true;
    }

    // Classic 1.60: PvP rank. The rank is the renown track of faction 2800 "PvP Rank Points" (renown currency 3473, rank 1 at 750
    // points ... rank 14 at 24750 in all, RenownThresholdCurveID 103650).
    bool ForeverProgressionRules::HasRenownPvPRank() const
    {
        return true;
    }

    // Classic 1.60: vanilla marks of honor (VMaNGOS battleground_template, patch 1.12) replace the retail random / holiday
    // battleground completion honor on the classic maps
    ProgressionRules::BattlegroundMarks const* ForeverProgressionRules::GetBattlegroundMarks(uint32 mapId) const
    {
        struct ClassicMarkSpells { uint32 MapId; BattlegroundMarks Marks; };
        static constexpr ClassicMarkSpells ClassicMarks[] =
        {
            { 30,  { 24955, 24954 } },                      // Alterac Valley Mark of Honor 20560
            { 489, { 24951, 24950 } },                      // Warsong Gulch Mark of Honor 20558
            { 529, { 24953, 24952 } }                       // Arathi Basin Mark of Honor 20559
        };
        BattlegroundMarks const* classicMarks = nullptr;
        for (ClassicMarkSpells const& marks : ClassicMarks)
            if (marks.MapId == mapId)
                classicMarks = &marks.Marks;
        return classicMarks;
    }

    // Classic 1.60: world PvP kills pay honor and count honorable kills
    bool ForeverProgressionRules::OpenWorldPlayerKillsGiveHonor() const
    {
        return true;
    }

    // Classic 1.60: players inside a battleground count as invited when its free slots are computed
    bool ForeverProgressionRules::BattlegroundCountsPlayersInsideAsInvited() const
    {
        return true;
    }

    // Classic 1.60: the PvP rank track (faction 2800 "PvP Rank Points", renown currency 3473) gives every rank its own cost in
    // RenownThresholdCurveID 103650 (rank 1 = 750, rank 2 = 900, ... rank 14 = 3000)
    bool ForeverProgressionRules::RenownLevelCostCurve() const
    {
        return true;
    }

    // Classic 1.60: the Legacy system (micro menu "Legacy") opens with renown level 1 of the Legacy reward track faction 2802
    bool ForeverProgressionRules::HasLegacySystem() const
    {
        return true;
    }

    // Classic 1.60 (Forever beta notes, October 8 2026): party kill XP depends only on the member's own level against the victim
    // (see KillRewarder::_RewardXP)
    bool ForeverProgressionRules::PartyKillXpIsPersonal() const
    {
        return true;
    }

    // A player victim is an honorable kill in a battleground too; Battleground.GiveXPForKills only decides the kill XP
    bool ForeverProgressionRules::BattlegroundKillsGiveHonor() const
    {
        return true;
    }

    // A second party on the tap list kept the first one's count, level sum and highest level (see KillRewarder::_InitGroupData)
    bool ForeverProgressionRules::KillXpMeasuresEachGroupAlone() const
    {
        return true;
    }

    // Classic 1.60 (WoW Forever hotfixes of November 13 and 14 2026): Classic.DungeonCarryXpBlock, no dungeon carries
    bool ForeverProgressionRules::DungeonCarryBlocksKillXp() const
    {
        return sWorld->getBoolConfig(CONFIG_CLASSIC_DUNGEON_CARRY_XP_BLOCK);
    }

    // Classic 1.60: vanilla trainers teach profession ranks (e.g. First Aid 3273) directly instead of casting them, so the skill
    // starts when the spell is learned; value 0 would mean "no skill" (Spell::EffectSkill uses at least 1 too)
    bool ForeverProgressionRules::LearnedSkillStartsAtOne() const
    {
        return true;
    }

    // Classic 1.60: "talk to" objectives are credited when the gossip opens (official beta sniff 70205: Find Valennia on the Road,
    // Making Our Move, The Turncoat... credit right after the hello), scripted creatures included
    bool ForeverProgressionRules::GossipHelloCreditsTalkTo() const
    {
        return true;
    }

    // Classic 1.60: the map lists come from retail data, most of their quests are later-expansion quests nobody gives in this world
    // (see WorldSession::HandleUiMapQuestLinesRequest)
    bool ForeverProgressionRules::UiMapListsOnlyClassicQuests() const
    {
        return true;
    }

    // Classic 1.60: many areas (Zephras Isle...) have no ContentTuning: Classic fishing, do not stop there without loot
    bool ForeverProgressionRules::FishingNeedsAreaContentTuning() const
    {
        return false;
    }

    // Classic 1.60 (vanilla, VMaNGOS): skill only rises on a catch
    bool ForeverProgressionRules::FishingSkillUpOnCatchOnly() const
    {
        return true;
    }

    // Classic 1.60 (vanilla, VMaNGOS): catch only with at least the zone skill, then (skill - zone skill + 5)%
    bool ForeverProgressionRules::IsFishCaught(int32 playerSkill, int32 areaSkill, int32 roll, int32& chance) const
    {
        chance = playerSkill - areaSkill + 5;
        return playerSkill >= areaSkill && chance >= roll;
    }

    // Classic 1.60 (vanilla, VMaNGOS): a fishing pool does not save a failed cast
    bool ForeverProgressionRules::FishingPoolAlwaysCatches() const
    {
        return false;
    }

    // Classic 1.60 (vanilla, VMaNGOS): a failed cast loses the fish (no junk)
    bool ForeverProgressionRules::FailedFishingCastLosesFish() const
    {
        return true;
    }

    // Classic 1.60: the fish got away, stop fishing (the channel lasts longer than the bobber)
    bool ForeverProgressionRules::FishEscapeEndsFishing() const
    {
        return true;
    }

    // Classic 1.60: a text whose conditions are met wins over an unconditioned one (vanilla content marks the special case with
    // conditions and leaves the default text without)
    bool ForeverProgressionRules::ConditionedGossipTextWins() const
    {
        return true;
    }

    // Classic 1.60: another class saw no train option at a class trainer, only the trainer's talk
    bool ForeverProgressionRules::ClassTrainerHidesOtherClasses() const
    {
        return true;
    }

    // Classic 1.60: a vendor without items for the player shows no vendor option
    bool ForeverProgressionRules::VendorOptionNeedsItems() const
    {
        return true;
    }

    // Classic 1.60: gossip options of the vanilla content cast their spell
    bool ForeverProgressionRules::GossipOptionCastsItemSpell() const
    {
        return true;
    }

    // Classic 1.60: quest starter items in chests show for players who can take the quest
    bool ForeverProgressionRules::QuestChestsOfferQuestStarters() const
    {
        return true;
    }

    // Classic 1.60: no loot, do not leave the bobber in the water
    bool ForeverProgressionRules::FishingUnknownAreaDespawnsBobber() const
    {
        return true;
    }

    // Classic 1.60: a form passive learned in the form applies without leaving it
    bool ForeverProgressionRules::LearnedFormSpellAppliesInForm() const
    {
        return true;
    }

    // Classic 1.60: vanilla profession ranks are separate spells of the same skill
    bool ForeverProgressionRules::PrimaryProfessionSlotPerSkill() const
    {
        return true;
    }

    // Classic 1.60: the classic profession skills have no SkillRaceClassInfo rows
    bool ForeverProgressionRules::PrimaryProfessionsWithoutRaceClassInfo() const
    {
        return true;
    }

    // Classic 1.60: vanilla trainer spells teach the rank through a learn effect
    bool ForeverProgressionRules::TeachingSpellFitsByTaughtSpells() const
    {
        return true;
    }

    // Quests.LogSize
    uint32 ForeverProgressionRules::QuestLogSize() const
    {
        return std::min<uint32>(sWorld->getIntConfig(CONFIG_QUEST_LOG_SIZE), MAX_QUEST_LOG_SIZE);
    }

    // Classic 1.60: vanilla quests that ask for money take it on turn-in
    bool ForeverProgressionRules::QuestMoneyObjectiveSpentOnTurnIn() const
    {
        return true;
    }

    // Classic 1.60: a second accept does not hand out a second source item
    bool ForeverProgressionRules::QuestSourceItemGivenWhenMissing() const
    {
        return true;
    }

    // Classic 1.60: trainers without the trainer flag open their list through a gossip trainer option (Player::OnGossipSelect)
    bool ForeverProgressionRules::TrainerBuyAcceptsGossipTrainer() const
    {
        return true;
    }

    // Classic 1.60: a class trainer teaches its own class only (Dual Wield 674 is fit for a shaman by the client data)
    bool ForeverProgressionRules::ClassTrainerTeachesOwnClassOnly() const
    {
        return true;
    }

    // Classic 1.60 (vanilla, VMaNGOS): mail carrying items or money arrives after the delivery delay (one hour) whoever it is sent
    // to, also between your own characters and guild members; text-only mail arrives instantly
    bool ForeverProgressionRules::MailAttachmentsAlwaysDelayed() const
    {
        return true;
    }

    // Classic 1.60 (official sniff 70170): only the first character tab comes with the tab bag (the bank's own slots); every later
    // purchase unlocks a bank bag slot for one of the player's bags (8 of them, slots 64..71)
    bool ForeverProgressionRules::BankTabsAfterFirstUnlockBagSlots() const
    {
        return true;
    }

    // Classic 1.60 (vanilla): Loot.SharedEncounterLoot - a grouped kill leaves one shared corpse under the group's loot method and
    // new groups start on group loot
    bool ForeverProgressionRules::SharedCorpseLoot() const
    {
        return sWorld->getBoolConfig(CONFIG_LOOT_SHARED_ENCOUNTER_LOOT);
    }

    // Classic 1.60 (WoW Forever): meeting stones don't summon; Blizzard ruled summoning stones out ("easy quick access to teleports
    // shrink the world"). A warlock's Ritual of Summoning is the only summon. The Wrath summoning spell 59782 is not in the Forever
    // client either.
    bool ForeverProgressionRules::MeetingStonesSummon() const
    {
        return false;
    }

    // Classic 1.60: vanilla keeps the same instance until it resets even without a boss kill lock, but Classic MapDifficulty rows
    // have a reset schedule - always reuse the recent instance
    bool ForeverProgressionRules::RecentInstanceIgnoresResetSchedule() const
    {
        return true;
    }

    // Classic 1.60: an encounter in progress blocks only raids, as before upstream 4d6cf62d84 extended it to dungeons
    bool ForeverProgressionRules::EncounterBlocksDungeonEntry() const
    {
        return false;
    }

    // Classic.MountIndoorsRules: the mount spells of the client data do not carry SPELL_ATTR0_ONLY_OUTDOORS
    bool ForeverProgressionRules::MountIndoorsRules() const
    {
        return sWorld->getBoolConfig(CONFIG_CLASSIC_MOUNT_INDOORS_RULES);
    }

    // Vanilla object data (VMaNGOS) reads the field as a radius: the Rookery Egg (175124) hatches a whelp at 3 yards, not 1.5. Owned
    // (player-summoned) traps keep the halving, their templates come from the client data.
    bool ForeverProgressionRules::UnownedTrapUsesFullRadius() const
    {
        return true;
    }

    // Classic 1.60: mining veins can be looted several times (copper veins 2-4) before they despawn: vanilla chest data 4/5 are
    // minSuccessOpens and maxSuccessOpens, where retail has restock counts that are not used for chests
    bool ForeverProgressionRules::ChestsOpenSeveralTimes() const
    {
        return true;
    }

    // Classic 1.60: vanilla traps with playerCast are cast by the player who walks in
    bool ForeverProgressionRules::TrapPlayerCastBySelf() const
    {
        return true;
    }

    // Classic 1.60: a shared chest also gives later openers their own quest items
    bool ForeverProgressionRules::ChestShowsLootToLaterOpeners() const
    {
        return true;
    }

    // WoW Forever: quests such as 95322 "Get the Goods" (Bloodsail Trunk 639870, a type 3 chest without loot) have a GAMEOBJECT objective
    // on a chest; opening it counts for that objective
    bool ForeverProgressionRules::ChestOpenGivesQuestObjectiveCredit() const
    {
        return true;
    }

    // the capture time stays between the zone's min and max time
    bool ForeverProgressionRules::ControlZoneCaptureTimeCapped() const
    {
        return true;
    }

    // a free for all item still to loot keeps the loot open for the player
    bool ForeverProgressionRules::FreeForAllLootCountsUnlootedItems() const
    {
        return true;
    }

    // Instance.IgnoreAttunement
    bool ForeverProgressionRules::InstanceAttunementIgnored() const
    {
        return sWorld->getBoolConfig(CONFIG_INSTANCE_IGNORE_ATTUNEMENT);
    }

    // Classic 1.60 (WoW Forever): flight points are found by visiting their flight masters (see PlayerTaxi::InitTaxiNodesForLevel)
    bool ForeverProgressionRules::StartsWithoutFlightPaths() const
    {
        return true;
    }

    // Classic 1.60: binding at an inn hands out a Hearthstone when the player has none
    bool ForeverProgressionRules::BindingGivesHearthstone() const
    {
        return true;
    }

    // Classic 1.60: the leader chooses the loot method (free for all, round robin, master loot, group loot, need before greed)
    bool ForeverProgressionRules::PartyLeaderSetsLootMethod() const
    {
        return true;
    }

    // Classic 1.60: a party has one sub group, so party auras, totems and party spells reach every member after the raid is back to a party
    bool ForeverProgressionRules::PartyFromRaidResetsSubGroups() const
    {
        return true;
    }

    // Classic 1.60: a player saved to an instance is not sent to a fresh one because the group's recent owner (a companion) holds no save
    bool ForeverProgressionRules::SavedPlayerOverridesGroupInstanceOwner() const
    {
        return true;
    }

    // Classic 1.60: a secured account (authenticator, or everyone with Classic.SecuredBagSlotsForAll) gets the extra bag slots
    bool ForeverProgressionRules::AccountSecuredGivesBagSlots() const
    {
        return true;
    }

    // Classic 1.60: water up to the knees is not water for a mount; only swim depth counts (Unit::IsSwimmingOrSubmerged)
    bool ForeverProgressionRules::WadingIsNotSwimming() const
    {
        return true;
    }

    bool ForeverProgressionRules::KillAnyCreatureCompletesCriteria() const
    {
        return true;
    }

    bool ForeverProgressionRules::ExplorationXpAuraScalesXp() const
    {
        return true;
    }
}
