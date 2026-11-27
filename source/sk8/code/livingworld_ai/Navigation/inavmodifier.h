// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::INavModifier, the interface of the navigation modifiers.

#ifndef LIVINGWORLD_AI_NAVIGATION_INAVMODIFIER_H
#define LIVINGWORLD_AI_NAVIGATION_INAVMODIFIER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/detail/vec_float_type_inline.h"

namespace Pathogen {

class NavRig;

} // namespace Pathogen

namespace Sk8 {

class Entity;
namespace LivingWorld {

class Navigation;
class cIntentGenPacket;

/// Interface of a navigation modifier: given the entity in the way, it may recommend a target, a speed
/// and an intent to the navigation of a pedestrian (general, skater and vehicle avoidance).
class INavModifier
{
public:
    // 0x82B20BC8
    INavModifier()
    {
    }

    // 0x82B20BE0
    virtual ~INavModifier()
    {
    }

    virtual void Init(const Navigation *) = 0;

    virtual void RecommendTarget(const Sk8::Entity *, Pathogen::NavRig *) = 0;

    virtual bool HasTargetRecommendation() const = 0;

    virtual bool HasSpeedRecommendation() const = 0;

    virtual bool HasIntentRecommendation() const = 0;

    virtual rw::math::vpu::Vector3 GetSuggestedTarget() const = 0;

    virtual rw::math::vpu::VecFloat GetSuggestedSpeed() const = 0;

    virtual cIntentGenPacket &GetSuggestedIntent() = 0;

    virtual rw::math::vpu::VecFloat GetMaxRotationAngleDegrees() const = 0;

    virtual void Reset() = 0;

    virtual bool IsActive() const = 0;

    virtual bool IsEnabled() const = 0;

    virtual void SetEnabled(bool) = 0;

    virtual unsigned int GetTurnMask() const = 0;
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_AI_NAVIGATION_INAVMODIFIER_H
