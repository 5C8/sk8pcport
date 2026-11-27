// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::CACPricetag: the price tag of a create-a-character part for one player (cost, sponsor discount,
/// owned and locked state).

#include "cacpricetag.h"

#include "be_cac.h"
#include "cacpartdb.h"
#include "be/be_profile.h"
#include "be/be_unlockables.h"

enum
{
    kPricetagNoManufacturer = 0x3B0ACA82,  ///< Manufacturer hash of a part without a brand (label unknown).
    kPricetagSponsorDiscount = 100          ///< Discount (percent) on parts of the player's sponsors: free.
};

namespace Sk8 {
namespace BE {

#line 25
// 0x838885F0
CACPricetag::CACPricetag() : mPartID(kInvalidPartID), mSponsored(false), mOwned(false), mLocked(false), mDiscountPercent(0), mPlayerCash(0), mItemCost(0), mDiscountedCost(0), mManufacturer(kPricetagNoManufacturer)
{
    Default();
}
// 0x838886D8
CACPricetag::~CACPricetag()
{
}
// 0x838886E0
void CACPricetag::Default()
{
    mPartID = kInvalidPartID;
    mSponsored = false;
    mOwned = false;
    mLocked = false;
    mDiscountPercent = 0;
    mPlayerCash = 0;
    mItemCost = 0;
    mDiscountedCost = 0;
    mManufacturer = kPricetagNoManufacturer;
}
// 0x83888778
void CACPricetag::Set(const _CACPartID &partid, PLAYERS player)
{
    CACPartDB &db = SingletonHolder<CACPartDB, DynamicMemorySingletonTypeTraits<CACPartDB> >::Get();
    _CACPartID ingameID = kInvalidPartID;
    db.GetInGamePart(ingameID, partid);

    if (mPartID != ingameID) // only refilled when the part changes
    {
        Default();
        mPartID = ingameID;
        if (mPartID != kInvalidPartID)
        {
            const CACPart *displayPart = db.GetPart(partid);
            XCORE_ASSERT_MSG(displayPart != NULL, "CAC PRICE ERROR: Call to get part ref from CACPartDB failed!! PartID given is NOT the invalid part id!");
            if (displayPart == NULL)
            {
                return;
            }


            mManufacturer = displayPart->GetManufacturerHALID();

            ProfileBackEnd *profileBackEnd = static_cast<ProfileBackEnd *>(BackEndManager::GetInterface(BE_MODULE_PROFILE));
            CACBackEnd *cacbe = static_cast<CACBackEnd *>(BackEndManager::GetInterface(BE_MODULE_CAC)); // unused


            mSponsored = false;
            for (int sponsorID = 0; sponsorID < ProfileBackEnd::eSponsorType_Total && !mSponsored; sponsorID++)
            {
                const char *currentSponsor = profileBackEnd->GetSponsor((ProfileBackEnd::eSponsorType)sponsorID);
                if (currentSponsor && *currentSponsor != '\0')
                {
                    mSponsored = db.IsPartSponsoredBy(currentSponsor, displayPart);
                }
            }

            if (mSponsored)
            {
                mDiscountPercent = kPricetagSponsorDiscount;
            }


            mPlayerCash = profileBackEnd->GetTotalCash();

            mDiscountedCost = mItemCost = displayPart->GetCost();

            // Owned parts, and parts of a default group, cost nothing.
            mOwned = CACBackEnd::IsPartOwned(ingameID, player) || displayPart->HasDefaultGroup();
            if (mOwned)
            {
                mDiscountedCost = 0;
            }
            else
            {
                if (mSponsored)
                {

                    ApplyDiscount(mDiscountPercent);
                }

                if (displayPart->HasLockGroup())
                {
                    UnlockablesBackEnd *ulbe = static_cast<UnlockablesBackEnd *>(BackEndManager::GetInterface(BE_MODULE_UNLOCKABLES));
                    mLocked = !ulbe->IsUnlocked(UnlockablesBackEnd::eUNLOCK_CLOTHING, UnlockablesBackEnd::GetStringHash(db.GetLockGroup(displayPart)));
                }
            }
        }
    }
}
/// Applies a discount (at most 100 percent) to the item cost.
// 0x83888A78
void CACPricetag::ApplyDiscount(unsigned int discountPercentage)
{
    if (discountPercentage > 100)
    {
        discountPercentage = 100;
        XCORE_PRINT("FE", "Discount percentage requested to be applied is %d. This is currently unsupported by our economy - change BE::CACPricetag if necessary.\n", discountPercentage);
    }

    mDiscountedCost = (int)(mItemCost * ((100 - discountPercentage) / 100.0f));
}

} // namespace BE
} // namespace Sk8
