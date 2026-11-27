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
#include "RetailItemRules.h"
#include "Common.h"
#include "DB2Stores.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "Player.h"
#include "SharedDefines.h"
#include <algorithm>
#include <cmath>

namespace Trinity::Rules
{
    void RetailItemRules::WeaponDamage(Item const& item, Player const* owner, float& minDamage, float& maxDamage) const
    {
        item.GetTemplate()->GetDamage(item.GetItemLevel(owner), minDamage, maxDamage);
    }

    float RetailItemRules::BonusArmor(ItemTemplate const& /*proto*/) const
    {
        return 0.0f;
    }

    void RetailItemRules::CasterPower(ItemTemplate const& /*proto*/, uint32 /*itemLevel*/, int32& spellPower, int32& healing, int32& damage) const
    {
        spellPower = healing = damage = 0;
    }

    int32 RetailItemRules::ShieldBlock(Player const& /*player*/, uint32 shieldArmor) const
    {
        return int32(shieldArmor * 2.5f);
    }

    uint32 RetailItemRules::ThrownWeaponSkill() const
    {
        return 0;
    }

    uint32 RetailItemRules::RangedRandomPropertyIndex(uint32 inventoryType, uint32 subClass) const
    {
        switch (inventoryType)
        {
            case INVTYPE_RANGEDRIGHT:
                if (subClass == ITEM_SUBCLASS_WEAPON_WAND)
                    return 3;
                return 0;
            default:
                return 0;
        }
    }

    bool RetailItemRules::SpellHealingDamageAndBlockValueStats() const
    {
        return false;
    }

    bool RetailItemRules::FeralSpecialsSkipWeaponProcs() const
    {
        return false;
    }

    bool RetailItemRules::UnsetWeaponProcChanceUsesWeaponRate() const
    {
        return false;
    }

    bool RetailItemRules::ScriptedWeaponImbues() const
    {
        return false;
    }

    Milliseconds RetailItemRules::CombatEnchantProcCooldown(uint32 /*enchantId*/) const
    {
        return 0ms;
    }

    bool RetailItemRules::TemporaryEnchantProcsUseCharges() const
    {
        return false;
    }

    bool RetailItemRules::BagFamilyFromBag() const
    {
        return false;
    }

    bool RetailItemRules::ProfessionBagsUseReagentBagSlot() const
    {
        return false;
    }

    bool RetailItemRules::EquipRestartsSwingTimer() const
    {
        return false;
    }

    bool RetailItemRules::AutoEquipNewBags() const
    {
        return true;
    }

    bool RetailItemRules::RecastEquipSpellsOnResurrect() const
    {
        return false;
    }

    bool RetailItemRules::ReappliesZoneLimitedEquipSpells() const
    {
        return false;
    }

    uint32 RetailItemRules::SellPrice(ItemTemplate const* proto, uint32 quality, uint32 itemLevel) const
    {
        if (proto->HasFlag(ITEM_FLAG2_OVERRIDE_GOLD_COST))
            return proto->GetSellPrice();
        else
        {
            bool standardPrice;
            uint32 cost = Item::GetBuyPrice(proto, quality, itemLevel, standardPrice);

            if (standardPrice)
            {
                if (ItemClassEntry const* classEntry = sDB2Manager.GetItemClassByOldEnum(proto->GetClass()))
                {
                    uint32 buyCount = std::max(proto->GetBuyCount(), 1u);
                    return cost * classEntry->PriceModifier / buyCount;
                }

                return 0;
            }
            else
                return proto->GetSellPrice();
        }

        return 0;
    }

    uint64 RetailItemRules::CommodityAuctionDeposit(uint32 sellPrice, uint32 quantity, uint32 /*depositRate*/) const
    {
        return uint64(std::ceil(std::floor(fmax(0.15 * quantity * sellPrice, 100.0)) / int64(SILVER)) * int64(SILVER));
    }

    uint64 RetailItemRules::ItemAuctionDeposit(uint32 sellPrice, uint32 /*depositRate*/) const
    {
        return uint64(std::ceil(std::floor(fmax(sellPrice * 0.15, 100.0)) / int64(SILVER)) * int64(SILVER));
    }

    bool RetailItemRules::DisenchantToOwnLootTable() const
    {
        return false;
    }

    uint32 RetailItemRules::MinAuctionTime() const
    {
        return 12 * HOUR;
    }

    bool RetailItemRules::IsValidAuctionRunTime(uint32 runTime) const
    {
        switch (runTime)
        {
            case 1 * (12 * HOUR) / MINUTE:
            case 2 * (12 * HOUR) / MINUTE:
            case 4 * (12 * HOUR) / MINUTE:
                return true;
            default:
                return false;
        }
    }

    // auction house does not deal with copper
    bool RetailItemRules::AuctionPricesInWholeSilver() const
    {
        return true;
    }

    bool RetailItemRules::VendorPricesRoundUp() const
    {
        return false;
    }

    // 5% per rank above neutral
    float RetailItemRules::ReputationPriceFactor(ReputationRank rank) const
    {
        return rank <= REP_NEUTRAL ? 1.0f : 1.0f - 0.05f * (rank - REP_NEUTRAL);
    }
}
