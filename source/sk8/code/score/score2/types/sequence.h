// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sequence: a line of tricks being scored (the last scorables, the active ones and the trick pattern matchers).

#ifndef SCORE_SCORE2_TYPES_SEQUENCE_H
#define SCORE_SCORE2_TYPES_SEQUENCE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "score/score2/types/scorable.h"
#include "score/trickpattern.h"
#include "util/simpledatastructures.h"
#include "xcore/impl/assert.h"

namespace Sk8 {
namespace Physics {

struct PhysOut;

} // namespace Physics

namespace Score {

/// One player's current trick sequence (line): the scorables of its last tricks (a ring of
/// MAX_SCORABLES_STORED indexed by trick count), the active scorables, and the trick pattern matchers
/// run over it; begins and ends the sequence and fills the scoring PhysOut.
class Sequence
{
    static const unsigned int MAX_SCORABLES_STORED = 4;
    static const unsigned int MAX_ACTIVE_SCORABLES = 4;
    TrickPatternMatcherGroup mTrickPatternMatchers;
    TrickPatternMatcherGroup::MatchResults mPatternMatchResults;
    Sk8::Physics::PhysOut *mPhysOut;
    unsigned int mTrickCount;
    unsigned int mTappedTrickCount;
    unsigned int mStartVisualGameTick;
    unsigned int mStartSimGameTick;
    unsigned int mReplayStartFrameNumber;
    Scorable mScorables[4];
    Sk8::Quicklist<Scorable,4> mActiveScorables;
    unsigned int mInSequence : 1;
    unsigned int mJustFinishedSequence : 1;
    unsigned int mJustBeganSequence : 1;

public:
    Sequence(Sk8::Physics::PhysOut *physOut);

    void ResetActiveScorables();

    void AddScorable(const Scorable &scorable);

    void AddActiveScorable(const Scorable &scorable);

    void Reset();

    void Update(bool isActivitySequenceWorthy, bool resetSequence);

    // 0x82F89D08
    bool IsInSequence() const
    {
        return mInSequence;
    }

    // 0x82F89D18
    bool JustFinishedSequence() const
    {
        return mJustFinishedSequence != 0;
    }

    // 0x82F89D28
    bool JustBeganSequence() const
    {
        return mJustBeganSequence != 0;
    }

    const Scorable *GetMostRecentScorable() const;

    void ActivateTrickPattern(unsigned int index, const TrickPattern &trickPattern);

    void DeactivateTrickPattern(unsigned int index);

    void FillPhysOut();

    // 0x82F89DF8
    unsigned int GetTrickCount() const
    {
        return mTrickCount;
    }

    const Scorable &GetScorable(unsigned int) const;

    void DebugDraw(int textX, int &outTextY) const;

private:
    void Begin();

    void End();

    // Slot of mScorables holding a trick: the ring keeps the last MAX_SCORABLES_STORED tricks.
    // 0x82F89D38
    unsigned int TrickIndexToArrayIndex(unsigned int trickIndex) const
    {
#line 75
        XCORE_ASSERT(trickIndex < mTrickCount);
        XCORE_ASSERT((trickIndex + MAX_SCORABLES_STORED) > mTrickCount);
        return trickIndex % MAX_SCORABLES_STORED;
    }

};

} // namespace Score
} // namespace Sk8

#endif // SCORE_SCORE2_TYPES_SEQUENCE_H
