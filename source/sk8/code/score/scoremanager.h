// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Score::ScoreManager: the skater's score, fed tricks by the scoring conditioner.

#ifndef SCORE_SCOREMANAGER_H
#define SCORE_SCOREMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace Physics {

struct AnimOutTrickData;
struct PhysOut_Scoring;

} // namespace Physics

namespace Score {

class LineScorer;
class SequenceScorer;

/// Owns the sequence and line scorers: tricks build the current sequence, landed sequences are
/// banked into the line, and the total score is kept here.
class ScoreManager
{
    int mScore;
    SequenceScorer *mSequenceScorer;
    LineScorer *mLineScorer;

public:
    ScoreManager();

    ~ScoreManager();

    void Reset();

    void StartUpdate(Sk8::Physics::PhysOut_Scoring *outScoringData);

    void EndUpdate();

    void StartNewTrick(const Sk8::Physics::AnimOutTrickData &trickData, bool disableManualsForTrickTransitions, bool startedSwitched);

    void LandTrick();

    void EndTrickSequence();

    void NotTricking();

    void Wipeout();

    int GetScore() const
    {
        return mScore;
    }

    LineScorer *GetLineScorer()
    {
        return mLineScorer;
    }

    const LineScorer *GetLineScorer() const;

    SequenceScorer *GetSequenceScorer()
    {
        return mSequenceScorer;
    }

    const SequenceScorer *GetSequenceScorer() const;

private:
    void AddSequence(int sequenceScore);
};

} // namespace Score
} // namespace Sk8

#endif // SCORE_SCOREMANAGER_H
