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

#include "tc_catch2.h"

#include "AdminService.h"
#include "ShopAdmin.h"
#include <map>
#include <set>

using namespace Trinity::Shop;

namespace
{
class FakeGoldListingStore final : public GoldListingStore
{
public:
    Optional<CancelledGoldListing> Find(uint32 listingId) override
    {
        auto itr = Listings.find(listingId);
        if (itr == Listings.end())
            return {};
        return itr->second;
    }

    bool IsLivingSeller(uint64 sellerGuid) override
    {
        return LivingSellers.contains(sellerGuid);
    }

    GuardedCommitResult RemoveAndRefund(CancelledGoldListing const& listing) override
    {
        ++RemoveCalls;
        if (Outcome != GuardedCommitResult::Committed)
            return Outcome;
        if (!Listings.erase(listing.ListingId))
            return GuardedCommitResult::GuardMissed;
        RefundedGold[listing.SellerGuid] += listing.Gold;
        return GuardedCommitResult::Committed;
    }

    std::map<uint32, CancelledGoldListing> Listings;
    std::set<uint64> LivingSellers;
    std::map<uint64, uint64> RefundedGold;
    GuardedCommitResult Outcome = GuardedCommitResult::Committed;
    uint32 RemoveCalls = 0;
};

FakeGoldListingStore StoreWithListing()
{
    FakeGoldListingStore store;
    store.Listings[12] = { .ListingId = 12, .SellerAccount = 5, .SellerGuid = 77, .Gold = 150 };
    store.LivingSellers.insert(77);
    return store;
}
}

TEST_CASE("Cancelling a Gold Market listing twice mails the gold back once", "[admin][security]")
{
    FakeGoldListingStore store = StoreWithListing();

    CancelGoldListingResult first = CancelGoldListing(store, 12);
    CancelGoldListingResult second = CancelGoldListing(store, 12);

    CHECK(first.Status == CancelGoldListingStatus::Cancelled);
    CHECK(first.Listing.Gold == 150);
    CHECK(second.Status == CancelGoldListingStatus::NotFound);
    CHECK(store.RefundedGold[77] == 150);
    CHECK(store.RemoveCalls == 1);
}

TEST_CASE("A Gold Market listing sold between lookup and removal is not found and refunds nothing", "[admin][security]")
{
    FakeGoldListingStore store = StoreWithListing();
    store.Outcome = GuardedCommitResult::GuardMissed;

    CancelGoldListingResult result = CancelGoldListing(store, 12);

    CHECK(result.Status == CancelGoldListingStatus::NotFound);
    CHECK(store.RefundedGold.empty());

    Trinity::Admin::AdminResponse answer = Trinity::Admin::CancelGoldListingAnswer("r", result);
    CHECK(Trinity::Admin::HttpStatusFor(answer) == 404);
    REQUIRE(std::holds_alternative<Trinity::Admin::Rejection>(answer.Result));
    CHECK(std::get<Trinity::Admin::Rejection>(answer.Result).Detail == Trinity::Admin::RejectionDetail::GoldListingNotFound);
}

TEST_CASE("A Gold Market listing whose seller is deleted is kept instead of mailing the gold to nobody", "[admin][security]")
{
    for (uint64 seller : { uint64(77), uint64(0) })
    {
        FakeGoldListingStore store = StoreWithListing();
        store.Listings[12].SellerGuid = seller;
        store.LivingSellers.clear();

        CancelGoldListingResult result = CancelGoldListing(store, 12);

        CHECK(result.Status == CancelGoldListingStatus::SellerGone);
        CHECK(store.RemoveCalls == 0);
        CHECK(store.Listings.contains(12));

        Trinity::Admin::AdminResponse answer = Trinity::Admin::CancelGoldListingAnswer("r", result);
        CHECK(Trinity::Admin::HttpStatusFor(answer) == 404);
        REQUIRE(std::holds_alternative<Trinity::Admin::Rejection>(answer.Result));
        CHECK(std::get<Trinity::Admin::Rejection>(answer.Result).Detail == Trinity::Admin::RejectionDetail::CharacterNotFound);
    }
}

TEST_CASE("A database error while cancelling a Gold Market listing is an internal error, not a missing listing", "[admin][security]")
{
    FakeGoldListingStore store = StoreWithListing();
    store.Outcome = GuardedCommitResult::Failed;

    CancelGoldListingResult result = CancelGoldListing(store, 12);

    CHECK(result.Status == CancelGoldListingStatus::Failed);
    CHECK(store.Listings.contains(12));

    Trinity::Admin::AdminResponse answer = Trinity::Admin::CancelGoldListingAnswer("r", result);
    REQUIRE(std::holds_alternative<Trinity::Admin::Rejection>(answer.Result));
    CHECK(std::get<Trinity::Admin::Rejection>(answer.Result).Code == Trinity::Admin::RejectionCode::Internal);
    CHECK(Trinity::Admin::HttpStatusFor(answer) == 500);
}

TEST_CASE("A cancelled Gold Market listing is answered with the listing, its seller and the gold", "[admin]")
{
    FakeGoldListingStore store = StoreWithListing();

    Trinity::Admin::AdminResponse answer = Trinity::Admin::CancelGoldListingAnswer("req-49", CancelGoldListing(store, 12));

    CHECK(Trinity::Admin::ToJson(answer) == R"({"requestId":"req-49","cancelGoldListing":{"listingId":12,"sellerAccount":5,"sellerGuid":"77","gold":150}})");
}
