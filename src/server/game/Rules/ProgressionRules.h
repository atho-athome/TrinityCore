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

        // Levels and talents

        /// base health of the class at a level (stamina adds on top)
        virtual uint32 LevelBaseHealth(PlayerLevelInfo const& info) const = 0;
        /// the level below which a character has no talent points (and its talents are reset)
        virtual int32 FirstTalentLevel() const = 0;
        /// true if a talent reset also clears the purchased ranks of the active combat trait config
        virtual bool TalentResetClearsTraitConfig() const = 0;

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
        /// true if moving indoors dismounts a player
        virtual bool IndoorsDismounts() const = 0;

        // PvP

        /// true if honor gains are also credited as the Honor currency (CURRENCY_HONOR_CLASSIC)
        virtual bool HonorIsCurrency() const = 0;
        /// true if the PvP rank is the renown track of faction 2800 (rank points from battlegrounds, LifetimeMaxRank from its renown)
        virtual bool HasRenownPvPRank() const = 0;
        /// win and loss mark of honor spells of a battleground map, or nullptr: the marks then replace the completion honor
        struct BattlegroundMarks { uint32 Win; uint32 Lose; };
        virtual BattlegroundMarks const* GetBattlegroundMarks(uint32 mapId) const = 0;

        // Reputation and account progression

        /// true if a renown level's cost comes from the faction's RenownThresholdCurveID (it can differ per level)
        virtual bool RenownLevelCostCurve() const = 0;
        /// true if characters unlock the Legacy system (Classic 1.60 account progression)
        virtual bool HasLegacySystem() const = 0;
    };
}

#endif // TRINITYCORE_PROGRESSION_RULES_H
