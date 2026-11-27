// (c) Electronic Arts. All Rights Reserved.
/// \file
/// NoNavigation: the navigation modifier that does nothing.
#ifndef LIVINGWORLD_AI_NAVIGATION_NONAVIGATION_H
#define LIVINGWORLD_AI_NAVIGATION_NONAVIGATION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "inavmodifier.h"
#include "livingworld_ai/intent/intentgenpacket.h"

namespace Pathogen {

class NavRig;

} // namespace Pathogen

namespace Sk8 {

class Entity;
namespace LivingWorld {

class Navigation;

/// The navigation modifier that does nothing: no recommendations, never active (BigBlack's).
class NoNavigation : public INavModifier
{
    cIntentGenPacket mEmptyIntentPacket;

public:
    // 0x82B2B220
    NoNavigation()
        : mEmptyIntentPacket(true)
    {
    }

    // 0x82B2B320
    virtual ~NoNavigation()
    {
    }

    // 0x82B2B278
    virtual void Init(const Navigation *pMyNavigation)
    {
    }

    // 0x82B2B280
    virtual void RecommendTarget(const Sk8::Entity *pEntity, Pathogen::NavRig *pNavRig)
    {
    }

    // 0x82B2B288
    virtual bool HasTargetRecommendation() const
    {
        return false;
    }

    // 0x82B2B298
    virtual bool HasSpeedRecommendation() const
    {
        return false;
    }

    // 0x82B2B2A8
    virtual bool HasIntentRecommendation() const
    {
        return false;
    }

    // Never asked for (HasTargetRecommendation is false): the result is left uninitialized.
    // 0x82B2B2B8
    virtual rw::math::vpu::Vector3 GetSuggestedTarget() const
    {
        return rw::math::vpu::Vector3();
    }

    // 0x82B2B2C0
    virtual rw::math::vpu::VecFloat GetSuggestedSpeed() const
    {
        return rw::math::vpu::VecFloat();
    }

    // 0x82B2B2C8
    virtual cIntentGenPacket &GetSuggestedIntent()
    {
        return mEmptyIntentPacket;
    }

    // 0x82B2B2D8
    virtual rw::math::vpu::VecFloat GetMaxRotationAngleDegrees() const
    {
        return rw::math::vpu::VecFloat();
    }

    // 0x82B2B2E0
    virtual void Reset()
    {
    }

    // 0x82B2B2E8
    virtual bool IsActive() const
    {
        return false;
    }

    // 0x82B2B2F8
    virtual bool IsEnabled() const
    {
        return false;
    }

    // 0x82B2B308
    virtual void SetEnabled(bool bEnabled)
    {
    }

    // 0x82B2B310
    virtual unsigned int GetTurnMask() const
    {
        return 255;
    }
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_AI_NAVIGATION_NONAVIGATION_H
