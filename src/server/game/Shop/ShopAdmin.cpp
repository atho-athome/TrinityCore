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

#include "ShopAdmin.h"
#include "DatabaseEnv.h"
#include "Log.h"
#include "Mail.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "SharedDefines.h"
#include "StringFormat.h"

namespace Trinity::Shop
{
ShopCounts ReloadShop()
{
    sObjectMgr->LoadShop();
    return { .Tabs = uint32(sObjectMgr->GetShopGroups().size()), .Products = uint32(sObjectMgr->GetShopProducts().size()) };
}

Optional<CancelledGoldListing> CancelGoldListing(uint32 listingId)
{
    CharacterDatabasePreparedStatement* select = CharacterDatabase.GetPreparedStatement(CHAR_SEL_SHOP_GOLD_LISTING);
    select->setUInt32(0, listingId);
    PreparedQueryResult result = CharacterDatabase.Query(select);
    if (!result)
        return {};

    CancelledGoldListing cancelled{ .ListingId = listingId, .SellerAccount = (*result)[0].GetUInt32(), .SellerGuid = (*result)[1].GetUInt64(),
        .Gold = (*result)[2].GetUInt32() };

    CharacterDatabasePreparedStatement* remove = CharacterDatabase.GetPreparedStatement(CHAR_DEL_SHOP_GOLD_LISTING);
    remove->setUInt32(0, listingId);
    if (CharacterDatabase.DirectExecuteAffectedRows(remove) != 1)
        return {};

    if (cancelled.SellerGuid)
    {
        ObjectGuid seller = ObjectGuid::Create<HighGuid::Player>(cancelled.SellerGuid);
        CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
        MailDraft("Gold Market", Trinity::StringFormat("Your Gold Market listing of {} gold was removed. Here is your gold.", cancelled.Gold))
            .AddMoney(uint64(cancelled.Gold) * GOLD)
            .SendMailTo(trans, MailReceiver(ObjectAccessor::FindConnectedPlayer(seller), cancelled.SellerGuid), MailSender(MAIL_NORMAL, UI64LIT(0), MAIL_STATIONERY_GM), MAIL_CHECK_MASK_NOT_RETURNABLE);
        CharacterDatabase.CommitTransaction(trans);
    }

    TC_LOG_INFO("entities.player", "Shop: Gold Market listing {} ({} gold) removed, gold mailed to {}", listingId, cancelled.Gold, cancelled.SellerGuid);
    return cancelled;
}
}
