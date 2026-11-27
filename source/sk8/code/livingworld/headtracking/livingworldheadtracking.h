// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::cLivingWorldHeadTracking: where a living world pedestrian looks.

#ifndef LIVINGWORLD_HEADTRACKING_LIVINGWORLDHEADTRACKING_H
#define LIVINGWORLD_HEADTRACKING_LIVINGWORLDHEADTRACKING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "generated/attribsys/classes/livingworld_entity_headtracking.h"
#include "rw/math/vpu/matrix44affine.h"
#include "rw/math/vpu/vector3.h"

namespace Attrib {

class RefSpec;

} // namespace Attrib

namespace Sk8 {

class Actor;
class ILivingEntity;
namespace LivingWorld {

class IBehaviourSource;
class Navigation;
struct tAnimData;

} // namespace LivingWorld

class cPedAnimData;

namespace LivingWorld {

/// Head tracking of a living world pedestrian: a base mode plus a stack of up to kMaxTrackingStack pushed modes
/// (skater, another living entity, a behaviour source, fleeing, straight ahead...); each Update resolves the current
/// mode into a target point, tuned by the livingworld_entity_headtracking attributes.
class cLivingWorldHeadTracking
{
public:
    enum eHeadTrackingTarget
    {
        eHeadTrackingTarget_SkaterDynamic = 0,
        eHeadTrackingTarget_SkaterCenterOfMass = 1,
        eHeadTrackingTarget_SkaterHead = 2,
        eHeadTrackingTarget_StraightAhead = 3,
        eHeadTrackingTarget_WanderDynamic = 4,
        eHeadTrackingTarget_LivingEntity = 5,
        eHeadTrackingTarget_BehaviourSource = 6,
        eHeadTrackingTarget_Flee = 7,
        eHeadTrackingTarget_NoHeadTracking = 8,
        eHeadTrackingTarget_Count = 9,
    };

    /// What Update needs from the pedestrian this frame.
    struct tHeadTrackingUpdateParams
    {
        Sk8::Actor *Skater;
        Navigation *Nav;
        rw::math::vpu::Matrix44Affine Orientation;
        const tAnimData *AnimData;
    };

    /// One entry of the tracking mode stack: the mode and its target.
    struct tHeadTrackingTargetStackInfo
    {
        cLivingWorldHeadTracking::eHeadTrackingTarget TrackingMode;
        union { Sk8::ILivingEntity *LivingEntity;       // the mode's target: one of these three, by TrackingMode
                IBehaviourSource *BehaviourSource;
                float FleeLookBackTimer; };

        tHeadTrackingTargetStackInfo()
        : TrackingMode(eHeadTrackingTarget_StraightAhead),
          LivingEntity(NULL)
        {
        }

        void Reset(cLivingWorldHeadTracking::eHeadTrackingTarget mode)
        {
            TrackingMode = mode;
            LivingEntity = NULL;
        }
    };

    enum
    {
        kMaxTrackingStack = 3,
    };

private:
    rw::math::vpu::Vector3 ResolvedTarget;
    cLivingWorldHeadTracking::tHeadTrackingTargetStackInfo BaseTrackingMode;
    cLivingWorldHeadTracking::tHeadTrackingTargetStackInfo TrackingModeStack[3];
    int StackLevel;
    Attrib::Gen::livingworld_entity_headtracking HeadTrackingAttribInfo;
    rw::math::vpu::Vector3 HeadTrackingPointOfInterest;
    float FleeLookBackTime;
    bool FleeLookingBack;

public:
    cLivingWorldHeadTracking(const Attrib::RefSpec &headTrackingRef);

    virtual ~cLivingWorldHeadTracking();

    void Update(float dT, const cLivingWorldHeadTracking::tHeadTrackingUpdateParams &params);

    void OnRemoveBehaviourSource(IBehaviourSource *behaviourSource);

    virtual const rw::math::vpu::Vector3 &GetHeadTrackingTarget() const
    {
        return ResolvedTarget;
    }

    virtual bool IsHeadTracking(const Sk8::cPedAnimData &animData) const;

    void PushHeadTrackingMode(cLivingWorldHeadTracking::eHeadTrackingTarget trackingMode);

    void PushLivingEntityTrackingMode(Sk8::ILivingEntity *livingEntity);

    void PushBehaviourSourceTrackingMode(IBehaviourSource *behaviourSource);

    void PushFleeTrackingMode(float lookBackTime);

    void PopHeadTrackingMode();

    void Reset();

    virtual const rw::math::vpu::Vector3 &GetHeadTrackingPointOfInterest() const
    {
        return HeadTrackingPointOfInterest;
    }

    void NotifyEntityCulled(Sk8::ILivingEntity *livingEntity);

private:
    void SetStraightAheadTarget(const cLivingWorldHeadTracking::tHeadTrackingUpdateParams &params);

    void UpdateWanderDynamic(const cLivingWorldHeadTracking::tHeadTrackingUpdateParams &params);

    void UpdateFlee(float dT, const cLivingWorldHeadTracking::tHeadTrackingUpdateParams &params, const cLivingWorldHeadTracking::tHeadTrackingTargetStackInfo &info);

    const cLivingWorldHeadTracking::tHeadTrackingTargetStackInfo &GetCurrentTrackingInfo() const;
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_HEADTRACKING_LIVINGWORLDHEADTRACKING_H
