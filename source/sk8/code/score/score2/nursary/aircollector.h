// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Score::AirCollector: the score2 collector that scores air periods (trajectory, spins, flips, grabs).

#ifndef SCORE_SCORE2_NURSARY_AIRCOLLECTOR_H
#define SCORE_SCORE2_NURSARY_AIRCOLLECTOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "nursary.h"
#include "rotationtracker.h"
#include "score/score2/types/scorable.h"

namespace Sk8 {
namespace Physics {

struct PhysOut;

} // namespace Physics

namespace Score {

class GlobalMetrics;
class ScoreHolder;

/// Score2 collector for the time the skater is in the air, 752 bytes: from the takeoff deck position and
/// normal it measures horizontal distance, height to peak and total height gain, tracks player and
/// board spin (180s) and flips, grab and tweak time, and scores the first scorable (the trick that
/// started the air) and the air scorable, with how the air started (switch, fakie, stationary, from a
/// manual or grind).
class AirCollector : public Nursary
{
    rw::math::vpu::Vector3 mTakeoffDeckPos;
    rw::math::vpu::Vector3 mTakeoffNormal;
    Scorable mFirstScorable;
    Scorable mAirScorable;
    float mTakeoffAltitude;
    float mHighestAltitude;
    float mMetric_HorizontalDistance;
    float mMetric_HeightToPeak;
    float mMetric_TotalHeightGain;
    float mTotalTrickPoints;
    float mAirGrabTime;
    RotationTracker mPlayerSpinTracker;
    RotationTracker mBoardSpinTracker;
    unsigned int mTrickCount;
    unsigned int mTweakedGrabSequenceCount;
    int mMetric_PlayerSpin180Count;
    int mMetric_NumPlayerFlips;
    int mAirFrames;
    float mHorizontalDistancePoints;
    float mHeightToPeakPoints;
    float mTotalHeightGainPoints;
    float mPlayerSpinPoints;
    float mPlayerFlipPoints;
    float mTransitionToAirPointScalar;
    float mBankedSpinValueInDegrees;
    bool mStartedSwitched;
    bool mStartedFakie;
    bool mStartedFromStationary;
    bool mStartedFromManual;
    bool mStartedFromGrind;
    bool mTweakOccuredInAir;
    bool mGrabOccuredInAir;
    bool mIsAccumulatingBothBoardAndPlayerSpin;

public:
    AirCollector(Sk8::Physics::PhysOut *physOut, GlobalMetrics *globalMetrics, ScoreHolder *scoreHolder);

    virtual ~AirCollector();

    virtual void Reset();

    virtual void Enter();

    virtual void Exit(bool scoreTricksInProgress);

    virtual void Update2_TrickAnalysis();

    virtual float GetLineDecrimentFraction() const;

    virtual float GetMomentumDecrimentFraction() const;

    virtual bool IsActivitySequenceWorthy(bool wasInSequence) const;

    // 0x82F8C298
    virtual const char *GetCollectorName() const
    {
        return "Air";
    }

    virtual void FillPhysOut();

    static int GetSpin180CountFromAngle(const float angleInDegrees, const float threshold);

    virtual void DebugDraw(int textX, int &outTextY) const;

private:
    bool WasLandingSketchy();

    void UpdateScorableList();

    void EndCurrentTrick();

    void StartNewTrick(EScorableID newScorableID, unsigned int startTick, float additionalMinTrickTime);

    void ConvertToTrick(EScorableID newScorableID);

    float GetCombinedSpinValueInDegrees() const;

    float UpdateTrajectoryMetrics();

    float UpdateTricks();

    void AddMetricToTrickScore(EScorableID id, float points);

    void EndMetric(EScorableID id, float points);
};

rw::math::vpu::Vector3 RemoveComponentFromVector(const rw::math::vpu::Vector3 &inVec, const rw::math::vpu::Vector3 &componentVec);

int RoundAngle(float angle, float threshold, float divisor);

} // namespace Score
} // namespace Sk8

#endif // SCORE_SCORE2_NURSARY_AIRCOLLECTOR_H
