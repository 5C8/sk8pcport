// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Types private to score2: AnimAnalysis, the scorable the animation reports for a frame.

#ifndef SCORE_SCORE2_TYPES_PRIVATETYPES_H
#define SCORE_SCORE2_TYPES_PRIVATETYPES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "physics/physdata.h"
#include "score/trickpattern.h"

namespace Sk8 {
namespace Score {

/// What the collectors read from the animation each frame: the scorable it identifies and its trick
/// data (names, trick bits, tweak), 88 bytes.
struct AnimAnalysis
{
    EScorableID mScorableID;
    Sk8::Physics::AnimOutTrickData mAnimTrickData;

    // 0x82F95220
    AnimAnalysis()
    {
        Reset();
    }

    /// No scorable and no trick bits (the trick names and tweak are left as they are).
    // 0x82F8A590
    void Reset()
    {
        mAnimTrickData.mAnimTrickBits.Reset();
        mScorableID = eScorableID_INVALID;
    }
};

} // namespace Score
} // namespace Sk8

#endif // SCORE_SCORE2_TYPES_PRIVATETYPES_H
