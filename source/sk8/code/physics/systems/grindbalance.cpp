// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::GrindBalance: the grind normal and target up vector of a grind, the lean off droppable grinds and
/// the automatic exit when that lean goes too far.
#include "grindbalance.h"

#include "generated/attribsys/classes/physics_grinds.h"
#include "physics/collision/grindprediction.h"
#include "physics/physicsutility.h"
#include "physics/privatephysdata.h"
#include "rw/math/fpu/constants.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/util/singletonholder.h"
#include "util/globalattributecollection.h"

typedef SingletonHolder<Sk8::GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<Sk8::GlobalAttributeCollection> > TheGlobalAttributeCollection;

namespace Sk8 {
namespace Physics {

static cVarIntRef kLeanMinNonGrindFrames("Physics_Grinds_Balance", "kLeanMinNonGrindFrames", "Lean Min Non Grind Frames", 20, 0, 100, NULL);

static cVarFloatRef kCurbExitStartTime("Physics_Grinds_Balance", "kCurbExitStartTime", "Curb Exit Start Time", 2.0, 0.0, 4.0, NULL);
static cVarFloatRef kFairlySteepExitStartTime("Physics_Grinds_Balance", "kFairlySteepExitStartTime", "Fairly Steep Exit Start Time", 0.8f, 0.0, 4.0, NULL);
static cVarFloatRef kCopingExitStartTime("Physics_Grinds_Balance", "kCopingExitStartTime", "Coping Exit Start Time", 0.1f, 0.0, 4.0, NULL);

/**
  \brief Constructor: the grind normal points up, the high side along x, and the lean is reset.
  \param processedPhysIn  The processed physics input.
*/
// 0x82DD2BA8
GrindBalance::GrindBalance(ProcessedPhysIn *processedPhysIn)
: mProcessedPhysIn(processedPhysIn)
{
    mGrindNormal.mV = rw::math::vpu::detail::gJVector;
    mHighSideDir.mV = rw::math::vpu::detail::gIVector;
    mTimeInDroppableGrind = 0.0;
    mExitTiltAngleDeg = 0.0;
    mNonGrindFrames = kLeanMinNonGrindFrames + 1;
    mExitStartTime = kCurbExitStartTime;
}

/**
  \brief Updates the target up vector, the exit lean and the automatic exit request of the grind.
  \param grindInvestigation_outArg  The grind investigation; receives the results.
  \param physicsIsland              The physics island the exit test line is cast into.
*/
// 0x82DE8C98
void GrindBalance::Update(GrindInvestigation *grindInvestigation_outArg, Island &physicsIsland)
{
    UpdateTargetUpVector(grindInvestigation_outArg);
    UpdateExitLean(grindInvestigation_outArg);
    UpdateForceExit(grindInvestigation_outArg, physicsIsland);
}

static cVarFloatRef kNormalSmoothness("Physics_Grinds_Balance", "kNormalSmoothness", "Normal Smoothness", 0.925f, 0.0, 1.0, NULL);
static cVarFloatRef kUpVectorSmoothness("Physics_Grinds_Balance", "kUpVectorSmoothness", "Up Vector Smoothness", 0.8f, 0.0, 1.0, NULL);
static cVarFloatRef kTipslideNormalSmoothness("Physics_Grinds_Balance", "kTipslideNormalSmoothness", "Tipslide Normal Smoothness", 0.85f, 0.0, 1.0, NULL);
static cVarFloatRef kCommonNormalSmoothness("Physics_Grinds_Balance", "kCommonNormalSmoothness", "Common Normal Smoothness", 0.97f, 0.0, 1.0, NULL);
static cVarFloatRef kMaxBalanceAngleDeg("Physics_Grinds_Balance", "kMaxBalanceAngleDeg", "Max Balance Difference from Deck [deg]", 14.0, 0.0, 45.0, NULL);

/**
  \brief Works out the grind normal and the target up vector of a possible grind. The grind normal is the smoothed
         up vector (the skater's own up vector out of a grind) with its part along the grind taken out; the target up
         vector is the skater's up vector smoothed towards the geometry's upmost normal, held within
         kMaxBalanceAngleDeg of the grind normal.
  \param grindInvestigation_outArg  The grind investigation; receives mGrindNormal and mTargetUpVector.
*/
// 0x82DDBFF8
#line 67
void GrindBalance::UpdateTargetUpVector(GrindInvestigation *grindInvestigation_outArg)
{
    if (grindInvestigation_outArg->mIsGrindPossible)
    {
        const rw::math::vpu::Vector3 tiltedUpmostNormal = GrindPrediction::CalcTiltedUpmostNormal(grindInvestigation_outArg->mGrindGeometry);

        // While grinding, the last grind normal moves smoothly towards the geometry: tip slides and backslashes
        // towards its upmost normal, the other grinds towards the tilted one.
        rw::math::vpu::Vector3 upVector;
        if (mProcessedPhysIn->mPhysicsCategory == PHYSICS_CATEGORY_GRIND)
        {
            const ePhysicsState physicsState = mProcessedPhysIn->mPhysicsState;
            if (physicsState == PHYSICS_STATE_GRIND_TIPSLIDE || physicsState == PHYSICS_STATE_GRIND_BACKSLASH)
            {
                upVector = mGrindNormal * kTipslideNormalSmoothness + grindInvestigation_outArg->mGrindGeometry.mUpmostNormal * (1.0f - kTipslideNormalSmoothness);
            }
            else
            {
                upVector = mGrindNormal * kNormalSmoothness + tiltedUpmostNormal * (1.0f - kNormalSmoothness);
            }
        }
        else
        {
            upVector = mProcessedPhysIn->mUpVector;
        }

        // The grind normal is the up vector square to the grind direction.
        const rw::math::vpu::Vector3 grindSide = rw::math::vpu::Cross(grindInvestigation_outArg->mGrindDir, upVector);
        const rw::math::vpu::Vector3 grindNormal = rw::math::vpu::Cross(grindSide, grindInvestigation_outArg->mGrindDir);
        const float grindNormalLength = rw::math::vpu::Magnitude(grindNormal);
        grindInvestigation_outArg->mGrindNormal = grindNormalLength > 0.001f ? grindNormal / grindNormalLength : grindInvestigation_outArg->mGrindGeometry.mUpmostNormal;
        mGrindNormal = grindInvestigation_outArg->mGrindNormal;

        grindInvestigation_outArg->mTargetUpVector = mProcessedPhysIn->mUpVector * kUpVectorSmoothness + grindInvestigation_outArg->mGrindGeometry.mUpmostNormal * (1.0f - kUpVectorSmoothness);
        const float len = rw::math::vpu::Magnitude(grindInvestigation_outArg->mTargetUpVector);









        XCORE_ASSERT(len > 0.f);
        grindInvestigation_outArg->mTargetUpVector = grindInvestigation_outArg->mTargetUpVector / len;

        // Too far from the grind normal: rotate the grind normal towards the target by the largest angle allowed.
        const float cosAngle = rw::math::vpu::Clamp(rw::math::vpu::Dot(grindInvestigation_outArg->mGrindNormal, grindInvestigation_outArg->mTargetUpVector),
                                                    rw::math::vpu::VecFloat(-1.0f), rw::math::vpu::VecFloat(1.0f));
        const float angle = rw::math::vpu::ACos(rw::math::vpu::VecFloat(cosAngle));
        const float maxAngle = rw::math::fpu::DegToRad(static_cast<float>(kMaxBalanceAngleDeg));
        if (angle > maxAngle)
        {
            rw::math::vpu::Vector3 axis = rw::math::vpu::Cross(grindInvestigation_outArg->mGrindNormal, grindInvestigation_outArg->mTargetUpVector);
            const float axisLength = rw::math::vpu::Magnitude(axis);
            if (axisLength > 0.001f)
            {
                axis = axis / axisLength;
                grindInvestigation_outArg->mTargetUpVector = PhysicsUtility::RotateVector(axis, maxAngle, grindInvestigation_outArg->mGrindNormal);
            }
            else
            {
                grindInvestigation_outArg->mTargetUpVector = grindInvestigation_outArg->mGrindNormal;
            }
        }
    }
}

/**
  \brief Leans the skater off a droppable grind (a ledge, or a tip slide off anything but a thin rail) once it has
         gone on long enough: the time to start depends on how the grind was entered, the lean angle then follows the
         ExitLeanAngleVsTime graph, towards the high side of the grind. A while off any grind resets it.
  \param grindInvestigation_outArg  The grind investigation; receives mExitTiltAngleDeg, and the grind normal and
                                    target up vector leant by it.
*/
// 0x82DDC6B0
#line 140
void GrindBalance::UpdateExitLean(GrindInvestigation *grindInvestigation_outArg)
{
    const ProcessedPhysIn *processedPhysIn = mProcessedPhysIn;
    const bool isGrindCategory = processedPhysIn->mPhysicsCategory == PHYSICS_CATEGORY_GRIND;
    const bool isGrinding = isGrindCategory || processedPhysIn->mPhysicsState == PHYSICS_STATE_NONSPECIFIC || grindInvestigation_outArg->mIsGrindPossible;
    mNonGrindFrames = isGrinding ? 0 : mNonGrindFrames + 1;
    bool startingTimer = false;
    const bool isOffGrind = mNonGrindFrames > kLeanMinNonGrindFrames;

    // Ledges are droppable, and tip slides on anything but a thin rail.
    const bool isTipslide = grindInvestigation_outArg->mGrindType == GRIND_TYPE_TIPSLIDE;
    const eGrindGeometryType geometryType = grindInvestigation_outArg->mGrindGeometry.mGrindGeometryType;
    const bool isThinRail = geometryType == GRIND_GEOMETRY_TYPE_THIN_RAIL;
    const bool isLedge = geometryType == GRIND_GEOMETRY_TYPE_LEDGE;
    bool isDroppable = !isThinRail;
    if (!isTipslide)
    {
        isDroppable = isLedge;
    }
    else if (!isGrinding)
    {
        isDroppable = false;
    }

    if (isOffGrind)
    {
        mExitTiltAngleDeg = 0.0f;
        mTimeInDroppableGrind = 0.0f;
        mExitStartTime = kCurbExitStartTime;
    }
    else
    {
        const float timeInDroppableGrind = mTimeInDroppableGrind;
        if (timeInDroppableGrind > 0.0f || (isGrinding && isDroppable && grindInvestigation_outArg->mIsGrindPossible))
        {
            if (timeInDroppableGrind == 0.0f)
            {
                // The lean starts sooner the steeper the grind was entered.
                float exitStartTime;
                switch (grindInvestigation_outArg->mGrindEntryType)
                {
                case GRIND_ENTRY_RIDE_FROM_BELOW:
                    exitStartTime = kFairlySteepExitStartTime;
                    break;
                case GRIND_ENTRY_RIDE_INTO_COPING:
                    exitStartTime = kCopingExitStartTime;
                    break;
                default:
                    exitStartTime = kCurbExitStartTime;
                    break;
                }
                startingTimer = true;
                mExitStartTime = exitStartTime;
            }

            if (processedPhysIn->mGrindSubstate != GRIND_SUBSTATE_INVOLUNTARY_EXIT)
            {
                mTimeInDroppableGrind = timeInDroppableGrind + processedPhysIn->mTimeDelta;
            }
        }
    }

    if (mTimeInDroppableGrind > 0.0f)
    {
        const float leanTime = mTimeInDroppableGrind - mExitStartTime;
        if (leanTime > 0.0f)
        {
            mExitTiltAngleDeg = TheGlobalAttributeCollection::Get().physics_grinds_default->ExitLeanAngleVsTime().Evaluate(leanTime);
        }
        else
        {
            mExitTiltAngleDeg = 0.0f;
        }

        // The high side the skater leans away from, kept on the side it was on: on a thin rail the side square
        // to the rail, otherwise the geometry's own high side (taken as it is when the lean starts).
        if (grindInvestigation_outArg->mIsGrindPossible)
        {
            if (grindInvestigation_outArg->mGrindGeometry.mGrindGeometryType == GRIND_GEOMETRY_TYPE_THIN_RAIL)
            {
                XCORE_ASSERT(!startingTimer);
                const rw::math::vpu::Vector3 skew = rw::math::vpu::Cross(grindInvestigation_outArg->mGrindGeometry.mUpmostNormal, grindInvestigation_outArg->mPrimitiveTangent);
                mHighSideDir = rw::math::vpu::Dot(mHighSideDir, skew) > 0.0f ? skew : -skew;
            }
            else if (startingTimer)
            {
                mHighSideDir = grindInvestigation_outArg->mGrindGeometry.mHighSideDir;
            }
            else
            {
                mHighSideDir = rw::math::vpu::Dot(mHighSideDir, grindInvestigation_outArg->mGrindGeometry.mHighSideDir) > 0.0f
                                   ? grindInvestigation_outArg->mGrindGeometry.mHighSideDir
                                   : -grindInvestigation_outArg->mGrindGeometry.mHighSideDir;
            }
        }

        // Lean the grind normal and the target up vector down towards the high side, about the grind direction.
        if (grindInvestigation_outArg->mIsGrindPossible && mExitTiltAngleDeg > 0.0f)
        {
            const float leanAngle = mExitTiltAngleDeg * rw::math::fpu::DEGREES_TO_RADIANS;
            const rw::math::vpu::Vector3 axis = rw::math::vpu::Cross(grindInvestigation_outArg->mGrindDir, mHighSideDir).GetY() > 0.0f
                                                    ? grindInvestigation_outArg->mGrindDir
                                                    : -grindInvestigation_outArg->mGrindDir;
            const rw::math::vpu::Quaternion rotator = rw::math::vpu::QuaternionFromAxisRotationAngle(axis, rw::math::vpu::VecFloat(leanAngle));
            grindInvestigation_outArg->mGrindNormal = rw::math::vpu::TransformVector(grindInvestigation_outArg->mGrindNormal, rotator);
            grindInvestigation_outArg->mTargetUpVector = rw::math::vpu::TransformVector(grindInvestigation_outArg->mTargetUpVector, rotator);
        }
    }

    grindInvestigation_outArg->mExitTiltAngleDeg = mExitTiltAngleDeg;
}

static cVarFloatRef kForceExitTestOut("Physics_Grinds_Balance", "kForceExitTestOut", "Force Exit Test Out", 0.1f, 0.0, 1.0, NULL);
static cVarFloatRef kForceExitTestDown("Physics_Grinds_Balance", "kForceExitTestDown", "Force Exit Test Down", 5.0, 0.0, 10.0, NULL);
static cVarFloatRef kForceExitRideOutTiltDeg("Physics_Grinds_Balance", "kForceExitRideOutTiltDeg", "Force Exit Ride Out Tilt Deg", 15.0, 0.0, 90.0, NULL);
static cVarFloatRef kForceExitRollOutTiltDeg("Physics_Grinds_Balance", "kForceExitRollOutTiltDeg", "Force Exit Roll Out Tilt Deg", 28.0, 0.0, 90.0, NULL);
static cVarFloatRef kForceExitNormalThresh("Physics_Grinds_Balance", "kForceExitNormalThresh", "Force Exit Normal Thresh", -0.1f, -1.0, 0.0, NULL);
static cVarFloatRef kExitControlThresh("Physics_Grinds_Balance", "kExitControlThresh", "Exit Control Thresh", 0.85f, 0.0, 1.0, NULL);

static cVarIntRef kControlExitFrames("Physics_Grinds_Balance", "kControlExitFrames", "Exit Control Frames", 20, 0, 120, NULL);

/**
  \brief Asks for an automatic exit when the exit lean goes too far: past kForceExitRollOutTiltDeg always; past
         kForceExitRideOutTiltDeg when a line cast down just off the high side finds nothing below, or ground that
         faces away from the high side.
  \param grindInvestigation_outArg  The grind investigation; receives mBalanceRequestsAutoExit.
  \param physicsIsland              The physics island the line is cast into.
*/
// 0x82DD2C30
void GrindBalance::UpdateForceExit(GrindInvestigation *grindInvestigation_outArg, Island &physicsIsland)
{
    bool requestsAutoExit;
    if (mExitTiltAngleDeg > kForceExitRollOutTiltDeg)
    {
        requestsAutoExit = true;
    }
    else if (mExitTiltAngleDeg > kForceExitRideOutTiltDeg)
    {
        const rw::math::vpu::Vector3 testStart = grindInvestigation_outArg->mPrimitiveLocation - mHighSideDir * kForceExitTestOut;
        const rw::math::vpu::Vector3 testEnd = testStart + rw::math::vpu::Vector3(0.0f, -kForceExitTestDown, 0.0f);
        PhysicsUtility::CollTestResult collResult;
        if (PhysicsUtility::LineWorldCollisionTest(testStart, testEnd, physicsIsland, &collResult))
        {
            const float slopeAway = rw::math::vpu::Dot(mHighSideDir, collResult.mNormal);
            requestsAutoExit = slopeAway > kForceExitNormalThresh;
        }
        else
        {
            requestsAutoExit = true;
        }
    }
    else
    {
        requestsAutoExit = false;
    }
    grindInvestigation_outArg->mBalanceRequestsAutoExit = requestsAutoExit;
}

} // namespace Physics
} // namespace Sk8
