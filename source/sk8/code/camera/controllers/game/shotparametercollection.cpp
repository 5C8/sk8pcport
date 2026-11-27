// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ShotParameterCollection: construction and destruction of a shot's parameter objects, the compass
/// north of a shot and blend type names.

#include "ShotParameterCollection.h"

#include "gamecameracontroller.h"
#include "shotdatabase.h"

#include "rw/core/stdc/string.h"

typedef SingletonHolder<Sk8::Camera::ShotParameterFactory, DynamicMemorySingletonTypeTraits<Sk8::Camera::ShotParameterFactory> > TheShotParameterFactory;

namespace Sk8 {
namespace Camera {

/**
  \brief Constructs one parameter object per ShotParameterID in the parameter buffer, with its
         default value.
  \param shotDatabase  The database the shot choice parameters look their shots up in.
*/
// 0x829A3C18
ShotParameterCollection::ShotParameterCollection(ShotDatabase *shotDatabase)
{
    ShotParameterFactory &factory = TheShotParameterFactory::Instance();
    for (int id = 0; id < PARAMETERID_COUNT; ++id)
    {
        factory.CreateShotParameter(mParameterData, static_cast<ShotParameterID>(id), shotDatabase);
    }
}

/**
  \brief Destroys the parameter objects (their operator delete frees nothing; the buffer is part of
         the collection).
*/
// 0x829950B0
ShotParameterCollection::~ShotParameterCollection()
{
    for (unsigned int id = 0; id < PARAMETERID_COUNT; ++id)
    {
        delete GetShotParameter(static_cast<ShotParameterID>(id));
    }
}

/**
  \brief The display name of a blend type.
  \param id  The blend type.
  \return    Its name, or an empty string for an unknown type.
*/
// 0x8296C8F0
const char *ShotParameterCollection::GetBlendTypeIDString(BlendTypeID id)
{
    switch (id)
    {
        case BT_STATIC:
            return "Static";
        case BT_SPEED:
            return "Speed";
        case BT_ACCELERATION:
            return "Acceleration";
        case BT_TURNING:
            return "Turning";
        case BT_HEIGHT:
            return "Height";
        case BT_TRAJECTORY:
            return "Trajectory";
        case BT_TRAJECTORY_WARPED:
            return "Trajectory (warped)";
        case BT_INCLINE:
            return "Incline";
        case BT_INCLINE_ABS:
            return "Incline (abs)";
        case BT_ARM_LENGTH:
            return "Previous arm length";
        case BT_INCLINE_LANDING_ABS:
            return "Landing Incline (abs)";
        case BT_ANIMATION_TURN:
            return "Animation turn";
        case BT_ANIMATION_TARGET_LEAN:
            return "Animation target lean";
        case BT_ANIMATION_INPUT_LEAN:
            return "Animation input lean";
        default:
            return "";
    }
}

/**
  \brief The heading the shot takes as north, by its CompassNorth parameter.
  \param controller     The camera controller (its compass output).
  \param useTrajectory  For CN_SUBJECT_VELOCITY: take the trajectory heading instead of the velocity.
  \return               The north heading; 0 for CN_LOCKED.
*/
// 0x8299EEA0
Math::Angle ShotParameterCollection::GetCompassNorth(GameCameraController *controller, bool useTrajectory)
{
    switch (GetDiscreteParameterValue<CompassNorthID>(CompassNorth))
    {
        case CN_SUBJECT_VELOCITY:
            if (useTrajectory)
            {
                return controller->GetCompassNorthTrajectoryBased();
            }
            return controller->GetCompassNorthVelocityBased();
        case CN_UPHILL:
            return controller->GetCompassNorthInclineBased();
        case CN_LOCKED:
        default:
            return Math::Angle(0.0f);
    }
}

/**
  \brief Copies all parameter values (the whole parameter buffer) from another collection.
  \param collection  The collection to copy.
*/
// 0x8296CA88
void ShotParameterCollection::Clone(const ShotParameterCollection *collection)
{
    rw::core::stdc::MemCopy(mParameterData, collection->mParameterData, sizeof(mParameterData));
}

} // namespace Camera
} // namespace Sk8
