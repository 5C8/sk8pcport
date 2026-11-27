// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SkaterAvoidanceNavModifier, the navigation modifier that makes a pedestrian dodge skaters.

#ifndef LIVINGWORLD_AI_NAVIGATION_SKATERAVOIDANCENAVMODIFIER_H
#define LIVINGWORLD_AI_NAVIGATION_SKATERAVOIDANCENAVMODIFIER_H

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

/// Navigation modifier of a pedestrian that avoids skaters and chasers (burdened chaser or skater situations)
/// by recommending a target, speed and intent.
class SkaterAvoidanceNavModifier : public INavModifier
{
public:
    enum eSituationType
    {
        eSituationType_NOSITUATION = 0,
        eSituationType_Burdened_Chaser = 1,
        eSituationType_Burdened_AvoidSkater = 2,
        eSituationType_RightOfWay = 3,
    };

private:
    rw::math::vpu::Vector3 mTarget;
    rw::math::vpu::VecFloat mSpeed;
    rw::math::vpu::VecFloat mPredictTime;
    rw::math::vpu::VecFloat mMinInterEntityDistance;
    rw::math::vpu::VecFloat mStopDistance;
    rw::math::vpu::VecFloat mMaxTurnAngleDegrees;
    rw::math::vpu::VecFloat mDodgeDistance;
    rw::math::vpu::VecFloat mDistance;
    SkaterAvoidanceNavModifier::eSituationType mSituation;
    Sk8::geotest::eQuadrant mQuadrant;
    Sk8::geotest::eQuadrant mTargetQuadrant;
    Sk8::geotest::tIntersectInfo mIntersectInfo;
    cIntentGenPacket mIntentPacket;
    const Navigation *mpMyNavigation;
    const Sk8::Entity *mpTargetEntity;
    bool mbIsActive;
    bool mbHasTargetRecommendation;
    bool mbHasSpeedRecommendation;
    bool mbHasIntentRecommendation;
    bool mbIsEnabled;

public:
    SkaterAvoidanceNavModifier();

    virtual ~SkaterAvoidanceNavModifier();

    void SetParamData(const rw::math::vpu::VecFloat &predictTime, rw::math::vpu::VecFloat minDistance, rw::math::vpu::VecFloat stopDistance, rw::math::vpu::VecFloat dodgeDistance);

    virtual void Init(const Navigation *pMyNavigation);

    virtual void RecommendTarget(const Sk8::Entity *pEntity, Pathogen::NavRig *pNavRig);

    // 0x82B8F110
    virtual bool HasTargetRecommendation() const
    {
        return mbHasTargetRecommendation;
    }

    // 0x82B8F120
    virtual bool HasSpeedRecommendation() const
    {
        return mbHasSpeedRecommendation;
    }

    // 0x82B8F130
    virtual bool HasIntentRecommendation() const
    {
        return mbHasIntentRecommendation;
    }

    // 0x82B8F180
    virtual rw::math::vpu::Vector3 GetSuggestedTarget() const
    {
        return mTarget;
    }

    // 0x82B8F198
    virtual rw::math::vpu::VecFloat GetSuggestedSpeed() const
    {
        return mSpeed;
    }

    // 0x82B8F140
    virtual cIntentGenPacket &GetSuggestedIntent()
    {
        return mIntentPacket;
    }

    // 0x82B8F150
    virtual bool IsActive() const
    {
        return mbIsActive;
    }

    // 0x82B8F1B0
    virtual rw::math::vpu::VecFloat GetMaxRotationAngleDegrees() const
    {
        return mMaxTurnAngleDegrees;
    }

    virtual unsigned int GetTurnMask() const;

    // 0x82B8F160
    virtual void SetEnabled(bool bEnabled)
    {
        mbIsEnabled = bEnabled;
    }

    // 0x82B8F170
    virtual bool IsEnabled() const
    {
        return mbIsEnabled;
    }

    virtual void Reset();

private:
    // 0x82B73960
    SkaterAvoidanceNavModifier::eSituationType GetSituation()
    {
        return mSituation;
    }

    void ResolveSituation();

    bool Condition_ShouldAvoidChaser();

    bool Condition_ShouldAvoidSkater();

    void HandleBurdened_ChaserAvoid();

    void HandleBurdened_SkaterAvoid();
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_AI_NAVIGATION_SKATERAVOIDANCENAVMODIFIER_H
