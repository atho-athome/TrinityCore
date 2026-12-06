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

#include "RetailProgressionRules.h"
#include "Creature.h"
#include "CreatureData.h"
#include "DB2Stores.h"
#include "Formulas.h"
#include "GameObjectData.h"
#include "GameTables.h"
#include "Map.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "SharedDefines.h"
#include "World.h"
#include "WorldSession.h"
#include <cmath>

namespace Trinity::Rules
{
    uint8 RetailProgressionRules::GrayLevel(uint8 pl_level) const
    {
        uint8 level;

        if (pl_level < 7)
            level = 0;
        else if (pl_level < 35)
        {
            uint8 count = 0;
            for (int i = 15; i <= pl_level; ++i)
                if (i % 5 == 0) ++count;

            level = (pl_level - 7) - (count - 1);
        }
        else
            level = pl_level - 10;

        return level;
    }

    uint8 RetailProgressionRules::ZeroDifference(uint8 pl_level) const
    {
        uint8 diff;

        if (pl_level < 4)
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

    uint32 RetailProgressionRules::KillBaseGain(uint8 pl_level, uint8 mob_level) const
    {
        uint32 baseGain;

        GtXpEntry const* xpPlayer = sXpGameTable.GetRow(pl_level);
        GtXpEntry const* xpMob = sXpGameTable.GetRow(mob_level);

        if (mob_level >= pl_level)
        {
            uint8 nLevelDiff = mob_level - pl_level;
            if (nLevelDiff > 4)
                nLevelDiff = 4;

            baseGain = uint32(round(xpPlayer->PerKill * (1 + 0.05f * nLevelDiff)));
        }
        else
        {
            uint8 gray_level = Trinity::XP::GetGrayLevel(pl_level);
            if (mob_level > gray_level)
            {
                uint8 ZD = Trinity::XP::GetZeroDifference(pl_level);
                baseGain = uint32(round(xpMob->PerKill * ((1 - ((pl_level - mob_level) / float(ZD))) * (xpMob->Divisor / xpPlayer->Divisor))));
            }
            else
                baseGain = 0;
        }

        return baseGain;
    }

    void RetailProgressionRules::ApplyCreatureKillXpMods(Player const& player, Creature const& creature, uint32& gain, float& xpMod) const
    {
        // Players get only 10% xp for killing creatures of lower expansion levels than himself
        if ((uint32(creature.GetCreatureDifficulty()->GetHealthScalingExpansion()) < GetExpansionForLevel(player.GetLevel())))
            gain = uint32(round(gain / 10.0f));

        if (creature.IsElite())
        {
            // Elites in instances have a 2.75x XP bonus instead of the regular 2x world bonus.
            if (creature.GetMap()->IsDungeon())
                xpMod *= 2.75f;
            else
                xpMod *= 2.0f;
        }
    }

    bool RetailProgressionRules::BlocksDungeonCarry(uint8 /*maxPartyLevel*/, uint8 /*victimLevel*/) const
    {
        return false;
    }

    uint32 RetailProgressionRules::QuestXp(Player const& player, uint32 questLevel, uint32 xp, float xpMultiplier, int32 expansion) const
    {
        int32 diffFactor = 2 * (questLevel - player.GetLevel()) + 12;
        if (diffFactor < 1)
            diffFactor = 1;
        else if (diffFactor > 10)
            diffFactor = 10;

        xp = diffFactor * xp * xpMultiplier / 10;
        if (player.GetLevel() >= GetMaxLevelForExpansion(CURRENT_EXPANSION - 1) && player.GetSession()->GetExpansion() == CURRENT_EXPANSION && expansion >= 0 && expansion < CURRENT_EXPANSION)
            xp = uint32(xp / 9.0f);

        xp = Quest::RoundXPValue(xp);
        return xp;
    }

    bool RetailProgressionRules::QuestReputationSkipsOtherSide() const
    {
        return false;
    }

    bool RetailProgressionRules::ExplorationLevelWithoutContentTuning() const
    {
        return false;
    }

    // all health comes from stamina
    uint32 RetailProgressionRules::LevelBaseHealth(PlayerLevelInfo const& /*info*/) const
    {
        return 0;
    }

    int32 RetailProgressionRules::FirstTalentLevel() const
    {
        return 15;
    }

    bool RetailProgressionRules::TalentResetClearsTraitConfig() const
    {
        return false;
    }

    bool RetailProgressionRules::LowLevelTalentResetOnlyWhenNeeded() const
    {
        return false;
    }

    bool RetailProgressionRules::ProfessionChildLinesMirrorParent() const
    {
        return false;
    }

    void RetailProgressionRules::GatherSkillRanks(uint32 redLevel, GameObjectTemplate const* goInfo, uint32& yellowLevel, uint32& greenLevel, uint32& grayLevel) const
    {
        uint32 baseSkillLevelStep = 30;
        yellowLevel = redLevel + baseSkillLevelStep;
        greenLevel = yellowLevel + baseSkillLevelStep;
        grayLevel = greenLevel + baseSkillLevelStep;

        if (goInfo)
        {
            if (goInfo->GetTrivialSkillLow())
                yellowLevel = goInfo->GetTrivialSkillLow();

            if (goInfo->GetTrivialSkillHigh())
                grayLevel = goInfo->GetTrivialSkillHigh();

            greenLevel = (yellowLevel + grayLevel) / 2;
        }
    }

    bool RetailProgressionRules::LockpickingIsGathering() const
    {
        return false;
    }

    namespace
    {
        uint8 GetFishingStepsNeededToLevelUp(uint32 SkillValue)
        {
            // These formulas are guessed to be as close as possible to how the skill difficulty curve for fishing was on Retail.
            if (SkillValue < 75)
                return 1;

            if (SkillValue <= 300)
                return SkillValue / 44;

            return SkillValue / 31;
        }
    }

    int32 RetailProgressionRules::FishingSkillUpChance(uint32 skillValue, uint8& fishingSteps) const
    {
        uint8 stepsNeededToLevelUp = GetFishingStepsNeededToLevelUp(skillValue);
        ++fishingSteps;

        if (fishingSteps >= stepsNeededToLevelUp)
        {
            fishingSteps = 0;
            return 100*10;
        }

        return 0;
    }

    bool RetailProgressionRules::AuraRaisesTradeskillChance() const
    {
        return false;
    }

    bool RetailProgressionRules::RidingTeachesAllRaces() const
    {
        return false;
    }

    bool RetailProgressionRules::CanLearnSpell(uint32 /*spellId*/) const
    {
        return true;
    }

    bool RetailProgressionRules::SharedAbilityOpensSkillLines() const
    {
        return true;
    }

    bool RetailProgressionRules::LearnedSpellOpensSkill(uint32 /*skillLine*/) const
    {
        return false;
    }

    double RetailProgressionRules::DurabilityLossPct(double percent, float auraMultiplier) const
    {
        percent /= auraMultiplier;
        return percent;
    }

    // retail Soulstone Resurrection is matched by its warlock family flag only
    bool RetailProgressionRules::IsSoulstoneAura(uint32 /*spellId*/) const
    {
        return false;
    }

    int32 RetailProgressionRules::BreathTimerMs() const
    {
        return 3 * MINUTE * IN_MILLISECONDS;
    }

    bool RetailProgressionRules::FallingOutOfWorldReturnsToGraveyard() const
    {
        return false;
    }

    bool RetailProgressionRules::HonorIsCurrency() const
    {
        return false;
    }

    bool RetailProgressionRules::HasRenownPvPRank() const
    {
        return false;
    }

    ProgressionRules::BattlegroundMarks const* RetailProgressionRules::GetBattlegroundMarks(uint32 /*mapId*/) const
    {
        return nullptr;
    }

    bool RetailProgressionRules::OpenWorldPlayerKillsGiveHonor() const
    {
        return false;
    }

    bool RetailProgressionRules::BattlegroundCountsPlayersInsideAsInvited() const
    {
        return false;
    }

    bool RetailProgressionRules::RenownLevelCostCurve() const
    {
        return false;
    }

    bool RetailProgressionRules::HasLegacySystem() const
    {
        return false;
    }

    bool RetailProgressionRules::PartyKillXpIsPersonal() const
    {
        return false;
    }

    bool RetailProgressionRules::BattlegroundKillsGiveHonor() const
    {
        return false;
    }

    // the figures of the groups before stay in the sums
    bool RetailProgressionRules::KillXpMeasuresEachGroupAlone() const
    {
        return false;
    }

    // no carry block
    bool RetailProgressionRules::DungeonCarryBlocksKillXp() const
    {
        return false;
    }

    bool RetailProgressionRules::LearnedSkillStartsAtOne() const
    {
        return false;
    }

    bool RetailProgressionRules::GossipHelloCreditsTalkTo() const
    {
        return false;
    }

    bool RetailProgressionRules::UiMapListsOnlyClassicQuests() const
    {
        return false;
    }

    bool RetailProgressionRules::FishingNeedsAreaContentTuning() const
    {
        return true;
    }

    bool RetailProgressionRules::FishingSkillUpOnCatchOnly() const
    {
        return false;
    }

    bool RetailProgressionRules::IsFishCaught(int32 playerSkill, int32 areaSkill, int32 roll, int32& chance) const
    {
        chance = 100;
        if (playerSkill < areaSkill)
        {
            chance = int32(pow((double)playerSkill / areaSkill, 2) * 100);
            if (chance < 1)
                chance = 1;
        }
        return chance >= roll;
    }

    bool RetailProgressionRules::FishingPoolAlwaysCatches() const
    {
        return true;
    }

    bool RetailProgressionRules::FailedFishingCastLosesFish() const
    {
        return false;
    }

    bool RetailProgressionRules::FishEscapeEndsFishing() const
    {
        return false;
    }

    // the last matching text wins
    bool RetailProgressionRules::ConditionedGossipTextWins() const
    {
        return false;
    }

    bool RetailProgressionRules::ClassTrainerHidesOtherClasses() const
    {
        return false;
    }

    bool RetailProgressionRules::VendorOptionNeedsItems() const
    {
        return false;
    }

    bool RetailProgressionRules::GossipOptionCastsItemSpell() const
    {
        return false;
    }

    bool RetailProgressionRules::QuestChestsOfferQuestStarters() const
    {
        return false;
    }

    bool RetailProgressionRules::FishingUnknownAreaDespawnsBobber() const
    {
        return false;
    }

    bool RetailProgressionRules::LearnedFormSpellAppliesInForm() const
    {
        return false;
    }

    bool RetailProgressionRules::PrimaryProfessionSlotPerSkill() const
    {
        return false;
    }

    bool RetailProgressionRules::PrimaryProfessionsWithoutRaceClassInfo() const
    {
        return false;
    }

    bool RetailProgressionRules::TeachingSpellFitsByTaughtSpells() const
    {
        return false;
    }

    // every slot
    uint32 RetailProgressionRules::QuestLogSize() const
    {
        return MAX_QUEST_LOG_SIZE;
    }

    bool RetailProgressionRules::QuestMoneyObjectiveSpentOnTurnIn() const
    {
        return false;
    }

    bool RetailProgressionRules::QuestSourceItemGivenWhenMissing() const
    {
        return false;
    }

    bool RetailProgressionRules::TrainerBuyAcceptsGossipTrainer() const
    {
        return false;
    }

    bool RetailProgressionRules::ClassTrainerTeachesOwnClassOnly() const
    {
        return false;
    }

    bool RetailProgressionRules::MailAttachmentsAlwaysDelayed() const
    {
        return false;
    }

    bool RetailProgressionRules::BankTabsAfterFirstUnlockBagSlots() const
    {
        return false;
    }

    bool RetailProgressionRules::SharedCorpseLoot() const
    {
        return false;
    }

    bool RetailProgressionRules::MeetingStonesSummon() const
    {
        return true;
    }

    bool RetailProgressionRules::RecentInstanceIgnoresResetSchedule() const
    {
        return false;
    }

    bool RetailProgressionRules::EncounterBlocksDungeonEntry() const
    {
        return true;
    }

    bool RetailProgressionRules::MountIndoorsRules() const
    {
        return false;
    }

    // the template radius is halved for every trap
    bool RetailProgressionRules::UnownedTrapUsesFullRadius() const
    {
        return false;
    }

    bool RetailProgressionRules::ChestsOpenSeveralTimes() const
    {
        return false;
    }

    bool RetailProgressionRules::TrapPlayerCastBySelf() const
    {
        return false;
    }

    bool RetailProgressionRules::ChestShowsLootToLaterOpeners() const
    {
        return false;
    }

    bool RetailProgressionRules::ChestOpenGivesQuestObjectiveCredit() const
    {
        return false;
    }

    bool RetailProgressionRules::ControlZoneCaptureTimeCapped() const
    {
        return false;
    }

    bool RetailProgressionRules::FreeForAllLootCountsUnlootedItems() const
    {
        return false;
    }

    // the requirements always apply
    bool RetailProgressionRules::InstanceAttunementIgnored() const
    {
        return false;
    }

    // the start list per race, class and level
    bool RetailProgressionRules::StartsWithoutFlightPaths() const
    {
        return false;
    }

    bool RetailProgressionRules::BindingGivesHearthstone() const
    {
        return false;
    }

    // the loot method cannot be changed
    bool RetailProgressionRules::PartyLeaderSetsLootMethod() const
    {
        return false;
    }

    bool RetailProgressionRules::PartyFromRaidResetsSubGroups() const
    {
        return false;
    }

    bool RetailProgressionRules::SavedPlayerOverridesGroupInstanceOwner() const
    {
        return false;
    }

    bool RetailProgressionRules::AccountSecuredGivesBagSlots() const
    {
        return false;
    }

    bool RetailProgressionRules::WadingIsNotSwimming() const
    {
        return false;
    }

    bool RetailProgressionRules::KillAnyCreatureCompletesCriteria() const
    {
        return false;
    }

    bool RetailProgressionRules::ExplorationXpAuraScalesXp() const
    {
        return false;
    }
}
