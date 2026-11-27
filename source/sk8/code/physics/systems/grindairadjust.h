// (c) Electronic Arts. All Rights Reserved.

/// \file
/// GrindAirAdjust: steers an airborne board onto a nearby grind (grind assist).

#ifndef PHYSICS_SYSTEMS_GRINDAIRADJUST_H
#define PHYSICS_SYSTEMS_GRINDAIRADJUST_H

#if defined _MSC_VER
    #pragma once
#endif

#include "physics/physdata.h"
#include "rw/math/vpu/vector3.h"

namespace Sk8 {
namespace Physics {

/// The grind orientations a predicted grind allows (80 bytes): the geometry type (thin rail, fat rail,
/// ledge), whether the grind is garbage, and the board slide, tip slide, backslash and high side
/// directions; TrajectorySelector points to one (GetPossibleGrindOrientations).
struct PossibleGrindOrientations
{
    eGrindGeometryType mGrindGeometryType;
    bool mIsGarbage;
    rw::math::vpu::Vector3 mBoardslideDir;
    rw::math::vpu::Vector3 mTipslideDir;
    rw::math::vpu::Vector3 mBackslashDir;
    rw::math::vpu::Vector3 mHighSideDir;
};

/// Input of the grind air adjustment (512 bytes, GrindAirAdjust::Start): the predicted grind
/// primitive, its possible orientations and six target orientations.
struct GrindAirAdjustIn
{
    GrindPrimitive mGrindPrimitive;
    PossibleGrindOrientations mGrindOrientations;
    rw::math::vpu::Matrix44Affine mTargetOrientations[6];
};

} // namespace Physics
} // namespace Sk8

namespace Sk8 {
namespace Physics {

/// The result of GrindAirAdjust::UpdateGrindAdjust (filled by UpdateOffset and UpdateAngle): the grind
/// direction (z axis of the grind transform), the total position and Euler orientation adjustments,
/// and whether an adjustment was made (UpdateOffset sets it).
struct GrindAirAdjustOut
{
    rw::math::vpu::Vector3 mGrindDirection;
    rw::math::vpu::Vector3 mOffset;
    rw::math::vpu::Vector3 mOrientationEuler;
    bool mAdjustmentRequired;
};

} // namespace Physics
} // namespace Sk8

namespace Sk8 {
namespace Physics {

struct PhysOut;
struct ProcessedPhysIn;

/// Grind assist in the air: predicts the deck over the next frames, picks the contact point and grind type
/// that will meet the grind, and spreads the position and orientation corrections over the frames left.
class GrindAirAdjust
{
    GrindAirAdjustTargets mTargets[6];
    const PhysOut *mPhysOut;
    const ProcessedPhysIn *mProcessedPhysIn;
    GrindAirAdjustIn mGrindAirAdjustIn;
    bool mStarted;
    bool mActivated;
    rw::math::vpu::Matrix44Affine mDeckTransform[12];
    rw::math::vpu::Vector3 mOffsetPos[5];
    rw::math::vpu::Vector3 mContactPos[12][5];
    rw::math::vpu::Vector3 mComToDeckLast;
    eGrindAirAdjust_Contact mContact[9];
    eGrindAirAdjust_Type mType[9];
    rw::math::vpu::Vector3 mGrindPlaneIntersection[5];
    rw::math::vpu::Vector3 mNearestPointOnGrind[5];
    rw::math::vpu::Vector3 mWorldOffsetToHitGrind[5];
    float mFramesToHitGrindPlane[5];
    float mDistanceToGrind[5];
    float mAngleBetweenDeckZandGrind[12];
    rw::math::vpu::Matrix44Affine mTargetOrientation[9];
    rw::math::vpu::Matrix44Affine mGrindTransform;
    rw::math::vpu::Matrix44Affine mGrindVelTransform;
    rw::math::vpu::Vector3 mPosAdjustPerFrame;
    rw::math::vpu::Vector3 mTotalAdjust;
    rw::math::vpu::Vector3 mOrientAdjustPerFrame;
    rw::math::vpu::Vector3 mOrientTotalAdjust;
    rw::math::vpu::Vector3 mProjectedZAxisOfDeck;
    bool mChosenContactValid;
    int mChosenContact;
    int mChosenGrindType;
    int mLastChosenGrindType;
    float mChosenPredictedAngle;
    float mXAngleDist;
    float mYAngleDist;
    float mClosestFrameToHit;
    int mNumFramesToTest;

public:
    GrindAirAdjust(const PhysOut *physOut, const ProcessedPhysIn *processedPhysIn);

    void Start(GrindAirAdjustIn grindAirAdjustIn)
    {
        mStarted = true;
        mGrindAirAdjustIn = grindAirAdjustIn;
        mChosenContactValid = false;
        mChosenContact = -1;
        mChosenGrindType = -1;
        mLastChosenGrindType = -1;
        mPosAdjustPerFrame = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
        mTotalAdjust = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
        mOrientAdjustPerFrame = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
        mOrientTotalAdjust = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
        InitTargets();
    }

    void Activate()
    {
        mActivated = mStarted;
    }

    void Stop()
    {
        mStarted = false;
        mActivated = false;
    }

    GrindAirAdjustOut UpdateGrindAdjust(const rw::math::vpu::Matrix44Affine &result);

private:
    void InitTargets();

    void DebugDraw();

    bool IsThisGrindTypeWithinRange(int grindType);

    void InitUpdate();

    bool DoesDeckCrossGrindPlane();

    void ProjectPoints();

    void CalculateGrindTransform();

    void SelectContactPoint();

    void SelectGrind();

    float CalculateAngleBetweenDeckZandGrind(int frame);

    float CalculateAngleBetweenDeckZAndDesiredLandingZ();

    float CalculateXRotAngleToAchieveTargetZ(const rw::math::vpu::Vector3 &desiredZAxis, const rw::math::vpu::Vector3 &projectedZAxis);

    void UpdateOffset(GrindAirAdjustOut &ret);

    void UpdateAngle(GrindAirAdjustOut &ret);
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_SYSTEMS_GRINDAIRADJUST_H
