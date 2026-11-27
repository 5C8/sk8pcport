// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The unlockables back end: what the player has unlocked (clothing, board accessories, locations,
/// challenges, characters, videos, coverage, sponsorships, spots, shops, replay, eggs) and which
/// unlocks are new, saved with the memory card data.

#ifndef BE_BE_UNLOCKABLES_H
#define BE_BE_UNLOCKABLES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be.h"
#include "be/beMemoryCard/dev/include/imemcardsavable.hpp"
#include "EASTL/allocator.h"
#include "EASTL/functional.h"
#include "EASTL/vector.h"
#include "scaffold/core/confman/consolevar.h"
#include "xcore/containers/xhash_map.h"
#include "EASTL/bitset.h"

namespace {

// Console variable FE/kBEUnlockAll ("Unlock All"); each file that includes this header has its own
// reference (41 dynamic initializers in the binary).
cVarBoolRef kBEUnlockAll("FE", "kBEUnlockAll", "Unlock All", false, NULL);

}

namespace Sk8 {
namespace BE {

/// Back-end module of the unlockables (6124 bytes): up to MAX_UNLOCKABLES unlocked items, each with
/// its category, id (a string hash, GetStringHash) and whether it is new, plus the reward flags and
/// location names; saved and loaded through the memory card (IMemcardSavable).
class UnlockablesBackEnd : public IBackEndModule, public EA::Memcard::IMemcardSavable
{
public:
    enum eUNLOCK_CATEGORY
    {
        eUNLOCK_CLOTHING = 0,
        eUNLOCK_BOARDACCESSORIES = 1,
        eUNLOCK_LOCATIONS = 2,
        eUNLOCK_CHALLENGES = 3,
        eUNLOCK_CHARACTERS = 4,
        eUNLOCK_FMV = 5,
        eUNLOCK_COVERAGE = 6,
        eUNLOCK_SPONSORSHIP = 7,
        eUNLOCK_OWN_THE_SPOT = 8,
        eUNLOCK_OWN_THE_SPOT_OWNED = 9,
        eUNLOCK_SKATE_SHOPS = 10,
        eUNLOCK_REPLAY = 11,
        eUNLOCK_EGGS = 12,
        eUNLOCK_SECURITY_SETTING = 13,
        eUNLOCK_TOTAL = 14,
    };

    enum eUNLOCK_LOCATIONTYPES
    {
        eUNLOCK_LOCATIONTYPE_he_u5_regspark01 = 0,
        eUNLOCK_LOCATIONTYPE_he_a4_planbwarehouse01 = 1,
        eUNLOCK_LOCATIONTYPE_he_p3_mansionpool01 = 2,
        eUNLOCK_LOCATIONTYPE_he_p5_artgallery01 = 3,
        eUNLOCK_LOCATIONTYPE_ah_u4_diypark01 = 4,
        eUNLOCK_LOCATIONTYPE_ah_p3_spillwaypark01 = 5,
        eUNLOCK_LOCATIONTYPE_ah_p5_matrixelevator01 = 6,
        eUNLOCK_LOCATIONTYPE_fp_pe_megacompound01 = 7,
        eUNLOCK_LOCATIONTYPE_fp_pe_stadiumfences01 = 8,
        eUNLOCK_LOCATIONTYPE_TOTAL = 9,
    };

    enum eUNLOCK_COVERAGETYPES
    {
        eUNLOCK_COVERAGETYPE_THRASHER_PHOTOGRAFFITI = 0,
        eUNLOCK_COVERAGETYPE_THRASHER_SOMETHINGELSE = 1,
        eUNLOCK_COVERAGETYPE_THRASHER_TRASH = 2,
        eUNLOCK_COVERAGETYPE_THRASHER_FRINGE = 3,
        eUNLOCK_COVERAGETYPE_THRASHER_RUDESKATE = 4,
        eUNLOCK_COVERAGETYPE_THRASHER_CONTENTS = 5,
        eUNLOCK_COVERAGETYPE_THRASHER_MAINMAG = 6,
        eUNLOCK_COVERAGETYPE_SBM_PHOTOGRAFFITI = 7,
        eUNLOCK_COVERAGETYPE_SBM_SOMETHINGELSE = 8,
        eUNLOCK_COVERAGETYPE_SBM_TRASH = 9,
        eUNLOCK_COVERAGETYPE_SBM_FRINGE = 10,
        eUNLOCK_COVERAGETYPE_SBM_RUDESKATE = 11,
        eUNLOCK_COVERAGETYPE_SBM_CONTENTS = 12,
        eUNLOCK_COVERAGETYPE_SBM_MAINMAG = 13,
        eUNLOCK_COVERAGETYPE_MAX = 14,
        eUNLOCK_COVERAGETYPE_NONE = 15,
    };

    enum eUNLOCK_REPLAYTYPE
    {
        eUNLOCK_REPLAYTYPE_NORMALREPLAYMODE = 0,
        eUNLOCK_REPLAYTYPE_NONE = 1,
    };

    /// A location unlock: its name and HAL (localized text) id.
    struct sUnlockLocation
    {
        const char *mName;
        const char *mHALID;
    };

    /// Hash of a category for tUnlockCollection: the category's value.
    struct eUNLOCK_CATEGORY_hash
    {
        // 0x838F9100
        unsigned int operator()(const UnlockablesBackEnd::eUNLOCK_CATEGORY &val) const
        {
            return static_cast<unsigned int>(val);
        }
    };

    enum eSAVE_HASH
    {
        eCATEGORY = 0,
        eID = 1,
        eISNEW = 2,
    };

    /// One unlocked item. The default arguments are those of the binary's default constructor closure
    /// (0x838E6DD8: eUNLOCK_TOTAL, 0, true), which constructs mUnlockedUnlockables.
    struct UnlockableItem
    {
        UnlockablesBackEnd::eUNLOCK_CATEGORY mCategory;
        unsigned int mId;
        bool mIsNew;

        // 0x838E6E10
        UnlockableItem(UnlockablesBackEnd::eUNLOCK_CATEGORY category = eUNLOCK_TOTAL, unsigned int id = 0,
                       bool isNew = true)
            : mCategory(category),
              mId(id),
              mIsNew(isNew)
        {
        }
    };

    typedef xcore::xhash_map<enum UnlockablesBackEnd::eUNLOCK_CATEGORY,int,7,0,UnlockablesBackEnd::eUNLOCK_CATEGORY_hash,eastl::equal_to<enum UnlockablesBackEnd::eUNLOCK_CATEGORY>,0> tUnlockCollection;
    static unsigned int kAllProModelUnlockID;
private:
    static const unsigned int MAX_UNLOCKABLES = 500;
    UnlockablesBackEnd::UnlockableItem mUnlockedUnlockables[500];
    int mUnlockableCount;
    bool mUnlockShownAsReward[14];
    UnlockablesBackEnd::sUnlockLocation mUnlockLocationTable[9];

public:
    UnlockablesBackEnd();

    // 0x838E6D60
    virtual ~UnlockablesBackEnd()
    {
    }

    virtual void Init();

    virtual void Purge();

    static unsigned int GetStringHash(const char *id_string);

    bool IsUnlocked(UnlockablesBackEnd::eUNLOCK_CATEGORY category, unsigned int id);

    bool IsNewUnlock(UnlockablesBackEnd::eUNLOCK_CATEGORY category, unsigned int id);

    void Unlock(UnlockablesBackEnd::eUNLOCK_CATEGORY category, unsigned int id);

    void ResetNewUnlock(UnlockablesBackEnd::eUNLOCK_CATEGORY category, unsigned int id);

    void ResetAllNewUnlocks();

    void GetAllNewUnlocks(UnlockablesBackEnd::eUNLOCK_CATEGORY category, eastl::vector<UnlockablesBackEnd::UnlockableItem *,eastl::allocator> &unlockList);

    void GetAllNewUnlocks(eastl::vector<UnlockablesBackEnd::UnlockableItem *,eastl::allocator> &unlockList);

    void GetAllNewUnlocksFiltered(eastl::vector<UnlockablesBackEnd::UnlockableItem *,eastl::allocator> &unlockList);

    void GetAllUnlockedHashes(eastl::vector<unsigned int,eastl::allocator> &unlockHashes, UnlockablesBackEnd::eUNLOCK_CATEGORY category) const;

    // 0x838EDF10
    // All unlocks, whatever the category.
    int GetNumberOfUnlocks(UnlockablesBackEnd::eUNLOCK_CATEGORY category) const
    {
        return mUnlockableCount;
    }

    void GetUnlockableName(UnlockablesBackEnd::eUNLOCK_CATEGORY category, unsigned int id, char *unlockName);

    void GetAllNewUnlockMap(UnlockablesBackEnd::tUnlockCollection &unlockMap);

    virtual void LoadData();

    virtual void SaveData();

    virtual void DefaultData();

private:
    void ResetUnlocks();

    void AddDefaultUnlocks();

    void ClearUnlockables();

    UnlockablesBackEnd::UnlockableItem *FindUnlockable(UnlockablesBackEnd::eUNLOCK_CATEGORY category, unsigned int id);
};

} // namespace BE
} // namespace Sk8

namespace Sk8 {

/// The unlockables state a replay records (submitted through DataSystem::DataProvider): which
/// locations are locked.
struct tUnlockablesReplayData
{
    eastl::bitset<16> mLocationLocks;
};

} // namespace Sk8

#endif // BE_BE_UNLOCKABLES_H
