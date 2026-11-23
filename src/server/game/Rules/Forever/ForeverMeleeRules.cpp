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

#include "ForeverMeleeRules.h"
#include "ClassicDaze.h"
#include "Creature.h"
#include "DB2Structure.h"
#include "Item.h"
#include "Player.h"
#include "Random.h"
#include "SpellInfo.h"
#include "Unit.h"

namespace Trinity::Rules
{
    // Classic 1.60: caster share and QualityModifier (EV-0097)
    void ForeverMeleeRules::WeaponDamage(Player const& player, Item const& item, float& minDamage, float& maxDamage) const
    {
        item.GetClassicWeaponDamage(&player, minDamage, maxDamage);
    }

    // Classic 1.60: no weapon based attack power (retail adds weapon dps * 6 to the attack power of abilities)
    int32 ForeverMeleeRules::WeaponBasedAttackPower(Player const& /*player*/, Item const& /*item*/, bool /*apply*/) const
    {
        return 0;
    }

    // Classic 1.60: the client data keeps the value in EffectPointsMin with no scaling points (Superior Striking +5,
    // sharpening stones, weightstones, scopes, Rockbiter); retail scaled enchants use EffectScalingPoints
    float ForeverMeleeRules::WeaponEnchantDamagePoints(SpellItemEnchantmentEntry const& enchantment, uint8 effectIndex) const
    {
        return enchantment.EffectScalingPoints[effectIndex] != 0.0f ? enchantment.EffectScalingPoints[effectIndex] : float(enchantment.EffectPointsMin[effectIndex]);
    }

    // Classic 1.60: roll inside the real range and round (truncating min and max took up to 1 damage off every hit: a level 1
    // creature doing 1.2 - 1.6 always hit for 1, then 0 after armor)
    uint32 ForeverMeleeRules::RollWeaponDamage(float minDamage, float maxDamage) const
    {
        return uint32(frand(minDamage, maxDamage) + 0.5f);
    }

    // Classic 1.60 (WoW Forever): in a form the normalized speed is the form's own swing time too (1 s Cat, 2.5 s Bear), not the held
    // weapon's normalization (a staff's 3.3 s) (wowsims/forever, MIT, sim/druid/forms.go NormalizedSwingSpeed)
    bool ForeverMeleeRules::FormSwingTimeIsNormalizedSpeed() const
    {
        return true;
    }

    // Classic 1.60: vanilla 14 attack power per 1 dps (also creatures)
    float ForeverMeleeRules::AttackPowerPerDps() const
    {
        return 14.0f;
    }

    // Classic 1.60: a hunter pet's mood (unhappy 75%, content 100%, happy 125%)
    bool ForeverMeleeRules::PetHappinessModifiesDamage() const
    {
        return true;
    }

    // Classic 1.60: a flat reduction (Force of Will, Stoneskin Totem, Gold-plated) takes at most half of the hit, one cap for every flat
    // amount on the target together; before, a hit smaller than the reduction did nothing (wowsims EV-0154, Warcraft Logs: a swing under
    // twice Force of Will's 51 lands at half). A flat bonus is not capped.
    bool ForeverMeleeRules::FlatDamageTakenReductionCappedAtHalf() const
    {
        return true;
    }

    // Classic 1.60: rounded, not truncated
    int32 ForeverMeleeRules::RoundMeleeDamage(float damage) const
    {
        return int32(std::max(damage, 0.0f) + 0.5f);
    }

    // Classic 1.60: weapon skill of the attacker, defense of the victim (not against players or critters)
    bool ForeverMeleeRules::GainsWeaponAndDefenseSkill() const
    {
        return true;
    }

    // Classic 1.60: the Riposte and Revenge window lasts as long as the client's Defensive State 5302 (5000 ms), not the stock 4 s
    uint32 ForeverMeleeRules::DefensiveStateDuration() const
    {
        return 5000;
    }

    // Counterattack needs the hunter parry state
    bool ForeverMeleeRules::ParryGivesHunterState(Unit const& victim) const
    {
        return victim.GetClass() == CLASS_HUNTER;
    }

    // Classic 1.60: an aura that gives the state (1310726 Expose Prey) keeps it after the reactive timer
    bool ForeverMeleeRules::AuraKeepsDefensiveState() const
    {
        return true;
    }

    // Classic 1.60 (WoW Forever): throwing an explosive (dynamite, bombs, grenades: trade goods, explosives) does not hold the swing; a swing
    // due during the 1 s cast lands in it as a plain white swing. Six Forever throws by meleeing players had one land inside the cast, and
    // none of 271 swings inside an explosive's cast in Classic Era logs was a queued Heroic Strike or Cleave, so the cast drops the queued
    // attack (wowsims/forever, MIT, docs/evidence EV-0088).
    bool ForeverMeleeRules::SwingsThroughExplosiveCast() const
    {
        return true;
    }

    // Classic 1.60 (vanilla, VMaNGOS EffectAddExtraAttacks): extra attacks already pending are not added to
    bool ForeverMeleeRules::PendingExtraAttacksBlockNew() const
    {
        return true;
    }

    // Classic 1.60 (vanilla): 20% base, less below level 30, 0.2% per point of attacker skill over the victim's real defense
    float ForeverMeleeRules::DazeChance(Unit const& attacker, Unit const& victim) const
    {
        return ClassicDaze::Chance(uint8(victim.GetLevelForTarget(&attacker)), int32(attacker.GetMaxSkillValueForLevel(&victim)),
            victim.GetClassicDefenseSkill(&attacker));
    }

    // Classic 1.60 (WoW Forever): druid Enrage 5229's rage, the instant part and every tick, threatens with the threat modifiers (the bear forms'
    // +115%): about 21.5 threat a 2 rage tick in Bear Form, 2 x 5 x 2.15 (wowsims/forever, MIT, docs/evidence EV-0037). Other rage gains
    // (Blood Frenzy, Shifting Power) stay unscaled (EV-0035).
    bool ForeverMeleeRules::EnergizeThreatTakesModifiers(SpellInfo const* spellInfo) const
    {
        return spellInfo && spellInfo->Id == 5229;
    }

    // Classic 1.60: the stacking speed auras multiply with each other and with the main speed aura, as before the upstream merge
    // (upstream a1845983e3 adds them all up: a 60% mount with +4% spurs and +3% carrot went from 171.4% to 167%, Sprint with the +8%
    // boot enchant from 183.6% to 178%). stack_bonus stays in percent: the product of the auras, minus 100.
    float ForeverMeleeRules::StackingSpeedBonus(Unit const& unit, AuraType auraType) const
    {
        return (unit.GetTotalAuraMultiplier(auraType) - 1.0f) * 100.0f;
    }

    // Classic 1.60 Legacy perk The Quick and the Dead 1225500: movement speed while dead (ghost)
    int32 ForeverMeleeRules::GhostSpeedBonusPct(Player const& player) const
    {
        return player.GetClassicLegacyPerkAmount(1225500, EFFECT_0);
    }

    // Classic 1.60: the larger bonus times the main speed aura, see StackingSpeedBonus
    float ForeverMeleeRules::CombineSpeedBonuses(float mainSpeedMod, float stackBonus, float nonStackBonus) const
    {
        float speed = 1.0f + std::max(nonStackBonus, stackBonus) / 100.0f;
        if (mainSpeedMod)
            AddPct(speed, mainSpeedMod);
        return speed;
    }

    // Classic 1.60: creature_template.speed_run scales run, swim and flight speed of every creature, pets and minions included,
    // as before the upstream merge (upstream a1845983e3 applies it to run speed only and not to player pets: the warlock
    // minions and hunter pets, speed_run 1.14286, fell from 8 to 7 yd/s behind the mobs they chase, swimming mobs slowed down)
    void ForeverMeleeRules::ApplyCreatureSpeedRate(Unit const& unit, UnitMoveType moveType, float& speed, float& baseSpeedRate) const
    {
        if (moveType != MOVE_RUN_BACK && unit.GetTypeId() == TYPEID_UNIT)
            speed *= unit.ToCreature()->GetCreatureTemplate()->speed_run;

        if (unit.GetTypeId() == TYPEID_UNIT && !unit.GetOwnerGUID().IsPlayer() && !unit.IsHunterPet())
            baseSpeedRate = unit.ToCreature()->GetCreatureTemplate()->speed_run;
    }

    // Classic 1.60: the limit caps the speed before slows and the pet catch-up, as before the upstream merge (upstream
    // clamps at the end, after the slow, so a slowed flag carrier ran faster than before)
    bool ForeverMeleeRules::SpeedLimitCapsBeforeSlows() const
    {
        return true;
    }
}
