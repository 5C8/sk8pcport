// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::TrajectorySelector: predicts the air trajectories of a launch and picks the best one.

#ifndef PHYSICS_SYSTEMS_PHYSICSTRAJECTORYSELECTOR_H
#define PHYSICS_SYSTEMS_PHYSICSTRAJECTORYSELECTOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "physics/physicsprediction.h"
#include "rw/math/vpu/detail/constants_operation_inline.h"
#include "rw/math/vpu/matrix44affine.h"
#include "rw/math/vpu/vector3.h"
#include "xcore/impl/assert.h"
#include "physics/collision/grinddata.h"

namespace Sk8 {

class Entity;
namespace Physics {

struct PhysOut;
struct PossibleGrindOrientations;
struct ProcessedPhysIn;

} // namespace Physics

class SyncLog;

namespace Physics {

/// What a trajectory launch starts from: the reckoning orientation and its inverse, the launch velocity
/// and the velocity before the jump, the animation and physics positions of the centre of mass and the
/// board, the cone of launch directions, the timestep, the number of trajectories and whether the player
/// jumped.
struct TrajectoryLaunchInfo
{
    rw::math::vpu::Matrix44Affine reckoningOrient;
    rw::math::vpu::Matrix44Affine reckoningOrientInverse;
    rw::math::vpu::Vector3 startVel;
    rw::math::vpu::Vector3 velBeforeJump;
    rw::math::vpu::Vector3 comPosAnim;
    rw::math::vpu::Vector3 boardPosAnim;
    rw::math::vpu::Vector3 boardPos;
    rw::math::vpu::Vector3 comPos;
    float coneAngleX;
    float coneAngleZ;
    float timeDelta;
    int numTrajectories;
    bool playerJumped;

    // 0x82DBF330
    TrajectoryLaunchInfo()
        : reckoningOrient(rw::math::vpu::GetMatrix44Affine_Identity())
        , reckoningOrientInverse(rw::math::vpu::GetMatrix44Affine_Identity())
        , startVel(rw::math::vpu::GetVector3_Zero())
        , velBeforeJump(rw::math::vpu::GetVector3_Zero())
        , comPosAnim(rw::math::vpu::GetVector3_Zero())
        , boardPosAnim(rw::math::vpu::GetVector3_Zero())
        , boardPos(rw::math::vpu::GetVector3_Zero())
        , comPos(rw::math::vpu::GetVector3_Zero())
        , coneAngleX(0.0f)
        , coneAngleZ(0.0f)
        , timeDelta(0.0f)
        , numTrajectories(0)
        , playerJumped(false)
    {
    }
};

/// Launches up to MAX_NUM_TRAJECTORIES trajectory predictions for a jump, scores them (grinds, wall rides,
/// landing surface, AI paths) and keeps the winner: its landing position, normal and velocity, and the grind
/// it targets.
class TrajectorySelector
{
public:
    enum
    {
        MAX_NUM_TRAJECTORIES = 16,
    };

    /// How a predicted trajectory meets a grind primitive: closest point, collision point, grind direction,
    /// the trajectory's direction in the grind's plane, distance, and when and where it crosses that plane.
    struct GrindTrajectoryResults
    {
        rw::math::vpu::Vector3 mClosestPointOnPrimitive;
        rw::math::vpu::Vector3 mCollisionPoint;
        rw::math::vpu::Vector3 mGrindDir;
        rw::math::vpu::Vector3 mTrajDirInPlaneOfGrind;
        float mDistToGrind;
        float mGrindPlanePenetrationTime;
        int mGrindPlanePenetrationIndex;
        int mGrindIndex;
        bool mIsValid;

        // 0x82DD1750
        GrindTrajectoryResults()
            : mClosestPointOnPrimitive(rw::math::vpu::GetVector3_Zero())
            , mCollisionPoint(rw::math::vpu::GetVector3_Zero())
            , mGrindDir(rw::math::vpu::GetVector3_Zero())
            , mTrajDirInPlaneOfGrind(rw::math::vpu::GetVector3_Zero())
            , mDistToGrind(0.0f)
            , mGrindPlanePenetrationTime(0.0f)
            , mGrindPlanePenetrationIndex(0)
            , mGrindIndex(0)
            , mIsValid(false)
        {
        }
    };

    /// One predicted trajectory: its launch velocity and its landing normal, velocity and position.
    struct TrajectoryData
    {
        rw::math::vpu::Vector3 mTrajectoryVelocity;
        rw::math::vpu::Vector3 mTrajectoryLandingNormal;
        rw::math::vpu::Vector3 mTrajectoryLandingVel;
        rw::math::vpu::Vector3 mTrajectoryLandingPos;

        // 0x82DD17A8
        TrajectoryData()
            : mTrajectoryVelocity(rw::math::vpu::GetVector3_Zero())
            , mTrajectoryLandingNormal(rw::math::vpu::GetVector3_Zero())
            , mTrajectoryLandingVel(rw::math::vpu::GetVector3_Zero())
            , mTrajectoryLandingPos(rw::math::vpu::GetVector3_Zero())
        {
        }
    };

private:
    future<PredictionResults,1> mPhysicsPredictorQuery[16];
    PredictionResults *mWinningResults;
    TrajectoryLaunchInfo mLaunchInfo;
    TrajectorySelector::TrajectoryData mTrajectoryData[16];
    TrajectorySelector::TrajectoryData mWinningData;
    tTrajectory mWinningTrajectoryCOM;
    rw::math::vpu::Vector3 mInitialOffset;
    rw::math::vpu::Vector3 mCOMPosLocalSpace;
    rw::math::vpu::Vector3 mAIPath_COMPosLocalSpace;
    rw::math::vpu::Vector3 mAIPath_TrajError;
    rw::math::vpu::Vector3 mBoardPosLocalSpace;
    rw::math::vpu::Vector3 mStartBoardPos;
    rw::math::vpu::Vector3 mStartTrajectoryPos;
    rw::math::vpu::Vector3 mSuggestedLandingNormal;
    GrindPrimitive mGrindPrimitive;
    GrindDataQueryResult mGrindTestResults;
    bool mGrindTestResultsValid;
    const Sk8::Entity *mOwner;
    const ProcessedPhysIn *mProcessedPhysIn;
    PossibleGrindOrientations *mPossibleGrindOrientations;
    float mScores[16];
    float mWallRideScore[16];
    float mHighestWallRideCollPos;
    int mPass;
    int mNumTrajectories;
    int mBestTrajectory;
    bool mIsWallRide[16];
    bool mOnVert;
    bool mGrindBonusAwarded;
    bool mTargetingGrind;
    bool mSuggestedLandingNormalIsValid;
    bool mJustStartedQuery;
    bool mReady;
    bool mIsAITrajectoryFollowing;
    bool mHasJustChanged;
    bool mTargetingWallRide;

public:
    TrajectorySelector(const Sk8::Entity *owner, const ProcessedPhysIn *processedPhysIn);

    ~TrajectorySelector();

    void Reset();

private:
    void Launch();

public:
    void Launch(TrajectoryLaunchInfo &launchInfo);

    // 0x82DBDFF8
    bool Waiting()
    {
        return !mJustStartedQuery;
    }

    bool IsReady();

    // 0x82DBE010
    bool IsTargetingGrind() const
    {
        return mTargetingGrind;
    }

    // 0x82DCF9C8
    bool IsTargetingWallRide() const
    {
        return mTargetingWallRide;
    }

    bool Update();

    void FillPhysOut(PhysOut *physOut) const;

    // 0x82DBE020
    bool HasJustChanged()
    {
        return mHasJustChanged;
    }

    rw::math::vpu::Vector3 GetTrajPos(int index) const;

    // 0x82DBF420
    rw::math::vpu::Vector3 GetStartPos() const
    {
        return mStartBoardPos;
    }

    // 0x82DBF438
    rw::math::vpu::Vector3 GetTrajectoryOffset() const
    {
        return mCOMPosLocalSpace;
    }

    rw::math::vpu::Vector3 GetLandingNormal();

    rw::math::vpu::Vector3 GetLandingPos();

    rw::math::vpu::Vector3 GetLandingVel();

    rw::math::vpu::Vector3 GetSuggestedLandingNormal(const rw::math::vpu::Vector3 &defaultValue);

    rw::math::vpu::Vector3 GetLocalPosOfCOM(rw::math::vpu::Matrix44Affine reckoningOrientation) const;

    rw::math::vpu::Vector3 GetBoardPos(int index, rw::math::vpu::Vector3 boardWorld, rw::math::vpu::Vector3 comToDeckWorld, rw::math::vpu::Vector3 comWorld, rw::math::vpu::Matrix44Affine reckoningOrientation);

    // (#line: the asserts report the lines of the original header.)
    // 0x82DC3090
    GrindPrimitive GetTargetGrind() const
    {
#line 97
        XCORE_ASSERT(mTargetingGrind);
        return mGrindPrimitive;
    }

    // 0x82DBE030
    PossibleGrindOrientations *GetPossibleGrindOrientations() const
    {
#line 98
        XCORE_ASSERT(mTargetingGrind);
        return mPossibleGrindOrientations;
    }

    PredictionResults &GetTrajectoryResults() const;

    int GetClosestTrajectoryIndexToCOM(const rw::math::vpu::Vector3 &comPos, const rw::math::vpu::Matrix44Affine &orientation, rw::math::vpu::Vector3 &offset);

    void GetSyncLog(Sk8::SyncLog &log) const;

    // 0x82DBF450
    rw::math::vpu::Vector3 GetLaunchVel()
    {
        return mLaunchInfo.startVel;
    }

private:
    bool FindBestGrind(PredictionResults &predRes, const rw::math::vpu::Vector3 &landingVel, const GrindDataQueryResult &res, TrajectorySelector::GrindTrajectoryResults *outResults);

    bool ConsiderGrindPrimitive(PredictionResults &predRes, const GrindPrimitive &primitive, TrajectorySelector::GrindTrajectoryResults *outResults);

    rw::math::vpu::Vector3 CalculateGrindLandingNormal(const rw::math::vpu::Vector3 &grindNormal, const rw::math::vpu::Vector3 &grindDirection, const rw::math::vpu::Vector3 &trajectoryVel, const rw::math::vpu::Vector3 &posOnGrind);

    void LaunchAIPath();

    void InitTrajectoryInfo();

    void AdjustStartingVelOnVerts();

    bool AIPathIsUseable();

    PredictionResults &GetWinningTrajectory() const;

    rw::math::vpu::Vector3 CalculateLandingNormal(const PredictionResults &result);

    rw::math::vpu::Vector3 CalculateLandingVel(const PredictionResults &result);

    void CalculateTrajectoryScores();

    float CalculateGrindScore(PredictionResults &predRes, const rw::math::vpu::Vector3 &landingVel);

    float CalculateGrindPenalty(PredictionResults &predRes);

    float CalculateWallRideScore(PredictionResults &predRes, int index, bool nearGrind);

    float CalculateSurfaceScore(PredictionResults &predRes);

    void AddWallRideScores();

    bool AnalyzeAndAdjustTrajectory(PredictionResults &predRes, const GrindDataQueryResult &res, const rw::math::vpu::Vector3 &landingVel);

    void AdjustTrajectory(PredictionResults &predRes, int index, rw::math::vpu::Vector3 adjust);

    bool IsSecondPassRequired();

    void LaunchSecondPass();

    void DebugDrawTrajectory(tTrajectory &traj, int index);

    void DebugDrawTrajectory(PredictionResults &predRes);

    void CalculateCOMTrajectory();
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_SYSTEMS_PHYSICSTRAJECTORYSELECTOR_H
