// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The pedestrian state graph behaviours: wandering, navigation helpers, conversations, plug-ins (benches,
/// cell phones, spectating), reactions to the skater (warnings, chases, take downs, recognition) and patrols,
/// registered with the state graph behaviour factory.

#include "pedestrianaistate.h"
#include "audio/audiosystem.h"
#include "be/be_game.h"
#include "be/be_profile.h"
#include "be/be_stats.h"
#include "debug/debugoverlay.h"
#include "entity/actor.h"
#include "generated/attribsys/classes/aud_speech.h"
#include "interfaces/ianimremap.h"
#include "interfaces/ipedestrian.h"
#include "interfaces/isecurityguard.h"
#include "livingworld/entity/pedestrian/Pedestrian.h"
#include "livingworld/entity/pedestrian/securityguard.h"
#include "livingworld/entity/vehicle/vehicle.h"
#include "livingworld/headtracking/livingworldheadtracking.h"
#include "livingworld/livingworldmanager.h"
#include "livingworld/rain/intersection.h"
#include "livingworld/rain/irainitem.h"
#include "livingworld/rain/road.h"
#include "livingworld/rain/segment.h"
#include "livingworld/util/geotests.h"
#include "livingworld_ai/intent/intentgenpacket.h"
#include "livingworld_ai/prop/actortracker.h"
#include "livingworld_ai/waypoint/waypoint.h"
#include "livingworld_ai/waypoint/waypointgroup.h"
#include "ai/perception.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_systemreckoning.h"
#include "scaffold/core/math/math.h"
#include "scaffold/util/singletonholder.h"
#include "sim/sim.h"
#include "state/content/behaviourhelpers.h"
#include "state/statebehaviour.h"
#include "state/statecontext.h"
#include "state/statefactory.h"
#include "state/statehierarchicalcontroller.h"
#include "state/stateinstance.h"
#include "state/StateState.h"
#include "state/transferable/transferableutils.h"

#include <math.h>

namespace Sk8 {
namespace Behaviours {

// 0x8416CAC0
#line 69
static cVarBoolRef kVehicleFleeDebug("AI_Navigation", "kVehicleFleeDebug", "Vehicle Flee Debug", false, NULL);
static cVarBoolRef kShowPluginDebug("AI_Plugin", "kShowPluginDebug", "Plugin Debug", false, NULL); // 0x8416CB20
static cVarBoolRef kShowSpectate("AI_Spectate", "kShowSpectate", "Show Spectate", false, NULL); // 0x8416CB80
static cVarFloatRef kSpectateMaxDelay("AI_Spectate", "kSpectateMaxDelay", "Max Spectate Delay (sec)", 0.5, 0.0, 2.0, NULL); // 0x8416CBE0
static cVarFloatRef kMinPluginTimer("AI_Plugin", "kMinPluginTimer", "Min Time between like states", 30.0, 0.0, 120.0, NULL); // 0x8416CC58
static cVarIntRef kDebugHeroLevel("AI_Plugin", "kDebugHeroLevel", "Player Recognition: Debug hero level", 0, 0, 3, NULL); // 0x8416CCD0
static cVarBoolRef kDebugAlwaysChooseHero("AI_Plugin", "kDebugAlwaysChooseHero", "Player Recognition: Always ack hero", false, NULL); // 0x8416CD40
static cVarBoolRef kDebugAlwaysChooseAntiHero("AI_Plugin", "kDebugAlwaysChooseAntiHero", "Player Recognition: Always ack antihero", false, NULL); // 0x8416CDA0

static cVarBoolRef kDebugTakeDownCollisionPrediction("AI_Conditions", "kDebugTakeDownCollisionPrediction", "Debug Takedown CollisionPrediction", false, NULL); // 0x8416CE00
static cVarBoolRef kShowHeadingFieldCalcs("AI_Navigation", "kShowHeadingFieldCalcs", "Show Similiar Headings Debug", false, NULL); // 0x8416CE60
static cVarBoolRef kShowCrossWalk("AI_Navigation", "kShowCrossWalk", "Show CrossWalk", false, NULL); // 0x8416CEC0

static cVarBoolRef kShowNoRoadWander("AI_Navigation", "kShowNoRoadWander", "Show no road wander", false, NULL); // 0x8416CF20

static cVarBoolRef kShowIdleTracking("AI_Navigation", "kShowIdleTracking", "Show Skater Idle Tracking", false, NULL); // 0x8416CF80
static cVarBoolRef kShowUnreachablePathActions("AI_Navigation", "kShowUnreachablePathActions", "Show Unreachable Path Actions", false, NULL); // 0x8416CFE0


static cVarBoolRef kShowOnRoadWander("AI_Navigation", "kShowOnRoadWander", "Debug WanderOnRoad", false, NULL); // 0x8416D040

/// The default collection of the aud_speech class (StringToKey("default")).
#define kSpeechCollectionDefault 0xD7EDBD362D7D2152ull

/// The behaviour factory the behaviours register with (registrations at the end of the file).
typedef StateGraph::Factory<StateGraph::Behaviour, StateGraph::State> tBehaviourFactory;
typedef SingletonHolder<tBehaviourFactory, DynamicMemorySingletonTypeTraits<tBehaviourFactory> > tBehaviourFactorySingleton;
typedef SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> > tDebugOverlaySingleton;

// The classes live only in this file; their members are defined in the class bodies (the linker map flags them
// inline; no header of the original declares them). Each behaviour reads its parameters from the IAttributeMap in
// its constructor; Begin, Update and End run on the state graph context of one pedestrian, whose Data instance
// (CreateInstance) holds the per-pedestrian state.

/// Behaviour "LookAt": makes the pedestrian head-track the behaviour source (the plug-in object it is attached to)
/// for "duration" seconds (the look-at timer).
class LookAt : public StateGraph::Behaviour
{
public:
    // 0x82B74AF8
#line 100
    LookAt(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr), mTimer(30.0f)
    {
        if (attr.HasAttribute("duration"))
            mTimer = attr.GetFloat("duration");
    }

    // 0x82B94A68
#line 109
    virtual void Begin(StateGraph::Context &context) const
    {
        LivingWorld::IBehaviourSource *source = context.GetBehaviourSource();
        if (source != NULL)
        {
            Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
            if (pedestrian != NULL)
            {
                pedestrian->GetHeadTargeting().PushBehaviourSourceTrackingMode(source);
                pedestrian->GetAIStateStorage().SetTimer(LivingWorld::eTimerType_LookAtTimer, mTimer);
            }
        }
    }

    // 0x82B74C50
#line 123
    virtual void Update(StateGraph::Context &context) const
    {
    }

    // 0x82B94B18
#line 128
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        if (pedestrian != NULL)
            pedestrian->GetHeadTargeting().PopHeadTrackingMode();
    }

    // 0x82B94BE0
#line 137
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

private:
    float mTimer;
};

/// Behaviour "TargetProp": navigates the pedestrian to the behaviour source (a prop) and head-tracks it; the
/// look-at timer is set to "timeout".
class TargetProp : public StateGraph::Behaviour
{
public:
    /// Per-pedestrian state: the source position and whether head tracking was pushed (popped again on End).
    class Data : public StateGraph::Instance
    {
    public:
        rw::math::vpu::Vector3 mPosition;
        bool mPushedHeadTrackingTargets;

        // 0x82B94BF0
#line 158
        Data() : mPosition(-1.0f, -1.0f, -1.0f), mPushedHeadTrackingTargets(false)
        {
        }
    };

private:
    float mTimeOut;

public:
    // 0x82B74C70
#line 168
    TargetProp(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr), mTimeOut(-1.0f)
    {
        if (attr.HasAttribute("timeout"))
            mTimeOut = attr.GetFloat("timeout");
    }

    // 0x82B94C78
#line 177
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        Data *data = context.GetInstance<Data>();
        LivingWorld::IBehaviourSource *source = context.GetBehaviourSource();
        if (source != NULL)
        {
            data->mPosition = source->GetPosition();
            data->mPushedHeadTrackingTargets = true;
            pedestrian->GetHeadTargeting().PushBehaviourSourceTrackingMode(source);
        }
        pedestrian->GetAIStateStorage().SetTimer(LivingWorld::eTimerType_LookAtTimer, mTimeOut);
    }

    // 0x82B94DB8
#line 192
    virtual void Update(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        if (pedestrian != NULL)
        {
            LivingWorld::Navigation *navigation = pedestrian->GetNavigation();
            LivingWorld::IBehaviourSource *source = context.GetBehaviourSource();
            if (source != NULL)
                navigation->TargetExplicit(source->GetPosition(), LivingWorld::eNavTargetMode_ExplicitDoAStar);
        }
    }

    // 0x82B94ED8
#line 207
    virtual void End(StateGraph::Context &context) const
    {
        if (context.GetInstance<Data>()->mPushedHeadTrackingTargets)
        {
            Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
            pedestrian->GetHeadTargeting().PopHeadTrackingMode();
        }
    }

    // 0x82B94F88
#line 217
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new Data;
    }
};

/// Behaviour "ExitPlugin": leaves the behaviour plug-in the pedestrian runs.
class ExitPlugin : public StateGraph::Behaviour
{
public:
    // 0x82B74D30
#line 231
    ExitPlugin(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82B74D80
#line 236
    virtual void Begin(StateGraph::Context &context) const
    {
        ::BehaviourGraph::TransferableUtils::ExitBehaviourPlugin(context);
    }

    // 0x82B950C8
#line 241
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }
};

/// Behaviour "Plugin": runs the state graph of the behaviour plug-in (a transferable behaviour handed over by a
/// prop) on the pedestrian, and ends it when the state is left.
class Plugin : public StateGraph::Behaviour
{
public:
    // 0x82B74DA8
#line 255
    Plugin(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82B950D8
#line 259
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B74DF8
#line 264
    virtual void Begin(StateGraph::Context &context) const
    {
    }

    // 0x82BE3768
#line 272
    virtual void Update(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        float dT = context.GetController()->GetDeltaTime();

        if (kShowPluginDebug)
        {
            Debug::DebugOverlay &debugOverlay = tDebugOverlaySingleton::Get();
            debugOverlay.DrawLine3D(rw::math::vpu::Vector3(0.0f, 12.0f, 0.0f) + pedestrian->GetPosition(),
                                    rw::math::vpu::Vector3(0.0f, -12.0f, 0.0f) + pedestrian->GetPosition(), 1,
                                    xcore::tRGBA::kPurple, 12);
        }

        if (pedestrian->GetBehaviourPlugin() != NULL)
        {
            StateGraph::HierarchicalController *controller = pedestrian->GetBehaviourPlugin()->GetController();
            if (controller != NULL)
            {
                // Like plug-in states do not repeat within kMinPluginTimer seconds.
                unsigned int stateNameHash =
                    GetHashValue32(pedestrian->GetBehaviourPlugin()->GetController()->GetRootState()->GetName());
                pedestrian->GetAIStateStorage().ResetPluginTimer(stateNameHash, kMinPluginTimer);
                controller->GetRootContext().SetEntity(pedestrian);
                controller->GetRootContext().SetCurrentBehaviourSink(pedestrian);
                controller->Update(dT);
            }
        }
    }

    // 0x82B950E8
#line 305
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        if (pedestrian->GetBehaviourPlugin() != NULL)
        {
            StateGraph::HierarchicalController *controller = pedestrian->GetBehaviourPlugin()->GetController();
            controller->GetRootContext().SetEntity(pedestrian);
            pedestrian->GetBehaviourPlugin()->GetController()->GetRootContext().SetCurrentBehaviourSink(pedestrian);
            controller->GetRootContext().SetCurrentBehaviourSink(pedestrian);
            controller->EndAllBehaviours();

            LivingWorld::IBehaviourSink *pluginSink = controller->GetRootContext().GetBehaviourSink();
            if (pluginSink != NULL)
            {
                LivingWorld::IBehaviourSource *source = controller->GetRootContext().GetBehaviourSource();
                if (source != NULL)
                    source->RemoveBehaviourSink(*pluginSink);
                pluginSink->SetBehaviourPlugin(NULL);
            }
        }
    }
};

/// Behaviour "Wander": the pedestrian wanders the road network on the navigation mesh at "velocity" (overridden
/// by the anim number tag "velocityTag"; brisk wanderers walk faster), setting the seek speed when "setSpeed".
class Wander : public StateGraph::Behaviour
{
public:
    /// Per-pedestrian state: the wander velocity resolved on Begin.
    class Data : public StateGraph::Instance
    {
    public:
        float mResolvedVelocity;

        // 0x82B952B0
#line 343
        Data() : mResolvedVelocity(0.0f)
        {
        }
    };

    // 0x82B74E18
#line 352
    Wander(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr), mVelocity(1.0f)
    {
        if (attr.HasAttribute("velocity"))
            mVelocity = attr.GetFloat("velocity");
        mVelocityTag[0] = '\0';
        if (attr.HasAttribute("velocityTag"))
            strcpy(mVelocityTag, attr.GetString("velocityTag"));
        mbSetSpeed = attr.GetBool("setSpeed", true);
    }

    // 0x82B95310
#line 370
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new Data;
    }

    // 0x82B95408
#line 375
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetAIStateStorage().mHonkingVehicleId = -1;
        pedestrian->SwitchNavigationMode(LivingWorld::INavigation::eNavigationType_Mesh);
        pedestrian->GetNavigation()->SetTargetMode(LivingWorld::eNavTargetMode_Auto);
        pedestrian->SwitchTargetingMode(LivingWorld::ITargetIterator::eTargetingModeType_RoadNetwork);
        context.GetInstance<Data>()->mResolvedVelocity =
            BehaviourHelpers::ResolveAnimNumberTagOverride(context, mVelocity, mVelocityTag);
        pedestrian->ClearAllIntents();
        pedestrian->GetAIStateStorage().mbBriskWanderer = LivingWorld::Manager::LWRand() < 0.5f;
        pedestrian->SetIsNavigating(true);
        pedestrian->CompleteLocomotionTransition();
    }

    // 0x82B95578
#line 400
    virtual void Update(StateGraph::Context &context) const
    {
        Pedestrian *pPed = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        XCORE_ASSERT(pPed);
        if (pPed != NULL)
        {
            LivingWorld::Navigation *navigation = pPed->GetNavigation();
            if (mbSetSpeed)
            {
                float seekSpeed;
                if (pPed->GetAIStateStorage().mbBriskWanderer)
                {
                    seekSpeed = 4.0f;
                }
                else
                {
                    // The 2.0 is overwritten by the resolved velocity straight away (as in the binary).
                    navigation->SetSeekSpeed(2.0f);
                    seekSpeed = context.GetInstance<Data>()->mResolvedVelocity;
                }
                navigation->SetSeekSpeed(seekSpeed);
            }
            pPed->SetIsNavigating(true);
        }
    }

    // 0x82B74F78
#line 437
    virtual void End(StateGraph::Context &context) const
    {
    }

private:
    float mVelocity;
    char mVelocityTag[128];
    bool mbSetSpeed;
};

/// Behaviour "AvoidSkater": the pedestrian flees the skater, first at the "velocityTagInitial" speed, after
/// "timeToFast" seconds at the "velocityTagFast" speed while looking back for "lookBackTime" seconds.
class AvoidSkater : public StateGraph::Behaviour
{
public:
    /// Per-pedestrian state: the resolved flee speeds and the time left until the fast one.
    class Data : public StateGraph::Instance
    {
    public:
        float mResolvedVelocityInitial;
        float mResolvedVelocityFast;
        float mTimeToFast;

        // 0x82B956F8
#line 459
        Data() : mResolvedVelocityInitial(0.0f), mResolvedVelocityFast(0.0f)
        {
        }
    };

    // 0x82B74F98
#line 469
    AvoidSkater(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr)
    {
        mVelocityTagInitial[0] = '\0';
        if (attr.HasAttribute("velocityTagInitial"))
            strcpy(mVelocityTagInitial, attr.GetString("velocityTagInitial"));
        mVelocityTagFast[0] = '\0';
        if (attr.HasAttribute("velocityTagFast"))
            strcpy(mVelocityTagFast, attr.GetString("velocityTagFast"));
        mTimeToFast = attr.GetFloat("timeToFast");
        mLookBackTime = attr.GetFloat("lookBackTime", 0.0f);
    }

    // 0x82B95758
#line 490
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new Data;
    }

    // 0x82B95858
#line 495
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->SetIsActingIndividually(true);
        pedestrian->GetPedAnimData().StopChannels(0.2f);

        Data *data = context.GetInstance<Data>();
        data->mResolvedVelocityInitial = BehaviourHelpers::ResolveAnimNumberTagOverride(context, 4.0f, mVelocityTagInitial);
        data->mResolvedVelocityFast = BehaviourHelpers::ResolveAnimNumberTagOverride(context, 7.0f, mVelocityTagFast);
        data->mTimeToFast = mTimeToFast;

        LivingWorld::Navigation *navigation = pedestrian->GetNavigation();
        navigation->SetTargetMode(LivingWorld::eNavTargetMode_Auto);
        navigation->SetSeekSpeed(data->mResolvedVelocityInitial);
        pedestrian->SwitchNavigationMode(LivingWorld::INavigation::eNavigationType_Mesh);
        pedestrian->SwitchTargetingMode(LivingWorld::ITargetIterator::eTargetingModeType_Flee);

        LivingWorld::ITargetIterator *targetIterator = navigation->GetCurrentTargetIterator();
        if (targetIterator != NULL)
            targetIterator->IncrementTarget(pedestrian->GetPosition(), 0.166666f);

        pedestrian->SetIsActingIndividually(true);
        pedestrian->GetHeadTargeting().PushHeadTrackingMode(LivingWorld::cLivingWorldHeadTracking::eHeadTrackingTarget_SkaterCenterOfMass);
        pedestrian->GetAIStateStorage().mCollisionCount = 0;
    }

    // 0x82B95A98
#line 532
    virtual void Update(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        LivingWorld::Navigation *navigation = pedestrian->GetNavigation();
        Data *data = context.GetInstance<Data>();
        data->mResolvedVelocityInitial = BehaviourHelpers::ResolveAnimNumberTagOverride(context, 4.0f, mVelocityTagInitial);
        data->mResolvedVelocityFast = BehaviourHelpers::ResolveAnimNumberTagOverride(context, 7.0f, mVelocityTagFast);

        if (data->mTimeToFast > 0.0f)
        {
            data->mTimeToFast -= context.GetController()->GetDeltaTime();
            navigation->SetSeekSpeed(data->mResolvedVelocityInitial);
            pedestrian->GetHeadTargeting().PopHeadTrackingMode();
            pedestrian->GetHeadTargeting().PushHeadTrackingMode(LivingWorld::cLivingWorldHeadTracking::eHeadTrackingTarget_SkaterCenterOfMass);
        }
        else
        {
            // Fast flee, looking back at the skater.
            navigation->SetSeekSpeed(data->mResolvedVelocityFast);
            pedestrian->GetHeadTargeting().PopHeadTrackingMode();
            pedestrian->GetHeadTargeting().PushFleeTrackingMode(mLookBackTime);
        }
    }

    // 0x82B95CD8
#line 562
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->SetIsActingIndividually(false);
        pedestrian->GetHeadTargeting().PopHeadTrackingMode();
    }

private:
    char mVelocityTagInitial[128];
    char mVelocityTagFast[128];
    float mTimeToFast;
    float mLookBackTime;
};

/// Behaviour "SetStandardMotionIntent": suggests the motion intent "intent" to the pedestrian on Begin.
class SetStandardMotionIntent : public StateGraph::Behaviour
{
public:
    // 0x82BBBA80
#line 586
    SetStandardMotionIntent(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr)
    {
        mIntentName = attr.GetString("intent");
    }

    // 0x82BBC4A8
#line 591
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82BBC4B8
#line 597
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->SuggestNextIntent(mIntentName);
    }

    // 0x82BBC408
#line 604
    virtual void Update(StateGraph::Context &context) const
    {
    }

    // 0x82BBC410
#line 608
    virtual void End(StateGraph::Context &context) const
    {
    }

private:
    Util::FastString<30> mIntentName;
};

/// Behaviour "RestFromChase": a security guard (or chasing pedestrian) catches its breath after a chase: plays the
/// "Tired" intent for "setresttimeoutseconds" (the rest timer), then "StopTired" when the state ends.
class RestFromChase : public StateGraph::Behaviour
{
public:
    /// Per-pedestrian state: the tired intent packet given to the pedestrian.
    class Data : public StateGraph::Instance
    {
    public:
        LivingWorld::cIntentGenPacket *mTiredPacket;

        // 0x82B95DC0
#line 623
        Data() : mTiredPacket(NULL)
        {
        }
    };

    // 0x82B75150
#line 631
    RestFromChase(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mRestTimeoutSeconds(attr.GetFloat("setresttimeoutseconds")) {}

    // 0x82B95E10
#line 635
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new Data;
    }

    // 0x82BC2FB0
#line 640
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetAIStateStorage().SetTimer(LivingWorld::eTimerType_RestTimer, mRestTimeoutSeconds.GetFloat());

        Data *data = context.GetInstance<Data>();
        data->mTiredPacket = new (kMemCategory_LivingWorld, "Tired IntentPacket", EA::Allocator::MEM_PERM) LivingWorld::cIntentGenPacket(false);
        {
            LivingWorld::cIntentGenPacketStage tiredStage("Tired");
            tiredStage.SetRotateToTarget(false);
            data->mTiredPacket->AddPacketStage(tiredStage);
        }
        {
            // The second stage ("StopTired") starts when the state ends (End).
            LivingWorld::cIntentGenPacketStage stopStage("Tired");
            stopStage.AddAnimIntent("StopTired");
            stopStage.SetRotateToTarget(false);
            data->mTiredPacket->AddPacketStage(stopStage);
        }
        pedestrian->SuggestNextIntent(data->mTiredPacket);
        pedestrian->GetHeadTargeting().PushHeadTrackingMode(LivingWorld::cLivingWorldHeadTracking::eHeadTrackingTarget_NoHeadTracking);
        pedestrian->SetAudioState(Audio::ePedestrianAudioState_PedestrianRestFromChase);
    }

    // 0x82B95F00
#line 670
    virtual void End(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        LivingWorld::cIntentGenPacket *tiredPacket = data->mTiredPacket;
        if (tiredPacket->GetPacketState() == LivingWorld::cIntentGenPacket::ePacketState_Active
            || tiredPacket->GetPacketState() == LivingWorld::cIntentGenPacket::ePacketState_InQueue)
        {
            // Still queued or running: move on to "StopTired" and let the intent system delete the packet.
            tiredPacket->IncrementStageNumber();
            data->mTiredPacket->SetManagedPacket(true);
        }
        else
        {
            delete data->mTiredPacket;
            data->mTiredPacket = NULL;
        }

        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetHeadTargeting().PopHeadTrackingMode();
    }

private:
    rw::math::vpu::VecFloat mRestTimeoutSeconds;
};

/// Behaviour "SuggestVelocity": sets the pedestrian's seek speed to "linear" every update, optionally also as the
/// debug tuning velocity override ("overrideAnimation", cleared on End) and the ramped speed ("overrideRamp").
class SuggestVelocity : public StateGraph::Behaviour
{
public:
    // 0x82B75208
#line 704
    SuggestVelocity(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mSuggestedVelocity(attr.GetFloat("linear"))
    {
        mbOverrideAnimationVelocity = attr.GetBool("overrideAnimation", false);
        mbOverrideRamp = attr.GetBool("overrideRamp", false);
    }

    // 0x82B96090
#line 710
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B75308
#line 715
    virtual void Begin(StateGraph::Context &context) const
    {
    }

    // 0x82B960A0
#line 721
    virtual void Update(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetNavigation()->SetSeekSpeed(mSuggestedVelocity.GetFloat());
        if (mbOverrideAnimationVelocity)
            pedestrian->GetNavigation()->SetDebugTuningVelocityOverride(mSuggestedVelocity.GetFloat());
        if (mbOverrideRamp)
            pedestrian->GetNavigation()->SetRampedSpeed(mSuggestedVelocity.GetFloat());
    }

    // 0x82B96200
#line 736
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetNavigation()->ClearDebugTuningVelocityOverride();
    }

private:
    rw::math::vpu::VecFloat mSuggestedVelocity;
    bool mbOverrideAnimationVelocity;
    bool mbOverrideRamp;
};

/// Behaviour "PedestrianWarn": the pedestrian warns the skater: plays the "Warn" intent (monitored under the state's
/// name), faces and head-tracks the skater and walks towards it; "timeout" is the offensive action timeout.
class PedestrianWarn : public StateGraph::Behaviour
{
public:
    // 0x82B75328
#line 752
    PedestrianWarn(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr), mTimeout(attr.GetFloat("timeout")) {}

    // 0x82B962A0
#line 757
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82BE3A30
#line 762
    virtual void Begin(StateGraph::Context &context) const
    {
        const char *stateName = context.GetController()->GetCurrentState()->GetName();
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetAIStateStorage().mShouldWarn = false;
        pedestrian->GetAIStateStorage().mWarnState.mOffensiveActionTimeOut = mTimeout;
        pedestrian->GetAIStateStorage().mWarningCount++;

        LivingWorld::cIntentGenPacket *warnPacket = new (kMemCategory_LivingWorld, "Warn IntentPacket", EA::Allocator::MEM_PERM) LivingWorld::cIntentGenPacket(false);
        LivingWorld::cIntentGenPacketStage warnStage("Warn");
        warnStage.SetMaxRotateAngle(12.0f);
        warnStage.SetRotateToTarget(true);
        warnPacket->AddPacketStage(warnStage);
        if (pedestrian->GetAIStateStorage().RegisterIntentMonitor(stateName, warnPacket))
            pedestrian->SuggestNextIntent(warnPacket);
        else
            delete warnPacket;

        pedestrian->GetHeadTargeting().PushHeadTrackingMode(LivingWorld::cLivingWorldHeadTracking::eHeadTrackingTarget_SkaterCenterOfMass);
    }

    // 0x82B962B0
#line 794
    virtual void Update(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetAIStateStorage().mWarnState.mOffensiveActionTimeOut = mTimeout;

        Actor *skater = TheSimulation::Get().GetSkaterManager().FindByIndex(TheSimulation::Get().GetSkaterManager().GetLocalIndex());
        if (skater != NULL)
            pedestrian->GetNavigation()->TargetExplicit(skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass(),
                                                        LivingWorld::eNavTargetMode_ExplicitDoAStar);
    }

    // 0x82BC3188
#line 807
    virtual void End(StateGraph::Context &context) const
    {
        const char *stateName = context.GetController()->GetLastState()->GetName();
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        LivingWorld::cIntentGenPacket *warnPacket = pedestrian->GetAIStateStorage().GetMonitoredIntent(stateName);
        if (warnPacket != NULL)
        {
            pedestrian->GetAIStateStorage().ClearMonitoredIntent(stateName);
            delete warnPacket;
        }
        pedestrian->GetHeadTargeting().PopHeadTrackingMode();
    }

private:
    float mTimeout;
};

/// Behaviour "ChannelWarn": the pedestrian warns the skater with a channel animation chosen by where the skater
/// is: "WarnForward" inside the frontal cone, else "WarnLeft"/"WarnRight" by quadrant (remapped per pedestrian).
class ChannelWarn : public StateGraph::Behaviour
{
public:
    // 0x82B753C8
#line 834
    ChannelWarn(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82B964A0
#line 838
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82BC32D8
#line 843
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pPed = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
#line 846
        XCORE_ASSERT(pPed != 0);

        pPed->GetAIStateStorage().mShouldWarn = false;
        pPed->GetAIStateStorage().mWarningCount++;

#line 852
        const rw::math::vpu::VecFloat warnConeAngle(10.0f);
        const rw::math::vpu::VecFloat warnConeLength(45.0f);

        Actor *skater = TheSimulation::Get().GetSkaterManager().FindByIndex(TheSimulation::Get().GetSkaterManager().GetLocalIndex());
        if (skater != NULL)
        {
            // The skater in front gets the forward warning, else the warning towards its quadrant.
#line 868
            bool skaterInFront = geotest::PointInCone(skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass(),
                                                      pPed->GetPosition(), pPed->GetTransform().GetZ(),
                                                      warnConeAngle, warnConeLength);
            const char *warnAnim = "WarnForward";
            if (!skaterInFront)
            {
                geotest::eQuadrant quadrant = geotest::ResolveQuadrant(pPed->GetPosition(), pPed->GetTransform().GetZ(),
                                                                       skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass(),
                                                                       NULL);
                if (quadrant == geotest::eQuadrant_FrontLeft)
                    warnAnim = "WarnLeft";
                else if (quadrant == geotest::eQuadrant_FrontRight)
                    warnAnim = "WarnRight";
            }

#line 893
            Util::FastString<36> channelAnim(warnAnim);
            Anim::IAnimRemap *animRemap;
            if (context.GetEntity()->QueryInterface(&animRemap))
                animRemap->RemapAnim(warnAnim, channelAnim);

            pPed->GetPedAnimData().TransitionChannelAnim(channelAnim, 0.2f, 0.2f, 0.2f, false);
        }
    }

    // 0x82B75418
#line 906
    virtual void Update(StateGraph::Context &context) const
    {
    }

    // 0x82B964B0
#line 918
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetNavModifier(0).SetEnabled(true);
    }
};

/// Behaviour "PedestrianChaseSkater": the pedestrian chases the local skater at speed 4 (counted in the total chase
/// time statistic) until it is exhausted ("exhaustedtime", the chase exhaustion timer).
class PedestrianChaseSkater : public StateGraph::Behaviour
{
public:
    // 0x82B75438
#line 933
    PedestrianChaseSkater(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mExhaustTimeOut(attr.GetFloat("exhaustedtime")) {}

    // 0x82B96560
#line 938
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B96570
#line 943
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetAIStateStorage().SetTimer(LivingWorld::eTimerType_ChaseExhaustionTimer, mExhaustTimeOut);
        pedestrian->ClearAllIntents();
        pedestrian->GetHeadTargeting().PushHeadTrackingMode(LivingWorld::cLivingWorldHeadTracking::eHeadTrackingTarget_SkaterCenterOfMass);
    }

    // 0x82B96670
#line 952
    virtual void Update(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        const Actor *skater = TheSimulation::Get().GetSkaterManager().GetLocal();
        static_cast<BE::StatsBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_STATS))
            ->UpdateStats(BE::StatsBackEnd::eStatistic_Total_Chase_Time, context.GetController()->GetDeltaTime(), false);
        pedestrian->GetNavigation()->TargetExplicit(skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass(),
                                                    LivingWorld::eNavTargetMode_ExplicitDoAStar);
        pedestrian->GetNavigation()->SetSeekSpeed(4.0f);
    }

    // 0x82B96828
#line 964
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetHeadTargeting().PopHeadTrackingMode();
    }

private:
    float mExhaustTimeOut;
};

/// Behaviour "PedestrianDoTakeDown": the pedestrian (not a security guard) runs into the local skater and wipes
/// it out; its skater avoidance (nav modifier 1) is off meanwhile.
class PedestrianDoTakeDown : public StateGraph::Behaviour
{
public:
    // 0x82B754D8
#line 979
    PedestrianDoTakeDown(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82B968E8
#line 983
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B968F8
#line 988
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        SecurityGuard *securityGuard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        if (pedestrian != NULL && securityGuard == NULL)
            pedestrian->GetNavModifier(1).SetEnabled(false);
        pedestrian->GetHeadTargeting().PushHeadTrackingMode(LivingWorld::cLivingWorldHeadTracking::eHeadTrackingTarget_SkaterCenterOfMass);
    }

    // 0x82B96A60
#line 999
    virtual void Update(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        Actor *skater = TheSimulation::Get().GetSkaterManager().FindByIndex(TheSimulation::Get().GetSkaterManager().GetLocalIndex());
        if (skater != NULL)
        {
            pedestrian->GetNavigation()->TargetExplicit(skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass(),
                                                        LivingWorld::eNavTargetMode_ExplicitDoAStar);
            skater->LivingWorldWipeOut(pedestrian->GetPosition());
        }
    }

    // 0x82B96C68
#line 1011
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        SecurityGuard *securityGuard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        if (pedestrian != NULL && securityGuard == NULL)
            pedestrian->GetNavModifier(1).SetEnabled(true);
        pedestrian->GetHeadTargeting().PopHeadTrackingMode();
    }
};

/// Behaviour "Greet_Sink": the pedestrian (a behaviour sink) greets the plug-in's entity with the "GreetPositive"
/// channel animation (remapped per pedestrian); its skater avoidance (nav modifier 0) comes back on End.
class Greet_Sink : public StateGraph::Behaviour
{
public:
    // 0x82B75540
#line 1033
    Greet_Sink(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82B96DC8
#line 1037
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82BC4170
#line 1042
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pPed = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
#line 1045
        XCORE_ASSERT(pPed != 0);

#line 1047
        const rw::math::vpu::VecFloat greetConeAngle(10.0f);
        const rw::math::vpu::VecFloat greetConeLength(45.0f);

#line 1050
        LivingWorld::IBehaviourSource *source = context.GetBehaviourSource();
        ILivingEntity *greetedEntity = source->GetContainingEntity();

        // The cone test result is unused: every greeting is the positive one (as in the binary).
#line 1057
        geotest::PointInCone(greetedEntity->GetPosition(), pPed->GetPosition(), pPed->GetTransform().GetZ(),
                             greetConeAngle, greetConeLength);

#line 1085
        const char *greetAnim = "GreetPositive"; Util::FastString<36> channelAnim(greetAnim);
        Anim::IAnimRemap *animRemap;
        if (context.GetEntity()->QueryInterface(&animRemap))
            animRemap->RemapAnim(greetAnim, channelAnim);

#line 1090
        cPedAnimData &pedAnimData = pPed->GetPedAnimData();
        pedAnimData.PlayChannelAnim(channelAnim, 0.2f, 0.2f, false);
    }

    // 0x82B75590
#line 1096
    virtual void Update(StateGraph::Context &context) const
    {
    }

    // 0x82B96DD8
#line 1100
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetNavModifier(0).SetEnabled(true);
    }
};

/// Behaviour "ConverseGreet": the pedestrian head-tracks its conversation partner (the plug-in's entity) and greets
/// it with "GreetPositive" once the partner is within "distance" (0: any distance) and inside the view cone
/// ("FOVAngleCos").
class ConverseGreet : public StateGraph::Behaviour
{
public:
    /// Per-pedestrian state: whether the greeting has started.
    class Data : public StateGraph::Instance
    {
    public:
        bool mPlayingGreet;

        // 0x82B96E88
#line 1115
        Data() : mPlayingGreet(false)
        {
        }
    };

    // 0x82B755B0
#line 1125
    ConverseGreet(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mDistance(attr.GetFloat("distance")), mFOVAngleCos(attr.GetFloat("FOVAngleCos")),
          mEyeHeight(0.0f, attr.GetFloat("EyeHeight"), 0.0f) {}

    // 0x82B96ED8
#line 1129
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new Data;
    }

    // 0x82B96FC8
#line 1134
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pPed = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
#line 1137
        XCORE_ASSERT(pPed != 0);
        ILivingEntity *partner = context.GetBehaviourSource()->GetContainingEntity();
        pPed->GetHeadTargeting().PushLivingEntityTrackingMode(partner);
        pPed->GetPedAnimData().StopChannels(0.2f);
    }

    // 0x82BC4D08
#line 1151
    virtual void Update(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        if (data->mPlayingGreet)
            return;

        Pedestrian *pPed = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
#line 1159
        XCORE_ASSERT(pPed != 0);

        LivingWorld::IBehaviourSource *source = context.GetBehaviourSource();
        ILivingEntity *partner = source->GetContainingEntity();

        // Direction to the partner in the horizontal plane.
        rw::math::vpu::Vector3 pedPosition = pPed->GetPosition();
        rw::math::vpu::Vector3 partnerPosition = partner->GetPosition();
        pedPosition.SetY(0.0f);
        partnerPosition.SetY(0.0f);
        rw::math::vpu::Vector3 toPartner = partnerPosition - pedPosition;
        const rw::math::vpu::VecFloat partnerDistance = rw::math::vpu::Magnitude(toPartner);

#line 1176
        if (mDistance == 0.0f || partnerDistance < mDistance)
        {
            toPartner = Math::NormalizeSafe(toPartner);
            rw::math::vpu::Matrix44Affine transform = pPed->GetTransform();
            const float facingCos = rw::math::vpu::Dot(transform.GetZ(), toPartner);
            if (facingCos > mFOVAngleCos)
            {
#line 1186
                const char *greetAnim = "GreetPositive"; Util::FastString<36> channelAnim(greetAnim);
                Anim::IAnimRemap *animRemap;
                if (context.GetEntity()->QueryInterface(&animRemap))
                    animRemap->RemapAnim(greetAnim, channelAnim);
                pPed->GetPedAnimData().PlayChannelAnim(channelAnim, 0.2f, 0.2f, false);
                data->mPlayingGreet = true;
            }
        }
        else
        {
            toPartner = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
        }

        if (kShowPluginDebug)
        {
            Debug::DebugOverlay &debugOverlay = tDebugOverlaySingleton::Get();
            debugOverlay.DrawLine3D(pPed->GetPosition(), pPed->GetPosition() + toPartner * 4.0f, 1, xcore::tRGBA::kGreen, 12);
            debugOverlay.DrawLine3D(pPed->GetPosition(), pPed->GetPosition() + pPed->GetTransform().GetZ() * 4.0f, 1,
                                    xcore::tRGBA::kPurple, 12);
        }
    }

    // 0x82B97128
#line 1212
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetNavModifier(0).SetEnabled(true);
        pedestrian->GetHeadTargeting().PopHeadTrackingMode();
    }

private:
    rw::math::vpu::VecFloat mDistance;
    rw::math::vpu::VecFloat mFOVAngleCos;
    rw::math::vpu::Vector3 mEyeHeight;
};

/// Behaviour "PedestrianAlert": the pedestrian plays the "Alert" channel animation for mTimeOut seconds (the alert
/// timer), looking at (and on Update facing) the pedestrian whose collision nearby it responds to.
class PedestrianAlert : public StateGraph::Behaviour
{
public:
    // 0x82B75710
#line 1233
    PedestrianAlert(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr), mTimeOut(4.0f) {}

    // 0x82BC5C58
#line 1238
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pPed = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
#line 1242
        XCORE_ASSERT(pPed != 0);

        const char *alertAnim = "Alert"; Util::FastString<36> channelAnim(alertAnim);
        Anim::IAnimRemap *animRemap;
        if (context.GetEntity()->QueryInterface(&animRemap))
            animRemap->RemapAnim(alertAnim, channelAnim);
        pPed->GetPedAnimData().PlayChannelAnim(channelAnim, 0.2f, 0.2f, false);
        pPed->GetAIStateStorage().SetTimer(LivingWorld::eTimerType_AlertTimer, mTimeOut);

        LivingWorld::tPedestrianStateStorage &storage = pPed->GetAIStateStorage();
        if (storage.mbRespondingToCollisionNearby && storage.mColliderNearby != -1)
        {
            Pedestrian *collider = TheSimulation::Get().GetLivingWorldManager().GetPedestrian(storage.mColliderNearby);
            if (collider != NULL)
            {
                pPed->GetHeadTargeting().PushLivingEntityTrackingMode(collider);
                return;
            }
        }
        pPed->GetHeadTargeting().PushHeadTrackingMode(LivingWorld::cLivingWorldHeadTracking::eHeadTrackingTarget_NoHeadTracking);
    }

    // 0x82B97238
#line 1275
    virtual void Update(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        if (pedestrian != NULL)
        {
            LivingWorld::tPedestrianStateStorage &storage = pedestrian->GetAIStateStorage();
            if (storage.mbRespondingToCollisionNearby && storage.mColliderNearby != -1)
            {
                Pedestrian *collider = TheSimulation::Get().GetLivingWorldManager().GetPedestrian(storage.mColliderNearby);
                if (collider != NULL)
                    pedestrian->GetNavigation()->TargetExplicit(collider->GetPosition(), LivingWorld::eNavTargetMode_ExplicitNoSeekNoAstar);
            }
        }
    }

    // 0x82B97380
#line 1292
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetHeadTargeting().PopHeadTrackingMode();
    }

    // 0x82B97440
#line 1298
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

private:
    float mTimeOut;
};

/// Behaviour "Cell_Sink": the pedestrian (a behaviour sink) answers its cell phone: "ConverseCellRightInto", then
/// the "ConverseCellRightCyc" cycle, looking straight ahead.
class Cell_Sink : public StateGraph::Behaviour
{
public:
    // 0x82B75788
#line 1313
    Cell_Sink(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82B97450
#line 1317
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82BC6820
#line 1322
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pPed = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
#line 1325
        XCORE_ASSERT(pPed != 0);

#line 1331
        const char *intoAnim = "ConverseCellRightInto"; Util::FastString<36> intoChannelAnim(intoAnim);
        const char *cycleAnim = "ConverseCellRightCyc"; Util::FastString<36> cycleChannelAnim(cycleAnim);
        Anim::IAnimRemap *animRemap;
        if (context.GetEntity()->QueryInterface(&animRemap))
        {
            animRemap->RemapAnim(intoAnim, intoChannelAnim);
            animRemap->RemapAnim(cycleAnim, cycleChannelAnim);
        }

        cPedAnimData &pedAnimData = pPed->GetPedAnimData();
        pedAnimData.PlayChannelAnim(intoChannelAnim, 0.2f, 0.0f, false);
        pedAnimData.SequenceChannelAnim(cycleChannelAnim, 0.0f, 0.0f, true);

        pPed->GetHeadTargeting().PushHeadTrackingMode(LivingWorld::cLivingWorldHeadTracking::eHeadTrackingTarget_StraightAhead);
    }

    // 0x82B97460
#line 1347
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetHeadTargeting().PopHeadTrackingMode();
    }
};

/// Behaviour "Exit_Cell": the pedestrian hangs up ("ConverseCellRightOut").
class Exit_Cell : public StateGraph::Behaviour
{
public:
    // 0x82B757F0
#line 1360
    Exit_Cell(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82B97520
#line 1364
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82BC7C68
#line 1369
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pPed = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
#line 1372
        XCORE_ASSERT(pPed != 0);

#line 1377
        const char *outAnim = "ConverseCellRightOut"; Util::FastString<36> channelAnim(outAnim);
        Anim::IAnimRemap *animRemap;
        if (context.GetEntity()->QueryInterface(&animRemap))
            animRemap->RemapAnim(outAnim, channelAnim);

        cPedAnimData &pedAnimData = pPed->GetPedAnimData();
        pedAnimData.TransitionChannelAnim(channelAnim, 0.1f, 0.0f, 0.2f, false);
    }

    // 0x82B75840
#line 1390
    virtual void Update(StateGraph::Context &context) const
    {
    }

    // 0x82B75848
#line 1395
    virtual void End(StateGraph::Context &context) const
    {
    }
};

/// Behaviour "StopChannel": stops the pedestrian's channel animations, blending out over "blendOutTime".
class StopChannel : public StateGraph::Behaviour
{
public:
    // 0x82B75868
#line 1406
    StopChannel(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mBlendOutTime(attr.GetFloat("blendOutTime", 0.2f)) {}

    // 0x82B97530
#line 1411
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B97540
#line 1416
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pPed = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
#line 1419
        XCORE_ASSERT(pPed != 0);
        pPed->GetPedAnimData().StopChannels(mBlendOutTime);
    }

    // 0x82B758F8
#line 1427
    virtual void Update(StateGraph::Context &context) const
    {
    }

    // 0x82B75900
#line 1432
    virtual void End(StateGraph::Context &context) const
    {
    }

private:
    float mBlendOutTime;
};

/// Behaviour "Converse": two pedestrians talk (the "Converse" intent with the conversation style's animation, then
/// "StopConverse") for a random time between "minTime" and "maxTime"; when the local skater comes within
/// "audiodistance", the conversation becomes audible (a random aud_speech conversation length).
class Converse : public StateGraph::Behaviour
{
public:
    // 0x82B75920
#line 1450
    Converse(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr)
    {
        minTime = attr.GetFloat("minTime");
        maxTime = attr.GetFloat("maxTime");
        audioDistance = attr.GetFloat("audiodistance");
    }

    // 0x82B97618
#line 1457
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82BE3C10
#line 1462
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        LivingWorld::tPedestrianStateStorage &storage = pedestrian->GetAIStateStorage();
        storage.SetTimer(LivingWorld::eTimerType_TimedRangeRandom, LivingWorld::Manager::LWRand() * (maxTime - minTime) + minTime);
        pedestrian->GetNavModifier(0).SetEnabled(false);

        ILivingEntity *partner = context.GetBehaviourSource()->GetContainingEntity();
        pedestrian->GetNavigation()->TargetExplicit(partner->GetPosition(), LivingWorld::eNavTargetMode_ExplicitDoAStar);
        pedestrian->GetNavigation()->SetSeekSpeed(0.0f);

        LivingWorld::cIntentGenPacket *conversePacket = new (kMemCategory_LivingWorld, "Converse IntentPacket", EA::Allocator::MEM_PERM) LivingWorld::cIntentGenPacket(false);
        LivingWorld::cIntentGenPacketStage converseStage("Converse");
        converseStage.SetRotateToTarget(false);
        switch (pedestrian->GetAIStateStorage().GetConversationStyle())
        {
        case LivingWorld::tPedestrianStateStorage::eConversationStyle_Positive:
            converseStage.AddAnimIntent("ConversePos");
            break;
        case LivingWorld::tPedestrianStateStorage::eConversationStyle_Negative:
            converseStage.AddAnimIntent("ConverseNeg");
            break;
        }
        LivingWorld::cIntentGenPacketStage stopStage("Converse");
        stopStage.SetRotateToTarget(false);
        stopStage.AddAnimIntent("StopConverse");
        conversePacket->AddPacketStage(converseStage);
        conversePacket->AddPacketStage(stopStage);
        pedestrian->SuggestNextIntent(conversePacket);
        pedestrian->GetAIStateStorage().RegisterIntentMonitor(LivingWorld::tPedestrianStateStorage::kConverseRegistrationName, conversePacket);

        // Both partners look at each other.
        Pedestrian *partnerPedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(partner));
        pedestrian->GetHeadTargeting().PushLivingEntityTrackingMode(partnerPedestrian);
        partnerPedestrian->GetHeadTargeting().PushLivingEntityTrackingMode(pedestrian);
        pedestrian->GetPedAnimData().StopChannels(0.2f);
        partnerPedestrian->GetPedAnimData().StopChannels(0.2f);
    }

    // 0x82B97628
#line 1519
    virtual void Update(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        ILivingEntity *partner = context.GetBehaviourSource()->GetContainingEntity();
        Pedestrian *partnerPedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(partner));

#line 1529
        if (partnerPedestrian->GetAIStateStorage().GetConversationRole() == LivingWorld::tPedestrianStateStorage::eConversationRole_AudioTriggeredConversation
            || pedestrian->GetAIStateStorage().GetConversationRole() == LivingWorld::tPedestrianStateStorage::eConversationRole_AudioTriggeredConversation)
        {
            // Audible conversation: both talk in the partner's conversation style.
            Audio::ePedestrianAudioState audioState = Audio::ePedestrianAudioState_PedestrianConverseNeutral;
            switch (partnerPedestrian->GetAIStateStorage().GetConversationStyle())
            {
            case LivingWorld::tPedestrianStateStorage::eConversationStyle_Positive:
                audioState = Audio::ePedestrianAudioState_PedestrianConversePositive;
                break;
            case LivingWorld::tPedestrianStateStorage::eConversationStyle_Negative:
                audioState = Audio::ePedestrianAudioState_PedestrianConverseNegative;
                break;
            }
            partnerPedestrian->SetAudioState(audioState);
            pedestrian->SetAudioState(audioState);
        }
        else
        {
#line 1531
            const Actor *skater = TheSimulation::Get().GetSkaterManager().GetLocal();
            if (audioDistance > rw::math::vpu::Magnitude(pedestrian->GetPosition() - skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass()).GetFloat())
            {
                // The skater is close enough to hear: pick one of the three conversation lengths for both.
#line 1535
                unsigned int rand = (unsigned int)floor(LivingWorld::Manager::LWRand() * 3.0f);
                XCORE_ASSERT(rand<3);
                Attrib::Gen::aud_speech speech;
                speech.Change(kSpeechCollectionDefault);
                pedestrian->GetAIStateStorage().SetTimer(LivingWorld::eTimerType_TimedRangeRandom, speech.ConversationLengths(rand));
                partnerPedestrian->GetAIStateStorage().SetTimer(LivingWorld::eTimerType_TimedRangeRandom, speech.ConversationLengths(rand));
                pedestrian->GetAIStateStorage().SetConversationRole(LivingWorld::tPedestrianStateStorage::eConversationRole_AudioTriggeredConversation);
            }
        }

        pedestrian->GetNavigation()->TargetExplicit(partner->GetPosition(), LivingWorld::eNavTargetMode_ExplicitNoSeekNoAstar);
        pedestrian->GetNavigation()->SetSeekSpeed(0.0f);
    }

    // 0x82B97AB0
#line 1578
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        ILivingEntity *partner = context.GetBehaviourSource()->GetContainingEntity();
        Pedestrian *partnerPedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(partner));
        pedestrian->GetHeadTargeting().PopHeadTrackingMode();
        partnerPedestrian->GetHeadTargeting().PopHeadTrackingMode();
    }

private:
    float minTime;
    float maxTime;
    float audioDistance;
};

/// Behaviour "TargetConverse": brings two pedestrians together for a conversation. The first update picks the style
/// ("oddsnegative"/"oddspositive" percent, else neutral) and roles: this pedestrian walks to the partner, which waits;
/// within "entitydistance" and facing the partner ("entityanglecos") it is ready. "timeout" bounds the approach.
class TargetConverse : public StateGraph::Behaviour
{
public:
    // 0x82B75AA0
#line 1606
    TargetConverse(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr)
    {
        distanceFromOtherEntity = attr.GetFloat("entitydistance");
        cosOfAngleToOtherEntity = attr.GetFloat("entityanglecos");
        oddsneutral = attr.GetFloat("oddsneutral");
        oddsnegative = attr.GetFloat("oddsnegative");
        oddspositive = attr.GetFloat("oddspositive");
        timeout = attr.GetFloat("timeout", 30.0f);
    }

    // 0x82B97C28
#line 1617
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B97C38
#line 1622
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        Pedestrian *partnerPedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetBehaviourSource()->GetContainingEntity()));
        pedestrian->GetAIStateStorage().SetTimer(LivingWorld::eTimerType_TargetConverse, timeout);
        pedestrian->GetHeadTargeting().PushLivingEntityTrackingMode(partnerPedestrian);
    }

    // 0x82B97D98
#line 1634
    virtual void Update(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetNavModifier(0).SetEnabled(false);
        Pedestrian *partnerPedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetBehaviourSource()->GetContainingEntity()));

        if (pedestrian->GetAIStateStorage().GetConversationRole() == LivingWorld::tPedestrianStateStorage::eConversationRole_NoConversation)
        {
            // First update: roll the conversation style and hand out the roles.
            float roll = LivingWorld::Manager::LWRand() * 100.0f;
            LivingWorld::tPedestrianStateStorage::eConversationStyle style = LivingWorld::tPedestrianStateStorage::eConversationStyle_Neutral;
            if (roll < oddsnegative)
                style = LivingWorld::tPedestrianStateStorage::eConversationStyle_Negative;
            else if (roll < oddspositive + oddsnegative)
                style = LivingWorld::tPedestrianStateStorage::eConversationStyle_Positive;
            partnerPedestrian->GetAIStateStorage().SetConversationStyle(style);
            pedestrian->GetAIStateStorage().SetConversationStyle(style);
            pedestrian->GetAIStateStorage().SetConversationRole(LivingWorld::tPedestrianStateStorage::eConversationRole_Sink);
            partnerPedestrian->GetAIStateStorage().SetConversationRole(LivingWorld::tPedestrianStateStorage::eConversationRole_Source);
            return;
        }

        rw::math::vpu::Vector3 partnerPosition = partnerPedestrian->GetPosition();
        if (pedestrian->GetAIStateStorage().GetConversationRole() == LivingWorld::tPedestrianStateStorage::eConversationRole_Sink)
        {
            // The sink walks to the partner.
            pedestrian->GetNavigation()->TargetExplicit(partnerPosition, LivingWorld::eNavTargetMode_ExplicitDoAStar);
            pedestrian->GetNavigation()->SetSeekSpeed(2.0f);
        }
        else if (pedestrian->GetAIStateStorage().GetConversationRole() == LivingWorld::tPedestrianStateStorage::eConversationRole_Source)
        {
            // The source waits.
            pedestrian->GetNavigation()->TargetExplicit(partnerPosition, LivingWorld::eNavTargetMode_ExplicitNoSeekNoAstar);
            pedestrian->GetNavigation()->SetSeekSpeed(0.0f);
        }

        if (pedestrian->GetAIStateStorage().GetConversationRole() == LivingWorld::tPedestrianStateStorage::eConversationRole_ReadyInPosition)
        {
            pedestrian->GetNavigation()->TargetExplicit(partnerPosition, LivingWorld::eNavTargetMode_ExplicitNoSeekNoAstar);
            pedestrian->GetNavigation()->SetSeekSpeed(0.0f);
            rw::math::vpu::Vector3 toPartner = Math::NormalizeSafe(partnerPosition - pedestrian->GetPosition());
            pedestrian->GetNavigation()->TargetExplicit(partnerPosition, LivingWorld::eNavTargetMode_ExplicitNoSeekNoAstar);
            pedestrian->GetNavigation()->SetSeekSpeed(0.0f);

            // Turned away again (beyond the cone widened by 10%): back to waiting.
            if (cosOfAngleToOtherEntity * 0.9f > rw::math::vpu::Dot(toPartner, pedestrian->GetTransform().GetZ())
                && pedestrian->GetPedAnimData().GetAIGraphInput().LocomotionTurnComplete)
            {
                pedestrian->GetAIStateStorage().SetConversationRole(LivingWorld::tPedestrianStateStorage::eConversationRole_Source);
            }
            else if (kShowPluginDebug)
            {
                tDebugOverlaySingleton::Get().DrawCircle(rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f) + pedestrian->GetPosition(), 0.1f, 5,
                                                         xcore::tRGBA::kPurple, xcore::tRGBA::kPurple, 12);
            }
        }
        else
        {
            rw::math::vpu::Vector3 toPartner = partnerPosition - pedestrian->GetPosition();
            const rw::math::vpu::VecFloat partnerDistance = rw::math::vpu::Magnitude(toPartner);
            toPartner = Math::NormalizeSafe(toPartner);
            if (distanceFromOtherEntity > partnerDistance)
            {
                pedestrian->GetNavigation()->TargetExplicit(partnerPosition, LivingWorld::eNavTargetMode_ExplicitNoSeekNoAstar);
                pedestrian->GetNavigation()->SetSeekSpeed(0.0f);
                if (rw::math::vpu::Dot(toPartner, pedestrian->GetTransform().GetZ()) > cosOfAngleToOtherEntity
                    && pedestrian->GetPedAnimData().GetAIGraphInput().LocomotionTurnComplete)
                {
                    pedestrian->GetAIStateStorage().SetConversationRole(LivingWorld::tPedestrianStateStorage::eConversationRole_ReadyInPosition);
                }
            }
            if (kShowPluginDebug)
            {
                Debug::DebugOverlay &debugOverlay = tDebugOverlaySingleton::Get();
                debugOverlay.DrawLine3D(pedestrian->GetPosition(), pedestrian->GetPosition() + toPartner * 4.0f, 1, xcore::tRGBA::kRed, 12);
                debugOverlay.DrawLine3D(pedestrian->GetPosition(), pedestrian->GetPosition() + pedestrian->GetTransform().GetZ() * 4.0f, 1,
                                        xcore::tRGBA::kBlue, 12);
            }
        }

        // Both greet in the conversation style.
        Audio::ePedestrianAudioState audioState = Audio::ePedestrianAudioState_PedestrianConverseNeutralGreet;
        switch (partnerPedestrian->GetAIStateStorage().GetConversationStyle())
        {
        case LivingWorld::tPedestrianStateStorage::eConversationStyle_Positive:
            audioState = Audio::ePedestrianAudioState_PedestrianConversePositiveGreet;
            break;
        case LivingWorld::tPedestrianStateStorage::eConversationStyle_Negative:
            audioState = Audio::ePedestrianAudioState_PedestrianConverseNegativeGreet;
            break;
        }
        partnerPedestrian->SetAudioState(audioState);
        pedestrian->SetAudioState(audioState);
    }

    // 0x82B98808
#line 1758
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetHeadTargeting().PopHeadTrackingMode();
    }

private:
    float distanceFromOtherEntity;
    float cosOfAngleToOtherEntity;
    float oddsneutral;
    float oddspositive;
    float oddsnegative;
    float timeout;
};

/// Behaviour "ExitConverse": ends a conversation: the "StopConverse" stage of the conversation intent starts and both
/// say goodbye in the conversation style.
class ExitConverse : public StateGraph::Behaviour
{
public:
    // 0x82B75C20
#line 1786
    ExitConverse(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82B988C8
#line 1792
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82BC86E0
#line 1797
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetAIStateStorage().SetConversationRole(LivingWorld::tPedestrianStateStorage::eConversationRole_ExitConversation);
        LivingWorld::cIntentGenPacket *conversePacket =
            pedestrian->GetAIStateStorage().GetMonitoredIntent(LivingWorld::tPedestrianStateStorage::kConverseRegistrationName);
        if (conversePacket != NULL)
        {
            // Stop monitoring, move on to "StopConverse" and let the intent system delete the packet.
            pedestrian->GetAIStateStorage().ClearMonitoredIntent(LivingWorld::tPedestrianStateStorage::kConverseRegistrationName);
            conversePacket->IncrementStageNumber();
            conversePacket->SetManagedPacket(true);
        }
    }

    // 0x82B988D8
#line 1814
    virtual void Update(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        Pedestrian *partnerPedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetBehaviourSource()->GetContainingEntity()));
        if (partnerPedestrian != NULL)
        {
            Audio::ePedestrianAudioState audioState = Audio::ePedestrianAudioState_PedestrianConverseNeutralBye;
            switch (partnerPedestrian->GetAIStateStorage().GetConversationStyle())
            {
            case LivingWorld::tPedestrianStateStorage::eConversationStyle_Positive:
                audioState = Audio::ePedestrianAudioState_PedestrianConversePositiveBye;
                break;
            case LivingWorld::tPedestrianStateStorage::eConversationStyle_Negative:
                audioState = Audio::ePedestrianAudioState_PedestrianConverseNegativeBye;
                break;
            }
            partnerPedestrian->SetAudioState(audioState);
            pedestrian->SetAudioState(audioState);
            pedestrian->GetNavigation()->TargetExplicit(partnerPedestrian->GetPosition(), LivingWorld::eNavTargetMode_ExplicitDoAStar);
            pedestrian->GetNavigation()->SetSeekSpeed(0.0f);
        }
    }

    // 0x82B98AD8
#line 1847
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetNavModifier(0).SetEnabled(true);
    }
};

/// Behaviour "Spectate": the pedestrian watches the skater's tricks (perception spectate events) and cheers: a short
/// cheer ("minCheerTime".."maxCheerTime" s) above the short threshold, a long one above the long threshold (the
/// "shortCheerThreshold"/"longCheerThreshold" attributes or the crowd thresholds of the audio system), stopping on a
/// wipeout; it gets bored after "boredomTime" seconds without a trick.
class Spectate : public StateGraph::Behaviour
{
public:
    /// The cheer chosen for a spectate event.
    enum eCheerType
    {
        eCheerStop = 0,
        eCheerNone = 1,
        eCheerShort = 2,
        eCheerLong = 3,
    };

    /// Per-pedestrian state: the spectate intent packet and the cheer in progress (delayed start, length, kind).
    class Data : public StateGraph::Instance
    {
    public:
        LivingWorld::cIntentGenPacket *mSpectatePacket;
        bool mIsCheering;
        float mDelayTimer;
        bool mDelaying;
        float mCheerTime;
        bool mIsLongCheer;
        Spectate::eCheerType mLastCheer;
        bool mWasWipeout;
        bool mWasTrickComplete;

        // 0x82BC8B30
#line 1882
        Data()
            : mSpectatePacket(NULL), mIsCheering(false), mDelayTimer(0.0f), mDelaying(false), mCheerTime(0.0f), mIsLongCheer(false),
              mLastCheer(eCheerNone), mWasWipeout(false), mWasTrickComplete(false)
        {
        }
    };

    // 0x82BC8828
#line 1899
    Spectate(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr), mBaseStage("Spectate")
    {
        mAllowableBoredomTime = 60.0f;
        if (attr.HasAttribute("boredomTime"))
            mAllowableBoredomTime = attr.GetFloat("boredomTime");
        mMaxShortCheer = attr.GetFloat("maxCheerTime", 7.0f);
        mMinShortCheer = attr.GetFloat("minCheerTime", 3.0f);
#line 1909
        XCORE_ASSERT_MSG(mMaxShortCheer >= mMinShortCheer, ("Spectate -- Max Cheer Time < Min Cheer Time"));
        mTimeToWaitAfterCheer = attr.GetFloat("waitTimeAfterCheer", 2.0f);
        mBaseStage.SetUseLocoIntents(true);
        mBaseStage.SetRotateToTarget(false);
        mbUseAudioThresholds = attr.GetBool("useAudioThresholds", false);
        if (!mbUseAudioThresholds)
        {
#line 1920
            XCORE_ASSERT(attr.HasAttribute( "shortCheerThreshold" ));
            XCORE_ASSERT(attr.HasAttribute( "longCheerThreshold" ));
            mShortCheerThreshold = attr.GetFloat("shortCheerThreshold");
            mLongCheerThreshold = attr.GetFloat("longCheerThreshold");
        }
    }

    // 0x82BC8BB8
#line 1931
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new Data;
    }

    // 0x82BC9048
#line 1936
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetAIStateStorage().SetTimer(LivingWorld::eTimerType_SpectatorBoredomTimer, mAllowableBoredomTime);
        Data *data = context.GetInstance<Data>();
        data->mSpectatePacket = new (kMemCategory_LivingWorld, "Spectate IntentPacket", EA::Allocator::MEM_PERM) LivingWorld::cIntentGenPacket(false);
        data->mSpectatePacket->AddPacketStage(mBaseStage);
        pedestrian->SuggestNextIntent(data->mSpectatePacket);
        pedestrian->GetHeadTargeting().PushHeadTrackingMode(LivingWorld::cLivingWorldHeadTracking::eHeadTrackingTarget_SkaterCenterOfMass);
    }

    // 0x82BC9188
#line 1958
    virtual void Update(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        Data *data = context.GetInstance<Data>();

        // A higher priority intent cleared the spectate packet: queue it again.
        if (data->mSpectatePacket->GetPacketState() == LivingWorld::cIntentGenPacket::ePacketState_ClearedByHighPriority)
            pedestrian->SuggestNextIntent(data->mSpectatePacket);
        pedestrian->SetAudioState(Audio::ePedestrianAudioState_PedestrianWandering);

        // A cheer waits for its random delay, then starts (the cheer stage follows the base stage).
        if (data->mDelaying)
        {
            if ((data->mDelayTimer -= context.GetController()->GetDeltaTime()) <= 0.0f
                && data->mSpectatePacket->GetActivePacketStage() == mBaseStage)
            {
                data->mSpectatePacket->IncrementStageNumber();
                data->mDelaying = false;
                data->mIsCheering = true;
                pedestrian->GetAIStateStorage().SetTimer(LivingWorld::eTimerType_SpectatorCheerTimer, data->mCheerTime);
                return;
            }
        }

        // A running cheer: the long one plays until its stage ends, the short one for the cheer timer.
        if (data->mIsCheering)
        {
            bool cheerOver = true;
            if (data->mIsLongCheer)
            {
                pedestrian->SetAudioState(Audio::ePedestrianAudioState_PedestrianLongCheer);
                if (data->mSpectatePacket->GetActivePacketStage() == mBaseStage)
                {
                    if (data->mSpectatePacket->GetPacketStageCount() > 1)
                        data->mSpectatePacket->RemovePacketStage();
                }
                else
                {
                    cheerOver = false;
                }
            }
            else if (pedestrian->GetAIStateStorage().GetTimer(LivingWorld::eTimerType_SpectatorCheerTimer) > 0.0f)
            {
                pedestrian->SetAudioState(Audio::ePedestrianAudioState_PedestrianShortCheer);
                cheerOver = false;
            }
            else if (data->mSpectatePacket->GetPacketStageCount() > 1)
            {
                data->mSpectatePacket->DecrementStageNumber();
                data->mSpectatePacket->RemovePacketStage();
            }
            if (cheerOver)
            {
                data->mIsCheering = false;
                pedestrian->GetAIStateStorage().SetTimer(LivingWorld::eTimerType_WaitAfterCheer, mTimeToWaitAfterCheer);
            }
        }

        pedestrian->GetNavigation()->SetSeekSpeed(0.0f);
        float cheerTime = 0.0f;
        bool trickComplete = false;
        pedestrian->SetIsNavigating(false);
        Spectate::eCheerType cheer = eCheerNone;
        bool wipeout = false;

        if (!pedestrian->GetPerception()->HasSpectateEvent()
            || pedestrian->GetAIStateStorage().GetTimer(LivingWorld::eTimerType_WaitAfterCheer) > 0.0f)
        {
            data->mWasTrickComplete = false;
            data->mWasWipeout = false;
            return;
        }

        const AI::IPerception::tSpectateEvent &spectateEvent = pedestrian->GetPerception()->GetLastSpectateEvent();
        int score = spectateEvent.mScore;
        bool wipedOut = spectateEvent.mWipedOut;
        int shortCheerThreshold;
        int longCheerThreshold;
        if (mbUseAudioThresholds)
        {
            int maxCheer;
            unsigned int maxOhh;
            float npcHandicap;
            SingletonHolder<Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Audio::AudioSystem> >::Get().GetCrowdThresholds(maxCheer, maxOhh, npcHandicap);
            shortCheerThreshold = maxOhh;
            longCheerThreshold = maxCheer;
        }
        else
        {
            shortCheerThreshold = (int)mShortCheerThreshold;
            longCheerThreshold = (int)mLongCheerThreshold;
        }

        if (wipedOut)
        {
            wipeout = true;
            pedestrian->GetAIStateStorage().SetTimer(LivingWorld::eTimerType_SpectatorBoredomTimer, mAllowableBoredomTime);
            cheer = eCheerStop;
            pedestrian->SetAudioState(Audio::ePedestrianAudioState_PedestrianStopCheer);
        }
        else if (score > shortCheerThreshold)
        {
            trickComplete = true;
            pedestrian->GetAIStateStorage().SetTimer(LivingWorld::eTimerType_SpectatorBoredomTimer, mAllowableBoredomTime);
            if (score > longCheerThreshold)
            {
                cheer = eCheerLong;
            }
            else
            {
                cheer = eCheerShort;
                cheerTime = LivingWorld::Manager::LWRand() * (mMaxShortCheer - mMinShortCheer) + mMinShortCheer;
            }
        }
        data->mWasTrickComplete = trickComplete;
        data->mWasWipeout = wipeout;
        data->mLastCheer = cheer;

        LivingWorld::cIntentGenPacketStage cheerStage;
        cheerStage.SetRotateToTarget(false);
        if (cheer == eCheerShort)
            cheerStage.SetAnimIntent("SpectateCheerShort");
        else if (cheer == eCheerLong)
            cheerStage.SetAnimIntent("SpectateCheerLong");

        if (data->mIsCheering)
        {
            if (cheer == eCheerStop)
            {
                pedestrian->SetAudioState(Audio::ePedestrianAudioState_PedestrianStopCheer);
                pedestrian->GetAIStateStorage().SetTimer(LivingWorld::eTimerType_SpectatorCheerTimer, 0.0f);
            }
        }
        else if (cheer != eCheerNone && !data->mDelaying)
        {
            // Start the cheer after a random delay, at a random frame so the crowd does not cheer in sync.
            pedestrian->GetAnimData().PedAnimData.GetMotionGraphInput().AnimFrameOffset = LivingWorld::Manager::LWRand() * 0.25f;
            data->mSpectatePacket->AddPacketStage(cheerStage);
            data->mCheerTime = cheerTime;
            data->mIsLongCheer = cheer == eCheerLong;
            data->mDelaying = true;
            data->mDelayTimer = LivingWorld::Manager::LWRand() * kSpectateMaxDelay;
        }
    }

    // 0x82BC8CE0
#line 2160
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->ClearAllIntents();
        Data *data = context.GetInstance<Data>();
        delete data->mSpectatePacket;
        data->mSpectatePacket = NULL;

        LivingWorld::IBehaviourSource *source = context.GetBehaviourSource();
        if (source != NULL)
            pedestrian->GetNavigation()->TargetExplicit(source->GetPosition(), LivingWorld::eNavTargetMode_ExplicitDoAStar);
        pedestrian->GetNavigation()->SetSeekSpeed(0.0f);
        pedestrian->GetHeadTargeting().PopHeadTrackingMode();

        // Left without a trick for the whole boredom time: bored.
        if (!(pedestrian->GetAIStateStorage().GetTimer(LivingWorld::eTimerType_SpectatorBoredomTimer) > 0.0f))
            pedestrian->SetAudioState(Audio::ePedestrianAudioState_PedestrianBored);
    }

private:
    LivingWorld::cIntentGenPacketStage mBaseStage;
    float mAllowableBoredomTime;
    float mMinShortCheer;
    float mMaxShortCheer;
    float mTimeToWaitAfterCheer;
    bool mbUseAudioThresholds;
    float mShortCheerThreshold;
    float mLongCheerThreshold;
};

/// Behaviour "StopSpectate": suggests the managed "SpectateStop" intent.
class StopSpectate : public StateGraph::Behaviour
{
public:
    // 0x82B75C88
#line 2218
    StopSpectate(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82B98B88
#line 2222
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82BC9808
#line 2227
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        LivingWorld::cIntentGenPacket *stopPacket = new (kMemCategory_LivingWorld, "SpectateStop IntentPacket", EA::Allocator::MEM_PERM) LivingWorld::cIntentGenPacket(true);
        LivingWorld::cIntentGenPacketStage stopStage("SpectateStop");
        stopPacket->AddPacketStage(stopStage);
        pedestrian->SuggestNextIntent(stopPacket);
    }

    // 0x82B75CD8
#line 2241
    virtual void Update(StateGraph::Context &context) const
    {
    }

    // 0x82B75CE0
#line 2246
    virtual void End(StateGraph::Context &context) const
    {
    }
};

/// Behaviour "LockAndTargetWayPoint": the pedestrian locks the first unlocked waypoint of the behaviour source (a
/// waypoint group) and walks to it.
class LockAndTargetWayPoint : public StateGraph::Behaviour
{
public:
    // 0x82B75D00
#line 2263
    LockAndTargetWayPoint(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82B98B98
#line 2267
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B98BA8
#line 2272
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetNavigation()->SetArrivalRadius(0.2f);
        if (pedestrian->GetCurrentWaypoint() == NULL)
        {
            Waypoint *waypoint = static_cast<WaypointGroup *>(context.GetBehaviourSource())->GetFirstUnlockedWaypoint();
            if (waypoint != NULL)
            {
                pedestrian->SetCurrentWaypoint(*waypoint);
                waypoint->LockWaypoint(pedestrian);
            }
        }
    }

    // 0x82B98D08
#line 2291
    virtual void Update(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        if (pedestrian->GetCurrentWaypoint() != NULL)
        {
            Waypoint *waypoint = pedestrian->GetCurrentWaypoint();
            pedestrian->GetNavigation()->TargetExplicit(waypoint->GetLocation(), LivingWorld::eNavTargetMode_ExplicitDoAStar);
        }
        else
        {
            Waypoint *waypoint = static_cast<WaypointGroup *>(context.GetBehaviourSource())->GetFirstUnlockedWaypoint();
            if (waypoint != NULL)
            {
                pedestrian->SetCurrentWaypoint(*waypoint);
                waypoint->LockWaypoint(pedestrian);
            }
        }
        pedestrian->GetNavigation()->SetSeekSpeed(2.0f);
    }

    // 0x82B75D50
#line 2314
    virtual void End(StateGraph::Context &context) const
    {
    }
};

/// Behaviour "UnlockWaypoint": the pedestrian releases its waypoint and keeps walking to it.
class UnlockWaypoint : public StateGraph::Behaviour
{
public:
    // 0x82B75D70
#line 2327
    UnlockWaypoint(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82B98EB8
#line 2331
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B98EC8
#line 2336
    virtual void Begin(StateGraph::Context &context) const
    {
        const Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        if (pedestrian->GetCurrentWaypoint() != NULL)
            pedestrian->GetCurrentWaypoint()->UnLockWaypoint(pedestrian);
    }

    // 0x82B98F78
#line 2345
    virtual void Update(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        Waypoint *waypoint = pedestrian->GetCurrentWaypoint();
        pedestrian->GetNavigation()->TargetExplicit(waypoint->GetLocation(), LivingWorld::eNavTargetMode_ExplicitDoAStar);
        pedestrian->GetNavigation()->SetSeekSpeed(2.0f);
    }

    // 0x82B75DC0
#line 2353
    virtual void End(StateGraph::Context &context) const
    {
    }
};

/// Behaviour "Patrol": the pedestrian (a security guard) patrols the waypoints on the navigation mesh at speed 8.
class Patrol : public StateGraph::Behaviour
{
public:
    // 0x82B75DE0
#line 2367
    Patrol(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82B99090
#line 2371
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B990A0
#line 2376
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->SwitchNavigationMode(LivingWorld::INavigation::eNavigationType_Mesh);
        pedestrian->SwitchTargetingMode(LivingWorld::ITargetIterator::eTargetingModeType_Waypoint);
        if (pedestrian->GetCurrentWaypoint() != NULL)
            pedestrian->GetCurrentWaypoint()->UnLockWaypoint(pedestrian);
    }

    // 0x82B99188
#line 2387
    virtual void Update(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetNavigation()->SetTargetMode(LivingWorld::eNavTargetMode_Auto);
        pedestrian->GetNavigation()->SetSeekSpeed(8.0f);
    }

    // 0x82B75E30
#line 2394
    virtual void End(StateGraph::Context &context) const
    {
    }
};

/// Behaviour "PlayerRecognition": the pedestrian recognises the skater: at random (or forced by the debug variables)
/// a positive ("PlayerRecPos", by hero rank) or negative ("PlayerRecNeg", by anti-hero rank) reaction.
class PlayerRecognition : public StateGraph::Behaviour
{
public:
    // 0x82B75E50
#line 2407
    PlayerRecognition(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82B99270
#line 2411
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82BC9920
#line 2416
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pPed = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        if (pPed == NULL)
            return;

        pPed->SetIsNavigating(false);

        BE::ProfileBackEnd::eProgressionRank heroRank;
        BE::ProfileBackEnd::eProgressionRank antiHeroRank;
        if (static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGameInfo().gameMode == BE::CommonBackEnd::GM_SinglePlayer)
        {
            BE::ProfileBackEnd *profileBackEnd = static_cast<BE::ProfileBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE));
#line 2433
            XCORE_ASSERT(profileBackEnd);
            heroRank = profileBackEnd->GetHeroRank();
            antiHeroRank = profileBackEnd->GetAntiHeroRank();
        }
        else
        {
            // Outside single player the skater counts as a pro either way.
            heroRank = BE::ProfileBackEnd::eProgressionRank_Pro;
            antiHeroRank = BE::ProfileBackEnd::eProgressionRank_Pro;
        }

        unsigned int reaction = (unsigned int)(LivingWorld::Manager::LWRand() * 2.0f);
        const char *recognitionAnim;
        if (!kDebugAlwaysChooseAntiHero && (kDebugAlwaysChooseHero || reaction != 0))
        {
            recognitionAnim = "PlayerRecPos";
            switch (heroRank)
            {
            case BE::ProfileBackEnd::eProgressionRank_Unknown:
            case BE::ProfileBackEnd::eProgressionRank_Amateur:
                pPed->SetAudioState(Audio::ePedestrianAudioState_RecognitionHeroOne);
                break;
            case BE::ProfileBackEnd::eProgressionRank_Pro:
                pPed->SetAudioState(Audio::ePedestrianAudioState_RecognitionHeroTwo);
                break;
            case BE::ProfileBackEnd::eProgressionRank_Icon:
                pPed->SetAudioState(Audio::ePedestrianAudioState_RecognitionHeroThree);
                break;
            }
        }
        else
        {
            recognitionAnim = "PlayerRecNeg";
            switch (antiHeroRank)
            {
            case BE::ProfileBackEnd::eProgressionRank_Unknown:
            case BE::ProfileBackEnd::eProgressionRank_Amateur:
                pPed->SetAudioState(Audio::ePedestrianAudioState_RecognitionAntiHeroOne);
                break;
            case BE::ProfileBackEnd::eProgressionRank_Pro:
                pPed->SetAudioState(Audio::ePedestrianAudioState_RecognitionAntiHeroTwo);
                break;
            case BE::ProfileBackEnd::eProgressionRank_Icon:
                pPed->SetAudioState(Audio::ePedestrianAudioState_RecognitionAntiHeroThree);
                break;
            }
        }

        Util::FastString<36> channelAnim(recognitionAnim);
        Anim::IAnimRemap *animRemap;
        if (context.GetEntity()->QueryInterface(&animRemap))
            animRemap->RemapAnim(recognitionAnim, channelAnim);
        if (pPed->GetPedAnimData().CanPlayChannelAnim())
            pPed->GetPedAnimData().PlayChannelAnim(channelAnim, 0.2f, 0.2f, false);
        pPed->GetHeadTargeting().PushHeadTrackingMode(LivingWorld::cLivingWorldHeadTracking::eHeadTrackingTarget_SkaterCenterOfMass);
    }

    // 0x82B99280
#line 2522
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetHeadTargeting().PopHeadTrackingMode();
    }
};

/// Behaviour "AttemptTakeDown": the pedestrian (security guard) tries to take the skater down: a "DoTakeDown" intent
/// with the take-down type's animation towards the predicted skater position ("targetAheadTime"), then the
/// "TakedownFailed" or "TakedownSuccessful" stage; a dive trips the skater with chance "tripChance".
class AttemptTakeDown : public StateGraph::Behaviour
{
public:
    /// Index of the take down's result stage in the packet ("TakedownFailed", replaced by "TakedownSuccessful").
    static const int kSuccessFailPacketIndex = 1;

    /// Per-pedestrian state: the take down intent packet (monitored under kTakedownRegistrationName on End).
    class Data : public StateGraph::Instance
    {
    public:
        LivingWorld::cIntentGenPacket *mTakedownPacket;

        // 0x82B99340
#line 2534
        Data() : mTakedownPacket(NULL)
        {
        }
    };

    // 0x82B75EB8
#line 2544
    AttemptTakeDown(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mTargetAheadTime(attr.GetFloat("targetAheadTime")), mTripChance(attr.GetFloat("tripChance", 0.35f)) {}

    // 0x82B99390
#line 2548
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new Data;
    }

    // 0x82BCA690
#line 2553
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pPed = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));

        LivingWorld::cIntentGenPacket *takedownPacket = new (kMemCategory_LivingWorld, "DoTakeDown IntentPacket", EA::Allocator::MEM_PERM) LivingWorld::cIntentGenPacket(false);
        {
            LivingWorld::cIntentGenPacketStage takedownStage("DoTakeDown");
            if (TheSimulation::Get().GetSkaterManager().FindByIndex(TheSimulation::Get().GetSkaterManager().GetLocalIndex()) != NULL)
            {
                Pedestrian::eTakeDownType takeDownType = pPed->GetAIStateStorage().mTakeDownType;
                if (takeDownType != Pedestrian::eTakeDownType_NOTAKEDOWN)
                {
                    pPed->GetNavigation()->TargetExplicit(pPed->GetAIStateStorage().mTakeDownTarget, LivingWorld::eNavTargetMode_ExplicitDoAStar);
                    takedownStage.AddAnimIntent(Pedestrian::sTakeDownData[takeDownType].attrib);
                }
                pPed->GetAIStateStorage().mIsDivingTakedown = Pedestrian::sTakeDownData[takeDownType].dive;
            }
            takedownPacket->AddPacketStage(takedownStage);
        }
        {
            LivingWorld::cIntentGenPacketStage failedStage("TakedownFailed");
            failedStage.SetRotateToTarget(false);
            takedownPacket->AddPacketStage(failedStage);
        }
        context.GetInstance<Data>()->mTakedownPacket = takedownPacket;
        pPed->SuggestNextIntent(takedownPacket);
        pPed->SetTakedownStatus(LivingWorld::eTakedownStatus_NotComplete);
#line 2589
        XCORE_ASSERT(pPed->GetLivingWorldCollision() != 0);
        pPed->GetLivingWorldCollision()->SetRequiredToBeginColliding(false);
        pPed->GetHeadTargeting().PushHeadTrackingMode(LivingWorld::cLivingWorldHeadTracking::eHeadTrackingTarget_SkaterCenterOfMass);
        pPed->GetAIStateStorage().SetTimer(LivingWorld::eTimerType_AttemptTakeDownTimeout, 5.0f);
    }

    // 0x82BCAA20
#line 2599
    virtual void Update(StateGraph::Context &context) const
    {
        Pedestrian *pPedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        Data *data = context.GetInstance<Data>();

        Actor *skater = TheSimulation::Get().GetSkaterManager().FindByIndex(TheSimulation::Get().GetSkaterManager().GetLocalIndex());
        if (skater == NULL)
            return;

        if (kDebugTakeDownCollisionPrediction)
        {
            Pedestrian::eTakeDownType takeDownType = pPedestrian->GetAIStateStorage().mTakeDownType;
            tDebugOverlaySingleton::Get().DrawText2DPersistent(480, 400, xcore::tRGBA::kOrange, true, 120, "Attempting TakeDown: %s",
                                                               Pedestrian::sTakeDownData[takeDownType].szDebugString);
        }

        // The take down's result is decided once the packet runs: its first stage over (failed) or a collision
        // with the skater started (successful).
        if (data->mTakedownPacket->GetPacketState() != LivingWorld::cIntentGenPacket::ePacketState_InQueue)
        {
            if (pPedestrian->GetTakedownStatus() != LivingWorld::eTakedownStatus_SuccessWaitForAnim)
            {
#line 2630
                XCORE_ASSERT(pPedestrian->GetLivingWorldCollision() != 0);
                if (data->mTakedownPacket->GetActiveStageNumber() == kSuccessFailPacketIndex)
                {
                    pPedestrian->SetTakedownStatus(LivingWorld::eTakedownStatus_Fail);
                    // A missed dive may still trip the skater.
                    if (pPedestrian->GetAIStateStorage().mIsDivingTakedown && mTripChance >= LivingWorld::Manager::LWRand())
                    {
                        pPedestrian->GetLivingWorldCollision()->SetRequiredToBeginColliding(true);
                        pPedestrian->SetPedCollisionInfo(ePedCollisionForce_Knockdown, ePedCollisionDirection_FromBack);
                    }
                }
                else if (pPedestrian->GetLivingWorldCollision()->IsRequiredToBeginColliding())
                {
                    pPedestrian->SetTakedownStatus(LivingWorld::eTakedownStatus_SuccessWaitForAnim);
                    LivingWorld::cIntentGenPacketStage successStage("TakedownSuccessful");
                    successStage.SetRotateToTarget(false);
                    data->mTakedownPacket->SetPacketStage(successStage, kSuccessFailPacketIndex);
                    Actor *takenDownSkater = TheSimulation::Get().GetSkaterManager().FindByIndex(TheSimulation::Get().GetSkaterManager().GetLocalIndex());
                    if (takenDownSkater != NULL)
                        takenDownSkater->LivingWorldWipeOut(pPedestrian->GetPosition());
                    pPedestrian->GetLivingWorldCollision()->SetRequiredToBeginColliding(false);
                }
            }
            else if (data->mTakedownPacket->GetActiveStageNumber() == kSuccessFailPacketIndex)
            {
                pPedestrian->SetTakedownStatus(LivingWorld::eTakedownStatus_Success);
            }
        }

        pPedestrian->GetNavigation()->TargetExplicit(skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass(),
                                                     LivingWorld::eNavTargetMode_ExplicitDoAStar);
    }

    // 0x82BE3FE0
#line 2690
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetNavigation()->ClearDebugTuningVelocityOverride();
        // The result conditions watch the packet under the take down registration name.
        Data *data = context.GetInstance<Data>();
        pedestrian->GetAIStateStorage().RegisterIntentMonitor(LivingWorld::tPedestrianStateStorage::kTakedownRegistrationName, data->mTakedownPacket);
        data->mTakedownPacket = NULL;
        pedestrian->GetHeadTargeting().PopHeadTrackingMode();
    }

private:
    rw::math::vpu::VecFloat mTargetAheadTime;
    float mTripChance;
};

/// Behaviour "TakeDownFailure": the skater evaded the take down (debug text); ends the monitored take down packet.
class TakeDownFailure : public StateGraph::Behaviour
{
public:
    // 0x82B75FA0
#line 2715
    TakeDownFailure(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82B99498
#line 2719
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B994A8
#line 2724
    virtual void Begin(StateGraph::Context &context) const
    {
        tDebugOverlaySingleton::Get().DrawText2DPersistent(480, 360, xcore::tRGBA::kRed, true, 120, "You EVADED the Take Down!");
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetHeadTargeting().PushHeadTrackingMode(LivingWorld::cLivingWorldHeadTracking::eHeadTrackingTarget_SkaterCenterOfMass);
    }

    // 0x82BCAEE0
#line 2733
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetHeadTargeting().PopHeadTrackingMode();
        // Stop monitoring the take down packet; the intent system deletes it while it is queued or running.
        LivingWorld::cIntentGenPacket *takedownPacket =
            pedestrian->GetAIStateStorage().GetMonitoredIntent(LivingWorld::tPedestrianStateStorage::kTakedownRegistrationName);
        if (takedownPacket != NULL)
        {
            pedestrian->GetAIStateStorage().ClearMonitoredIntent(LivingWorld::tPedestrianStateStorage::kTakedownRegistrationName);
            if (takedownPacket->GetPacketState() == LivingWorld::cIntentGenPacket::ePacketState_Active
                || takedownPacket->GetPacketState() == LivingWorld::cIntentGenPacket::ePacketState_InQueue)
                takedownPacket->SetManagedPacket(true);
            else
                delete takedownPacket;
        }
    }
};

/// Behaviour "TakeDownSuccess": the take down worked: the skater wipes out, the pedestrian stands over it.
class TakeDownSuccess : public StateGraph::Behaviour
{
public:
    // 0x82B76050
#line 2755
    TakeDownSuccess(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82B995F8
#line 2759
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B99608
#line 2764
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetAIStateStorage().SetTimer(LivingWorld::eTimerType_TakeDownSuccessTimeout, 5.0f);
        Actor *skater = TheSimulation::Get().GetSkaterManager().FindByIndex(TheSimulation::Get().GetSkaterManager().GetLocalIndex());
        if (skater != NULL)
            skater->LivingWorldWipeOut(pedestrian->GetPosition());
        pedestrian->GetHeadTargeting().PushHeadTrackingMode(LivingWorld::cLivingWorldHeadTracking::eHeadTrackingTarget_SkaterCenterOfMass);
    }

    // 0x82B99808
#line 2780
    virtual void Update(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetNavigation()->SetRampedSpeed(0.0f);
        pedestrian->GetNavigation()->SetSeekSpeed(0.0f);
        Actor *skater = TheSimulation::Get().GetSkaterManager().FindByIndex(TheSimulation::Get().GetSkaterManager().GetLocalIndex());
        pedestrian->GetNavigation()->TargetExplicit(skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass(),
                                                    LivingWorld::eNavTargetMode_ExplicitNoSeekNoAstar);
        pedestrian->GetLivingWorldCollision()->SetRequiredToBeginColliding(false);
    }

    // 0x82BCB058
#line 2794
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetHeadTargeting().PopHeadTrackingMode();
        // Stop monitoring the take down packet; the intent system deletes it while it is queued or running.
        LivingWorld::cIntentGenPacket *takedownPacket =
            pedestrian->GetAIStateStorage().GetMonitoredIntent(LivingWorld::tPedestrianStateStorage::kTakedownRegistrationName);
        if (takedownPacket != NULL)
        {
            pedestrian->GetAIStateStorage().ClearMonitoredIntent(LivingWorld::tPedestrianStateStorage::kTakedownRegistrationName);
            if (takedownPacket->GetPacketState() == LivingWorld::cIntentGenPacket::ePacketState_Active
                || takedownPacket->GetPacketState() == LivingWorld::cIntentGenPacket::ePacketState_InQueue)
                takedownPacket->SetManagedPacket(true);
            else
                delete takedownPacket;
        }
    }
};

/// Behaviour "WanderAmbience": every "ambiencetestinterval" seconds a wandering pedestrian may ("oddsofdoingambienceontest"
/// percent) do an ambient action: answer its cell phone for "cellphonelength" seconds (half the time, when it has
/// one) or play the "Ambient" channel animation.
class WanderAmbience : public StateGraph::Behaviour
{
public:
    float mAmbiencetestinterval;
    float mOddsofdoingambienceontest;
    float mCellPhoneLength;

    // 0x82B760B8
#line 2821
    WanderAmbience(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr)
    {
        mAmbiencetestinterval = attr.GetFloat("ambiencetestinterval");
        mOddsofdoingambienceontest = attr.GetFloat("oddsofdoingambienceontest");
        mCellPhoneLength = attr.GetFloat("cellphonelength", 10.0f);
    }

    // 0x82B99A60
#line 2828
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B99A70
#line 2833
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        if (pedestrian != NULL)
            pedestrian->GetAIStateStorage().SetTimer(LivingWorld::eTimerType_AmbientBehaviourTimer, mAmbiencetestinterval);
    }

    // 0x82BCB1D0
#line 2844
    virtual void Update(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        LivingWorld::tPedestrianStateStorage &storage = pedestrian->GetAIStateStorage();
        cPedAnimData &pedAnimData = pedestrian->GetPedAnimData();

        if (storage.mOnCellPhone)
        {
            if (storage.GetTimer(LivingWorld::eTimerType_CellPhoneTimer) > 0.0f)
            {
                pedestrian->SetAudioState(Audio::ePedestrianAudioState_PedestrianOnCellPhone);
                return;
            }

            // The call is over: hang up.
            const char *outAnim = "ConverseCellRightOut"; Util::FastString<36> outChannelAnim(outAnim);
            Anim::IAnimRemap *animRemap;
            if (context.GetEntity()->QueryInterface(&animRemap))
                animRemap->RemapAnim(outAnim, outChannelAnim);
            pedAnimData.TransitionChannelAnim(outChannelAnim, 0.1f, 0.0f, 0.2f, false);
            storage.mOnCellPhone = false;
            pedestrian->SetAudioState(Audio::ePedestrianAudioState_PedestrianCellGoodBye);
            pedestrian->GetAIStateStorage().SetTimer(LivingWorld::eTimerType_AmbientBehaviourTimer, mAmbiencetestinterval);
            return;
        }

        if (storage.GetTimer(LivingWorld::eTimerType_AmbientBehaviourTimer) > 0.0f)
            return;
        if (!pedAnimData.CanPlayChannelAnim())
            return;

        pedestrian->GetAIStateStorage().SetTimer(LivingWorld::eTimerType_AmbientBehaviourTimer, mAmbiencetestinterval);
        if (LivingWorld::Manager::LWRand() * 100.0f > mOddsofdoingambienceontest)
            return;

        float actionRoll = LivingWorld::Manager::LWRand() * 100.0f;
        if (pedestrian->HasCellPhone())
        {
            if (actionRoll >= 50.0f)
                return;

            // Answer the phone: "ConverseCellRightInto", then the "ConverseCellRightCyc" cycle.
            const char *intoAnim = "ConverseCellRightInto"; Util::FastString<36> intoChannelAnim(intoAnim);
            const char *cycleAnim = "ConverseCellRightCyc"; Util::FastString<36> cycleChannelAnim(cycleAnim);
            Anim::IAnimRemap *animRemap;
            if (context.GetEntity()->QueryInterface(&animRemap))
            {
                animRemap->RemapAnim(intoAnim, intoChannelAnim);
                animRemap->RemapAnim(cycleAnim, cycleChannelAnim);
            }
            pedAnimData.PlayChannelAnim(intoChannelAnim, 0.2f, 0.0f, false);
            pedAnimData.SequenceChannelAnim(cycleChannelAnim, 0.0f, 0.0f, true);
            storage.SetTimer(LivingWorld::eTimerType_CellPhoneTimer, mCellPhoneLength);
            storage.mOnCellPhone = true;
            pedestrian->SetAudioState(Audio::ePedestrianAudioState_PedestrianCellHello);
            return;
        }

        const char *ambientAnim = "Ambient"; Util::FastString<36> ambientChannelAnim(ambientAnim);
        Anim::IAnimRemap *animRemap;
        if (context.GetEntity()->QueryInterface(&animRemap))
            animRemap->RemapAnim(ambientAnim, ambientChannelAnim);
        pedAnimData.PlayChannelAnim(ambientChannelAnim, 0.2f, 0.0f, false);
    }

    // 0x82BCDB60
#line 2937
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        if (!pedestrian->GetAIStateStorage().mOnCellPhone)
            return;

        // Leaving the state on the phone: hang up.
        const char *outAnim = "ConverseCellRightOut"; Util::FastString<36> outChannelAnim(outAnim);
        Anim::IAnimRemap *animRemap;
        if (context.GetEntity()->QueryInterface(&animRemap))
            animRemap->RemapAnim(outAnim, outChannelAnim);
        pedestrian->GetPedAnimData().TransitionChannelAnim(outChannelAnim, 0.1f, 0.0f, 0.2f, false);
        pedestrian->GetAIStateStorage().mOnCellPhone = false;
    }
};

/// Behaviour "CollisionNearbyReaction": the pedestrian reacts to a collision nearby (a witness shout when it was a
/// knock down) while mbRespondingToCollisionNearby is set.
class CollisionNearbyReaction : public StateGraph::Behaviour
{
public:
    // 0x82B761C0
#line 2970
    CollisionNearbyReaction(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82B99B10
#line 2974
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B99B20
#line 2979
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        if (pedestrian != NULL)
            pedestrian->GetAIStateStorage().mbRespondingToCollisionNearby = true;
    }

    // 0x82B99BB8
#line 2988
    virtual void Update(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        if (pedestrian != NULL && pedestrian->GetAIStateStorage().mCollisionNearbyForce == ePedCollisionForce_Knockdown)
            pedestrian->SetAudioState(Audio::ePedestrianAudioState_PedestrianWitnessCollision);
    }

    // 0x82B99C68
#line 3001
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        if (pedestrian != NULL)
        {
            pedestrian->GetAIStateStorage().mColliderNearby = -1;
            pedestrian->GetAIStateStorage().mbRespondingToCollisionNearby = false;
        }
    }
};

/// Behaviour "DoGather": the pedestrian heads for the first free waypoint of the gathering area (the behaviour
/// source) and gathers there for "timeout" seconds (the gather timer).
class DoGather : public StateGraph::Behaviour
{
public:
    // 0x82B76228
#line 3018
    DoGather(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr), mTimeout(attr.GetFloat("timeout")) {}

    // 0x82B99D08
#line 3023
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B99D18
#line 3028
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        if (pedestrian != NULL)
        {
            Waypoint *waypoint = static_cast<WaypointGroup &>(*context.GetBehaviourSource()).GetFirstUnlockedWaypoint();
            if (waypoint != NULL)
                pedestrian->SetCurrentWaypoint(*waypoint);
            pedestrian->GetAIStateStorage().SetTimer(LivingWorld::eTimerType_GatherTimer, mTimeout);
        }
    }

    // 0x82B762B0
#line 3047
    virtual void Update(StateGraph::Context &context) const
    {
    }

private:
    float mTimeout;
};

/// Behaviour "RunFromHonker": the pedestrian runs from the vehicle honking at it, sideways away from the vehicle's
/// path (to the side of the vehicle it is on); "timeout" bounds the flight.
class RunFromHonker : public StateGraph::Behaviour
{
public:
    // 0x82B762D0
#line 3064
    RunFromHonker(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr), mTimeout(attr.GetFloat("timeout")) {}

    // 0x82B99E18
#line 3069
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B99E28
#line 3074
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        if (pedestrian != NULL)
            pedestrian->SwitchTargetingMode(LivingWorld::ITargetIterator::eTargetingModeType_VehicleFlee);
    }

    // 0x82B99EC0
#line 3085
    virtual void Update(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        if (pedestrian == NULL)
            return;
        LivingWorld::tPedestrianStateStorage &storage = pedestrian->GetAIStateStorage();
        if (storage.mHonkingVehicleId == -1)
            return;

#line 3098
        Vehicle *vehicle = TheSimulation::Get().GetLivingWorldManager().GetVehicle(storage.mHonkingVehicleId);
        if (vehicle != NULL)
        {
#line 3105
            rw::math::vpu::Vector3 pedPosition = pedestrian->GetPosition();
            {
                // Away from the vehicle's path: at right angles to its heading, in the ground plane.
#line 3108
                rw::math::vpu::Vector3 vehicleHeading = rw::math::vpu::Normalize(vehicle->GetVelocity());
                rw::math::vpu::Vector3 vehiclePosition = vehicle->GetPosition();
                {
#line 3113
                    static float maxSpeed = 1.8f;
                    rw::math::vpu::Vector3 fleeDirection =
                        rw::math::vpu::Cross(vehicleHeading, rw::math::vpu::Vector3(0.0f, -1.0f, 0.0f)) * maxSpeed;
                    fleeDirection = rw::math::vpu::Normalize(fleeDirection);

                    // Flee to the side of the vehicle's path the pedestrian is on: the signed distance from the
                    // plane through the vehicle with normal sideNormal (its offset is a per-component dot product in
                    // the binary, a Dot for the pedestrian's side).
#line 3125
                    const rw::math::vpu::Vector3 sideNormal = rw::math::vpu::Normalize(fleeDirection);
                    rw::math::vpu::Vector3 fleeTarget;
                    const rw::math::vpu::Vector3 fleeOffset = fleeDirection * rw::math::vpu::VecFloat(10.0f);
                    const rw::math::vpu::VecFloat planeOffset = sideNormal.GetX() * vehiclePosition.GetX() + sideNormal.GetY() * vehiclePosition.GetY() +
                                                                sideNormal.GetZ() * vehiclePosition.GetZ();
                    if (rw::math::vpu::Dot(pedPosition, sideNormal) - planeOffset > 0.0f)
                        fleeTarget = pedPosition + fleeOffset;
                    else
                        fleeTarget = pedPosition - fleeOffset;
#line 3133
                    pedestrian->GetNavigation()->TargetExplicit(fleeTarget, LivingWorld::eNavTargetMode_ExplicitDoAStar);

                    if (kVehicleFleeDebug)
                    {
#line 3139
                        Debug::DebugOverlay &debugOverlay = tDebugOverlaySingleton::Get();
                        debugOverlay.DrawCircle(pedPosition + rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f), 0.5f, 5,
                                                xcore::tRGBA::kBlue, xcore::tRGBA::kWhite, 12);
                        debugOverlay.DrawLine3D(pedPosition + rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f),
                                                fleeTarget + rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f), 1, xcore::tRGBA::kBlue, 12);
                    }
                }
            }

            // Within 2 m of the next path target walk briskly, otherwise run.
#line 3151
            rw::math::vpu::Vector3 interimTarget = pedestrian->GetNavigation()->GetInterimPathTarget();
            interimTarget.SetY(pedestrian->GetPosition().GetY());
            rw::math::vpu::Vector3 toInterimTarget = interimTarget - pedestrian->GetPosition();
            if ((rw::math::vpu::Dot(toInterimTarget, toInterimTarget) - 4.0f).GetFloat() <= 0.0f)
                pedestrian->GetNavigation()->SetSeekSpeed(3.0f);
            else
                pedestrian->GetNavigation()->SetSeekSpeed(6.0f);
        }
    }

private:
    float mTimeout;
};

/// Behaviour "WanderWait": the wandering pedestrian stands still.
class WanderWait : public StateGraph::Behaviour
{
public:
    // 0x82B76370
#line 3175
    WanderWait(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82B9A5A0
#line 3179
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B9A5B0
#line 3184
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetNavigation()->SetSeekSpeed(0.0f);
        pedestrian->SetIsNavigating(false);
    }

    // 0x82B9A678
#line 3191
    virtual void Update(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetNavigation()->SetSeekSpeed(0.0f);
        pedestrian->SetIsNavigating(false);
    }
};

/// Behaviour "DoTakeDownPredictions": every update the pedestrian (security guard) works out which take down would
/// reach the local skater (drawn when kDebugTakeDownCollisionPrediction is set).
class DoTakeDownPredictions : public StateGraph::Behaviour
{
public:
    // 0x82B763D8
#line 3206
    DoTakeDownPredictions(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82B9A740
#line 3210
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B76428
#line 3215
    virtual void Begin(StateGraph::Context &context) const
    {
    }

    // 0x82B9A750
#line 3220
    virtual void Update(StateGraph::Context &context) const
    {
        Actor *skater = TheSimulation::Get().GetSkaterManager().FindByIndex(TheSimulation::Get().GetSkaterManager().GetLocalIndex());
        if (skater != NULL)
        {
            const Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
            if (pedestrian != NULL)
            {
                Debug::DebugOverlay *debugOverlay = NULL;
                if (kDebugTakeDownCollisionPrediction)
                    debugOverlay = &tDebugOverlaySingleton::Get();
                pedestrian->DetermineTakeDownType(skater, debugOverlay);
            }
        }
    }
};

/// Behaviour "ScanForLeadPedestrian": picks a lead pedestrian to follow: among the pedestrians within 3 m that walk
/// in nearly the same direction, the first one nearer to this pedestrian's next path target becomes the leader.
class ScanForLeadPedestrian : public StateGraph::Behaviour
{
public:
    // 0x82B76448
#line 3248
    ScanForLeadPedestrian(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82B9A8F0
#line 3252
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B76498
#line 3257
    virtual void Begin(StateGraph::Context &context) const
    {
    }

    // 0x82B9A900
#line 3261
    virtual void Update(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));

        ILivingEntity *nearbyEntities[16];
        float nearbyDistances[16];
        rw::math::vpu::VecFloat headingSimilarities[16];
        ILivingEntity *similarEntities[16];
        rw::math::vpu::VecFloat similarDistancesSquared[16];
        ILivingEntity *leadCandidates[16];
#line 3270
        unsigned int numNearby = 0;

        // Every pedestrian within 3 m.
#line 3273
        TheSimulation::Get().GetLivingWorldManager().GetPedestriansWithinRange(pedestrian->GetPositionXZ(), 3.0f, 16, nearbyEntities,
                                                                               nearbyDistances, numNearby);

        // How far each one's velocity agrees with ours.
#line 3278
        for (unsigned int i = 0; i < numNearby; ++i)
        {
            headingSimilarities[i] = rw::math::vpu::Dot(nearbyEntities[i]->GetVelocity(), pedestrian->GetVelocity());
        }

        // Keep the others walking the same way.
#line 3289
        const rw::math::vpu::VecFloat minHeadingSimilarity(0.9f);
        unsigned int numSimilar = 0;
        for (unsigned int i = 0; i < numNearby; ++i)
        {
            if (nearbyEntities[i] != pedestrian)
            {
                if (headingSimilarities[i] > minHeadingSimilarity)
                {
                    similarEntities[numSimilar] = nearbyEntities[i];
                    // Stored but never read again.
                    similarDistancesSquared[numSimilar] = rw::math::vpu::MagnitudeSquared(nearbyEntities[i]->GetPositionXZ());
                    numSimilar++;
                }
            }
        }

        // Of those, the ones nearer to our next path target than we are.
#line 3305
        rw::math::vpu::Vector2 pathTarget(pedestrian->GetNavigation()->GetInterimPathTarget().GetX(),
                                          pedestrian->GetNavigation()->GetInterimPathTarget().GetZ());
        rw::math::vpu::VecFloat distanceSquaredToTarget = rw::math::vpu::MagnitudeSquared(pedestrian->GetPositionXZ() - pathTarget);
#line 3308
        unsigned int numCandidates = 0;
        for (unsigned int i = 0; i < numSimilar; ++i)
        {
            if (rw::math::vpu::MagnitudeSquared(similarEntities[i]->GetPositionXZ() - pathTarget) < distanceSquaredToTarget)
            {
                leadCandidates[numCandidates++] = similarEntities[i];
            }
        }

#line 3318
        if (numCandidates != 0)
        {
            pedestrian->GetAIStateStorage().mLeadPedestrianId = leadCandidates[0]->GetID();
        }
        else
        {
            // No leader (0, not the -1 the other ids use).
            pedestrian->GetAIStateStorage().mLeadPedestrianId = 0;
        }

#line 3328
        if (kShowHeadingFieldCalcs)
        {
            Debug::DebugOverlay &debugOverlay = tDebugOverlaySingleton::Get();
            for (unsigned int i = 0; i < numCandidates; ++i)
            {
                // Each candidate: a circle over us, a line to it and an arrow along its ground-plane heading.
#line 3335
                debugOverlay.DrawCircle(rw::math::vpu::Vector3(0.0f, 2.0f, 0.0f) + pedestrian->GetPosition(), 0.1f, 5,
                                        xcore::tRGBA::kPurple, xcore::tRGBA::kBlack, 12);
                debugOverlay.DrawLine3D(rw::math::vpu::Vector3(0.0f, 2.0f, 0.0f) + pedestrian->GetPosition(),
                                        rw::math::vpu::Vector3(0.0f, 2.0f, 0.0f) + leadCandidates[i]->GetPosition(), 1,
                                        xcore::tRGBA::kPurple, 12);
                const rw::math::vpu::Vector3 &candidateVelocity = leadCandidates[i]->GetVelocity();
                debugOverlay.DrawArrow(rw::math::vpu::Vector3(0.0f, 2.0f, 0.0f) + leadCandidates[i]->GetPosition(),
                                       rw::math::vpu::Vector3(0.0f, 2.0f, 0.0f) + leadCandidates[i]->GetPosition() +
                                           rw::math::vpu::Normalize(rw::math::vpu::Vector3(candidateVelocity.GetX(), 0.0f,
                                                                                           candidateVelocity.GetZ())),
                                       xcore::tRGBA::kPurple, xcore::tRGBA::kTransparent, 12);
            }
        }
    }
};
/// Behaviour "WanderOnRoad": a pedestrian standing on a road (its RAIN item) walks off it: it finds the road
/// segment it stands in and heads straight for that segment's far corner 1 or 3 (whichever is nearer).
class WanderOnRoad : public StateGraph::Behaviour
{
public:
    // 0x82B764B8
#line 3350
    WanderOnRoad(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82B9B168
#line 3354
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B76540
#line 3360
    virtual void Begin(StateGraph::Context &context) const
    {
    }

    // 0x82BE0290
#line 3364
    virtual void Update(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));

#line 3368
        const LivingWorld::tRAINItemData *rainData = pedestrian->GetRAINData();
        if (rainData->mpRAINItem->GetType() == LivingWorld::eRAINItemType_Road)
        {
#line 3371
            LivingWorld::RAIN::Road *road = static_cast<LivingWorld::RAIN::Road *>(rainData->mpRAINItem);

            // Each segment's quad as two triangles (corners 0-1-2 and 0-2-3), and one inside flag per triangle.
#line 3381
            eastl::vector<rw::math::vpu::Vector3, xcore::eastl_allocator<26, 0> > triangleCorners;
            eastl::vector<bool, xcore::eastl_allocator<26, 0> > insideTriangle;
            unsigned int numSegments = road->GetNumSegments();
            triangleCorners.reserve(numSegments * 6);
#line 3383
            unsigned int numTriangles = numSegments * 2;
            insideTriangle.reserve(numTriangles);
            insideTriangle.assign(numTriangles, false);

#line 3387
            for (unsigned int segmentIndex = 0; segmentIndex < numSegments; ++segmentIndex)
            {
#line 3389
                const LivingWorld::RAIN::Segment *segment = road->GetSegment(segmentIndex);
                const rw::math::vpu::Vector3 &corner0 = segment->GetCornerPos(0);
                const rw::math::vpu::Vector3 &corner1 = segment->GetCornerPos(1);
                const rw::math::vpu::Vector3 &corner2 = segment->GetCornerPos(2);
                const rw::math::vpu::Vector3 &corner3 = segment->GetCornerPos(3);

#line 3396
                triangleCorners.push_back(corner0);
                triangleCorners.push_back(corner1);
                triangleCorners.push_back(corner2);

#line 3400
                triangleCorners.push_back(corner0);
                triangleCorners.push_back(corner2);
                triangleCorners.push_back(corner3);
            }

#line 3406
            rw::math::vpu::Vector3 pedPosition = pedestrian->GetPosition();
            geotest::PointInTris_XZ(pedPosition, triangleCorners.begin(), insideTriangle.begin(), numTriangles);

            // The first triangle we stand in names the segment.
#line 3412
            int triangleIndex = 0;
            for (eastl::vector<bool, xcore::eastl_allocator<26, 0> >::iterator it = insideTriangle.begin(); it != insideTriangle.end();
                 ++it, ++triangleIndex)
            {
#line 3416
                int segmentIndex = triangleIndex / 2;
                if (*it)
                {
#line 3419
                    const LivingWorld::RAIN::Segment *segment = road->GetSegment(segmentIndex);

#line 3422
                    rw::math::vpu::Vector3 corner1 = segment->GetCornerPos(1);
                    rw::math::vpu::Vector3 corner3 = segment->GetCornerPos(3);

#line 3425
                    int targetCorner = 1;
                    if (rw::math::vpu::MagnitudeSquared(pedPosition - corner3) < rw::math::vpu::MagnitudeSquared(pedPosition - corner1))
                    {
                        targetCorner = 3;
                    }

#line 3431
                    pedestrian->GetNavigation()->TargetExplicit(segment->GetCornerPos(targetCorner), LivingWorld::eNavTargetMode_ExplicitNoSeekNoAstar);
                    pedestrian->GetNavigation()->SetSeekSpeed(1.8f);

#line 3435
                    if (kShowOnRoadWander)
                    {
                        Debug::DebugOverlay &debugOverlay = tDebugOverlaySingleton::Get();

                        // A post on each corner (the VecFloat offset raises x and z by 3 as well, as shipped).
#line 3439
                        debugOverlay.DrawLine3D(segment->GetCornerPos(0), segment->GetCornerPos(0) + rw::math::vpu::VecFloat(3.0f), 1, xcore::tRGBA::kPurple, 12);
                        debugOverlay.DrawLine3D(segment->GetCornerPos(1), segment->GetCornerPos(1) + rw::math::vpu::VecFloat(3.0f), 1, xcore::tRGBA::kPurple, 12);
                        debugOverlay.DrawLine3D(segment->GetCornerPos(2), segment->GetCornerPos(2) + rw::math::vpu::VecFloat(3.0f), 1, xcore::tRGBA::kPurple, 12);
                        debugOverlay.DrawLine3D(segment->GetCornerPos(3), segment->GetCornerPos(3) + rw::math::vpu::VecFloat(3.0f), 1, xcore::tRGBA::kPurple, 12);
                        debugOverlay.DrawLine3D(segment->GetCornerPos(targetCorner), pedestrian->GetPosition(), 1, xcore::tRGBA::kRed, 12);
                    }
                    break;
                }
            }
        }
    }
};
/// Behaviour "WanderFollow": the pedestrian walks behind its lead pedestrian at the leader's speed.
class WanderFollow : public StateGraph::Behaviour
{
public:
    // 0x82B76560
#line 3462
    WanderFollow(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82B9B178
#line 3466
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B765B0
#line 3471
    virtual void Begin(StateGraph::Context &context) const
    {
    }

    // 0x82B9B188
#line 3477
    virtual void Update(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        LivingWorld::tPedestrianStateStorage &storage = pedestrian->GetAIStateStorage();
        pedestrian->SetIsNavigating(true);
        Pedestrian *leader = TheSimulation::Get().GetLivingWorldManager().GetPedestrian(storage.mLeadPedestrianId);
        if (leader != NULL)
        {
            float leaderSpeed = rw::math::vpu::Magnitude(leader->GetVelocity()).GetFloat();
            if (leaderSpeed > 0.0f)
                pedestrian->GetNavigation()->SetSeekSpeed(leaderSpeed);
        }
    }
};

/// Behaviour "PreventAvoidSkater": switches the pedestrian's skater avoidance (nav modifier 1) off while the state
/// runs.
class PreventAvoidSkater : public StateGraph::Behaviour
{
public:
    // 0x82B765D0
#line 3501
    PreventAvoidSkater(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82B9B368
#line 3505
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B9B378
#line 3510
    virtual void Update(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetNavModifier(1).SetEnabled(false);
    }

    // 0x82B9B428
#line 3516
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetNavModifier(1).SetEnabled(true);
    }
};

/// Behaviour "StandAndWatchSkater": the pedestrian stands and turns to a watch target, which jumps to where the
/// skater will be in "predictTime" seconds once the skater is more than "maxAngle" (cosine) off it.
class StandAndWatchSkater : public StateGraph::Behaviour
{
public:
    /// Per-pedestrian state: the point the pedestrian faces.
    class Data : public StateGraph::Instance
    {
    public:
        rw::math::vpu::Vector3 mTarget;

        // 0x82B9B4D8
#line 3531
        Data()
        {
        }
    };

    // 0x82B76638
#line 3539
    StandAndWatchSkater(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mMaxAngle(attr.GetFloat("maxAngle", 0.4f)), mPredictTime(attr.GetFloat("predictTime", 2.0f)) {}

    // 0x82B9B528
#line 3544
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new Data;
    }

    // 0x82B9B610
#line 3549
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetHeadTargeting().PushHeadTrackingMode(LivingWorld::cLivingWorldHeadTracking::eHeadTrackingTarget_SkaterCenterOfMass);
        // Start by facing 4 m ahead.
        context.GetInstance<Data>()->mTarget = pedestrian->GetPosition() + pedestrian->GetTransform().GetZ() * 4.0f;
    }

    // 0x82B9B778
#line 3560
    virtual void Update(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        Actor *skater = TheSimulation::Get().GetSkaterManager().FindByIndex(TheSimulation::Get().GetSkaterManager().GetLocalIndex());
        Data *data = context.GetInstance<Data>();
        pedestrian->GetNavigation()->SetSeekSpeed(0.0f);
        pedestrian->GetNavigation()->TargetExplicit(data->mTarget, LivingWorld::eNavTargetMode_ExplicitNoSeekNoAstar);

        // Directions to the watch target and to the skater in the ground plane.
        rw::math::vpu::Vector3 pedPosition = pedestrian->GetPosition();
        pedPosition.SetY(0.0f);
        rw::math::vpu::Vector3 target = data->mTarget;
        target.SetY(0.0f);
        rw::math::vpu::Vector3 toTarget = target - pedPosition;
        rw::math::vpu::Vector3 skaterPosition = skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass();
        skaterPosition.SetY(0.0f);
        rw::math::vpu::Vector3 toSkater = skaterPosition - pedPosition;
        toSkater = Math::NormalizeSafe(toSkater);
        toTarget = Math::NormalizeSafe(toTarget);

        if (rw::math::vpu::Dot(toTarget, toSkater).GetFloat() < mMaxAngle)
            data->mTarget = skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass() + skater->GetVelocity() * mPredictTime;

        if (kShowIdleTracking)
        {
            Debug::DebugOverlay &debugOverlay = tDebugOverlaySingleton::Get();
            debugOverlay.DrawArrow(pedestrian->GetPosition(), pedestrian->GetPosition() + toTarget * 4.0f, xcore::tRGBA::kGreen,
                                   xcore::tRGBA::kTransparent, 12);
            debugOverlay.DrawArrow(pedestrian->GetPosition(), pedestrian->GetPosition() + toSkater * 4.0f, xcore::tRGBA::kPurple,
                                   xcore::tRGBA::kTransparent, 12);
        }
    }

    // 0x82B9BD80
#line 3603
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetHeadTargeting().PopHeadTrackingMode();
    }

private:
    float mMaxAngle;
    float mPredictTime;
};

/// Behaviour "BigBlackPatrol": the big black security guard patrols his waypoints (stands when he has none).
class BigBlackPatrol : public StateGraph::Behaviour
{
public:
    // 0x82B76710
#line 3621
    BigBlackPatrol(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82B9BE58
#line 3626
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B9BE68
#line 3631
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->SwitchNavigationMode(LivingWorld::INavigation::eNavigationType_Mesh);
        pedestrian->SwitchTargetingMode(LivingWorld::ITargetIterator::eTargetingModeType_Waypoint);
    }

    // 0x82B9BF28
#line 3639
    virtual void Update(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetNavigation()->SetArrivalRadius(0.2f);
        pedestrian->SetIsNavigating(true);
        if (pedestrian->GetCurrentWaypoint() != NULL)
            pedestrian->GetNavigation()->SetSeekSpeed(2.0f);
        else
            pedestrian->GetNavigation()->SetSeekSpeed(0.0f);
        pedestrian->SetAudioState(Audio::ePedestrianAudioState_SecurityGuardArea);
    }

    // 0x82B9C068
#line 3656
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetNavigation()->ClearDebugTuningVelocityOverride();
    }
};

/// Behaviour "TurnToFaceSkater": the pedestrian turns on the spot to face the local skater, looking at it.
class TurnToFaceSkater : public StateGraph::Behaviour
{
public:
    // 0x82B76778
#line 3671
    TurnToFaceSkater(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82B9C108
#line 3676
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B9C118
#line 3681
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetHeadTargeting().PushHeadTrackingMode(LivingWorld::cLivingWorldHeadTracking::eHeadTrackingTarget_SkaterCenterOfMass);
        pedestrian->SwitchNavigationMode(LivingWorld::INavigation::eNavigationType_Mesh);
    }

    // 0x82B9C200
#line 3700
    virtual void Update(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        Actor *skater = TheSimulation::Get().GetSkaterManager().FindByIndex(TheSimulation::Get().GetSkaterManager().GetLocalIndex());
        pedestrian->GetNavigation()->TargetExplicit(skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass(),
                                                    LivingWorld::eNavTargetMode_ExplicitNoSeekNoAstar);
    }

    // 0x82B9C3D8
#line 3710
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetHeadTargeting().PopHeadTrackingMode();
    }
};

/// Behaviour "TauntSkater": the pedestrian (security guard) taunts the skater: the "Taunt" intent, monitored under
/// kSGIntentRegistrationName.
class TauntSkater : public StateGraph::Behaviour
{
public:
    // 0x82B767E0
#line 3733
    TauntSkater(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82B9C498
#line 3737
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82BE4108
#line 3742
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetHeadTargeting().PushHeadTrackingMode(LivingWorld::cLivingWorldHeadTracking::eHeadTrackingTarget_SkaterCenterOfMass);
        LivingWorld::cIntentGenPacket *tauntPacket = new (kMemCategory_LivingWorld, "Taunt IntentPacket", EA::Allocator::MEM_PERM) LivingWorld::cIntentGenPacket(false);
        LivingWorld::cIntentGenPacketStage tauntStage("Taunt");
        tauntStage.SetRotateToTarget(false);
        tauntPacket->AddPacketStage(tauntStage);
        if (pedestrian->GetAIStateStorage().RegisterIntentMonitor(LivingWorld::tPedestrianStateStorage::kSGIntentRegistrationName, tauntPacket))
            pedestrian->SuggestNextIntent(tauntPacket);
        else
            delete tauntPacket;
    }

    // 0x82BCE5D8
#line 3769
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetHeadTargeting().PopHeadTrackingMode();

        // Stop monitoring the packet; the intent system deletes it while it is queued or running.
        LivingWorld::cIntentGenPacket *tauntPacket =
            pedestrian->GetAIStateStorage().GetMonitoredIntent(LivingWorld::tPedestrianStateStorage::kSGIntentRegistrationName);
        if (tauntPacket != NULL)
        {
            pedestrian->GetAIStateStorage().ClearMonitoredIntent(LivingWorld::tPedestrianStateStorage::kSGIntentRegistrationName);
            if (tauntPacket->GetPacketState() == LivingWorld::cIntentGenPacket::ePacketState_Active
                || tauntPacket->GetPacketState() == LivingWorld::cIntentGenPacket::ePacketState_InQueue)
                tauntPacket->SetManagedPacket(true);
            else
                delete tauntPacket;
        }
    }
};

/// Behaviour "Disappoint": the pedestrian shows disappointment: the "Disappoint" intent, monitored under
/// kSGIntentRegistrationName.
class Disappoint : public StateGraph::Behaviour
{
public:
    // 0x82B76848
#line 3797
    Disappoint(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82B9C4A8
#line 3801
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82BE42B8
#line 3806
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetHeadTargeting().PushHeadTrackingMode(LivingWorld::cLivingWorldHeadTracking::eHeadTrackingTarget_SkaterCenterOfMass);
        LivingWorld::cIntentGenPacket *disappointPacket = new (kMemCategory_LivingWorld, "Disappoint IntentPacket", EA::Allocator::MEM_PERM) LivingWorld::cIntentGenPacket(false);
        LivingWorld::cIntentGenPacketStage disappointStage("Disappoint");
        disappointStage.SetRotateToTarget(false);
        disappointPacket->AddPacketStage(disappointStage);
        if (pedestrian->GetAIStateStorage().RegisterIntentMonitor(LivingWorld::tPedestrianStateStorage::kSGIntentRegistrationName, disappointPacket))
            pedestrian->SuggestNextIntent(disappointPacket);
        else
            delete disappointPacket;
    }

    // 0x82BCE750
#line 3834
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetHeadTargeting().PopHeadTrackingMode();

        // Stop monitoring the packet; the intent system deletes it while it is queued or running.
        LivingWorld::cIntentGenPacket *disappointPacket =
            pedestrian->GetAIStateStorage().GetMonitoredIntent(LivingWorld::tPedestrianStateStorage::kSGIntentRegistrationName);
        if (disappointPacket != NULL)
        {
            pedestrian->GetAIStateStorage().ClearMonitoredIntent(LivingWorld::tPedestrianStateStorage::kSGIntentRegistrationName);
            if (disappointPacket->GetPacketState() == LivingWorld::cIntentGenPacket::ePacketState_Active
                || disappointPacket->GetPacketState() == LivingWorld::cIntentGenPacket::ePacketState_InQueue)
                disappointPacket->SetManagedPacket(true);
            else
                delete disappointPacket;
        }
    }
};

/// Behaviour "ProTrackSkater": a pro watches the skater and, when no channel animation is playing, plays its
/// "PlayerRecPos" recognition (remapped per pedestrian) at most every "RecTimer" seconds until the pro challenge
/// has started.
class ProTrackSkater : public StateGraph::Behaviour
{
public:
    // 0x82B768B0
#line 3862
    ProTrackSkater(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr), mRecTimer(attr.GetFloat("RecTimer", 8.0f))
    {
    }

    // 0x82B9C4B8
#line 3867
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B9C4C8
#line 3871
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetHeadTargeting().PushHeadTrackingMode(LivingWorld::cLivingWorldHeadTracking::eHeadTrackingTarget_SkaterCenterOfMass);
        pedestrian->GetNavModifier(1).SetEnabled(false);
    }

    // 0x82BCE8C8
#line 3881
    virtual void Update(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));

#line 3890
        LivingWorld::tPedestrianStateStorage &storage = pedestrian->GetAIStateStorage();
        cPedAnimData &pedAnimData = pedestrian->GetPedAnimData();
        pedestrian->SetAudioState(Audio::ePedestrianAudioState_GreetingProcess);

        // Recognise the skater again once the last recognition has finished and its timer has run out.
#line 3896
        if (pedAnimData.CanPlayChannelAnim() && storage.GetTimer(LivingWorld::eTimerType_ProRecTimer) <= 0.0f && !storage.mbProChallengeStarted)
        {
#line 3900
            const char *recognitionAnim = "PlayerRecPos"; Util::FastString<36> remappedAnimName(recognitionAnim);
            Anim::IAnimRemap *animRemap;
            if (context.GetEntity()->QueryInterface(&animRemap))
            {
#line 3903
                animRemap->RemapAnim(recognitionAnim, remappedAnimName);
            }

#line 3906
            pedAnimData.PlayChannelAnim(remappedAnimName, 0.2f, 0.2f, false);

#line 3908
            pedestrian->SetAudioState(Audio::ePedestrianAudioState_GreetPlayer);
            storage.SetTimer(LivingWorld::eTimerType_ProRecTimer, mRecTimer);
        }
    }

    // 0x82B9C5C8
#line 3916
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetHeadTargeting().PopHeadTrackingMode();
    }

private:
    float mRecTimer;
};
/// Behaviour "ProWaitingForSkater": the pro (a pedestrian in a pro challenge) waits for the skater: no skater
/// avoidance, no intents.
class ProWaitingForSkater : public StateGraph::Behaviour
{
public:
    // 0x82B76958
#line 3935
    ProWaitingForSkater(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82B9C688
#line 3939
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B9C698
#line 3944
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pro = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
#line 3946
        XCORE_ASSERT(pro != 0);
        pro->GetNavModifier(1).SetEnabled(false);
        pro->ClearAllIntents();
    }
};

/// Behaviour "RegisterRecognizer": registers the pedestrian with the actor tracker as one that can recognise the
/// player while the state runs.
class RegisterRecognizer : public StateGraph::Behaviour
{
public:
    // 0x82B769C0
#line 3962
    RegisterRecognizer(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82B9C7A8
#line 3966
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82BDF420
#line 3971
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        ActorTracker *actorTracker = TheSimulation::Get().GetLivingWorldManager().GetActorTracker();
        if (actorTracker != NULL)
            actorTracker->RegisterRecognizer(*pedestrian);
    }

    // 0x82BD79E8
#line 3982
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        ActorTracker *actorTracker = TheSimulation::Get().GetLivingWorldManager().GetActorTracker();
        if (actorTracker != NULL)
            actorTracker->UnRegisterRecognizer(*pedestrian);
    }
};

/// Behaviour "UseCrossWalk": the pedestrian crosses the street on the crosswalk its road network target iterator
/// looks at first, walking briskly unless the pedestrian light is green.
class UseCrossWalk : public StateGraph::Behaviour
{
public:
    // 0x82B76A40
#line 4001
    UseCrossWalk(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82B9C7B8
#line 4005
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B9C7C8
#line 4009
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        if (pedestrian != NULL)
        {
            pedestrian->SwitchNavigationMode(LivingWorld::INavigation::eNavigationType_Mesh);
            pedestrian->GetNavigation()->SetTargetMode(LivingWorld::eNavTargetMode_Auto);
            pedestrian->SwitchTargetingMode(LivingWorld::ITargetIterator::eTargetingModeType_RoadNetwork);

            // Accept slightly costlier paths to stay on the crosswalk.
#line 4023
            pedestrian->GetRoadNetworkTargetIterator().SetPathCostThreshold(0.26f);

            // Start the walk on a fresh path.
#line 4030
            pedestrian->GetNavigation()->ResetPath();
            pedestrian->GetNavigation()->SetTargetMode(LivingWorld::eNavTargetMode_Auto);
        }
    }

    // 0x82B9C930
#line 4036
    virtual void Update(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        if (pedestrian != NULL)
        {
#line 4048
            LivingWorld::RAIN::RAINPedestrianTarget &roadTarget = pedestrian->GetRoadNetworkTargetIterator();
            LivingWorld::RAIN::PedRainNode pedRainNode = roadTarget.GetTargetPedRainNode(0);

#line 4052
            roadTarget.SetPathCostThreshold(0.26f);

            // The light of the crosswalk's side of the intersection.
#line 4054
            const LivingWorld::RAIN::TrafficLight::tLightState &pedLightState =
                TheSimulation::Get().GetLivingWorldManager().GetRAINMan().GetTrafficLight(pedRainNode.mThisCrossWalk.pin1).GetCurrentPedState();

#line 4057
            float crossingSpeed = 1.8f;
            if (pedLightState.lightState != LivingWorld::RAIN::TrafficLight::LIGHTSTATE_GREEN)
            {
                crossingSpeed = 4.0f;
            }

#line 4063
            pedestrian->GetNavigation()->SetSeekSpeed(crossingSpeed);

            if (kShowCrossWalk)
            {
                Debug::DebugOverlay &debugOverlay = tDebugOverlaySingleton::Get();

#line 4069
                debugOverlay.DrawArrow(pedRainNode.GetStart() + rw::math::vpu::Vector3(0.0f, 2.0f, 0.0f),
                                       pedRainNode.GetEnd() + rw::math::vpu::Vector3(0.0f, 2.0f, 0.0f), xcore::tRGBA::kPurple,
                                       xcore::tRGBA::kTransparent, 12);
#line 4071
                debugOverlay.DrawLine3D(pedestrian->GetPosition(), pedRainNode.GetStart() + rw::math::vpu::Vector3(0.0f, 2.0f, 0.0f), 1,
                                        xcore::tRGBA::kGreen, 12);
                debugOverlay.DrawLine3D(pedestrian->GetPosition(), pedRainNode.GetEnd() + rw::math::vpu::Vector3(0.0f, 2.0f, 0.0f), 1,
                                        xcore::tRGBA::kRed, 12);
            }
        }
    }

    // 0x82B9CD90
#line 4079
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        if (pedestrian != NULL)
        {
#line 4087
            LivingWorld::RAIN::RAINPedestrianTarget &roadTarget = pedestrian->GetRoadNetworkTargetIterator();

#line 4091
            roadTarget.ResetPathCostThreshold();
        }
    }
};
/// Behaviour "NoRoadWander": away from the road network the pedestrian walks along its alternate pathing heading;
/// near an intersection's outer corner (within 3 m) the alternate pathing timer is cleared.
class NoRoadWander : public StateGraph::Behaviour
{
public:
    // 0x82B76B30
#line 4104
    NoRoadWander(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82B9CE28
#line 4108
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B9CE38
#line 4112
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        if (pedestrian != NULL)
        {
            pedestrian->SetIsNavigating(true);
        }
    }

    // 0x82B9CEC0
#line 4121
    virtual void Update(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        if (pedestrian != NULL)
        {
            // Head 20 m along the alternate heading.
#line 4128
            pedestrian->GetNavigation()->TargetExplicit(
                pedestrian->GetPosition() + Math::NormalizeSafe(pedestrian->GetAIStateStorage().mAlternatePathingHeading) * 20.0f,
                LivingWorld::eNavTargetMode_ExplicitDoAStar);
            pedestrian->GetNavigation()->SetSeekSpeed(1.8f);

#line 4131
            LivingWorld::tRAINItemData *intersectionData =
                TheSimulation::Get().GetLivingWorldManager().GetRAINMan().GetIntersectionData(pedestrian->GetPositionXZ());
            if (intersectionData != NULL)
            {
                LivingWorld::RAIN::Intersection *intersection = static_cast<LivingWorld::RAIN::Intersection *>(intersectionData->mpRAINItem);
                if (intersection != NULL)
                {
                    // Squared distance: 9 = 3 m.
#line 4137
                    for (unsigned int cornerIndex = 0; cornerIndex < 4; ++cornerIndex)
                    {
                        if ((rw::math::vpu::MagnitudeSquared(pedestrian->GetPosition() - intersection->GetOuterCornerPos(cornerIndex)) - 9.0f)
                                .GetFloat() <= 0.0f)
                        {
                            pedestrian->GetAIStateStorage().SetTimer(LivingWorld::eTimerType_AlternatePathingTimer, 0.0f);
                            break;
                        }
                    }
                }
            }

#line 4167
            if (kShowNoRoadWander)
            {
                Debug::DebugOverlay &debugOverlay = tDebugOverlaySingleton::Get();
                debugOverlay.DrawArrow(pedestrian->GetPosition() + rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f),
                                       rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f) + pedestrian->GetPosition() +
                                           pedestrian->GetAIStateStorage().mAlternatePathingHeading,
                                       xcore::tRGBA::kOrange, xcore::tRGBA::kOrange, 12);
            }
        }
    }
};
/// Behaviour "IgnoreCollision": keeps the pedestrian from starting a collision while the state runs.
class IgnoreCollision : public StateGraph::Behaviour
{
public:
    // 0x82B76B98
#line 4182
    IgnoreCollision(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82B9D350
#line 4186
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B9D360
#line 4191
    virtual void Update(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetLivingWorldCollision()->SetRequiredToBeginColliding(false);
    }
};

/// Behaviour "WaitForCrossWalk": the pedestrian waits at a crosswalk.
class WaitForCrossWalk : public StateGraph::Behaviour
{
public:
    // 0x82B76C00
#line 4207
    WaitForCrossWalk(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82B9D3E8
#line 4211
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B76C50
#line 4216
    virtual void Begin(StateGraph::Context &context) const
    {
    }

    // 0x82B9D3F8
#line 4221
    virtual void Update(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        if (pedestrian != NULL)
        {
            // Binary bug, kept: the velocity, not a position, is given as the (no seek) target.
            LivingWorld::Navigation *navigation = pedestrian->GetNavigation();
            navigation->TargetExplicit(pedestrian->GetVelocity(), LivingWorld::eNavTargetMode_ExplicitNoSeekNoAstar);
        }
    }

    // 0x82B76C58
#line 4241
    virtual void End(StateGraph::Context &context) const
    {
    }
};

/// Behaviour "DisableHeavyCollision": sets the pedestrian's mbDisableHeavyCollision while the state runs.
class DisableHeavyCollision : public StateGraph::Behaviour
{
public:
    // 0x82B76C78
#line 4252
    DisableHeavyCollision(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82B9D4E8
#line 4256
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B9D4F8
#line 4261
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetAIStateStorage().mbDisableHeavyCollision = true;
    }

    // 0x82B9D588
#line 4270
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetAIStateStorage().mbDisableHeavyCollision = false;
    }
};

/// Behaviour "DisableCollisionSliding": makes the pedestrian not slideable while the state runs.
class DisableCollisionSliding : public StateGraph::Behaviour
{
public:
    // 0x82B76CE0
#line 4282
    DisableCollisionSliding(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82B9D618
#line 4286
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B9D628
#line 4291
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->SetIsSlideable(false);
    }

    // 0x82B9D6D0
#line 4300
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->SetIsSlideable(true);
    }
};

/// Behaviour "DisableNavigation": stops the pedestrian navigating while the state runs.
class DisableNavigation : public StateGraph::Behaviour
{
public:
    // 0x82B76D48
#line 4313
    DisableNavigation(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82B9D770
#line 4317
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B9D780
#line 4322
    virtual void Update(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->SetIsNavigating(false);
    }

    // 0x82B9D828
#line 4328
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->SetIsNavigating(true);
    }
};

/// Behaviour "TargetEdgeOfPathBoundary": a security guard chasing a skater it cannot reach heads for the point where
/// its path towards the skater leaves the navigation mesh, and stands there once it has arrived.
class TargetEdgeOfPathBoundary : public StateGraph::Behaviour
{
public:
    // 0x82B76DB0
#line 4340
    TargetEdgeOfPathBoundary(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82B9D8C8
#line 4344
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82BB7EC0
#line 4348
    virtual void Update(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        if (pedestrian != NULL)
        {
            SecurityGuard *securityGuard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
            if (securityGuard != NULL)
            {
                Actor *skater = TheSimulation::Get().GetSkaterManager().FindByIndex(TheSimulation::Get().GetSkaterManager().GetLocalIndex());

#line 4358
                securityGuard->GetNavigation()->TargetExplicit(skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass(),
                                                               LivingWorld::eNavTargetMode_ExplicitDoAStar);

#line 4360
                securityGuard->EnableSmoothing(true);

#line 4362
                LivingWorld::ChaseGlue &chaseGlue = securityGuard->GetChaseGlue();

                // Where the path from us to the skater leaves the mesh.
#line 4364
                const Pathogen::EntityNavigation &meshNavigation = pedestrian->GetMeshNavigation();
                rw::math::vpu::Vector3 closestPathEdge = meshNavigation.GetNearestPathIntersectionPoint(pedestrian->GetPosition(), skater->GetPosition());
                if ((rw::math::vpu::MagnitudeSquared(securityGuard->GetPosition() - closestPathEdge) - 0.0001f).GetFloat() <= 0.0f)
                {
                    // Already at the boundary point: keep chasing the skater.
                    securityGuard->GetNavigation()->TargetExplicit(skater->GetPosition(), LivingWorld::eNavTargetMode_ExplicitDoAStar);
                }
                else
                {
                    // The chase glue steers to the boundary point.
#line 4373
                    chaseGlue.SetExplicitTarget(closestPathEdge);
                    chaseGlue.SetEnabled(true);
                }

#line 4376
                bool hasArrived = meshNavigation.HasArrivedXZ(closestPathEdge);

                // Stand still at the boundary point; walk (3 m/s) until then.
#line 4379
                if (hasArrived)
                {
                    pedestrian->EnableNavRigOverrides(false);
                    pedestrian->GetNavigation()->SetRampedSpeed(0.0f);
                    pedestrian->GetNavigation()->SetSeekSpeed(0.0f);
                }
                else
                {
#line 4385
                    pedestrian->EnableNavRigOverrides(true);
                    pedestrian->GetNavigation()->SetRampedSpeed(3.0f);
                    pedestrian->GetNavigation()->SetSeekSpeed(3.0f);
                }

#line 4389
                if (kShowUnreachablePathActions)
                {
                    Debug::DebugOverlay &debugOverlay = tDebugOverlaySingleton::Get();
                    debugOverlay.DrawArrow(pedestrian->GetPosition() + rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f),
                                           rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f) + closestPathEdge, xcore::tRGBA::kOrange,
                                           xcore::tRGBA::kOrange, 2);
                    debugOverlay.DrawLine3D(closestPathEdge, closestPathEdge + rw::math::vpu::Vector3(0.0f, 14.0f, 0.0f), 1,
                                            xcore::tRGBA::kPurple, 2);
                }
            }
        }
    }

    // 0x82B9D8D8
#line 4400
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        if (pedestrian != NULL)
        {
            pedestrian->EnableNavRigOverrides(true);
        }

        SecurityGuard *securityGuard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        if (securityGuard != NULL)
        {
#line 4414
            securityGuard->GetChaseGlue().ClearExplicitTarget();
        }
    }
};
/// Behaviour "LockToCurrentPosition": locks the pedestrian's spatial adjust to where it stands while the state runs.
class LockToCurrentPosition : public StateGraph::Behaviour
{
public:
    // 0x82B76E58
#line 4425
    LockToCurrentPosition(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82B9D9C8
#line 4429
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B9D9D8
#line 4434
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetSpatialAdjust().LockPosition(pedestrian->GetPosition());
    }

    // 0x82B9DAC8
#line 4440
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetSpatialAdjust().UnlockPosition();
    }
};

/// Behaviour "OverrideAnimData": while the state runs the pedestrian animates with the living world entity animation
/// collection named "overrideEntityName" instead of its own.
class OverrideAnimData : public StateGraph::Behaviour
{
public:
    // 0x82B76ED0
#line 4452
    OverrideAnimData(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr)
    {
#line 4453
        XCORE_ASSERT_MSG(attr.HasAttribute("overrideEntityName"), "OverrideAnimData - Must provide attribute 'overrideEntityName'");
        mOverrideKey = Attrib::StringToKey(attr.GetString("overrideEntityName"));
    }

    // 0x82B9DB90
#line 4458
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B9DBA0
#line 4463
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetAnimData().PedAnimData.SetOverrideAnimationData(mOverrideKey);
    }

    // 0x82B9DCB0
#line 4469
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetAnimData().PedAnimData.ClearOverrideAnimationData();
    }

private:
    unsigned __int64 mOverrideKey;
};

/// Behaviour "FaceInterimTarget": the pedestrian faces its next path target; a security guard's chase glue is off.
class FaceInterimTarget : public StateGraph::Behaviour
{
public:
    // 0x82B76FD0
#line 4485
    FaceInterimTarget(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82B9DD78
#line 4489
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B9DD88
#line 4494
    virtual void Update(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->GetNavigation()->SetTargetMode(LivingWorld::eNavTargetMode_ExplicitDoAStar);
        SecurityGuard *securityGuard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        if (securityGuard != NULL)
            securityGuard->GetChaseGlue().SetEnabled(false);
    }
};

/// Behaviour "DisableNavRigOverrides": disables the pedestrian's nav rig overrides while the state runs.
class DisableNavRigOverrides : public StateGraph::Behaviour
{
public:
    // 0x82B77038
#line 4515
    DisableNavRigOverrides(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82B9DE98
#line 4519
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B9DEA8
#line 4524
    virtual void Update(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->EnableNavRigOverrides(false);
    }

    // 0x82B9DF50
#line 4531
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
        pedestrian->EnableNavRigOverrides(true);
    }
};

// 0x8416D0A0
#line 4539
static bool RegisteredDisableNavRigOverrides = tBehaviourFactorySingleton::Instance().RegisterNewClass<DisableNavRigOverrides>("DisableNavRigOverrides");
static bool RegisteredFaceInterimTarget = tBehaviourFactorySingleton::Instance().RegisterNewClass<FaceInterimTarget>("FaceInterimTarget"); // 0x8416D0F0
static bool RegisteredTargetEdgeOfPathBoundary = tBehaviourFactorySingleton::Instance().RegisterNewClass<TargetEdgeOfPathBoundary>("TargetEdgeOfPathBoundary"); // 0x8416D140
static bool RegisteredWaitForCrossWalk = tBehaviourFactorySingleton::Instance().RegisterNewClass<WaitForCrossWalk>("WaitForCrossWalk"); // 0x8416D190
// 0x8416D1E0
#line 4544
static bool RegisteredDisableNavigation = tBehaviourFactorySingleton::Instance().RegisterNewClass<DisableNavigation>("DisableNavigation");
static bool RegisteredNoRoadWander = tBehaviourFactorySingleton::Instance().RegisterNewClass<NoRoadWander>("NoRoadWander"); // 0x8416D230
// 0x8416D280
#line 4547
static bool RegisteredUseCrossWalk = tBehaviourFactorySingleton::Instance().RegisterNewClass<UseCrossWalk>("UseCrossWalk");
static bool RegisteredRegisterRecognizer = tBehaviourFactorySingleton::Instance().RegisterNewClass<RegisterRecognizer>("RegisterRecognizer"); // 0x8416D2D0
static bool RegisteredWanderFollow = tBehaviourFactorySingleton::Instance().RegisterNewClass<WanderFollow>("WanderFollow"); // 0x8416D320
static bool RegisteredWanderOnRoad = tBehaviourFactorySingleton::Instance().RegisterNewClass<WanderOnRoad>("WanderOnRoad"); // 0x8416D370
static bool RegisteredScanForLeadPedestrian = tBehaviourFactorySingleton::Instance().RegisterNewClass<ScanForLeadPedestrian>("ScanForLeadPedestrian"); // 0x8416D3C0
static bool RegisteredRunFromHonker = tBehaviourFactorySingleton::Instance().RegisterNewClass<RunFromHonker>("RunFromHonker"); // 0x8416D410
static bool RegisteredDoGather = tBehaviourFactorySingleton::Instance().RegisterNewClass<DoGather>("DoGather"); // 0x8416D460
static bool RegisteredCollisionNearbyReaction = tBehaviourFactorySingleton::Instance().RegisterNewClass<CollisionNearbyReaction>("CollisionNearbyReaction"); // 0x8416D4B0
// 0x8416D500
#line 4557
static bool RegisteredPlayerRecognition = tBehaviourFactorySingleton::Instance().RegisterNewClass<PlayerRecognition>("PlayerRecognition");
static bool RegisteredPatrol = tBehaviourFactorySingleton::Instance().RegisterNewClass<Patrol>("Patrol"); // 0x8416D550
static bool RegisteredUnlockWaypoint = tBehaviourFactorySingleton::Instance().RegisterNewClass<UnlockWaypoint>("UnlockWaypoint"); // 0x8416D5A0
static bool RegisteredLockAndTargetWayPoint = tBehaviourFactorySingleton::Instance().RegisterNewClass<LockAndTargetWayPoint>("LockAndTargetWayPoint"); // 0x8416D5F0
static bool RegisteredSpectate = tBehaviourFactorySingleton::Instance().RegisterNewClass<Spectate>("Spectate"); // 0x8416D640
static bool RegisteredStopSpectate = tBehaviourFactorySingleton::Instance().RegisterNewClass<StopSpectate>("StopSpectate"); // 0x8416D690
static bool RegisteredExitConverse = tBehaviourFactorySingleton::Instance().RegisterNewClass<ExitConverse>("ExitConverse"); // 0x8416D6E0
static bool RegisteredTargetConverse = tBehaviourFactorySingleton::Instance().RegisterNewClass<TargetConverse>("TargetConverse"); // 0x8416D730
static bool RegisteredConverseGreet = tBehaviourFactorySingleton::Instance().RegisterNewClass<ConverseGreet>("ConverseGreet"); // 0x8416D780
static bool RegisteredConverse = tBehaviourFactorySingleton::Instance().RegisterNewClass<Converse>("Converse"); // 0x8416D7D0
static bool RegisteredGreet_Sink = tBehaviourFactorySingleton::Instance().RegisterNewClass<Greet_Sink>("Greet_Sink"); // 0x8416D820
static bool RegisteredPedestrianWarn = tBehaviourFactorySingleton::Instance().RegisterNewClass<PedestrianWarn>("PedestrianWarn"); // 0x8416D870
static bool RegisteredChannelWarn = tBehaviourFactorySingleton::Instance().RegisterNewClass<ChannelWarn>("ChannelWarn"); // 0x8416D8C0
static bool RegisteredPedestrianAlert = tBehaviourFactorySingleton::Instance().RegisterNewClass<PedestrianAlert>("PedestrianAlert"); // 0x8416D910
static bool RegisteredTargetProp = tBehaviourFactorySingleton::Instance().RegisterNewClass<TargetProp>("TargetProp"); // 0x8416D960
static bool RegisteredExitPlugin = tBehaviourFactorySingleton::Instance().RegisterNewClass<ExitPlugin>("ExitPlugin"); // 0x8416D9B0
static bool RegisteredSuggestVelocity = tBehaviourFactorySingleton::Instance().RegisterNewClass<SuggestVelocity>("SuggestVelocity"); // 0x8416DA00
// 0x8416DA50
#line 4575
static bool RegisteredAvoidSkater = tBehaviourFactorySingleton::Instance().RegisterNewClass<AvoidSkater>("AvoidSkater");
static bool RegisteredLookAt = tBehaviourFactorySingleton::Instance().RegisterNewClass<LookAt>("LookAt"); // 0x8416DAA0
static bool RegisteredPlugin = tBehaviourFactorySingleton::Instance().RegisterNewClass<Plugin>("Plugin"); // 0x8416DAF0
// 0x8416DB40
#line 4579
static bool RegisteredWander = tBehaviourFactorySingleton::Instance().RegisterNewClass<Wander>("Wander");
static bool RegisteredWanderAmbience = tBehaviourFactorySingleton::Instance().RegisterNewClass<WanderAmbience>("WanderAmbience"); // 0x8416DB90
static bool RegisteredWanderWait = tBehaviourFactorySingleton::Instance().RegisterNewClass<WanderWait>("WanderWait"); // 0x8416DBE0
// 0x8416DC30
#line 4583
static bool RegisteredSetStandardMotionIntent = tBehaviourFactorySingleton::Instance().RegisterNewClass<SetStandardMotionIntent>("SetStandardMotionIntent");
static bool RegisteredCell_Sink = tBehaviourFactorySingleton::Instance().RegisterNewClass<Cell_Sink>("Cell_Sink"); // 0x8416DC80
static bool RegisteredExit_Cell = tBehaviourFactorySingleton::Instance().RegisterNewClass<Exit_Cell>("Exit_Cell"); // 0x8416DCD0
static bool RegisteredStopChannel = tBehaviourFactorySingleton::Instance().RegisterNewClass<StopChannel>("StopChannel"); // 0x8416DD20
// 0x8416DD70
#line 4589
static bool RegisteredDoTakeDownPredictions = tBehaviourFactorySingleton::Instance().RegisterNewClass<DoTakeDownPredictions>("DoTakeDownPredictions");
static bool RegisteredTakeDownFailure = tBehaviourFactorySingleton::Instance().RegisterNewClass<TakeDownFailure>("TakeDownFailure"); // 0x8416DDC0
static bool RegisteredTakeDownSuccess = tBehaviourFactorySingleton::Instance().RegisterNewClass<TakeDownSuccess>("TakeDownSuccess"); // 0x8416DE10
static bool RegisteredAttemptTakeDown = tBehaviourFactorySingleton::Instance().RegisterNewClass<AttemptTakeDown>("AttemptTakeDown"); // 0x8416DE60
static bool RegisteredPedestrianDoTakeDown = tBehaviourFactorySingleton::Instance().RegisterNewClass<PedestrianDoTakeDown>("PedestrianDoTakeDown"); // 0x8416DEB0
static bool RegisteredPedestrianChaseSkater = tBehaviourFactorySingleton::Instance().RegisterNewClass<PedestrianChaseSkater>("PedestrianChaseSkater"); // 0x8416DF00
static bool RegisteredRestFromChase = tBehaviourFactorySingleton::Instance().RegisterNewClass<RestFromChase>("RestFromChase"); // 0x8416DF50
// 0x8416DFA0
#line 4597
static bool RegisteredIgnoreCollision = tBehaviourFactorySingleton::Instance().RegisterNewClass<IgnoreCollision>("IgnoreCollision");
// 0x8416DFF0
#line 4599
static bool RegisteredPreventAvoidSkater = tBehaviourFactorySingleton::Instance().RegisterNewClass<PreventAvoidSkater>("PreventAvoidSkater");
// 0x8416E040
#line 4601
static bool RegisteredStandAndWatchSkater = tBehaviourFactorySingleton::Instance().RegisterNewClass<StandAndWatchSkater>("StandAndWatchSkater");
static bool RegisteredTurnToFaceSkater = tBehaviourFactorySingleton::Instance().RegisterNewClass<TurnToFaceSkater>("TurnToFaceSkater"); // 0x8416E090
static bool RegisteredTauntSkater = tBehaviourFactorySingleton::Instance().RegisterNewClass<TauntSkater>("TauntSkater"); // 0x8416E0E0
static bool RegisteredDisappoint = tBehaviourFactorySingleton::Instance().RegisterNewClass<Disappoint>("Disappoint"); // 0x8416E130
// 0x8416E180
#line 4606
static bool RegisteredBigBlackPatrol = tBehaviourFactorySingleton::Instance().RegisterNewClass<BigBlackPatrol>("BigBlackPatrol");
// 0x8416E1D0
#line 4608
static bool RegisteredProTrackSkater = tBehaviourFactorySingleton::Instance().RegisterNewClass<ProTrackSkater>("ProTrackSkater");
static bool RegisteredProWaitingForSkater = tBehaviourFactorySingleton::Instance().RegisterNewClass<ProWaitingForSkater>("ProWaitingForSkater"); // 0x8416E220
// 0x8416E270
#line 4611
static bool RegisteredDisableHeavyCollision = tBehaviourFactorySingleton::Instance().RegisterNewClass<DisableHeavyCollision>("DisableHeavyCollision");
static bool RegisteredDisableCollisionSliding = tBehaviourFactorySingleton::Instance().RegisterNewClass<DisableCollisionSliding>("DisableCollisionSliding"); // 0x8416E2C0
// 0x8416E310
#line 4614
static bool RegisteredLockToCurrentPosition = tBehaviourFactorySingleton::Instance().RegisterNewClass<LockToCurrentPosition>("LockToCurrentPosition");
static bool RegisteredOverrideAnimData = tBehaviourFactorySingleton::Instance().RegisterNewClass<OverrideAnimData>("OverrideAnimData"); // 0x8416E360

} // namespace Behaviours
} // namespace Sk8
