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

#ifndef TRINITYCORE_FOREVER_PROGRESSION_RULES_H
#define TRINITYCORE_FOREVER_PROGRESSION_RULES_H

#include "ProgressionRules.h"

namespace Trinity::Rules
{
    /// Classic 1.60 (WoW Forever) progression rules.
    class TC_GAME_API ForeverProgressionRules : public ProgressionRules
    {
    public:
        uint8 GrayLevel(uint8 playerLevel) const override;
        uint8 ZeroDifference(uint8 playerLevel) const override;
        uint32 KillBaseGain(uint8 playerLevel, uint8 mobLevel) const override;
        void ApplyCreatureKillXpMods(Player const& player, Creature const& creature, uint32& gain, float& xpMod) const override;
        bool BlocksDungeonCarry(uint8 maxPartyLevel, uint8 victimLevel) const override;

        uint32 QuestXp(Player const& player, uint32 questLevel, uint32 xp, float xpMultiplier, int32 expansion) const override;
        bool QuestReputationSkipsOtherSide() const override;
        bool ExplorationLevelWithoutContentTuning() const override;

        uint32 LevelBaseHealth(PlayerLevelInfo const& info) const override;
        int32 FirstTalentLevel() const override;
        bool TalentResetClearsTraitConfig() const override;
        bool LowLevelTalentResetOnlyWhenNeeded() const override;

        bool ProfessionChildLinesMirrorParent() const override;
        void GatherSkillRanks(uint32 redLevel, GameObjectTemplate const* goInfo, uint32& yellowLevel, uint32& greenLevel, uint32& grayLevel) const override;
        bool LockpickingIsGathering() const override;
        int32 FishingSkillUpChance(uint32 skillValue, uint8& fishingSteps) const override;
        bool AuraRaisesTradeskillChance() const override;
        bool RidingTeachesAllRaces() const override;
        bool CanLearnSpell(uint32 spellId) const override;
        bool SharedAbilityOpensSkillLines() const override;
        bool LearnedSpellOpensSkill(uint32 skillLine) const override;

        double DurabilityLossPct(double percent, float auraMultiplier) const override;
        bool IsSoulstoneAura(uint32 spellId) const override;
        int32 BreathTimerMs() const override;
        bool FallingOutOfWorldReturnsToGraveyard() const override;

        bool HonorIsCurrency() const override;
        bool HasRenownPvPRank() const override;
        BattlegroundMarks const* GetBattlegroundMarks(uint32 mapId) const override;
        bool OpenWorldPlayerKillsGiveHonor() const override;
        bool BattlegroundCountsPlayersInsideAsInvited() const override;

        bool RenownLevelCostCurve() const override;
        bool HasLegacySystem() const override;

        bool PartyKillXpIsPersonal() const override;
        bool BattlegroundKillsGiveHonor() const override;
        bool KillXpMeasuresEachGroupAlone() const override;
        bool DungeonCarryBlocksKillXp() const override;

        bool LearnedSkillStartsAtOne() const override;
        bool GossipHelloCreditsTalkTo() const override;
        bool UiMapListsOnlyClassicQuests() const override;
        bool FishingNeedsAreaContentTuning() const override;
        bool FishingSkillUpOnCatchOnly() const override;
        bool IsFishCaught(int32 playerSkill, int32 areaSkill, int32 roll, int32& chance) const override;
        bool FishingPoolAlwaysCatches() const override;
        bool FailedFishingCastLosesFish() const override;
        bool FishEscapeEndsFishing() const override;
        bool ConditionedGossipTextWins() const override;
        bool ClassTrainerHidesOtherClasses() const override;
        bool VendorOptionNeedsItems() const override;
        bool GossipOptionCastsItemSpell() const override;
        bool QuestChestsOfferQuestStarters() const override;
        bool FishingUnknownAreaDespawnsBobber() const override;
        bool LearnedFormSpellAppliesInForm() const override;
        bool PrimaryProfessionSlotPerSkill() const override;
        bool PrimaryProfessionsWithoutRaceClassInfo() const override;
        bool TeachingSpellFitsByTaughtSpells() const override;
        uint32 QuestLogSize() const override;
        bool QuestMoneyObjectiveSpentOnTurnIn() const override;
        bool QuestSourceItemGivenWhenMissing() const override;
        bool TrainerBuyAcceptsGossipTrainer() const override;
        bool ClassTrainerTeachesOwnClassOnly() const override;

        bool MailAttachmentsAlwaysDelayed() const override;
        bool BankTabsAfterFirstUnlockBagSlots() const override;
        bool SharedCorpseLoot() const override;
        bool MeetingStonesSummon() const override;
        bool RecentInstanceIgnoresResetSchedule() const override;
        bool EncounterBlocksDungeonEntry() const override;
        bool MountIndoorsRules() const override;
        bool WadingIsNotSwimming() const override;
        bool KillAnyCreatureCompletesCriteria() const override;
        bool ExplorationXpAuraScalesXp() const override;
        bool UnownedTrapUsesFullRadius() const override;
        bool ChestsOpenSeveralTimes() const override;
        bool TrapPlayerCastBySelf() const override;
        bool ChestShowsLootToLaterOpeners() const override;
        bool ChestOpenGivesQuestObjectiveCredit() const override;
        bool ControlZoneCaptureTimeCapped() const override;
        bool FreeForAllLootCountsUnlootedItems() const override;
        bool InstanceAttunementIgnored() const override;
        bool StartsWithoutFlightPaths() const override;
        bool BindingGivesHearthstone() const override;
        bool PartyLeaderSetsLootMethod() const override;
        bool PartyFromRaidResetsSubGroups() const override;
        bool SavedPlayerOverridesGroupInstanceOwner() const override;
        bool AccountSecuredGivesBagSlots() const override;
    };
}

#endif // TRINITYCORE_FOREVER_PROGRESSION_RULES_H
