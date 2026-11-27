// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::HeadTracking: turns the skater's head towards a look-at target. The rotation that points the head's
/// y axis at the target becomes clamped Euler angles, filtered and acceleration-limited, and is applied to the head
/// transform.
#include "headtracking.h"

#include "debug/debugoverlay.h"
#include "physics/physicsutility.h"
#include "rw/math/vpu/detail/matrix44affine_operation_inline.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/math/math.h"
#include "scaffold/util/singletonholder.h"
#include "util/synclog.h"

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;

#define PHYSICS_COLLECTION_DEFAULT 0xD7EDBD362D7D2152ull

namespace Sk8 {
namespace Physics {

#line 13
static cVarBoolRef kDrawHeadAdjustInfo("Physics_Skeleton_HeadAdjust", "kDrawHeadAdjustInfo", "Draw Head Adjust Info", false, NULL);
static cVarBoolRef kDrawHeadAdjustLines("Physics_Skeleton_HeadAdjust", "kDrawHeadAdjustLines", "Draw Head Adjust Lines", false, NULL);
static cVarBoolRef kDebugForceLookAt("Physics_Skeleton_HeadAdjust", "kDebugForceLookAt", "Debug Force Look At", false, NULL);

/**
  \brief Constructor: no target, no rotation.
*/
// 0x82DD5B20
#line 17
HeadTracking::HeadTracking()
: mAttribs(PHYSICS_COLLECTION_DEFAULT, 0),
  mEulerHeadRotFilter(mAttribs.HeadTrackFilter(), rw::math::vpu::GetVector3_Zero()),
  mTargetPos(rw::math::vpu::GetVector3_Zero()),
  mEulerRot(rw::math::vpu::GetVector3_Zero()),
  mEulerRotVel(rw::math::vpu::GetVector3_Zero()),
  mValidTarget(false)
{
}

/**
  \brief Drops the target and the head rotation.
*/
// 0x82DD0908
#line 31
void HeadTracking::Reset()
{
    mValidTarget = false;
    mEulerRot = rw::math::vpu::GetVector3_Zero();
    mEulerRotVel = rw::math::vpu::GetVector3_Zero();
    mTargetPos = rw::math::vpu::GetVector3_Zero();
}

/**
  \brief Sets the position to look at this frame (Update drops it again).
  \param target  The target in world space.
*/
// 0x82DD0940
#line 43
void HeadTracking::SetTarget(rw::math::vpu::Vector3 target)
{
    mTargetPos = target;
    mValidTarget = true;
}

/**
  \brief One frame: with a target, the rotation that points the head's y axis at it (its z kept square to the head's
         x) as clamped Euler angles, else none; the head's Euler rotation follows the filtered angles with capped
         acceleration and is applied to the head transform (its translation kept). The target is dropped after.
  \param worldToAnim    World to animation space.
  \param headTransform  The head transform in animation space, rotated in place.
*/
// 0x82DE5050
#line 52
void HeadTracking::Update(const rw::math::vpu::Matrix44Affine &worldToAnim, rw::math::vpu::Matrix44Affine &headTransform)
{
    const rw::math::vpu::Matrix44Affine headTransformIn = headTransform;
    const rw::math::vpu::Vector3 headPos = headTransformIn.wAxis;
    rw::math::vpu::Vector3 targetEulerRot(0.0f, 0.0f, 0.0f);
    mEulerHeadRotFilter.SetControlData(mAttribs.HeadTrackFilter());

    if (kDebugForceLookAt)
    {
        SetTarget(mAttribs.DebugForceLookatPos());
    }

    rw::math::vpu::Matrix44Affine adjust = rw::math::vpu::GetMatrix44Affine_Identity();
    if (mValidTarget)
    {
        // The head axes that look at the target: y at it, z square to the head's x.
        const rw::math::vpu::Vector3 lookY = Math::NormalizeSafe(rw::math::vpu::TransformPoint(mTargetPos, worldToAnim) - headTransform.wAxis);
        const rw::math::vpu::Vector3 lookZ = Math::NormalizeSafe(rw::math::vpu::Cross(headTransform.xAxis, lookY));
        const rw::math::vpu::Vector3 lookX = Math::NormalizeSafe(rw::math::vpu::Cross(lookY, lookZ));

        if (static_cast<float>(rw::math::vpu::MagnitudeSquared(lookX) * rw::math::vpu::MagnitudeSquared(lookY) * rw::math::vpu::MagnitudeSquared(lookZ)) > 0.001f)
        {
            const rw::math::vpu::Matrix44Affine lookTransform(lookX, lookY, lookZ, headPos);
            rw::math::vpu::VecFloat determinant;
            adjust = rw::math::vpu::Mult(rw::math::vpu::Inverse(headTransformIn, determinant), lookTransform);

            rw::math::vpu::Vector3 axis;
            rw::math::vpu::VecFloat angle;
            rw::math::vpu::AxisAngleFromQuaternion(rw::math::vpu::QuaternionFromMatrix44Affine(adjust, rw::math::vpu::VecFloat(rw::math::fpu::ZERO_FLOAT)), axis, angle);
            targetEulerRot = axis * angle;
            targetEulerRot = rw::math::vpu::Min(mAttribs.EulerMax(), targetEulerRot);
            targetEulerRot = rw::math::vpu::Max(mAttribs.EulerMin(), targetEulerRot);
        }
    }

    // Follow the filtered angles, the change in rotation speed capped at MaxEulerAcceleration.
    const rw::math::vpu::Vector3 filteredEulerRot = mEulerHeadRotFilter.Update(targetEulerRot);
    const float maxAcceleration = mAttribs.MaxEulerAcceleration();
    const rw::math::vpu::Vector3 acceleration = filteredEulerRot - mEulerRot - mEulerRotVel;
    const float accelerationLength = rw::math::vpu::Magnitude(acceleration);
    const rw::math::vpu::Vector3 eulerRot = mEulerRot;
    const rw::math::vpu::Vector3 newEulerRot = Math::NormalizeSafe(acceleration) * rw::math::fpu::Min(accelerationLength, maxAcceleration) + (eulerRot + mEulerRotVel);
    mEulerRotVel = newEulerRot - eulerRot;
    mEulerRot = newEulerRot;

    adjust = rw::math::vpu::GetMatrix44Affine_Identity();
    if (rw::math::vpu::MagnitudeSquared(newEulerRot) > 0.000015258789f)
    {
        const float angle = rw::math::vpu::Magnitude(mEulerRot);
        adjust = rw::math::vpu::Matrix44AffineFromAxisRotationAngle(mEulerRot / angle, rw::math::vpu::VecFloat(angle));
    }

    headTransform = rw::math::vpu::Mult(headTransformIn, adjust);
    headTransform.wAxis = headPos;

    if (kDrawHeadAdjustInfo)
    {
        rw::math::vpu::VecFloat determinant;
        const rw::math::vpu::Matrix44Affine animToWorld = rw::math::vpu::Inverse(worldToAnim, determinant);
        const rw::math::vpu::Matrix44Affine headWorld = rw::math::vpu::Mult(headTransform, animToWorld);
        const rw::math::vpu::Matrix44Affine headWorldIn = rw::math::vpu::Mult(headTransformIn, animToWorld);
        Debug::DebugOverlay &overlay = TheDebugOverlay::Get();

        if (mValidTarget)
        {
            overlay.DrawSphere(mTargetPos, 0.1f, xcore::tRGBA::kWhite, xcore::tRGBA::kRed, 1);
            if (kDrawHeadAdjustLines)
            {
                overlay.DrawLine3D(headWorld.wAxis, mTargetPos, 1, xcore::tRGBA::kBlue, 1);
            }
        }

        if (kDrawHeadAdjustLines)
        {
            overlay.DrawLine3D(headWorld.wAxis, headWorld.wAxis + headWorld.yAxis, 1, xcore::tRGBA::kRed, 1);
            overlay.DrawLine3D(headWorldIn.wAxis, headWorldIn.wAxis + headWorldIn.yAxis, 1, xcore::tRGBA::kYellow, 1);
        }

        PhysicsUtility::DebugDrawVector("targetEulerRot", targetEulerRot, 300, 300, 1);
        PhysicsUtility::DebugDrawVector("mEulerRot", mEulerRot, 300, 340, 1);
    }

    mValidTarget = false;
}

#define HEADTRACKING_SYNC_VALUE(value) \
    DoCRC(log, value); \
    log.AddToken(MakeValueToken(log, #value, value))

/**
  \brief Adds the head tracking state to the sync log (a "HeadTracking" table).
  \param log  The sync log.
*/
// 0x82DE5A80
#line 183
void HeadTracking::GetSyncLog(Sk8::SyncLog &log) const
{
    log.AddToken(MakeTableToken(log, "HeadTracking", TableSyncToken::PUSH));

    HEADTRACKING_SYNC_VALUE(mTargetPos);
    HEADTRACKING_SYNC_VALUE(mEulerRot);
    HEADTRACKING_SYNC_VALUE(mEulerRotVel);
    HEADTRACKING_SYNC_VALUE(mValidTarget);

    log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));
}

#undef HEADTRACKING_SYNC_VALUE

} // namespace Physics
} // namespace Sk8
