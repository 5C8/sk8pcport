// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::RandomDirectionTargetIterator: navigation target iterator that wanders in random directions.

#ifndef LIVINGWORLD_AI_NAVIGATION_RANDOMDIRECTIONTARGETITERATOR_H
#define LIVINGWORLD_AI_NAVIGATION_RANDOMDIRECTIONTARGETITERATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "itargetiterator.h"
#include "rw/math/vpu/vector3.h"

namespace Sk8 {
namespace LivingWorld {

/// Navigation target iterator that wanders: IncrementTarget picks one of eight directions in the ground plane (the four
/// axes and the four diagonals) at random and sets the target 40 units from the current position. CanProceedToTarget is
/// always true.
class RandomDirectionTargetIterator : public ITargetIterator
{
    rw::math::vpu::Vector3 mTarget;

public:
    RandomDirectionTargetIterator();

    virtual ~RandomDirectionTargetIterator();

    virtual rw::math::vpu::Vector3 GetTarget() const;

    virtual void IncrementTarget(const rw::math::vpu::Vector3 &currentPosition, float deltaTime);

    virtual bool CanProceedToTarget() const;
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_AI_NAVIGATION_RANDOMDIRECTIONTARGETITERATOR_H
