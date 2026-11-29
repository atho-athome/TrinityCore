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
#include "ForeverItemRules.h"
#include "Common.h"
#include "DB2Stores.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "Player.h"
#include "ReputationDiscount.h"
#include "World.h"
#include <algorithm>
#include <cmath>

namespace Trinity::Rules
{
    // Classic 1.60 (WoW Forever): the equipped damage range, the table DPS spread by the item's damage variance plus the item's
    // QualityModifier per second (a negative one on Benediction and three AQ20 weapons), the low end rounded down, the high end to nearest,
    // a negative end made 1 (wowsims/forever, MIT, tools/database/dbc/item_damage.go WeaponDamage, EV-0097). Retail left QualityModifier out.
    void ForeverItemRules::WeaponDamage(Item const& item, Player const* owner, float& minDamage, float& maxDamage) const
    {
        minDamage = maxDamage = 0.0f;
        ItemTemplate const* proto = item.GetTemplate();
        // a classic_item_damage row is already the in-game range (caster share and QualityModifier included)
        if (proto->ClassicMinDamage > 0.0f && proto->GetDelay())
        {
            proto->GetDamage(item.GetItemLevel(owner), minDamage, maxDamage);
            return;
        }

        float const dps = item.GetClassicWeaponDPS(owner);
        if (dps <= 0.0f)
            return;

        float const speed = proto->GetDelay() * 0.001f;
        float const qualityModifier = proto->GetQualityModifier() * speed;
        float low = dps * speed * (1.0f - proto->GetDmgVariance() * 0.5f) + qualityModifier;
        float high = dps * speed * (1.0f + proto->GetDmgVariance() * 0.5f) + qualityModifier;
        if (low < 0.0f)
            low = 1.0f;
        if (high < 0.0f)
            high = 1.0f;
        minDamage = std::floor(low);
        maxDamage = std::floor(high + 0.5f);
    }

    // Classic 1.60 (WoW Forever): an armor item's ItemSparse QualityModifier is its green bonus armor, the "+60 Armor" line under Tree Bark
    // Jacket's "44 Armor" (44 + 60 = its vanilla 104). The core read only the table armor, so 491 items in wowsims' item list lost it
    // (Heavy Mithril Breastplate +90, Green Iron Hauberk +120). It counts as item armor, as ITEM_MOD_EXTRA_ARMOR does (wowsims/forever, MIT,
    // tools/database/dbc/item.go GetStats; the tooltip of item 1486)
    float ForeverItemRules::BonusArmor(ItemTemplate const& proto) const
    {
        return proto.GetClassicBonusArmor();
    }

    // Classic 1.60 (WoW Forever): a caster weapon's implicit spell power, or healing and damage (ItemTemplate::GetClassicCasterPower,
    // EV-0112); the client's tooltip shows it, the server never gave it
    void ForeverItemRules::CasterPower(ItemTemplate const& proto, uint32 itemLevel, int32& spellPower, int32& healing, int32& damage) const
    {
        proto.GetClassicCasterPower(itemLevel, spellPower, healing, damage);
    }

    // Classic 1.60 (vanilla, VMaNGOS): shield block value (item_classic_block) + block value of the gear + strength / 20 - 1
    int32 ForeverItemRules::ShieldBlock(Player const& player, uint32 /*shieldArmor*/) const
    {
        return int32(player.GetClassicShieldBlockValue());
    }

    // Classic 1.60: Thrown (SkillLine 176) is a weapon skill again; retail dropped it, so a thrown weapon had no skill at all:
    // it never missed and its skill never rose (Discord, checkitout1333 2026-11-17, an Undead rogue's Thrown stayed at 1)
    uint32 ForeverItemRules::ThrownWeaponSkill() const
    {
        return 176;
    }

    // Classic 1.60: every ranged weapon (bow, gun, crossbow, thrown, wand) takes the fifth column, as the client's tooltip does;
    // retail gives bows, guns and thrown the two-hand column and wands the one-hand one. With the client's RandPropPoints and
    // ItemSparse: Ragefire Wand 7513 (item level 40, rare) +3 Intellect (one-hand column: +4), Mithril Blunderbuss 10508 (41,
    // uncommon) +5 Agility (two-hand column: +17). Found by the Everlake core (GPL); our own code.
    uint32 ForeverItemRules::RangedRandomPropertyIndex(uint32 /*inventoryType*/, uint32 /*subClass*/) const
    {
        return 4;
    }

    // Classic 1.60: the vanilla item stats "Increases healing done by up to X", "... and damage done by up to Y for all magical spells"
    // (Player::_ApplyClassicSpellHealingOrDamageMod) and the shield block value of the gear (Player::GetClassicShieldBlockValue)
    bool ForeverItemRules::SpellHealingDamageAndBlockValueStats() const
    {
        return true;
    }

    // Classic 1.60 (WoW Forever): in Cat or Bear Form only the paw's white swings roll the weapon's chance-on-hit spell; Cat Form
    // specials rolled Rot-Covered Harpoon's Rot 0 times in 196 where 4.7 were expected (wowsims/forever, MIT, docs/evidence
    // EV-0122)
    bool ForeverItemRules::FeralSpecialsSkipWeaponProcs() const
    {
        return true;
    }

    // Classic 1.60: chance-on-hit spells with no chance in the data (Jang'thraze, Digmaster 5000, ...) use the weapon speed rate like vanilla
    bool ForeverItemRules::UnsetWeaponProcChanceUsesWeaponRate() const
    {
        return true;
    }

    // Forever points the enchantment of every Windfury and Flametongue Weapon rank at one dummy aura that nothing scripts
    // (ClassicWeaponImbue.h), so Player::CastItemCombatSpell casts the rank's own spell
    bool ForeverItemRules::ScriptedWeaponImbues() const
    {
        return true;
    }

    // Classic 1.60 (WoW Forever): Shadow Oil (enchant 25, Shadow Bolt 350026) procs at its 15% at most once every 10 s, a cooldown
    // the client states nowhere (wowsims/forever, MIT, docs/evidence EV-0016)
    Milliseconds ForeverItemRules::CombatEnchantProcCooldown(uint32 enchantId) const
    {
        return enchantId == 25 ? 10s : 0ms;
    }

    // Classic 1.60 poisons (vMaNGOS Player::CastItemCombatSpell): each application uses a charge, the last one removes the poison
    bool ForeverItemRules::TemporaryEnchantProcsUseCharges() const
    {
        return true;
    }

    // Classic 1.60: a profession bag lists the families it holds in its own BagFamily (see ItemCanGoIntoBag)
    bool ForeverItemRules::BagFamilyFromBag() const
    {
        return true;
    }

    // Classic 1.60: a profession or soul bag may sit in the reagent bag slot too (ITEM_FLAG5_CLASSIC_FITS_REAGENT_BAG_SLOT)
    bool ForeverItemRules::ProfessionBagsUseReagentBagSlot() const
    {
        return true;
    }

    // Classic 1.60: a weapon put in a hand starts that hand's swing from the beginning (vanilla; live's main hand does this, and its
    // off-hand starting at about 45% is reported as a bug: forever-bugs #126). Our timers kept running through the swap, so a swap
    // right after a swing gave a free early swing with the new weapon.
    bool ForeverItemRules::EquipRestartsSwingTimer() const
    {
        return true;
    }

    // Classic 1.60 (WoW Forever, Blizzard notes of 2 November 2026): new bags are no longer equipped automatically; the player
    // puts them on by hand. Classic.AutoEquipNewBags = 1 brings the old behaviour back.
    bool ForeverItemRules::AutoEquipNewBags() const
    {
        return sWorld->getBoolConfig(CONFIG_CLASSIC_AUTO_EQUIP_NEW_BAGS);
    }

    // Classic 1.60: equip spells that fell off on death come back with the resurrection
    bool ForeverItemRules::RecastEquipSpellsOnResurrect() const
    {
        return true;
    }

    // Classic 1.60: zone limited equip spells come back when entering an area where they work
    bool ForeverItemRules::ReappliesZoneLimitedEquipSpells() const
    {
        return true;
    }

    // Classic: the item's own sell price, the one its tooltip shows, wins whenever it has one. 919 client items have no
    // gold-cost override flag, and the retail item level formula gives most of them a different price than their own
    uint32 ForeverItemRules::SellPrice(ItemTemplate const* proto, uint32 quality, uint32 itemLevel) const
    {
        if (uint32 sellPrice = proto->GetSellPrice())
            return sellPrice;

        // No price and the gold-cost override flag: the game marks the item as unsellable
        if (proto->HasFlag(ITEM_FLAG2_OVERRIDE_GOLD_COST))
            return 0;

        // No price and no override flag (the Forever quest reward greens, e.g. 282064 Tim's Lost Rib): live prices these with the
        // item level formula, so they sell and disenchant there (412 copper for Tim's Lost Rib, the same as live). Items the
        // formula does not cover (quest items, consumables, anything not worn) keep no price
        bool standardPrice = false;
        uint32 cost = Item::GetBuyPrice(proto, quality, itemLevel, standardPrice);
        if (!standardPrice || !cost)
            return 0;

        ItemClassEntry const* classEntry = sDB2Manager.GetItemClassByOldEnum(proto->GetClass());
        if (!classEntry)
            return 0;

        return uint32(cost * classEntry->PriceModifier / proto->GetBuyCount());
    }

    // Classic 1.60: deposit DepositRate% of the vendor price per 2 hours (AuctionHouse.db2: 5 at the faction houses, 25 at the
    // neutral goblin house, like vanilla), at least 1 copper, no silver rounding
    uint64 ForeverItemRules::CommodityAuctionDeposit(uint32 sellPrice, uint32 quantity, uint32 depositRate) const
    {
        return uint64(std::max(1.0, std::floor(depositRate / 100.0 * quantity * sellPrice)));
    }

    uint64 ForeverItemRules::ItemAuctionDeposit(uint32 sellPrice, uint32 depositRate) const
    {
        return uint64(std::max(1.0, std::floor(sellPrice * (depositRate / 100.0))));
    }

    // Classic 1.60: WoW Forever flags a few items ITEM_FLAG2_DISENCHANT_TO_LOOT_TABLE: the enchanting lesson items (Hexed Pendant,
    // Crude Wax Effigy), which no ItemDisenchantLoot row covers (trade goods), and some Hyjal epics (Item::HasOwnDisenchantLoot)
    bool ForeverItemRules::DisenchantToOwnLootTable() const
    {
        return true;
    }

    // Classic 1.60: auctions run 2, 8 or 24 hours (retail 12, 24 or 48)
    uint32 ForeverItemRules::MinAuctionTime() const
    {
        return 2 * HOUR;
    }

    bool ForeverItemRules::IsValidAuctionRunTime(uint32 runTime) const
    {
        switch (runTime)
        {
            case 1 * (2 * HOUR) / MINUTE:
            case 4 * (2 * HOUR) / MINUTE:
            case 12 * (2 * HOUR) / MINUTE:
                return true;
            default:
                return false;
        }
    }

    // Classic 1.60: prices and bids may be any copper amount
    bool ForeverItemRules::AuctionPricesInWholeSilver() const
    {
        return false;
    }

    // Classic 1.60: fractional prices round up, nothing is sold for 0
    bool ForeverItemRules::VendorPricesRoundUp() const
    {
        return true;
    }

    // Classic 1.60: vanilla discounts (see Trinity::Reputation::PriceFactor)
    float ForeverItemRules::ReputationPriceFactor(ReputationRank rank) const
    {
        return Trinity::Reputation::PriceFactor(rank);
    }
}
