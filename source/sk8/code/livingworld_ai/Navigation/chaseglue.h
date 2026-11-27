// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::ChaseGlue, the navigation modifier that keeps a chasing security guard close to the skater.

#ifndef LIVINGWORLD_AI_NAVIGATION_CHASEGLUE_H
#define LIVINGWORLD_AI_NAVIGATION_CHASEGLUE_H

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

/// Navigation modifier of a security guard: within the activation range of the chased skater it "glues" the
/// guard to the optimal distance from him (target and speed up to mMaxSpeed) until the glue times out; an
/// explicit target overrides the chase target.
class ChaseGlue : public INavModifier
{
    rw::math::vpu::Vector3 mTarget;
    rw::math::vpu::Vector3 mExplicitTarget;
    rw::math::vpu::VecFloat mSpeed;
    rw::math::vpu::VecFloat mMaxTurnAngleDegrees;
    rw::math::vpu::VecFloat mOptimalDistanceFromSkater;
    rw::math::vpu::VecFloat mActivationRange;
    rw::math::vpu::VecFloat mMaxSpeed;
    rw::math::vpu::VecFloat mGlueTimeOut;
    rw::math::vpu::VecFloat mGlueTimer;
    rw::math::vpu::VecFloat mDT;
    cIntentGenPacket mIntentPacket;
    const Navigation *mpMyNavigation;
    const Sk8::Entity *mpTargetEntity;
    bool mbIsActive;
    bool mbHasTargetRecommendation;
    bool mbHasSpeedRecommendation;
    bool bGlueActive;
    bool mbIsEnabled;
    bool mbHasExplicitTarget;

public:
    ChaseGlue();

    virtual ~ChaseGlue();

    virtual void Init(const Navigation *pMyNavigation);

    void SetParamData(float optimalDistanceFromSkater, float activationRange, float glueTimeOut, float maxSpeed, float dt);

    virtual void RecommendTarget(const Sk8::Entity *pEntity, Pathogen::NavRig *pNavRig);

    virtual void Reset();

    // 0x82B8EFE8
    virtual bool HasTargetRecommendation() const
    {
        return mbHasTargetRecommendation;
    }

    // 0x82B8EFF8
    virtual bool HasSpeedRecommendation() const
    {
        return mbHasSpeedRecommendation;
    }

    // 0x82B8F008
    virtual bool HasIntentRecommendation() const
    {
        return false;
    }

    // 0x82B8F068
    virtual rw::math::vpu::Vector3 GetSuggestedTarget() const
    {
        return mTarget;
    }

    // 0x82B8F080
    virtual rw::math::vpu::VecFloat GetSuggestedSpeed() const
    {
        return mSpeed;
    }

    // 0x82B8F018
    virtual cIntentGenPacket &GetSuggestedIntent()
    {
        return mIntentPacket;
    }

    // 0x82B8F028
    virtual bool IsActive() const
    {
        return mbIsActive;
    }

    // 0x82B8F098
    virtual rw::math::vpu::VecFloat GetMaxRotationAngleDegrees() const
    {
        return mMaxTurnAngleDegrees;
    }

    virtual unsigned int GetTurnMask() const;

    // 0x82B8F038
    virtual bool IsEnabled() const
    {
        return mbIsEnabled;
    }

    // 0x82B8F048
    virtual void SetEnabled(bool bEnabled)
    {
        mbIsEnabled = bEnabled;
    }

    // 0x82B8F058
    virtual bool IsGlueActive() const
    {
        return bGlueActive;
    }

    void SetExplicitTarget(const rw::math::vpu::Vector3 &target);

    // 0x82B76E20
    void ClearExplicitTarget()
    {
        mbHasExplicitTarget = false;
    }
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_AI_NAVIGATION_CHASEGLUE_H
