// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::CACBrandSelectorInfo: the brand grid of Create-a-Character (brands of a part slot, with item counts).

#ifndef BE_BESTATES_CAC_CACBRANDSELECTORINFO_H
#define BE_BESTATES_CAC_CACBRANDSELECTORINFO_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/containers/xvector.h"
#include "be/be_online.h"

namespace Sk8 {
namespace BE {

class CACPart;

} // namespace BE

/// Brand selector of Create-a-Character: the brands that have parts for one slot in one skate shop (clip name, total
/// and available item counts, sponsored flag), sorted by localized brand name and browsed as a grid of kMaxColumns columns. In
/// Sk8, not Sk8::BE (BackEndState_CaC::mBrandSelector and every mangled name).
class CACBrandSelectorInfo
{
public:
    /// Whether the brand selector is shown and has the input focus.
    enum eStatus
    {
        eStatus_Inactive = 0,
        eStatus_Active = 1,
        eStatus_Visible = 2,
    };

    /// Flash icon of one brand, by brand HAL hash.
    struct BrandLegend
    {
        const char *flashIconName;
        unsigned int brandHALHash;
    };

    /// One brand entry of the grid.
    struct BrandInfo
    {
        unsigned int brandHAL;
        const char *brandClipName;
        int totalItems;
        int availItems;
        bool isSponsoredBrand;

        // 0x838EDF28
        BrandInfo()
        {
            Default();
        }

        // 0x838EDF58
        void Default()
        {
            brandHAL = 0;
            brandClipName = NULL;
            totalItems = 0;
            availItems = 0;
            isSponsoredBrand = false;
        }
    };

    typedef xcore::xvector<CACBrandSelectorInfo::BrandInfo,9,0> BrandInfoContainer;
private:
    static const unsigned int kMaxColumns = 4;
    static const CACBrandSelectorInfo::BrandLegend mBrandLegend[];
    static const unsigned int mSlotPartsCountHints[14];
    static const unsigned int mSlotBrandsCountHints[14];
    xcore::xvector<CACBrandSelectorInfo::BrandInfo,9,0> mBrandInfo;
    unsigned int mCurIndex;
    CACBrandSelectorInfo::eStatus mStatus;
    BE::PARTSLOT mSlot;
    BE::eCACSkateShopTypes mSkateshop;

public:
    CACBrandSelectorInfo();

    ~CACBrandSelectorInfo();

    void Init(BE::PARTSLOT slot, BE::eCACSkateShopTypes skateshop, BE::PLAYERS playerNum);

    void Purge();

    // 0x838ED848
    void Default()
    {
        Purge();
    }

    bool IsValid() const;

    bool IncRow();

    bool DecRow();

    bool IncCol();

    bool DecCol();

    // 0x838EDB80
    int GetCurrentIndex() const
    {
        return mCurIndex;
    }

    // 0x838ED970
    void SetStatus(CACBrandSelectorInfo::eStatus status)
    {
        mStatus = status;
    }

    // 0x838EDA88
    CACBrandSelectorInfo::eStatus GetStatus() const
    {
        return mStatus;
    }

    // 0x838EDB60
    bool IsActive() const
    {
        return mStatus == eStatus_Active;
    }

    // 0x838EDA98
    bool IsVisible() const
    {
        return mStatus == eStatus_Visible;
    }

    // 0x838EDB40
    bool IsInactive() const
    {
        return mStatus == eStatus_Inactive;
    }

    unsigned int GetCurrentBrandHAL() const;

    const char *GetCurrentBrandClipName() const;

    int GetCurrentItemsCount() const;

    int GetCurrentAvailableCount() const;

    BE::PARTSLOT GetSlot() const;

    // 0x838ED988
    unsigned int Count() const
    {
        return mBrandInfo.size();
    }

    const char *GetBrandClipName(int index) const;

    bool IsSponsored(int index) const;

    int GetItemsCount(int index) const;

    int GetAvailableCount(int index) const;

private:
    const char *GetFlashClipName(unsigned int HAL) const;

    void Insert(const BE::CACPart *pref, eastl::vector<unsigned int,eastl::allocator> &unlockedHashes, unsigned int sponsorHash);

    void ReplaceNonDisplayParts(xcore::xvector<BE::CACPart const *,9,0> &parts, BE::eCACSkateShopTypes skateshop) const;

    void SortBrandsByHAL();

    unsigned int GetMaxPartsHint(BE::PARTSLOT slot) const;

    unsigned int GetBrandCountPerSlotHint(BE::PARTSLOT slot) const;

    unsigned int GetPlayerPartSponsorIDHash() const;
};

} // namespace Sk8

#endif // BE_BESTATES_CAC_CACBRANDSELECTORINFO_H
