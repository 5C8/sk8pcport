// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Score::Nursary: base class of the score2 collectors (air, ground, grind, other).

#ifndef SCORE_SCORE2_NURSARY_NURSARY_H
#define SCORE_SCORE2_NURSARY_NURSARY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "generated/attribsys/classes/scoring2_general.h"
#include "generated/attribsys/classes/scoring2_states.h"
#include "score/score2/types/privatetypes.h"

namespace Sk8 {
namespace Physics {

struct PhysOut;

} // namespace Physics

namespace Score {

class GlobalMetrics;
class Scorable;
class ScoreHolder;

/// Base class of the score2 collectors (AirCollector, GroundCollector, GrindCollector, OtherCollector), 136 bytes.
/// Holds the skater's PhysOut, GlobalMetrics and ScoreHolder and the scoring2_states and scoring2_general attributes.
/// Update1_Common (ProcessAnimData) copies the current trick animation data from the PhysOut trick block and maps
/// the animation name to a scorable id; the collectors implement Update2_TrickAnalysis, IsActivitySequenceWorthy,
/// GetCollectorName, the decrement fractions and DebugDraw. StartScorable starts a Scorable; AnimAnalysisDebugDraw
/// prints the animation analysis flags.
class Nursary
{
protected:
    Sk8::Physics::PhysOut *mPhysOut;
    GlobalMetrics *mGlobalMetrics;
    ScoreHolder *mScoreHolder;
    Attrib::Gen::scoring2_states mScoring2_states;
    Attrib::Gen::scoring2_general mScoring2_general;
    AnimAnalysis mAnimAnalysis;

public:
    Nursary(Sk8::Physics::PhysOut *physOut, GlobalMetrics *globalMetrics, ScoreHolder *scoreHolder);

    virtual ~Nursary();

    void Update1_Common();

    virtual void Update2_TrickAnalysis() = 0;

    virtual void Reset();

    void ResetSequence();

    virtual void Enter();

    virtual void Exit(bool scoreTricksInProgress);

    virtual bool IsActivitySequenceWorthy(bool) const = 0;

    virtual const char *GetCollectorName() const = 0;

    virtual float GetLineDecrimentFraction() const = 0;

    virtual float GetMomentumDecrimentFraction() const = 0;

    virtual void FillPhysOut();

    void AnimAnalysisDebugDraw(int textX, int &outTextY) const;

    virtual void DebugDraw(int textX, int &outTextY) const = 0;

private:
    void StartScorable(const char *name, EScorableID id, float pointScalar, Scorable *scorable_outArg, unsigned int startTick, float additionalMinTrickTime) const;

protected:
    void StartScorable(const Util::FastString<30> &grindName, EScorableID id, float pointScalar, Scorable *scorable_outArg, unsigned int startTick, float additionalMinTrickTime) const;

    void StartScorable(const Util::FastString<36> &animName, EScorableID id, float pointScalar, Scorable *scorable_outArg, unsigned int startTick, float additionalMinTrickTime) const;

private:
    void ProcessAnimData();
};

} // namespace Score
} // namespace Sk8

#endif // SCORE_SCORE2_NURSARY_NURSARY_H
