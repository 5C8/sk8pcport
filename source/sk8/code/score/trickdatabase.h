// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The trick database: the scoring tricks of the attribute system, by trick type and by scoring key.

#ifndef SCORE_TRICKDATABASE_H
#define SCORE_TRICKDATABASE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/containers/xfixed_hash_map.h"
#include "EASTL/fixed_hash_map.h"
#include "xcore/containers/xcontainer_common.h"
#include "score/trickpattern.h"
#include "EASTL/vector.h"
#include "scaffold/core/memory/eastl_allocator.h"
#include "singletons/thetrickdatabase.h"
#include "score/scoredebug.h"
#line 17

namespace Attrib {
namespace Gen {

class scoring_trick;

} // namespace Gen
} // namespace Attrib

namespace Sk8 {
namespace Score {
namespace Database {

/// One scoring trick (12 bytes): its index in the trick database, its scorable ID and the substitute
/// trick group it belongs to, read from its scoring_trick attributes.
class TrickInfo
{
    unsigned int mTrickIndex;
    Sk8::Score::EScorableID mScorableID;
    unsigned int mSubstituteTrickGroup;

public:
    TrickInfo(unsigned int trickIndex, Attrib::Gen::scoring_trick &trickAttributes);

    ~TrickInfo();

    // 0x82F80EB8
    unsigned int GetTrickIndex() const
    {
        return mTrickIndex;
    }

    // 0x82F80EC8
    Sk8::Score::EScorableID GetScorableID() const
    {
        return mScorableID;
    }

    // 0x82F80ED8
    unsigned int GetSubstituteTrickGroup() const
    {
        return mSubstituteTrickGroup;
    }
};

/// The tricks of one trick type (16 bytes): looked up by entry, among all of them or only among those
/// of one substitute trick group.
class TrickTypeSet
{
    typedef eastl::vector<TrickInfo,xcore::eastl_alloc<34> > TrickInfoVector;
    eastl::vector<TrickInfo,xcore::eastl_alloc<34> > mTricks;

public:
    TrickTypeSet();

    ~TrickTypeSet();

    void AddTrick(unsigned int trick, Attrib::Gen::scoring_trick &trickAttributes);

    unsigned int GetTrickCount(unsigned int substituteTrickGroup) const;

    // 0x82F82860
    unsigned int GetTrickCount() const
    {
        return mTricks.size();
    }

    unsigned int GetTrickIndex(unsigned int desiredEntry, unsigned int substituteTrickGroup) const;

    unsigned int GetTrickIndex(unsigned int desiredEntry) const;

    Sk8::Score::EScorableID GetScorableID(unsigned int desiredEntry, unsigned int substituteTrickGroup) const;

    Sk8::Score::EScorableID GetScorableID(unsigned int desiredEntry) const;

private:
    bool GetDesiredEntry(unsigned int desiredEntry, unsigned int substituteTrickGroup, unsigned int &outEntryIndex) const;
};

} // namespace Database

enum { kInvalidTrickIndex = -1 };   ///< Trick index of no trick (lookups that find none return it).

/// The trick database (6452 bytes), built once from the scoring tricks of the attribute system
/// (ConstructFromAttribSys): the trick index of each scoring key, the scoring key of each trick index,
/// and the tricks of each trick type.
class TrickDatabase
{
    typedef xcore::xfixed_hash_map<unsigned __int64,unsigned int,34,1,256,2,0,eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,0> TrickIndexMap;
    static const unsigned int MAX_TRICKS = 256;
    xcore::xfixed_hash_map<unsigned __int64,unsigned int,34,1,256,2,0,eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,0> mTrickIndexMap;
    eastl::vector<unsigned __int64,eastl::allocator> mTrickScoringKeyList;
    Database::TrickTypeSet mTrickTypeSets[12];
    bool mIsConstructed;

public:
    TrickDatabase();

    virtual ~TrickDatabase();

    void ConstructFromAttribSys();

    unsigned int GetNumTricksInAttribulator() const;

    unsigned int GetTrickCount(ETrickType trickType, unsigned int substituteTrickGroup) const;

    unsigned int GetTrickCount(ETrickType trickType) const;

    unsigned int GetTrickIndex(ETrickType trickType, unsigned int desiredEntry, unsigned int substituteTrickGroup) const;

    unsigned int GetTrickIndex(ETrickType trickType, unsigned int desiredEntry) const;

    EScorableID GetScorableID(ETrickType trickType, unsigned int desiredEntry, unsigned int substituteTrickGroup) const;

    EScorableID GetScorableID(ETrickType trickType, unsigned int desiredEntry) const;

    const char *GetTrickHALName(int trickindex) const;

    // 0x82F82898 (the assert reports line 139 of the original header)
#line 137
    unsigned __int64 FindKeyFromTrickIndex(unsigned int index) const
    {
        XCORE_ASSERT(index < mTrickScoringKeyList.size());
        return mTrickScoringKeyList[index];
    }

    unsigned int FindTrickIndexFromKey(unsigned __int64 key) const;

private:
    void CollectTrickData();

    void VerifyTrickData();
};

} // namespace Score
} // namespace Sk8

#endif // SCORE_TRICKDATABASE_H
