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

#ifndef TRINITYCORE_SHOP_ADMIN_H
#define TRINITYCORE_SHOP_ADMIN_H

#include "Define.h"
#include "Optional.h"

namespace Trinity::Shop
{
struct ShopCounts
{
    uint32 Tabs = 0;
    uint32 Products = 0;
};

struct CancelledGoldListing
{
    uint32 ListingId = 0;
    uint32 SellerAccount = 0;
    uint64 SellerGuid = 0;
    uint32 Gold = 0;
};

TC_GAME_API ShopCounts ReloadShop();
TC_GAME_API Optional<CancelledGoldListing> CancelGoldListing(uint32 listingId);
}

#endif
