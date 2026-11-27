// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::FleeTargetIterator: navigation target iterator that takes a pedestrian out of the skater's way.

#ifndef LIVINGWORLD_AI_NAVIGATION_FLEETARGETITERATOR_H
#define LIVINGWORLD_AI_NAVIGATION_FLEETARGETITERATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "itargetiterator.h"
#include "rw/math/vpu/vector3.h"

namespace Sk8 {
namespace LivingWorld {

/// Navigation target iterator for a fleeing pedestrian: IncrementTarget moves the target to the side of the local
/// skater's path the pedestrian is on and ahead along it.
class FleeTargetIterator : public ITargetIterator
{
    rw::math::vpu::Vector3 mTarget;

public:
    FleeTargetIterator();

    virtual ~FleeTargetIterator();

    virtual rw::math::vpu::Vector3 GetTarget() const;

    virtual void IncrementTarget(const rw::math::vpu::Vector3 &currentPosition, float deltaTime);

    virtual bool CanProceedToTarget() const;

    // 0x82B8F468
    virtual void ResetCostThreshold()
    {
        SetPathCostThreshold(0.3f);
    }
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_AI_NAVIGATION_FLEETARGETITERATOR_H
