// (c) Electronic Arts. All Rights Reserved.
/// \file
/// cLivingWorldHeadTracking: resolves where a living world pedestrian looks from its head tracking mode stack.
#include "livingworldheadtracking.h"

#include "debug/debugoverlay.h"
#include "entity/actor.h"
#include "interfaces/ibehavioursource.h"
#include "livingworld/entity/ilivingentity.h"
#include "livingworld/entity/pedestrian/anim/pedestriananimdata.h"
#include "livingworld/livingworldanimdata.h"
#include "livingworld/livingworldorientationoperations.h"
#include "livingworld_ai/Navigation/navigation.h"
#include "physics/iphysical.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_skeleton.h"
#include "physics/output/data/physout_systemreckoning.h"

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > DebugOverlayHolder;

/// Debug names of the head tracking modes, indexed by cLivingWorldHeadTracking::eHeadTrackingTarget.
static const char *kHeadTrackingTargetName[9] = { "SkaterDynamic", "SkaterCenterOfMass", "SkaterHead", "StraightAhead", "WanderDynamic", "LivingEntity", "BehaviourSource", "Flee", "NoHeadTracking" };

namespace Sk8 {
namespace LivingWorld {

#line 21
static cVarBoolRef kShowHeadTrackingTargetingMode("Animation_Debug_HeadTracking", "kShowHeadTrackingTargetingMode", "Show Head Tracking Targeting Mode", false, NULL);

// The choice after the nine modes (eHeadTrackingTarget_Count) means "No Override".
#line 24
static cVarEnumRef kHeadTrackingTargetingOverrideMode("Animation_Debug_HeadTracking", "kHeadTrackingTargetingOverrideMode", "Head Tracking Targeting Override Mode", 9, "SkaterDynamic,SkaterCenterOfMass,SkaterHead,StraightAhead,WanderDynamic,LivingEntity,BehaviourSource,Flee,NoHeadTracking,No Override", NULL);

/**
  \brief Starts with an empty mode stack and the wander mode as the base mode.
  \param headTrackingRef  The pedestrian's livingworld_entity_headtracking collection.
*/
// 0x82AD4D30
cLivingWorldHeadTracking::cLivingWorldHeadTracking(const Attrib::RefSpec &headTrackingRef)
    : ResolvedTarget(rw::math::vpu::GetVector3_Zero()),
      StackLevel(-1),
      HeadTrackingAttribInfo(headTrackingRef, 0),
      HeadTrackingPointOfInterest(rw::math::vpu::GetVector3_Zero())
#line 42
{
    BaseTrackingMode.Reset(eHeadTrackingTarget_WanderDynamic);
}

// 0x82AC7D98
cLivingWorldHeadTracking::~cLivingWorldHeadTracking()
#line 47
{
}

/**
  \brief Empties the mode stack (the base mode stays).
*/
// 0x82AC7DD8
void cLivingWorldHeadTracking::Reset()
#line 52
{
    StackLevel = -1;
}

/**
  \brief Forgets a behaviour source that is going away: stack entries tracking it look straight ahead.
  \param behaviourSource  The behaviour source.
*/
// 0x82AD4E80
void cLivingWorldHeadTracking::OnRemoveBehaviourSource(IBehaviourSource *behaviourSource)
#line 57
{
    // The three entries are tested unrolled, as in the binary. Only a match in the last entry pops the stack
    // (shipped behaviour, kept: a source pushed lower down leaves its now straight-ahead entry on the stack).
    if (TrackingModeStack[0].BehaviourSource == behaviourSource)
    {
        TrackingModeStack[0].Reset(eHeadTrackingTarget_StraightAhead);
    }
    if (TrackingModeStack[1].BehaviourSource == behaviourSource)
    {
        TrackingModeStack[1].Reset(eHeadTrackingTarget_StraightAhead);
    }
    if (TrackingModeStack[2].BehaviourSource == behaviourSource)
    {
        TrackingModeStack[2].Reset(eHeadTrackingTarget_StraightAhead);
        PopHeadTrackingMode();
    }
}

/**
  \brief Resolves the current mode (or the debug override mode) into ResolvedTarget and takes the head's
         position as the point of interest; modes whose target is missing look straight ahead.
  \param dT      The frame time.
  \param params  The pedestrian's skater, navigation, orientation and animation data.
*/
// 0x82AF4088
void cLivingWorldHeadTracking::Update(float dT, const cLivingWorldHeadTracking::tHeadTrackingUpdateParams &params)
#line 77
{
    const tHeadTrackingTargetStackInfo &info = GetCurrentTrackingInfo();

    int trackingMode = kHeadTrackingTargetingOverrideMode;
    if (trackingMode == eHeadTrackingTarget_Count)
    {
        trackingMode = info.TrackingMode;
    }

    switch (trackingMode)
    {
    case eHeadTrackingTarget_SkaterCenterOfMass:
        if (params.Skater == NULL)
        {
            SetStraightAheadTarget(params);
            break;
        }
        ResolvedTarget = params.Skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass();
        break;

    case eHeadTrackingTarget_SkaterHead:
        if (params.Skater == NULL)
        {
            SetStraightAheadTarget(params);
            break;
        }
        ResolvedTarget = params.Skater->GetPhysOut()->GetSkeleton()->GetSkeletonHeadPos();
        break;

    case eHeadTrackingTarget_WanderDynamic:
        UpdateWanderDynamic(params);
        break;

    case eHeadTrackingTarget_Flee:
        UpdateFlee(dT, params, info);
        break;

    case eHeadTrackingTarget_LivingEntity:
        if (info.LivingEntity == NULL)
        {
            SetStraightAheadTarget(params);
            break;
        }
        ResolvedTarget = info.LivingEntity->GetHeadTrackingPointOfInterest();
        break;

    case eHeadTrackingTarget_BehaviourSource:
        if (info.BehaviourSource == NULL)
        {
            SetStraightAheadTarget(params);
            break;
        }
        ResolvedTarget = info.BehaviourSource->GetPosition();
        break;

    default:
        // SkaterDynamic, StraightAhead and NoHeadTracking.
        SetStraightAheadTarget(params);
        break;
    }

#line 167
    XCORE_ASSERT(params.AnimData != 0);
    HeadTrackingPointOfInterest = params.AnimData->GetSimLODBoneGlobal(tAnimData::eAnimBoneLookup_Head).GetW();

    if (kShowHeadTrackingTargetingMode)
    {
        Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
        debugOverlay.DrawText3D(params.Orientation.GetW() + params.Orientation.GetY() * 0.2f, 40.0f, xcore::tRGBA::kOrange,
                                "Head Tracking Mode (%s): %s", IsHeadTracking(params.AnimData->PedAnimData) ? "On" : "Off",
                                kHeadTrackingTargetName[trackingMode]);
    }
}

/**
  \brief Wander mode: looks at the navigation's interim path target while it is within 80 degrees of the
         pedestrian's heading, else straight ahead.
  \param params  The pedestrian's update parameters.
*/
// 0x82AEE228
void cLivingWorldHeadTracking::UpdateWanderDynamic(const cLivingWorldHeadTracking::tHeadTrackingUpdateParams &params)
#line 187
{
    const rw::math::vpu::Vector3 interimPathTarget = params.Nav->GetInterimPathTarget();
    const float bearingToTarget = LivingWorldOrientationOps::GetBearingToTarget(params.Orientation, interimPathTarget);
    if (fabsf(bearingToTarget) < 80.0f)
    {
        ResolvedTarget = params.Nav->GetInterimPathTarget();
    }
    else
    {
        SetStraightAheadTarget(params);
    }

    if (kShowHeadTrackingTargetingMode)
    {
        Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
        debugOverlay.DrawText3D(params.Orientation.GetW() + params.Orientation.GetY() * 0.1f, 40.0f, xcore::tRGBA::kOrange,
                                "BearingToTarget: %0.3f", bearingToTarget);
    }
}

/**
  \brief Flee mode: alternates between looking back over the shoulder and looking ahead, switching each time
         the mode's look-back time runs out.
  \param dT      The frame time.
  \param params  The pedestrian's update parameters.
  \param info    The flee mode entry (its FleeLookBackTimer is the time of each phase).
*/
// 0x82AEE408
void cLivingWorldHeadTracking::UpdateFlee(float dT, const cLivingWorldHeadTracking::tHeadTrackingUpdateParams &params, const cLivingWorldHeadTracking::tHeadTrackingTargetStackInfo &info)
#line 216
{
    if (FleeLookBackTime > 0.0f)
    {
        FleeLookBackTime -= dT;
    }
    else
    {
        FleeLookingBack = !FleeLookingBack;
        FleeLookBackTime = info.FleeLookBackTimer;

        if (FleeLookingBack)
        {
            // Head height above the root, one unit behind.
            ResolvedTarget = params.Orientation.GetW()
                           + params.Orientation.GetY() * params.AnimData->GetSimLODBone(tAnimData::eAnimBoneLookup_Head).GetW().GetY()
                           - params.Orientation.GetZ();
        }
        else
        {
            SetStraightAheadTarget(params);
        }
    }
}

/**
  \brief Whether the head is tracking: not in NoHeadTracking mode, enabled by the DoHeadTracking attribute,
         and either a mode is pushed or the animation's AI graph input flags it.
  \param animData  The pedestrian's animation data.
  \return          True when the head tracks.
*/
// 0x82AD4F08
bool cLivingWorldHeadTracking::IsHeadTracking(const Sk8::cPedAnimData &animData) const
#line 242
{
    if (GetCurrentTrackingInfo().TrackingMode == eHeadTrackingTarget_NoHeadTracking)
    {
        return false;
    }
    if (!HeadTrackingAttribInfo.DoHeadTracking())
    {
        return false;
    }
    if (StackLevel >= 0 || animData.GetAIGraphInput().LocomotionTurnComplete)
    {
        return true;
    }
    return false;
}

/**
  \brief Pushes a mode with no target (ignored when the stack is full).
  \param trackingMode  The mode.
*/
// 0x82AC7DE8
void cLivingWorldHeadTracking::PushHeadTrackingMode(cLivingWorldHeadTracking::eHeadTrackingTarget trackingMode)
#line 268
{
    if (StackLevel < kMaxTrackingStack - 1)
    {
        ++StackLevel;
        TrackingModeStack[StackLevel].Reset(trackingMode);
    }
}

/**
  \brief Pushes a look at another living entity (straight ahead when there is none).
  \param livingEntity  The entity to look at.
*/
// 0x82AC7E28
void cLivingWorldHeadTracking::PushLivingEntityTrackingMode(Sk8::ILivingEntity *livingEntity)
#line 277
{
    if (livingEntity != NULL)
    {
        if (StackLevel < kMaxTrackingStack - 1)
        {
            PushHeadTrackingMode(eHeadTrackingTarget_LivingEntity);
            TrackingModeStack[StackLevel].LivingEntity = livingEntity;
        }
    }
    else
    {
        PushHeadTrackingMode(eHeadTrackingTarget_StraightAhead);
    }
}

/**
  \brief Pushes a look at a behaviour source (straight ahead when there is none).
  \param behaviourSource  The behaviour source to look at.
*/
// 0x82AC7EC8
void cLivingWorldHeadTracking::PushBehaviourSourceTrackingMode(IBehaviourSource *behaviourSource)
#line 294
{
    if (behaviourSource != NULL)
    {
        if (StackLevel < kMaxTrackingStack - 1)
        {
            PushHeadTrackingMode(eHeadTrackingTarget_BehaviourSource);
            TrackingModeStack[StackLevel].BehaviourSource = behaviourSource;
        }
    }
    else
    {
        PushHeadTrackingMode(eHeadTrackingTarget_StraightAhead);
    }
}

/**
  \brief Pushes the flee mode.
  \param lookBackTime  Time of each look-back / look-ahead phase.
*/
// 0x82AC7F68
void cLivingWorldHeadTracking::PushFleeTrackingMode(float lookBackTime)
#line 310
{
    if (StackLevel < kMaxTrackingStack - 1)
    {
        PushHeadTrackingMode(eHeadTrackingTarget_Flee);
        TrackingModeStack[StackLevel].FleeLookBackTimer = lookBackTime;
    }
}

/**
  \brief Pops the top mode (nothing when the stack is empty).
*/
// 0x82AC7FC0
void cLivingWorldHeadTracking::PopHeadTrackingMode()
#line 321
{
    if (StackLevel <= -1)
    {
        StackLevel = -1;
    }
    else
    {
        --StackLevel;
    }
}

/**
  \brief Forgets a culled entity: pushed entries looking at it look straight ahead.
  \param livingEntity  The culled entity.
*/
// 0x82AC7FF0
void cLivingWorldHeadTracking::NotifyEntityCulled(Sk8::ILivingEntity *livingEntity)
#line 327
{
    for (int level = 0; level <= StackLevel; ++level)
    {
        if (TrackingModeStack[level].LivingEntity == livingEntity)
        {
            TrackingModeStack[level].Reset(eHeadTrackingTarget_StraightAhead);
        }
    }
}

/**
  \brief Looks straight ahead at head height: one unit ahead of the head above the root.
  \param params  The pedestrian's update parameters.
*/
// 0x82ADF680
void cLivingWorldHeadTracking::SetStraightAheadTarget(const cLivingWorldHeadTracking::tHeadTrackingUpdateParams &params)
#line 339
{
    ResolvedTarget = params.Orientation.GetW()
                   + params.Orientation.GetY() * params.AnimData->GetSimLODBone(tAnimData::eAnimBoneLookup_Head).GetW().GetY()
                   + params.Orientation.GetZ();
}

/**
  \brief The top pushed mode, or the base mode when none is pushed.
  \return  The current mode entry.
*/
// 0x82AC8050
const cLivingWorldHeadTracking::tHeadTrackingTargetStackInfo &cLivingWorldHeadTracking::GetCurrentTrackingInfo() const
#line 347
{
    if (StackLevel >= 0)
    {
        return TrackingModeStack[StackLevel];
    }
    return BaseTrackingMode;
}

} // namespace LivingWorld
} // namespace Sk8
