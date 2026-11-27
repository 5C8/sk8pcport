// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::PedestrianChaseTargetIterator: placeholder navigation target iterator for a chasing pedestrian.

#ifndef LIVINGWORLD_AI_NAVIGATION_PEDESTRIANCHASETARGETITERATOR_H
#define LIVINGWORLD_AI_NAVIGATION_PEDESTRIANCHASETARGETITERATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "itargetiterator.h"

namespace Sk8 {
namespace LivingWorld {

/// Navigation target iterator for a chasing pedestrian; a stub in this build (the target is always the origin).
class PedestrianChaseTargetIterator : public ITargetIterator
{
public:
    PedestrianChaseTargetIterator();

    virtual ~PedestrianChaseTargetIterator();

    virtual rw::math::vpu::Vector3 GetTarget() const;

    virtual void IncrementTarget(const rw::math::vpu::Vector3 &currentPosition, float deltaTime);

    virtual bool CanProceedToTarget() const;

    // 0x82B8F5C8
    virtual void ResetCostThreshold()
    {
        SetPathCostThreshold(0.3f);
    }
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_AI_NAVIGATION_PEDESTRIANCHASETARGETITERATOR_H
