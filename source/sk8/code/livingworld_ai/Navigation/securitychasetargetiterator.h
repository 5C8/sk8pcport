// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::SecurityChaseTargetIterator: placeholder navigation target iterator of a security guard's chase.

#ifndef LIVINGWORLD_AI_NAVIGATION_SECURITYCHASETARGETITERATOR_H
#define LIVINGWORLD_AI_NAVIGATION_SECURITYCHASETARGETITERATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "itargetiterator.h"

namespace Sk8 {
namespace LivingWorld {

/// Navigation target iterator of a security guard's chase; a stub in this build (the target is always the origin).
class SecurityChaseTargetIterator : public ITargetIterator
{
public:
    SecurityChaseTargetIterator();

    virtual ~SecurityChaseTargetIterator();

    virtual rw::math::vpu::Vector3 GetTarget() const;

    virtual void IncrementTarget(const rw::math::vpu::Vector3 &currentPosition, float deltaTime);

    virtual bool CanProceedToTarget() const;

    // 0x82B8F518
    virtual void ResetCostThreshold()
    {
        SetPathCostThreshold(0.3f);
    }
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_AI_NAVIGATION_SECURITYCHASETARGETITERATOR_H
