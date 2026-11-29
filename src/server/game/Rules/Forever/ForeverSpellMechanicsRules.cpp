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

#include "ForeverSpellMechanicsRules.h"
#include "Random.h"
#include "SharedDefines.h"
#include "SpellAuraDefines.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "Unit.h"
#include "Util.h"
#include "World.h"
#include <algorithm>

namespace Trinity::Rules
{
    bool ForeverSpellMechanicsRules::AutoShotHasWindup() const
    {
        return true;
    }

    bool ForeverSpellMechanicsRules::WandShootHasWindup() const
    {
        // Blizzard, WoW Forever beta notes (us.forums.blizzard.com/en/wow/raw/2360696/6): "Wands now require you to stand still for
        // 0.5 seconds before shooting, matching early versions of World of Warcraft." Kaivax, 23 Sep 2026 (t/2359185): the "0.5-second
        // cast time that precedes a Hunter's auto-shot or the use of a wand" was too short in beta, fix announced. The client data marks
        // Shoot 5019 as interrupted by movement (SpellInterrupts InterruptFlags 15), Auto Shot 75 not (1): moving stops the wand.
        return true;
    }

    bool ForeverSpellMechanicsRules::InFlightAutoRepeatShotLands() const
    {
        return true;
    }

    bool ForeverSpellMechanicsRules::PushbackHasHitLimit() const
    {
        // Classic 1.60 (vanilla, wowsims/forever): every damaging hit pushes the cast back 500 ms, with no cap on the number of hits (the
        // two-hit cap is a Wrath rule); the cast never goes back past its full cast time
        return false;
    }

    float ForeverSpellMechanicsRules::PushbackReduction(Unit const* caster, float modifiedBase) const
    {
        // Classic 1.60 (vanilla, as VMaNGOS/CMaNGOS Spell::Delayed and Spell::DelayedChannel): SpellModOp::ResistPushback and
        // SPELL_AURA_REDUCE_PUSHBACK are a chance that the hit costs no cast time at all, otherwise the full pushback applies. The
        // 71139 deDE tooltips say so for every talent with the mod (Brennende Seele, Verbesserte Kanalisierung, Zwielichtfokus,
        // Heilfokus, Naturfokus, Teufelskonzentration, Intensität, Spiritueller Fokus, Auge des Sturmes, Mond und Sterne: "Chance
        // von $s%, keine Zauberzeit ... zu verlieren", for channels too) and for Aura der Konzentration ("Chance ... ignorieren").
        // Only Erdschild says "... durch erlittenen Schaden um $s2% verringert": it stays a reduction of the delay. Eisige Adern also
        // says "verringert", but at 100 % a chance and a reduction are the same.
        auto isReduction = [](AuraEffect const* aurEff)
        {
            switch (aurEff->GetId())
            {
                case 974:                                   // Earth Shield
                case 408514:                                // Earth Shield (rune)
                    return true;
                default:
                    return false;
            }
        };

        float chance = modifiedBase - 100.0f + caster->GetTotalAuraModifier(SPELL_AURA_REDUCE_PUSHBACK,
            [&](AuraEffect const* aurEff) { return !isReduction(aurEff); });
        if (chance > 0.0f && roll_chance(chance))
            return 100.0f;

        return caster->GetTotalAuraModifier(SPELL_AURA_REDUCE_PUSHBACK, isReduction);
    }

    bool ForeverSpellMechanicsRules::GlobalCooldownScalesWithHaste() const
    {
        // Classic 1.60 (vanilla): the global cooldown is not shortened by spell haste or haste regen (retail scaled it down to 0.75 s)
        return false;
    }

    bool ForeverSpellMechanicsRules::CorruptedMindFizzlesHeals() const
    {
        return true;
    }

    bool ForeverSpellMechanicsRules::EnforcesCombatResurrectionLimit() const
    {
        // Classic 1.60 (vanilla) had no combat resurrection limit; the fork's Instance.CombatResurrectionLimit switches it on
        return sWorld->getBoolConfig(CONFIG_INSTANCE_COMBAT_RES_LIMIT);
    }

    bool ForeverSpellMechanicsRules::AllowsReleaseDuringEncounter() const
    {
        // Vanilla: a dead player can always release, boss fight or not.
        return true;
    }

    bool ForeverSpellMechanicsRules::EncounterResetEndsEncounter() const
    {
        return true;
    }

    bool ForeverSpellMechanicsRules::CasterStatesCheckedIndependently() const
    {
        return true;
    }

    bool ForeverSpellMechanicsRules::TrapSpellsSkipRangeCheck() const
    {
        return true;
    }

    bool ForeverSpellMechanicsRules::ChargePathLimitedByRealLength() const
    {
        return true;
    }

    bool ForeverSpellMechanicsRules::OnHoldCooldownAlwaysReplaced() const
    {
        return true;
    }

    // Classic 1.60: every threatening spell engages, also one flagged no initial threat
    bool ForeverSpellMechanicsRules::NoInitialThreatSpellsThreaten() const
    {
        return true;
    }

    bool ForeverSpellMechanicsRules::BlockedHitPaysFullPowerCost() const
    {
        // Classic 1.60: a blocked hit landed (partly blocked damage), it is no miss
        return true;
    }

    bool ForeverSpellMechanicsRules::PaysPowerCostOnMiss(SpellPowerCost& cost) const
    {
        // Classic 1.60 (WoW Forever): an ability flagged Discount Power On Miss whose target misses, dodges, parries or is immune
        // pays a fifth of its rage, energy or focus (80% back) and keeps the combo points it would spend. A failed Ferocious Bite
        // spent 6.1 to 6.7 of its 35 energy on 5 avoided bites and kept its combo points (wowsims/forever, MIT,
        // sim/core/spelldata/attributes.go MissRefund, docs/evidence EV-0031). The flag is on nearly every warrior, rogue and feral
        // ability.
        if (cost.Power == POWER_COMBO_POINTS)
            return false;
        if (cost.Power == POWER_RAGE || cost.Power == POWER_ENERGY || cost.Power == POWER_FOCUS)
            cost.Amount -= CalculatePct(cost.Amount, 80);
        return true;
    }

    bool ForeverSpellMechanicsRules::SpendsComboPointsAfterEffects() const
    {
        return true;
    }

    bool ForeverSpellMechanicsRules::OnlySpentManaStartsFiveSecondRule() const
    {
        // Classic 1.60 (vanilla): only paying mana starts the five second rule (Spell::TakePower); receiving it does not (Judgement of
        // Wisdom, Spiritual Attunement, Life Tap...), or a gain every few seconds would keep the window open. Other powers keep the retail rule.
        return true;
    }

    bool ForeverSpellMechanicsRules::ComboPointsBelongToOneTarget() const
    {
        return true;
    }

    bool ForeverSpellMechanicsRules::PowerGainThreatTakesModifiers(SpellInfo const* spellInfo) const
    {
        // Classic 1.60 (WoW Forever): druid Enrage 5229's rage, the instant part and every tick, threatens with the threat modifiers (the bear
        // forms' +115%): about 21.5 threat a 2 rage tick in Bear Form, 2 x 5 x 2.15 (wowsims/forever, MIT, docs/evidence EV-0037). Other rage
        // gains (Blood Frenzy, Shifting Power) stay unscaled (EV-0035).
        return spellInfo && spellInfo->Id == 5229;
    }

    bool ForeverSpellMechanicsRules::WarriorComboPointIsOverpowerWindow() const
    {
        return true;
    }

    bool ForeverSpellMechanicsRules::ShieldAbilitiesSkipWeaponProcs() const
    {
        // Classic 1.60 (WoW Forever): an ability that requires a shield (Shield Slam, Shield Bash) strikes with the shield, so a weapon's
        // chance-on-hit spell and its combat enchant never hear it; equip auras still do. Fiery Blaze 0 of 617 Shield Slams and 0 of
        // 78 Shield Bashes against 212 of 1,517 white hits; Rock on Stick 0 of 157 Shield Slams (wowsims/forever, MIT, docs/evidence
        // EV-0021, docs/rulings R-0041).
        return true;
    }

    bool ForeverSpellMechanicsRules::TemporaryEnchantsIgnoreItemLevel() const
    {
        // Classic 1.60 (vanilla, VMaNGOS Spell::CheckItems): no item level restriction. Poisons, sharpening stones, weightstones,
        // oils and shaman imbues go on any weapon; the retail check (required level of the weapon at least the spell level, e.g.
        // 20 for Instant Poison and Crippling Poison) refused them on every weapon below level 20 with "Target is too low level".
        return true;
    }

    bool ForeverSpellMechanicsRules::TemporaryEnchantDurationAndChargesFromSpell() const
    {
        return true;
    }

    bool ForeverSpellMechanicsRules::PetSpellLearningChecksRankAndFamily() const
    {
        // Classic 1.60: the Grimoire spells (20270...) have no level of their own any more, so check the taught rank
        // (vanilla spellLevel of the grimoire), and only teach a demon spells of its own family skill line
        return true;
    }

    int32 ForeverSpellMechanicsRules::FishingBiteEndSeconds(int32 channelDurationMs) const
    {
        // Classic 1.60 (official beta sniff): the fish bites anywhere from a few seconds after the cast to near the end of
        // the 30 s channel (8-25 s seen), not only at TC's three fixed times (17/23/25 s)
        return irand(3, std::max(3, channelDurationMs / IN_MILLISECONDS - 5));
    }

    bool ForeverSpellMechanicsRules::RangedShotsUseAmmo() const
    {
        // Classic 1.60: every shot of a bow, gun or crossbow uses one arrow or bullet
        return true;
    }

    bool ForeverSpellMechanicsRules::HunterPetsTeachWildSpells() const
    {
        // Classic 1.60 (vanilla): a hunter pet using an ability it knew in the wild may teach it to its hunter
        return true;
    }

    bool ForeverSpellMechanicsRules::EmptyPickPocketSendsLootError() const
    {
        return true;
    }

    bool ForeverSpellMechanicsRules::SkinningIgnoresMissingContentTuning() const
    {
        return true;
    }

    uint32 ForeverSpellMechanicsRules::MoonkinFormPassiveSpell() const
    {
        return 24905; // Moonkin Form (Passive): armor from items, as the form tooltip says
    }

    bool ForeverSpellMechanicsRules::UnchainedRanksDoNotStack() const
    {
        // Classic 1.60: not every rank pair is chained through SkillLineAbility (Blessing of Sacrifice 6940 / 20729 stacked on one target,
        // 45 + 55 redirected)
        return true;
    }

    bool ForeverSpellMechanicsRules::ExtraAttackProcsBlockEachOther() const
    {
        // Classic 1.60 (vanilla, VMaNGOS HandleProcTriggerSpell): no extra attack proc at all while the extra attacks of another one
        // are pending or running (Windfury cannot start Sword Specialization or Hand of Justice and the reverse), except Reckoning
        return true;
    }

    float ForeverSpellMechanicsRules::PPMChance(uint32 speedMs, float ppm) const
    {
        // Classic 1.60 (vanilla): not rounded down (Crusader on a 1.5 s weapon is 2.5%, not 2%; low rates no longer become 0)
        return (speedMs * ppm) / 600.0f;                    // result is chance in percents (probability = Speed_in_sec * (PPM / 60))
    }

    bool ForeverSpellMechanicsRules::PPMOnSpellsUsesCastTime() const
    {
        return true;
    }

    bool ForeverSpellMechanicsRules::PPMOnHitTakenUsesAttackerSpeed() const
    {
        return true;
    }

    bool ForeverSpellMechanicsRules::PPMOnNonDamageSpells() const
    {
        return true;
    }

    bool ForeverSpellMechanicsRules::DispelImmunityMatchesDispelMask() const
    {
        return true;
    }

    bool ForeverSpellMechanicsRules::UncrittableTicksIgnoreCritTaken() const
    {
        return true;
    }

    // Classic 1.60: landing does not take off an aura applied a moment before
    bool ForeverSpellMechanicsRules::GroundInterruptSparesNewAuras() const
    {
        return true;
    }

    // Classic 1.60 (vanilla): diminishing returns reset 15 seconds after the last aura
    uint32 ForeverSpellMechanicsRules::DiminishingResetMs() const
    {
        return 15000;
    }
}
