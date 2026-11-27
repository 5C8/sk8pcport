// (c) Electronic Arts. All Rights Reserved.

/// \file
/// VehicleAvoidanceNavModifier, the navigation modifier that keeps a pedestrian out of the way of vehicles.

#ifndef LIVINGWORLD_AI_NAVIGATION_VEHICLEAVOIDANCENAVMODIFIER_H
#define LIVINGWORLD_AI_NAVIGATION_VEHICLEAVOIDANCENAVMODIFIER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "inavmodifier.h"
#include "livingworld/util/geotests.h"
#include "livingworld/datatypes.h"
#include "livingworld_ai/pathogen/navrigvalidator.h"
#include "physics/collision/customcollision.h"
#include "rw/math/vpu/vector3.h"
#include "state/StateCommon.h"
#include "state/statecomparisoncondition.h"
#include "state/statecondition.h"
#include "state/statetransitionhook.h"
#include "livingworld_ai/intent/intentgenpacket.h"

namespace Pathogen {

class NavRig;

} // namespace Pathogen

namespace Sk8 {

class Entity;
namespace LivingWorld {

class Navigation;

/// Navigation modifier of a pedestrian that avoids vehicles by recommending a target, speed and intent.
class VehicleAvoidanceNavModifier : public INavModifier
{
    rw::math::vpu::Vector3 mTarget;
    rw::math::vpu::VecFloat mSpeed;
    rw::math::vpu::VecFloat mPredictTime;
    rw::math::vpu::VecFloat mMinInterEntityDistance;
    rw::math::vpu::VecFloat mStopDistance;
    rw::math::vpu::VecFloat mMaxTurnAngleDegrees;
    rw::math::vpu::VecFloat mDodgeDistance;
    rw::math::vpu::VecFloat mDistance;
    Sk8::geotest::eQuadrant mQuadrant;
    Sk8::geotest::eQuadrant mTargetQuadrant;
    Sk8::geotest::tIntersectInfo mIntersectInfo;
    cIntentGenPacket mIntentPacket;
    unsigned int mTurnMask;
    const Navigation *mpMyNavigation;
    const Sk8::Entity *mpTargetEntity;
    bool mbIsActive;
    bool mbHasTargetRecommendation;
    bool mbHasSpeedRecommendation;
    bool mbHasIntentRecommendation;
    bool mbIsEnabled;

public:
    VehicleAvoidanceNavModifier();

    virtual ~VehicleAvoidanceNavModifier();

    void SetParamData(const rw::math::vpu::VecFloat &predictTime, rw::math::vpu::VecFloat minDistance, rw::math::vpu::VecFloat stopDistance, rw::math::vpu::VecFloat dodgeDistance);

    virtual void Init(const Navigation *pMyNavigation);

    virtual void RecommendTarget(const Sk8::Entity *pEntity, Pathogen::NavRig *pNavRig);

    // 0x82B8EC00
    virtual bool HasTargetRecommendation() const
    {
        return mbHasTargetRecommendation;
    }

    // 0x82B8EC10
    virtual bool HasSpeedRecommendation() const
    {
        return mbHasSpeedRecommendation;
    }

    // 0x82B8EC20
    virtual bool HasIntentRecommendation() const
    {
        return mbHasIntentRecommendation;
    }

    // 0x82B8EC70
    virtual rw::math::vpu::Vector3 GetSuggestedTarget() const
    {
        return mTarget;
    }

    // 0x82B8EC88
    virtual rw::math::vpu::VecFloat GetSuggestedSpeed() const
    {
        return mSpeed;
    }

    // 0x82B8EC30
    virtual cIntentGenPacket &GetSuggestedIntent()
    {
        return mIntentPacket;
    }

    // 0x82B8EC40
    virtual bool IsActive() const
    {
        return mbIsActive;
    }

    // 0x82B8ECA0
    virtual rw::math::vpu::VecFloat GetMaxRotationAngleDegrees() const
    {
        return mMaxTurnAngleDegrees;
    }

    virtual unsigned int GetTurnMask() const;

    // 0x82B8EC50
    virtual void SetEnabled(bool bEnabled)
    {
        mbIsEnabled = bEnabled;
    }

    virtual void Reset();

    // 0x82B8EC60
    virtual bool IsEnabled() const
    {
        return mbIsEnabled;
    }
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_AI_NAVIGATION_VEHICLEAVOIDANCENAVMODIFIER_H
