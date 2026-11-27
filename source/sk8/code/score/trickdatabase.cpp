// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The trick database: the scoring tricks of the attribute system, by trick type and by scoring key.

#include "trickdatabase.h"

#include "tricklist.h"
#include "generated/attribsys/classes/scoring_trick.h"
#include "score/score2/types/publictypes.h"
#include "scaffold/attrib/attribsysutils.h"

// A scoring warning prints the failed condition and a message on the Scoring channel; no assert.
#define SCORING_WARNING(expr, ...) \
    if (!(expr)) { XCORE_PRINT("Scoring", "[Scoring][WARNING] (%s): ", #expr); XCORE_PRINT("Scoring", __VA_ARGS__); }


namespace Sk8 {
namespace Score {
namespace Database {

// 0x82F82C28
TrickInfo::TrickInfo(unsigned int trickIndex, Attrib::Gen::scoring_trick &trickAttributes)
    : mTrickIndex(trickIndex)
    , mScorableID(trickAttributes.ScorableID())
    , mSubstituteTrickGroup(trickAttributes.SubstituteTrickGroup())
{
}



// 0x82F80F70
TrickInfo::~TrickInfo()
{
}





// 0x82F86DA8
TrickTypeSet::TrickTypeSet()
{
}


// 0x82F86DC8
TrickTypeSet::~TrickTypeSet()
{
}

/// Adds trick index trick, with the scorable and substitute trick group of its attributes.
// 0x82F87BF0
void TrickTypeSet::AddTrick(unsigned int trick, Attrib::Gen::scoring_trick &trickAttributes)
{
    TrickInfo newTrickInfo(trick, trickAttributes);
    mTricks.push_back(newTrickInfo);
}

/// The number of tricks of the set in substitute trick group substituteTrickGroup.
// 0x82F82C50
unsigned int TrickTypeSet::GetTrickCount(unsigned int substituteTrickGroup) const
{
    unsigned int trickCount = 0;

    for (unsigned int i = 0; i < mTricks.size(); ++i)
    {
        if (mTricks[i].GetSubstituteTrickGroup() == substituteTrickGroup)
        {
            ++trickCount;
        }
    }
    return trickCount;
}

/// The trick index of entry desiredEntry of the set.
// 0x82F82D30
unsigned int TrickTypeSet::GetTrickIndex(unsigned int desiredEntry) const
{
    XCORE_ASSERT(desiredEntry < mTricks.size());
    return mTricks[desiredEntry].GetTrickIndex();
}

/// The scorable of entry desiredEntry of the set.
// 0x82F82DE0
Sk8::Score::EScorableID TrickTypeSet::GetScorableID(unsigned int desiredEntry) const
{
    XCORE_ASSERT(desiredEntry < mTricks.size());
    return mTricks[desiredEntry].GetScorableID();
}

/// Finds entry desiredEntry of a substitute trick group; outEntryIndex gets its index in the whole set.
// 0x82F82E90
bool TrickTypeSet::GetDesiredEntry(unsigned int desiredEntry, unsigned int substituteTrickGroup, unsigned int &outEntryIndex) const
{
    unsigned int groupEntry = 0;

    for (unsigned int i = 0; i < mTricks.size(); ++i)
    {
        if (mTricks[i].GetSubstituteTrickGroup() == substituteTrickGroup)
        {
            if (groupEntry == desiredEntry)
            {
                outEntryIndex = i;
                return true;
            }
            ++groupEntry;
        }
    }
    return false;
}


/// The trick index of entry desiredEntry of a substitute trick group, or kInvalidTrickIndex.
// 0x82F82F98
unsigned int TrickTypeSet::GetTrickIndex(unsigned int desiredEntry, unsigned int substituteTrickGroup) const
{
    unsigned int arrayIndex = 0;

    if (GetDesiredEntry(desiredEntry, substituteTrickGroup, arrayIndex))
    {
        return mTricks[arrayIndex].GetTrickIndex();
    }
    return kInvalidTrickIndex;
}



/// The scorable of entry desiredEntry of a substitute trick group, or eScorableID_INVALID.
// 0x82F83020
Sk8::Score::EScorableID TrickTypeSet::GetScorableID(unsigned int desiredEntry, unsigned int substituteTrickGroup) const
{
    unsigned int arrayIndex = 0;

    if (GetDesiredEntry(desiredEntry, substituteTrickGroup, arrayIndex))
    {
        return mTricks[arrayIndex].GetScorableID();
    }
    return eScorableID_INVALID;
}

} // namespace Database





/// An empty database; ConstructFromAttribSys fills it.
// 0x82F89178
TrickDatabase::TrickDatabase()
    : mIsConstructed(false)
{
}

// 0x82F88A60
TrickDatabase::~TrickDatabase()
{
}

// 0x82F89290
void TrickDatabase::ConstructFromAttribSys()
{
    XCORE_ASSERT(mIsConstructed == false);

    // The order of the scoring_trick leaf collections gives the trick indices.
    AttribSysUtils::GetLeafCollections(Attrib::Gen::scoring_trick::ClassKey(), mTrickScoringKeyList);
    TrickList::SetMaxTrickIndex(mTrickScoringKeyList.size());
    CollectTrickData();
    VerifyTrickData();
    mIsConstructed = true;
}

/// Maps each scoring key to its trick index and adds each trick to the set of its trick type.
// 0x82F88B88
void TrickDatabase::CollectTrickData()
{
    XCORE_ASSERT(mIsConstructed == false);

    for (unsigned int i = 0; i < mTrickScoringKeyList.size(); ++i)
    {
        unsigned __int64 collectionKey = mTrickScoringKeyList[i];
        mTrickIndexMap[collectionKey] = i;

        // A key without attributes keeps its index but is in no trick type set.
        Attrib::Gen::scoring_trick trickAttributes(collectionKey, 0);
        XCORE_ASSERT_MSG(trickAttributes.IsValid(), "Invalid attrib data for trick %u!\n", i);
        if (trickAttributes.IsValid())
        {
            mTrickTypeSets[trickAttributes.TrickType()].AddTrick(i, trickAttributes);
        }
    }
}




// 0x82F830A8
unsigned int TrickDatabase::GetTrickCount(ETrickType trickType) const
{
    XCORE_ASSERT(trickType < eTrickTypeMax);
    return mTrickTypeSets[trickType].GetTrickCount();
}

// 0x82F83150
unsigned int TrickDatabase::GetTrickCount(ETrickType trickType, unsigned int substituteTrickGroup) const
{
    XCORE_ASSERT(trickType < eTrickTypeMax);
    return mTrickTypeSets[trickType].GetTrickCount(substituteTrickGroup);
}

// 0x82F831C0
unsigned int TrickDatabase::GetTrickIndex(ETrickType trickType, unsigned int desiredEntry) const
{
    XCORE_ASSERT(trickType < eTrickTypeMax);
    return mTrickTypeSets[trickType].GetTrickIndex(desiredEntry);
}

// 0x82F83230
unsigned int TrickDatabase::GetTrickIndex(ETrickType trickType, unsigned int desiredEntry, unsigned int substituteTrickGroup) const
{
    XCORE_ASSERT(trickType < eTrickTypeMax);
    return mTrickTypeSets[trickType].GetTrickIndex(desiredEntry, substituteTrickGroup);
}

// 0x82F832F0
EScorableID TrickDatabase::GetScorableID(ETrickType trickType, unsigned int desiredEntry) const
{
    XCORE_ASSERT(trickType < eTrickTypeMax);
    return mTrickTypeSets[trickType].GetScorableID(desiredEntry);
}

// 0x82F83360
EScorableID TrickDatabase::GetScorableID(ETrickType trickType, unsigned int desiredEntry, unsigned int substituteTrickGroup) const
{
    XCORE_ASSERT(trickType < eTrickTypeMax);
    return mTrickTypeSets[trickType].GetScorableID(desiredEntry, substituteTrickGroup);
}

// 0x82F83420
unsigned int TrickDatabase::GetNumTricksInAttribulator() const
{
    return mTrickScoringKeyList.size();
}

// 0x82F85C50
unsigned int TrickDatabase::FindTrickIndexFromKey(unsigned __int64 key) const
{
    TrickIndexMap::const_iterator it = mTrickIndexMap.find(key);

    if (it != mTrickIndexMap.end())
    {
        return it->second;
    }
    return kInvalidTrickIndex;   // not the key of a trick
}

/// The HAL string ID of a trick's name.
// 0x82F83440
const char *TrickDatabase::GetTrickHALName(int trickindex) const
{
    Attrib::Gen::scoring_trick trickAttributes(FindKeyFromTrickIndex(trickindex), 0);
    return trickAttributes.TrickName_HAL();
}

/// Checks the tricks against the scorables: each trick names a valid scorable of its own name that no
/// other trick uses, every trick scorable has a trick and no metric scorable has one.
// 0x82F834A0
void TrickDatabase::VerifyTrickData()
{
    unsigned int scorableCount[eScorableID_NUM];    // how many tricks use each scorable
    for (unsigned int scorable = 0; scorable < eScorableID_NUM; ++scorable)
    {
        scorableCount[scorable] = 0;
    }

    for (unsigned int i = 0; i < mTrickScoringKeyList.size(); ++i)
    {
        Attrib::Gen::scoring_trick trickAttributes(mTrickScoringKeyList[i], 0);
        // CollectTrickData has asserted on a key without attributes already; such a trick, and one
        // with an invalid scorable (only warned about), is left out of the scorable counts.
        XCORE_ASSERT_MSG(trickAttributes.IsValid(), "Invalid attrib data for trick %u!\n", i);
        if (trickAttributes.IsValid())
        {
            EScorableID scorableID = trickAttributes.ScorableID();
            const char *scorableName = GetScorableIDString(scorableID);

            // Not an assert: the trick is just left out of the scorable counts.
            SCORING_WARNING(IsValidScorableID(scorableID), "Trick %u '%s' has invalid scorable ('%s')\n", i, trickAttributes.TrickName(), scorableName);

            if (IsValidScorableID(scorableID))
            {
                XCORE_ASSERT_MSG(xcore::stricmp(scorableName, trickAttributes.TrickName()) == 0, "Name mistmatch '%s' != '%s'\n", scorableName, trickAttributes.TrickName());
                XCORE_ASSERT_MSG(scorableCount[scorableID] == 0, "Scorable '%s' used by > 1 tricks (%u) (inc trick '%s')\n", scorableName, scorableCount[scorableID], trickAttributes.TrickName());
                ++scorableCount[scorableID];
            }
        }
    }

    // Metric scorables score without a trick; every other scorable needs one.
    for (unsigned int scorable = 0; scorable < eScorableID_NUM; ++scorable)
    {
        EScorableID scorableID = static_cast<EScorableID>(scorable);
        if (IsScorableIDAMetric(scorableID))
        {
            XCORE_ASSERT_MSG(scorableCount[scorableID] == 0, "%u tricks in attribulator using Metric scorable '%s'\n", scorableCount[scorableID], GetScorableIDString(scorableID));
        }
        else
        {
            XCORE_ASSERT_MSG(scorableCount[scorableID] != 0, "No tricks in attribulator using Trick scorable '%s'\n", GetScorableIDString(scorableID));
        }
    }
}

} // namespace Score
} // namespace Sk8
