// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SequenceScorer: scoring of the current trick sequence (the trick entries and their total).

#ifndef SCORE_SEQUENCESCORER_H
#define SCORE_SEQUENCESCORER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "tricklist.h"

namespace Sk8 {
namespace Physics {

struct AnimOutTrickData;
struct PhysOut_Scoring;

} // namespace Physics

namespace Score {
namespace Output {

class SequenceData;
class TrickEvent;

} // namespace Output

class TrickEntry;
class TrickScoringSettings;

/// Scores a sequence of tricks: keeps the trick entries of the current sequence in its trick list,
/// scores each one as it lands and totals the sequence, which ends on EndTrickSequence or a wipeout.
class SequenceScorer
{
    TrickList mTrickList;
    unsigned int mStartTick;
    int mScore;
    int mTotalTricksInSequence;
    int mTrickSequenceStart;
    int mTrickSequenceCurrent;
    TrickEntry *mTrickSequence;
    Sk8::Physics::PhysOut_Scoring *mPhysicsOut;

public:
    SequenceScorer();

    ~SequenceScorer();

    void Reset();

    void StartNewTrick(const Sk8::Physics::AnimOutTrickData &trickData, const TrickScoringSettings &trickScoringSettings, bool startedSwitched);

    void LandTrick();

    bool IsInActiveTrickSequence() const;

    int EndTrickSequence();

    int Wipeout();

    void StartUpdate(Sk8::Physics::PhysOut_Scoring *outScoringData);

    void EndUpdate();

    int GetCurrentScore() const;

    void FillOutSequenceData(Output::SequenceData *outSequenceData) const;

    void FillOutCurrentTrickData(Output::TrickEvent *trickEvent) const;

    TrickEntry *GetCurrentTrick();

    const TrickEntry *GetCurrentTrick() const;

    void GetCurrentTrickList(TrickList &trickList) const;

    // 0x82D55998
    bool IsInTrickSequence() const
    {
        return mTotalTricksInSequence > 0;
    }

private:
    TrickEntry *NextTrick();

    void StartNewSequence();

    void ScoreTrick(const TrickEntry *trick);
};

} // namespace Score
} // namespace Sk8

#endif // SCORE_SEQUENCESCORER_H
