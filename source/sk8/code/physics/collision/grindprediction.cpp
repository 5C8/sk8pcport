// (c) Electronic Arts. All Rights Reserved.

/// \file
/// GrindPrediction: the up vector and the possible grind orientations for landing on a grind.

#include "grindprediction.h"
#include "grindgeometry.h"
#include "physics/systems/grindairadjust.h"
#include "physics/physdata.h"
#include "physics/states/grind_backslash.h"
#include "physics/states/grind_tipslide.h"
#include "rw/math/fpu/constants.h"
#include <math.h>
namespace Sk8 {
namespace Physics {
/// The upmost normal of a grind geometry, tilted into its landing angle range (see the body).
// 0x82D4DAC8
rw::math::vpu::Vector3 GrindPrediction::CalcTiltedUpmostNormal(const GrindGeometry &grindGeometry)
{
    // The limit angles are rotations of the downward normal about the primitive direction, so PI
    // is the upmost normal itself: kept when it lies inside the range, otherwise the limit closer
    // to it is used. An empty range (lo >= hi) gives the middle of the two limits.
    const float loAngle = grindGeometry.mLoNormalLimitAngle;
    const float hiAngle = grindGeometry.mHiNormalLimitAngle;
    rw::math::vpu::Vector3 tiltedNormal;
    if (loAngle < hiAngle)
    {
        if (loAngle < rw::math::fpu::PI && hiAngle > rw::math::fpu::PI)
        {
            tiltedNormal = grindGeometry.mUpmostNormal;
        }
        else
        {
            const float angle = fabsf(rw::math::fpu::PI - loAngle) < fabsf(rw::math::fpu::PI - hiAngle) ? loAngle : hiAngle;
            tiltedNormal = PhysicsUtility::RotateVector(grindGeometry.mPrimitiveDir, angle, -grindGeometry.mUpmostNormal);
        }
    }
    else
    {
        tiltedNormal = PhysicsUtility::RotateVector(grindGeometry.mPrimitiveDir, (hiAngle + loAngle) * 0.5f, -grindGeometry.mUpmostNormal);
    }
    return tiltedNormal;
}

/**
  \brief The best up vector for landing on a grind primitive at grindPos, and the directions of the
         possible grind orientations there.
  \param primitive                 The grind primitive landed on.
  \param takeoffPos                Where the skater took off (picks the side of a thin rail).
  \param grindPos                  Where on the primitive the landing is.
  \param landingVelocity           Not used.
  \param takeoffUpVector           Not used.
  \param physicsIsland             The physics island the geometry is tested against.
  \param grindOrientations_outArg  Receives the geometry type, high side and the boardslide,
                                   tipslide and backslash directions (garbage when the geometry
                                   is uncertain). Must not be null.
  \return  The tilted upmost normal of the grind geometry (the y axis when it is uncertain).
*/
// 0x82D4DC08
rw::math::vpu::Vector3 GrindPrediction::FindBestGrindUpVectorOnLanding(const GrindPrimitive &primitive, const rw::math::vpu::Vector3 &takeoffPos, const rw::math::vpu::Vector3 &grindPos, const rw::math::vpu::Vector3 &landingVelocity, const rw::math::vpu::Vector3 &takeoffUpVector, Island &physicsIsland, PossibleGrindOrientations *grindOrientations_outArg)
{
    // skew is the horizontal direction across the primitive. Boardslides run along it (along the
    // tilted normal across the primitive on a ledge); tipslides and backslashes are the skew
    // direction rotated about the axis perpendicular to it and the normal, by the tipslide and
    // backslash tilts, on the takeoff side of a thin rail or towards the high side elsewhere.
    using namespace rw::math::vpu;
#line 78
    XCORE_ASSERT(grindOrientations_outArg);
    const GrindGeometry grindGeometry = GrindGeometryAnalyzer::CalcGrindGeometry(primitive, grindPos, physicsIsland);
    Vector3 upVector;
    if (grindGeometry.mUncertain)
    {
        // No geometry to work from: fixed axes, marked as garbage.
        const Vector3 xAxis = GetVector3_XAxis();
        grindOrientations_outArg->mIsGarbage = true;
        grindOrientations_outArg->mBoardslideDir = xAxis;
        grindOrientations_outArg->mGrindGeometryType = GRIND_GEOMETRY_TYPE_THIN_RAIL;
        grindOrientations_outArg->mHighSideDir = xAxis;
        grindOrientations_outArg->mTipslideDir = xAxis;
        upVector = GetVector3_YAxis();
        grindOrientations_outArg->mBackslashDir = -xAxis;
    }
    else
    {
        upVector = CalcTiltedUpmostNormal(grindGeometry);
        grindOrientations_outArg->mIsGarbage = false;
        grindOrientations_outArg->mGrindGeometryType = grindGeometry.mGrindGeometryType;
        grindOrientations_outArg->mHighSideDir = grindGeometry.mHighSideDir;
        const float tipslideTilt = PhysState_Grind_Tipslide::GetTipslideTiltRad();
        const float backslashTilt = PhysState_Grind_Backslash::GetBackslashTiltRad();
        const Vector3 skew = Cross(grindGeometry.mUpmostNormal, grindGeometry.mPrimitiveDir);
        if (grindGeometry.mGrindGeometryType == GRIND_GEOMETRY_TYPE_THIN_RAIL)
        {
            grindOrientations_outArg->mBoardslideDir = skew;
            const Vector3 takeoffSideSkew = Dot(skew, takeoffPos - grindPos) > 0.0f ? skew : -skew;
            const Vector3 axis = Cross(takeoffSideSkew, grindGeometry.mUpmostNormal);
            grindOrientations_outArg->mTipslideDir = PhysicsUtility::RotateVector(axis, tipslideTilt, takeoffSideSkew);
            grindOrientations_outArg->mBackslashDir = PhysicsUtility::RotateVector(axis, rw::math::fpu::PI - backslashTilt, takeoffSideSkew);
        }
        else
        {
            const Vector3 skewAxis = Cross(skew, grindGeometry.mUpmostNormal);
            grindOrientations_outArg->mBoardslideDir = grindGeometry.mGrindGeometryType == GRIND_GEOMETRY_TYPE_FAT_RAIL ? skew : Cross(upVector, grindGeometry.mPrimitiveDir);
            const float highSideSign = Dot(skew, grindGeometry.mHighSideDir) > 0.0f ? 1.0f : -1.0f;
            grindOrientations_outArg->mBackslashDir = PhysicsUtility::RotateVector(skewAxis * highSideSign, backslashTilt, skew * highSideSign);
            grindOrientations_outArg->mTipslideDir = PhysicsUtility::RotateVector(skewAxis * -highSideSign, tipslideTilt, skew * -highSideSign);
        }
    }
    return upVector;
}

} // namespace Physics
} // namespace Sk8
