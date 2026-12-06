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

#ifndef TRINITYCORE_PROGRESSION_RULES_H
#define TRINITYCORE_PROGRESSION_RULES_H

#include "Define.h"

class Creature;
class Player;
struct GameObjectTemplate;
struct PlayerLevelInfo;

namespace Trinity::Rules
{
    /// Character progression: kill and quest experience (Trinity::XP, Quest::XPValue), level up, talents, profession and gathering
    /// skill-ups, death penalties, honor and PvP rank, reputation.
    /// Implementations: Rules/Forever/ForeverProgressionRules.cpp (Classic 1.60 rules) and Rules/Retail/RetailProgressionRules.cpp (upstream rules).
    /// Methods are const and keep no state: they are called from every map thread.
    class TC_GAME_API ProgressionRules
    {
    public:
        virtual ~ProgressionRules() = default;

        // Kill experience

        /// highest mob level that is gray (gives no experience) to a player of this level, before the script hook
        virtual uint8 GrayLevel(uint8 playerLevel) const = 0;
        /// level difference below the player at which a mob gives no experience, before the script hook
        virtual uint8 ZeroDifference(uint8 playerLevel) const = 0;
        /// base experience of a kill, before Rate.XP and the minimum scaled XP ratio
        virtual uint32 KillBaseGain(uint8 playerLevel, uint8 mobLevel) const = 0;
        /// creature dependent kill experience: may change the base gain and multiplies xpMod (elites, dungeons, expansion)
        virtual void ApplyCreatureKillXpMods(Player const& player, Creature const& creature, uint32& gain, float& xpMod) const = 0;
        /// true if a party whose highest level member is maxPartyLevel gets no kill experience from a victimLevel enemy in a 5 player dungeon
        virtual bool BlocksDungeonCarry(uint8 maxPartyLevel, uint8 victimLevel) const = 0;

        // Quests

        /// quest experience for the player from the quest level's table value (already scaled by ContentTuning), before the minimum
        /// scaled XP ratio
        virtual uint32 QuestXp(Player const& player, uint32 questLevel, uint32 xp, float xpMultiplier, int32 expansion) const = 0;
        /// true if a quest's reputation rewards skip the factions of the other side (hidden and at war by default)
        virtual bool QuestReputationSkipsOtherSide() const = 0;
        /// true if an area without ContentTuning takes its exploration experience level from AreaTable ExplorationLevel (an area of
        /// level 0 or less gives none); false: such areas give no exploration experience
        virtual bool ExplorationLevelWithoutContentTuning() const = 0;

        // Levels and talents

        /// base health of the class at a level (stamina adds on top)
        virtual uint32 LevelBaseHealth(PlayerLevelInfo const& info) const = 0;
        /// the level below which a character has no talent points (and its talents are reset)
        virtual int32 FirstTalentLevel() const = 0;
        /// true if a talent reset also clears the purchased ranks of the active combat trait config
        virtual bool TalentResetClearsTraitConfig() const = 0;
        /// true if a level gain below the first talent level resets the specialization only when it is not the class default and the
        /// talents only when some are spent (both dismiss the pet)
        virtual bool LowLevelTalentResetOnlyWhenNeeded() const = 0;

        // Skills and professions

        /// true if a profession's expansion child skill lines only mirror the profession and every skill-up goes to the profession itself
        virtual bool ProfessionChildLinesMirrorParent() const = 0;
        /// yellow, green and gray skill ranks of a gathering node that needs redLevel skill (goInfo: the gathered object, may be null)
        virtual void GatherSkillRanks(uint32 redLevel, GameObjectTemplate const* goInfo, uint32& yellowLevel, uint32& greenLevel, uint32& grayLevel) const = 0;
        /// true if picking a lock raises Lockpicking like a gathering skill
        virtual bool LockpickingIsGathering() const = 0;
        /// chance (in tenths of a percent) of a fishing skill-up from one catch, 0 = none; fishingSteps is the player's saved step counter
        virtual int32 FishingSkillUpChance(uint32 skillValue, uint8& fishingSteps) const = 0;
        /// true if aura 657 raises the chance of tradeskill skill-ups (Classic Legacy perk Working Overtime)
        virtual bool AuraRaisesTradeskillChance() const = 0;
        /// true if the Riding skill teaches the riding spells of every race
        virtual bool RidingTeachesAllRaces() const = 0;
        /// false if this spell must never be in the spellbook
        virtual bool CanLearnSpell(uint32 spellId) const = 0;
        /// true if an automatic ability listed under several skill lines still opens the skill lines the player lacks
        virtual bool SharedAbilityOpensSkillLines() const = 0;
        /// true if learning a spell of this skill line (weapon, Lockpicking, Beast Training) opens the skill itself
        virtual bool LearnedSpellOpensSkill(uint32 skillLine) const = 0;

        // Death

        /// durability loss percent after SPELL_AURA_MOD_DURABILITY_LOSS (auraMultiplier: the total aura multiplier)
        virtual double DurabilityLossPct(double percent, float auraMultiplier) const = 0;
        /// true if this dummy aura is a Soulstone that lets its owner resurrect himself (spell 3026)
        virtual bool IsSoulstoneAura(uint32 spellId) const = 0;
        /// breath timer under water in milliseconds, before SPELL_AURA_MOD_WATER_BREATHING
        virtual int32 BreathTimerMs() const = 0;
        /// true if a living player who falls below the map is sent to the graveyard alive; false: the fall to the void kills him
        virtual bool FallingOutOfWorldReturnsToGraveyard() const = 0;

        // PvP

        /// true if honor gains are also credited as the Honor currency (CURRENCY_HONOR_CLASSIC)
        virtual bool HonorIsCurrency() const = 0;
        /// true if the PvP rank is the renown track of faction 2800 (rank points from battlegrounds, LifetimeMaxRank from its renown)
        virtual bool HasRenownPvPRank() const = 0;
        /// win and loss mark of honor spells of a battleground map, or nullptr: the marks then replace the completion honor
        struct BattlegroundMarks { uint32 Win; uint32 Lose; };
        virtual BattlegroundMarks const* GetBattlegroundMarks(uint32 mapId) const = 0;
        /// true if killing a player outside a battleground pays honor and counts a honorable kill (KillRewarder)
        virtual bool OpenWorldPlayerKillsGiveHonor() const = 0;
        /// true if a battleground's free slots count the players inside as invited, so no team goes past its size or out of balance;
        /// false: only the pending invitations count
        virtual bool BattlegroundCountsPlayersInsideAsInvited() const = 0;

        // Reputation and account progression

        /// true if a renown level's cost comes from the faction's RenownThresholdCurveID (it can differ per level)
        virtual bool RenownLevelCostCurve() const = 0;
        /// true if characters unlock the Legacy system (Classic 1.60 account progression)
        virtual bool HasLegacySystem() const = 0;

        // Group kill rewards

        /// true if a party member's kill experience comes from their own level against the victim (their share of the group rate,
        /// nothing for a gray victim); false: the highest non-gray member's experience, halved when a member sees the victim as gray
        virtual bool PartyKillXpIsPersonal() const = 0;
        /// true if a player kill in a battleground also gives honor (Battleground.GiveXPForKills then only decides the kill
        /// experience); false: a battleground kill gives only experience and only with Battleground.GiveXPForKills
        virtual bool BattlegroundKillsGiveHonor() const = 0;
        /// true if every killer's group is measured on its own (member count, level sum, highest level); false: a second group on the
        /// tap list adds to the figures of the one before
        virtual bool KillXpMeasuresEachGroupAlone() const = 0;
        /// true if a party in a 5 player dungeon gets no kill experience while its highest level member in reward range is more than
        /// 12 levels above the enemy
        virtual bool DungeonCarryBlocksKillXp() const = 0;

        // Skills, quests and fishing

        /// true if learning a skill through a spell (trainer profession ranks) starts it at 1 when the spell gives no value
        virtual bool LearnedSkillStartsAtOne() const = 0;
        /// true if opening a creature's gossip credits its "talk to" quest objectives
        virtual bool GossipHelloCreditsTalkTo() const = 0;
        /// true if the world map quest lists offer only quests with Classic level data
        virtual bool UiMapListsOnlyClassicQuests() const = 0;
        /// true if fishing in an area without ContentTuning gives nothing (the cast ends without loot)
        virtual bool FishingNeedsAreaContentTuning() const = 0;
        /// true if fishing skill only rises on a catch; false: on every cast that hooks
        virtual bool FishingSkillUpOnCatchOnly() const = 0;
        /// true if a fishing cast catches (roll: 1..100) without a fishing pool; chance is set to the catch chance for the log
        virtual bool IsFishCaught(int32 playerSkill, int32 areaSkill, int32 roll, int32& chance) const = 0;
        /// true if a cast into a fishing pool always catches
        virtual bool FishingPoolAlwaysCatches() const = 0;
        /// true if a failed cast loses the fish (no loot); false: it gives junk loot
        virtual bool FailedFishingCastLosesFish() const = 0;
        /// true if a bobber that times out ends the fishing channel
        virtual bool FishEscapeEndsFishing() const = 0;
        /// true if a gossip text whose conditions are met wins over an unconditioned one of the same menu; false: the last matching text wins
        virtual bool ConditionedGossipTextWins() const = 0;
        /// true if a class trainer's gossip train option is hidden from players of another class (flip together with
        /// ClassTrainerTeachesOwnClassOnly)
        virtual bool ClassTrainerHidesOtherClasses() const = 0;
        /// true if a vendor gossip option is hidden while the vendor has no items for the player
        virtual bool VendorOptionNeedsItems() const = 0;
        /// true if selecting a gossip option whose spell creates an item (quest reports and the like) casts that spell on the player
        virtual bool GossipOptionCastsItemSpell() const = 0;
        /// true if loot counts a quest starter item as a quest drop for a player who can still take its quest (a quest chest like the
        /// Excavation Tools 665282 opens for them); false: only items of quests in the log
        virtual bool QuestChestsOfferQuestStarters() const = 0;
        /// true if a bobber in an area missing from AreaTable.db2 (no fishing loot) despawns at once instead of staying in the water
        virtual bool FishingUnknownAreaDespawnsBobber() const = 0;
        /// true if learning a hidden form spell (shapeshift passive) while in that form applies it at once
        virtual bool LearnedFormSpellAppliesInForm() const = 0;
        /// true if learning another first rank of a primary profession the player already counts takes no second profession slot
        virtual bool PrimaryProfessionSlotPerSkill() const = 0;
        /// true if primary professions without SkillRaceClassInfo still count as professions (tier caps, class and race fit)
        virtual bool PrimaryProfessionsWithoutRaceClassInfo() const = 0;
        /// true if a spell without skill line abilities of its own (a trainer spell that only teaches others) fits a class and race only
        /// when every spell it teaches fits; false: it always fits
        virtual bool TeachingSpellFitsByTaughtSpells() const = 0;
        /// how many quest log slots a player can use (at most MAX_QUEST_LOG_SIZE)
        virtual uint32 QuestLogSize() const = 0;
        /// true if a quest's money objective is taken from the player when the quest is turned in
        virtual bool QuestMoneyObjectiveSpentOnTurnIn() const = 0;
        /// true if a quest started from its source item skips handing that item out only while the player holds it; false: always skips
        virtual bool QuestSourceItemGivenWhenMissing() const = 0;
        /// true if a trainer without UNIT_NPC_FLAG_TRAINER whose list was opened through a gossip trainer option takes the buy requests
        virtual bool TrainerBuyAcceptsGossipTrainer() const = 0;
        /// true if a trainer teaches only the classes that own one of its class spells (Trainer::GetClassMask), also for a spell of a
        /// shared skill line; false: each spell is checked against the player's class and race alone
        /// (flip together with ClassTrainerHidesOtherClasses)
        virtual bool ClassTrainerTeachesOwnClassOnly() const = 0;

        // World: mail, bank, groups and instances

        /// true if mail with items or money is always delayed by Mail.DeliveryDelay; false: only to another account's characters
        /// outside the sender's guild
        virtual bool MailAttachmentsAlwaysDelayed() const = 0;
        /// true if every character bank tab after the first only unlocks a bank bag slot (no tab bag)
        virtual bool BankTabsAfterFirstUnlockBagSlots() const = 0;
        /// true if grouped kills leave one shared corpse under the group's loot method (new groups start on group loot)
        virtual bool SharedCorpseLoot() const = 0;
        /// true if a meeting stone summons the target (Summoning Stone Effect 59782); Ritual of Summoning stones always do
        virtual bool MeetingStonesSummon() const = 0;
        /// true if a dungeon whose difficulty has a reset schedule still reuses the recent instance without an instance lock
        virtual bool RecentInstanceIgnoresResetSchedule() const = 0;
        /// true if an encounter in progress blocks entering a 5 player dungeon (raids are always blocked)
        virtual bool EncounterBlocksDungeonEntry() const = 0;
        /// true if mounts are refused indoors and in closed battleground start areas, and moving there dismounts
        virtual bool MountIndoorsRules() const = 0;
        /// true if only swim depth counts as water for mounts and the in-water / above-water aura interrupts (wading keeps a ground mount);
        /// false: any liquid the unit stands in does
        virtual bool WadingIsNotSwimming() const = 0;
        // CriteriaType::KillAnyCreature counts as completed by itself
        virtual bool KillAnyCreatureCompletesCriteria() const = 0;
        // the exploration XP aura scales the XP (XP * mult) instead of adding to it (XP + XP * mult)
        virtual bool ExplorationXpAuraScalesXp() const = 0;
        /// true if a trap without an owner triggers at its full template radius; false: at half of it (owned traps always use half)
        virtual bool UnownedTrapUsesFullRadius() const = 0;
        /// true if a chest (mining vein) can be looted minRestock..maxRestock times (template fields 4/5, Rate.Mining.Amount) before
        /// it despawns
        virtual bool ChestsOpenSeveralTimes() const = 0;
        /// true if a trap with playerCast makes the unit that triggers it cast the trap spell on itself; false: the trap casts it
        virtual bool TrapPlayerCastBySelf() const = 0;
        /// true if a chest someone else opened first fills the quest and free for all items of a later opener who is not a looter yet
        virtual bool ChestShowsLootToLaterOpeners() const = 0;
        /// true if opening a chest (type 3) counts for the opener's quest objectives of type GAMEOBJECT on that entry, as using a
        /// goober does (with loot: group members at reward distance when the chest loot is created; without loot: each player's
        /// first use); false: only goobers give that credit
        virtual bool ChestOpenGivesQuestObjectiveCredit() const = 0;
        /// true if a control zone's capture time is computed in float and stops at minTime above maxSuperiority; false: the upstream
        /// linear formula (uint32 minTime - maxTime, extrapolated past maxSuperiority)
        virtual bool ControlZoneCaptureTimeCapped() const = 0;
        /// true if a loot has items for a player while one of their free for all items is not looted yet; false: while one
        /// of them is looted
        virtual bool FreeForAllLootCountsUnlootedItems() const = 0;
        /// true if entering an instance skips the attunement item and quest requirements
        virtual bool InstanceAttunementIgnored() const = 0;
        /// true if new characters know no flight points of their race (death knights keep theirs); false: the race start list
        virtual bool StartsWithoutFlightPaths() const = 0;
        /// true if binding at an innkeeper hands out a Hearthstone (6948) to a player who has none
        virtual bool BindingGivesHearthstone() const = 0;
        /// true if the party leader may change the loot method, master looter and threshold (CMSG_SET_LOOT_METHOD); false: it is ignored
        virtual bool PartyLeaderSetsLootMethod() const = 0;
        /// true if a raid converted back to a party puts every member back in the first sub group
        virtual bool PartyFromRaidResetsSubGroups() const = 0;
        /// true if a player saved to the map enters his own save when the group's recent instance owner holds none; false: the group's
        /// recent instance owner always decides
        virtual bool SavedPlayerOverridesGroupInstanceOwner() const = 0;
        /// true if logging in marks the account secured (an authenticator, or Classic.SecuredBagSlotsForAll) for the extra bag slots
        virtual bool AccountSecuredGivesBagSlots() const = 0;
    };
}

#endif // TRINITYCORE_PROGRESSION_RULES_H
