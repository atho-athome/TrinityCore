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
#ifndef TRINITYCORE_ITEM_RULES_H
#define TRINITYCORE_ITEM_RULES_H

#include "Define.h"
#include "Duration.h"
#include "SharedDefines.h"

class Item;
class Player;
struct ItemTemplate;

namespace Trinity::Rules
{
    /// Item rules: weapon damage and the stats an item gives besides its stat list (Player::_ApplyItemBonuses), weapon and enchantment
    /// procs (Player::CastItemCombatSpell), bag and equip rules, sell price, auction durations, prices and deposit, and disenchanting.
    /// Implementations: Rules/Forever/ForeverItemRules.cpp (Classic 1.60 rules) and Rules/Retail/RetailItemRules.cpp (upstream rules).
    /// Methods are const and keep no state: they are called from every map thread.
    class TC_GAME_API ItemRules
    {
    public:
        virtual ~ItemRules() = default;

        // Item stats

        /// damage range of the weapon as equipped by owner (Player::_ApplyWeaponDamage)
        virtual void WeaponDamage(Item const& item, Player const* owner, float& minDamage, float& maxDamage) const = 0;
        /// armor the item gives on top of its table armor
        virtual float BonusArmor(ItemTemplate const& proto) const = 0;
        /// spell power, or healing and spell damage, a weapon gives on top of its stats
        virtual void CasterPower(ItemTemplate const& proto, uint32 itemLevel, int32& spellPower, int32& healing, int32& damage) const = 0;
        /// the shield block value shown to the client when a shield with shieldArmor armor is equipped
        virtual int32 ShieldBlock(Player const& player, uint32 shieldArmor) const = 0;
        /// weapon skill of a thrown weapon (0: none)
        virtual uint32 ThrownWeaponSkill() const = 0;
        /// RandPropPoints column of a ranged weapon (INVTYPE_RANGED, INVTYPE_THROWN, INVTYPE_RANGEDRIGHT) for random stats
        virtual uint32 RangedRandomPropertyIndex(uint32 inventoryType, uint32 subClass) const = 0;
        /// true if the item stats ITEM_MOD_SPELL_HEALING_DONE, ITEM_MOD_SPELL_DAMAGE_DONE (items and enchantments) and ITEM_MOD_BLOCK_VALUE
        /// (items) count
        virtual bool SpellHealingDamageAndBlockValueStats() const = 0;

        // Procs

        /// true if a weapon's chance-on-hit spell rolls only on white swings while in Cat or Bear Form
        virtual bool FeralSpecialsSkipWeaponProcs() const = 0;
        /// true if a chance-on-hit spell with no chance (0) in the data uses the weapon speed rate
        virtual bool UnsetWeaponProcChanceUsesWeaponRate() const = 0;
        /// true if Windfury and Flametongue Weapon enchantments cast their rank's spell from Player::CastItemCombatSpell
        virtual bool ScriptedWeaponImbues() const = 0;
        /// cooldown of a combat spell enchantment's proc (0: none)
        virtual Milliseconds CombatEnchantProcCooldown(uint32 enchantId) const = 0;
        /// true if every proc of a temporary combat enchantment (poisons) uses one of its charges
        virtual bool TemporaryEnchantProcsUseCharges() const = 0;

        // Bags and equipping

        /// true if a profession bag that names bag families holds only items sharing one of them
        virtual bool BagFamilyFromBag() const = 0;
        /// true if profession and soul bags (ItemTemplate::FitsReagentBagSlot) may sit in the reagent bag slot and items of a bag family
        /// may be stored in the reagent bag
        virtual bool ProfessionBagsUseReagentBagSlot() const = 0;
        /// true if putting a weapon in a hand starts that hand's swing from the beginning
        virtual bool EquipRestartsSwingTimer() const = 0;
        /// true if a new bag a player receives goes straight into a free bag slot (Player::CanStoreItem)
        virtual bool AutoEquipNewBags() const = 0;
        /// true if resurrection recasts the equip spells that were lost on death
        virtual bool RecastEquipSpellsOnResurrect() const = 0;
        /// true if entering an area recasts the zone limited equip spells of the gear that are allowed there
        virtual bool ReappliesZoneLimitedEquipSpells() const = 0;

        // Price, auctions, disenchanting

        /// vendor sell price of one item
        virtual uint32 SellPrice(ItemTemplate const* proto, uint32 quality, uint32 itemLevel) const = 0;
        /// auction deposit of a commodity listing per MinAuctionTime (depositRate: AuctionHouse.db2 DepositRate, percent)
        virtual uint64 CommodityAuctionDeposit(uint32 sellPrice, uint32 quantity, uint32 depositRate) const = 0;
        /// auction deposit of an item listing per MinAuctionTime
        virtual uint64 ItemAuctionDeposit(uint32 sellPrice, uint32 depositRate) const = 0;
        /// true if an ITEM_FLAG2_DISENCHANT_TO_LOOT_TABLE item disenchants into its own disenchant_loot_template entry when it has one
        virtual bool DisenchantToOwnLootTable() const = 0;
        /// shortest auction duration in seconds; the deposit is charged per this time
        virtual uint32 MinAuctionTime() const = 0;
        /// true if an auction may be listed for runTime minutes
        virtual bool IsValidAuctionRunTime(uint32 runTime) const = 0;
        /// true if bids and listing prices must be whole silver
        virtual bool AuctionPricesInWholeSilver() const = 0;
        /// true if vendor prices are rounded up to whole copper (at least 1); false: the price per item times the count, truncated
        virtual bool VendorPricesRoundUp() const = 0;
        /// price factor of a vendor at the given reputation rank with the vendor's faction
        virtual float ReputationPriceFactor(ReputationRank rank) const = 0;
    };
}

#endif // TRINITYCORE_ITEM_RULES_H
