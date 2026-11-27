// (c) Electronic Arts. All Rights Reserved.

/// \file
/// TrickList: counts of the tricks a skater has done.

#ifndef SCORE_TRICKLIST_H
#define SCORE_TRICKLIST_H

#if defined _MSC_VER
    #pragma once
#endif

#include "trickpattern.h"

namespace Sk8 {
namespace Score {

class TrickEntry;

/// Counts of the tricks done: one count per trick index (an array of sMaxTrickIndex bytes, set once from the trick
/// database) and one per ETrickType (12 types); AddTrick raises both of a trick, saturating at 255.
class TrickList
{
    unsigned char *mTrickCounts;
    unsigned char mTrickTypeCounts[12];
    static int sMaxTrickIndex;

    TrickList(const TrickList &);

public:
    TrickList();

    ~TrickList();

    TrickList &operator=(const TrickList &rhs);

    void Reset();

    void AddTrick(const TrickEntry *trick);

    unsigned char GetTrickCount(int trickIndex) const;

    unsigned char GetTrickTypeCount(ETrickType trickType) const;

    static int GetMaxTrickIndex();

    static void SetMaxTrickIndex(int maxTrickIndex);
};

} // namespace Score
} // namespace Sk8

#endif // SCORE_TRICKLIST_H
