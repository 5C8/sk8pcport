// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::CACPricetag: the price, discount and ownership state of a create-a-character part.

#ifndef BE_CAC_CACPRICETAG_H
#define BE_CAC_CACPRICETAG_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be_cac.h"

namespace Sk8 {
namespace BE {

/// Price tag of a create-a-character part for one player: cost before and after the sponsor discount, the
/// player's cash, and whether the part is owned, locked or sponsored (Set fills it from the part and player).
class CACPricetag
{
    _CACPartID mPartID;
    bool mSponsored;
    bool mOwned;
    bool mLocked;
    int mDiscountPercent;
    int mPlayerCash;
    int mItemCost;
    int mDiscountedCost;
    unsigned int mManufacturer;

public:
    CACPricetag();

    ~CACPricetag();

    void Default();

    void Set(const _CACPartID &partid, PLAYERS player);

    void ApplyDiscount(unsigned int discountPercentage);

    bool Locked() const
    {
        return mLocked;
    }

    bool Unlocked() const
    {
        return !mLocked;
    }

    bool Sponsored() const;

    bool Owned() const
    {
        return mOwned;
    }

    bool Affordable() const
    {
        return Cost() <= mPlayerCash;
    }

    bool IsValid() const
    {
        return mPartID != kInvalidPartID;
    }

    unsigned int Manufacturer() const
    {
        return mManufacturer;
    }

    int Cost() const
    {
        return mDiscountedCost;
    }

    float FloatCost() const
    {
        return static_cast<float>(mDiscountedCost);
    }

    int UndiscountedCost() const
    {
        return mItemCost;
    }

    int BalanceAfterPurchase() const;

    float FloatBalanceAfterPurchase() const
    {
        return static_cast<float>(mPlayerCash - mDiscountedCost);
    }

    int BalanceBeforePurchase() const
    {
        return mPlayerCash;
    }

    float FloatBalanceBeforePurchase() const
    {
        return static_cast<float>(mPlayerCash);
    }
};

} // namespace BE
} // namespace Sk8

#endif // BE_CAC_CACPRICETAG_H
