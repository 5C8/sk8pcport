// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Score::OtherCollector: the score2 collector for states no other collector scores.

#ifndef SCORE_SCORE2_NURSARY_OTHERCOLLECTOR_H
#define SCORE_SCORE2_NURSARY_OTHERCOLLECTOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "nursary.h"

namespace Sk8 {
namespace Physics {

struct PhysOut;

} // namespace Physics

namespace Score {

class GlobalMetrics;
class ScoreHolder;

/// Score2 collector for every other skater state, 136 bytes (only the Nursary base): scores nothing
/// itself.
class OtherCollector : public Nursary
{
public:
    OtherCollector(Sk8::Physics::PhysOut *physOut, GlobalMetrics *globalMetrics, ScoreHolder *scoreHolder);

    virtual ~OtherCollector();

    virtual void Reset();

    virtual void Enter();

    virtual void Exit(bool scoreTricksInProgress);

    virtual void Update2_TrickAnalysis();

    virtual float GetLineDecrimentFraction() const;

    virtual float GetMomentumDecrimentFraction() const;

    virtual bool IsActivitySequenceWorthy(bool wasInSequence) const;

    // 0x82F97178
    virtual const char *GetCollectorName() const
    {
        return "Other";
    }

    virtual void FillPhysOut();

    virtual void DebugDraw(int textX, int &outTextY) const;
};

} // namespace Score
} // namespace Sk8

#endif // SCORE_SCORE2_NURSARY_OTHERCOLLECTOR_H
