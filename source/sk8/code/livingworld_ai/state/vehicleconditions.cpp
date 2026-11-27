// (c) Electronic Arts. All Rights Reserved.
/// \file
/// State graph conditions on a living world vehicle's driving (intersections, impatience, lane changes, parking,
/// alarms), registered with the condition factory.
#include "livingworld/entity/vehicle/vehicle.h"
#include "livingworld/livingworldmanager.h"
#include "livingworld/rain/dyncurve.h"
#include "livingworld/rain/dynpassage.h"
#include "livingworld/rain/road.h"
#include "livingworld/rain/superroad.h"
#include "livingworld/rainman.h"
#include "scaffold/util/singletonholder.h"
#include "sim/sim.h"
#include "state/statecontext.h"
#include "state/stateexpressionoperator.h"
#include "state/statefactory.h"

namespace Sk8 {
namespace Conditions {

// The members are defined in the classes (the linker map flags them inline). The context entity is taken to be a
// vehicle without a check. The RAIN conditions look up the super road of the road the vehicle is on.

/// Condition "IsRequiredToPassIntersection": the vehicle is in an intersection.
class IsRequiredToPassIntersection : public StateGraph::Condition
{
public:
    // 0x82B7AFF8
#line 28
    IsRequiredToPassIntersection(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82B7B048
#line 31
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Vehicle *vehicle = static_cast<const Vehicle *>(context.GetEntity());
        return vehicle->GetCurrentRAINItemType() == pegasus::RIT_INTERSECTION;
    }
};

/// Condition "IsRequiredToBeImpatient": the vehicle decided to be impatient, has (nearly) stopped past its own
/// length into the road and has room on the super road ahead.
class IsRequiredToBeImpatient : public StateGraph::Condition
{
public:
    // 0x82B7B070
#line 49
    IsRequiredToBeImpatient(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BABEF0
#line 52
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Vehicle *vehicle = static_cast<const Vehicle *>(context.GetEntity());
        LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();
        LivingWorld::RAIN::Road *road = rainMan.GetRoad(vehicle->GetCurrentRAINItemID());
        LivingWorld::RAIN::SuperRoad *superRoad = rainMan.GetSuperRoad(road->GetSuperRoadID());

        return vehicle->GetNewActionDecision() == Vehicle::ACTION_IMPATIENCE
            && vehicle->GetSpeed() <= 0.1f
            && vehicle->GetSuperRoadPos() > vehicle->GetLength()
            && vehicle->GetSuperRoadPos() + vehicle->GetLength() * vehicle->GetMinLaneChangeDistanceFactor() + vehicle->GetSpeed()
                   < superRoad->GetLength() - vehicle->GetLength();
    }
};

/// Condition "IsRequiredToChangeLane": the vehicle decided to change lane, is fast enough and has room for the
/// lane change distance (its length times its speed plus the minimum lane change distance), behind and ahead on
/// the super road, and the target lane has room for it.
class IsRequiredToChangeLane : public StateGraph::Condition
{
public:
    // 0x82B7B0D8
#line 76
    IsRequiredToChangeLane(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BAC1D8
#line 79
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Vehicle *vehicle = static_cast<const Vehicle *>(context.GetEntity());
        LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();
        LivingWorld::RAIN::Road *road = rainMan.GetRoad(vehicle->GetCurrentRAINItemID());
        LivingWorld::RAIN::SuperRoad *superRoad = rainMan.GetSuperRoad(road->GetSuperRoadID());

        const float laneChangeDistance = vehicle->GetLength() * vehicle->GetSpeed() + vehicle->GetMinLaneChangeDistanceFactor();
        const float laneChangeEndPos = vehicle->GetSuperRoadPos() + laneChangeDistance;
        const float halfLaneChangeDistance = laneChangeDistance * 0.5f;

        return vehicle->GetNewActionDecision() == Vehicle::ACTION_CHANGELANE
            && vehicle->GetSpeed() > halfLaneChangeDistance
            && vehicle->GetFrontVehicleDistance() > halfLaneChangeDistance
            && vehicle->GetSuperRoadPos() > vehicle->GetLength()
            && superRoad->GetLength() - vehicle->GetLength() > laneChangeEndPos
            && superRoad->IsGoodToPutVehicleOnPos(vehicle->GetSuperRoadPos(), vehicle->GetChangeToLane(), vehicle->GetLength(), vehicle->GetSpeed(), true)
            && superRoad->FindRoadFromDistance(laneChangeEndPos) != NULL;
    }
};

/// Condition "IsRequiredToPullOver": the vehicle decided to park, its pull over position is ahead within the
/// minimum distance to the parking position, it is nearly stopped and the position is on the super road.
class IsRequiredToPullOver : public StateGraph::Condition
{
public:
    // 0x82B7B140
#line 111
    IsRequiredToPullOver(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BAC558
#line 114
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Vehicle *vehicle = static_cast<const Vehicle *>(context.GetEntity());
        LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();
        LivingWorld::RAIN::Road *road = rainMan.GetRoad(vehicle->GetCurrentRAINItemID());
        LivingWorld::RAIN::SuperRoad *superRoad = rainMan.GetSuperRoad(road->GetSuperRoadID());

        return vehicle->GetNewActionDecision() == Vehicle::ACTION_PARK
            && vehicle->GetPullOverPos() >= 0.0f
            && vehicle->GetPullOverPos() > vehicle->GetSuperRoadPos()
            && vehicle->GetPullOverPos() - vehicle->GetSuperRoadPos() <= vehicle->GetMinDistanceToParkingPos()
            && vehicle->GetSpeed() < 1.0f
            && superRoad->FindRoadFromDistance(vehicle->GetPullOverPos()) != NULL;
    }
};

/// Condition "IsRequiredToPullOut": the parked vehicle is not alarming, its parking time is out and the road ahead
/// of the parking position is on the super road.
class IsRequiredToPullOut : public StateGraph::Condition
{
public:
    // 0x82B7B198
#line 140
    IsRequiredToPullOut(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BAC6B8
#line 143
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Vehicle *vehicle = static_cast<const Vehicle *>(context.GetEntity());
        LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();
        LivingWorld::RAIN::Road *road = rainMan.GetRoad(vehicle->GetCurrentRAINItemID());
        LivingWorld::RAIN::SuperRoad *superRoad = rainMan.GetSuperRoad(road->GetSuperRoadID());

        return !vehicle->GetAlarming()
            && vehicle->GetParkingTimer() > vehicle->GetDriverAttribs().ParkingTimeout()
            && superRoad->FindRoadFromDistance(vehicle->GetSuperRoadPos() + vehicle->GetMinDistanceToParkingPos()) != NULL;
    }
};

/// Condition "IsRequiredToStopAlarming": the vehicle's alarm has run longer than its alarm timeout.
class IsRequiredToStopAlarming : public StateGraph::Condition
{
public:
    // 0x82B7B1F0
#line 168
    IsRequiredToStopAlarming(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82B7B2A0
#line 171
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Vehicle *vehicle = static_cast<const Vehicle *>(context.GetEntity());
        return vehicle->GetAlarmTimer() > vehicle->GetCharacteristicAttribs().AlarmTimeout();
    }
};

/// Condition "IsImpatienceComplete": the vehicle has backed up to its backup position.
class IsImpatienceComplete : public StateGraph::Condition
{
public:
    // 0x82B7B340
#line 186
    IsImpatienceComplete(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82B7B390
#line 189
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Vehicle *vehicle = static_cast<const Vehicle *>(context.GetEntity());
        return vehicle->GetSuperRoadPos() <= vehicle->GetBackupPos();
    }
};

/// Condition "IsLaneChangePassageComplete": the vehicle has reached the end of its lane change passage.
class IsLaneChangePassageComplete : public StateGraph::Condition
{
public:
    // 0x82B7B3C8
#line 203
    IsLaneChangePassageComplete(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82B7B438
#line 206
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Vehicle *vehicle = static_cast<const Vehicle *>(context.GetEntity());
        return vehicle->GetLaneChangePassagePos() >= vehicle->GetLaneChangePassage().GetCurve().GetLength();
    }
};

/// Condition "IsIntersectionPassageComplete": the vehicle is on a road again (it has left the intersection).
class IsIntersectionPassageComplete : public StateGraph::Condition
{
public:
    // 0x82B7B498
#line 220
    IsIntersectionPassageComplete(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82B7B4E8
#line 223
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Vehicle *vehicle = static_cast<const Vehicle *>(context.GetEntity());
        return vehicle->GetCurrentRAINItemType() == pegasus::RIT_ROAD;
    }
};

/// Condition "IsRequiredToRegisterToIntersection": the vehicle is the last one in its lane, not registered with
/// the intersection yet, and its front (half its length and its speed ahead) is within the minimum distance of the
/// intersection at the end of the super road.
class IsRequiredToRegisterToIntersection : public StateGraph::Condition
{
public:
    // 0x82B7B510
#line 242
    IsRequiredToRegisterToIntersection(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BAC7D0
#line 245
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();
        const Vehicle *vehicle = static_cast<const Vehicle *>(context.GetEntity());
        LivingWorld::RAIN::Road *road = rainMan.GetRoad(vehicle->GetCurrentRAINItemID());
        LivingWorld::RAIN::SuperRoad *superRoad = rainMan.GetSuperRoad(road->GetSuperRoadID());

        bool result = false;
        if (!vehicle->GetRegisteredInIntersection() && superRoad->GetLastVehicleInLane(vehicle->GetRoadLane()) == vehicle->GetID())
        {
            result = vehicle->GetSuperRoadPos() + vehicle->GetLength() * 0.5f + vehicle->GetSpeed()
                >= superRoad->GetLength() - vehicle->GetMinDistanceToIntersections();
        }

        return result;
    }
};

/// Condition "IsRequiredToUnregisterFromIntersection": the vehicle registered with the intersection its super road
/// starts at and has driven the minimum distance away from it (still on the super road).
class IsRequiredToUnregisterFromIntersection : public StateGraph::Condition
{
public:
    // 0x82B7B568
#line 275
    IsRequiredToUnregisterFromIntersection(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

    // 0x82BACA18
#line 278
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Vehicle *vehicle = static_cast<const Vehicle *>(context.GetEntity());
        LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();
        LivingWorld::RAIN::Road *road = rainMan.GetRoad(vehicle->GetCurrentRAINItemID());
        LivingWorld::RAIN::SuperRoad *superRoad = rainMan.GetSuperRoad(road->GetSuperRoadID());

        bool result = false;
        if (vehicle->GetRegisteredInIntersection() && vehicle->GetIntersectionID() == superRoad->GetOriginIntersectionID())
        {
            result = vehicle->GetSuperRoadPos() >= vehicle->GetMinDistanceToIntersections()
                && vehicle->GetMinDistanceToIntersections() + vehicle->GetSuperRoadPos() < superRoad->GetLength();
        }

        return result;
    }
};

/// The condition factory the conditions register with.
typedef StateGraph::Factory<StateGraph::Condition, StateGraph::ExpressionOperator> tConditionFactory;
typedef SingletonHolder<tConditionFactory, DynamicMemorySingletonTypeTraits<tConditionFactory> > tConditionFactorySingleton;

// 0x84171008
#line 304
static bool RegisteredIsRequiredToPassIntersection = tConditionFactorySingleton::Instance().RegisterNewClass<IsRequiredToPassIntersection>("IsRequiredToPassIntersection");
static bool RegisteredIsRequiredToBeImpatient = tConditionFactorySingleton::Instance().RegisterNewClass<IsRequiredToBeImpatient>("IsRequiredToBeImpatient"); // 0x84171058
static bool RegisteredIsRequiredToChangeLane = tConditionFactorySingleton::Instance().RegisterNewClass<IsRequiredToChangeLane>("IsRequiredToChangeLane"); // 0x841710A8
static bool RegisteredIsRequiredToPullOver = tConditionFactorySingleton::Instance().RegisterNewClass<IsRequiredToPullOver>("IsRequiredToPullOver"); // 0x841710F8
static bool RegisteredIsRequiredToPullOut = tConditionFactorySingleton::Instance().RegisterNewClass<IsRequiredToPullOut>("IsRequiredToPullOut"); // 0x84171148

static bool RegisteredIsImpatienceComplete = tConditionFactorySingleton::Instance().RegisterNewClass<IsImpatienceComplete>("IsImpatienceComplete"); // 0x84171198
static bool RegisteredIsLaneChangePassageComplete = tConditionFactorySingleton::Instance().RegisterNewClass<IsLaneChangePassageComplete>("IsLaneChangePassageComplete"); // 0x841711E8
static bool RegisteredIsIntersectionPassageComplete = tConditionFactorySingleton::Instance().RegisterNewClass<IsIntersectionPassageComplete>("IsIntersectionPassageComplete"); // 0x84171238

static bool RegisteredIsRequiredToRegisterToIntersection = tConditionFactorySingleton::Instance().RegisterNewClass<IsRequiredToRegisterToIntersection>("IsRequiredToRegisterToIntersection"); // 0x84171288
static bool RegisteredIsRequiredToUnregisterFromIntersection = tConditionFactorySingleton::Instance().RegisterNewClass<IsRequiredToUnregisterFromIntersection>("IsRequiredToUnregisterFromIntersection"); // 0x841712D8

static bool RegisteredIsRequiredToStopAlarming = tConditionFactorySingleton::Instance().RegisterNewClass<IsRequiredToStopAlarming>("IsRequiredToStopAlarming"); // 0x84171328

} // namespace Conditions
} // namespace Sk8
