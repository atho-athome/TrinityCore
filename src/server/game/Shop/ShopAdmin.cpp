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
#include "CharacterCache.h"
#include "DatabaseEnv.h"
#include "Log.h"
#include "Mail.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "SharedDefines.h"
#include "StringFormat.h"

namespace Trinity::Shop
{
ShopCounts ReloadShop()
{
    sObjectMgr->LoadShop();
    return { .Tabs = uint32(sObjectMgr->GetShopGroups().size()), .Products = uint32(sObjectMgr->GetShopProducts().size()) };
}

namespace
{
class DatabaseGoldListingStore final : public GoldListingStore
{
public:
    Optional<CancelledGoldListing> Find(uint32 listingId) override
    {
        CharacterDatabasePreparedStatement* select = CharacterDatabase.GetPreparedStatement(CHAR_SEL_SHOP_GOLD_LISTING);
        select->setUInt32(0, listingId);
        PreparedQueryResult result = CharacterDatabase.Query(select);
        if (!result)
            return {};

        return CancelledGoldListing{ .ListingId = listingId, .SellerAccount = (*result)[0].GetUInt32(), .SellerGuid = (*result)[1].GetUInt64(),
            .Gold = (*result)[2].GetUInt32() };
    }

    bool IsLivingSeller(uint64 sellerGuid) override
    {
        CharacterCacheEntry const* character = sCharacterCache->GetCharacterCacheByGuid(ObjectGuid::Create<HighGuid::Player>(sellerGuid));
        return character && !character->IsDeleted;
    }

    GuardedCommitResult RemoveAndRefund(CancelledGoldListing const& listing) override
    {
        Player* online = ObjectAccessor::FindConnectedPlayer(ObjectGuid::Create<HighGuid::Player>(listing.SellerGuid));
        uint8 unreadBefore = online ? online->unReadMails : 0;

        CharacterDatabasePreparedStatement* remove = CharacterDatabase.GetPreparedStatement(CHAR_DEL_SHOP_GOLD_LISTING);
        remove->setUInt32(0, listing.ListingId);

        CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
        uint64 mailId = MailDraft("Gold Market", Trinity::StringFormat("Your Gold Market listing of {} gold was removed. Here is your gold.", listing.Gold))
            .AddMoney(uint64(listing.Gold) * GOLD)
            .SendMailTo(trans, MailReceiver(online, listing.SellerGuid), MailSender(MAIL_NORMAL, UI64LIT(0), MAIL_STATIONERY_GM), MAIL_CHECK_MASK_NOT_RETURNABLE);

        GuardedCommitResult committed = CharacterDatabase.DirectCommitGuardedTransaction(remove, trans);
        if (committed != GuardedCommitResult::Committed && online)
        {
            if (Mail* mail = online->GetMail(mailId))
            {
                online->RemoveMail(mailId);
                delete mail;
            }
            online->unReadMails = unreadBefore;
        }

        return committed;
    }
};
}

CancelGoldListingResult CancelGoldListing(GoldListingStore& store, uint32 listingId)
{
    Optional<CancelledGoldListing> listing = store.Find(listingId);
    if (!listing)
        return { .Status = CancelGoldListingStatus::NotFound, .Listing = { .ListingId = listingId } };

    if (!listing->SellerGuid || !store.IsLivingSeller(listing->SellerGuid))
        return { .Status = CancelGoldListingStatus::SellerGone, .Listing = *listing };

    switch (store.RemoveAndRefund(*listing))
    {
        case GuardedCommitResult::Committed:
            return { .Status = CancelGoldListingStatus::Cancelled, .Listing = *listing };
        case GuardedCommitResult::GuardMissed:
            return { .Status = CancelGoldListingStatus::NotFound, .Listing = *listing };
        case GuardedCommitResult::Failed:
        default:
            return { .Status = CancelGoldListingStatus::Failed, .Listing = *listing };
    }
}

CancelGoldListingResult CancelGoldListing(uint32 listingId)
{
    DatabaseGoldListingStore store;
    CancelGoldListingResult result = CancelGoldListing(store, listingId);
    if (result.Status == CancelGoldListingStatus::Cancelled)
        TC_LOG_INFO("entities.player", "Shop: Gold Market listing {} ({} gold) of account {} removed, gold mailed to {}", listingId, result.Listing.Gold,
            result.Listing.SellerAccount, result.Listing.SellerGuid);
    else if (result.Status == CancelGoldListingStatus::Failed)
        TC_LOG_ERROR("entities.player", "Shop: Gold Market listing {} ({} gold) of account {} failed: the listing removal and the refund mail were committed together or not at all", listingId,
            result.Listing.Gold, result.Listing.SellerAccount);
    return result;
}
}
