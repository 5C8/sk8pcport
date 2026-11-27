// (c) Electronic Arts. All Rights Reserved.
/// \file
/// State graph transition hooks of the living world vehicle AI (lane changes, impatience, pulling over and out,
/// parking, intersections, alarms), registered with the transition hook factory.

#include "livingworld/entity/vehicle/vehicle.h"
#include "livingworld/livingworldmanager.h"
#include "livingworld/rain/dynpassage.h"
#include "livingworld/rain/intersection.h"
#include "livingworld/rain/passage.h"
#include "livingworld/rain/road.h"
#include "livingworld/rain/superroad.h"
#include "livingworld/rainman.h"
#include "scaffold/util/singletonholder.h"
#include "sim/sim.h"
#include "state/statecontext.h"
#include "state/statefactory.h"
#include "state/statetransition.h"
#include "state/statetransitionhook.h"

namespace Sk8 {
namespace Behaviours {

// The members are defined in the classes (the linker map flags them inline). The context entity is taken to be a
// vehicle without a check. The hooks that change lanes look up the super road of the road the vehicle is on.

/// Hook "ToImpatience": the vehicle backs up from where it stands on its super road.
class ToImpatience : public StateGraph::TransitionHook
{
public:
    // 0x82B7B660
#line 27
    ToImpatience(StateGraph::Transition *parent, IAttributeMap &attr) : StateGraph::TransitionHook(parent, attr) {}

    // 0x82B7B6C0
#line 30
    virtual void OnTransition(StateGraph::Context &context) const
    {
        Vehicle *vehicle = static_cast<Vehicle *>(context.GetEntity());
        vehicle->SetBackupPos(vehicle->GetSuperRoadPos());
    }
};

/// Hook "ToChangingLane": sets up the lane change passage from the current lane to the lane the vehicle chose, ending
/// its length times the lane change distance factor plus its speed further along the super road, registers the
/// vehicle to the new lane and signals towards it.
class ToChangingLane : public StateGraph::TransitionHook
{
public:
    // 0x82B7B6F0
#line 58
    ToChangingLane(StateGraph::Transition *parent, IAttributeMap &attr) : StateGraph::TransitionHook(parent, attr) {}

    // 0x82BACB40
#line 61
    virtual void OnTransition(StateGraph::Context &context) const
    {
        Vehicle *vehicle = static_cast<Vehicle *>(context.GetEntity());
        LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();
        LivingWorld::RAIN::Road *road = rainMan.GetRoad(vehicle->GetCurrentRAINItemID());
        LivingWorld::RAIN::SuperRoad *superRoad = rainMan.GetSuperRoad(road->GetSuperRoadID());

        LivingWorld::RAIN::DynPassage &laneChangePassage = vehicle->GetLaneChangePassage();
        laneChangePassage.Init();
        laneChangePassage.SetParamStartPos(rw::math::vpu::VecFloat(vehicle->GetSuperRoadPos()));
        laneChangePassage.SetParamEndPos(vehicle->GetSuperRoadPos() + vehicle->GetLength() * vehicle->GetMinLaneChangeDistanceFactor()
                                         + vehicle->GetSpeed());
        laneChangePassage.SetOriginLane(vehicle->GetRoadLane());
        laneChangePassage.SetDestLane(vehicle->GetChangeToLane());
        vehicle->FillLaneChangePassageCurveParams(superRoad, laneChangePassage);

        vehicle->SetLaneChangePassagePos(0.0f);
        vehicle->SetBackupPos(-1.0f);
        superRoad->RegisterVehicleToLane(vehicle->GetID(), laneChangePassage.GetDestLane(), vehicle->GetSuperRoadPos(),
                                         vehicle->GetLengthSpan().GetFloat());

        // Lower lane numbers are to the left.
        bool toTheLeft = laneChangePassage.GetOriginLane() > laneChangePassage.GetDestLane();
        vehicle->SetLight(toTheLeft ? Vehicle::LIGHT_RIGHTSIGNAL : Vehicle::LIGHT_LEFTSIGNAL, false);
        vehicle->SetLight(toTheLeft ? Vehicle::LIGHT_LEFTSIGNAL : Vehicle::LIGHT_RIGHTSIGNAL, true);
    }
};

/// Hook "ToPullingOver": sets up the lane change passage from the current lane to the parking lane (the one past the
/// last lane), ending at the pull over position, registers the vehicle to it and signals right.
class ToPullingOver : public StateGraph::TransitionHook
{
public:
    // 0x82B7B758
#line 102
    ToPullingOver(StateGraph::Transition *parent, IAttributeMap &attr) : StateGraph::TransitionHook(parent, attr) {}

    // 0x82BACE10
#line 105
    virtual void OnTransition(StateGraph::Context &context) const
    {
        Vehicle *vehicle = static_cast<Vehicle *>(context.GetEntity());
        LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();
        LivingWorld::RAIN::Road *road = rainMan.GetRoad(vehicle->GetCurrentRAINItemID());
        LivingWorld::RAIN::SuperRoad *superRoad = rainMan.GetSuperRoad(road->GetSuperRoadID());

        LivingWorld::RAIN::DynPassage &laneChangePassage = vehicle->GetLaneChangePassage();
        laneChangePassage.Init();
        laneChangePassage.SetParamStartPos(rw::math::vpu::VecFloat(vehicle->GetSuperRoadPos()));
        laneChangePassage.SetParamEndPos(rw::math::vpu::VecFloat(vehicle->GetPullOverPos()));
        laneChangePassage.SetOriginLane(vehicle->GetRoadLane());
        laneChangePassage.SetDestLane(superRoad->GetNumLanes());
        vehicle->FillLaneChangePassageCurveParams(superRoad, laneChangePassage);

        vehicle->SetLaneChangePassagePos(0.0f);
        superRoad->RegisterVehicleToLane(vehicle->GetID(), laneChangePassage.GetDestLane(), vehicle->GetSuperRoadPos(),
                                         vehicle->GetLengthSpan().GetFloat());

        vehicle->SetLight(Vehicle::LIGHT_LEFTSIGNAL, false);
        vehicle->SetLight(Vehicle::LIGHT_RIGHTSIGNAL, true);
    }
};

/// Hook "ToStayingParked": the pulled over vehicle leaves the lane it came from for the parking lane, its lane change
/// passage is released and its parking timer starts.
class ToStayingParked : public StateGraph::TransitionHook
{
public:
    // 0x82B7B7C0
#line 144
    ToStayingParked(StateGraph::Transition *parent, IAttributeMap &attr) : StateGraph::TransitionHook(parent, attr) {}

    // 0x82BACFC8
#line 147
    virtual void OnTransition(StateGraph::Context &context) const
    {
        Vehicle *vehicle = static_cast<Vehicle *>(context.GetEntity());
        LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();
        LivingWorld::RAIN::Road *road = rainMan.GetRoad(vehicle->GetCurrentRAINItemID());
        LivingWorld::RAIN::SuperRoad *superRoad = rainMan.GetSuperRoad(road->GetSuperRoadID());

        LivingWorld::RAIN::DynPassage &laneChangePassage = vehicle->GetLaneChangePassage();
        superRoad->UnregisterVehicleFromLane(vehicle->GetID(), laneChangePassage.GetOriginLane(), vehicle->GetLengthSpan().GetFloat());
        vehicle->SetRoadLane(laneChangePassage.GetDestLane());
        laneChangePassage.Deinit();

        vehicle->SetLaneChangePassagePos(-1.0f);
        vehicle->SetIntersectionPassageIndex(-1);
        vehicle->SetPullOverPos(-1.0f);
        vehicle->SetLightsStatus(Vehicle::LIGHT_NONE);
        vehicle->SetParkingTimer(0.0f);
    }
};

/// Hook "ToPullingOut": sets up the lane change passage from the parking lane to the lane next to it, ending the
/// minimum parking distance further along the super road, moves the vehicle from the parking lane to that lane and
/// signals left.
class ToPullingOut : public StateGraph::TransitionHook
{
public:
    // 0x82B7B828
#line 184
    ToPullingOut(StateGraph::Transition *parent, IAttributeMap &attr) : StateGraph::TransitionHook(parent, attr) {}

    // 0x82BAD120
#line 187
    virtual void OnTransition(StateGraph::Context &context) const
    {
        Vehicle *vehicle = static_cast<Vehicle *>(context.GetEntity());
        LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();
        LivingWorld::RAIN::Road *road = rainMan.GetRoad(vehicle->GetCurrentRAINItemID());
        LivingWorld::RAIN::SuperRoad *superRoad = rainMan.GetSuperRoad(road->GetSuperRoadID());

        LivingWorld::RAIN::DynPassage &laneChangePassage = vehicle->GetLaneChangePassage();
        laneChangePassage.Init();
        laneChangePassage.SetParamStartPos(rw::math::vpu::VecFloat(vehicle->GetSuperRoadPos()));
        laneChangePassage.SetParamEndPos(rw::math::vpu::VecFloat(vehicle->GetSuperRoadPos() + vehicle->GetMinDistanceToParkingPos()));
        laneChangePassage.SetOriginLane(vehicle->GetRoadLane());
        laneChangePassage.SetDestLane(vehicle->GetRoadLane() - 1);
        vehicle->FillLaneChangePassageCurveParams(superRoad, laneChangePassage);

        vehicle->SetLaneChangePassagePos(0.0f);
        superRoad->UnregisterVehicleFromParkingLane(vehicle->GetID());
        vehicle->SetRegisteredInParkingLane(false);
        superRoad->RegisterVehicleToLane(vehicle->GetID(), laneChangePassage.GetDestLane(), vehicle->GetSuperRoadPos(),
                                         vehicle->GetLengthSpan().GetFloat());

        vehicle->SetLight(Vehicle::LIGHT_RIGHTSIGNAL, false);
        vehicle->SetLight(Vehicle::LIGHT_LEFTSIGNAL, true);
    }
};

/// Hook "ToPassingIntersection": the vehicle leaves its super road.
class ToPassingIntersection : public StateGraph::TransitionHook
{
public:
    // 0x82B7B890
#line 230
    ToPassingIntersection(StateGraph::Transition *parent, IAttributeMap &attr) : StateGraph::TransitionHook(parent, attr) {}

    // 0x82B7B8E0
#line 233
    virtual void OnTransition(StateGraph::Context &context) const
    {
        Vehicle *vehicle = static_cast<Vehicle *>(context.GetEntity());
        vehicle->SetRoadHorizontalPos(-1.0f);
        vehicle->SetSuperRoadID(0);
    }
};

/// Hook "FromChangingLaneToFollowingLane": the lane change is over: the vehicle leaves the lane it came from, follows
/// the new one, releases its lane change passage, starts a new action decision and stops signalling.
class FromChangingLaneToFollowingLane : public StateGraph::TransitionHook
{
public:
    // 0x82B7B920
#line 249
    FromChangingLaneToFollowingLane(StateGraph::Transition *parent, IAttributeMap &attr) : StateGraph::TransitionHook(parent, attr) {}

    // 0x82BAD300
#line 252
    virtual void OnTransition(StateGraph::Context &context) const
    {
        Vehicle *vehicle = static_cast<Vehicle *>(context.GetEntity());
        LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();
        LivingWorld::RAIN::Road *road = rainMan.GetRoad(vehicle->GetCurrentRAINItemID());
        LivingWorld::RAIN::SuperRoad *superRoad = rainMan.GetSuperRoad(road->GetSuperRoadID());

        LivingWorld::RAIN::DynPassage &laneChangePassage = vehicle->GetLaneChangePassage();
        superRoad->UnregisterVehicleFromLane(vehicle->GetID(), laneChangePassage.GetOriginLane(), vehicle->GetLengthSpan().GetFloat());
        vehicle->SetRoadLane(laneChangePassage.GetDestLane());
        laneChangePassage.Deinit();

        vehicle->SetLaneChangePassagePos(-1.0f);
        vehicle->SetPullOverPos(-1.0f);
        vehicle->SetNewActionDecision(Vehicle::ACTION_NONE);
        vehicle->SetIntersectionPassageIndex(-1);
        vehicle->SetActionDecisionMileage(0.0f);

        vehicle->SetLight(Vehicle::LIGHT_LEFTSIGNAL, false);
        vehicle->SetLight(Vehicle::LIGHT_RIGHTSIGNAL, false);
    }
};

/// Hook "FromPassingIntersectionToFollowingLane": the vehicle enters the super road of its new road, centred on its
/// lane, starts new behaviours and a new action decision and stops signalling.
class FromPassingIntersectionToFollowingLane : public StateGraph::TransitionHook
{
public:
    // 0x82B7B988
#line 291
    FromPassingIntersectionToFollowingLane(StateGraph::Transition *parent, IAttributeMap &attr) : StateGraph::TransitionHook(parent, attr) {}

    // 0x82BAD480
#line 294
    virtual void OnTransition(StateGraph::Context &context) const
    {
        Vehicle *vehicle = static_cast<Vehicle *>(context.GetEntity());
        LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();
        LivingWorld::RAIN::Road *road = rainMan.GetRoad(vehicle->GetCurrentRAINItemID());
        LivingWorld::RAIN::SuperRoad *superRoad = rainMan.GetSuperRoad(road->GetSuperRoadID());

        vehicle->SetSuperRoadID(road->GetSuperRoadID());
        vehicle->SetPullOverPos(-1.0f);
        vehicle->SetActionDecisionMileage(0.0f);
        vehicle->SetForceNewBehaviours(true);
        vehicle->SetNewActionDecision(Vehicle::ACTION_NONE);
        // The middle of the lane, as a fraction of the road's width.
        vehicle->SetRoadHorizontalPos((vehicle->GetRoadLane() * 2.0f + 1.0f) / (superRoad->GetNumLanes() * 2.0f));

        vehicle->SetLight(Vehicle::LIGHT_LEFTSIGNAL, false);
        vehicle->SetLight(Vehicle::LIGHT_RIGHTSIGNAL, false);
    }
};

/// Hook "StopAlarming": the vehicle's alarm goes off.
class StopAlarming : public StateGraph::TransitionHook
{
public:
    // 0x82B7B9F0
#line 327
    StopAlarming(StateGraph::Transition *parent, IAttributeMap &attr) : StateGraph::TransitionHook(parent, attr) {}

    // 0x82B7BA40
#line 330
    virtual void OnTransition(StateGraph::Context &context) const
    {
        static_cast<Vehicle *>(context.GetEntity())->SetAlarming(false);
    }
};

/// Most vehicles a passage of an intersection holds.
enum { kMaxVehiclesPerPassage = 16 };

/// Hook "RegisterToIntersection": adds the vehicle to the vehicle list of its passage through the intersection at
/// the end of its super road; a vehicle that will run the red light and meets one breaks the rules.
class RegisterToIntersection : public StateGraph::TransitionHook
{
public:
    // 0x82B7BA70
#line 346
    RegisterToIntersection(StateGraph::Transition *parent, IAttributeMap &attr) : StateGraph::TransitionHook(parent, attr) {}

    // 0x82BD8388
#line 349
    virtual void OnTransition(StateGraph::Context &context) const
    {
        Vehicle *vehicle = static_cast<Vehicle *>(context.GetEntity());
        LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();
        LivingWorld::RAIN::Road *road = rainMan.GetRoad(vehicle->GetCurrentRAINItemID());
        LivingWorld::RAIN::SuperRoad *superRoad = rainMan.GetSuperRoad(road->GetSuperRoadID());
        LivingWorld::RAIN::Intersection *intersection = rainMan.GetIntersection(superRoad->GetDestinationIntersectionID());

        if (intersection != NULL && vehicle->GetIntersectionPassageIndex() >= 0)
        {
            LivingWorld::RAIN::Passage &passage = intersection->GetPassage(vehicle->GetIntersectionPassageIndex());
            vehicle->SetIntersectionID(superRoad->GetDestinationIntersectionID());
            vehicle->SetRegisteredInIntersection(true);

#line 366
            XCORE_ASSERT_MSG(passage.GetVehicleList().size() < kMaxVehiclesPerPassage, "Vehicle: %d cannot be registered to Intersection: %I64x Passage: %d because of kMaxVehiclesPerPassage\n", static_cast<unsigned int>(vehicle->GetID()), intersection->GetID(), vehicle->GetIntersectionPassageIndex());
            passage.GetVehicleList().push_front(vehicle->GetID());

#line 371
            XCORE_PRINT("Traffic", "Vehicle: %d is registered to Intersection: %I64x Passage: %d\n", static_cast<unsigned int>(vehicle->GetID()), intersection->GetID(), vehicle->GetIntersectionPassageIndex());

            if (vehicle->WillRunRedLight()
                && intersection->PassageApproved(vehicle->GetID(), &passage, NULL, true) == LivingWorld::RAIN::Intersection::PASSAGE_LIGHTSTATE)
            {
                vehicle->SetBreakingRules(true);
            }
        }
    }
};

/// Hook "UnregisterFromIntersection": takes a vehicle off the vehicle list of its passage through the intersection at
/// the start of its super road, and clears the vehicle's intersection.
class UnregisterFromIntersection : public StateGraph::TransitionHook
{
public:
    // 0x82B7BAE8
#line 392
    UnregisterFromIntersection(StateGraph::Transition *parent, IAttributeMap &attr) : StateGraph::TransitionHook(parent, attr) {}

    // 0x82BBC5A0
#line 395
    virtual void OnTransition(StateGraph::Context &context) const
    {
        Vehicle *vehicle = static_cast<Vehicle *>(context.GetEntity());
        LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();
        LivingWorld::RAIN::Road *road = rainMan.GetRoad(vehicle->GetCurrentRAINItemID());
        LivingWorld::RAIN::SuperRoad *superRoad = rainMan.GetSuperRoad(road->GetSuperRoadID());
        LivingWorld::RAIN::Intersection *intersection = rainMan.GetIntersection(superRoad->GetOriginIntersectionID());

        if (intersection != NULL && vehicle->GetIntersectionPassageIndex() >= 0)
        {
            LivingWorld::RAIN::Passage &passage = intersection->GetPassage(vehicle->GetIntersectionPassageIndex());
            // Registration pushes vehicles at the front, so the oldest one (taken to be this vehicle) is at the back.
            passage.GetVehicleList().pop_back();

#line 412
            XCORE_PRINT("Traffic", "Vehicle: %d is unregistered from Intersection: %I64x Passage: %d\n", static_cast<unsigned int>(vehicle->GetID()), intersection->GetID(), vehicle->GetIntersectionPassageIndex());
        }

        vehicle->SetIntersectionID(0);
        vehicle->SetIntersectionPassageIndex(-1);
        vehicle->SetRegisteredInIntersection(false);
        vehicle->SetBreakingRules(false);
    }
};

/// The transition hook factory the hooks register with.
typedef StateGraph::Factory<StateGraph::TransitionHook, StateGraph::Transition> tTransitionHookFactory;
typedef SingletonHolder<tTransitionHookFactory, DynamicMemorySingletonTypeTraits<tTransitionHookFactory> > tTransitionHookFactorySingleton;

// 0x84171378
#line 427
static bool RegisteredToImpatience = tTransitionHookFactorySingleton::Instance().RegisterNewClass<ToImpatience>("ToImpatience");
static bool RegisteredToChangingLane = tTransitionHookFactorySingleton::Instance().RegisterNewClass<ToChangingLane>("ToChangingLane"); // 0x841713C8
static bool RegisteredToPullingOver = tTransitionHookFactorySingleton::Instance().RegisterNewClass<ToPullingOver>("ToPullingOver"); // 0x84171418
static bool RegisteredToStayingParked = tTransitionHookFactorySingleton::Instance().RegisterNewClass<ToStayingParked>("ToStayingParked"); // 0x84171468
static bool RegisteredToPullingOut = tTransitionHookFactorySingleton::Instance().RegisterNewClass<ToPullingOut>("ToPullingOut"); // 0x841714B8
static bool RegisteredToPassingIntersection = tTransitionHookFactorySingleton::Instance().RegisterNewClass<ToPassingIntersection>("ToPassingIntersection"); // 0x84171508

static bool RegisteredFromChangingLaneToFollowingLane = tTransitionHookFactorySingleton::Instance().RegisterNewClass<FromChangingLaneToFollowingLane>("FromChangingLaneToFollowingLane"); // 0x84171558
static bool RegisteredFromPassingIntersectionToFollowingLane = tTransitionHookFactorySingleton::Instance().RegisterNewClass<FromPassingIntersectionToFollowingLane>("FromPassingIntersectionToFollowingLane"); // 0x841715A8

static bool RegisteredRegisterToIntersection = tTransitionHookFactorySingleton::Instance().RegisterNewClass<RegisterToIntersection>("RegisterToIntersection"); // 0x841715F8
static bool RegisteredUnregisterFromIntersection = tTransitionHookFactorySingleton::Instance().RegisterNewClass<UnregisterFromIntersection>("UnregisterFromIntersection"); // 0x84171648

static bool RegisteredStopAlarming = tTransitionHookFactorySingleton::Instance().RegisterNewClass<StopAlarming>("StopAlarming"); // 0x84171698

} // namespace Behaviours
} // namespace Sk8
