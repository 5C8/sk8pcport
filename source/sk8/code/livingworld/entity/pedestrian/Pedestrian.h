// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Pedestrian: the living world's walking characters (adults, business people, grannies, jocks, security, teens).

#ifndef LIVINGWORLD_ENTITY_PEDESTRIAN_PEDESTRIAN_H
#define LIVINGWORLD_ENTITY_PEDESTRIAN_PEDESTRIAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "pedstateout.h"
#include "ai/perception.h"
#include "interfaces/ianiminfo.h"
#include "interfaces/ianimoperation.h"
#include "interfaces/ianimremap.h"
#include "interfaces/ipedestrian.h"
#include "livingworld/entity/ilivingentity.h"
#include "livingworld/livingworldanimdata.h"
#include "livingworld/rain/rainpednaviterator.h"
#include "livingworld_ai/Navigation/fleetargetiterator.h"
#include "livingworld_ai/Navigation/generalnavmodifier.h"
#include "livingworld_ai/Navigation/pedestrianchasetargetiterator.h"
#include "livingworld_ai/Navigation/physicsnavigation.h"
#include "livingworld_ai/Navigation/randomdirectiontargetiterator.h"
#include "livingworld_ai/Navigation/securitychasetargetiterator.h"
#include "livingworld_ai/Navigation/skateravoidancenavmodifier.h"
#include "livingworld_ai/Navigation/vehicleavoidancenavmodifier.h"
#include "livingworld_ai/Navigation/vehiclefleetargetiterator.h"
#include "livingworld_ai/Navigation/waypointtargetiterator.h"
#include "livingworld_ai/pathogen/entitynavigation.h"
#include "livingworld_ai/pathogen/navrig.h"
#include "physics/icollidable.h"

namespace Anim {
namespace AnimTree {

class BlendPoseBuffer;

} // namespace AnimTree

struct HierarchyData;
class PlaybackData;

} // namespace Anim

namespace BehaviourGraph {

class TransferableBehaviour;

} // namespace BehaviourGraph

namespace ChallengeRuntime {

class cActivity;

} // namespace ChallengeRuntime

namespace Pathogen {

class NavRig;
struct NavTileHandle;
struct tMeshCell;

} // namespace Pathogen

namespace Sk8 {

class Actor;
class Waypoint;
namespace Debug {

class DebugOverlay;

} // namespace Debug

namespace LivingWorld {

class INavModifier;
class IntentGen;
class LiveDev;
class Navigation;
class cIntentGenPacket;
class cIntentGenPacketStage;
class cLivingWorldHeadTracking;
class cLivingWorldPostAdjust;
class cLivingWorldSpatialAdjust;
struct tPedestrianStateStorage;

} // namespace LivingWorld

class MotionGraph;
namespace Physics {

struct ContactInfo;

} // namespace Physics

class cPedAnimData;
struct tPedestrianAnimConstructInfo;

} // namespace Sk8

namespace rw {
namespace math {
namespace vpu {

class VecFloat;

} // namespace vpu
} // namespace math
} // namespace rw

namespace Sk8 {

/// Reference to a waypoint: the GUID of its waypoint group and its id in the group (0, 0: none).
struct tWaypointRef
{
    unsigned __int64 mWaypointGroupGUID;
    unsigned int mWaypointId;

    // 0x82B20CD8
    tWaypointRef()
        : mWaypointGroupGUID(0)
        , mWaypointId(0)
    {
    }
};

/// A living world pedestrian: a living entity with mesh and physics navigation, intents, animation
/// data (motion graph, sim LOD pose), head tracking, post and spatial adjustment, perception of the
/// skater, nav modifiers (own, skater and vehicle avoidance) and target iterators (road network, flee,
/// chase, waypoints, random direction). Security pedestrians chase and take down the skater.
class Pedestrian : public ILivingEntity, public ICollidable, public Anim::IAnimInfo, public Anim::IAnimRemap, public Anim::IAnimOperation, public IPedestrian
{
public:
    /// Take-down directions and types (push, check, dive) security uses on the skater, the pedestrian
    /// types (one entity category attribute key each), chase formations, collision handling types and
    /// the nav modifier slots.
    enum eTakeDownDir
    {
        eTakeDownDir_None = 0,
        eTakeDownDir_Left = 1,
        eTakeDownDir_Right = 2,
        eTakeDownDir_Front = 3,
    };

    enum eTakeDownType
    {
        eTakeDownType_PushFront = 0,
        eTakeDownType_PushLeft = 1,
        eTakeDownType_PushRight = 2,
        eTakeDownType_CheckLeft = 3,
        eTakeDownType_CheckRight = 4,
        eTakeDownType_DiveFront = 5,
        eTakeDownType_DiveFront_Catchall = 6,
        eTakeDownType_NOTAKEDOWN = 7,
        eTakeDownType_NUMTAKEDOWNTYPES = 8,
    };

    /// One take-down type's data (sTakeDownData): direction, attribute name, timing, reach, whether it
    /// is a dive, and its debug name.
    struct tTakeDown_Data
    {
        Pedestrian::eTakeDownDir direction;
        Util::FastString<30> attrib;
        float time;
        float distance;
        bool dive;
        const char *szDebugString;


    };

    enum ePedType
    {
        ePedType_Adult = 0,
        ePedType_BusinessPerson = 1,
        ePedType_Granny = 2,
        ePedType_Jock = 3,
        ePedType_Security = 4,
        ePedType_Teen = 5,
        ePedType_NUM = 6,
    };

    enum eChaseMode
    {
        eChaseMode_Lead = 0,
        eChaseMode_FlankLeft = 1,
        eChaseMode_FlankRight = 2,
        eChaseMode_NONE = 3,
    };

    enum eCollisionType
    {
        eCollisionType_Ignore = 0,
        eCollisionType_AdjustPos_World = 1,
        eCollisionType_AdjustPos_Vehicle = 2,
        eCollisionType_Light = 3,
        eCollisionType_Full = 4,
    };

    enum
    {
        ePedestrianNavModifier = 0,
        eSkaterAvoidanceNavModifer = 1,
        eVehicleAvoidanceNavModifer = 2,
        eMaxNavModifiers = 3,
    };

    /// Live development data: the name of the animation playing.
    struct tPedestrianLiveDevData
    {
        char mCurrentAnimationName[37];
    };

    static unsigned __int64 sPedTypeEntityCategoryAttribKey[6];
    static const Pedestrian::tTakeDown_Data sTakeDownData[8];
private:
    friend class LivingWorld::LiveDev;     // SendMsg_AnimStateUpdate reads mLiveDevData directly

    Pathogen::EntityNavigation mMeshNavigation;
    LivingWorld::PhysicsNavigation mPhysicsNavigation;
    LivingWorld::Navigation *mpNavigation;
    LivingWorld::IntentGen *mpIntent;
    LivingWorld::tAnimData *mpAnimData;
    LivingWorld::tPedestrianStateStorage *mpAIStateStorage;
    LivingWorld::cLivingWorldHeadTracking *mpHeadTracking;
    LivingWorld::cLivingWorldPostAdjust *mpPostAdjust;
    LivingWorld::cLivingWorldSpatialAdjust *mpSpatialAdjust;
    Pathogen::NavRig *mpNavRig;
    PedStateOut mPedStateOut;
    tPedSkaterCollisionInfo mPedCollisionInfo;
    AI::Perception mPerception;
    LivingWorld::INavModifier *mNavModifier[3];
    LivingWorld::GeneralNavModifier mPedestrianNavModifier;
    LivingWorld::SkaterAvoidanceNavModifier mSkaterAvoidanceNavModifier;
    LivingWorld::VehicleAvoidanceNavModifier mVehicleAvoidanceNavModifier;
    LivingWorld::RAIN::RAINPedestrianTarget mRainPedestrianTarget;
    LivingWorld::FleeTargetIterator mFleeTargetIterator;
    LivingWorld::PedestrianChaseTargetIterator mPedestrianChaseTargetIterator;
    LivingWorld::SecurityChaseTargetIterator mSecurityChaseTargetIterator;
    LivingWorld::WaypointTargetIterator mWaypointTargetIterator;
    LivingWorld::RandomDirectionTargetIterator mRandomDirectionIterator;
    LivingWorld::VehicleFleeTargetIterator mVehicleFleeTargetIterator;
    unsigned __int64 mEntityCategoryKey;
    const ChallengeRuntime::cActivity *mChallengeOwner;
    tWaypointRef mWaypointRef;
    Pedestrian::tPedestrianLiveDevData mLiveDevData;
    bool mbHasCellPhone;
    bool mbIsNavigating;
    bool mbIsSlideable;
    bool mbSmoothingEnabled;
    bool mbAllowNavRigOverrides;

public:
    Pedestrian(unsigned __int64 entityKey, unsigned __int64 modelKey, const tPedestrianAnimConstructInfo &info);

    virtual ~Pedestrian();

    virtual void Reset();

    virtual void Reload();

    virtual bool OnLOSimFrameRateSwitch(LivingWorld::eLOSimType fromType, LivingWorld::eLOSimType toType);

    virtual void Hack_ForcePositionToGroundPlane();

    virtual void UpdateTargetTransform(const float dT);

    virtual void PreStateGraphUpdate(const float dT);

    virtual void PostStateGraphUpdate();

    virtual void PreNavigationUpdate();

    virtual void PostNavigationUpdate();

    virtual void TransformNavRig();

    virtual void ValidateNavRigAgainstPath();

    virtual void ValidateNavRigAgainstPhysics();

    virtual void ValidateNavRigAgainstEntities();

    virtual void ValidateNavRigAgainstVehicles();

    virtual void RegisterNavRig_BeginAddToBatch();

    virtual void ReceiveNavRigLineTestBatch();

    virtual void RegisterNavRig_EndAddToBatch();

    virtual void OrientNavRigToWorldTopology();

    virtual void InitModels(assman::cAssetID recipeID);

    virtual void CreateLivingWorldCollision();

    virtual void FillWorldCollisionPartTargetTransforms(eastl::fixed_vector<rw::math::vpu::Matrix44Affine,4,0,eastl::allocator> &partTransforms);

    virtual void FillSkaterCollisionPartTargetTransforms(eastl::fixed_vector<rw::math::vpu::Matrix44Affine,4,0,eastl::allocator> &partTransforms);

    virtual void AddTestsToBatch(LivingWorld::tLineTestBatchEntry *batchEntry, unsigned int &batchIdx, unsigned int eMaxLineTestBatchSize);

    virtual void UpdateIntent();

    virtual unsigned int GetMaxAStarDepth();

    virtual bool OnEntityCollision(const Physics::ContactInfo &contactInfo);

    virtual void OnPathingFailure(const rw::math::vpu::Vector3 &currentHeading);

    virtual bool IsOnRoadNetwork() const;

    virtual Pedestrian::eCollisionType DetermineOverallCollisionType(const Physics::ContactInfo &contactInfo);

    void NotifyEntityCulled(ILivingEntity *entity);

    virtual bool CanSetBehaviourPlugin(::BehaviourGraph::TransferableBehaviour *pBehaviour);

    virtual void DebugDraw_PedTargets();

    virtual void FullFPSDebugDraw();

    // 0x82B4EE80
    // Final overrider of Entity's and IPedestrian's GetPosition: the living entity's position.
    virtual rw::math::vpu::Vector3 GetPosition() const
    {
        return ILivingEntity::GetPosition();
    }

    // 0x82B4EC10
    virtual LivingWorld::Navigation *GetNavigation() const
    {
        return mpNavigation;
    }

    virtual void SuggestNextIntent(LivingWorld::cIntentGenPacket *packet);

    virtual void SuggestNextIntent(const char *intentName);

    virtual void SuggestNextIntent(Util::FastString<30> intentName);

    virtual void ClearAllIntents();

    virtual const LivingWorld::cIntentGenPacketStage &GetActiveGenPacket() const;

    bool IsPacketComplete(const LivingWorld::cIntentGenPacket &packet) const;

    void StartLocomotionTransition();

    void CompleteLocomotionTransition();

    void CompleteLocomotionTurn();

    bool ChaseSkaterTargetAvailable(const Actor *pSkater, const rw::math::vpu::VecFloat &time, const rw::math::vpu::VecFloat &distance, rw::math::vpu::Vector3 &bestTarget, Debug::DebugOverlay *pDebugOverlay) const;

    Pedestrian::eTakeDownType DetermineTakeDownType(const Actor *pSkater, Debug::DebugOverlay *pDebugOverlay) const;

    void SetChaseMode(Pedestrian::eChaseMode mode);

    Pedestrian::eChaseMode GetChaseMode();

    virtual void SetChasingSkater(bool bChasingSkater);

    virtual bool IsChasingSkater() const;

    virtual void SetTakedownStatus(LivingWorld::eTakedownStatus status);

    virtual LivingWorld::eTakedownStatus GetTakedownStatus() const;

    virtual void SwitchTargetingMode(LivingWorld::ITargetIterator::eTargetingModeType type);

    virtual void SwitchNavigationMode(LivingWorld::INavigation::eNavigationType type);

    // 0x82B4EC20
    virtual const PedStateOut &GetStateOut() const
    {
        return mPedStateOut;
    }

    // 0x82B4EC30
    virtual void SetAudioState(Audio::ePedestrianAudioState state)
    {
        mPedStateOut.eState = state;
    }

    // 0x82B4EC40
    virtual void SetDidCollideWithPlayer(bool value)
    {
        mPedStateOut.mbWasPlayerCollision = value;
    }

    virtual void ForceUnRegisterOfPlugin();

    virtual void NotifyOfWaypointDeRegister(__int64);

    // 0x82AC8438
    cPedAnimData &GetPedAnimData()
    {
        return mpAnimData->PedAnimData;
    }

    // 0x82B20CF0
    const cPedAnimData &GetPedAnimData() const
    {
        return mpAnimData->PedAnimData;
    }

    const LivingWorld::tAnimData &GetAnimData() const;

    // The asserts of the accessors below report their lines of the original header (#line).
    // 0x82AC8448
#line 300
    LivingWorld::tAnimData &GetAnimData()
    {
        XCORE_ASSERT(mpAnimData);
        return *mpAnimData;
    }

    // 0x82B20D00
    void SetPedCollisionInfo(ePedCollisionForce force, ePedCollisionDirection direction)
    {
        mPedCollisionInfo.Force = force;
        mPedCollisionInfo.CollisionDirection = direction;
    }

    // 0x82B20D10
    const tPedSkaterCollisionInfo &GetPedCollisionInfo() const
    {
        return mPedCollisionInfo;
    }

    // 0x82AC84B8
    void ClearCurrentWaypoint()
    {
        mWaypointRef.mWaypointId = 0;
        mWaypointRef.mWaypointGroupGUID = 0;
    }

    void SetCurrentWaypoint(Waypoint &waypoint);

    Waypoint *GetCurrentWaypoint() const;

    // 0x82AC84D0
#line 309
    LivingWorld::cLivingWorldPostAdjust &GetLivingWorldPostAdjust()
    {
        XCORE_ASSERT(mpPostAdjust != 0);
        return *mpPostAdjust;
    }

    // 0x82E8D5A0
#line 310
    const LivingWorld::cLivingWorldPostAdjust &GetLivingWorldPostAdjust() const
    {
        XCORE_ASSERT(mpPostAdjust != 0);
        return *mpPostAdjust;
    }

    // 0x82AC8540
#line 312
    LivingWorld::cLivingWorldHeadTracking &GetHeadTargeting()
    {
        XCORE_ASSERT(mpHeadTracking != 0);
        return *mpHeadTracking;
    }

    // 0x82B20D20
#line 313
    const LivingWorld::cLivingWorldHeadTracking &GetHeadTargeting() const
    {
        XCORE_ASSERT(mpHeadTracking != 0);
        return *mpHeadTracking;
    }

    // 0x82B745F8
#line 315
    LivingWorld::cLivingWorldSpatialAdjust &GetSpatialAdjust()
    {
        XCORE_ASSERT(mpSpatialAdjust != 0);
        return *mpSpatialAdjust;
    }

    const LivingWorld::cLivingWorldSpatialAdjust &GetSpatialAdjust() const;

    virtual const rw::math::vpu::Vector3 &GetHeadTrackingPointOfInterest() const;

    virtual void EvaluateNavModifiers();

    // 0x82B4EC50
    virtual unsigned int GetNumNavModifiers() const
    {
        return eMaxNavModifiers;
    }

    // 0x82B4EC60
#line 322
    virtual LivingWorld::INavModifier &GetNavModifier(unsigned int id)
    {
        XCORE_ASSERT(id<eMaxNavModifiers);
        return *mNavModifier[id];
    }

    // 0x82B4ECE0
#line 323
    virtual const LivingWorld::INavModifier &GetNavModifier(unsigned int id) const
    {
        XCORE_ASSERT(id<eMaxNavModifiers);
        return *mNavModifier[id];
    }

    // 0x82B4ED60
    virtual LivingWorld::INavigation *GetNavObject() const
    {
        return mpNavigation;
    }

    // 0x82B73A08
    const ChallengeRuntime::cActivity *GetChallengeOwner() const
    {
        return mChallengeOwner;
    }

    // 0x829B2DF8
    void SetChallengeOwner(const ChallengeRuntime::cActivity *activity)
    {
        mChallengeOwner = activity;
    }

    virtual void UpdateAnimationData(float dT);

    // 0x82B770F0
    bool IsStopped() const
    {
        return mPedStateOut.bIsStopped;
    }

    void SetIsStopped(bool);

    // 0x82B4ED70
    virtual unsigned int GetTurnMask() const
    {
        return 255;
    }

private:
    void DoReverseAttribCategoryLookup();

public:
    // 0x82B4ED80
    virtual bool IsChaseGlueActive() const
    {
        return false;
    }

    virtual void ReleaseNavMeshTile(Pathogen::NavTileHandle *pHandle);

    // 0x82B4ED90
    virtual Pathogen::tMeshCell &GetPathogenCell()
    {
        return mpNavRig->GetPathogenCell();
    }

    // 0x82B4EDA0
    virtual const Pathogen::tMeshCell &GetPathogenCell() const
    {
        return mpNavRig->GetPathogenCell();
    }

    virtual void SetPathogenCell(Pathogen::tMeshCell &cell);

    virtual void UpdateState(const float dT);

    bool IsPedCategory(Pedestrian::ePedType category);

    // 0x82B73A18
    unsigned __int64 GetPedCategory() const
    {
        return mEntityCategoryKey;
    }

    bool CanRecognizePlayer() const;

    virtual void AnimDebugDraw();

    virtual void SetAnimFrameOffset(float frameOffset);

    virtual Attrib::Attribute GetAnimInfoAttribute(unsigned __int64 key) const;

    virtual float GetAnimInfoWithSpecialTags(unsigned __int64) const;

    virtual void PlayAnim(const Util::FastString<36> &animName);

    virtual void SequenceAnim(const Util::FastString<36> &animName);

    virtual void TransitionBlendAnim(const Util::FastString<36> &animName);

    virtual void PlayChannelAnim(const Util::FastString<36> &animName);

    virtual void SetCycleSwappingPercentage(float cycleSwapping);

    virtual float GetCycleSwappingPercentage();

private:
    void PlayMissingChannelAnimation(const Util::FastString<36> &channelAnim);

public:
    void AnimUpdate(const float dT, unsigned int activeMotionGraphPool);

private:
    void BuildAnimTree(const float dT, unsigned int activeMotionGraphPool);

public:
    void SetUpFullSkelAnimation(const Anim::PlaybackData *pbd, bool updateOldTime);

    void SetUpSimLODAnimation(const Anim::PlaybackData *pbd, bool updateOldTime);

    void EvalBlendPoseBuffer();

    const rw::math::vpu::Matrix44Affine *GetSimLODPoseBuffer() const;

    // 0x82AC85B0
    rw::math::vpu::Matrix44Affine *GetSimLODPoseBuffer()
    {
        return mpAnimData->SimLODPoseBuffer;
    }

    // 0x82B20D90
    const rw::math::vpu::Matrix44Affine &GetSimLODBoneGlobal(LivingWorld::tAnimData::eAnimBoneLookup bone) const
    {
        return mpAnimData->SimLODBoneGlobal[bone];
    }

    // 0x82E8D610
    bool HasValidBlendPoseBuffer() const
    {
        return mpAnimData->ValidBlendPoseBuffer;
    }

    // 0x82E8D620
    const Anim::AnimTree::BlendPoseBuffer &GetBlendPoseBuffer() const
    {
        return mpAnimData->PedestrianAnim.GetBlendPoseBuffer();
    }

    // 0x82B4EDB0
    virtual const AI::Perception *GetPerception() const
    {
        return &mPerception;
    }

    // 0x82B4EDC0
    virtual AI::Perception *GetPerception()
    {
        return &mPerception;
    }

    // 0x82B76198
    bool HasCellPhone()
    {
        return mbHasCellPhone;
    }

    // 0x82B20DB0
    bool IsSlideable()
    {
        return mbIsSlideable;
    }

    // 0x82B73A28
    void SetIsSlideable(bool sideable)
    {
        mbIsSlideable = sideable;
    }

    virtual void MSG_collisionnearby(ILivingEntity *collidedEntity, ePedCollisionForce force);

    // 0x82B4EDD0
    virtual const Pathogen::NavRig *GetNavRig() const
    {
        return mpNavRig;
    }

    // 0x82B20DC0
    bool IsNavigating() const
    {
        return mbIsNavigating;
    }

    // 0x82B20DD0
    void SetIsNavigating(bool bIsNavigating)
    {
        mbIsNavigating = bIsNavigating;
    }

    // 0x82B78F30
    const LivingWorld::RAIN::RAINPedestrianTarget &GetRoadNetworkTargetIterator() const
    {
        return mRainPedestrianTarget;
    }

    // 0x82B76B08
    LivingWorld::RAIN::RAINPedestrianTarget &GetRoadNetworkTargetIterator()
    {
        return mRainPedestrianTarget;
    }

protected:
    // 0x82B4EDE0
    virtual Pathogen::NavRig *GetNavRig()
    {
        return mpNavRig;
    }

    // 0x82B4EDF0
    virtual LivingWorld::WaypointTargetIterator &GetWaypointIterator()
    {
        return mWaypointTargetIterator;
    }

public:
    void SetOffsetTime(float);

    float GetOffsetTime() const;

    virtual float GetMaxTurnRadius() const;

    virtual void OnOverThresholdTurnRequired();

    virtual void RemapAnim(const char *originalAnimName, Util::FastString<36> &remappedAnim);

    // 0x82B20DE0
    MotionGraph &GetMotionGraph()
    {
        return mpAnimData->PedMotionGraph;
    }

    // 0x829B2E08
    LivingWorld::tPedestrianStateStorage &GetAIStateStorage()
    {
        return *mpAIStateStorage;
    }

    // 0x82B20DF0
    LivingWorld::tPedestrianStateStorage &GetAIStateStorage() const
    {
        return *mpAIStateStorage;
    }

    Pedestrian *GetPathingSlaveTail();

    void ClearPathingMasterSlaveChain();

    // 0x82B20E00
    const Pathogen::EntityNavigation &GetMeshNavigation() const
    {
        return mMeshNavigation;
    }

    // 0x82B76E00
    void EnableSmoothing(bool enabled)
    {
        mbSmoothingEnabled = enabled;
    }

    // 0x82B73A38
    bool IsSmoothingEnabled() const
    {
        return mbSmoothingEnabled;
    }

    // 0x82B76E10
    void EnableNavRigOverrides(bool enabled)
    {
        mbAllowNavRigOverrides = enabled;
    }

    // 0x82B4EE00
    virtual bool IsNavRigOverrideEnabled() const
    {
        return mbAllowNavRigOverrides;
    }
};

void ToggleDisplayPedestrianEntityIds();

void DebugDrawSkeleton(const rw::math::vpu::Matrix44Affine &transform, rw::math::vpu::Matrix44Affine *posebuffer, const Anim::HierarchyData *hir);

} // namespace Sk8

#endif // LIVINGWORLD_ENTITY_PEDESTRIAN_PEDESTRIAN_H
