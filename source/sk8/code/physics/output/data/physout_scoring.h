// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The scoring part of the physics output: score and the trick, sequence and line events.

#ifndef PHYSICS_OUTPUT_DATA_PHYSOUT_SCORING_H
#define PHYSICS_OUTPUT_DATA_PHYSOUT_SCORING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "score/scoreoutdata.h"
#include "singletons/theglobalattributecollection.h"
namespace Sk8 {
namespace Physics {

/// The scoring results a physics update outputs: the score, the current, started, completed and
/// wiped out trick events, the completed and current sequence and line events, and whether the
/// skater wiped out.
struct PhysOut_Scoring
{
    // The scorers write their events into the output directly (the binary stores into these members
    // from LineScorer, SequenceScorer and PhysOutConditioner_Scoring; ScoreManager only through
    // LineScorer's inlined Wipeout/CountdownTimer). The PDB records no friends.
    friend class Sk8::Score::LineScorer;
    friend class Sk8::Score::SequenceScorer;
    friend class PhysOutConditioner_Scoring;

private:
    int mScore;
    Sk8::Score::Output::TrickEvent mCurrentTrickEvent;
    Sk8::Score::Output::TrickEvent mStartedTrickEvent;
    Sk8::Score::Output::TrickEvent mCompletedTrickEvent;
    Sk8::Score::Output::TrickEvent mWipedoutTrickEvent;
    Sk8::Score::Output::SequenceEvent mCompletedSequenceEvent;
    Sk8::Score::Output::SequenceEvent mCurrentSequenceEvent;
    Sk8::Score::Output::LineEvent mCompletedLineEvent;
    Sk8::Score::Output::LineEvent mCurrentLineEvent;
    bool mWipedOut;

public:
    // 0x82D65680
    // The events construct themselves (and reset); then everything is reset once more.
    PhysOut_Scoring()
    {
        Reset();
    }

    int GetScore() const;

    // 0x82D55510
    bool WipedOut() const
    {
        return mWipedOut;
    }

    // 0x82D555C0
    const Sk8::Score::Output::TrickData *GetCurrentTrickData() const
    {
        return mCurrentTrickEvent.IsSet() ? mCurrentTrickEvent.GetTrickData() : NULL;
    }

    // 0x827F1730
    const Sk8::Score::Output::TrickData *GetStartedTrickData() const
    {
        return mStartedTrickEvent.IsSet() ? mStartedTrickEvent.GetTrickData() : NULL;
    }

    // 0x827F1770
    const Sk8::Score::Output::TrickData *GetCompletedTrickData() const
    {
        return mCompletedTrickEvent.IsSet() ? mCompletedTrickEvent.GetTrickData() : NULL;
    }

    // 0x82D555E0
    const Sk8::Score::Output::TrickData *GetWipedoutTrickData() const
    {
        return mWipedoutTrickEvent.IsSet() ? mWipedoutTrickEvent.GetTrickData() : NULL;
    }

    // 0x82D55600
    const Sk8::Score::Output::SequenceData *GetCompletedSequenceData() const
    {
        return mCompletedSequenceEvent.IsSet() ? mCompletedSequenceEvent.GetSequenceData() : NULL;
    }

    const Sk8::Score::Output::SequenceData *GetCurrentSequenceData() const;

    // 0x82D55620
    const Sk8::Score::Output::LineData *GetCompletedLineData() const
    {
        return mCompletedLineEvent.IsSet() ? mCompletedLineEvent.GetLineData() : NULL;
    }

    // 0x82D55640
    const Sk8::Score::Output::LineData *GetCurrentLineData() const
    {
        return mCurrentLineEvent.IsSet() ? mCurrentLineEvent.GetLineData() : NULL;
    }

    // 0x82D55520
    void Reset()
    {
        mScore = 0;
        mCurrentTrickEvent.Reset();
        mStartedTrickEvent.Reset();
        mCompletedTrickEvent.Reset();
        mWipedoutTrickEvent.Reset();
        mCurrentSequenceEvent.Reset();
        mCompletedSequenceEvent.Reset();
        mCompletedLineEvent.Reset();
        mCurrentLineEvent.Reset();
        mWipedOut = false;
    }
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_OUTPUT_DATA_PHYSOUT_SCORING_H
