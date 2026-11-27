// (c) Electronic Arts. All Rights Reserved.
/// \file
/// State graph behaviour "PedestrianColliding": a pedestrian's reaction to being hit (stagger or knockdown,
/// recovery, getting up), registered with the behaviour factory.
#include "challenge/sk8challengesystem.h"
#include "command/commanddata.h"
#include "generated/attribsys/classes/livingworld_entity_animation.h"
#include "generated/eventsys/messages/cmsgsecurityknockeddown.h"
#include "interfaces/ianimatable.h"
#include "interfaces/inavigation.h"
#include "interfaces/ipedestrian.h"
#include "interfaces/isecurityguard.h"
#include "juice/juicehookmanager.h"
#include "livingworld/collision/livingworldcollision.h"
#include "livingworld/entity/pedestrian/anim/pedestriananimdata.h"
#include "livingworld/entity/pedestrian/Pedestrian.h"
#include "livingworld/headtracking/livingworldheadtracking.h"
#include "livingworld/livingworldmanager.h"
#include "livingworld/spatialadjust/livingworldspatialadjust.h"
#include "livingworld_ai/intent/intentgenpacket.h"
#include "livingworld_ai/Navigation/inavmodifier.h"
#include "livingworld_ai/state/pedestrianaistate.h"
#include "scaffold/util/singletonholder.h"
#include "sim/sim.h"
#include "state/statebehaviour.h"
#include "state/statecontext.h"
#include "state/statefactory.h"
#include "state/statehierarchicalcontroller.h"
#include "state/StateState.h"

/// Anim intent naming the side a pedestrian was hit from, indexed by Sk8::ePedCollisionDirection.
static const char *kPedCollisionIntentName[4] = { "FromFront", "FromBack", "FromLeft", "FromRight" };
/// Anim intent naming how hard a pedestrian was hit, indexed by Sk8::ePedCollisionForce.
static const char *kPedCollisionForceName[2] = { "Knockdown", "Standing" };

namespace Sk8 {
namespace Behaviours {

typedef SingletonHolder<Juice::HookManager::JuiceHookManager, DynamicMemorySingletonTypeTraits<Juice::HookManager::JuiceHookManager> > TheJuiceHookManager;

// The class is defined here with its members in the class body (the linker map flags them inline; no header
// of the original declares it).

/// Behaviour "PedestrianColliding" of a pedestrian that is hit: broadcasts the collision to the pedestrians
/// within mCollisionBroadcastRadius, plays the stagger or knockdown intents, then steps through the standing,
/// knockdown falling and recovering collision states (tCollidingData keeps the timers and the intent packet)
/// and picks how the pedestrian gets up.
class PedestrianColliding : public StateGraph::Behaviour
{
public:
    /// Stages of the collision reaction.
    enum eCollisionState
    {
        eCollisionState_Standing = 0,
        eCollisionState_KnockdownFalling = 1,
        eCollisionState_Recovering = 2,
        eCollisionState_Complete = 3,
    };

    /// Pose of the pedestrian when the recovery starts (how it gets up).
    enum eGetupCollisionPoint
    {
        eGetupCollisionPoint_LyingDown = 0,
        eGetupCollisionPoint_Crouched = 1,
        eGetupCollisionPoint_Standing = 2,
        eGetupCollisionPoint_Transitioning = 3,
    };

    /// Per-pedestrian data of the behaviour: recovery timer, collision state, the collision intent packet,
    /// the packet stage the getup intents go into, recovery attempts and getup direction.
    class tCollidingData : public StateGraph::Instance
    {
    public:
        float RecoveryTimer;
        PedestrianColliding::eCollisionState State;
        Sk8::LivingWorld::cIntentGenPacket CollisionPacket;
        int RecoverCollisionStageNumber;
        int RecoveryAttempts;
        Sk8::ePedCollisionDirection GetupDirection;
        bool DisabledNavModifier;

        // 0x82BC2358
#line 77
        tCollidingData() : RecoveryTimer(1.0f), State(eCollisionState_Standing), CollisionPacket(false), RecoverCollisionStageNumber(0), RecoveryAttempts(0), GetupDirection(ePedCollisionDirection_FromFront), DisabledNavModifier(false) {}
    };

private:
    float mCollisionBroadcastRadius;
    float mWarnChance;

public:
    /**
      \brief Reads the behaviour's attributes.
      \param parent  The state the behaviour belongs to.
      \param attr    Attributes: warnChance (default 0.7), broadcastradius (default 20).
    */
    // 0x82B74188
#line 92
    PedestrianColliding(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mCollisionBroadcastRadius(20.0f)
    {
        mWarnChance = attr.GetFloat("warnChance", 0.7f);
        if (attr.HasAttribute("broadcastradius"))
            mCollisionBroadcastRadius = attr.GetFloat("broadcastradius");
    }

    // 0x82BC24F8
#line 101
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new tCollidingData;
    }

    /**
      \brief Tells the pedestrians around the colliding entity that it was hit.
      \param context  The colliding entity's state graph context.
      \param force    How hard it was hit.
    */
    // 0x82B94638
#line 106
    void BroadcastCollisionEvent(StateGraph::Context &context, Sk8::ePedCollisionForce force) const
    {
        enum { kMaxNearbyPedestrians = 10 };

        ILivingEntity *entity = static_cast<ILivingEntity *>(context.GetEntity());
        unsigned int numPedestrians = 0;
        rw::math::vpu::Vector2 position = entity->GetPositionXZ();
        ILivingEntity *pedestrians[kMaxNearbyPedestrians];
        float distances[kMaxNearbyPedestrians];

        TheSimulation::Get().GetLivingWorldManager().GetPedestriansWithinRange(position, mCollisionBroadcastRadius, kMaxNearbyPedestrians, pedestrians, distances, numPedestrians);

        for (unsigned int i = 0; i < numPedestrians; ++i)
        {
            if (pedestrians[i] != entity)
                pedestrians[i]->MSG_collisionnearby(entity, force);
        }
    }

    /**
      \brief Starts the collision: counts it in the AI state (with a chance to warn when an actor hit the
             pedestrian), disables skater avoidance, reports a knocked down security guard, queues the stagger or
             knockdown intents, broadcasts the collision and switches the pedestrian to physics navigation.
      \param context  The pedestrian's state graph context.
    */
    // 0x82BC2598
#line 126
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        XCORE_ASSERT(pedestrian != 0);
        LivingWorld::cLivingWorldCollision *collisionObject = pedestrian->GetLivingWorldCollision();
        XCORE_ASSERT(collisionObject != 0);
        tCollidingData *data = context.GetInstance<tCollidingData>();
        XCORE_ASSERT(data != 0);

        LivingWorld::tPedestrianStateStorage &storage = pedestrian->GetAIStateStorage();
        if (storage.mEntityCollisionData.mbHasCollided)
        {
            bool collidedWithPlayer = false;
            if (storage.mEntityCollisionData.mbColliderIsActor)
            {
                if (mWarnChance >= LivingWorld::Manager::LWRand())
                {
                    storage.mShouldWarn = true;
                    ++storage.mWarnState.mOffensiveActionCount;
                }

                ++storage.mCollisionCount;
                if (storage.mEntityCollisionData.mbColliderIsLocalPlayer)
                    collidedWithPlayer = true;
            }

            pedestrian->SetDidCollideWithPlayer(collidedWithPlayer);
        }

        // Skater avoidance is off while colliding; End turns it back on.
        LivingWorld::INavModifier &skaterAvoidance = pedestrian->GetNavModifier(Pedestrian::eSkaterAvoidanceNavModifer);
        if (skaterAvoidance.IsEnabled())
        {
            skaterAvoidance.SetEnabled(false);
            data->DisabledNavModifier = true;
        }

        if (UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()) != NULL)
        {
            cMsgSecurityKnockedDown msg(pedestrian->GetID());
            TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
        }

        const tPedSkaterCollisionInfo &collisionInfo = pedestrian->GetPedCollisionInfo();
        {
            LivingWorld::cIntentGenPacketStage stage("Collision");
            stage.SetRotateToTarget(false);
            stage.AddAnimIntent(kPedCollisionForceName[collisionInfo.Force]);
            stage.AddAnimIntent(kPedCollisionIntentName[collisionInfo.CollisionDirection]);
            data->CollisionPacket.AddPacketStage(stage);
        }

        BroadcastCollisionEvent(context, collisionInfo.Force);

        switch (collisionInfo.Force)
        {
            case ePedCollisionForce_Knockdown:
            {
                const Attrib::Gen::livingworld_entity_animation &animData = pedestrian->GetPedAnimData().GetEntityAnimationData();
                data->RecoveryTimer = animData.WipeoutAttemptRecoveryTime();
                data->State = eCollisionState_KnockdownFalling;
                data->GetupDirection = collisionInfo.CollisionDirection;

                {
                    LivingWorld::cIntentGenPacketStage recoverStage("Collision");
                    recoverStage.AddAnimIntent("Recover");
                    recoverStage.SetRotateToTarget(false);
                    data->CollisionPacket.AddPacketStage(recoverStage);
                }

                {
                    // Empty stage: UpdateRecoveringCollisionState fills in the getup intents.
                    LivingWorld::cIntentGenPacketStage getupStage("Collision");
                    getupStage.SetRotateToTarget(false);
                    data->RecoverCollisionStageNumber = data->CollisionPacket.AddPacketStage(getupStage);
                }

                pedestrian->GetSpatialAdjust().SetUpShiftVal(pedestrian->GetPedAnimData().GetEntityAnimationData().CollisionKnockdownOffset());
                pedestrian->GetHeadTargeting().PushHeadTrackingMode(LivingWorld::cLivingWorldHeadTracking::eHeadTrackingTarget_NoHeadTracking);
                break;
            }

            case ePedCollisionForce_Standing:
                data->State = eCollisionState_Standing;
                pedestrian->GetHeadTargeting().PushHeadTrackingMode(LivingWorld::cLivingWorldHeadTracking::eHeadTrackingTarget_SkaterCenterOfMass);
                break;

            default:
#line 229
                XCORE_ASSERT_MSG(false, "Invalid collision force type");
                pedestrian->GetHeadTargeting().PushHeadTrackingMode(LivingWorld::cLivingWorldHeadTracking::eHeadTrackingTarget_NoHeadTracking);
                break;
        }

        pedestrian->SuggestNextIntent(&data->CollisionPacket);
        collisionObject->SetColliding(true);
        pedestrian->SwitchNavigationMode(LivingWorld::INavigation::eNavigationType_Physics);
        TheJuiceHookManager::Get().PedestrianCollision(collisionInfo.Force, pedestrian->GetPosition());
    }

    /**
      \brief Runs the update of the current collision state.
      \param context  The pedestrian's state graph context.
    */
    // 0x82BD77F8
#line 248
    virtual void Update(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        XCORE_ASSERT(pedestrian != 0);
        LivingWorld::cLivingWorldCollision *collisionObject = pedestrian->GetLivingWorldCollision();
        XCORE_ASSERT(collisionObject != 0);
        tCollidingData *data = context.GetInstance<tCollidingData>();
        XCORE_ASSERT(data != 0);

        switch (data->State)
        {
            case eCollisionState_Standing:
                UpdateStandingCollisionState(context.GetController()->GetDeltaTime(), pedestrian, collisionObject, data);
                break;

            case eCollisionState_KnockdownFalling:
                UpdateKnockdownFallingCollisionState(context.GetController()->GetDeltaTime(), pedestrian, collisionObject, data);
                break;

            case eCollisionState_Recovering:
                UpdateRecoveringCollisionState(context.GetController()->GetDeltaTime(), pedestrian, collisionObject, data);
                break;

            default:
#line 277
                XCORE_ASSERT_MSG(false, "Invalid Pedestrian Collision State\n");
                break;
        }
    }

    /**
      \brief Standing (stagger) collision: complete once the collision intent packet has played.
      \param dT               Frame time (unused).
      \param pedestrian       The pedestrian.
      \param collisionObject  Its living world collision.
      \param data             The behaviour's data.
    */
    // 0x82B74678
#line 283
    void UpdateStandingCollisionState(float dT, Sk8::Pedestrian *pedestrian, Sk8::LivingWorld::cLivingWorldCollision *collisionObject, PedestrianColliding::tCollidingData *data) const
    {
        collisionObject->SetRequiredToBeginColliding(false);
        if (pedestrian->IsPacketComplete(data->CollisionPacket))
        {
            collisionObject->SetColliding(false);
            data->State = eCollisionState_Complete;
        }
    }

    /**
      \brief Knocked down: holds the first packet stage until the recovery timer runs out, then starts
             recovering, unless the pedestrian is hit again (the timer restarts) and recovery is not forced.
      \param dT               Frame time.
      \param pedestrian       The pedestrian.
      \param collisionObject  Its living world collision.
      \param data             The behaviour's data.
    */
    // 0x82B746D8
#line 293
    void UpdateKnockdownFallingCollisionState(float dT, Sk8::Pedestrian *pedestrian, Sk8::LivingWorld::cLivingWorldCollision *collisionObject, PedestrianColliding::tCollidingData *data) const
    {
        data->RecoveryTimer -= dT;
        if (data->RecoveryTimer < 0.0f)
        {
            if (collisionObject->IsRequiredToBeginColliding() && !collisionObject->IsForcedToRecover())
            {
                // Hit again while down: stay down for another recovery time.
                collisionObject->SetRequiredToBeginColliding(false);
                data->RecoveryTimer = pedestrian->GetPedAnimData().GetEntityAnimationData().WipeoutAttemptRecoveryTime();
                ++data->RecoveryAttempts;
            }
            else
            {
                data->State = eCollisionState_Recovering;
                data->CollisionPacket.IncrementStageNumber();
                pedestrian->GetSpatialAdjust().SetUpShiftVal(0.0f);
                ++data->RecoveryAttempts;
            }
        }
        else if (data->CollisionPacket.GetActiveStageNumber() != 0)
        {
            data->CollisionPacket.SetActiveStageNumber(0);
        }

        collisionObject->SetNumRecoveryAttempts(data->RecoveryAttempts);
        collisionObject->ForceToRecover(false);
    }

    /**
      \brief Recovering: when hit again, fills the getup stage with the intents of the pose the pedestrian
             is in and goes back to knockdown falling; otherwise complete once the packet has played.
      \param dT               Frame time (unused).
      \param pedestrian       The pedestrian.
      \param collisionObject  Its living world collision.
      \param data             The behaviour's data.
    */
    // 0x82BC2C50
#line 329
    void UpdateRecoveringCollisionState(float dT, Sk8::Pedestrian *pedestrian, Sk8::LivingWorld::cLivingWorldCollision *collisionObject, PedestrianColliding::tCollidingData *data) const
    {
        if (collisionObject->IsRequiredToBeginColliding() == true)
        {
            eGetupCollisionPoint getupPoint = DetermineGetupCollisionType(pedestrian, data);
            LivingWorld::cIntentGenPacketStage &getupStage = data->CollisionPacket.GetPacketStage(data->RecoverCollisionStageNumber);
            getupStage.ClearAnimIntents();
            getupStage.AddAnimIntent("Collision");
            getupStage.AddAnimIntent("RecoveryCollision");
            const tPedSkaterCollisionInfo &collisionInfo = pedestrian->GetPedCollisionInfo();

            switch (getupPoint)
            {
                case eGetupCollisionPoint_LyingDown:
                    getupStage.AddAnimIntent("LyingDown");
                    getupStage.AddAnimIntent(kPedCollisionIntentName[data->GetupDirection]);
                    break;

                case eGetupCollisionPoint_Crouched:
                    getupStage.AddAnimIntent("Crouched");
                    getupStage.AddAnimIntent(kPedCollisionIntentName[collisionInfo.CollisionDirection]);
                    data->GetupDirection = collisionInfo.CollisionDirection;
                    data->RecoveryAttempts = 0;
                    break;

                case eGetupCollisionPoint_Standing:
                    getupStage.AddAnimIntent("Standing");
                    getupStage.AddAnimIntent(kPedCollisionIntentName[collisionInfo.CollisionDirection]);
                    data->GetupDirection = collisionInfo.CollisionDirection;
                    data->RecoveryAttempts = 0;
                    break;

                case eGetupCollisionPoint_Transitioning:
                    break;

                default:
#line 376
                    XCORE_ASSERT_MSG(false, "Invalid Collision Getup Point\n");
                    break;
            }

            data->CollisionPacket.IncrementStageNumber();
            data->State = eCollisionState_KnockdownFalling;
            data->RecoveryTimer = pedestrian->GetPedAnimData().GetEntityAnimationData().WipeoutAttemptRecoveryTime();
            pedestrian->GetSpatialAdjust().SetUpShiftVal(pedestrian->GetPedAnimData().GetEntityAnimationData().CollisionKnockdownOffset());
        }
        else if (pedestrian->IsPacketComplete(data->CollisionPacket))
        {
            collisionObject->SetColliding(false);
            data->State = eCollisionState_Complete;
        }
    }

    /**
      \brief Finds the pose the pedestrian gets up from: by the time into its getup animation, against the
             getup collision intervals of the side it fell to.
      \param pedestrian  The pedestrian.
      \param data        The behaviour's data (GetupDirection).
      \return            Lying down, crouched or standing; transitioning while an animation transition runs
                         (or the pedestrian is not animatable).
    */
    // 0x82B87248
#line 396
    PedestrianColliding::eGetupCollisionPoint DetermineGetupCollisionType(Sk8::Pedestrian *pedestrian, PedestrianColliding::tCollidingData *data) const
    {
        eGetupCollisionPoint getupPoint = eGetupCollisionPoint_Transitioning;
        Anim::IAnimatable *animatable;
        if (pedestrian->QueryInterface(&animatable) && !animatable->Transitioning())
        {
            const Attrib::Gen::livingworld_entity_animation &animData = pedestrian->GetPedAnimData().GetEntityAnimationData();
            float groundCollisionEndTime = 0.5f;
            float crouchCollisionEndTime = 1.0f;
            switch (data->GetupDirection)
            {
                case ePedCollisionDirection_FromFront:
                {
                    const LivingWorld::tRecoveryCollisionIntervals &intervals = animData.WipeoutFwdGetUpCollisionIntervals();
                    groundCollisionEndTime = intervals.GroundCollisionEndTime;
                    crouchCollisionEndTime = intervals.CrouchCollisionEndTime;
                    break;
                }

                case ePedCollisionDirection_FromBack:
                {
                    const LivingWorld::tRecoveryCollisionIntervals &intervals = animData.WipeoutBackGetUpCollisionIntervals();
                    groundCollisionEndTime = intervals.GroundCollisionEndTime;
                    crouchCollisionEndTime = intervals.CrouchCollisionEndTime;
                    break;
                }

                case ePedCollisionDirection_FromLeft:
                {
                    const LivingWorld::tRecoveryCollisionIntervals &intervals = animData.WipeoutLeftGetUpCollisionIntervals();
                    groundCollisionEndTime = intervals.GroundCollisionEndTime;
                    crouchCollisionEndTime = intervals.CrouchCollisionEndTime;
                    break;
                }

                case ePedCollisionDirection_FromRight:
                {
                    const LivingWorld::tRecoveryCollisionIntervals &intervals = animData.WipeoutRightGetUpCollisionIntervals();
                    groundCollisionEndTime = intervals.GroundCollisionEndTime;
                    crouchCollisionEndTime = intervals.CrouchCollisionEndTime;
                    break;
                }

                default:
#line 444
                    XCORE_ASSERT_MSG(false, "Invalid Collision Direction");
                    break;
            }

            float animTime = animatable->GetBaseAnim()->GetTime();
            if (animTime < groundCollisionEndTime)
                getupPoint = eGetupCollisionPoint_LyingDown;
            else if (animTime < crouchCollisionEndTime)
                getupPoint = eGetupCollisionPoint_Crouched;
            else
                getupPoint = eGetupCollisionPoint_Standing;
        }

        return getupPoint;
    }

    /**
      \brief Ends the collision: clears the pedestrian's intents if the collision packet is still queued,
             restores head tracking and skater avoidance, clears the collision flags (taking the world
             collision body out of the world when it only collides in high fidelity and the pedestrian is not
             high fidelity) and the AI state's collision data.
      \param context  The pedestrian's state graph context.
    */
    // 0x82B94778
#line 471
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        XCORE_ASSERT(pedestrian != 0);
        LivingWorld::cLivingWorldCollision *collisionObject = pedestrian->GetLivingWorldCollision();
        XCORE_ASSERT(collisionObject != 0);
        tCollidingData *data = context.GetInstance<tCollidingData>();
        XCORE_ASSERT(data != 0);
        XCORE_ASSERT(data->State == eCollisionState_Complete);

        if (data->CollisionPacket.IsInQueue())
            pedestrian->ClearAllIntents();

        XCORE_ASSERT(data->CollisionPacket.IsInQueue() == false);
        pedestrian->GetHeadTargeting().PopHeadTrackingMode();

        if (data->DisabledNavModifier)
            pedestrian->GetNavModifier(Pedestrian::eSkaterAvoidanceNavModifer).SetEnabled(true);

        collisionObject->SetColliding(false);
        collisionObject->SetRequiredToBeginColliding(false);
        if (collisionObject->DoWorldCollisionsOnlyInHiFi() && pedestrian->GetLOSimType() != LivingWorld::eLOSimType_HiFI)
            collisionObject->RemoveWorldCollisionBodyFromWorld();

        pedestrian->GetAIStateStorage().mEntityCollisionData.mbHasCollided = false;
        pedestrian->GetAIStateStorage().mEntityCollisionData.mbColliderIsActor = false;
        pedestrian->GetAIStateStorage().mEntityCollisionData.mbColliderIsLocalPlayer = false;
    }
};

/// The behaviour factory the behaviour registers with.
typedef StateGraph::Factory<StateGraph::Behaviour, StateGraph::State> tBehaviourFactory;
typedef SingletonHolder<tBehaviourFactory, DynamicMemorySingletonTypeTraits<tBehaviourFactory> > tBehaviourFactorySingleton;

// 0x8416CA70
#line 511
static bool RegisteredPedestrianColliding = tBehaviourFactorySingleton::Instance().RegisterNewClass<PedestrianColliding>("PedestrianColliding");

} // namespace Behaviours
} // namespace Sk8
