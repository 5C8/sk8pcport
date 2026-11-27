// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Influence: how an AI skater follows its path (defaults, and the mode names for debug output).

#include "influence.h"

namespace Sk8 {
namespace AI {
namespace PathFollowing {

/**
    \brief Default influence: no speed adjustment, medium ambition, random trick swaps and
           random branching, no trick pattern, invalid patterns or filter.
*/
// 0x827FB2C8
#line 19
Influence::Influence()
: mTrickPattern()
, mInvalidTrickPatterns(NULL)
, mNumInvalidTrickPatterns(0)
, mFilter(NULL)
, mSkaterSpeedAdjustment(0.0f)
, mAmbitionLevel(0.5f)
, mTrickSwapMode(eTrickSwapMode_RandomSwap)
, mBranchMode(eBranchMode_BranchRandom)
{
}

// 0x827FB348
#line 33
Influence::~Influence()
{
}

/**
    \brief The name of a branch mode, for debug output.
    \param branchMode  The mode.
    \return            Its name, or "Invalid".
*/
// 0x827FB350
#line 40
const char *Influence::BranchModeToString(BranchMode branchMode)
{
    const char *BRANCH_MODE_STRINGS[eBranchMode_Max + 1] =
    {
        "DoNotBranch",
        "BranchRandom",
        "AmbitionLevel",
        "Max",
    };

    if (branchMode >= 0 && branchMode <= eBranchMode_Max)
    {
        return BRANCH_MODE_STRINGS[branchMode];
    }
    return "Invalid";
}

/**
    \brief The name of a trick swap mode, for debug output.
    \param trickSwapMode  The mode.
    \return               Its name, or "Invalid".
*/
// 0x827FB3B0
#line 59
const char *Influence::TrickSwapModeToString(TrickSwapMode trickSwapMode)
{
    const char *TRICK_SWAP_MODE_STRINGS[eTrickSwapMode_Max + 1] =
    {
        "DoNotSwap",
        "RandomSwap",
        "FollowTrickPattern",
        "Max",
    };

    if (trickSwapMode >= 0 && trickSwapMode <= eTrickSwapMode_Max)
    {
        return TRICK_SWAP_MODE_STRINGS[trickSwapMode];
    }
    return "Invalid";
}

} // namespace PathFollowing
} // namespace AI
} // namespace Sk8
