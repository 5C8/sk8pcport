// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::VehicleFleeTargetIterator: navigation target iterator of a pedestrian fleeing a vehicle.

#ifndef LIVINGWORLD_AI_NAVIGATION_VEHICLEFLEETARGETITERATOR_H
#define LIVINGWORLD_AI_NAVIGATION_VEHICLEFLEETARGETITERATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "itargetiterator.h"
#include "rw/math/vpu/vector3.h"

namespace Sk8 {
namespace LivingWorld {

/// Navigation target iterator of a pedestrian fleeing a vehicle: a fixed target and the id of the vehicle fled.
class VehicleFleeTargetIterator : public ITargetIterator
{
    rw::math::vpu::Vector3 mTarget;
    int mVehicleId;

public:
    VehicleFleeTargetIterator();

    virtual ~VehicleFleeTargetIterator();

    virtual rw::math::vpu::Vector3 GetTarget() const;

    virtual void IncrementTarget(const rw::math::vpu::Vector3 &currentPosition, float deltaTime);

    virtual bool CanProceedToTarget() const;

    // 0x82B8F740
    virtual void ResetCostThreshold()
    {
        SetPathCostThreshold(0.3f);
    }

    // 0x82B20AB8
    void SetVehicleId(int vehicleId)
    {
        mVehicleId = vehicleId;
    }
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_AI_NAVIGATION_VEHICLEFLEETARGETITERATOR_H
