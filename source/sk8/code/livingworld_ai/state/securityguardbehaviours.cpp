// (c) Electronic Arts. All Rights Reserved.
/// \file
/// State graph behaviours of the security guards: guarding their area, warning, investigating and following the
/// skater, chasing and catching him, breaking off and returning, registered with the behaviour factory.
#include "chasemanager.h"
#include "pedestrianaistate.h"
#include "be/be_stats.h"
#include "challenge/sk8challengesystem.h"
#include "debug/debugoverlay.h"
#include "entity/actor.h"
#include "entity/SkaterManager.h"
#include "generated/eventsys/messages/cmsgsecuritycaught.h"
#include "generated/eventsys/messages/cmsgsecuritygaveup.h"
#include "generated/eventsys/messages/cmsgsecurityspotted.h"
#include "interfaces/ianimremap.h"
#include "interfaces/ipedestrian.h"
#include "interfaces/isecurityguard.h"
#include "livingworld/entity/pedestrian/securityguard.h"
#include "livingworld/headtracking/livingworldheadtracking.h"
#include "livingworld/livingworldmanager.h"
#include "livingworld/meshman.h"
#include "livingworld/util/geotests.h"
#include "livingworld_ai/intent/intentgenpacket.h"
#include "livingworld_ai/Navigation/chaseglue.h"
#include "livingworld_ai/pathogen/meshstore.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_systemreckoning.h"
#include "scaffold/util/singletonholder.h"
#include "sim/sim.h"
#include "state/statebehaviour.h"
#include "state/statecontext.h"
#include "state/statehierarchicalcontroller.h"
#include "state/statefactory.h"
#include "state/StateState.h"

// 0x8416FD28
#line 29
static cVarFloatRef kHeadingCloseAngle("AI_SecurityGuard", "kHeadingCloseAngle", "Heading Close Angle", 15.0, 0.0, 1.0, NULL);
static cVarBoolRef kShowWarningDebug("AI_SecurityGuard", "kShowWarningDebug", "Show Warning Debug", false, NULL); // 0x8416FDA0
static cVarBoolRef kShowTakeDownDebug("AI_SecurityGuard", "kShowTakeDownDebug", "Show TakeDown Debug", false, NULL); // 0x8416FE00
static cVarBoolRef kShowChaseBehaviour("AI_SecurityGuard", "kShowChaseBehaviour", "Show Chase Debug Data", false, NULL); // 0x8416FE60
static cVarFloatRef kLookAheadTargetRadius("AI_SecurityGuard", "kLookAheadTargetRadius", "Target Ahead of Chaser when outside this radius", 0.0, 0.0, 10000.0, NULL); // 0x8416FEC0
static cVarBoolRef kShowLastInSkateZoneLocation("AI_SecurityGuard", "kShowLastInSkateZoneLocation", "Show Last InSkater Zone Position", false, NULL); // 0x8416FF38

namespace Sk8 {
namespace Behaviours {

typedef SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> > tDebugOverlaySingleton;

// The classes live only in this file; their members are defined in the class bodies (the linker map flags them
// inline; the generator's securityguardbehaviours.h, which no PDB file list names, is an empty stub now). Each
// behaviour runs on the state graph context of one security guard (UCOM interface ISecurityGuard).

/// Behaviour "GuardArea": the guard patrols the waypoints of its guard area at walking speed.
class GuardArea : public StateGraph::Behaviour
{
public:
    // 0x82B793E0
#line 47
    GuardArea(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82BA3F58
#line 52
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82BA3F68
#line 57
    virtual void Begin(StateGraph::Context &context) const
    {
        SecurityGuard *guard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        guard->SwitchNavigationMode(LivingWorld::INavigation::eNavigationType_Mesh);
        guard->GetNavigation()->SetTargetMode(LivingWorld::eNavTargetMode_Auto);
        guard->GetNavigation()->Seek(true);
        guard->SwitchTargetingMode(LivingWorld::ITargetIterator::eTargetingModeType_Waypoint);
        guard->SetGuardee(NULL);
        guard->GetAIStateStorage().mWarningCount = 0;
        guard->GetAIStateStorage().SetTimer(LivingWorld::eTimerType_NextWarnTimer, 0.0f);
        guard->GetNavigation()->SetSeekSpeed(2.0f);
        guard->GetNavigation()->SetRampedSpeed(0.0f);
        guard->GetChaseGlue().SetEnabled(false);
    }

    // 0x82BA4140
#line 75
    virtual void Update(StateGraph::Context &context) const
    {
        SecurityGuard *guard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        guard->SetAudioState(Audio::ePedestrianAudioState_SecurityGuardArea);
    }

    // 0x82BA41C8
#line 89
    virtual void End(StateGraph::Context &context) const
    {
        SecurityGuard *guard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        guard->GetNavigation()->ClearDebugTuningVelocityOverride();
    }
};

/// Behaviour "ChaseSkater": the guard chases the skater: registers as a chaser, targets the skater's position or a
/// point ahead of him (unless he runs at the guard or is close), with the chase glue keeping it near him.
class ChaseSkater : public StateGraph::Behaviour
{
    rw::math::vpu::VecFloat mExhaustTimeOut;
    float mOptimalDistanceFromSkater;
    float mGlueRange;
    float mGlueTimeOut;
    float mMaxSpeed;
    float mChaseTargetLeadTime;
    float mInitialOutOfViewTimeout;
    float mTargetAheadRadius;

public:
    // 0x82B79458
#line 103
    ChaseSkater(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr), mExhaustTimeOut(attr.GetFloat("setexhausttimeoutseconds"))
    {
        mOptimalDistanceFromSkater = attr.GetFloat("glue_optimaldistance");
        mGlueRange = attr.GetFloat("glue_activationrange");
        mGlueTimeOut = attr.GetFloat("glue_timer");
        mMaxSpeed = attr.GetFloat("glue_maxspeed");
        mChaseTargetLeadTime = attr.GetFloat("chasetargetleadtime");
        mInitialOutOfViewTimeout = attr.GetFloat("initialoutofviewtimeout");
        mTargetAheadRadius = 8.0f;
        if (attr.HasAttribute("targetaheadradius"))
            mTargetAheadRadius = attr.GetFloat("targetaheadradius");
    }

    // 0x82BA4260
#line 120
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82BDF528
#line 125
    virtual void Begin(StateGraph::Context &context) const
    {
        SecurityGuard *guard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        guard->GetNavigation()->SetRampedSpeed(6.0f);
        TheSimulation::Get().GetLivingWorldManager().GetChaseManager().RegisterChaser(*guard);
        guard->GetNavigation()->SetTargetMode(LivingWorld::eNavTargetMode_ExplicitDoAStar);
        guard->SetChasingSkater(true);
        guard->EnableSmoothing(false);
        guard->GetNavModifier(0).SetEnabled(true);

        Actor *skater = TheSimulation::Get().GetSkaterManager().FindByIndex(TheSimulation::Get().GetSkaterManager().GetLocalIndex());
        if (skater != NULL)
            guard->SetGuardee(skater);

        cMsgSecuritySpotted msg(guard->GetID());
        TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);

        guard->GetAIStateStorage().SetTimer(LivingWorld::eTimerType_ChaseExhaustionTimer, mExhaustTimeOut.GetFloat());
        guard->GetAIStateStorage().SetTimer(LivingWorld::eTimerType_OutOfViewTimer, mInitialOutOfViewTimeout);
        guard->GetNavigation()->Seek(true);
        guard->GetChaseGlue().Reset();
    }

    // 0x82BA4270
#line 159
    virtual void Update(StateGraph::Context &context) const
    {
        SecurityGuard *guard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        const Actor *skater = TheSimulation::Get().GetSkaterManager().GetLocal();
        const float dT = context.GetController()->GetDeltaTime();
        static_cast<BE::StatsBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_STATS))->UpdateStats(BE::StatsBackEnd::eStatistic_Total_Chase_Time, dT, false);
        static_cast<LivingWorld::ChaseGlue &>(guard->GetNavModifier(0)).SetParamData(mOptimalDistanceFromSkater, mGlueRange, mGlueTimeOut, mMaxSpeed, dT);

        float targetAheadRadius = mTargetAheadRadius;
        if (kLookAheadTargetRadius != 0.0f)
            targetAheadRadius = kLookAheadTargetRadius;

        if (skater == NULL)
            return;

        // How far the skater travels in the lead time, and how far away he is.
        const rw::math::vpu::Vector3 speedDistance = skater->GetPhysOut()->GetSystemReckoning()->GetDampedCentreOfMassVelocity() * mChaseTargetLeadTime;
        const rw::math::vpu::VecFloat distanceToSkater =
            rw::math::vpu::Magnitude(guard->GetPosition() - skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass());
        // Shipped quirk: the ratio is taken element by element against the travel vector, not its length.
        const rw::math::vpu::Vector3 skaterRangeRatio =
            rw::math::vpu::Clamp(rw::math::vpu::Abs(rw::math::vpu::Vector3(distanceToSkater.mV) / speedDistance),
                                 rw::math::vpu::Vector3(rw::math::vpu::VecFloat(0.0f).mV), rw::math::vpu::Vector3(rw::math::vpu::VecFloat(1.0f).mV));

        // The skater's velocity turned onto the ground plane, at full speed.
        const rw::math::vpu::Vector3 &skaterVelocity = skater->GetPhysOut()->GetSystemReckoning()->GetDampedCentreOfMassVelocity();
        const rw::math::vpu::Vector3 groundVelocity(skaterVelocity.GetX(), 0.0f, skaterVelocity.GetZ());
        const rw::math::vpu::Vector3 velocity = rw::math::vpu::Normalize(groundVelocity) * rw::math::vpu::Magnitude(skaterVelocity);
        guard->GetNavigation()->SetSeekSpeed((rw::math::vpu::Magnitude(skaterVelocity) + 1.8f).GetFloat());

        // Is the guard in front of the skater (in the cone along his path)?
        const rw::math::vpu::VecFloat distance(500.0f);
        const rw::math::vpu::VecFloat angle(45.0f);
        const bool guardAhead = geotest::PointInCone(guard->GetPosition(),
                                                     skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass() + rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f),
                                                     rw::math::vpu::Normalize(velocity), angle, distance);
        rw::math::vpu::Vector3 newTarget;
        if (guardAhead || targetAheadRadius > distanceToSkater)
            newTarget = skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass();
        else
            newTarget = velocity * mChaseTargetLeadTime * skaterRangeRatio + skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass();
        guard->GetNavigation()->TargetExplicit(newTarget, LivingWorld::eNavTargetMode_ExplicitDoAStar);

        if (kShowChaseBehaviour)
        {
            Debug::DebugOverlay &debugOverlay = tDebugOverlaySingleton::Get();
            debugOverlay.DrawText3D(guard->GetPosition() + rw::math::vpu::Vector3(1.0f, 2.0f, 1.0f), 100.0f, xcore::tRGBA::kGreen,
                                    "speed_distance: %f", speedDistance.GetX().GetFloat());
            debugOverlay.DrawText3D(guard->GetPosition() + rw::math::vpu::Vector3(1.0f, 1.9f, 1.0f), 100.0f, xcore::tRGBA::kGreen,
                                    "distance To Skater: %f", distanceToSkater.GetFloat());
            debugOverlay.DrawText3D(guard->GetPosition() + rw::math::vpu::Vector3(1.0f, 1.8f, 1.0f), 100.0f, xcore::tRGBA::kGreen,
                                    "speed_ratio: %f", skaterRangeRatio.GetX().GetFloat());

            const rw::math::vpu::Vector3 offset(0.0f, 1.5f, 0.0f);
            if (guardAhead)
                debugOverlay.DrawSphere(guard->GetPosition() + rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f), 0.02f, xcore::tRGBA::kBlack, xcore::tRGBA::kYellow, 12);

            const rw::math::vpu::Vector3 &skaterCentre = skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass();
            debugOverlay.DrawLine3D(skaterCentre, offset + skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass(), 1, xcore::tRGBA::kYellow, 12);
            debugOverlay.DrawLine3D(offset + skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass(),
                                    velocity * mChaseTargetLeadTime + (offset + skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass()), 1,
                                    xcore::tRGBA::kYellow, 12);
            debugOverlay.DrawLine3D(offset + guard->GetPosition() + rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f), offset + newTarget, 1, xcore::tRGBA::kPurple, 12);
            debugOverlay.DrawSphere(offset + newTarget, 0.05f, xcore::tRGBA::kBlue, xcore::tRGBA::kGray, 12);

            // Markers every half second along the skater's path.
            debugOverlay.DrawSphere(velocity * 0.5f + offset + skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass(), 0.02f, xcore::tRGBA::kBlue, xcore::tRGBA::kRed, 12);
            debugOverlay.DrawSphere(velocity * 1.0f + offset + skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass(), 0.03f, xcore::tRGBA::kBlue, xcore::tRGBA::kRed, 12);
            debugOverlay.DrawSphere(velocity * 1.5f + offset + skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass(), 0.02f, xcore::tRGBA::kBlue, xcore::tRGBA::kRed, 12);
            debugOverlay.DrawSphere(velocity * 2.0f + offset + skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass(), 0.03f, xcore::tRGBA::kBlue, xcore::tRGBA::kRed, 12);
            debugOverlay.DrawSphere(velocity * 2.5f + offset + skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass(), 0.02f, xcore::tRGBA::kBlue, xcore::tRGBA::kRed, 12);
            debugOverlay.DrawSphere(velocity * 3.0f + offset + skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass(), 0.03f, xcore::tRGBA::kBlue, xcore::tRGBA::kRed, 12);
            debugOverlay.DrawSphere(velocity * 3.5f + offset + skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass(), 0.02f, xcore::tRGBA::kBlue, xcore::tRGBA::kRed, 12);
            debugOverlay.DrawSphere(velocity * 4.0f + offset + skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass(), 0.03f, xcore::tRGBA::kBlue, xcore::tRGBA::kRed, 12);
        }
    }

    // 0x82BA5580
#line 275
    virtual void End(StateGraph::Context &context) const
    {
        SecurityGuard *guard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        guard->GetNavigation()->ClearDebugTuningVelocityOverride();
        guard->GetNavModifier(0).SetEnabled(false);
        guard->GetNavModifier(0).Reset();
    }
};

/// Behaviour "BreakOffChase": the guard gives up the chase (the skater escaped): unregisters, tells the challenge
/// system, counts the escape and stops.
class BreakOffChase : public StateGraph::Behaviour
{
public:
    // 0x82B79668
#line 303
    BreakOffChase(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82BA5690
#line 307
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82BD7AF0
#line 312
    virtual void Begin(StateGraph::Context &context) const
    {
        SecurityGuard *guard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        LivingWorld::ChaseManager &chaseManager = TheSimulation::Get().GetLivingWorldManager().GetChaseManager();
        chaseManager.UnRegisterChaser(*guard);
        chaseManager.UnRegisterWarner(*guard);

        cMsgSecurityGaveUp msg(guard->GetID());
        TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);

        BE::StatsBackEnd &stats = *static_cast<BE::StatsBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_STATS));
        stats.UpdateStats(BE::StatsBackEnd::eStatistic_Number_of_Escape_from_Chases, 1.0f, false);
        stats.UpdateStats(BE::StatsBackEnd::eStatistic_Chase_Number_of_Chases_Caused, 1.0f, false);
        guard->GetChaseGlue().SetEnabled(false);
    }

    // 0x82BA56A0
#line 338
    virtual void Update(StateGraph::Context &context) const
    {
        SecurityGuard *guard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        guard->GetNavigation()->SetSeekSpeed(0.0f);
    }

    // 0x82BA5740
#line 345
    virtual void End(StateGraph::Context &context) const
    {
        SecurityGuard *guard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        guard->GetNavigation()->ClearDebugTuningVelocityOverride();
    }
};

/// Behaviour "ReturnToGuardArea": the guard walks back to the closest waypoint of its area.
class ReturnToGuardArea : public StateGraph::Behaviour
{
public:
    // 0x82B796D0
#line 361
    ReturnToGuardArea(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82BA57D8
#line 365
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82BD7D40
#line 370
    virtual void Begin(StateGraph::Context &context) const
    {
        SecurityGuard *guard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        guard->SetGuardee(NULL);
        LivingWorld::ChaseManager &chaseManager = TheSimulation::Get().GetLivingWorldManager().GetChaseManager();
        chaseManager.UnRegisterChaser(*guard);
        chaseManager.UnRegisterWarner(*guard);
        guard->SetChasingSkater(false);
        guard->ResetHasCollidedWithSkater();
        guard->GetNavigation()->SetSeekSpeed(2.0f);
        guard->GetNavigation()->SetRampedSpeed(0.0f);
        guard->TargetClosestWaypoint(guard->GetPosition());
        guard->EnableSmoothing(true);
        guard->GetChaseGlue().SetEnabled(false);
    }

    // 0x82B79758
#line 392
    virtual void Update(StateGraph::Context &context) const
    {
    }

    // 0x82BA57E8
#line 397
    virtual void End(StateGraph::Context &context) const
    {
        SecurityGuard *guard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        guard->ResetGuard();
        guard->GetNavigation()->ClearDebugTuningVelocityOverride();
    }
};

/// Behaviour "SecurityGuardInvestigate": the guard walks ("speed", default 3) to where it last heard the skater
/// (inside its guard area) for "timeout" seconds, calling it in on the radio now and then ("radio" chance per
/// update, default 0.1).
class SecurityGuardInvestigate : public StateGraph::Behaviour
{
public:
    /// Per-guard state: where the guard investigates.
    class Data : public StateGraph::Instance
    {
    public:
        rw::math::vpu::Vector3 mLastAudible;

        // 0x82BA5890
#line 414
        Data() : mLastAudible(0.0f, 0.0f, 0.0f) {}
    };

private:
    rw::math::vpu::VecFloat mInvestigateTimeOut;
    float mRadioRate;
    float mSpeed;

public:
    // 0x82B79778
#line 422
    SecurityGuardInvestigate(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr), mInvestigateTimeOut(attr.GetFloat("timeout"))
    {
        mRadioRate = attr.GetFloat("radio", 0.1f);
        mSpeed = attr.GetFloat("speed", 3.0f);
    }

    // 0x82BA5918
#line 426
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new Data;
    }

    // 0x82BA5A38
#line 431
    virtual void Begin(StateGraph::Context &context) const
    {
        SecurityGuard *guard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        guard->GetAIStateStorage().SetTimer(LivingWorld::eTimerType_InvestigateTimer, mInvestigateTimeOut.GetFloat());
        guard->SwitchNavigationMode(LivingWorld::INavigation::eNavigationType_Mesh);

        // Investigate the sound if it came from inside the guard area, else stay put.
        Data *data = context.GetInstance<Data>();
        const rw::math::vpu::Vector3 &lastAudible = guard->GetPerception()->GetLastAudible().mPosition;
        if (guard->PositionIsInGuardArea(lastAudible))
            data->mLastAudible = lastAudible;
        else
            data->mLastAudible = guard->GetPosition();
        guard->GetPerception()->ClearLastAudible();
    }

    // 0x82BD0180
#line 456
    virtual void Update(StateGraph::Context &context) const
    {
        SecurityGuard *guard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        LivingWorld::Navigation *navigation = guard->GetNavigation();
        Data *data = context.GetInstance<Data>();
        if (guard->GetPerception()->HasAudible())
        {
            const rw::math::vpu::Vector3 &lastAudible = guard->GetPerception()->GetLastAudible().mPosition;
            if (guard->PositionIsInGuardArea(lastAudible))
                data->mLastAudible = lastAudible;
        }

        navigation->TargetExplicit(data->mLastAudible, LivingWorld::eNavTargetMode_ExplicitDoAStar);
        float speed;
        if (navigation->HasArrivedXZ(data->mLastAudible))
        {
            navigation->SetRampedSpeed(0.0f);
            speed = 0.0f;
        }
        else
        {
            navigation->SetRampedSpeed(mSpeed);
            speed = mSpeed;
        }
        navigation->SetSeekSpeed(speed);

        // Now and then, once the last channel animation has finished, a radio call.
        if (guard->GetPedAnimData().GetChannelInfo().Status != tPedChannelInfo::ePedChannelStatus_Finished || LivingWorld::Manager::LWRand() >= mRadioRate)
            return;

        Util::FastString<36> remappedAnimName("SGRadioChannel");
        Anim::IAnimRemap *animRemap;
        if (context.GetEntity()->QueryInterface(&animRemap))
            animRemap->RemapAnim("SGRadioChannel", remappedAnimName);
        guard->GetPedAnimData().PlayChannelAnim(remappedAnimName, 0.2f, 0.2f, false);
    }

    // 0x82BA5BA8
#line 506
    virtual void End(StateGraph::Context &context) const
    {
        SecurityGuard *guard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        guard->GetAIStateStorage().SetTimer(LivingWorld::eTimerType_InvestigateTimer, 0.0f);
        guard->GetPedAnimData().StopChannels(0.4f);
    }
};

/// Behaviour "SecurityGuardFollowSkater": the guard follows the skater on foot, looking at him: at "maxSpeed"
/// (default 8) while farther than "walkDistance" (default 10), else walking.
class SecurityGuardFollowSkater : public StateGraph::Behaviour
{
    float mWalkDistance;
    float mMaxSpeed;

public:
    // 0x82B79890
#line 524
    SecurityGuardFollowSkater(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr)
    {
        mWalkDistance = attr.GetFloat("walkDistance", 10.0f);
        mMaxSpeed = attr.GetFloat("maxSpeed", 8.0f);
    }

    // 0x82BA5C68
#line 528
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82BA5C78
#line 533
    virtual void Begin(StateGraph::Context &context) const
    {
        SecurityGuard *guard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        guard->SwitchNavigationMode(LivingWorld::INavigation::eNavigationType_Mesh);
        const Actor *skater = TheSimulation::Get().GetSkaterManager().FindByIndex(TheSimulation::Get().GetSkaterManager().GetLocalIndex());
        guard->GetNavigation()->TargetExplicit(skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass(), LivingWorld::eNavTargetMode_ExplicitDoAStar);
        guard->GetNavigation()->Seek(true);
        guard->GetHeadTargeting().PushHeadTrackingMode(LivingWorld::cLivingWorldHeadTracking::eHeadTrackingTarget_SkaterCenterOfMass);
    }

    // 0x82BA5ED0
#line 546
    virtual void Update(StateGraph::Context &context) const
    {
        SecurityGuard *guard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        LivingWorld::Navigation *navigation = guard->GetNavigation();
        const Actor *skater = TheSimulation::Get().GetSkaterManager().FindByIndex(TheSimulation::Get().GetSkaterManager().GetLocalIndex());
        const rw::math::vpu::Vector3 skaterCOM = skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass();
        navigation->TargetExplicit(skaterCOM, LivingWorld::eNavTargetMode_ExplicitDoAStar);

        if ((rw::math::vpu::MagnitudeSquared(guard->GetPosition() - skaterCOM) - mWalkDistance * mWalkDistance).GetFloat() >= 0.0f)
            guard->GetNavigation()->SetSeekSpeed(mMaxSpeed);
        else
            guard->GetNavigation()->SetSeekSpeed(2.0f);
    }

    // 0x82BA6180
#line 571
    virtual void End(StateGraph::Context &context) const
    {
        SecurityGuard *guard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        guard->GetHeadTargeting().PopHeadTrackingMode();
    }
};

/// Behaviour "SecurityWatchWarnedSkater": the guard stops 2 m towards the skater it warned and watches him.
class SecurityWatchWarnedSkater : public StateGraph::Behaviour
{
    rw::math::vpu::VecFloat mInvestigateTimeOut;

public:
    // 0x82B79968
#line 587
    SecurityWatchWarnedSkater(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr), mInvestigateTimeOut(attr.GetFloat("timeout")) {}

    // 0x82BA6230
#line 591
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82BA6240
#line 596
    virtual void Begin(StateGraph::Context &context) const
    {
        SecurityGuard *guard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        guard->GetHeadTargeting().PushHeadTrackingMode(LivingWorld::cLivingWorldHeadTracking::eHeadTrackingTarget_SkaterCenterOfMass);
        guard->SwitchNavigationMode(LivingWorld::INavigation::eNavigationType_Mesh);
    }

    // 0x82BA6318
#line 605
    virtual void Update(StateGraph::Context &context) const
    {
        const Actor *skater = TheSimulation::Get().GetSkaterManager().FindByIndex(TheSimulation::Get().GetSkaterManager().GetLocalIndex());
        SecurityGuard *guard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        const rw::math::vpu::Vector3 newTarget =
            guard->GetPosition() + rw::math::vpu::Normalize(skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass() - guard->GetPosition()) * 2.0f;
        guard->GetNavigation()->TargetExplicit(newTarget, LivingWorld::eNavTargetMode_ExplicitNoSeekNoAstar);
        guard->GetNavigation()->SetSeekSpeed(0.0f);
    }

    // 0x82BA6610
#line 616
    virtual void End(StateGraph::Context &context) const
    {
        SecurityGuard *guard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        guard->GetHeadTargeting().PopHeadTrackingMode();
    }
};

/// Behaviour "SecurityGuardIssueWarning": the guard walks up to the skater and warns him (DoWarning), at most every
/// "timebeforenextwarn" seconds; the audio follows the warning count.
class SecurityGuardIssueWarning : public StateGraph::Behaviour
{
    rw::math::vpu::VecFloat mTimeBeforeNextWarn;

public:
    // 0x82B79A20
#line 633
    SecurityGuardIssueWarning(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr)
    {
        mTimeBeforeNextWarn = attr.GetFloat("timebeforenextwarn");
    }

    // 0x82BA66C0
#line 639
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82BE8AE0
#line 644
    virtual void Begin(StateGraph::Context &context) const
    {
        SecurityGuard *guard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        DoWarning(guard);
        guard->GetHeadTargeting().PushHeadTrackingMode(LivingWorld::cLivingWorldHeadTracking::eHeadTrackingTarget_SkaterCenterOfMass);

        const unsigned int warningCount = guard->GetAIStateStorage().mWarningCount;
        if (warningCount == 1)
            guard->SetAudioState(Audio::ePedestrianAudioState_SecurityGuardIssueWarningOne);
        else if (warningCount == 2)
            guard->SetAudioState(Audio::ePedestrianAudioState_SecurityGuardIssueWarningTwo);
        else
            guard->SetAudioState(Audio::ePedestrianAudioState_SecurityGuardIssueWarning);
    }

    // 0x82BA66D0
#line 667
    virtual void Update(StateGraph::Context &context) const
    {
        SecurityGuard *guard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        if (guard->GetNavigation()->HasArrivedXZ(guard->GetNavigation()->GetInterimPathTarget()))
            guard->GetNavigation()->SetSeekSpeed(0.0f);
        // Bug kept from the shipped code: the speed is set to 1.8 again right away, so the guard never stops here.
        guard->GetNavigation()->SetSeekSpeed(1.8f);
    }

    // 0x82BD0D70
#line 680
    virtual void End(StateGraph::Context &context) const
    {
        SecurityGuard *guard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        guard->GetNavigation()->ClearDebugTuningVelocityOverride();
        guard->GetHeadTargeting().PopHeadTrackingMode();

        // Stop monitoring the warning packet; the intent system deletes it while it is queued or running.
        LivingWorld::cIntentGenPacket *warnPacket =
            guard->GetAIStateStorage().GetMonitoredIntent(LivingWorld::tPedestrianStateStorage::kSGIntentRegistrationName);
        if (warnPacket != NULL)
        {
            guard->GetAIStateStorage().ClearMonitoredIntent(LivingWorld::tPedestrianStateStorage::kSGIntentRegistrationName);
            if (warnPacket->GetPacketState() == LivingWorld::cIntentGenPacket::ePacketState_Active
                || warnPacket->GetPacketState() == LivingWorld::cIntentGenPacket::ePacketState_InQueue)
                warnPacket->SetManagedPacket(true);
            else
                delete warnPacket;
        }
    }

    /**
      \brief Gives one warning: walks 2 m towards the skater, counts the warning, restarts the warning timer and plays
             the warning, turned towards the skater's side when he is not in front.
      \param pSecurityGuard  The warning guard.
    */
    // 0x82BE46F0
#line 703
    void DoWarning(Sk8::SecurityGuard *pSecurityGuard) const
    {
        const Actor *skater = TheSimulation::Get().GetSkaterManager().FindByIndex(TheSimulation::Get().GetSkaterManager().GetLocalIndex());
        if (skater != NULL)
        {
            const rw::math::vpu::Vector3 newTarget =
                pSecurityGuard->GetPosition() + rw::math::vpu::Normalize(skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass() - pSecurityGuard->GetPosition()) * 2.0f;
            pSecurityGuard->GetNavigation()->TargetExplicit(newTarget, LivingWorld::eNavTargetMode_ExplicitDoAStar);
        }

        ++pSecurityGuard->GetAIStateStorage().mWarningCount;
        pSecurityGuard->GetAIStateStorage().SetTimer(LivingWorld::eTimerType_NextWarnTimer, mTimeBeforeNextWarn.GetFloat());

        // Bug kept from the shipped code: the skater is used below even when there is none.
        const rw::math::vpu::VecFloat angle(10.0f);
        const rw::math::vpu::VecFloat distance(45.0f);
        const bool skaterInFront = geotest::PointInCone(skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass(), pSecurityGuard->GetPosition(),
                                                        pSecurityGuard->GetTransform().GetZ(), angle, distance);
        LivingWorld::cIntentGenPacket *warnPacket = new (kMemCategory_LivingWorld, "Warn IntentPacket", EA::Allocator::MEM_PERM) LivingWorld::cIntentGenPacket(false);
        LivingWorld::cIntentGenPacketStage packetStage("Warn");
        packetStage.SetRotateToTarget(false);
        if (!skaterInFront)
        {
            const geotest::eQuadrant quadrant = geotest::ResolveQuadrant(pSecurityGuard->GetPosition(), pSecurityGuard->GetTransform().GetZ(),
                                                                         skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass(), NULL);
            if (quadrant == geotest::eQuadrant_FrontLeft)
                packetStage.AddAnimIntent("WarnLeft");
            else if (quadrant == geotest::eQuadrant_FrontRight)
                packetStage.AddAnimIntent("WarnRight");
        }

        if (kShowWarningDebug)
        {
            Debug::DebugOverlay &debugOverlay = tDebugOverlaySingleton::Get();
            // Bug kept from the shipped code: the arrow points along the sum, not the difference, of the positions.
            const rw::math::vpu::Vector3 &skaterCentre = skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass();
            const rw::math::vpu::Vector3 arrowEnd = rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f)
                + (rw::math::vpu::Normalize(skaterCentre + pSecurityGuard->GetPosition()) + skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass());
            debugOverlay.DrawArrow(skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass() + rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f), arrowEnd,
                                   xcore::tRGBA::kBlack, xcore::tRGBA::kOrange, 60);
            debugOverlay.DrawText2DPersistent(480, 320, xcore::tRGBA::kOrange, true, 120, "This is Security! Beat it  P U N K! No SkaterBoarding Here : %d!!!",
                                              pSecurityGuard->GetAIStateStorage().mWarningCount);
        }

        warnPacket->AddPacketStage(packetStage);
        if (pSecurityGuard->GetAIStateStorage().RegisterIntentMonitor(LivingWorld::tPedestrianStateStorage::kSGIntentRegistrationName, warnPacket))
            pSecurityGuard->SuggestNextIntent(warnPacket);
        else
            delete warnPacket;
    }
};

/// Behaviour "SecurityWaitForSkaterToLeaveBuffer": the guard waits at the last place it saw the skater in the
/// no-skate zone, for "timeout" seconds (default 8, restarted while the skater is in the guard buffer).
class SecurityWaitForSkaterToLeaveBuffer : public StateGraph::Behaviour
{
    float mfTimeout;

public:
    // 0x82B79AF0
#line 785
    SecurityWaitForSkaterToLeaveBuffer(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr)
    {
        mfTimeout = 8.0f;
        if (attr.HasAttribute("timeout"))
            mfTimeout = attr.GetFloat("timeout");
    }

    // 0x82BA6828
#line 793
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82BD7F58
#line 798
    virtual void Begin(StateGraph::Context &context) const
    {
        SecurityGuard *guard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        guard->GetNavigation()->ClearDebugTuningVelocityOverride();
        guard->GetAIStateStorage().SetTimer(LivingWorld::eTimerType_NoSkateBuffer, mfTimeout);
        guard->GetChaseGlue().SetEnabled(false);
        TheSimulation::Get().GetLivingWorldManager().GetChaseManager().UnRegisterChaser(*guard);
    }

    // 0x82BA6838
#line 810
    virtual void Update(StateGraph::Context &context) const
    {
        SecurityGuard *guard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        const Actor *skater = TheSimulation::Get().GetSkaterManager().FindByIndex(TheSimulation::Get().GetSkaterManager().GetLocalIndex());
        if (skater != NULL && guard->PositionIsInGuardBuffer(skater->GetPosition()))
            guard->GetAIStateStorage().SetTimer(LivingWorld::eTimerType_NoSkateBuffer, mfTimeout);

        rw::math::vpu::Vector3 newTarget = TheSimulation::Get().GetLivingWorldManager().GetChaseManager().GetLastKnownNoSkateZonePosition();
        if (guard->GetNavigation()->HasArrivedXZ(newTarget))
        {
            // There: face the skater (bug kept from the shipped code: without a skater it is used anyway).
            guard->GetNavigation()->TargetExplicit(skater->GetPosition(), LivingWorld::eNavTargetMode_ExplicitNoSeekNoAstar);
            guard->GetNavigation()->SetRampedSpeed(0.0f);
            guard->GetNavigation()->SetSeekSpeed(0.0f);
        }
        else
        {
            guard->GetNavigation()->TargetExplicit(newTarget, LivingWorld::eNavTargetMode_ExplicitDoAStar);
            guard->GetNavigation()->SetSeekSpeed(1.8f);
        }
        guard->SetAudioState(Audio::ePedestrianAudioState_SecurityWaitingForSkaterToLeaveArea);
    }
};

/// Behaviour "SecurityGuardAlert": the guard plays its "Alert" intent (monitored under kSGAlertRegistrationName).
class SecurityGuardAlert : public StateGraph::Behaviour
{
public:
    // 0x82B79BB0
#line 849
    SecurityGuardAlert(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82BA6BF8
#line 853
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82BE4E98
#line 858
    virtual void Begin(StateGraph::Context &context) const
    {
        SecurityGuard *guard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        LivingWorld::cIntentGenPacket *alertPacket = new (kMemCategory_LivingWorld, "Alert IntentPacket", EA::Allocator::MEM_PERM) LivingWorld::cIntentGenPacket(false);
        LivingWorld::cIntentGenPacketStage packetStage("Alert");
        packetStage.SetRotateToTarget(true);
        alertPacket->AddPacketStage(packetStage);
        guard->SuggestNextIntent(alertPacket);
        guard->GetAIStateStorage().RegisterIntentMonitor(LivingWorld::tPedestrianStateStorage::kSGAlertRegistrationName, alertPacket);
    }

    // 0x82BD0F00
#line 875
    virtual void End(StateGraph::Context &context) const
    {
        SecurityGuard *guard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        LivingWorld::cIntentGenPacket *alertPacket =
            guard->GetAIStateStorage().GetMonitoredIntent(LivingWorld::tPedestrianStateStorage::kSGAlertRegistrationName);
        if (alertPacket != NULL)
        {
            guard->GetAIStateStorage().ClearMonitoredIntent(LivingWorld::tPedestrianStateStorage::kSGAlertRegistrationName);
            // A queued packet must leave the intent queue before it is deleted.
            if (alertPacket->IsInQueue())
                guard->ClearAllIntents();
            delete alertPacket;
        }
    }
};

/// Behaviour "SecurityGuardCollideState": state of a guard hit by something; remembers a hit by the local player.
class SecurityGuardCollideState : public StateGraph::Behaviour
{
public:
    // 0x82B79C18
#line 903
    SecurityGuardCollideState(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82BA6C08
#line 907
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82BA6C18
#line 912
    virtual void Begin(StateGraph::Context &context) const
    {
        SecurityGuard *guard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        if (guard->GetAIStateStorage().mEntityCollisionData.mbColliderIsLocalPlayer)
            guard->SetHasCollidedWithSkater();
    }
};

/// Behaviour "RecordSkaterNoSkateZonePosition": while the local skater is in the guard area on a nav mesh cell of
/// zero cost (the no-skate zone), records his position with the chase manager.
class RecordSkaterNoSkateZonePosition : public StateGraph::Behaviour
{
public:
    // 0x82B79C98
#line 928
    RecordSkaterNoSkateZonePosition(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82BA6CA8
#line 932
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82BE4FC0
#line 937
    virtual void Update(StateGraph::Context &context) const
    {
        const SecurityGuard *guard = static_cast<const SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        const Actor *skater = TheSimulation::Get().GetSkaterManager().FindByIndex(TheSimulation::Get().GetSkaterManager().GetLocalIndex());
        if (skater == NULL || !skater->IsLocalPlayer())
            return;

        // Circle colour: green outside the guard area, orange on a cell with a cost, red where recorded.
        const xcore::tRGBA *colour;
        if (guard->PositionIsInGuardArea(skater->GetPosition()))
        {
            const Pathogen::tMeshCell meshCell = TheSimulation::Get().GetLivingWorldManager().GetMeshMan().GetMeshStore().GetMeshCell(skater->GetPosition());
            if (Pathogen::MeshStore::GetCellScore(meshCell, 0.0f) <= 0.0f)
            {
                TheSimulation::Get().GetLivingWorldManager().GetChaseManager().SetLastKnowNoSkateZonePosition(skater->GetPosition());
                if (!kShowLastInSkateZoneLocation)
                    return;
                colour = &xcore::tRGBA::kRed;
            }
            else
            {
                if (!kShowLastInSkateZoneLocation)
                    return;
                colour = &xcore::tRGBA::kOrange;
            }
        }
        else
        {
            if (!kShowLastInSkateZoneLocation)
                return;
            colour = &xcore::tRGBA::kGreen;
        }

        tDebugOverlaySingleton::Get().DrawCircle(skater->GetPosition(), 0.5f, 5, *colour, xcore::tRGBA::kTransparent, 12);
    }
};

/// Behaviour "StartBeginChaseTimer": registers the guard as a warner and starts the timer before the chase begins
/// ("timebeforechase"), once.
class StartBeginChaseTimer : public StateGraph::Behaviour
{
    float mTimeBeforeChase;

public:
    // 0x82B79D00
#line 989
    StartBeginChaseTimer(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr)
    {
        mTimeBeforeChase = attr.GetFloat("timebeforechase");
    }

    // 0x82BA6CB8
#line 993
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82BDF910
#line 998
    virtual void Begin(StateGraph::Context &context) const
    {
        SecurityGuard *guard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        LivingWorld::tPedestrianStateStorage &storage = guard->GetAIStateStorage();
        TheSimulation::Get().GetLivingWorldManager().GetChaseManager().RegisterWarner(*guard);
        if (!storage.mbStartChaseTimer)
        {
            storage.SetTimer(LivingWorld::eTimerType_StartChase, mTimeBeforeChase);
            storage.mbStartChaseTimer = 1;
        }
    }
};

/// Behaviour "ClearBeginChaseTimer": stops the timer StartBeginChaseTimer started.
class ClearBeginChaseTimer : public StateGraph::Behaviour
{
public:
    // 0x82B79DA0
#line 1020
    ClearBeginChaseTimer(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82BA6CC8
#line 1024
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82BA6CD8
#line 1029
    virtual void Begin(StateGraph::Context &context) const
    {
        SecurityGuard *guard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        LivingWorld::tPedestrianStateStorage &storage = guard->GetAIStateStorage();
        if (storage.mbStartChaseTimer)
        {
            storage.SetTimer(LivingWorld::eTimerType_StartChase, 0.0f);
            storage.mbStartChaseTimer = 0;
        }
    }
};

/// Behaviour "StartForceWarnTimer": starts the timer after which the guard warns anyway ("timebeforewarn").
class StartForceWarnTimer : public StateGraph::Behaviour
{
    float mTimeBeforeForcedWarning;

public:
    // 0x82B79E08
#line 1048
    StartForceWarnTimer(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr)
    {
        mTimeBeforeForcedWarning = attr.GetFloat("timebeforewarn");
    }

    // 0x82BA6D90
#line 1052
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82BA6DA0
#line 1057
    virtual void Begin(StateGraph::Context &context) const
    {
        SecurityGuard *guard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        guard->GetAIStateStorage().SetTimer(LivingWorld::eTimerType_ForceWarnTimer, mTimeBeforeForcedWarning);
    }
};

/// Behaviour "SetIsDangerous": marks the guard dangerous while the state runs.
class SetIsDangerous : public StateGraph::Behaviour
{
public:
    // 0x82B79EA8
#line 1074
    SetIsDangerous(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82BA6E30
#line 1078
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82BA6E40
#line 1083
    virtual void Begin(StateGraph::Context &context) const
    {
        SecurityGuard *guard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        guard->GetAIStateStorage().mbSGIsDangerous = 1;
    }

    // 0x82BA6EC0
#line 1092
    virtual void End(StateGraph::Context &context) const
    {
        SecurityGuard *guard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        guard->GetAIStateStorage().mbSGIsDangerous = 0;
    }
};

/// Behaviour "TauntUnreachableSkater": a guard that cannot reach the skater stops and waves at him (a warning
/// animation towards his side) every "warnTimer" seconds (default 10).
class TauntUnreachableSkater : public StateGraph::Behaviour
{
    float mWarnTimer;

public:
    // 0x82B79F10
#line 1107
    TauntUnreachableSkater(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr)
    {
        mWarnTimer = attr.GetFloat("warnTimer", 10.0f);
    }

    // 0x82BA6F40
#line 1111
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82BA6F50
#line 1116
    virtual void Begin(StateGraph::Context &context) const
    {
        SecurityGuard *guard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        guard->GetAIStateStorage().SetTimer(LivingWorld::eTimerType_NextWarnTimer, 0.0f);
        guard->GetHeadTargeting().PushHeadTrackingMode(LivingWorld::cLivingWorldHeadTracking::eHeadTrackingTarget_SkaterCenterOfMass);
    }

    // 0x82BD1028
#line 1124
    virtual void Update(StateGraph::Context &context) const
    {
        SecurityGuard *guard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        if (!(guard->GetNavigation()->GetSeekSpeed() < 1.0f))
            return;
        if (guard->GetAIStateStorage().GetTimer(LivingWorld::eTimerType_NextWarnTimer) > 0.0f)
            return;
        if (guard->GetPedAnimData().GetChannelInfo().Status != tPedChannelInfo::ePedChannelStatus_Finished)
            return;

        const rw::math::vpu::VecFloat angle(10.0f);
        const rw::math::vpu::VecFloat distance(45.0f);
        const Actor *skater = TheSimulation::Get().GetSkaterManager().FindByIndex(TheSimulation::Get().GetSkaterManager().GetLocalIndex());
        if (skater == NULL)
            return;

        const char *warnAnim = "WarnForward";
        if (!geotest::PointInCone(skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass(), guard->GetPosition(), guard->GetTransform().GetZ(), angle, distance))
        {
            const geotest::eQuadrant quadrant = geotest::ResolveQuadrant(guard->GetPosition(), guard->GetTransform().GetZ(),
                                                                         skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass(), NULL);
            if (quadrant == geotest::eQuadrant_FrontLeft)
                warnAnim = "WarnLeft";
            else if (quadrant == geotest::eQuadrant_FrontRight)
                warnAnim = "WarnRight";
        }

        Util::FastString<36> remappedAnimName(warnAnim);
        Anim::IAnimRemap *animRemap;
        if (context.GetEntity()->QueryInterface(&animRemap))
            animRemap->RemapAnim(warnAnim, remappedAnimName);
        guard->GetPedAnimData().TransitionChannelAnim(remappedAnimName, 0.2f, 0.2f, 0.2f, false);
        guard->GetAIStateStorage().SetTimer(LivingWorld::eTimerType_NextWarnTimer, mWarnTimer);
    }

    // 0x82BA7020
#line 1185
    virtual void End(StateGraph::Context &context) const
    {
        SecurityGuard *guard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        guard->GetAIStateStorage().SetTimer(LivingWorld::eTimerType_NextWarnTimer, 0.0f);
        guard->GetHeadTargeting().PopHeadTrackingMode();
        guard->GetPedAnimData().StopChannels(0.2f);
    }
};

/// Behaviour "CatchSkater": the guard caught the skater: counts the take down, unregisters, starts the success and
/// return time-outs and tells the challenge system.
class CatchSkater : public StateGraph::Behaviour
{
public:
    // 0x82B79FB8
#line 1204
    CatchSkater(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82BA7108
#line 1208
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82BD80A8
#line 1213
    virtual void Begin(StateGraph::Context &context) const
    {
        BE::StatsBackEnd &stats = *static_cast<BE::StatsBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_STATS));
        stats.UpdateStats(BE::StatsBackEnd::eStatistic_Chase_Number_of_Chases_Caught, 1.0f, false);
        stats.UpdateStats(BE::StatsBackEnd::eStatistic_Chase_Number_of_Chases_Caused, 1.0f, false);

        SecurityGuard *guard = static_cast<SecurityGuard *>(UCOM::QueryInterface<ISecurityGuard>(context.GetEntity()));
        TheSimulation::Get().GetLivingWorldManager().GetChaseManager().UnRegisterChaser(*guard);
        guard->GetAIStateStorage().SetTimer(LivingWorld::eTimerType_TakeDownSuccessTimeout, 5.0f);
        guard->GetAIStateStorage().SetTimer(LivingWorld::eTimerType_ReturnToGuardAreaIgnoreTimeout, 10.0f);

        cMsgSecurityCaught msg(guard->GetID());
        TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
        stats.UpdateStats(BE::StatsBackEnd::eStatistic_Number_of_Takedown_by_Security_Guard, 1.0f, false);
        Debug::DebugOverlay &debugOverlay = tDebugOverlaySingleton::Get();
        debugOverlay.DrawText2DPersistent(480, 360, xcore::tRGBA::kRed, true, 120, "You have been Taken Down!");
    }

    // 0x82B7A008
#line 1241
    virtual void Update(StateGraph::Context &context) const
    {
    }

    // 0x82B7A010
#line 1246
    virtual void End(StateGraph::Context &context) const
    {
    }
};

/// Behaviour "PauseChaseTimer": pauses the chase while the state runs.
class PauseChaseTimer : public StateGraph::Behaviour
{
public:
    // 0x82B7A030
#line 1258
    PauseChaseTimer(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82BA7118
#line 1262
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82BA7128
#line 1267
    virtual void Begin(StateGraph::Context &context) const
    {
        TheSimulation::Get().GetLivingWorldManager().GetChaseManager().PauseChase();
    }

    // 0x82BA71F0
#line 1272
    virtual void End(StateGraph::Context &context) const
    {
        TheSimulation::Get().GetLivingWorldManager().GetChaseManager().UnPauseChase();
    }
};

/// The behaviour factory the behaviours register with.
typedef StateGraph::Factory<StateGraph::Behaviour, StateGraph::State> tBehaviourFactory;
typedef SingletonHolder<tBehaviourFactory, DynamicMemorySingletonTypeTraits<tBehaviourFactory> > tBehaviourFactorySingleton;

// 0x8416FF98
#line 1279
static bool RegisteredPauseChaseTimer = tBehaviourFactorySingleton::Instance().RegisterNewClass<PauseChaseTimer>("PauseChaseTimer");
static bool RegisteredRecordSkaterNoSkateZonePosition = tBehaviourFactorySingleton::Instance().RegisterNewClass<RecordSkaterNoSkateZonePosition>("RecordSkaterNoSkateZonePosition"); // 0x8416FFE8
static bool RegisteredSecurityGuardCollideState = tBehaviourFactorySingleton::Instance().RegisterNewClass<SecurityGuardCollideState>("SecurityGuardCollideState"); // 0x84170038
static bool RegisteredSecurityWatchWarnedSkater = tBehaviourFactorySingleton::Instance().RegisterNewClass<SecurityWatchWarnedSkater>("SecurityWatchWarnedSkater"); // 0x84170088
static bool RegisteredSecurityWaitForSkaterToLeaveBuffer = tBehaviourFactorySingleton::Instance().RegisterNewClass<SecurityWaitForSkaterToLeaveBuffer>("SecurityWaitForSkaterToLeaveBuffer"); // 0x841700D8
static bool RegisteredSecurityGuardInvestigate = tBehaviourFactorySingleton::Instance().RegisterNewClass<SecurityGuardInvestigate>("SecurityGuardInvestigate"); // 0x84170128
static bool RegisteredSecurityGuardFollowSkater = tBehaviourFactorySingleton::Instance().RegisterNewClass<SecurityGuardFollowSkater>("SecurityGuardFollowSkater"); // 0x84170178
static bool RegisteredSecurityGuardIssueWarning = tBehaviourFactorySingleton::Instance().RegisterNewClass<SecurityGuardIssueWarning>("SecurityGuardIssueWarning"); // 0x841701C8
static bool RegisteredBreakOffChase = tBehaviourFactorySingleton::Instance().RegisterNewClass<BreakOffChase>("BreakOffChase"); // 0x84170218
static bool RegisteredSecurityGuardAlert = tBehaviourFactorySingleton::Instance().RegisterNewClass<SecurityGuardAlert>("SecurityGuardAlert"); // 0x84170268

static bool RegisteredGuardArea = tBehaviourFactorySingleton::Instance().RegisterNewClass<GuardArea>("GuardArea"); // 0x841702B8
static bool RegisteredChaseSkater = tBehaviourFactorySingleton::Instance().RegisterNewClass<ChaseSkater>("ChaseSkater"); // 0x84170308
static bool RegisteredReturnToGuardArea = tBehaviourFactorySingleton::Instance().RegisterNewClass<ReturnToGuardArea>("ReturnToGuardArea"); // 0x84170358
static bool RegisteredStartBeginChaseTimer = tBehaviourFactorySingleton::Instance().RegisterNewClass<StartBeginChaseTimer>("StartBeginChaseTimer"); // 0x841703A8
static bool RegisteredClearBeginChaseTimer = tBehaviourFactorySingleton::Instance().RegisterNewClass<ClearBeginChaseTimer>("ClearBeginChaseTimer"); // 0x841703F8
static bool RegisteredStartForceWarnTimer = tBehaviourFactorySingleton::Instance().RegisterNewClass<StartForceWarnTimer>("StartForceWarnTimer"); // 0x84170448
static bool RegisteredSetIsDangerous = tBehaviourFactorySingleton::Instance().RegisterNewClass<SetIsDangerous>("SetIsDangerous"); // 0x84170498
static bool RegisteredTauntUnreachableSkater = tBehaviourFactorySingleton::Instance().RegisterNewClass<TauntUnreachableSkater>("TauntUnreachableSkater"); // 0x841704E8
static bool RegisteredCatchSkater = tBehaviourFactorySingleton::Instance().RegisterNewClass<CatchSkater>("CatchSkater"); // 0x84170538

} // namespace Behaviours
} // namespace Sk8
