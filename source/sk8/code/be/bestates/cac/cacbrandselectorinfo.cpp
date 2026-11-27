// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::CACBrandSelectorInfo: the brand grid of Create-a-Character (brands with parts for a slot, item counts).
#include "cacbrandselectorinfo.h"

#include "be/be_profile.h"
#include "be/be_unlockables.h"
#include "be/cac/be_cac.h"
#include "be/cac/cacpartdb.h"
#include "EASTL/algorithm.h"
#include "EASTL/sort.h"
#include "Localizer/localizer.hpp"

namespace Sk8 {

const CACBrandSelectorInfo::BrandLegend CACBrandSelectorInfo::mBrandLegend[53] = {
    { "sponsor_Adidas", 0xdd99ef3cu },
    { "sponsor_Alien", 0xf73798ffu },
    { "sponsor_Almost", 0xde2d15e6u },
    { "sponsor_Autobahn", 0xe2e0cce8u },
    { "sponsor_Baker", 0xf743b1dbu },
    { "sponsor_Bands", 0xf743be7eu },
    { "sponsor_BlackLabel", 0xfb1613f3u },
    { "sponsor_Chocolate", 0x8cab8f28u },
    { "sponsor_Circa", 0xf75a4ad8u },
    { "sponsor_DC", 0x4db4287du },
    { "sponsor_Destructo", 0x982e68b3u },
    { "sponsor_Diamond", 0x82e4beb2u },
    { "sponsor_DVS", 0x4393ae3u },
    { "sponsor_Emerica", 0xd97ea2ecu },
    { "sponsor_Enjoi", 0xf781194bu },
    { "sponsor_Es", 0x4db428aeu },
    { "sponsor_Etnies", 0xe812ed7eu },
    { "sponsor_Fallen", 0xe90f3888u },
    { "sponsor_Fillmore", 0xd195d2b0u },
    { "sponsor_Flip", 0x8b618481u },
    { "sponsor_FourStar", 0xf6505f64u },
    { "sponsor_generic", 0x6165ba13u },
    { "sponsor_Girl", 0x8b620544u },
    { "sponsor_Globe", 0xf7a4451fu },
    { "sponsor_Gold", 0x8b621dfcu },
    { "sponsor_Hubba", 0xf7bb15b8u },
    { "sponsor_IceCream", 0xb7897d0fu },
    { "sponsor_Independent", 0xb2eb0060u },
    { "sponsor_Ipath", 0xf7ca6e6cu },
    { "sponsor_Kr3W", 0x8b645b6fu },
    { "sponsor_Krooked", 0xb3b93345u },
    { "sponsor_Lakai", 0xf7f8a658u },
    { "sponsor_Matix", 0xf80ae639u },
    { "sponsor_Momentum", 0x17173088u },
    { "sponsor_Mystery", 0x5e4cd153u },
    { "sponsor_Nike", 0x8b65dafdu },
    { "sponsor_Nixon", 0xf8217382u },
    { "sponsor_Osiris", 0xff51d42fu },
    { "sponsor_PlanB", 0xf846e7a3u },
    { "sponsor_Real", 0x8b67fa3au },
    { "sponsor_Royal", 0xf86d223du },
    { "sponsor_Silver", 0x7f3374bu },
    { "sponsor_SKATE", 0xf87ca58eu },
    { "sponsor_SkateMag", 0x51c5b303u },
    { "sponsor_Spitfire", 0xe552a55cu },
    { "sponsor_Supra", 0xf88260e1u },
    { "sponsor_Thrasher", 0x7d704b57u },
    { "sponsor_Thunder", 0x519da8b0u },
    { "sponsor_unspecified", 0x3b0aca82u },
    { "sponsor_URAM", 0x8b69908bu },
    { "sponsor_Venture", 0xe41790ffu },
    { "sponsor_Volcom", 0xf5ef4a6u },
    { "sponsor_Zero", 0x8b6c5f76u }
};
const unsigned int CACBrandSelectorInfo::mSlotPartsCountHints[14] = {
    0x18u,
    7,
    0x97u,
    5,
    0x51u,
    0x65u,
    0x20u,
    0x2bu,
    0x488u,
    0x9eu,
    0x1bu,
    0x55u,
    0x49cu,
    0xfu
};
const unsigned int CACBrandSelectorInfo::mSlotBrandsCountHints[14] = {
    0,
    1,
    0x11u,
    1,
    0,
    0x24u,
    0,
    1,
    0,
    0xfu,
    7,
    0x10u,
    0x33u,
    1
};

// 0x838B0890
CACBrandSelectorInfo::CACBrandSelectorInfo()
    : mBrandInfo(),
      mCurIndex(0),
      mStatus(eStatus_Inactive),
      mSlot(BE::MAX_PARTSLOT),
      mSkateshop(BE::eCACSkateShopTypes_All)
{
}

// 0x838B08F0
CACBrandSelectorInfo::~CACBrandSelectorInfo()
{
    Purge();
}

/**
  \brief Builds the brand list of a slot for a skate shop (the backpack lists the player's owned
         parts, a shop its whole stock): one entry per brand with its total and unlocked item counts,
         flagging the player's sponsor. Nothing happens when slot and shop are the current ones.
  \param slot       Part slot.
  \param skateshop  Shop, or eCACSkateShopTypes_Backpack.
  \param playerNum  Player whose owned parts the backpack lists.
*/
// 0x838B0920
void CACBrandSelectorInfo::Init(BE::PARTSLOT slot, BE::eCACSkateShopTypes skateshop, BE::PLAYERS playerNum)
{
    if (mSlot == slot && mSkateshop == skateshop)
    {
        return;
    }
    else
    {
        Purge();
        mSlot = slot;
        mSkateshop = skateshop;

        BE::CACPartDB &db = SingletonHolder<BE::CACPartDB, DynamicMemorySingletonTypeTraits<BE::CACPartDB> >::Get();

        xcore::xvector<const BE::CACPart *, 9, 0> parts;
        parts.reserve(GetMaxPartsHint(slot));

        switch (skateshop)
        {
        case BE::eCACSkateShopTypes_Backpack:
            {
                BE::CACBackEnd *cacbe = (BE::CACBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_CAC);
                eastl::vector<BE::_CACPartID> partids;
                cacbe->GetOwnedPartList(partids, slot, true, playerNum);
                db.ConvertToPartRefList(parts, partids);
            }
            break;
        default:
            db.GetParts(parts, slot, 0u);
        }

        ReplaceNonDisplayParts(parts, skateshop);

        unsigned int sponsorHash = GetPlayerPartSponsorIDHash();

        // Unlocked clothing hashes, sorted for Insert's binary search.
        BE::UnlockablesBackEnd *ulbe = (BE::UnlockablesBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_UNLOCKABLES);
        eastl::vector<unsigned int> unlockHashes;
        unlockHashes.reserve(ulbe->GetNumberOfUnlocks(BE::UnlockablesBackEnd::eUNLOCK_CLOTHING));
        ulbe->GetAllUnlockedHashes(unlockHashes, BE::UnlockablesBackEnd::eUNLOCK_CLOTHING);
        eastl::sort(unlockHashes.begin(), unlockHashes.end());

        xcore::xvector<const BE::CACPart *, 9, 0>::iterator iter;
        xcore::xvector<const BE::CACPart *, 9, 0>::iterator endlist;
        for (iter = parts.begin(), endlist = parts.end();
             iter != endlist; ++iter)
        {
            Insert(*iter, unlockHashes, sponsorHash);
        }
    }
}

/// Empties the brand list and forgets the slot and shop.
// 0x838B0B40
void CACBrandSelectorInfo::Purge()
{
    mBrandInfo.clear();
    mStatus = eStatus_Inactive;
    mCurIndex = 0;
    mSlot = BE::MAX_PARTSLOT;
    mSkateshop = BE::eCACSkateShopTypes_All;
}

/// Moves one row down the grid; fails (index unchanged) past the last brand.
// 0x838B0B98
bool CACBrandSelectorInfo::IncRow()
{
    mCurIndex += kMaxColumns;
    if (mCurIndex >= mBrandInfo.size())
    {
        mCurIndex -= kMaxColumns;
        return false;
    }

    return true;
}

/// Moves one row up the grid; fails on the first row.
// 0x838B0C10
bool CACBrandSelectorInfo::DecRow()
{
    if (mCurIndex >= kMaxColumns)
    {
        mCurIndex -= kMaxColumns;
        return true;
    }

    return false;
}

/// Moves one column right; fails (index unchanged) at a row's end or past the last brand.
// 0x838B0C48
bool CACBrandSelectorInfo::IncCol()
{
    ++mCurIndex;
    if (mCurIndex % kMaxColumns == 0 || mCurIndex >= mBrandInfo.size())
    {
        --mCurIndex;
        return false;
    }

    return true;
}

/// Moves one column left; fails at a row's start.
// 0x838B0CD8
bool CACBrandSelectorInfo::DecCol()
{
    if (mCurIndex % kMaxColumns != 0)
    {
        --mCurIndex;
        return true;
    }

    return false;
}

// 0x838B0D20
unsigned int CACBrandSelectorInfo::GetCurrentBrandHAL() const
{
    return mBrandInfo.at(mCurIndex).brandHAL;
}

// 0x838B0D58
const char *CACBrandSelectorInfo::GetCurrentBrandClipName() const
{
    return mBrandInfo.at(mCurIndex).brandClipName;
}

// 0x838B0D90
int CACBrandSelectorInfo::GetCurrentItemsCount() const
{
    return mBrandInfo.at(mCurIndex).totalItems;
}

// 0x838B0DC8
int CACBrandSelectorInfo::GetCurrentAvailableCount() const
{
    return mBrandInfo.at(mCurIndex).availItems;
}

/// Flash clip of the brand at a grid index (NULL when out of range).
// 0x838B0E00
const char *CACBrandSelectorInfo::GetBrandClipName(int index) const
{
    if (index >= 0 && index < (int)mBrandInfo.size())
    {
        return mBrandInfo.at(index).brandClipName;
    }

    return NULL;
}

// 0x838B0E60
bool CACBrandSelectorInfo::IsSponsored(int index) const
{
    if (index >= 0 && index < (int)mBrandInfo.size())
    {
        return mBrandInfo.at(index).isSponsoredBrand;
    }

    return false;
}

/**
  \brief Counts a part into its brand's entry (added in sorted place if new): every part adds to the
         total; parts without a lock group, or whose lock group is unlocked, add to the available count.
  \param pref            The part.
  \param unlockedHashes  Sorted hashes of the unlocked clothing lock groups.
  \param sponsorHash     Hash of the player's sponsor for this slot (0: none).
*/
// 0x838B0EC0
void CACBrandSelectorInfo::Insert(const BE::CACPart *pref, eastl::vector<unsigned int, eastl::allocator> &unlockedHashes, unsigned int sponsorHash)
{
    /// Orders brand entries by their localized brand names (lower_bound comparator).
    struct S
    {
        // 0x838B10C0: `Insert'::`2'::S::Compare
        static bool Compare(const BrandInfo &bref, const unsigned int &halHash)
        {
            char loc_str1[256] = { 0 };
            char loc_str2[256] = { 0 };
            EA::Localizer::LocalizerManager::FormatString(loc_str1, bref.brandHAL);
            EA::Localizer::LocalizerManager::FormatString(loc_str2, halHash);

            // SortAsciiStringCompare is a qsort comparator: it takes pointers to the strings.
            const char *loc_ref1 = loc_str1;
            const char *loc_ref2 = loc_str2;

            int cmp = EA::Localizer::LocalizerManager::SortAsciiStringCompare(&loc_ref1, &loc_ref2);
            return cmp < 0;
        }
    };

    unsigned int manuHAL = pref->GetManufacturerHALID();
    BrandInfo *foundBrand = eastl::lower_bound(mBrandInfo.begin(), mBrandInfo.end(), manuHAL, S::Compare);
    if (foundBrand == mBrandInfo.end() || foundBrand->brandHAL != manuHAL)
    {
        foundBrand = mBrandInfo.insert(foundBrand, BrandInfo());
    }

    ++foundBrand->totalItems;

    if (foundBrand->brandHAL == 0) // a new entry
    {
        foundBrand->brandHAL = manuHAL;
        foundBrand->brandClipName = GetFlashClipName(manuHAL);
        foundBrand->isSponsoredBrand = sponsorHash != 0 && pref->GetSponsorID() == sponsorHash;
    }

    unsigned int partLockGroup = 0;
    if (pref->HasLockGroup())
    {
        BE::CACPartDB &db = SingletonHolder<BE::CACPartDB, DynamicMemorySingletonTypeTraits<BE::CACPartDB> >::Get();
        partLockGroup = db.GetStringHash(db.GetLockGroup(pref));
    }

    if (partLockGroup != 0)
    {
        unsigned int *foundUnlock = eastl::lower_bound(unlockedHashes.begin(), unlockedHashes.end(), partLockGroup);
        if (foundUnlock != unlockedHashes.end() && *foundUnlock == partLockGroup)
        {
            ++foundBrand->availItems;
        }
    }
    else
    {
        ++foundBrand->availItems;
    }
}

/// Flash icon clip of a brand HAL hash (NULL when mBrandLegend has none).
// 0x838B1168
const char *CACBrandSelectorInfo::GetFlashClipName(unsigned int HAL) const
{
    unsigned int num = sizeof(mBrandLegend) / sizeof(mBrandLegend[0]);

    for (unsigned int i = 0; i < num; ++i)
    {
        if (mBrandLegend[i].brandHALHash == HAL)
        {
            return mBrandLegend[i].flashIconName;
        }
    }

    return NULL;
}

/**
  \brief Prepares a slot's part list for the grid: swaps each part for its display-only part,
         filters for the shop, sorts by part database id and drops the duplicates that leaves.
  \param parts      The part list, changed in place.
  \param skateshop  Shop the list is for.
*/
// 0x838B11E8
void CACBrandSelectorInfo::ReplaceNonDisplayParts(xcore::xvector<BE::CACPart const *, 9, 0> &parts, BE::eCACSkateShopTypes skateshop) const
{
    /// Orders parts by part database id (sort comparator).
    struct S
    {
        // 0x838B1380: `ReplaceNonDisplayParts'::`2'::S::Compare
        static bool Compare(const BE::CACPart *pref1, const BE::CACPart *pref2)
        {
            return pref1->GetPartDatabaseID() < pref2->GetPartDatabaseID();
        }
    };

    xcore::xvector<const BE::CACPart *, 9, 0>::iterator iter;
    xcore::xvector<const BE::CACPart *, 9, 0>::iterator endlist;

    BE::CACPartDB &db = SingletonHolder<BE::CACPartDB, DynamicMemorySingletonTypeTraits<BE::CACPartDB> >::Get();
    for (iter = parts.begin(), endlist = parts.end();
         iter != endlist; ++iter)
    {
        *iter = db.GetDisplayOnlyPart(*iter);
    }

    db.FilterPartsForDisplay(parts, skateshop);

    eastl::sort(parts.begin(), parts.end(), S::Compare);

    if (parts.size() > 1)
    {
        iter = parts.begin();
        endlist = parts.end();
        xcore::xvector<const BE::CACPart *, 9, 0>::iterator next = iter + 1;
        while (next != endlist)
        {
            if ((*next)->GetPartDatabaseID() == (*iter)->GetPartDatabaseID())
            {
                iter = parts.erase(iter);
                next = iter + 1;
                endlist = parts.end();
            }
            else
            {
                ++iter;
                ++next;
            }
        }
    }
}

// 0x838B13D0
unsigned int CACBrandSelectorInfo::GetMaxPartsHint(BE::PARTSLOT slot) const
{
    if (slot < BE::MAX_PARTSLOT)
    {
        return mSlotPartsCountHints[slot];
    }

    return 0;
}

// 0x838B1408
unsigned int CACBrandSelectorInfo::GetBrandCountPerSlotHint(BE::PARTSLOT slot) const
{
    if (slot < BE::MAX_PARTSLOT)
    {
        return mSlotBrandsCountHints[slot];
    }

    return 0;
}

// 0x838B1440
int CACBrandSelectorInfo::GetItemsCount(int index) const
{
    if (index >= 0 && index < (int)mBrandInfo.size())
    {
        return mBrandInfo.at(index).totalItems;
    }

    return 0;
}

// 0x838B14A0
int CACBrandSelectorInfo::GetAvailableCount(int index) const
{
    if (index >= 0 && index < (int)mBrandInfo.size())
    {
        return mBrandInfo.at(index).availItems;
    }

    return 0;
}

/// Hash of the player's sponsor for the current slot (deck, shoes, trucks, wheels), or 0.
// 0x838B1500
unsigned int CACBrandSelectorInfo::GetPlayerPartSponsorIDHash() const
{
    unsigned int sponsorHash = 0;

    BE::ProfileBackEnd::eSponsorType sponsorType = BE::ProfileBackEnd::eSponsorType_Total;
    switch (mSlot)
    {
    case BE::SKATE_DECK:
        sponsorType = BE::ProfileBackEnd::eSponsorType_Board;
        break;
    case BE::FEET:
        sponsorType = BE::ProfileBackEnd::eSponsorType_Shoe;
        break;
    case BE::SKATE_TRUCK:
        sponsorType = BE::ProfileBackEnd::eSponsorType_Truck;
        break;
    case BE::SKATE_WHEEL:
        sponsorType = BE::ProfileBackEnd::eSponsorType_Wheel;
    }

    if (sponsorType != BE::ProfileBackEnd::eSponsorType_Total)
    {
        BE::ProfileBackEnd *profbe = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
        BE::CACPartDB &db = SingletonHolder<BE::CACPartDB, DynamicMemorySingletonTypeTraits<BE::CACPartDB> >::Get();
        const char *sponsor = profbe->GetSponsor(sponsorType);

        if (sponsor != NULL && sponsor[0] != '\0')
        {
            sponsorHash = db.GetStringHash(sponsor);
        }
    }

    return sponsorHash;
}

} // namespace Sk8
