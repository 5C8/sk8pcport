// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The logical camera positioner: places the game camera on its arm around the anchor, line testing the arm against
/// the world and pulling the camera in, moving it to the avoidance position or turning it around the anchor when the
/// arm collides.

#include "LogicalCameraPositioner.h"

#include "gamecameraparameters.h"
#include "camera/cameramanager.h"
#include "debug/debugoverlay.h"
#include "entity/actor.h"
#include "physics/physicsisland.h"
#include "physics/physicsworld.h"
#include "physics/phystypes.h"
#include "render/graphicsman.h"   // ViewCamera::ProjectionAspect (PC)
#include "rw/collision/volumelinequery.h"
#include "rw/math/vpu/detail/matrix33_operation_inline.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/math/euler.h"
#include "scaffold/util/singletonholder.h"
#include "sim/sim.h"

#include <xboxmath.h>

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;

SK8_MOD_highcam(namespace Mods { namespace HighCam { bool ArmBeforePositioning(const Sk8::Camera::LogicalCameraPositioner *positioner, float dT, float value, float requested, float &armLength); } })  // MOD(highcam) HC14 / HC13
namespace Sk8 {
namespace Camera {

int kMaxFinalRetries = 36;
float kAddedOffset = 0.05f;
float kTrackerNearPlaneSpeedClamp = 3.0f;
float kTrackerNearPlaneAccelerationClamp = 30.0f;
float kTrackerNearPlaneSmoothing = 0.9f;

// Defined (static) in CameraManager.cpp, which the camera_lib unity build includes before this file: debug drawing
// is skipped while the camera updates in jobs.
extern cVarBoolRef kbEnableMultithreadedCamera;

} // namespace Camera
} // namespace Sk8

static cVarBoolRef kbShowCollision("Camera_Debug", "kbShowCollision", "Show collision", false, NULL);
static cVarBoolRef kbDistanceTrackerDebug("Camera_Debug", "kbDistanceTrackerDebug", "Show distance tracker debug", false, NULL);
static cVarBoolRef kbShowClipDistance("Camera_Debug", "kbShowClipDistance", "Show near clip distance", false, NULL);

namespace Sk8 {
namespace Camera {

/**
  \brief A positioner at the anchor's origin with an identity anchor: arm length 1, near plane 0.2, collision checks on.
  \param parameters     The game camera parameters (near clipping distances, distance smoothing).
  \param buffer         The octree line query buffer for the arm line tests.
  \param lineQuery      The line query for the arm line tests.
  \param usesAvoidance  Move to the avoidance heading and elevation when the camera gets too close to the subject.
*/
// 0x82978D38
LogicalCameraPositioner::LogicalCameraPositioner(const GameCameraParameters *parameters, Sk8::Physics::OctreeLineQueryBuffer &buffer, rw::collision::VolumeLineQuery *lineQuery, bool usesAvoidance)
: mDistanceTracker(kUpdateTime, 0.0f, 0.0f)
, mTrackerNearPlane(kUpdateTime, 0.0f, 0.0f)
, mOctreeLineQueryBuffer(buffer)
, mLineQuery(lineQuery)
, mParameters(parameters)
{
    mAvoidanceHeading = Math::Angle(0.0f);
    mAvoidanceElevation = Math::Angle(0.0f);
    mHeading = Math::Angle(0.0f);
    mElevation = Math::Angle(0.0f);
    mCollisionCheck = true;
    mUsesAvoidance = usesAvoidance;
    mRequestedDistance = 1.0f;
    mCollisionSphereRadius = 0.185f;
    mColliding = false;
    mMinimumDistance = 0.5f;
    mRequestAvoidance = false;
    mTimeSinceLastCollision = rw::math::fpu::MAX_FLOAT;
    mUsingAvoidancePosition = false;
    mCameraPositionInvalid = false;
    mAnchorColliding = false;
    mRetryWhilstPositioning = false;
    mHeadingElevationContinuous = false;
    mCameraPosition = rw::math::vpu::GetVector3_Zero();
    mLastCameraPosition = rw::math::vpu::GetVector3_Zero();
    mLastGoodCameraPosition = rw::math::vpu::GetVector3_Zero();
    mAnchorMtx = rw::math::vpu::GetMatrix44Affine_Identity();
    mShakeOffset = rw::math::vpu::GetVector3_Zero();
    mDoHeavyweightHardCutCheck = false;
    mIsHardCut = false;

    mDistanceTracker.SetInitialSubjectValues(1.0f);
    mDistanceTracker.SetInitialTrackerValues(1.0f, 0.0f, 0.0f);
    mTrackerNearPlane.SetInitialSubjectValues(0.2f);
    mTrackerNearPlane.SetInitialTrackerValues(0.2f, 0.0f, 0.0f);
}

// 0x82969540
LogicalCameraPositioner::~LogicalCameraPositioner()
{
}

/**
  \brief Moves the arm length towards the requested distance: it is pulled in at once, and let out smoothly.
  \param dT  The frame time.
*/
// 0x8299A9B0
void LogicalCameraPositioner::UpdateDistanceTracker(const float dT)
{
    SK8_MOD_highcam({ float hcLength; if (::Mods::HighCam::DistanceTracker(this, dT, mDistanceTracker.GetValue(), mRequestedDistance, hcLength)) { mDistanceTracker.SetInitialSubjectValues(mRequestedDistance); mDistanceTracker.SetInitialTrackerValues(hcLength, 0.0f, 0.0f); return; } })  // MOD(highcam) HC13: Skate 3's arm length tracker
    if (mDistanceTracker.GetValue() > mRequestedDistance)
    {
        UpdateDistanceTrackerInstant();
    }
    else
    {
        mDistanceTracker.SetSpeedClamp(7.0f);
        mDistanceTracker.SetAccelerationClampConstant(14.0f);
        mDistanceTracker.SetSmoothingConstant(mParameters->mPositionerDistanceSmoothing);
        mDistanceTracker.Update(dT, mRequestedDistance);
    }

    if (kbDistanceTrackerDebug)
    {
        ShowTrackerDebug();
    }
}

/**
  \brief Sets the arm length to the requested distance at once.
*/
// 0x82978F88
void LogicalCameraPositioner::UpdateDistanceTrackerInstant()
{
    mDistanceTracker.SetInitialSubjectValues(mRequestedDistance);
    mDistanceTracker.SetInitialTrackerValues(mRequestedDistance, 0.0f, 0.0f);
}

/**
  \brief Places the camera for this frame, then updates the arm length: snapped to the requested distance while
         colliding, tracked otherwise.
  \param actor  The subject (the camera must not intersect it).
  \param dT     The frame time.
*/
// 0x829A49E0
void LogicalCameraPositioner::Update(const Sk8::Actor *actor, const float dT)
{
    if (kbShowCollision)
    {
        Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
        if (!kbEnableMultithreadedCamera)
            overlay.DrawText2D(400, 80, xcore::tRGBA::kOrange, false, "h = %0.2f", mHeading.Degrees());
        if (!kbEnableMultithreadedCamera)
            overlay.DrawText2D(400, 100, xcore::tRGBA::kOrange, false, "e = %0.2f", mElevation.Degrees());
        if (!kbEnableMultithreadedCamera)
            overlay.DrawText2D(400, 120, xcore::tRGBA::kOrange, false, "d = %0.2f", mRequestedDistance);
    }

    SetClippingPlaneToMinimum();
    SK8_MOD_highcam({ float hcArm; if (::Mods::HighCam::ArmBeforePositioning(this, dT, mDistanceTracker.GetValue(), mRequestedDistance, hcArm)) { mDistanceTracker.SetInitialSubjectValues(mRequestedDistance); mDistanceTracker.SetInitialTrackerValues(hcArm, 0.0f, 0.0f); } })  // MOD(highcam) HC14 / HC13: the arm re-derived at an anchor change, else Skate 3's arm tracker, before this update's position
    PositionCamera(actor);

    if (mColliding)
    {
        UpdateDistanceTrackerInstant();
        mTimeSinceLastCollision = 0.0f;
    }
    else
    {
        UpdateDistanceTracker(dT);
        mTimeSinceLastCollision += dT;
    }
}

/**
  \brief Places the camera: retries while the anchor is inside collision (up to 10 times), moves to the avoidance
         heading and elevation when it gets too close to the subject, takes the collision distance as the arm length
         when the arm collides and, when retrying is on, turns the camera around the anchor (kMaxFinalRetries steps)
         until it fits. A camera that cannot be placed stays at the last good position. Then updates the hard cut
         flag.
  \param actor  The subject (the camera must not intersect it).
*/
// 0x829A1B40
void LogicalCameraPositioner::PositionCamera(const Sk8::Actor *actor)
{
    const float retryHeadingStep = rw::math::fpu::TWO_PI / kMaxFinalRetries;
    bool turnedAround = false;
    const bool wasColliding = mColliding;
    mColliding = false;
    mUsingAvoidancePosition = false;
    mCameraPositionInvalid = false;
    mAnchorColliding = false;
    mHeadingElevationContinuous = true;
    mRequestAvoidance = false;

    ePositionResult result = AttemptPositionCamera(actor);

    // The anchor was inside collision and has been pushed out: try again from there.
    int anchorRetries = 0;
    while (result == ePositionResult_InvalidAnchor && anchorRetries < 10)
    {
        ++anchorRetries;
        result = AttemptPositionCamera(actor);
        mAnchorColliding = true;
        mColliding = true;
    }

    if (result == ePositionResult_TooClose && mUsesAvoidance SK8_MOD_highcam(&& !::Mods::HighCam::OwnsPositioner(this)))  // MOD(highcam) HC12: Skate 3 has no avoidance move here
    {
        mElevation = mAvoidanceElevation;
        mHeading = mAvoidanceHeading;
        mColliding = true;
        mUsingAvoidancePosition = true;
        result = AttemptPositionCamera(actor);
        mHeadingElevationContinuous = false;
    }

    if (result == ePositionResult_ValidButColliding)
    {
        // The arm is cut short: keep its new length.
        mColliding = true;
        mRequestedDistance = rw::math::vpu::Magnitude(mCameraPosition - mAnchorMtx.GetW());
        UpdateDistanceTrackerInstant();
    }

    if (mRetryWhilstPositioning && result == ePositionResult_TooClose)
    {
        // Turn the camera around the anchor until it is clear of the subject.
        mUsingAvoidancePosition = false;
        turnedAround = true;
        mHeadingElevationContinuous = false;
        int retries = 0;
        while (retries < kMaxFinalRetries && result == ePositionResult_TooClose)
        {
            ++retries;
            mHeading += Math::Angle(retryHeadingStep);
            result = AttemptPositionCamera(actor);
        }
    }

    if (result == ePositionResult_TooClose || result == ePositionResult_InvalidAnchor)
    {
        mCameraPosition = mLastGoodCameraPosition;
        mCameraPositionInvalid = true;
    }
    else
    {
        mLastGoodCameraPosition = mCameraPosition;
    }

    if (mColliding && !turnedAround)
    {
        mRequestAvoidance = true;
    }

    UpdateHardCutFlag(wasColliding);
    mLastCameraPosition = mCameraPosition;
}

/**
  \brief One attempt to place the camera at the requested heading, elevation and arm length. With collision checks
         on, the arm is line tested from the anchor: a hit moves the camera to the hit point, a hit at the anchor
         itself pushes the anchor out of the collision (kAddedOffset past the hit surface).
  \param actor  The subject (the camera must not intersect it).
  \return       The outcome: valid, valid but colliding (arm cut short), too close (the camera intersects the
                subject) or invalid anchor (the anchor was moved).
*/
// 0x8299AA88
LogicalCameraPositioner::ePositionResult LogicalCameraPositioner::AttemptPositionCamera(const Sk8::Actor *actor)
{
    const rw::math::vpu::VecFloat zero(0.0f);
    const rw::math::vpu::VecFloat minusOne(-1.0f);
    const rw::math::vpu::VecFloat addedOffset(kAddedOffset);
    const float collisionSphereRadius = mCollisionSphereRadius;

    mCameraPosition = CalculateCameraPosition(mAnchorMtx, mShakeOffset, mElevation, mHeading, mDistanceTracker.GetValue());
    if (!mCollisionCheck)
    {
        return ePositionResult_Valid;
    }
    SK8_MOD_highcam({ int hcResult; if (::Mods::HighCam::ArmCollision(this, collisionSphereRadius, mMinimumDistance, mRetryWhilstPositioning, mOctreeLineQueryBuffer, mLineQuery, mCameraPosition, hcResult)) return static_cast<ePositionResult>(hcResult); })  // MOD(highcam) HC11: Skate 3's arm test (collision starts apart from the pivot)

    const rw::math::vpu::Vector3 start = mAnchorMtx.GetW();
    const rw::math::vpu::Vector3 end = mCameraPosition;
    rw::collision::VolumeLineSegIntersectResult *result = ArmCollisionTest(start, end, collisionSphereRadius);
    if (result == NULL || rw::math::vpu::IsAnyNaN(result->position))
    {
        return IntersectsSubject(actor, mCameraPosition) ? ePositionResult_TooClose : ePositionResult_Valid;
    }

    // Move the camera to the hit.
    const float hitParam = rw::math::fpu::Clamp(result->lineParam, 0.0f, 1.0f);
    mCameraPosition = start + (end - start) * hitParam;
    if (static_cast<float>(rw::math::vpu::Magnitude(mAnchorMtx.GetW() - mCameraPosition) * hitParam) == 0.0f)
    {
        // The arm collides at the anchor: push the anchor out of the hit surface by kAddedOffset more.
        rw::math::vpu::Vector3 anchorOffset = mAnchorMtx.GetW() - result->position;
        anchorOffset = anchorOffset + rw::math::vpu::Normalize(anchorOffset) * addedOffset;
        if (zero > rw::math::vpu::Dot(anchorOffset, result->normal))
        {
            anchorOffset *= minusOne;
        }
        mAnchorMtx.GetW() = result->position + anchorOffset;
        return ePositionResult_InvalidAnchor;
    }

    return IntersectsSubject(actor, mCameraPosition) ? ePositionResult_TooClose : ePositionResult_ValidButColliding;
}

/**
  \brief Line tests the camera arm (a swept sphere) against the simulation island.
  \param start   The start of the arm (the anchor).
  \param end     The end of the arm (the camera).
  \param radius  The sphere radius.
  \return        The first hit, or NULL (also for an arm of no length).
*/
// 0x8298E900
rw::collision::VolumeLineSegIntersectResult *LogicalCameraPositioner::ArmCollisionTest(const rw::math::vpu::Vector3 &start, const rw::math::vpu::Vector3 &end, float radius)
{
    if (rw::math::vpu::IsZero(start - end, rw::math::vpu::VecFloat(rw::math::fpu::SMALL_FLOAT)))
    {
        return NULL;
    }

    rw::collision::VolumeLineSegIntersectResult *result = TheSimulation::Get().GetPhysicsWorld().GetSimulationIsland().LineCollisionTestOctree(start, end, radius, true, mOctreeLineQueryBuffer, mLineQuery);

    if (kbShowCollision)
    {
        Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
        if (!kbEnableMultithreadedCamera)
            overlay.DrawCapsule(start, end, radius, xcore::tRGBA::kWhite, xcore::tRGBA::kTransparent, 1);
        if (result != NULL)
        {
            const rw::math::vpu::Vector3 newEnd = start + (end - start) * result->lineParam;
            const rw::math::vpu::VecFloat hitDistance = rw::math::vpu::Magnitude(newEnd - start);
            if (!kbEnableMultithreadedCamera)
                overlay.DrawSphere(newEnd, radius, xcore::tRGBA::kRed, xcore::tRGBA::kTransparent, 1);
            if (!kbEnableMultithreadedCamera)
                overlay.DrawText3D(newEnd, 100.0f, xcore::tRGBA::kOrange, "%0.2fm", static_cast<float>(hitDistance));
        }
    }

    return result;
}

/**
  \brief The camera position on an arm from the anchor: distance along the arm turned by the elevation (about x) and
         the heading (about y), plus the shake offset.
  \param anchorMtx    The anchor matrix (its origin is the start of the arm).
  \param shakeOffset  The shake offset.
  \param elevation    The arm's elevation.
  \param heading      The arm's heading.
  \param distance     The arm length.
  \return             The camera position.
*/
// 0x8298ECE0
rw::math::vpu::Vector3 LogicalCameraPositioner::CalculateCameraPosition(const rw::math::vpu::Matrix44Affine &anchorMtx, const rw::math::vpu::Vector3 &shakeOffset, float elevation, float heading, float distance)
{
    // Unused (the call is kept: it is not inline).
    const rw::math::vpu::Vector3 euler = Math::EulerXYZFromNormalizedVector(anchorMtx.GetZ(), 0.0f);

    const rw::math::vpu::Matrix33 elevationMtx = rw::math::vpu::Matrix33FromXRotationAngle(rw::math::vpu::VecFloat(-elevation));
    const rw::math::vpu::Matrix33 headingMtx = rw::math::vpu::Matrix33FromYRotationAngle(rw::math::vpu::VecFloat(-heading));
    rw::math::vpu::Vector3 position(0.0f, 0.0f, distance);
    position = rw::math::vpu::Transform(position, rw::math::vpu::Mult(elevationMtx, headingMtx));
    position += shakeOffset;
    position += anchorMtx.GetW();
    return position;
}

/**
  \brief Sets the arm length to the requested distance at once (after a camera cut).
*/
// 0x82978FB0
void LogicalCameraPositioner::Teleport()
{
    UpdateDistanceTrackerInstant();
}

/**
  \brief Moves the near clipping distance towards its minimum while colliding (its maximum otherwise) and sizes the
         collision sphere to hold the near plane.
*/
// 0x8299ADF8
void LogicalCameraPositioner::UpdateNearClippingDistance()
{
    const float nearClippingDistance = mColliding ? mParameters->mNearClippingDistanceMin : mParameters->mNearClippingDistanceMax;
    mTrackerNearPlane.SetSpeedClamp(kTrackerNearPlaneSpeedClamp);
    mTrackerNearPlane.SetAccelerationClampConstant(kTrackerNearPlaneAccelerationClamp);
    mTrackerNearPlane.SetSmoothingConstant(kTrackerNearPlaneSmoothing);
    mTrackerNearPlane.Update(kUpdateTime, nearClippingDistance);

    // A 16:9 screen with a vertical field of view of 66.67 degrees.
#if !defined(EA_PLATFORM_XENON)
    // PC: the near plane of the widened projection (Hor+ / Vert+) must stay clear of walls too.
    float xAspect, yScale;
    Sk8::Render::ViewCamera::ProjectionAspect(Sk8::Render::ViewCamera::ScreenAspect(), &xAspect, &yScale);
    mCollisionSphereRadius = CameraManager::CalculateCameraCollisionSphereRadius(xAspect * yScale, 66.67f * rw::math::fpu::DEGREES_TO_RADIANS / yScale, mTrackerNearPlane.GetValue());
#else
    mCollisionSphereRadius = CameraManager::CalculateCameraCollisionSphereRadius(16.0f / 9.0f, 66.67f * rw::math::fpu::DEGREES_TO_RADIANS, mTrackerNearPlane.GetValue());
#endif

    if (kbShowClipDistance)
    {
        Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
        if (!kbEnableMultithreadedCamera)
            overlay.DrawText2D(400, 300, xcore::tRGBA::kOrange, true, "mNearClippingDistance = %0.3f", mTrackerNearPlane.GetValue());
        if (!kbEnableMultithreadedCamera)
            overlay.DrawText2D(400, 320, xcore::tRGBA::kOrange, true, "mCollisionSphereRadius = %0.3f", mCollisionSphereRadius);
    }
}

/**
  \brief Sets the near clipping distance to its minimum at once.
*/
// 0x82978FD8
void LogicalCameraPositioner::SetClippingPlaneToMinimum()
{
    mTrackerNearPlane.SetInitialTrackerValues(mParameters->mNearClippingDistanceMin, 0.0f, 0.0f);
}

/**
  \brief Whether the collision sphere at a position intersects the subject's skeleton or skateboard.
  \param actor  The subject.
  \param pos    The position.
  \return       The sphere intersects the subject.
*/
// 0x8298EEE0
bool LogicalCameraPositioner::IntersectsSubject(const Sk8::Actor *actor, const rw::math::vpu::Vector3 &pos)
{
    Sk8::Physics::Island &island = TheSimulation::Get().GetPhysicsWorld().GetSimulationIsland();
    const float collisionSphereRadius = mCollisionSphereRadius;
    return island.SphereSkeletonCollisionTest(actor, pos, collisionSphereRadius) || island.SphereSkateboardCollisionTest(actor, pos, collisionSphereRadius);
}

/**
  \brief Flags a hard cut: with the heavyweight check, from the camera's move; otherwise when the camera has just
         started colliding.
  \param wasColliding  The camera collided last frame.
*/
// 0x8299AFC8
void LogicalCameraPositioner::UpdateHardCutFlag(const bool wasColliding)
{
    if (mDoHeavyweightHardCutCheck)
    {
        UpdateHardCutFlagHeavyweight();
    }
    else
    {
        UpdateHardCutFlagLightweight(wasColliding);
    }
}

/**
  \brief Flags a hard cut when the camera has just started colliding.
  \param wasColliding  The camera collided last frame.
*/
// 0x82969558
void LogicalCameraPositioner::UpdateHardCutFlagLightweight(const bool wasColliding)
{
    mIsHardCut = mColliding && !wasColliding;
}

/**
  \brief Flags a hard cut when the camera moved more than 10 m this frame or its move goes through collision.
*/
// 0x8298F020
void LogicalCameraPositioner::UpdateHardCutFlagHeavyweight()
{
    if (rw::math::vpu::IsZero(mLastCameraPosition - mCameraPosition, rw::math::vpu::VecFloat(rw::math::fpu::SMALL_FLOAT)))
    {
        mIsHardCut = false;
    }
    else if (rw::math::vpu::MagnitudeSquared(mCameraPosition - mLastCameraPosition) > 100.0f)
    {
        mIsHardCut = true;
    }
    else
    {
        const rw::collision::VolumeLineSegIntersectResult *result = TheSimulation::Get().GetPhysicsWorld().GetSimulationIsland().LineCollisionTestOctree(mLastCameraPosition, mCameraPosition, mCollisionSphereRadius - 0.01f, true, mOctreeLineQueryBuffer, mLineQuery);

        if (kbShowCollision)
        {
            Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get(eSingletonThreadOwnerShipTransfer_DoNotTransferOwnership);
            const xcore::tRGBA &rgba = (result != NULL) ? xcore::tRGBA::kRed : xcore::tRGBA::kWhite;
            if (!kbEnableMultithreadedCamera)
                overlay.DrawCapsule(mLastCameraPosition, mCameraPosition, mCollisionSphereRadius, rgba, xcore::tRGBA::kTransparent, 1);
        }

        if (result != NULL)
        {
            mIsHardCut = true;
        }
        else
        {
            mIsHardCut = false;
        }
    }
}

/**
  \brief Draws the distance tracker's state: value and target, difference with the umbra and penumbra, acceleration
         and velocity (purple when clamped), smoothing.
*/
// 0x8298F288
void LogicalCameraPositioner::ShowTrackerDebug()
{
    const float acceleration = mDistanceTracker.GetAcceleration();
    const float value = mDistanceTracker.GetValue();
    const float target = mDistanceTracker.GetTarget();
    const float accelerationClamp = mDistanceTracker.GetAccelerationClamp();
    const float speedClamp = mDistanceTracker.GetSpeedClamp();
    const float velocity = mDistanceTracker.GetVelocity();
    const float difference = value - target;
    const float umbra = mDistanceTracker.GetUmbra();
    const float penumbra = mDistanceTracker.GetPenumbra();
    const xcore::tRGBA rgba1 = xcore::tRGBA::kOrange;
    const xcore::tRGBA rgba2 = xcore::tRGBA::kPurple;
    const bool accelerationClamped = rw::math::fpu::Abs(acceleration) >= accelerationClamp;
    const bool velocityClamped = rw::math::fpu::Abs(velocity) >= speedClamp;
    const xcore::tRGBA accelerationRgba = accelerationClamped ? rgba2 : rgba1;
    const xcore::tRGBA velocityRgba = velocityClamped ? rgba2 : rgba1;
    const float smoothing = mDistanceTracker.GetSmoothing();
    const float smoothingMin = mDistanceTracker.GetSmoothingMin();
    const float smoothingMax = mDistanceTracker.GetSmoothingMax();

    Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
    int y = 300;
    if (!kbEnableMultithreadedCamera)
        overlay.DrawText2D(400, y += 20, xcore::tRGBA::kOrange, false, "pos = %0.2f (%0.2f)", value, target);
    if (!kbEnableMultithreadedCamera)
        overlay.DrawText2D(400, y += 20, xcore::tRGBA::kOrange, false, "dif = %0.2f (%0.2f) (%0.2f)", difference, umbra, penumbra);
    if (!kbEnableMultithreadedCamera)
        overlay.DrawText2D(400, y += 20, accelerationRgba, false, "acc = %0.2f (%0.2f)", acceleration, accelerationClamp);
    if (!kbEnableMultithreadedCamera)
        overlay.DrawText2D(400, y += 20, velocityRgba, false, "vel = %0.2f (%0.2f)", velocity, speedClamp);
    if (!kbEnableMultithreadedCamera)
        overlay.DrawText2D(400, y += 20, xcore::tRGBA::kOrange, false, "smo = %0.2f (%0.2f..%0.2f)", smoothing, smoothingMin, smoothingMax);
}

} // namespace Camera
} // namespace Sk8
