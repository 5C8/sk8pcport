// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::Navigation: the base navigation of a living world entity (seek state, speed
/// ramping, path target).

#include "navigation.h"

#include "livingworld/entity/ilivingentity.h"
#include "livingworld_ai/pathogen/navrig.h"
#include "scaffold/core/math/euler.h"
#include "scaffold/core/math/math.h"

namespace Sk8 {
namespace LivingWorld {

using rw::math::vpu::Vector3;
using rw::math::vpu::VecFloat;

// 0x82B8E968
Navigation::Navigation(Sk8::ILivingEntity *pEntity)
    : mpEntity(pEntity)
    , mMaxSpeedIncrement(0.5f)
    , mbHasVelocityOverride(false)
    , mRotateToTarget(true)
    , mNavTargetMode(eNavTargetMode_Auto)
{
    ResetNavigation();
}

// 0x82B7BCF0
void Navigation::ValidateNavRig(Pathogen::NavRig &navRig)
{
}

// 0x82B7BCF8
void Navigation::AddNavRigPathBoundaryTestsToBatch(Pathogen::NavRig &navRig)
{
}

// 0x82B7BD00
float Navigation::GetSeekSpeed() const
{
    if (!mbDoSpeedRamping)
        return mSeekSpeed;
    return mRampedSeekSpeed;
}

// 0x82B7BD28
Navigation::~Navigation()
{
}

/**
  \brief Moves the ramped seek speed towards the seek speed: by mMaxSpeedIncrement per second while
         they differ by at least mMaxSpeedIncrement, else straight to the seek speed.
  \param dT  Time step in seconds.
*/
// 0x82B7BD40
void Navigation::Update(float dT)
{
    const float speedDifference = mSeekSpeed - mRampedSeekSpeed;

    if (fabsf(speedDifference) < mMaxSpeedIncrement)
    {
        mRampedSeekSpeed = mSeekSpeed;
    }
    else
    {
        const float increment = mMaxSpeedIncrement * dT;
        mRampedSeekSpeed = Math::Fsel(speedDifference, increment + mRampedSeekSpeed, mRampedSeekSpeed - increment);
    }
}

// 0x82B7BD90
bool Navigation::HasDebugTuningVelocityOverride() const
{
    return mbHasVelocityOverride;
}

// 0x82B7BDA0
void Navigation::SetDebugTuningVelocityOverride(float fVelocity)
{
    mfVelocityOverride = fVelocity;
    mbHasVelocityOverride = true;
}

// 0x82B7BDB8
void Navigation::ClearDebugTuningVelocityOverride()
{
    mfVelocityOverride = -1.0f;
    mbHasVelocityOverride = false;
}

// 0x82B7BDD8
float Navigation::GetDebugTuningVelocityOverride() const
{
    return mfVelocityOverride;
}

/**
  \brief Whether the entity is within the arrival radius of a target, measured in the XZ plane.
  \param target  The target position (its height is ignored).
*/
// 0x82B8EA40
bool Navigation::HasArrivedXZ(const rw::math::vpu::Vector3 &target) const
{
    const Vector3 pos = mpEntity->GetPosition();
    const Vector3 targetAtEntityHeight(target.GetX(), pos.GetY(), target.GetZ());

    const bool arrived = (MagnitudeSquared(pos - targetAtEntityHeight) - mSeekArrivalRadius * mSeekArrivalRadius).GetFloat() <= 0.0f;
    return arrived;
}

/**
  \brief Resets the seek state to the entity's current position and heading: no seek, no speed,
         destination and path target at the entity, automatic target mode.
*/
// 0x82B7BDE8
void Navigation::ResetNavigation()
{
    mPosition = mpEntity->GetPosition();
    mHeading = mpEntity->GetHeading();
    mSeekFlag = false;
    mSeekDestination = mPosition;
    mPathTarget = mPosition;
    mSeekDirection = Vector3(0.0f, 0.0f, 0.0f);
    mbDoSpeedRamping = false;
    mNavTargetMode = eNavTargetMode_Auto;
    mSeekArrivalRadius = 0.4f;
    mSeekHeading = mHeading;
    mSeekTurn = 0.0f;
    mSeekSpeed = 0.0f;
    mRampedSeekSpeed = 0.5f;
}

/**
  \brief Sets the point the entity heads for next, and the seek heading, turn and direction towards it.
  \param target  The interim path target.
*/
// 0x82BAFD30
void Navigation::SetPathTarget(const rw::math::vpu::Vector3 &target)
{
    mPathTarget = target;

    Vector3 euler;
    euler = Math::EulerXYZFromNormalizedVector(mPathTarget - mPosition, 0.0f);
    mSeekHeading = euler.GetY();
    mSeekTurn = Math::NormalizeAngleMinusPiToPi(mSeekHeading - mHeading);
    UpdateSeekDirection();
}

/**
  \brief Sets the seek destination (and the path target to it), and the seek heading, turn and
         direction towards it.
  \param destination  The destination.
*/
// 0x82BAFE08
void Navigation::SetSeekDestination(rw::math::vpu::Vector3 destination)
{
    mSeekDestination = destination;
    mPathTarget = destination;

    Vector3 euler;
    euler = Math::EulerXYZFromNormalizedVector(destination - mPosition, 0.0f);
    mSeekHeading = euler.GetY();
    mSeekTurn = Math::NormalizeAngleMinusPiToPi(mSeekHeading - mHeading);
    UpdateSeekDirection();
}

/**
  \brief Sets the seek direction to the unit XZ direction towards the path target; keeps the old one
         when the target is (nearly) at the entity's position.
*/
// 0x82B7BF00
void Navigation::UpdateSeekDirection()
{
    Vector3 direction = mPathTarget - mPosition;
    direction.SetY(0.0f);
    const Vector3 unitDirection = Normalize(direction);

    if (!IsZero(unitDirection, VecFloat(rw::math::fpu::EPSILON)))
    {
        mSeekDirection = unitDirection;
    }
}

/**
  \brief Seeks an explicitly given position instead of the target iterator's.
  \param position    The destination.
  \param targetMode  The explicit target mode; unless it is eNavTargetMode_ExplicitNoSeekNoAstar
                     the seek starts at once.
*/
// 0x82BAFEF8
void Navigation::TargetExplicit(const rw::math::vpu::Vector3 &position, eNavTargetMode targetMode)
{
    mNavTargetMode = targetMode;
    SetSeekDestination(position);

    if (!IsExplicitNoSeekMode())
    {
        Seek(true);
    }
}

// 0x82B7BFE8
bool Navigation::Seek(bool bForceRetarget)
{
    return false;
}

} // namespace LivingWorld
} // namespace Sk8

// No PDB source line; formerly in the generator's copy of the unit file (livingworld_ai_lib.cpp).
/// Default arrival radius of a navigation target. Unreferenced: no code in the binary reads its
/// .rdata copy (0x820E0A70).
static const float DEFAULT_ARRIVAL_RADIUS = 0.4f;
