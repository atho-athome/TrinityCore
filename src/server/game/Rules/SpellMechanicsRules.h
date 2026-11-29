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

#ifndef TRINITYCORE_SPELL_MECHANICS_RULES_H
#define TRINITYCORE_SPELL_MECHANICS_RULES_H

#include "Define.h"

class SpellInfo;
class Unit;
struct SpellPowerCost;

namespace Trinity::Rules
{
    /// Runtime spell behaviour: casting (Auto Shot, pushback, global cooldown), power costs and combo points, temporary enchants, pet
    /// food and spells, fishing, aura stacking and proc chances.
    /// Implementations: Rules/Forever/ForeverSpellMechanicsRules.cpp (Classic 1.60 rules) and Rules/Retail/RetailSpellMechanicsRules.cpp
    /// (upstream rules). Methods are const and keep no state: they are called from every map thread.
    class TC_GAME_API SpellMechanicsRules
    {
    public:
        virtual ~SpellMechanicsRules() = default;

        // Casting

        /// true: a player's Auto Shot (spell 75) needs half a second standing still before each shot, moving pauses it and a failed shot
        /// either waits or stops it (ClassicAutoShot.h); false: Auto Shot fires on the ranged swing timer alone
        virtual bool AutoShotHasWindup() const = 0;
        /// true: a player's wand Shoot (an auto repeat spell other than Auto Shot whose SpellInterrupts carry the Movement flag: 5019)
        /// needs half a second standing still before its first shot like Auto Shot, cannot be turned on while moving, and moving stops it
        /// (ClassicAutoShot.h); false: Shoot starts and keeps shooting while the caster moves
        virtual bool WandShootHasWindup() const = 0;
        /// true: stopping an auto repeat spell (Auto Shot, Shoot) lets a shot already in flight land; false: it is cancelled with the repeat
        virtual bool InFlightAutoRepeatShotLands() const = 0;
        /// true: only the first two damaging hits push back a cast or channel; false: every hit does
        virtual bool PushbackHasHitLimit() const = 0;
        /// percent by which a damaging hit's pushback of a cast (Spell::Delayed) or channel (Spell::DelayedChannel) shrinks; 100 or more:
        /// no pushback. modifiedBase is 100 after the caster's SpellModOp::ResistPushback mods were applied to it; the caster's
        /// SPELL_AURA_REDUCE_PUSHBACK auras are added here. May roll random numbers.
        virtual float PushbackReduction(Unit const* caster, float modifiedBase) const = 0;
        /// true: spell haste and SPELL_AURA_MOD_GLOBAL_COOLDOWN_BY_HASTE_REGEN shorten the global cooldown
        virtual bool GlobalCooldownScalesWithHaste() const = 0;
        /// true: SPELL_AURA_OVERRIDE_CLASS_SCRIPTS misc value 4327 (Loatheb's Corrupted Mind) makes the caster's healing spells fizzle
        virtual bool CorruptedMindFizzlesHeals() const = 0;
        /// true: SPELL_ATTR8_ENFORCE_IN_COMBAT_RESSURECTION_LIMIT spells and accepting a resurrection use the instance's combat resurrection
        /// charges during a boss encounter
        virtual bool EnforcesCombatResurrectionLimit() const = 0;
        /// true: a dead player may release the spirit during a boss encounter (InstanceEncounterAllowReleaseInProgress at its start)
        virtual bool AllowsReleaseDuringEncounter() const = 0;
        /// true if an encounter set back to NOT_STARTED while in progress also ends it (resurrections and releases work again)
        virtual bool EncounterResetEndsEncounter() const = 0;
        /// true if Spell::CheckCasterAuras checks stun, confuse, fear, silence and pacify each on its own, so an aura the spell may
        /// be cast under does not hide another state that forbids it; false: the first state found decides
        virtual bool CasterStatesCheckedIndependently() const = 0;
        /// true if a spell cast by a trap skips the range check
        virtual bool TrapSpellsSkipRangeCheck() const = 0;
        /// true if a charge's path is checked by its real length against the spell's range
        virtual bool ChargePathLimitedByRealLength() const = 0;
        /// true if a cooldown on hold (cooldown on event, e.g. Stealth) is always replaced by the real cooldown when the event comes,
        /// and ends when spell mods take the cooldown to zero
        virtual bool OnHoldCooldownAlwaysReplaced() const = 0;
        /// true if a SPELL_ATTR2_NO_INITIAL_THREAT spell threatens an unengaged creature too; false: it adds no threat until it is engaged
        virtual bool NoInitialThreatSpellsThreaten() const = 0;

        // Power costs and combo points

        /// true: a SPELL_ATTR1_DISCOUNT_POWER_ON_MISS ability whose target blocked pays its full cost (the block is a hit)
        virtual bool BlockedHitPaysFullPowerCost() const = 0;
        /// a SPELL_ATTR1_DISCOUNT_POWER_ON_MISS ability missed its target: adjusts the cost after SpellModOp::PowerCostOnMiss.
        /// Returns false if this power is not paid at all.
        virtual bool PaysPowerCostOnMiss(SpellPowerCost& cost) const = 0;
        /// true: a player's combo points are spent after the spell's effects ran (they read the points); false: when the cost is paid
        virtual bool SpendsComboPointsAfterEffects() const = 0;
        /// true: paying mana starts the five second rule and gaining mana does not; false: gaining power of a regen interrupting type does
        virtual bool OnlySpentManaStartsFiveSecondRule() const = 0;
        /// true: combo points belong to one target, building them on another starts over from zero (UnitData ClassicComboTarget)
        virtual bool ComboPointsBelongToOneTarget() const = 0;
        /// true if the threat of a rage (power) gain from this spell takes the threat modifiers
        virtual bool PowerGainThreatTakesModifiers(SpellInfo const* spellInfo) const = 0;
        /// true: a warrior's own combo point is the Overpower window: gaining it starts REACTIVE_OVERPOWER, which clears it when it runs out
        virtual bool WarriorComboPointIsOverpowerWindow() const = 0;

        // Items, enchants, pets, professions

        /// true: an ability that requires a shield (Shield Slam, Shield Bash) does not trigger the weapon's chance on hit spells and enchants
        virtual bool ShieldAbilitiesSkipWeaponProcs() const = 0;
        /// true: a temporary enchant (poisons, stones, oils, imbues) goes on an item of any level; false: not below the spell's base level
        virtual bool TemporaryEnchantsIgnoreItemLevel() const = 0;
        /// true: a temporary enchant without a duration lasts the spell's value in seconds, and a rogue poison takes its charges from the
        /// spell's dummy effect
        virtual bool TemporaryEnchantDurationAndChargesFromSpell() const = 0;
        /// true: teaching a pet a spell (warlock grimoires) checks the taught spell's level and the pet family's skill lines
        virtual bool PetSpellLearningChecksRankAndFamily() const = 0;
        /// seconds before the end of a fishing channel of the given duration (ms) after which no fish bites. Rolls random numbers.
        virtual int32 FishingBiteEndSeconds(int32 channelDurationMs) const = 0;
        /// true: bows, guns and crossbows need the ammo in the ammo slot and every shot uses one
        virtual bool RangedShotsUseAmmo() const = 0;
        /// true: a tamed beast keeps the abilities it had in the wild (Pet::LearnTameSpells), and a hunter pet using one of them may teach
        /// its hunter the Beast Training rank (Pet::CheckLearning)
        virtual bool HunterPetsTeachWildSpells() const = 0;
        /// true if Pick Pocket on pockets that rolled no item and no money sends the no loot error
        virtual bool EmptyPickPocketSendsLootError() const = 0;
        /// true if a creature without content tuning can still be skinned (expansion 0); the primary profession fallback without
        /// SkillRaceClassInfo is ProgressionRules::PrimaryProfessionsWithoutRaceClassInfo
        virtual bool SkinningIgnoresMissingContentTuning() const = 0;

        // Auras and procs

        /// passive spell Moonkin Form casts on the druid (0: none)
        virtual uint32 MoonkinFormPassiveSpell() const = 0;
        /// true: two ranks of one buff that are not chained through SkillLineAbility do not stack from the same caster
        virtual bool UnchainedRanksDoNotStack() const = 0;
        /// true: no extra attack proc while the extra attacks of another one are pending or running (except Reckoning)
        virtual bool ExtraAttackProcsBlockEachOther() const = 0;
        /// proc chance in percent of a procs-per-minute effect on an attack or cast of the given time in ms
        virtual float PPMChance(uint32 speedMs, float ppm) const = 0;
        /// true: a procs-per-minute row heard on a spell that is not a melee or ranged attack prices the chance on its cast time (at least 1.5 s)
        virtual bool PPMOnSpellsUsesCastTime() const = 0;
        /// true: a procs-per-minute chance on a hit taken uses the attacker's swing time, not the wearer's weapon
        virtual bool PPMOnHitTakenUsesAttackerSpeed() const = 0;
        /// true: a procs-per-minute row that hears damage-free spells rolls on them (melee ability: main hand speed, spell: cast time)
        virtual bool PPMOnNonDamageSpells() const = 0;
        /// true if a dispel immunity (SPELL_AURA_DISPEL_IMMUNITY, MECHANIC_IMMUNE_MASK effects) matches a spell by its dispel mask;
        /// false: only a spell of the same dispel type
        virtual bool DispelImmunityMatchesDispelMask() const = 0;
        /// true if a periodic tick that cannot crit gets no crit chance from the target's side either (SpellCritChanceTaken)
        virtual bool UncrittableTicksIgnoreCritTaken() const = 0;
        /// true if a landing (SpellAuraInterruptFlags2::Ground) spares auras applied in the last second
        virtual bool GroundInterruptSparesNewAuras() const = 0;
        /// milliseconds after the last diminished aura ends before diminishing returns reset
        virtual uint32 DiminishingResetMs() const = 0;
    };
}

#endif // TRINITYCORE_SPELL_MECHANICS_RULES_H
