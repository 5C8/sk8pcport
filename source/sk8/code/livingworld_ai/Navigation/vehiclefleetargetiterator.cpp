// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::VehicleFleeTargetIterator: target iterator of a pedestrian fleeing a vehicle; it keeps a
/// fixed target (the origin until set) and the id of the vehicle fled.

#include "vehiclefleetargetiterator.h"

namespace Sk8 {
namespace LivingWorld {

// 0x82B8F6D8
VehicleFleeTargetIterator::VehicleFleeTargetIterator()
    : mTarget(0.0f, 0.0f, 0.0f)
    , mVehicleId(-1)
{
}

// 0x82B7CA80
VehicleFleeTargetIterator::~VehicleFleeTargetIterator()
{
}

// 0x82B7CA98
rw::math::vpu::Vector3 VehicleFleeTargetIterator::GetTarget() const
{
    return mTarget;
}

/**
  \brief Does nothing: the target does not move.
  \param currentPosition  The pedestrian's position (unused).
  \param deltaTime        Frame time (unused).
*/
// 0x82B7CAB0
void VehicleFleeTargetIterator::IncrementTarget(const rw::math::vpu::Vector3 &currentPosition, float deltaTime)
{
}

/**
  \return  Always true.
*/
// 0x82B7CAB8
bool VehicleFleeTargetIterator::CanProceedToTarget() const
{
    return true;
}

} // namespace LivingWorld
} // namespace Sk8
