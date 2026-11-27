// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The anchor points of the game camera: where each anchor source puts the point the camera rig follows.

#include "anchorpoint.h"

#include "cameracompass.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_grinds.h"
#include "physics/output/data/physout_skateboardmotion.h"
#include "physics/output/data/physout_skateboardreckoning.h"
#include "physics/output/data/physout_skeleton.h"
#include "physics/output/data/physout_systemreckoning.h"
#include "rw/math/vpu.h"

namespace Sk8 {
namespace Camera {

/**
  \brief An anchor point at the origin, not moving.
*/
// 0x82966BD0
AnchorPoint::AnchorPoint()
{
    mWipingOut = false;
    mPosition = mVelocity = rw::math::vpu::GetVector3_Zero();
}

/**
  \brief Samples the anchor source: the new position and angular velocity, and the velocity from the position
         change over dT (none when the anchor teleported).
  \param dT                The frame time (seconds).
  \param AnchorTeleported  Whether the anchor jumped this frame.
*/
// 0x82966C08
void AnchorPoint::Update(const float dT, const bool AnchorTeleported)
{
    const rw::math::vpu::Vector3 previousPosition = mPosition;

    mPosition = GetRawPosition();

    if (!AnchorTeleported)
    {
        mVelocity = (mPosition - previousPosition) / dT;
    }
    else
    {
        mVelocity = rw::math::vpu::GetVector3_Zero();
    }

    mAngularVelocity = GetRawAngularVelocity();
}

/**
  \brief The deck position, half a metre up along the up vector.
  \return  The raw anchor position.
*/
// 0x82966D48
rw::math::vpu::Vector3 SkateboardAnchorPoint::GetRawPosition()
{
    const rw::math::vpu::VecFloat upOffset(0.5f);

    return SK8_MOD_offboard(::Mods::OffBoard::OffBoardCameraAnchor(mPhysOut) ? *::Mods::OffBoard::OffBoardCameraAnchor(mPhysOut) :) GetPhysOutVar(mPhysOut, SkateboardReckoning, DeckPosition) + GetPhysOutVar(mPhysOut, SystemReckoning, UpVector) * upOffset;  // MOD(offboard) H28
}

/**
  \brief The deck's angular velocity.
  \return  The raw anchor angular velocity.
*/
// 0x82966D98
rw::math::vpu::Vector3 SkateboardAnchorPoint::GetRawAngularVelocity()
{
    return GetPhysOutVar(mPhysOut, SkateboardMotion, DeckAngularVelocity);
}

/**
  \brief The skater's filtered position (camera compass output), 0.2 up.
  \return  The raw anchor position.
*/
// 0x82966DB8
rw::math::vpu::Vector3 HipsAnchorPoint::GetRawPosition()
{
    const rw::math::vpu::VecFloat upOffset(0.2f);

    return mCameraCompassOutput->mFilteredPlayerPosition + rw::math::vpu::GetVector3_YAxis() * upOffset;
}

/**
  \brief None: the hips anchor does not turn.
  \return  A zero angular velocity.
*/
// 0x82966E08
rw::math::vpu::Vector3 HipsAnchorPoint::GetRawAngularVelocity()
{
    return rw::math::vpu::GetVector3_Zero();
}

/**
  \brief The centre of mass, 0.33 down the skeleton root's up axis.
  \return  The raw anchor position.
*/
// 0x82966E18
rw::math::vpu::Vector3 AirAnchorPoint::GetRawPosition()
{
    const float downOffset = 0.33f;

    return GetPhysOutVar(mPhysOut, SystemReckoning, CentreOfMass) - GetPhysOutVar(mPhysOut, Skeleton, SkeletonRootMatrix).yAxis * downOffset;
}

/**
  \brief The deck's angular velocity.
  \return  The raw anchor angular velocity.
*/
// 0x82966E88
rw::math::vpu::Vector3 AirAnchorPoint::GetRawAngularVelocity()
{
    return GetPhysOutVar(mPhysOut, SkateboardMotion, DeckAngularVelocity);
}

/**
  \brief Moves the raw position: to the grind's camera target while grinding (to the deck when teleported), half
         a metre up the up vector, else along with the deck velocity; then samples it (AnchorPoint::Update).
  \param dT                The frame time (seconds).
  \param AnchorTeleported  Whether the anchor jumped this frame.
*/
// 0x82966EA8
void GrindAnchorPoint::Update(const float dT, const bool AnchorTeleported)
{
    const rw::math::vpu::VecFloat upOffset(0.5f);

    if (!AnchorTeleported)
    {
        if (GetPhysOutVar(mPhysOut, Grinds, IsGrinding))
        {
            mRawPosition = GetPhysOutVar(mPhysOut, Grinds, CamTargetRoot);
            mRawPosition += GetPhysOutVar(mPhysOut, SystemReckoning, UpVector) * upOffset;
        }
        else
        {
            // Off the rail the anchor keeps moving with the board.
            mRawPosition += GetPhysOutVar(mPhysOut, SkateboardMotion, DeckVelocity) * dT;
        }
    }
    else
    {
        mRawPosition = GetPhysOutVar(mPhysOut, SkateboardReckoning, DeckPosition);
        mRawPosition += GetPhysOutVar(mPhysOut, SystemReckoning, UpVector) * upOffset;
    }

    AnchorPoint::Update(dT, AnchorTeleported);
}

/**
  \brief The raw position Update moved.
  \return  The raw anchor position.
*/
// 0x82966FF8
rw::math::vpu::Vector3 GrindAnchorPoint::GetRawPosition()
{
    return mRawPosition;
}

/**
  \brief The deck's angular velocity.
  \return  The raw anchor angular velocity.
*/
// 0x82967010
rw::math::vpu::Vector3 GrindAnchorPoint::GetRawAngularVelocity()
{
    return GetPhysOutVar(mPhysOut, SkateboardMotion, DeckAngularVelocity);
}

/**
  \brief The world origin.
  \return  A zero position.
*/
// 0x82967030
rw::math::vpu::Vector3 WorldAnchorPoint::GetRawPosition()
{
    return rw::math::vpu::GetVector3_Zero();
}

/**
  \brief None: the world anchor does not turn.
  \return  A zero angular velocity.
*/
// 0x82967040
rw::math::vpu::Vector3 WorldAnchorPoint::GetRawAngularVelocity()
{
    return rw::math::vpu::GetVector3_Zero();
}

} // namespace Camera
} // namespace Sk8
