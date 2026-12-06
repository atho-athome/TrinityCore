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

#include "RetailStatRules.h"
#include "DB2Stores.h"
#include "GameTables.h"
#include "ObjectMgr.h"
#include "Player.h"
#include <algorithm>

namespace Trinity::Rules
{
    float RetailStatRules::ArmorFromStats(Player const& /*player*/) const
    {
        return 0.0f;
    }

    float RetailStatRules::TotalArmor(Player const& player, float baseArmor) const
    {
        UnitMods unitMod = UNIT_MOD_ARMOR;
        float value = baseArmor;

        value += player.GetFlatModifierValue(unitMod, TOTAL_VALUE); // bonus armor from auras and items
        value *= player.GetPctModifierValue(unitMod, TOTAL_PCT);
        value *= player.GetTotalAuraMultiplier(SPELL_AURA_MOD_BONUS_ARMOR_PCT);
        return value;
    }

    float RetailStatRules::HealthFromStamina(Player const& player) const
    {
        // Taken from PaperDollFrame.lua - 6.0.3.19085
        float ratio = 10.0f;
        if (GtHpPerStaEntry const* hpBase = sHpPerStaGameTable.GetRow(player.GetLevel()))
            ratio = hpBase->Health;

        float stamina = player.GetStat(STAT_STAMINA);

        return stamina * ratio;
    }

    float RetailStatRules::ManaFromIntellect(Player const& /*player*/) const
    {
        return 0.0f;
    }

    float RetailStatRules::BaseMeleeCritPct(Player const& /*player*/) const
    {
        return 5.0f;
    }

    float RetailStatRules::BaseSpellCritPct(Player const& /*player*/) const
    {
        return 5.0f;
    }

    void RetailStatRules::DodgeFromAgility(Player const& /*player*/, float& /*diminishing*/, float& /*nondiminishing*/) const
    {
        //// Table for base dodge values
        //const float dodge_base[MAX_CLASSES] =
        //{
        //     0.037580f, // Warrior
        //     0.036520f, // Paladin
        //    -0.054500f, // Hunter
        //    -0.005900f, // Rogue
        //     0.031830f, // Priest
        //     0.036640f, // DK
        //     0.016750f, // Shaman
        //     0.034575f, // Mage
        //     0.020350f, // Warlock
        //     0.0f,      // ??
        //     0.049510f  // Druid
        //};
        //// Crit/agility to dodge/agility coefficient multipliers; 3.2.0 increased required agility by 15%
        //const float crit_to_dodge[MAX_CLASSES] =
        //{
        //     0.85f/1.15f,    // Warrior
        //     1.00f/1.15f,    // Paladin
        //     1.11f/1.15f,    // Hunter
        //     2.00f/1.15f,    // Rogue
        //     1.00f/1.15f,    // Priest
        //     0.85f/1.15f,    // DK
        //     1.60f/1.15f,    // Shaman
        //     1.00f/1.15f,    // Mage
        //     0.97f/1.15f,    // Warlock (?)
        //     0.0f,           // ??
        //     2.00f/1.15f     // Druid
        //};

        //uint8 level = getLevel();
        //uint32 pclass = getClass();

        //if (level >= sGtChanceToMeleeCritStore.GetTableRowCount())
        //    level = sGtChanceToMeleeCritStore.GetTableRowCount() - 1;

        //// Dodge per agility is proportional to crit per agility, which is available from DBC files
        //GtChanceToMeleeCritEntry  const* dodgeRatio = sGtChanceToMeleeCritStore.EvaluateTable(level - 1, pclass - 1);
        //if (dodgeRatio == nullptr || pclass > MAX_CLASSES)
        //    return;

        ///// @todo research if talents/effects that increase total agility by x% should increase non-diminishing part
        //float base_agility = GetCreateStat(STAT_AGILITY) * GetPctModifierValue(UnitMods(UNIT_MOD_STAT_START + STAT_AGILITY), BASE_PCT);
        //float bonus_agility = GetStat(STAT_AGILITY) - base_agility;

        //// calculate diminishing (green in char screen) and non-diminishing (white) contribution
        //diminishing = 100.0f * bonus_agility * dodgeRatio->ratio * crit_to_dodge[pclass-1];
        //nondiminishing = 100.0f * (dodge_base[pclass-1] + base_agility * dodgeRatio->ratio * crit_to_dodge[pclass-1]);
    }

    float RetailStatRules::BaseDodgePct(Player const& /*player*/) const
    {
        return 0.0f;
    }

    float RetailStatRules::DefenseSkillAvoidanceBonus(Player const& /*player*/) const
    {
        return 0.0f;
    }

    float RetailStatRules::InnateHitChance(Player const& /*player*/, WeaponAttackType /*attType*/) const
    {
        return 7.5f;
    }

    float RetailStatRules::InnateSpellHitChance(Player const& /*player*/) const
    {
        return 15.0f;
    }

    float RetailStatRules::BaseExpertise(Player const& /*player*/) const
    {
        return 7.5f;
    }

    float RetailStatRules::BaseAttackPower(Player const& player, bool ranged) const
    {
        float val2 = 0.0f;
        float level = float(player.GetLevel());

        ChrClassesEntry const* entry = sChrClassesStore.AssertEntry(player.GetClass());

        if (!ranged)
        {
            float strengthValue = std::max(player.GetStat(STAT_STRENGTH) * entry->AttackPowerPerStrength, 0.0f);
            float agilityValue = std::max(player.GetStat(STAT_AGILITY) * entry->AttackPowerPerAgility, 0.0f);

            SpellShapeshiftFormEntry const* form = sSpellShapeshiftFormStore.LookupEntry(player.GetShapeshiftForm());
            // Directly taken from client, SHAPESHIFT_FLAG_AP_FROM_STRENGTH ?
            if (form && form->Flags & 0x20)
                agilityValue += std::max(player.GetStat(STAT_AGILITY) * entry->AttackPowerPerStrength, 0.0f);

            val2 = strengthValue + agilityValue;
        }
        else
            val2 = (level + std::max(player.GetStat(STAT_AGILITY), 0.0f)) * entry->RangedAttackPowerPerAgility;

        return val2;
    }

    float RetailStatRules::AttackPowerPerDps(Player const& /*player*/) const
    {
        return 3.5f;
    }

    bool RetailStatRules::AttackPowerFromStatAuras() const
    {
        return false;
    }

    float RetailStatRules::AmmoDamagePerSecond(Player const& /*player*/, WeaponAttackType /*attType*/) const
    {
        return 0.0f;
    }

    void RetailStatRules::FormWeaponDamage(Player const& /*player*/, SpellShapeshiftFormEntry const& form, float attackPowerMod, float& minDamage, float& maxDamage) const
    {
        minDamage = minDamage * form.CombatRoundTime / 1000.0f / attackPowerMod;
        maxDamage = maxDamage * form.CombatRoundTime / 1000.0f / attackPowerMod;
    }

    float RetailStatRules::HealthRegenPerTick(Player const& player, bool inCombat) const
    {
        if (inCombat)
            return 1.0f;

        if (player.GetLevel() < 15)
            return 0.20f * ((float)player.GetMaxHealth()) / player.GetLevel();

        return 0.015f * ((float)player.GetMaxHealth());
    }

    void RetailStatRules::ManaRegen(Player const& player, float& regen, float& regenInterrupted) const
    {
        // Get base of Mana Pool in sBaseMPGameTable
        uint32 basemana = 0;
        sObjectMgr->GetPlayerClassLevelInfo(player.GetClass(), player.GetLevel(), basemana);
        float base_regen            = float(basemana) / 100.f;

        base_regen                  *= player.GetTotalAuraMultiplier(SPELL_AURA_MOD_MANA_REGEN_PCT);

        regen                       += base_regen;
        regenInterrupted            += base_regen;
    }

    bool RetailStatRules::ManaRegenPctScalesFlatRegen(Player const& /*player*/) const
    {
        return false;
    }

    bool RetailStatRules::ItemManaRegenStatCounts() const
    {
        return false;
    }

    Optional<bool> RetailStatRules::IsManaRegenInterrupted(Player const& /*player*/) const
    {
        return {};
    }

    bool RetailStatRules::RegeneratesComboPoints(Player const& /*player*/) const
    {
        return true;
    }

    bool RetailStatRules::ResurrectSetsFixedPowers() const
    {
        return false;
    }

    bool RetailStatRules::PowerRegenAffectedByHaste() const
    {
        return true;
    }

    bool RetailStatRules::SendsUiHitModifiers() const
    {
        return false;
    }
}
