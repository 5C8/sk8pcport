// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Score::GroundCollector: the score2 collector that scores tricks on the ground (manuals, powerslides, reverts, grabs).

#ifndef SCORE_SCORE2_NURSARY_GROUNDCOLLECTOR_H
#define SCORE_SCORE2_NURSARY_GROUNDCOLLECTOR_H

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

/// Score2 collector for the time on the ground, 928 bytes: the powerslide, manual, grab and revert
/// scorables with timed arc-length trackers for the first three, the powerslide state, the last
/// animation revert type, and whether manuals connect sequences.
class GroundCollector : public Nursary
{
    float mTotalTrickScore;
    ePowerslideState mPowerslideState;
    Scorable mPowerslideScorable;
    Scorable mManualScorable;
    Scorable mGrabScorable;
    Scorable mRevertScorable;
    unsigned int mNumFramesOnGround;
    ERevertType mMostRecentAnimRevertType;
    bool mReverting;
    bool mManualsAreConnectors;
    TimedArcLengthScorable<Sk8::PointNegGraphData8,Sk8::PointNegGraphData8> mPowerslideTracker;
    TimedArcLengthScorable<Sk8::PointNegGraphData8,Sk8::PointNegGraphData8> mManualTracker;
    TimedArcLengthScorable<Sk8::PointNegGraphData8,Sk8::PointNegGraphData8> mGrabTracker;

public:
    GroundCollector(Sk8::Physics::PhysOut *physOut, GlobalMetrics *globalMetrics, ScoreHolder *scoreHolder);

    virtual ~GroundCollector();

    virtual void Reset();

    virtual void Enter();

    virtual void Exit(bool scoreTricksInProgress);

    virtual void Update2_TrickAnalysis();

    virtual float GetLineDecrimentFraction() const;

    virtual float GetMomentumDecrimentFraction() const;

    virtual bool IsActivitySequenceWorthy(bool wasInSequence) const;

    // 0x82F8C910
    virtual const char *GetCollectorName() const
    {
        return "Ground";
    }

    virtual void FillPhysOut();

    void SetManualsAreConnectors(bool manualsAreConnectors);

    bool IsManualling() const;

    virtual void DebugDraw(int textX, int &outTextY) const;

private:
    bool IsPumping() const;

    bool IsWallRiding() const;

    bool DoesWallRidingMaintainSequence() const;

    void EndCurrentPowerslide();

    void StartNewPowerslide(EScorableID newScorableID);

    void EndCurrentManual();

    void StartNewManual(EScorableID newScorableID);

    float EndCurrentRevert();

    void StartNewRevert(EScorableID newScorableID);

    void EndCurrentGrab();

    void StartNewGrab(EScorableID newScorableID);

    float UpdatePowerslide();

    float UpdateManual();

    float UpdateRevert();

    float UpdateGrabs();
};

} // namespace Score
} // namespace Sk8

#endif // SCORE_SCORE2_NURSARY_GROUNDCOLLECTOR_H
