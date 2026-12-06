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

#include "ForeverStatRules.h"
#include "ClassicManaRegen.h"
#include "DB2Stores.h"
#include "GameTime.h"
#include "Item.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "SpellAuraEffects.h"
#include <algorithm>
#include <cmath>

namespace Trinity::Rules
{
    namespace
    {
        constexpr uint32 CLASSIC_SPELL_DRUID_ENRAGE = 5229;
        constexpr uint32 CLASSIC_SPELL_DRUID_THICK_HIDE_ARMOR = 9970701;    // serverside: Thick Hide's armor (classic_talents_warlock_druid.cpp)

        // Classic 1.60 (vanilla, VMaNGOS "Nostalrius: base dodge per class"): base melee crit and dodge of the class
        float ClassicBaseCritAndDodge(Player const& player)
        {
            switch (player.GetClass())
            {
                case CLASS_DRUID:   return 0.9f;
                case CLASS_MAGE:    return 3.2f;
                case CLASS_PALADIN: return 0.7f;
                case CLASS_PRIEST:  return 3.0f;
                case CLASS_SHAMAN:  return 1.7f;
                case CLASS_WARLOCK: return 2.0f;
                default:            return 0.0f;    // warrior, rogue, hunter
            }
        }

        // Classic 1.60 (vanilla, VMaNGOS / TrinityCoreClassic): agility per 1% of crit and dodge, between the class rates of level 1 and 60.
        // WoW Forever: the level 60 rates are the client's PlayerExpectedStat CritPerAgility (rogue 0.000345, hunter 0.000189,
        // paladin 0.000506, shaman 0.000508, mage 0.000514, others 0.0005 per point), dodge per agility equal to crit, rogue and hunter twice
        // (wowsims/forever, MIT, sim/core/base_stats_auto_gen.go). The level 1 rates stay vanilla's; the table's lower levels are not checked.
        float ClassicAgilityRate(Player const* player, bool dodge)
        {
            float level1, level60;
            switch (player->GetClass())
            {
                case CLASS_ROGUE:   level1 = dodge ? 1.1f : 2.2f;  level60 = (dodge ? 0.5f : 1.0f) / 0.0345f; break;
                case CLASS_HUNTER:  level1 = dodge ? 1.8f : 3.5f;  level60 = (dodge ? 0.5f : 1.0f) / 0.0189f; break;
                case CLASS_MAGE:    level1 = 12.9f; level60 = 1.0f / 0.0514f; break;
                case CLASS_PRIEST:  level1 = 11.0f; level60 = 20.0f; break;
                case CLASS_WARLOCK: level1 = 8.4f;  level60 = 20.0f; break;
                case CLASS_WARRIOR: level1 = 3.9f;  level60 = 20.0f; break;
                case CLASS_PALADIN: level1 = 4.6f;  level60 = 1.0f / 0.0506f; break;
                case CLASS_SHAMAN:  level1 = 4.6f;  level60 = 1.0f / 0.0508f; break;
                default:            level1 = 4.6f;  level60 = 20.0f; break;  // druid
            }
            float level = float(std::min<uint8>(player->GetLevel(), 60));
            return level1 * (60.0f - level) / 59.0f + level60 * (level - 1.0f) / 59.0f;
        }

        // Classic 1.60 (vanilla, VMaNGOS / TrinityCoreClassic): mana per second from spirit (the values are per 2 second tick)
        float OCTRegenMPPerSpirit(Player const& player)
        {
            float spirit = player.GetStat(STAT_SPIRIT);
            float perTick;
            switch (player.GetClass())
            {
                case CLASS_MAGE:
                case CLASS_PRIEST:  perTick = spirit / 4.0f + 12.5f; break;
                case CLASS_SHAMAN:  perTick = spirit / 5.0f + 17.0f; break;
                case CLASS_DRUID:
                case CLASS_HUNTER:
                case CLASS_PALADIN:
                case CLASS_WARLOCK: perTick = spirit / 5.0f + 15.0f; break;
                default:            return 0.0f;
            }
            return perTick / 2.0f;
        }

        // Classic 1.60 (vanilla, VMaNGOS / TrinityCoreClassic): health per 2 second tick from spirit, out of combat
        float ClassicOCTRegenHPFromSpirit(uint8 playerClass, float spirit)
        {
            float regen;
            switch (playerClass)
            {
                case CLASS_DRUID:
                case CLASS_MAGE:    regen = spirit * 0.11f + 1.0f; break;
                case CLASS_HUNTER:  regen = spirit * 0.43f - 5.5f; break;
                case CLASS_PALADIN: regen = spirit * 0.25f; break;
                case CLASS_PRIEST:  regen = spirit * 0.15f + 1.4f; break;
                case CLASS_ROGUE:   regen = spirit * 0.84f - 13.0f; break;
                case CLASS_SHAMAN:  regen = spirit * 0.28f - 3.6f; break;
                case CLASS_WARLOCK: regen = spirit * 0.12f + 1.5f; break;
                case CLASS_WARRIOR: regen = spirit * 1.26f - 22.6f; break;
                default:            regen = 0.0f; break;
            }
            return std::max(0.0f, regen);
        }

        float OCTRegenHPPerSpirit(Player const& player)
        {
            float regen = ClassicOCTRegenHPFromSpirit(player.GetClass(), player.GetStat(STAT_SPIRIT));
            // The class formulas fit the vanilla races, and the Dwarf (-1 Spirit) is the lowest of them. High Order Skyborne (race 95,
            // -3 Spirit) falls under every fit: a low level warrior got 0 to 0.08 health a tick. Floor: never less than a Dwarf of the
            // same class and level gets from base Spirit. A class no Dwarf can play has no floor (stats stay 0).
            // Idea from Everlake core 015b97a (GPL-3.0).
            PlayerLevelInfo dwarfInfo;
            sObjectMgr->GetPlayerLevelInfo(RACE_DWARF, player.GetClass(), player.GetLevel(), &dwarfInfo);
            if (dwarfInfo.stats[STAT_SPIRIT] > 0)
                regen = std::max(regen, ClassicOCTRegenHPFromSpirit(player.GetClass(), float(dwarfInfo.stats[STAT_SPIRIT])));
            return regen;
        }
    }

    // Classic 1.60 (vanilla): 2 armor per agility
    float ForeverStatRules::ArmorFromStats(Player const& player) const
    {
        return player.GetStat(STAT_AGILITY) * 2.0f;
    }

    float ForeverStatRules::TotalArmor(Player const& player, float baseArmor) const
    {
        UnitMods unitMod = UNIT_MOD_ARMOR;
        float value = baseArmor;

        // Classic 1.60 (WoW Forever): SPELL_AURA_MOD_BONUS_ARMOR_PCT (Bear Form 180%, Dire Bear Form and Moonkin Form 360%) multiplies the
        // armor of the equipped items only; the armor from Agility and from buffs (Mark of the Wild, Devotion Aura) stays whole. Druid logs read
        // 1.8 and 3.6 times the items' armor added and nothing more (wowsims/forever, MIT, docs/evidence EV-0037).
        // Thick Hide's armor is scaled by the form as well: 30 in Cat Form, 84 in Bear Form at rank 1, level 30 (EV-0039).
        float itemArmor = std::max(player.GetClassicItemArmor(), 0.0f);
        float thickHideArmor = 0.0f;
        if (AuraEffect const* thickHide = player.GetAuraEffect(CLASSIC_SPELL_DRUID_THICK_HIDE_ARMOR, EFFECT_0))
            thickHideArmor = std::max(float(thickHide->GetAmount()), 0.0f);
        float const formArmorMultiplier = player.GetTotalAuraMultiplier(SPELL_AURA_MOD_BONUS_ARMOR_PCT);
        value += player.GetFlatModifierValue(unitMod, TOTAL_VALUE); // bonus armor from auras and items
        value += (itemArmor + thickHideArmor) * (formArmorMultiplier - 1.0f);

        // Classic 1.60 (WoW Forever): Enrage 5229 "reduces base armor by 27% in Bear Form and 16% in Dire Bear Form" (effect 3, a dummy). The
        // game takes the share of the items' armor after the form's multiplier and of the 2 armor per Agility; buff armor, Thick Hide and
        // the level stay whole (wowsims/forever, MIT, docs/evidence EV-0032, EV-0109: 1206 -> 962 = 0.27 x 904; EV-0034 for Dire Bear Form).
        if (player.HasAura(CLASSIC_SPELL_DRUID_ENRAGE))
        {
            float enragePenalty = 0.0f;
            if (player.GetShapeshiftForm() == FORM_BEAR_FORM)
                enragePenalty = 0.27f;
            else if (player.GetShapeshiftForm() == FORM_DIRE_BEAR_FORM)
                enragePenalty = 0.16f;
            value -= enragePenalty * (itemArmor * formArmorMultiplier + player.GetStat(STAT_AGILITY) * 2.0f);
        }

        value *= player.GetPctModifierValue(unitMod, TOTAL_PCT);
        value = std::max(value, 0.0f);
        return value;
    }

    // Classic 1.60 (vanilla): the first 20 points of stamina give 1 health each, every further point 10; 15 since Blizzard's hotfix of
    // 1 December 2026 ("Stamina now provides 15 health per point (was 10 health per point) of Stamina above 20 points of Stamina")
    float ForeverStatRules::HealthFromStamina(Player const& player) const
    {
        float stamina = player.GetStat(STAT_STAMINA);
        float baseStamina = std::min(20.0f, stamina);
        return baseStamina + std::max(0.0f, stamina - baseStamina) * 15.0f;
    }

    // Classic 1.60 (vanilla): the first 20 points of intellect give 1 mana each, every further point 15 (retail: none)
    float ForeverStatRules::ManaFromIntellect(Player const& player) const
    {
        float intellect = player.GetStat(STAT_INTELLECT);
        float baseIntellect = std::min(20.0f, intellect);
        return baseIntellect + std::max(0.0f, intellect - baseIntellect) * 15.0f;
    }

    // Classic 1.60 (vanilla, VMaNGOS): base melee crit of the class + crit from agility (retail: flat 5%)
    float ForeverStatRules::BaseMeleeCritPct(Player const& player) const
    {
        return ClassicBaseCritAndDodge(player) + std::max(0.0f, player.GetStat(STAT_AGILITY)) / ClassicAgilityRate(&player, false);
    }

    // Classic 1.60 (vanilla): base spell crit and intellect per 1% of spell crit at level 60 per class; lower levels need less.
    // WoW Forever: the level 60 rates are the client's PlayerExpectedStat SpellCritPerIntellect (mage and priest 0.000168,
    // shaman 0.000169, paladin and druid 0.000167, warlock and hunter 0.000165 per point; wowsims/forever, MIT,
    // sim/core/base_stats_auto_gen.go). Paladins needed 54 (vanilla), now 59.9. The base crit already matched.
    float ForeverStatRules::BaseSpellCritPct(Player const& player) const
    {
        float base, rate60;
        switch (player.GetClass())
        {
            case CLASS_MAGE:    base = 0.2f; rate60 = 1.0f / 0.0168f; break;
            case CLASS_PRIEST:  base = 0.8f; rate60 = 1.0f / 0.0168f; break;
            case CLASS_WARLOCK: base = 1.7f; rate60 = 1.0f / 0.0165f; break;
            case CLASS_DRUID:   base = 1.8f; rate60 = 1.0f / 0.0167f; break;
            case CLASS_SHAMAN:  base = 2.3f; rate60 = 1.0f / 0.0169f; break;
            case CLASS_PALADIN: base = 3.5f; rate60 = 1.0f / 0.0167f; break;
            case CLASS_HUNTER:  base = 3.6f; rate60 = 1.0f / 0.0165f; break;
            default:            return 0.0f;                    // warrior, rogue
        }
        float level = float(std::min<uint8>(player.GetLevel(), 60));
        float rate = rate60 * (0.2f + 0.8f * (level - 1.0f) / 59.0f);
        return base + std::max(0.0f, player.GetStat(STAT_INTELLECT)) / rate;
    }

    void ForeverStatRules::DodgeFromAgility(Player const& player, float& diminishing, float& nondiminishing) const
    {
        diminishing = 0.0f;
        nondiminishing = std::max(0.0f, player.GetStat(STAT_AGILITY)) / ClassicAgilityRate(&player, true);
    }

    // Classic 1.60 (vanilla, VMaNGOS): base dodge of the class
    float ForeverStatRules::BaseDodgePct(Player const& player) const
    {
        return ClassicBaseCritAndDodge(player);
    }

    // Classic 1.60 (vanilla): dodge / parry / block change by 0.04% per point of defense skill above or below the level maximum
    float ForeverStatRules::DefenseSkillAvoidanceBonus(Player const& player) const
    {
        return (int32(player.GetSkillValue(SKILL_DEFENSE)) - int32(player.GetMaxSkillValueForLevel())) * 0.04f;
    }

    // Classic 1.60 (vanilla): players have no innate hit bonus (retail gives 7.5% melee / ranged and 15% spell hit), hit comes from
    // +hit auras and gear only
    float ForeverStatRules::InnateHitChance(Player const& /*player*/, WeaponAttackType /*attType*/) const
    {
        return 0.0f;
    }

    float ForeverStatRules::InnateSpellHitChance(Player const& /*player*/) const
    {
        return 0.0f;
    }

    // Classic 1.60 (vanilla): no innate expertise, creatures keep their full 5% dodge and parry (retail players start at 7.5%)
    float ForeverStatRules::BaseExpertise(Player const& /*player*/) const
    {
        return 0.0f;
    }

    // Classic 1.60: vanilla attack power per class (VMaNGOS / TrinityCoreClassic), not the retail ChrClasses ratios
    float ForeverStatRules::BaseAttackPower(Player const& player, bool ranged) const
    {
        float val2 = 0.0f;
        float level = float(player.GetLevel());
        float strength = player.GetStat(STAT_STRENGTH);
        float agility = player.GetStat(STAT_AGILITY);
        if (!ranged)
        {
            switch (player.GetClass())
            {
                case CLASS_WARRIOR:
                case CLASS_PALADIN:
                    val2 = level * 3.0f + strength * 2.0f - 20.0f;
                    break;
                case CLASS_ROGUE:
                case CLASS_HUNTER:
                    val2 = level * 2.0f + strength + agility - 20.0f;
                    break;
                case CLASS_SHAMAN:
                    val2 = level * 2.0f + strength * 2.0f - 20.0f;
                    break;
                case CLASS_DRUID:
                    val2 = strength * 2.0f - 20.0f;
                    if (player.GetShapeshiftForm() == FORM_CAT_FORM)
                        val2 += agility;
                    break;
                default:    // mage, priest, warlock
                    val2 = strength - 10.0f;
                    break;
            }
        }
        else
        {
            switch (player.GetClass())
            {
                case CLASS_HUNTER:
                    val2 = level * 2.0f + agility - 10.0f;
                    break;
                case CLASS_ROGUE:
                case CLASS_WARRIOR:
                    val2 = level + agility - 10.0f;
                    break;
                case CLASS_DRUID:
                    val2 = player.IsInFeralForm() ? 0.0f : agility - 10.0f;
                    break;
                default:
                    val2 = agility - 10.0f;
                    break;
            }
        }
        return std::max(val2, 0.0f);
    }

    // Classic 1.60: vanilla 14 attack power per 1 damage per second (retail 3.5 made a level 1 hunter hit for 37)
    float ForeverStatRules::AttackPowerPerDps(Player const& /*player*/) const
    {
        return 14.0f;
    }

    // Classic 1.60 aura 598: attack power equal to a percent of a stat. Talents Mental Dexterity 415140 (shaman) and Careful Aim 1223984
    // (hunter) give 50/100/150% of Intellect by rank (Player::UpdateAttackPowerAndDamage)
    bool ForeverStatRules::AttackPowerFromStatAuras() const
    {
        return true;
    }

    // Classic 1.60 (vanilla, VMaNGOS): bows, guns and crossbows add the chosen ammo's damage per second times the weapon speed
    float ForeverStatRules::AmmoDamagePerSecond(Player const& player, WeaponAttackType attType) const
    {
        if (attType == RANGED_ATTACK && player.NeedsAmmo())
        {
            if (ItemTemplate const* ammo = sObjectMgr->GetItemTemplate(player.GetAmmoId()))
            {
                if (ItemDamageAmmoEntry const* ammoDamage = sItemDamageAmmoStore.LookupEntry(ammo->GetBaseItemLevel()))
                {
                    uint32 quality = std::min<uint32>(ammo->GetQuality(), ammoDamage->Quality.size() - 1);
                    return ammoDamage->Quality[quality];
                }
            }
        }
        return 0.0f;
    }

    void ForeverStatRules::FormWeaponDamage(Player const& player, SpellShapeshiftFormEntry const& form, float /*attackPowerMod*/, float& minDamage, float& maxDamage) const
    {
        // Classic 1.60 (WoW Forever): the paw takes the main-hand weapon's damage table DPS (the item's own damage range and speed left out)
        // times the form's swing time (1 s Cat, 2.5 s Bear and Dire Bear), spread by the form's DamageVariance (0.4: +-20%), the low end
        // rounded down and the high end to nearest, at least 1; with no weapon it is 1 - 1 (wowsims/forever, MIT, sim/druid/forms.go,
        // docs/evidence EV-0041). A 60 DPS staff gives a cat 48 - 72 before attack power. Vanilla (VMaNGOS) ignored the weapon and used
        // level * 0.85 .. level * 1.25 times the form's speed. Scaling the weapon's own range kept a staff's full swing damage in every
        // cat hit (druid 156: about 350 per white swing against 91 from attack power).
        float const formSpeed = form.CombatRoundTime / 1000.0f;
        float const halfVariance = form.DamageVariance * 0.5f;
        minDamage = 1.0f;
        maxDamage = 1.0f;
        if (Item const* weapon = player.GetUseableItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND))
        {
            float const mean = weapon->GetClassicWeaponDPS(&player) * formSpeed;    // a reduced caster weapon's share included (EV-0097)
            minDamage = std::max(1.0f, std::floor(mean * (1.0f - halfVariance)));
            maxDamage = std::max(1.0f, std::round(mean * (1.0f + halfVariance)));
        }
    }

    // Classic 1.60 (vanilla): health per tick from spirit (retail: 1.5% of max health). In combat (SPELL_AURA_MOD_REGEN_DURING_COMBAT) a share
    // of the spirit regen goes on (Troll Regeneration 20555: "20% of total Health regeneration will continue during combat"; VMaNGOS
    // Player::RegenerateHealth). The retail rule took the share of Rate.Health alone, a fraction of one health per tick.
    float ForeverStatRules::HealthRegenPerTick(Player const& player, bool /*inCombat*/) const
    {
        return OCTRegenHPPerSpirit(player);
    }

    // Classic 1.60 (vanilla): mana per second from spirit, nothing while casting (5 second rule) except the share of
    // SPELL_AURA_MOD_MANA_REGEN_INTERRUPT (retail: 1% of base mana per second, in and out of combat)
    void ForeverStatRules::ManaRegen(Player const& player, float& regen, float& regenInterrupted) const
    {
        float spiritRegen           = OCTRegenMPPerSpirit(player) * player.GetTotalAuraMultiplier(SPELL_AURA_MOD_MANA_REGEN_PCT);
        int32 regenWhileCasting     = std::min<int32>(100, int32(player.GetTotalAuraModifier(SPELL_AURA_MOD_MANA_REGEN_INTERRUPT)));

        regen                       = spiritRegen;
        regenInterrupted            = CalculatePct(spiritRegen, regenWhileCasting);
    }

    // Classic 1.60 (WoW Forever): Innervate's +400% (SPELL_AURA_MOD_POWER_REGEN_PERCENT) multiplies MP5 as well as the Spirit regen: the
    // regen under it reads 5 x (Spirit regen + MP5) on 31 of 31 ledger lines, 10 of 10 with MP5 up. Periodic energize auras (Blessing of
    // Wisdom, Mana Spring) are not regen and tick the same under it (wowsims/forever, MIT, docs/evidence EV-0114).
    bool ForeverStatRules::ManaRegenPctScalesFlatRegen(Player const& /*player*/) const
    {
        return true;
    }

    // Classic 1.60: the item stat "Restores X mana per 5 sec." (ITEM_MOD_MANA_REGENERATION, gathered by ApplyManaRegenBonus) was
    // collected but never used, so every item whose MP5 is a stat (Worgenbane Talisman, Gizlock's Hypertech Buckler, Rosewine Circle,
    // Band of Rumination, ...) gave no mana (Discord, dumpins 12-01). Like the MP5 auras it ticks while casting too.
    bool ForeverStatRules::ItemManaRegenStatCounts() const
    {
        return true;
    }

    // Classic 1.60 (vanilla): five second rule (ClassicManaRegen.h). The window starts when mana is paid (Spell::TakePower), the
    // interrupted rate is the share of SPELL_AURA_MOD_MANA_REGEN_INTERRUPT (not zero), and combat does not interrupt the regeneration.
    // Leaving combat does not start the window, so it has a timestamp of its own.
    Optional<bool> ForeverStatRules::IsManaRegenInterrupted(Player const& player) const
    {
        int64 const msSinceManaSpent = std::chrono::duration_cast<Milliseconds>(GameTime::Now() - player.GetManaSpentTimestamp()).count();
        return ClassicManaRegen::IsInterrupted(msSinceManaSpent, player.HasAuraType(SPELL_AURA_INTERRUPT_REGEN));
    }

    // Classic 1.60 (vanilla): combo points are only built by abilities and are never regenerated. A warrior in a damage_parity run held 1-5 of them
    // with no dodge (a point every ~2 s, the regeneration tick), which made Overpower free; the client's own PowerType row for combo points or a
    // flat regeneration modifier gives a positive rate, so it is logged once and not applied.
    bool ForeverStatRules::RegeneratesComboPoints(Player const& /*player*/) const
    {
        return false;
    }

    // Classic 1.60: the fixed per-power rules the fork had before upstream 8f89a34954 read them from PowerType.db2 flags
    bool ForeverStatRules::ResurrectSetsFixedPowers() const
    {
        return true;
    }

    // Classic 1.60: haste does not change power regeneration
    bool ForeverStatRules::PowerRegenAffectedByHaste() const
    {
        return false;
    }

    // Classic 1.60: the character sheet reads UiHitModifier (GetHitModifier) and UiSpellHitModifier; nothing else sets them
    bool ForeverStatRules::SendsUiHitModifiers() const
    {
        return true;
    }
}
