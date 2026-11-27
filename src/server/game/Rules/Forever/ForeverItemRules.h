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
#ifndef TRINITYCORE_FOREVER_ITEM_RULES_H
#define TRINITYCORE_FOREVER_ITEM_RULES_H

#include "ItemRules.h"

namespace Trinity::Rules
{
    /// Classic 1.60 (WoW Forever) item rules.
    class TC_GAME_API ForeverItemRules : public ItemRules
    {
    public:
        void WeaponDamage(Item const& item, Player const* owner, float& minDamage, float& maxDamage) const override;
        float BonusArmor(ItemTemplate const& proto) const override;
        void CasterPower(ItemTemplate const& proto, uint32 itemLevel, int32& spellPower, int32& healing, int32& damage) const override;
        int32 ShieldBlock(Player const& player, uint32 shieldArmor) const override;
        uint32 ThrownWeaponSkill() const override;
        uint32 RangedRandomPropertyIndex(uint32 inventoryType, uint32 subClass) const override;
        bool SpellHealingDamageAndBlockValueStats() const override;

        bool FeralSpecialsSkipWeaponProcs() const override;
        bool UnsetWeaponProcChanceUsesWeaponRate() const override;
        bool ScriptedWeaponImbues() const override;
        Milliseconds CombatEnchantProcCooldown(uint32 enchantId) const override;
        bool TemporaryEnchantProcsUseCharges() const override;

        bool BagFamilyFromBag() const override;
        bool ProfessionBagsUseReagentBagSlot() const override;
        bool EquipRestartsSwingTimer() const override;
        bool AutoEquipNewBags() const override;
        bool RecastEquipSpellsOnResurrect() const override;
        bool ReappliesZoneLimitedEquipSpells() const override;

        uint32 SellPrice(ItemTemplate const* proto, uint32 quality, uint32 itemLevel) const override;
        uint64 CommodityAuctionDeposit(uint32 sellPrice, uint32 quantity, uint32 depositRate) const override;
        uint64 ItemAuctionDeposit(uint32 sellPrice, uint32 depositRate) const override;
        bool DisenchantToOwnLootTable() const override;
        uint32 MinAuctionTime() const override;
        bool IsValidAuctionRunTime(uint32 runTime) const override;
        bool AuctionPricesInWholeSilver() const override;
        bool VendorPricesRoundUp() const override;
        float ReputationPriceFactor(ReputationRank rank) const override;
    };
}

#endif // TRINITYCORE_FOREVER_ITEM_RULES_H
