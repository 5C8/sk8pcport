// (c) Electronic Arts. All Rights Reserved.

/// \file
/// TrickList: how often a skater has done each trick and each trick type.

#include "tricklist.h"

#include "trickentry.h"
#include "scaffold/core/memory/memcategories.h"

#include <string.h>

namespace Sk8 {
namespace Score {

/// The number of tricks (trick indices) the attribute system has; -1 until the trick database set it.
int TrickList::sMaxTrickIndex = -1;



/// Sets the number of tricks, once (the trick database is built only once; the attribute system's
/// tricks cannot change at runtime).
// 0x82F81080
void TrickList::SetMaxTrickIndex(int maxTrickIndex)
{
    XCORE_ASSERT_MSG(maxTrickIndex >= 0, "Invalid trick count");

    if (sMaxTrickIndex == -1)
    {
        sMaxTrickIndex = maxTrickIndex;
    }
    else
    {
        XCORE_ASSERT_MSG(sMaxTrickIndex == maxTrickIndex, "Cannot add or remove tricks from Attrib Sys at runtime");
    }
}

// 0x82F83948
TrickList::TrickList()
{
    XCORE_ASSERT_MSG(sMaxTrickIndex >= 0, "Cannot create TrickList until tricks in Attrib Sys have been enumerated");

    // One count per trick of the attribute system; no array when there are no tricks.
    mTrickCounts = (sMaxTrickIndex > 0) ? new (kMemCategory_Physics, "uint8_t", EA::Allocator::MEM_PERM) unsigned char[sMaxTrickIndex] : NULL;

    Reset();
}

// 0x82F81128
TrickList::~TrickList()
{
    delete[] mTrickCounts;
}

// 0x82F81138
TrickList &TrickList::operator=(const TrickList &rhs)
{
    if (this != &rhs)
    {
        // Both lists have sMaxTrickIndex trick counts, or neither has any (there are no
        // tricks).
        XCORE_ASSERT((mTrickCounts && rhs.mTrickCounts) || (!(mTrickCounts || rhs.mTrickCounts)));
        if (mTrickCounts)
        {
            memcpy(mTrickCounts, rhs.mTrickCounts, sMaxTrickIndex);
        }

        memcpy(mTrickTypeCounts, rhs.mTrickTypeCounts, sizeof(mTrickTypeCounts));
    }
    return *this;
}

/// Sets every count to 0.
// 0x82F81220
void TrickList::Reset()
{
    for (int i = 0; i < sMaxTrickIndex; ++i)
    {
        mTrickCounts[i] = 0;
    }

    for (int i = 0; i < eTrickTypeMax; ++i)
    {
        mTrickTypeCounts[i] = 0;
    }
}

// 0x82F81288
void TrickList::AddTrick(const TrickEntry *trick)
{
    int trickIndex = trick->GetTrickIndex();
    ETrickType trickType = trick->GetTrickType();

    // Counts saturate at 255; a trick without valid scoring settings (index -1) is not counted.
    if (trickIndex >= 0)
    {
        XCORE_ASSERT_MSG(trickIndex < sMaxTrickIndex, "trickIndex %d out of range (0..%d)", trickIndex, sMaxTrickIndex);

        if (mTrickCounts[trickIndex] < 255)
        {
            ++mTrickCounts[trickIndex];
        }

        XCORE_ASSERT((trickType >= 0) && (trickType < eTrickTypeMax));
        if (mTrickTypeCounts[trickType] < 255)
        {
            ++mTrickTypeCounts[trickType];
        }
    }
}

} // namespace Score
} // namespace Sk8
