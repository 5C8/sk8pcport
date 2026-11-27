// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Score::GrindCollector: the score2 collector that scores grinds.

#ifndef SCORE_SCORE2_NURSARY_GRINDCOLLECTOR_H
#define SCORE_SCORE2_NURSARY_GRINDCOLLECTOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "nursary.h"
#include "score/score2/types/timedarclengthscorable.h"

namespace Sk8 {
namespace Physics {

struct PhysOut;

} // namespace Physics

namespace Score {

class GlobalMetrics;
class ScoreHolder;

/// Score2 collector for grinds, 352 bytes: the grind scorable and its timed arc-length tracker
/// (points from grind time and distance).
class GrindCollector : public Nursary
{
    Scorable mGrindScorable;
    TimedArcLengthScorable<Sk8::PointNegGraphData8,Sk8::PointNegGraphData8> mGrindTracker;

public:
    GrindCollector(Sk8::Physics::PhysOut *physOut, GlobalMetrics *globalMetrics, ScoreHolder *scoreHolder);

    virtual ~GrindCollector();

    virtual void Reset();

    virtual void Enter();

    virtual void Exit(bool scoreTricksInProgress);

    virtual void Update2_TrickAnalysis();

    virtual float GetLineDecrimentFraction() const;

    virtual float GetMomentumDecrimentFraction() const;

    virtual bool IsActivitySequenceWorthy(bool wasInSequence) const;

    // 0x82F8C728
    virtual const char *GetCollectorName() const
    {
        return "Grind";
    }

    virtual void FillPhysOut();

    virtual void DebugDraw(int textX, int &outTextY) const;

private:
    void EndCurrentTrick();

    void StartNewTrick(EScorableID newScorableID);
};

} // namespace Score
} // namespace Sk8

#endif // SCORE_SCORE2_NURSARY_GRINDCOLLECTOR_H
