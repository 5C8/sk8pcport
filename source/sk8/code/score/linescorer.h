// (c) Electronic Arts. All Rights Reserved.

/// \file
/// LineScorer: the line score (sequences banked with a multiplier while the line timer runs).

#ifndef SCORE_LINESCORER_H
#define SCORE_LINESCORER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "trickpattern.h"
#include "generated/attribsys/classes/scoring_general.h"
#include "score/scoringinterface.h"
#include "score/types.h"

namespace Sk8 {
namespace Physics {

struct PhysOut_Scoring;

} // namespace Physics

namespace Score {

/// Scores a line: each sequence adds its score scaled by the current multiplier and restarts the
/// line timer; when the timer runs out (or on a wipeout) the line ends and is reported in the
/// scoring PhysOut.
class LineScorer
{
    int mScore;
    int mTimer;
    EMultiplier mMultiplier;
    Sk8::Physics::PhysOut_Scoring *mPhysicsOut;

public:
    LineScorer();

    ~LineScorer();

    void Reset();

    void AddSequence(int sequenceScore);

    void CountdownTimer(int numTicks);

    void Wipeout();

    void StartUpdate(Sk8::Physics::PhysOut_Scoring *outScoringData);

    void EndUpdate();

    // 0x82F7F448
    int GetTimerTicks() const
    {
        return mTimer;
    }

    // 0x82F7F458
    int GetScore() const
    {
        return mScore;
    }

    // 0x82F7F468
    EMultiplier GetMultiplier() const
    {
        return mMultiplier;
    }

private:
    void EndLine();
};

} // namespace Score
} // namespace Sk8

#endif // SCORE_LINESCORER_H
