// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The camera compass: works out the headings the game camera can take as north (from the skater's velocity, the
/// incline and the trajectory) and filters the skater position through an adaptive dead zone.

#include "cameracompass.h"

#include "gamecameraparameters.h"
#include "debug/debugoverlay.h"
#include "rw/math/vpu.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/math/euler.h"
#include "scaffold/core/math/math.h"
#include "scaffold/util/singletonholder.h"

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;

namespace Sk8 {
namespace Camera {

// Defined (static) in CameraManager.cpp, which the camera_lib unity build includes before this file: debug drawing
// is skipped while the camera updates in jobs.
extern cVarBoolRef kbEnableMultithreadedCamera;

/**
  \brief A compass with all headings 0, at rest at the origin.
  \param parameters  The game camera parameters (auto lineup and dead zone tuning).
*/
// 0x82976270
CameraCompass::CameraCompass(const GameCameraParameters *parameters)
: mParameters(parameters)
{
    mSubjectIsOnGround = false;
    mSubjectOnGroundCounter = 0.0f;
    mIsWipeOutOver = false;
    mTimeSinceDirectionChange = 0.0f;
    mDeadzoneSize = 0.0f;
    mSubjectVelocity = mDeadzoneVelocity = mLastPosition = rw::math::vpu::GetVector3_Zero();
}

// 0x82967298
CameraCompass::~CameraCompass()
{
}

/**
  \brief Updates the headings from the input and publishes them with the skater position.
  \param dT  The frame time (seconds).
*/
// 0x829A0F38
void CameraCompass::Update(const float dT)
{
    UpdateGroundVelocityBasedHeading(dT);
    UpdateInclineBasedHeading(dT);
    UpdateVelocityBasedHeading(dT);

    mOutput.mInclineBasedHeading = mInclineBasedHeading;
    mOutput.mVelocityBasedHeading = mVelocityBasedHeading;
    mOutput.mTrajectoryBasedHeading = mTrajectoryBasedHeading;
    mOutput.mFilteredPlayerPosition = mInput.mSubjectTransform.wAxis;
}

/**
  \brief On the ground: turns the ground velocity heading towards where the skater goes. Grinding it follows the
         grind direction; moving faster than 0.5 the dead-zoned velocity (as fast as the response speed and the speed
         allow); slower, once the skater has not changed direction for a while, it lines up behind the board at the
         auto lineup speed.
  \param dT  The frame time (seconds); 0 snaps the heading to the board.
*/
// 0x82998278
void CameraCompass::UpdateGroundVelocityBasedHeading(const float dT)
{
    if (mInput.mSubjectIsOnGround)
    {
        UpdateVelocity(dT);

        rw::math::vpu::Vector3 skateboardDir = mInput.mSubjectTransform.zAxis;
        const float speed = rw::math::vpu::Magnitude(rw::math::vpu::Vector3(mSubjectVelocity.GetX(), 0.0f, mSubjectVelocity.GetZ()));

        if (mInput.mIsGrinding)
        {
            // Along the grind, x mirrored.
            rw::math::vpu::Vector3 grindDir = mInput.mGrindDir;
            grindDir.SetX(grindDir.GetX() * -1.0f);
            mGroundVelocityBasedHeading = Math::Angle(Math::EulerXYZFromNormalizedVector(grindDir, 0.0f).GetY());
        }
        else if (dT == 0.0f)
        {
            // skateboardDir is reused for its Euler angles.
            skateboardDir = Math::EulerXYZFromNormalizedVector(skateboardDir, 0.0f);
            mGroundVelocityBasedHeading = Math::Angle(skateboardDir.GetY());
        }
        else
        {
            Math::Angle targetHeading = mGroundVelocityBasedHeading;
            float lineupSpeed = 0.0f;

            if (mInput.mZeroVelocity)
                mTimeSinceDirectionChange = mParameters->mCompassTimeBeforeAutoLineup;

            if (speed > 0.5f)
            {
                const rw::math::vpu::Vector3 velocityDir = rw::math::vpu::Normalize(mDeadzoneVelocity);
                const rw::math::vpu::Vector3 velocityEuler = Math::EulerXYZFromNormalizedVector(velocityDir, 0.0f);
                // The response speed times the speed, clamped to [0, 1].
                lineupSpeed = mInput.mVelocityChangeResponseSpeed * speed;
                lineupSpeed = Math::Fsel(-lineupSpeed, 0.0f, lineupSpeed);
                lineupSpeed = Math::Fsel(1.0f - lineupSpeed, lineupSpeed, 1.0f);
                targetHeading = Math::Angle(-static_cast<float>(velocityEuler.GetY()));
                mTimeSinceDirectionChange = 0.0f;
            }
            else if (!mInput.mOverrideVelocity)
            {
                mTimeSinceDirectionChange += dT;
                if (mInput.mIsWipingOut)
                    mTimeSinceDirectionChange = 0.0f;

                if (mTimeSinceDirectionChange >= mParameters->mCompassTimeBeforeAutoLineup)
                {
                    lineupSpeed = mParameters->mCompassAutoLineupSpeed;
                    const rw::math::vpu::Vector3 dir = skateboardDir;
                    const rw::math::vpu::Vector3 euler = Math::EulerXYZFromNormalizedVector(dir, 0.0f);
                    targetHeading = Math::Angle(-static_cast<float>(euler.GetY()));
                }
            }

            const Math::Angle delta = targetHeading - mGroundVelocityBasedHeading;

            if (mInput.mZeroVelocity)
                mGroundVelocityBasedHeading = mGroundVelocityBasedHeading + delta;
            else
                mGroundVelocityBasedHeading = mGroundVelocityBasedHeading + delta * lineupSpeed;
        }

        if (mInput.mSubjectIsOnGround)
            mSubjectOnGroundCounter += dT;
        else
            mSubjectOnGroundCounter = 0.0f;

        mSubjectIsOnGround = mInput.mSubjectIsOnGround;
    }
}

/**
  \brief The trajectory heading: the board's heading when dT is 0 (not negated, as the original), else the
         heading towards the trajectory target.
  \param dT  The frame time (seconds).
*/
// 0x82989048
void CameraCompass::UpdateTrajectoryBasedHeading(const float dT)
{
    rw::math::vpu::Vector3 skateboardDir = mInput.mSubjectTransform.zAxis;

    if (dT == 0.0f)
    {
        // skateboardDir is reused for its Euler angles.
        skateboardDir = Math::EulerXYZFromNormalizedVector(skateboardDir, 0.0f);
        mTrajectoryBasedHeading = Math::Angle(skateboardDir.GetY());
    }
    else
    {
        const rw::math::vpu::Vector3 euler = Math::EulerXYZFromNormalizedVector(mInput.mTrajectoryTargetHeading, 0.0f);
        mTrajectoryBasedHeading = Math::Angle(-static_cast<float>(euler.GetY()));
    }
}

/**
  \brief The heading a surface normal faces (0 for a normal pointing straight up).
  \param dir  The normal.
  \return     The heading (radians).
*/
// 0x82976308
float CameraCompass::HeadingFromDirection(const rw::math::vpu::Vector3 &dir)
{
    // Flat ground has no heading.
    if (dir.GetY() > rw::math::vpu::VecFloat(0.9998f))
        return 0.0f;

    return rw::math::vpu::ATan2(-dir.GetX(), dir.GetZ());
}

/**
  \brief The incline heading: from the heading of the incline under the skater towards that of the landing
         incline, by the trajectory fraction.
  \param dT  The frame time (seconds; unused).
*/
// 0x829763E8
void CameraCompass::UpdateInclineBasedHeading(const float dT)
{
    const float inclineHeading = HeadingFromDirection(mInput.mInclineNormal);
    const float landingInclineHeading = HeadingFromDirection(mInput.mLandingInclineNormal);

    mInclineBasedHeading = Math::Angle((landingInclineHeading - inclineHeading) * mInput.mTrajectoryFraction + inclineHeading);
}

/**
  \brief The velocity heading: the ground velocity heading, turned towards the trajectory heading by the
         trajectory fraction while the skater is on a trajectory longer than 1 (across the ground).
  \param dT  The frame time (seconds).
*/
// 0x82989130
void CameraCompass::UpdateVelocityBasedHeading(const float dT)
{
    if (!mInput.mOverrideVelocity)
    {
        mVelocityBasedHeading = mGroundVelocityBasedHeading;

        rw::math::vpu::Vector3 trajectory = mInput.mTrajectoryEnd - mInput.mTrajectoryStart;
        trajectory.SetY(0.0f);
        if (mInput.mTrajectoryFraction > 0.0f && rw::math::vpu::Magnitude(trajectory) > 1.0f)
        {
            UpdateTrajectoryBasedHeading(dT);

            mVelocityBasedHeading = mGroundVelocityBasedHeading;
            mVelocityBasedHeading.InterpolateTo(mTrajectoryBasedHeading, mInput.mTrajectoryFraction);
        }
    }
}

/**
  \brief The skater's velocity from its position change, and the dead-zoned velocity: the position (across the
         ground) filtered through the adaptive dead zone, which grows as the skater slows (to the maximum size at
         the minimum speed) and is 1 while wiping out.
  \param dT  The frame time (seconds).
*/
// 0x82989298
void CameraCompass::UpdateVelocity(const float dT)
{
    if (mInput.mZeroVelocity || mInput.mOverrideVelocity)
    {
        mSubjectVelocity = rw::math::vpu::GetVector3_Zero();
        mDeadzoneVelocity = rw::math::vpu::GetVector3_Zero();
    }
    else
    {
        mSubjectVelocity = (mInput.mSubjectTransform.wAxis - mLastPosition) * 1.0f / dT;

        if (mInput.mDrawDebug)
        {
            Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get(eSingletonThreadOwnerShipTransfer_DoNotTransferOwnership);
            if (!kbEnableMultithreadedCamera)
                overlay.DrawArrow(mInput.mSubjectTransform.wAxis, mInput.mSubjectTransform.wAxis + mSubjectVelocity, xcore::tRGBA::kGreen, xcore::tRGBA::kTransparent, 1);
        }

        if (mInput.mIsWipingOut)
        {
            if (mInput.mIsWipeOutOver)
                mIsWipeOutOver = true;

            mDeadzoneSize = 1.0f;
        }
        else
        {
            mIsWipeOutOver = false;

            rw::math::vpu::Vector3 velocity = mSubjectVelocity;
            velocity.SetY(0.0f);
            const float speed = rw::math::vpu::Magnitude(velocity);

            // 0 at the maximum dead zone speed (and faster) to 1 at the minimum speed (and slower).
            float slowness = (speed - mParameters->mCompassMaxDeadzoneSpeed) / (mParameters->mCompassMinDeadzoneSpeed - mParameters->mCompassMaxDeadzoneSpeed);
            slowness = Math::Fsel(-slowness, 0.0f, slowness);
            slowness = Math::Fsel(1.0f - slowness, slowness, 1.0f);
            const float targetSize = slowness * mParameters->mCompassMaxDeadzoneSize;
            mDeadzoneSize = (1.0f - mParameters->mCompassDeadzoneSizeSmoothing) * (targetSize - mDeadzoneSize) + mDeadzoneSize;
        }

        mAdaptiveDeadzone.SetDeadzoneSize(mDeadzoneSize);
        const rw::math::vpu::Vector2 pos2D(mInput.mSubjectTransform.wAxis.GetX(), mInput.mSubjectTransform.wAxis.GetZ());
        mAdaptiveDeadzone.Update(dT, pos2D);

        const rw::math::vpu::Vector2 vel2D = mAdaptiveDeadzone.GetVelocity();
        mDeadzoneVelocity = rw::math::vpu::Vector3(vel2D.GetX(), 0.0f, vel2D.GetY());

        if (mInput.mDrawDebug)
        {
            Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get(eSingletonThreadOwnerShipTransfer_DoNotTransferOwnership);

            // The dead zone: a cylinder around the filtered position, and a sphere at the skater's height.
            const rw::math::vpu::Vector3 start(mAdaptiveDeadzone.GetPosition().GetX(), -100.0f, mAdaptiveDeadzone.GetPosition().GetY());
            const rw::math::vpu::Vector3 end(mAdaptiveDeadzone.GetPosition().GetX(), 100.0f, mAdaptiveDeadzone.GetPosition().GetY());
            if (!kbEnableMultithreadedCamera)
                overlay.DrawCylinder(start, end, mAdaptiveDeadzone.GetDeadzoneSize(), xcore::tRGBA::kGreen, xcore::tRGBA::kTransparent, 1);

            const rw::math::vpu::Vector3 mid(mAdaptiveDeadzone.GetPosition().GetX(), mInput.mSubjectTransform.wAxis.GetY(), mAdaptiveDeadzone.GetPosition().GetY());
            if (!kbEnableMultithreadedCamera)
                overlay.DrawSphere(mid, mAdaptiveDeadzone.GetDeadzoneSize(), xcore::tRGBA::kGreen, xcore::tRGBA::kTransparent, 1);
            if (!kbEnableMultithreadedCamera)
                overlay.DrawSphere(mInput.mSubjectTransform.wAxis, 0.1f, xcore::tRGBA::kTransparent, xcore::tRGBA::kBlue, 1);
            if (!kbEnableMultithreadedCamera)
                overlay.DrawAxes(mInput.mSubjectTransform, 2.0f, 1);
        }

        mLastPosition = mInput.mSubjectTransform.wAxis;
    }
}

} // namespace Camera
} // namespace Sk8
