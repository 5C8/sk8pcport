// (c) Electronic Arts. All Rights Reserved.
/// \file
/// State graph behaviours of the living world vehicle AI (following a lane, changing lane, impatience, pulling over,
/// staying parked, pulling out, passing an intersection), registered with the behaviour factory.

#include "livingworld/entity/vehicle/vehicle.h"
#include "livingworld/livingworldmanager.h"
#include "livingworld/rain/dyncurve.h"
#include "livingworld/rain/dynpassage.h"
#include "livingworld/rain/intersection.h"
#include "livingworld/rain/passage.h"
#include "livingworld/rain/pin.h"
#include "livingworld/rain/road.h"
#include "livingworld/rain/superroad.h"
#include "livingworld/rainman.h"
#include "scaffold/util/singletonholder.h"
#include "sim/sim.h"
#include "state/statebehaviour.h"
#include "state/statecontext.h"
#include "state/statefactory.h"
#include "state/statehierarchicalcontroller.h"
#include "state/StateState.h"

#include <float.h>

namespace Sk8 {
namespace Behaviours {

// 0x84170D78
#line 23
static cVarBoolRef kCheckVehiclesInParkingLaneBeforePullingOver("AI_Traffic", "kCheckVehiclesInParkingLaneBeforePullingOver", "Check Vehicles in the Parking Lane Before Pulling Over", false, NULL);

// The members are defined in the classes (the linker map flags them inline). The context entity is taken to be a
// vehicle without a check. Each Update collects the nearest place to stop at (destDistance) and the distance to keep
// from it (minDistance) from what lies ahead, then lets the vehicle accelerate or brake towards it.

/// Behaviour "ContinueFollowingLane": the vehicle follows its lane. It picks its passage through the intersection at
/// the end of its super road (the one towards the least dense lane when it avoids pile ups, else a random one), then
/// stops for the intersection when its passage is not approved, for the vehicles in the intersection coming from its
/// passage's lane, for its pull over position and for the vehicle in front; it signals its turn when close to the
/// intersection.
class ContinueFollowingLane : public StateGraph::Behaviour
{
public:
    // 0x82B7AC18
#line 30
    ContinueFollowingLane(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82BA93F8
#line 33
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B7AC98
#line 38
    virtual void Begin(StateGraph::Context &context) const
    {
    }

    // 0x82BA9408
#line 42
    virtual void Update(StateGraph::Context &context) const
    {
        Vehicle *vehicle = static_cast<Vehicle *>(context.GetEntity());
        LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();
        LivingWorld::RAIN::Road *road = rainMan.GetRoad(vehicle->GetCurrentRAINItemID());
        LivingWorld::RAIN::SuperRoad *superRoad = rainMan.GetSuperRoad(road->GetSuperRoadID());

        rw::math::vpu::VecFloat destDistance(FLT_MAX);
        const float dT = context.GetController()->GetDeltaTime();
        rw::math::vpu::VecFloat minDistance(FLT_MAX);

        // Choose the passage through the next intersection.
        if (vehicle->GetIntersectionPassageIndex() < 0 && vehicle->GetIntersectionID() != superRoad->GetOriginIntersectionID())
        {
            int passageIndex = -1;
            LivingWorld::RAIN::Intersection *intersection = rainMan.GetIntersection(superRoad->GetDestinationIntersectionID());
            if (intersection != NULL)
            {
                if (vehicle->WillAvoidPileup())
                {
                    rw::math::vpu::VecFloat lowestDensity(FLT_MAX);
                    const unsigned int numPassages =
                        intersection->GetIncomingPin(superRoad->GetDestinationPinIndex()).GetNumLanePassages(vehicle->GetRoadLane());
                    for (unsigned int i = 0; i < numPassages; ++i)
                    {
                        const int candidateIndex =
                            intersection->GetIncomingPin(superRoad->GetDestinationPinIndex()).GetLanePassage(vehicle->GetRoadLane(), i);
                        LivingWorld::RAIN::Passage &candidate = intersection->GetPassage(candidateIndex);
                        LivingWorld::RAIN::Pin &destPin = intersection->GetOutgoingPin(candidate.GetDestPinIndex());
                        LivingWorld::RAIN::Road *destRoad = rainMan.GetRoad(destPin.GetItemID());
                        if (destRoad != NULL)
                        {
                            LivingWorld::RAIN::SuperRoad *destSuperRoad = rainMan.GetSuperRoad(destRoad->GetSuperRoadID());
                            rw::math::vpu::VecFloat density(destSuperRoad->GetLaneDensity(candidate.GetDestLane()));
                            if (density < lowestDensity)
                            {
                                lowestDensity = density;
                                passageIndex = candidateIndex;
                            }
                        }
                    }
                }
                else
                {
                    const unsigned int numPassages =
                        intersection->GetIncomingPin(superRoad->GetDestinationPinIndex()).GetNumLanePassages(vehicle->GetRoadLane());
                    if (numPassages != 0)
                    {
                        int rand = static_cast<int>(LivingWorld::Manager::LWRand() * 100.0f);
                        passageIndex = intersection->GetIncomingPin(superRoad->GetDestinationPinIndex())
                                           .GetLanePassage(vehicle->GetRoadLane(), rand % numPassages);
                    }
                }
            }

            vehicle->SetIntersectionPassageIndex(passageIndex);
        }

        vehicle->SetFrontVehicleDistance(FLT_MAX);
        vehicle->SetStoppingReason(Vehicle::STOPREASON_NONE);
        vehicle->SetTravelIntent(true);

        if (vehicle->GetIntersectionPassageIndex() >= 0 && vehicle->GetIntersectionID() != superRoad->GetOriginIntersectionID())
        {
            // From the vehicle's front to the end of the super road.
            rw::math::vpu::VecFloat intersectionDistance = superRoad->GetLength() - vehicle->GetSuperRoadPos() - vehicle->GetLength() * 0.5f;
            LivingWorld::RAIN::Intersection *intersection = rainMan.GetIntersection(superRoad->GetDestinationIntersectionID());
            if (intersection != NULL)
            {
                LivingWorld::RAIN::Passage &passage = intersection->GetPassage(vehicle->GetIntersectionPassageIndex());

                // Stop for the intersection when the passage is not approved.
                if (intersectionDistance <= vehicle->GetMinDistanceToIntersections() + vehicle->GetSpeed())
                {
                    LivingWorld::RAIN::Intersection::PassageState passageState = LivingWorld::RAIN::Intersection::PASSAGESTATE_EMPTY;
                    LivingWorld::RAIN::Intersection::PassageApproval approval =
                        intersection->PassageApproved(vehicle->GetID(), &passage, &passageState, !vehicle->WillRunRedLight());
                    if (approval != LivingWorld::RAIN::Intersection::PASSAGE_APPROVED)
                    {
                        vehicle->SetTravelIntent(vehicle->GetTravelIntent() && intersectionDistance > vehicle->GetMinDistanceToIntersections());
                        if (destDistance > intersectionDistance)
                        {
                            destDistance = intersectionDistance;
                            minDistance = vehicle->GetMinDistanceToIntersections();
                            vehicle->SetStoppingReason(Vehicle::STOPREASON_INTERSECTION);
                            if (approval == LivingWorld::RAIN::Intersection::PASSAGE_OCCUPIED
                                && passageState == LivingWorld::RAIN::Intersection::PASSAGESTATE_OCCUPIED_RULEBROKEN)
                            {
                                vehicle->SetStoppingReason(Vehicle::STOPREASON_RULEBREAKINGVEHICLE);
                            }
                        }
                    }
                }

                // The vehicles in the intersection that came from this vehicle's lane are in front of it.
                rw::math::vpu::VecFloat intersectionFrontVehicleDist(FLT_MAX);
                LivingWorld::RAIN::Pin &originPin = intersection->GetIncomingPin(passage.GetOriginPinIndex());
                for (unsigned int i = 0; i < originPin.GetNumLanePassages(passage.GetOriginLane()); ++i)
                {
                    eastl::fixed_list<unsigned int, 16, false, eastl::allocator> &vehicleList =
                        intersection->GetPassage(originPin.GetLanePassage(passage.GetOriginLane(), i)).GetVehicleList();
                    for (eastl::fixed_list<unsigned int, 16, false, eastl::allocator>::iterator it = vehicleList.begin(); it != vehicleList.end(); ++it)
                    {
                        if (*it == vehicle->GetID())
                            continue;

                        Vehicle *intersectionFrontVehicle = rainMan.GetVehicle(*it);
#line 172
                        XCORE_ASSERT(intersectionFrontVehicle != 0);
                        if (intersectionFrontVehicle != NULL && intersectionFrontVehicle->GetCurrentRAINItemType() == pegasus::RIT_INTERSECTION)
                        {
                            intersectionFrontVehicleDist = superRoad->GetLength() + intersectionFrontVehicle->GetCurrentRAINItemPos() - vehicle->GetSuperRoadPos()
                                - (intersectionFrontVehicle->GetLength() + vehicle->GetLength()) * 0.5f;
                            vehicle->UpdateFrontVehicleParams(intersectionFrontVehicleDist.GetFloat(), vehicle->GetMinDistanceToFrontVehicles(),
                                                              intersectionFrontVehicle->GetStoppingReason(), destDistance, minDistance, dT);
                        }
                    }
                }

                // Signal a turn: the destination pin is the next one around the intersection, one way or the other.
                if (intersectionDistance <= vehicle->GetMinDistanceToIntersections() * 10.0f + vehicle->GetSpeed())
                {
                    if (passage.GetDestPinIndex() == (passage.GetOriginPinIndex() + 1) % 4)
                        vehicle->SetLight(Vehicle::LIGHT_LEFTSIGNAL, true);
                    else if (passage.GetDestPinIndex() == (passage.GetOriginPinIndex() - 1) % 4)
                        vehicle->SetLight(Vehicle::LIGHT_RIGHTSIGNAL, true);
                }
            }
        }

        // Stop at the pull over position.
        if (vehicle->GetPullOverPos() >= 0.0f)
        {
            rw::math::vpu::VecFloat pullOverDistance(vehicle->GetPullOverPos() - vehicle->GetSuperRoadPos() + 0.1f);
            if (pullOverDistance > 0.0f && pullOverDistance <= vehicle->GetMinDistanceToParkingPos() + vehicle->GetSpeed())
            {
                vehicle->SetTravelIntent(vehicle->GetTravelIntent() && pullOverDistance > vehicle->GetMinDistanceToParkingPos());
                if (destDistance > pullOverDistance)
                {
                    destDistance = pullOverDistance;
                    minDistance = vehicle->GetMinDistanceToParkingPos();
                    vehicle->SetStoppingReason(Vehicle::STOPREASON_PARKING);
                }
            }
        }

        // The vehicle in front on the lane.
        unsigned int frontVehicleIndex = superRoad->GetFrontVehicleIndex(vehicle->GetRoadLane(), vehicle->GetID());
        if (frontVehicleIndex != 0)
        {
            Vehicle *frontVehicle = rainMan.GetVehicle(frontVehicleIndex);
#line 229
            XCORE_ASSERT(frontVehicle != 0);
            if (frontVehicle != NULL)
            {
                rw::math::vpu::VecFloat frontVehicleDist =
                    frontVehicle->GetSuperRoadPos() - vehicle->GetSuperRoadPos() - (frontVehicle->GetLength() + vehicle->GetLength()) * 0.5f;
                vehicle->UpdateFrontVehicleParams(frontVehicleDist.GetFloat(), vehicle->GetMinDistanceToFrontVehicles(),
                                                  frontVehicle->GetStoppingReason(), destDistance, minDistance, dT);
            }
        }
        else
        {
            vehicle->SetVehicleWaitingTimer(0.0f);
        }

        vehicle->UpdateFrontEntityParams(destDistance, minDistance, dT);
        vehicle->UpdateAcceleration(dT, destDistance.GetFloat(), minDistance.GetFloat());
        vehicle->UpdateSpeed(dT, superRoad->GetSpeedLimit());
    }

    // 0x82B7ACA0
#line 253
    virtual void End(StateGraph::Context &context) const
    {
    }
};

/// Behaviour "ContinueImpatience": the vehicle backs up to its backup position, keeping half the usual distance from
/// the vehicle behind it.
class ContinueImpatience : public StateGraph::Behaviour
{
public:
    // 0x82B7ACC0
#line 266
    ContinueImpatience(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82BAA088
#line 269
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B7AD20
#line 274
    virtual void Begin(StateGraph::Context &context) const
    {
        static_cast<Vehicle *>(context.GetEntity())->SetBackingUp(true);
    }

    // 0x82BAA098
#line 280
    virtual void Update(StateGraph::Context &context) const
    {
        Vehicle *vehicle = static_cast<Vehicle *>(context.GetEntity());
        LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();
        LivingWorld::RAIN::Road *road = rainMan.GetRoad(vehicle->GetCurrentRAINItemID());
        LivingWorld::RAIN::SuperRoad *superRoad = rainMan.GetSuperRoad(road->GetSuperRoadID());

        rw::math::vpu::VecFloat destDistance(FLT_MAX);
        const float dT = context.GetController()->GetDeltaTime();
        rw::math::vpu::VecFloat minDistance(FLT_MAX);

        vehicle->SetTravelIntent(true);
        vehicle->SetStoppingReason(Vehicle::STOPREASON_NONE);
        vehicle->SetFrontVehicleDistance(FLT_MAX);

        // Stop at the backup position.
        rw::math::vpu::VecFloat backupDistance(vehicle->GetSuperRoadPos() - vehicle->GetBackupPos());
        if (backupDistance < vehicle->GetSpeed() && destDistance > backupDistance)
        {
            destDistance = backupDistance;
            minDistance = 0.0f;
            vehicle->SetStoppingReason(Vehicle::STOPREASON_PARKING);
        }

        // Backing up, the vehicle behind is the one in the way.
        unsigned int rearVehicleIndex = superRoad->GetRearVehicleIndex(vehicle->GetRoadLane(), vehicle->GetID());
        if (rearVehicleIndex != 0)
        {
            Vehicle *pRearVehicle = rainMan.GetVehicle(rearVehicleIndex);
#line 316
            XCORE_ASSERT(pRearVehicle != 0);
            if (pRearVehicle != NULL)
            {
                rw::math::vpu::VecFloat rearVehicleDist =
                    vehicle->GetSuperRoadPos() - pRearVehicle->GetSuperRoadPos() - (pRearVehicle->GetLength() + vehicle->GetLength()) * 0.5f;
                vehicle->UpdateFrontVehicleParams(rearVehicleDist.GetFloat(), vehicle->GetMinDistanceToFrontVehicles() * 0.5f,
                                                  pRearVehicle->GetStoppingReason(), destDistance, minDistance, dT);
            }
        }
        else
        {
            vehicle->SetVehicleWaitingTimer(0.0f);
        }

        vehicle->UpdateFrontEntityParams(destDistance, minDistance, dT);
        vehicle->UpdateAcceleration(dT, destDistance.GetFloat(), minDistance.GetFloat());
        vehicle->UpdateSpeed(dT, superRoad->GetSpeedLimit());
    }

    // 0x82B7AD38
#line 340
    virtual void End(StateGraph::Context &context) const
    {
        static_cast<Vehicle *>(context.GetEntity())->SetBackingUp(false);
    }
};

/// Behaviour "ContinueChangingLane": the vehicle drives its lane change passage. It leaves its origin lane once its
/// back is past the middle of the passage; until then the vehicle in front on the origin lane counts when it changes
/// lane too, and the one in front on the destination lane always counts (keeping half the usual distance).
class ContinueChangingLane : public StateGraph::Behaviour
{
public:
    // 0x82B7AD68
#line 354
    ContinueChangingLane(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82BAA488
#line 357
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B7ADB8
#line 362
    virtual void Begin(StateGraph::Context &context) const
    {
    }

    // 0x82BAA498
#line 366
    virtual void Update(StateGraph::Context &context) const
    {
        Vehicle *vehicle = static_cast<Vehicle *>(context.GetEntity());
        LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();
        LivingWorld::RAIN::Road *road = rainMan.GetRoad(vehicle->GetCurrentRAINItemID());
        LivingWorld::RAIN::SuperRoad *superRoad = rainMan.GetSuperRoad(road->GetSuperRoadID());

        rw::math::vpu::VecFloat destDistance(FLT_MAX);
        const float dT = context.GetController()->GetDeltaTime();
        rw::math::vpu::VecFloat minDistance(FLT_MAX);
        unsigned int originFrontVehicleIndex = 0;

        vehicle->SetTravelIntent(true);
        vehicle->SetFrontVehicleDistance(FLT_MAX);
        vehicle->SetStoppingReason(Vehicle::STOPREASON_NONE);

        LivingWorld::RAIN::DynPassage &laneChangePassage = vehicle->GetLaneChangePassage();
        if (vehicle->GetRoadLane() == laneChangePassage.GetOriginLane())
        {
            if (vehicle->GetLaneChangePassagePos() - vehicle->GetLength() * 0.5f > laneChangePassage.GetCurve().GetLength() * 0.5f)
            {
                superRoad->UnregisterVehicleFromLane(vehicle->GetID(), laneChangePassage.GetOriginLane(), vehicle->GetLengthSpan().GetFloat());
                vehicle->SetRoadLane(laneChangePassage.GetDestLane());
            }
            else
            {
                originFrontVehicleIndex = superRoad->GetFrontVehicleIndex(laneChangePassage.GetOriginLane(), vehicle->GetID());
            }
        }

        unsigned int destFrontVehicleIndex = superRoad->GetFrontVehicleIndex(laneChangePassage.GetDestLane(), vehicle->GetID());
        if (originFrontVehicleIndex != 0 || destFrontVehicleIndex != 0)
        {
            rw::math::vpu::VecFloat frontVehicleDist(FLT_MAX);
            Vehicle::eStopReason frontVehicleStopReason = Vehicle::STOPREASON_NONE;

            if (originFrontVehicleIndex != 0)
            {
                Vehicle *frontVehicle = rainMan.GetVehicle(originFrontVehicleIndex);
#line 412
                XCORE_ASSERT(frontVehicle != 0);
                if (frontVehicle != NULL && frontVehicle->GetLaneChangePassage().IsValid())
                {
                    rw::math::vpu::VecFloat distance =
                        frontVehicle->GetSuperRoadPos() - vehicle->GetSuperRoadPos() - (frontVehicle->GetLength() + vehicle->GetLength()) * 0.5f;
                    if (frontVehicleDist > distance)
                    {
                        frontVehicleDist = distance;
                        frontVehicleStopReason = frontVehicle->GetStoppingReason();
                    }
                }
            }

            if (destFrontVehicleIndex != 0)
            {
                Vehicle *frontVehicle = rainMan.GetVehicle(destFrontVehicleIndex);
#line 433
                XCORE_ASSERT(frontVehicle != 0);
                if (frontVehicle != NULL)
                {
                    rw::math::vpu::VecFloat distance =
                        frontVehicle->GetSuperRoadPos() - vehicle->GetSuperRoadPos() - (frontVehicle->GetLength() + vehicle->GetLength()) * 0.5f;
                    if (frontVehicleDist > distance)
                    {
                        frontVehicleDist = distance;
                        frontVehicleStopReason = frontVehicle->GetStoppingReason();
                    }
                }
            }

            vehicle->UpdateFrontVehicleParams(frontVehicleDist.GetFloat(), vehicle->GetMinDistanceToFrontVehicles() * 0.5f,
                                              frontVehicleStopReason, destDistance, minDistance, dT);
        }
        else
        {
            vehicle->SetVehicleWaitingTimer(0.0f);
        }

        vehicle->UpdateFrontEntityParams(destDistance, minDistance, dT);
        vehicle->UpdateAcceleration(dT, destDistance.GetFloat(), minDistance.GetFloat());
        vehicle->UpdateSpeed(dT, superRoad->GetSpeedLimit());
    }

    // 0x82B7ADC0
#line 464
    virtual void End(StateGraph::Context &context) const
    {
    }
};

/// Behaviour "ContinuePullingOver": the vehicle drives its lane change passage into the parking lane and stops at
/// its end. As for a lane change it leaves its lane past the middle of the passage; the vehicle in front in the
/// parking lane counts only when kCheckVehiclesInParkingLaneBeforePullingOver is set (keeping a quarter of the usual
/// distance).
class ContinuePullingOver : public StateGraph::Behaviour
{
public:
    // 0x82B7ADE0
#line 477
    ContinuePullingOver(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82BAAA90
#line 480
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B7AE30
#line 485
    virtual void Begin(StateGraph::Context &context) const
    {
    }

    // 0x82BAAAA0
#line 489
    virtual void Update(StateGraph::Context &context) const
    {
        Vehicle *vehicle = static_cast<Vehicle *>(context.GetEntity());
        LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();
        LivingWorld::RAIN::Road *road = rainMan.GetRoad(vehicle->GetCurrentRAINItemID());
        LivingWorld::RAIN::SuperRoad *superRoad = rainMan.GetSuperRoad(road->GetSuperRoadID());

        rw::math::vpu::VecFloat destDistance(FLT_MAX);
        const float dT = context.GetController()->GetDeltaTime();
        rw::math::vpu::VecFloat minDistance(FLT_MAX);
        unsigned int originFrontVehicleIndex = 0;

        vehicle->SetTravelIntent(true);
        vehicle->SetFrontVehicleDistance(FLT_MAX);
        vehicle->SetStoppingReason(Vehicle::STOPREASON_NONE);

        // Stop at the end of the passage.
        LivingWorld::RAIN::DynPassage &laneChangePassage = vehicle->GetLaneChangePassage();
        rw::math::vpu::VecFloat passageEndDistance = laneChangePassage.GetCurve().GetLength() - vehicle->GetLaneChangePassagePos();
        if (passageEndDistance < vehicle->GetSpeed() && destDistance > passageEndDistance)
        {
            destDistance = passageEndDistance;
            minDistance = 0.0f;
            vehicle->SetStoppingReason(Vehicle::STOPREASON_PARKING);
        }

        if (vehicle->GetRoadLane() == laneChangePassage.GetOriginLane())
        {
            if (vehicle->GetLaneChangePassagePos() - vehicle->GetLength() * 0.5f > laneChangePassage.GetCurve().GetLength() * 0.5f)
            {
                superRoad->UnregisterVehicleFromLane(vehicle->GetID(), laneChangePassage.GetOriginLane(), vehicle->GetLengthSpan().GetFloat());
                vehicle->SetRoadLane(laneChangePassage.GetDestLane());
            }
            else
            {
                originFrontVehicleIndex = superRoad->GetFrontVehicleIndex(laneChangePassage.GetOriginLane(), vehicle->GetID());
            }
        }

        unsigned int destFrontVehicleIndex;
        if (kCheckVehiclesInParkingLaneBeforePullingOver)
            destFrontVehicleIndex = superRoad->GetFrontVehicleIndex(laneChangePassage.GetDestLane(), vehicle->GetID());
        else
            destFrontVehicleIndex = 0;

        if (originFrontVehicleIndex != 0 || destFrontVehicleIndex != 0)
        {
            rw::math::vpu::VecFloat frontVehicleDist(FLT_MAX);
            Vehicle::eStopReason frontVehicleStopReason = Vehicle::STOPREASON_NONE;

            if (originFrontVehicleIndex != 0)
            {
                Vehicle *frontVehicle = rainMan.GetVehicle(originFrontVehicleIndex);
#line 547
                XCORE_ASSERT(frontVehicle != 0);
                if (frontVehicle != NULL && frontVehicle->GetLaneChangePassage().IsValid())
                {
                    rw::math::vpu::VecFloat distance =
                        frontVehicle->GetSuperRoadPos() - vehicle->GetSuperRoadPos() - (frontVehicle->GetLength() + vehicle->GetLength()) * 0.5f;
                    if (frontVehicleDist > distance)
                    {
                        frontVehicleDist = distance;
                        frontVehicleStopReason = frontVehicle->GetStoppingReason();
                    }
                }
            }

            if (destFrontVehicleIndex != 0)
            {
                Vehicle *frontVehicle = rainMan.GetVehicle(destFrontVehicleIndex);
#line 568
                XCORE_ASSERT(frontVehicle != 0);
                if (frontVehicle != NULL)
                {
                    rw::math::vpu::VecFloat distance =
                        frontVehicle->GetSuperRoadPos() - vehicle->GetSuperRoadPos() - (frontVehicle->GetLength() + vehicle->GetLength()) * 0.5f;
                    if (frontVehicleDist > distance)
                    {
                        frontVehicleDist = distance;
                        frontVehicleStopReason = frontVehicle->GetStoppingReason();
                    }
                }
            }

            vehicle->UpdateFrontVehicleParams(frontVehicleDist.GetFloat(), vehicle->GetMinDistanceToFrontVehicles() * 0.25f,
                                              frontVehicleStopReason, destDistance, minDistance, dT);
        }
        else
        {
            vehicle->SetVehicleWaitingTimer(0.0f);
        }

        vehicle->UpdateFrontEntityParams(destDistance, minDistance, dT);
        vehicle->UpdateAcceleration(dT, destDistance.GetFloat(), minDistance.GetFloat());
        vehicle->UpdateSpeed(dT, superRoad->GetSpeedLimit());
    }

    // 0x82B7AE38
#line 599
    virtual void End(StateGraph::Context &context) const
    {
    }
};

/// Behaviour "ContinueStayingParked": the vehicle stands still in the parking lane; its alarm timer runs while the
/// alarm goes, else its parking timer.
class ContinueStayingParked : public StateGraph::Behaviour
{
public:
    // 0x82B7AE58
#line 612
    ContinueStayingParked(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82BAB1C8
#line 615
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B7AEB8
#line 620
    virtual void Begin(StateGraph::Context &context) const
    {
        static_cast<Vehicle *>(context.GetEntity())->SetParked(true);
    }

    // 0x82B8C798
#line 626
    virtual void Update(StateGraph::Context &context) const
    {
        Vehicle *vehicle = static_cast<Vehicle *>(context.GetEntity());
        const float dT = context.GetController()->GetDeltaTime();

        vehicle->SetFrontVehicleDistance(FLT_MAX);
        vehicle->SetTravelIntent(false);
        vehicle->SetStoppingReason(Vehicle::STOPREASON_PARKING);
        vehicle->SetAcceleration(0.0f);
        vehicle->SetSpeed(0.0f);

        if (vehicle->GetAlarming())
        {
            vehicle->SetParkingTimer(0.0f);
            vehicle->SetAlarmTimer(vehicle->GetAlarmTimer() + dT);
        }
        else
        {
            vehicle->SetAlarmTimer(0.0f);
            vehicle->SetParkingTimer(vehicle->GetParkingTimer() + dT);
        }
    }

    // 0x82B7AED0
#line 654
    virtual void End(StateGraph::Context &context) const
    {
        static_cast<Vehicle *>(context.GetEntity())->SetParked(false);
    }
};

/// Behaviour "ContinuePullingOut": the vehicle drives its lane change passage out of the parking lane, keeping a
/// quarter of the usual distance from the vehicle in front on its destination lane.
class ContinuePullingOut : public StateGraph::Behaviour
{
public:
    // 0x82B7AF00
#line 668
    ContinuePullingOut(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82BAB1D8
#line 671
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B7AF50
#line 676
    virtual void Begin(StateGraph::Context &context) const
    {
    }

    // 0x82BAB1E8
#line 680
    virtual void Update(StateGraph::Context &context) const
    {
        Vehicle *vehicle = static_cast<Vehicle *>(context.GetEntity());
        LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();
        LivingWorld::RAIN::Road *road = rainMan.GetRoad(vehicle->GetCurrentRAINItemID());
        LivingWorld::RAIN::SuperRoad *superRoad = rainMan.GetSuperRoad(road->GetSuperRoadID());

        rw::math::vpu::VecFloat destDistance(FLT_MAX);
        const float dT = context.GetController()->GetDeltaTime();
        rw::math::vpu::VecFloat minDistance(FLT_MAX);

        vehicle->SetTravelIntent(true);
        vehicle->SetFrontVehicleDistance(FLT_MAX);
        vehicle->SetStoppingReason(Vehicle::STOPREASON_NONE);

        unsigned int frontVehicleIndex = superRoad->GetFrontVehicleIndex(vehicle->GetLaneChangePassage().GetDestLane(), vehicle->GetID());
        if (frontVehicleIndex != 0)
        {
            Vehicle *frontVehicle = rainMan.GetVehicle(frontVehicleIndex);
#line 707
            XCORE_ASSERT(frontVehicle != 0);
            if (frontVehicle != NULL)
            {
                rw::math::vpu::VecFloat frontVehicleDist =
                    frontVehicle->GetSuperRoadPos() - vehicle->GetSuperRoadPos() - (frontVehicle->GetLength() + vehicle->GetLength()) * 0.5f;
                vehicle->UpdateFrontVehicleParams(frontVehicleDist.GetFloat(), vehicle->GetMinDistanceToFrontVehicles() * 0.25f,
                                                  frontVehicle->GetStoppingReason(), destDistance, minDistance, dT);
            }
        }
        else
        {
            vehicle->SetVehicleWaitingTimer(0.0f);
        }

        vehicle->UpdateFrontEntityParams(destDistance, minDistance, dT);
        vehicle->UpdateAcceleration(dT, destDistance.GetFloat(), minDistance.GetFloat());
        vehicle->UpdateSpeed(dT, superRoad->GetSpeedLimit());
    }

    // 0x82B7AF58
#line 731
    virtual void End(StateGraph::Context &context) const
    {
    }
};

/// Behaviour "ContinuePassingIntersection": the vehicle drives its passage through the intersection. Vehicles on other
/// passages into the same destination lane that are closer to their passage end are in front of it, as are the
/// vehicle registered to its passage before it and the first vehicle on the destination lane (half the usual distance
/// for those two); the vehicle skids in proportion to how much it is faster than the passage allows.
class ContinuePassingIntersection : public StateGraph::Behaviour
{
public:
    // 0x82B7AF78
#line 744
    ContinuePassingIntersection(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82BAB4F8
#line 747
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82B7AFD8
#line 752
    virtual void Begin(StateGraph::Context &context) const
    {
    }

    // 0x82BAB508
#line 756
    virtual void Update(StateGraph::Context &context) const
    {
        Vehicle *vehicle = static_cast<Vehicle *>(context.GetEntity());
        LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();
        LivingWorld::RAIN::Intersection *intersection = rainMan.GetIntersection(vehicle->GetCurrentRAINItemID());
        LivingWorld::RAIN::Passage &passage = intersection->GetPassage(vehicle->GetIntersectionPassageIndex());

        rw::math::vpu::VecFloat destDistance(FLT_MAX);
        const float dT = context.GetController()->GetDeltaTime();
        rw::math::vpu::VecFloat minDistance(FLT_MAX);
        unsigned int frontVehicleIndex = 0;

        vehicle->SetTravelIntent(true);
        vehicle->SetFrontVehicleDistance(FLT_MAX);
        vehicle->SetStoppingReason(Vehicle::STOPREASON_NONE);

        // Vehicles merging into the same destination lane from other passages.
        rw::math::vpu::VecFloat passageEndDistance = passage.GetCurve().GetLength() - vehicle->GetCurrentRAINItemPos() - vehicle->GetLength() * 0.5f;
        LivingWorld::RAIN::Pin &destPin = intersection->GetOutgoingPin(passage.GetDestPinIndex());
        const unsigned int destLane = passage.GetDestLane();
        for (unsigned int i = 0; i < destPin.GetNumLanePassages(destLane); ++i)
        {
            LivingWorld::RAIN::Passage &destPassage = intersection->GetPassage(destPin.GetLanePassage(destLane, i));
            if (&destPassage == &passage)
                continue;

            eastl::fixed_list<unsigned int, 16, false, eastl::allocator> &vehicleList = destPassage.GetVehicleList();
            for (eastl::fixed_list<unsigned int, 16, false, eastl::allocator>::iterator it = vehicleList.begin(); it != vehicleList.end(); ++it)
            {
                if (*it == vehicle->GetID())
                    continue;

                Vehicle *pDestPassageVehicle = rainMan.GetVehicle(*it);
#line 801
                XCORE_ASSERT(pDestPassageVehicle != 0);
                if (pDestPassageVehicle != NULL && pDestPassageVehicle->GetCurrentRAINItemType() == pegasus::RIT_INTERSECTION)
                {
                    rw::math::vpu::VecFloat destPassagesVehicleDist =
                        destPassage.GetCurve().GetLength() - pDestPassageVehicle->GetCurrentRAINItemPos() - pDestPassageVehicle->GetLength() * 0.5f;
                    if (passageEndDistance > destPassagesVehicleDist)
                    {
                        vehicle->UpdateFrontVehicleParams((passageEndDistance - (destPassagesVehicleDist + vehicle->GetLength())).GetFloat(),
                                                          vehicle->GetMinDistanceToFrontVehicles(), pDestPassageVehicle->GetStoppingReason(),
                                                          destDistance, minDistance, dT);
                    }
                }
            }
        }

        // Vehicles register at the front of a passage's list, so the one registered before this vehicle follows it.
        eastl::fixed_list<unsigned int, 16, false, eastl::allocator> &vehicleList = passage.GetVehicleList();
        if (!vehicleList.empty() && vehicleList.back() != vehicle->GetID())
        {
            eastl::fixed_list<unsigned int, 16, false, eastl::allocator>::iterator it = vehicleList.begin();
            while (it != vehicleList.end() && *it != vehicle->GetID())
                ++it;
            ++it;
            frontVehicleIndex = *it;
        }

        LivingWorld::RAIN::Road *destRoad = rainMan.GetRoad(intersection->GetOutgoingPin(passage.GetDestPinIndex()).GetItemID());
        if (destRoad != NULL)
        {
            LivingWorld::RAIN::SuperRoad *destSuperRoad = rainMan.GetSuperRoad(destRoad->GetSuperRoadID());
            unsigned int destLaneVehicleIndex = destSuperRoad->GetFirstVehicleInLane(passage.GetDestLane());
            if (frontVehicleIndex != 0 || destLaneVehicleIndex != 0)
            {
                rw::math::vpu::VecFloat frontVehicleDist(FLT_MAX);
                Vehicle::eStopReason frontVehicleStopReason = Vehicle::STOPREASON_NONE;

                if (frontVehicleIndex != 0)
                {
                    Vehicle *frontVehicle = rainMan.GetVehicle(frontVehicleIndex);
#line 854
                    XCORE_ASSERT(frontVehicle != 0);
                    if (frontVehicle != NULL && frontVehicle->GetCurrentRAINItemType() == pegasus::RIT_INTERSECTION)
                    {
                        rw::math::vpu::VecFloat distance = frontVehicle->GetCurrentRAINItemPos() - vehicle->GetCurrentRAINItemPos()
                            - (frontVehicle->GetLength() + vehicle->GetLength()) * 0.5f;
                        if (frontVehicleDist > distance)
                        {
                            frontVehicleDist = distance;
                            frontVehicleStopReason = frontVehicle->GetStoppingReason();
                        }
                    }
                }

                if (destLaneVehicleIndex != 0)
                {
                    Vehicle *frontVehicle = rainMan.GetVehicle(destLaneVehicleIndex);
#line 874
                    XCORE_ASSERT(frontVehicle != 0);
                    if (frontVehicle != NULL)
                    {
                        // A vehicle on the destination super road is the passage's length further on.
                        rw::math::vpu::VecFloat frontSuperRoadPos(frontVehicle->GetSuperRoadPos());
                        if (frontSuperRoadPos >= 0.0f)
                        {
                            rw::math::vpu::VecFloat distance = frontSuperRoadPos + passage.GetCurve().GetLength() - vehicle->GetCurrentRAINItemPos()
                                - (frontVehicle->GetLength() + vehicle->GetLength()) * 0.5f;
                            if (frontVehicleDist > distance)
                            {
                                frontVehicleDist = distance;
                                frontVehicleStopReason = frontVehicle->GetStoppingReason();
                            }
                        }
                    }
                }

                vehicle->UpdateFrontVehicleParams(frontVehicleDist.GetFloat(), vehicle->GetMinDistanceToFrontVehicles() * 0.5f,
                                                  frontVehicleStopReason, destDistance, minDistance, dT);
            }
            else
            {
                vehicle->SetVehicleWaitingTimer(0.0f);
            }
        }

        vehicle->UpdateFrontEntityParams(destDistance, minDistance, dT);
        vehicle->UpdateAcceleration(dT, destDistance.GetFloat(), minDistance.GetFloat());
        vehicle->UpdateSpeed(dT, intersection->GetSpeedLimit());

        float cornering = 0.0f;
        if (vehicle->GetSpeed() > passage.GetMaxPassageSpeed())
            cornering = (vehicle->GetSpeed() - passage.GetMaxPassageSpeed()) / passage.GetMaxPassageSpeed();
        vehicle->SetCornering(cornering);
    }

    // 0x82B8C970
#line 919
    virtual void End(StateGraph::Context &context) const
    {
        static_cast<Vehicle *>(context.GetEntity())->SetCornering(0.0f);
    }
};

/// The behaviour factory the behaviours register with.
typedef StateGraph::Factory<StateGraph::Behaviour, StateGraph::State> tBehaviourFactory;
typedef SingletonHolder<tBehaviourFactory, DynamicMemorySingletonTypeTraits<tBehaviourFactory> > tBehaviourFactorySingleton;

#line 928
static bool RegisteredContinueFollowingLane = tBehaviourFactorySingleton::Instance().RegisterNewClass<ContinueFollowingLane>("ContinueFollowingLane"); // 0x84170DD8
static bool RegisteredContinueImpatience = tBehaviourFactorySingleton::Instance().RegisterNewClass<ContinueImpatience>("ContinueImpatience"); // 0x84170E28
static bool RegisteredContinueChangingLane = tBehaviourFactorySingleton::Instance().RegisterNewClass<ContinueChangingLane>("ContinueChangingLane"); // 0x84170E78
static bool RegisteredContinuePullingOver = tBehaviourFactorySingleton::Instance().RegisterNewClass<ContinuePullingOver>("ContinuePullingOver"); // 0x84170EC8
static bool RegisteredContinueStayingParked = tBehaviourFactorySingleton::Instance().RegisterNewClass<ContinueStayingParked>("ContinueStayingParked"); // 0x84170F18
static bool RegisteredContinuePullingOut = tBehaviourFactorySingleton::Instance().RegisterNewClass<ContinuePullingOut>("ContinuePullingOut"); // 0x84170F68
static bool RegisteredContinuePassingIntersection = tBehaviourFactorySingleton::Instance().RegisterNewClass<ContinuePassingIntersection>("ContinuePassingIntersection"); // 0x84170FB8

} // namespace Behaviours
} // namespace Sk8
