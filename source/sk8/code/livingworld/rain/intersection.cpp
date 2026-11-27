// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::LivingWorld::RAIN::Intersection: pins, passages, pedestrian nodes and traffic approval of a road intersection.
#include "intersection.h"

#include "road.h"
#include "superroad.h"
#include "debug/debugoverlay.h"
#include "livingworld/entity/vehicle/vehicle.h"
#include "livingworld/livingworldmanager.h"
#include "livingworld_ai/pathogen/meshstore.h"
#include "sim/sim.h"

namespace Sk8 {
namespace LivingWorld {
namespace RAIN {

/// The vehicle indices on a passage (Passage::GetVehicleList()).
typedef eastl::fixed_list<unsigned int, 16, false> PassageVehicleList;

#line 22
static cVarBoolRef kDebugDrawIntersections("AI_RAIN", "kDebugDrawIntersections", "Show Intersections", false, NULL);
static cVarBoolRef kDebugDrawIntersectionPedLights("AI_RAIN", "kDebugDrawIntersectionPedLights", "Show Intersection Use Ped Lights", false, NULL);
static cVarBoolRef kDebugDrawIntersectionCurves("AI_RAIN", "kDebugDrawIntersectionCurves", "Show Intersection Curves", false, NULL);
static cVarBoolRef kDebugDrawNavTargets("AI_RAIN", "kDebugDrawNavTargets", "Show Intersection Nav targets", false, NULL);
static cVarBoolRef kDebugDrawPedNavData("AI_RAIN", "kDebugDrawPedNavData", "Show Intersection Ped Nav Data", false, NULL);
static cVarBoolRef kDebugDrawPedNavData_Reverse("AI_RAIN", "kDebugDrawPedNavData_Reverse", "Intersection Ped Nav Data Reverse", true, NULL);
static cVarBoolRef kDebugOverrideIntersectionRules("AI_RAIN", "kDebugOverrideIntersectionRules", "Override Intersection Rules", false, NULL);

/**
  \brief Wraps a pegasus intersection: one incoming and one outgoing pin per side and one passage per pegasus
         passage.
  \param pPegasusIntersection  The intersection (intersections are only made from pegasus data).
*/
// 0x82B72A08
Intersection::Intersection(pegasus::tRAINIntersection *pPegasusIntersection)
    : mpPegasusIntersection(pPegasusIntersection)
    , mbNavTargetsGenerated(false)
#line 32
{
    XCORE_ASSERT_MSG(mpPegasusIntersection != NULL, "Error: Non-pegasus intersection generation is not allowed");

    for (unsigned int side = 0; side < kINTERSECTION_SIDES; ++side)
    {
        mIncomingPins.push_back(Pin(&mpPegasusIntersection->m_IncomingRoads[side]));
        mOutgoingPins.push_back(Pin(&mpPegasusIntersection->m_OutgoingRoads[side]));
    }

    for (unsigned int passageIndex = 0; passageIndex < mpPegasusIntersection->m_iNumPassages; ++passageIndex)
    {
        mPassages.push_back(Passage(&mpPegasusIntersection->m_pPassages[passageIndex]));
    }
}

// 0x82B723B8
Intersection::~Intersection()
#line 50
{
    Deinit();

    // Pins and passages wrap pegasus data the intersection does not own.
    mIncomingPins.clear();
    mOutgoingPins.clear();

    mPassages.clear();
}

/**
  \brief Generates the navigation targets of the four corners, once the nav mesh under the intersection's centroid
         is streamed in.
*/
// 0x82B60D28
void Intersection::GenerateNavTargets()
#line 62
{
    if (!mbNavTargetsGenerated)
    {
        const rw::math::vpu::Vector3 centroid = (mpPegasusIntersection->m_InnerVertices[0] + mpPegasusIntersection->m_InnerVertices[1] +
                                               mpPegasusIntersection->m_InnerVertices[2] + mpPegasusIntersection->m_InnerVertices[3]) * 0.25f;

        // Only once the nav mesh under the intersection is streamed in.
        if (TheSimulation::Get().GetLivingWorldManager().GetMeshMan().GetMeshStore().GetMeshCell(centroid).IsValid())
        {
            for (unsigned int cornerId = 0; cornerId < kINTERSECTION_SIDES; ++cornerId)
            {
                GenerateNavTargetSet(cornerId);
            }

            mbNavTargetsGenerated = true;
        }
    }
}

/**
  \brief Fills the pedestrian node of each corner: the crosswalk along the side starting at the corner, the
         crosswalks before and after it, and the roads on the corner's two sides.
*/
// 0x82B5D028
void Intersection::PopulatePedData()
#line 82
{
    for (unsigned int cornerId = 0; cornerId < kINTERSECTION_SIDES; ++cornerId)
    {
        mPedRainNode[cornerId].mType = PedRainNode::eType_Crosswalk;

        // The crosswalk of this corner runs from it to the next corner ((cornerId - 3) % 4, the same as + 1).
        mPedRainNode[cornerId].mThisCrossWalk.id = mpPegasusIntersection->m_NameID;
        mPedRainNode[cornerId].mThisCrossWalk.pin0 = cornerId;
        mPedRainNode[cornerId].mThisCrossWalk.pin1 = (cornerId - 3) % kINTERSECTION_SIDES;

        mPedRainNode[cornerId].mNextCrossWalk1.id = mpPegasusIntersection->m_NameID;
        mPedRainNode[cornerId].mNextCrossWalk1.pin0 = mPedRainNode[cornerId].mThisCrossWalk.pin1;
        mPedRainNode[cornerId].mNextCrossWalk1.pin1 = (mPedRainNode[cornerId].mNextCrossWalk1.pin0 + 1) % kINTERSECTION_SIDES;

        mPedRainNode[cornerId].mPrevCrossWalk1.id = mpPegasusIntersection->m_NameID;
        mPedRainNode[cornerId].mPrevCrossWalk1.pin0 = (cornerId - 1) % kINTERSECTION_SIDES;
        mPedRainNode[cornerId].mPrevCrossWalk1.pin1 = cornerId;

        mPedRainNode[cornerId].mIncomingRoad1.id = mIncomingPins[cornerId].GetItemID();
        mPedRainNode[cornerId].mIncomingRoad1.pin0 = mIncomingPins[cornerId].GetItemPinIndex();

        mPedRainNode[cornerId].mOutgoingRoad1.id = mOutgoingPins[cornerId].GetItemID();
        mPedRainNode[cornerId].mOutgoingRoad1.pin0 = mOutgoingPins[cornerId].GetItemPinIndex();

        // Road 2 is the other road at the corner: out of the previous side, into the next one.
        mPedRainNode[cornerId].mIncomingRoad2.id = mOutgoingPins[mPedRainNode[cornerId].mPrevCrossWalk1.pin0].GetItemID();
        mPedRainNode[cornerId].mIncomingRoad2.pin0 = mOutgoingPins[mPedRainNode[cornerId].mPrevCrossWalk1.pin0].GetItemPinIndex();

        mPedRainNode[cornerId].mOutgoingRoad2.id = mIncomingPins[mPedRainNode[cornerId].mNextCrossWalk1.pin0].GetItemID();
        mPedRainNode[cornerId].mOutgoingRoad2.pin0 = mIncomingPins[mPedRainNode[cornerId].mNextCrossWalk1.pin0].GetItemPinIndex();

        mPedRainNode[cornerId].mReversed = false;
    }
}

/// Initialises the pins.
// 0x82B5D3D0
void Intersection::Init()
#line 124
{
    for (unsigned int side = 0; side < kINTERSECTION_SIDES; ++side)
    {
        mIncomingPins[side].Init();
        mOutgoingPins[side].Init();
    }
}

/// Invalidates the pins and passages and takes every vehicle still on a passage off the road network (culled).
// 0x82B718B0
void Intersection::Deinit()
#line 133
{
    LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();

    for (unsigned int side = 0; side < kINTERSECTION_SIDES; ++side)
    {
        mIncomingPins[side].Deinit();
        mOutgoingPins[side].Deinit();
    }

    // Collect the vehicles first: taking a vehicle off the road network changes the passage lists.
    eastl::fixed_vector<Sk8::Vehicle *, 128, false> vehicleList;

#line 150
    for (int passageIndex = 0; passageIndex < GetNumPassages(); ++passageIndex)
    {
        PassageVehicleList::iterator it = mPassages[passageIndex].GetVehicleList().begin();
        for (; it != mPassages[passageIndex].GetVehicleList().end(); ++it)
        {
            Sk8::Vehicle *pVehicle = rainMan.GetVehicle(*it);

            XCORE_ASSERT(pVehicle != 0);

            if (pVehicle != NULL)
            {
                vehicleList.push_back(pVehicle);
            }
        }
    }

#line 167
    for (eastl::fixed_vector<Sk8::Vehicle *, 128, false>::iterator it = vehicleList.begin(); it != vehicleList.end(); ++it)
    {
        Sk8::Vehicle *pVehicle = *it;

        if (pVehicle != NULL)
        {
            pVehicle->RemoveFromRoadNetwork();
            pVehicle->RequestExplicitCull();
        }
    }
    vehicleList.clear();

#line 180
    for (int passageIndex = 0; passageIndex < GetNumPassages(); ++passageIndex)
    {
        mPassages[passageIndex].Deinit();
    }
}

/**
  \brief Generates the navigation targets of a corner, between the directions from the two neighbouring corners.
  \param cornerId  The corner.
*/
// 0x82B5D490
void Intersection::GenerateNavTargetSet(unsigned int cornerId)
#line 203
{
    const rw::math::vpu::Vector3 currCornerPos = GetInnerCornerPos(cornerId);

    // The targets fan out between the directions from the next and from the previous corner.
    const rw::math::vpu::Vector3 toVector = rw::math::vpu::Normalize(currCornerPos - GetInnerCornerPos((cornerId - 1) % kINTERSECTION_SIDES));
    const rw::math::vpu::Vector3 fromVector = rw::math::vpu::Normalize(currCornerPos - GetInnerCornerPos((cornerId + 1) % kINTERSECTION_SIDES));

    mNavTargetLists[cornerId].GenerateTargets(currCornerPos, fromVector, toVector);
}

/**
  \brief Debug-draws the intersection (pedestrian nodes, sides coloured by their traffic light, navigation targets,
         passage curves) as the console variables ask.
  \param dT  Frame time.
*/
// 0x82B6B8A0
void Intersection::Update(float dT)
#line 218
{
    Debug::DebugOverlay &debugOverlay = SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> >::Get();

    if (kDebugDrawPedNavData)
    {
        for (unsigned int cornerId = 0; cornerId < kINTERSECTION_SIDES; ++cornerId)
        {
            PedRainNode pedNode = GetPedRainNode(cornerId);

#line 229
            XCORE_ASSERT(this->GetID() == pedNode.mThisCrossWalk.id);

            pedNode.DebugDraw();
        }
    }

#line 236
    if (kDebugDrawIntersections)
    {
        LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();
        xcore::tRGBA color = xcore::tRGBA::kBlue;

        for (unsigned int side = 0; side < kINTERSECTION_SIDES; ++side)
        {
            // Light-controlled sides take the colour of their (pedestrian) light.
            if (GetLightControlled())
            {
                const TrafficLight::tLightState &lightState = kDebugDrawIntersectionPedLights ? rainMan.GetTrafficLight(side).GetCurrentPedState()
                                                                                              : rainMan.GetTrafficLight(side).GetCurrentState();

                switch (lightState.lightState)
                {
                case TrafficLight::LIGHTSTATE_RED:
                    color = xcore::tRGBA::kRed;
                    break;
                case TrafficLight::LIGHTSTATE_YELLOW:
                    color = xcore::tRGBA::kOrange;
                    break;
                case TrafficLight::LIGHTSTATE_GREEN:
                    color = xcore::tRGBA::kGreen;
                    break;
                default:
                    color = xcore::tRGBA::kBlue;
                    break;
                }
            }

#line 264
            debugOverlay.DrawLine3D(GetInnerCornerPos(side), GetInnerCornerPos((side + 1) % kINTERSECTION_SIDES), 1, color, 1);
            debugOverlay.DrawLine3D(GetOuterCornerPos(side), GetOuterCornerPos((side + 1) % kINTERSECTION_SIDES), 1, color, 1);

            debugOverlay.DrawLine3D(GetOuterCornerPos(side), GetOuterCornerPos(side) + rw::math::vpu::Vector3(0.0f, 4.1f, 0.0f), 1, xcore::tRGBA::kRed, 1);
            debugOverlay.DrawText3D(GetOuterCornerPos(side) + rw::math::vpu::Vector3(0.0f, 4.1f, 0.0f), 100.0f, xcore::tRGBA::kRed, ">> %d <<", side);
        }

        debugOverlay.DrawText3D(mpPegasusIntersection->m_OuterVertices[0] + rw::math::vpu::Vector3(0.0f, 5.1f, 0.0f), 100.0f, xcore::tRGBA::kOrange, ">> %I64x <<", mpPegasusIntersection->m_NameID);
    }

#line 274
    if (kDebugDrawNavTargets)
    {
        for (unsigned int side = 0; side < kINTERSECTION_SIDES; ++side)
        {
            const NavTargetList &targetList = mNavTargetLists[side];

            // Generated targets: red when occupied, with the entity id; the unused slots in grey.
            for (unsigned int targetIndex = 0; targetIndex < targetList.GetNumTargets(); ++targetIndex)
            {
                const tNavTarget &target = targetList.GetTarget(targetIndex);
                debugOverlay.DrawLine3D(target.mPosition, target.mPosition + rw::math::vpu::Vector3(0.0f, 4.0f, 0.0f), 1,
                                        target.mbOccupied ? xcore::tRGBA::kRed : xcore::tRGBA::kGreen, 1);
                debugOverlay.DrawText3D(target.mPosition + rw::math::vpu::Vector3(0.0f, 4.1f, 0.0f), 100.0f, xcore::tRGBA::kRed, ">> %d", target.mEntityId);
            }

            for (unsigned int targetIndex = targetList.GetNumTargets(); targetIndex < NavTargetList::emaxTargets; ++targetIndex)
            {
                const tNavTarget &target = targetList.GetTarget(targetIndex);
                debugOverlay.DrawLine3D(target.mPosition, target.mPosition + rw::math::vpu::Vector3(0.0f, 4.0f, 0.0f), 1, xcore::tRGBA::kGray, 1);
            }
        }
    }

#line 295
    if (kDebugDrawIntersectionCurves)
    {
        for (int passageIndex = 0; passageIndex < GetNumPassages(); ++passageIndex)
        {
            mPassages[passageIndex].Update(dT);
        }
    }
}

/**
  \brief Whether a passage from one pin to another holds a vehicle: one already in the intersection or (with the
         proximity check) one about to enter it from its road.
  \param vehicleIndex        The vehicle asking (a closer vehicle with a higher index than this one wins a tie).
  \param fromPin             Incoming pin of the passages to check.
  \param toPin               Outgoing pin of the passages to check.
  \param pState              Receives how the passage is occupied (may be NULL).
  \param doProximityCheck    Also count vehicles still on the road leading into the intersection.
  \param proximityThreshold  How close to the intersection such a vehicle must be.
  \return                    Whether a vehicle occupies such a passage.
*/
// 0x82B60ED8
bool Intersection::CheckIfPassage(unsigned int vehicleIndex, unsigned int fromPin, unsigned int toPin, Intersection::PassageState *pState, bool doProximityCheck, float proximityThreshold)
#line 306
{
    LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();

    bool passageOccupied = false;
    PassageState passageState = PASSAGESTATE_EMPTY;

    if (mIncomingPins[fromPin].IsValid() && mOutgoingPins[toPin].IsValid())
    {
        for (unsigned int i = 0; i < mIncomingPins[fromPin].GetNumLanes(); ++i)
        {
            for (unsigned int j = 0; j < mIncomingPins[fromPin].GetNumLanePassages(i); ++j)
            {
                if (mPassages[mIncomingPins[fromPin].GetLanePassage(i, j)].GetDestPinIndex() == toPin &&
                    !mPassages[mIncomingPins[fromPin].GetLanePassage(i, j)].GetVehicleList().empty())
                {
#line 322
                    PassageVehicleList::iterator it = mPassages[mIncomingPins[fromPin].GetLanePassage(i, j)].GetVehicleList().begin();
                    const PassageVehicleList::iterator itEnd = mPassages[mIncomingPins[fromPin].GetLanePassage(i, j)].GetVehicleList().end();
                    for (; it != itEnd; ++it)
                    {
                        Sk8::Vehicle *pVehicle = rainMan.GetVehicle(*it);

                        XCORE_ASSERT(pVehicle != 0);

                        if (pVehicle != NULL && passageState != PASSAGESTATE_OCCUPIED_RULEBROKEN)
                        {
                            if (pVehicle->GetCurrentRAINItemType() == pegasus::RIT_INTERSECTION)
                            {
                                passageOccupied = true;
                                passageState = PASSAGESTATE_OCCUPIED_STANDARD;
                            }
                            else if (doProximityCheck)
                            {
                                SuperRoad *pSuperRoad = rainMan.GetSuperRoad(pVehicle->GetSuperRoadID());
                                if (pSuperRoad != NULL && pSuperRoad->GetDestinationIntersectionID() == GetID())
                                {
                                    const float distanceToIntersection = pSuperRoad->GetLength() - pVehicle->GetSuperRoadPos() - pVehicle->GetLength() * 0.5f;

                                    // Equally close vehicles: the higher index goes first.
                                    if (distanceToIntersection < proximityThreshold ||
                                        (distanceToIntersection == proximityThreshold && vehicleIndex > pVehicle->GetID()))
                                    {
                                        passageOccupied = true;
                                        passageState = PASSAGESTATE_OCCUPIED_STANDARD;
                                    }
                                }
                            }

                            if (passageOccupied && pVehicle->GetBreakingRules())
                            {
                                passageState = PASSAGESTATE_OCCUPIED_RULEBROKEN;
                            }
                        }
                    }
                }
            }
        }
    }

    if (pState != NULL)
    {
        *pState = passageState;
    }
    return passageOccupied;
}

/**
  \brief CheckIfPassage limited to the passages that end in one i of the outgoing pin.
  \param vehicleIndex        The vehicle asking (a closer vehicle with a higher index than this one wins a tie).
  \param fromPin             Incoming pin of the passages to check.
  \param toPin               Outgoing pin of the passages to check.
  \param toLane              Lane of the outgoing pin.
  \param pState              Receives how the passage is occupied (may be NULL).
  \param doProximityCheck    Also count vehicles still on the road leading into the intersection.
  \param proximityThreshold  How close to the intersection such a vehicle must be.
  \return                    Whether a vehicle occupies such a passage.
*/
// 0x82B61588
bool Intersection::CheckIfPassageToLane(unsigned int vehicleIndex, unsigned int fromPin, unsigned int toPin, unsigned int toLane, Intersection::PassageState *pState, bool doProximityCheck, float proximityThreshold)
#line 376
{
    LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();

    bool passageOccupied = false;
    PassageState passageState = PASSAGESTATE_EMPTY;

    if (mIncomingPins[fromPin].IsValid() && mOutgoingPins[toPin].IsValid() && toLane < mOutgoingPins[toPin].GetNumLanes())
    {
        for (unsigned int i = 0; i < mIncomingPins[fromPin].GetNumLanes(); ++i)
        {
            for (unsigned int j = 0; j < mIncomingPins[fromPin].GetNumLanePassages(i); ++j)
            {
                const int passageIndex = mIncomingPins[fromPin].GetLanePassage(i, j);
                if (mPassages[passageIndex].GetDestPinIndex() == toPin && mPassages[passageIndex].GetDestLane() == toLane &&
                    !mPassages[passageIndex].GetVehicleList().empty())
                {
#line 392
                    PassageVehicleList::iterator it = mPassages[passageIndex].GetVehicleList().begin();
                    const PassageVehicleList::iterator itEnd = mPassages[passageIndex].GetVehicleList().end();
                    for (; it != itEnd; ++it)
                    {
                        Sk8::Vehicle *pVehicle = rainMan.GetVehicle(*it);

                        XCORE_ASSERT(pVehicle != 0);

                        if (pVehicle != NULL && passageState != PASSAGESTATE_OCCUPIED_RULEBROKEN)
                        {
                            if (pVehicle->GetCurrentRAINItemType() == pegasus::RIT_INTERSECTION)
                            {
                                passageOccupied = true;
                                passageState = PASSAGESTATE_OCCUPIED_STANDARD;
                            }
                            else if (doProximityCheck)
                            {
                                SuperRoad *pSuperRoad = rainMan.GetSuperRoad(pVehicle->GetSuperRoadID());
                                if (pSuperRoad != NULL && pSuperRoad->GetDestinationIntersectionID() == GetID())
                                {
                                    const float distanceToIntersection = pSuperRoad->GetLength() - pVehicle->GetSuperRoadPos() - pVehicle->GetLength() * 0.5f;

                                    // Equally close vehicles: the higher index goes first.
                                    if (distanceToIntersection < proximityThreshold ||
                                        (distanceToIntersection == proximityThreshold && vehicleIndex > pVehicle->GetID()))
                                    {
                                        passageOccupied = true;
                                        passageState = PASSAGESTATE_OCCUPIED_STANDARD;
                                    }
                                }
                            }

                            if (passageOccupied && pVehicle->GetBreakingRules())
                            {
                                passageState = PASSAGESTATE_OCCUPIED_RULEBROKEN;
                            }
                        }
                    }
                }
            }
        }
    }

#line 437
    if (pState != NULL)
    {
        *pState = passageState;
    }
    return passageOccupied;
}

/**
  \brief Whether a point is inside the intersection (its outer corners).
  \param pos  The point.
  \return     Whether it is inside.
*/
// 0x82B5B080
bool Intersection::IsPointInIntersection(const rw::math::vpu::Vector3 &pos)
#line 446
{
    return RAINMan::PointInCross(pos, mpPegasusIntersection->m_OuterVertices);
}

/**
  \brief Whether a point is on the intersection's road surface (inside its inner corners).
  \param pos  The point.
  \return     Whether it is.
*/
// 0x82B5B0A0
bool Intersection::IsPointOnRoad(const rw::math::vpu::Vector3 &pos)
#line 452
{
    return RAINMan::PointInCross(pos, mpPegasusIntersection->m_InnerVertices);
}

/**
  \brief Whether a pedestrian may step onto the intersection's road: always, unless the intersection has lights and
         the step leads from outside onto the road while the traffic lights crossing the walking direction are red or
         yellow.
  \param pos  The pedestrian's position.
  \param dir  The step it is about to take.
  \return     Whether the step is allowed.
*/
// 0x82B61B98
bool Intersection::PedestrianApproved(const rw::math::vpu::Vector3 &pos, const rw::math::vpu::Vector3 &dir)
#line 457
{
    // Only a step from outside onto the road of an intersection with lights is checked.
    if (GetLightControlled() && !RAINMan::PointInCross(pos, mpPegasusIntersection->m_InnerVertices) &&
        RAINMan::PointInCross(pos + dir, mpPegasusIntersection->m_InnerVertices))
    {
        rw::math::vpu::Vector3 corner[kINTERSECTION_SIDES];
        memcpy(corner, mpPegasusIntersection->m_InnerVertices, sizeof(corner));

        LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();

        // Which pair of sides the pedestrian walks across: the one whose edge direction is closer to the step.
        const rw::math::vpu::VecFloat alongSide0 = rw::math::vpu::Abs(rw::math::vpu::Dot(rw::math::vpu::Normalize(corner[3] - corner[0]), dir));
        const rw::math::vpu::VecFloat alongSide1 = rw::math::vpu::Abs(rw::math::vpu::Dot(rw::math::vpu::Normalize(corner[1] - corner[0]), dir));

        // The pedestrian may only go while both lights across the walking direction are green.
        if (alongSide1 > alongSide0)
        {
            const TrafficLight &light1 = rainMan.GetTrafficLight(1);
            const TrafficLight &light3 = rainMan.GetTrafficLight(3);
            if (light1.GetCurrentState().lightState == TrafficLight::LIGHTSTATE_RED ||
                light1.GetCurrentState().lightState == TrafficLight::LIGHTSTATE_YELLOW ||
                light3.GetCurrentState().lightState == TrafficLight::LIGHTSTATE_RED ||
                light3.GetCurrentState().lightState == TrafficLight::LIGHTSTATE_YELLOW)
            {
                return false;
            }
        }
        else
        {
            const TrafficLight &light0 = rainMan.GetTrafficLight(0);
            const TrafficLight &light2 = rainMan.GetTrafficLight(2);
            if (light0.GetCurrentState().lightState == TrafficLight::LIGHTSTATE_RED ||
                light0.GetCurrentState().lightState == TrafficLight::LIGHTSTATE_YELLOW ||
                light2.GetCurrentState().lightState == TrafficLight::LIGHTSTATE_RED ||
                light2.GetCurrentState().lightState == TrafficLight::LIGHTSTATE_YELLOW)
            {
                return false;
            }
        }
    }

    return true;
}

/**
  \brief Whether a vehicle may enter the intersection along a passage: its light, its speed, room on the
         destination lane, other vehicles from its lane and the passages crossing its path.
  \param vehicleIndex  The vehicle.
  \param passage       The passage it wants to take.
  \param passageState  Receives how a crossing passage is occupied (CheckIfPassage).
  \param checkLight    Whether the light and the speed limits apply.
  \return              PASSAGE_APPROVED, or what stops the vehicle.
*/
// 0x82B61EB8
Intersection::PassageApproval Intersection::PassageApproved(unsigned int vehicleIndex, Passage *passage, Intersection::PassageState *passageState, bool checkLight)
#line 514
{
    LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();

    Sk8::Vehicle *pVehicle = rainMan.GetVehicle(vehicleIndex);

    XCORE_ASSERT(pVehicle != 0);

    const unsigned int originPin = passage->GetOriginPinIndex();
    const unsigned int originLane = passage->GetOriginLane();
    const int destPin = passage->GetDestPinIndex();
    const int outgoingLaneIndex = passage->GetDestLane();

    Road *pFromRoad = rainMan.GetRoad(mIncomingPins[originPin].GetItemID());
    Road *pToRoad = rainMan.GetRoad(mOutgoingPins[destPin].GetItemID());

    if (pToRoad == NULL || pFromRoad == NULL)
    {
        return PASSAGE_CAPACITY;
    }

    SuperRoad *pFromSuperRoad = rainMan.GetSuperRoad(pFromRoad->GetSuperRoadID());
    SuperRoad *pNextSuperRoad = rainMan.GetSuperRoad(pToRoad->GetSuperRoadID());

    // Distance from the vehicle's front to the end of its road.
    const float distanceToIntersection = pFromSuperRoad->GetLength() - (pVehicle->GetSuperRoadPos() + pVehicle->GetLength() * 0.5f);

    // The outgoing sides of a right turn, a left turn and straight on.
    const int rightPinIndex = (originPin - 1) % kINTERSECTION_SIDES;
    const int leftPinIndex = (originPin + 1) % kINTERSECTION_SIDES;
    const int straightPinIndex = (originPin - 2) % kINTERSECTION_SIDES;

#line 544
    if (kDebugOverrideIntersectionRules)
    {
        return PASSAGE_APPROVED;
    }

    float maxSpeed = passage->GetMaxPassageSpeed();
    float minDistance = pVehicle->GetLength() * 1.5f;

    if (checkLight)
    {
        if (GetLightControlled())
        {
            const TrafficLight::tLightState &lightState = rainMan.GetTrafficLight(originPin).GetCurrentState();
            const float distanceBeforeChange = lightState.stateRemainingTime * pVehicle->GetSpeed();

            // Not green, or the light changes before the vehicle gets in: only turning right is allowed.
            if (lightState.lightState != TrafficLight::LIGHTSTATE_GREEN ||
                distanceToIntersection - pVehicle->GetLength() * 0.5f > distanceBeforeChange)
            {
                if (destPin != rightPinIndex)
                {
                    return PASSAGE_LIGHTSTATE;
                }
            }
        }
        else
        {
            minDistance = pVehicle->GetMinDistanceToIntersections();
            maxSpeed = 0.1f;
        }
    }

#line 581
    if (pVehicle->GetSpeed() > maxSpeed && distanceToIntersection >= minDistance)
    {
        return PASSAGE_SPEED;
    }

    // Room behind the last vehicle on the destination lane.
#line 593
    if (!pNextSuperRoad->IsLaneEmpty(outgoingLaneIndex))
    {
        Sk8::Vehicle *pFrontVehicle = rainMan.GetVehicle(pNextSuperRoad->GetFirstVehicleInLane(outgoingLaneIndex));

#line 599
        XCORE_ASSERT(pFrontVehicle != 0);

        if (pFrontVehicle != NULL)
        {
            const rw::math::vpu::VecFloat frontVehicleRear = pFrontVehicle->GetSpeed() + pFrontVehicle->GetSuperRoadPos() - pFrontVehicle->GetLength() * 0.5f;
            if (pVehicle->GetLength() > frontVehicleRear)
            {
                return PASSAGE_CAPACITY;
            }
        }
    }

    // Another passage from the same lane is in use.
#line 613
    const unsigned int numLanePassages = mIncomingPins[originPin].GetNumLanePassages(originLane);
    for (unsigned int lanePassage = 0; lanePassage < numLanePassages; ++lanePassage)
    {
        const int passageIndex = mIncomingPins[originPin].GetLanePassage(originLane, lanePassage);
        if (&mPassages[passageIndex] != passage && !mPassages[passageIndex].GetVehicleList().empty())
        {
            return PASSAGE_OCCUPIED;
        }
    }

    // The first vehicle of each passage from the same lane, if still in the intersection, must be far enough ahead.
    const unsigned int numSameLanePassages = mIncomingPins[originPin].GetNumLanePassages(originLane);
    for (unsigned int lanePassage = 0; lanePassage < numSameLanePassages; ++lanePassage)
    {
        const int passageIndex = mIncomingPins[originPin].GetLanePassage(originLane, lanePassage);
        if (!mPassages[passageIndex].GetVehicleList().empty())
        {
            const unsigned int frontVehicleIndex = mPassages[passageIndex].GetVehicleList().front();
            if (frontVehicleIndex != vehicleIndex)
            {
                Sk8::Vehicle *pFrontVehicle = rainMan.GetVehicle(frontVehicleIndex);

#line 636
                XCORE_ASSERT(pFrontVehicle != 0);

                if (pFrontVehicle != NULL)
                {
                    const rw::math::vpu::VecFloat frontVehiclePos(pFrontVehicle->GetCurrentRAINItemPos());
                    if (pFrontVehicle->GetCurrentRAINItemType() == pegasus::RIT_INTERSECTION)
                    {
                        const rw::math::vpu::VecFloat gap = distanceToIntersection + (frontVehiclePos - pFrontVehicle->GetLength() * 0.5f);
                        if (pVehicle->GetMinDistanceToFrontVehicles() > gap)
                        {
                            return PASSAGE_CAPACITY;
                        }
                    }
                }
            }
        }
    }

    // Passages crossing this one (lanes into the same road, oncoming and crossing traffic). Vehicles still on their
    // road count only when the intersection has no lights.
#line 664
    const bool doProximityCheck = GetLightControlled() == 0;

    if (destPin == leftPinIndex)
    {
        for (int lane = outgoingLaneIndex; lane >= 0; --lane)
        {
            if (CheckIfPassageToLane(vehicleIndex, rightPinIndex, destPin, lane, passageState, false, 0.0f) ||
                CheckIfPassageToLane(vehicleIndex, straightPinIndex, destPin, lane, passageState, false, 0.0f))
            {
                return PASSAGE_OCCUPIED;
            }
        }

#line 683
        if (CheckIfPassage(vehicleIndex, leftPinIndex, rightPinIndex, passageState, doProximityCheck, distanceToIntersection) ||
            CheckIfPassage(vehicleIndex, leftPinIndex, straightPinIndex, passageState, doProximityCheck, distanceToIntersection) ||
            CheckIfPassage(vehicleIndex, rightPinIndex, originPin, passageState, doProximityCheck, distanceToIntersection) ||
            CheckIfPassage(vehicleIndex, straightPinIndex, originPin, passageState, true, distanceToIntersection) ||
            CheckIfPassage(vehicleIndex, straightPinIndex, rightPinIndex, passageState, true, distanceToIntersection))
        {
            return PASSAGE_OCCUPIED;
        }
    }
    else if (destPin == rightPinIndex)
    {
        for (int lane = outgoingLaneIndex; lane < pNextSuperRoad->GetNumLanes(); ++lane)
        {
            if (CheckIfPassageToLane(vehicleIndex, leftPinIndex, destPin, lane, passageState, false, 0.0f) ||
                CheckIfPassageToLane(vehicleIndex, straightPinIndex, destPin, lane, passageState, false, 0.0f))
            {
                return PASSAGE_OCCUPIED;
            }
        }
    }
    else
    {
#line 702
        for (int lane = outgoingLaneIndex; lane < pNextSuperRoad->GetNumLanes(); ++lane)
        {
            if (CheckIfPassageToLane(vehicleIndex, leftPinIndex, destPin, lane, passageState, false, 0.0f))
            {
                return PASSAGE_OCCUPIED;
            }
        }

#line 711
        for (int lane = outgoingLaneIndex; lane >= 0; --lane)
        {
            if (CheckIfPassageToLane(vehicleIndex, rightPinIndex, destPin, lane, passageState, false, 0.0f))
            {
                return PASSAGE_OCCUPIED;
            }
        }

#line 723
        if (CheckIfPassage(vehicleIndex, straightPinIndex, rightPinIndex, passageState, true, distanceToIntersection) ||
            CheckIfPassage(vehicleIndex, leftPinIndex, rightPinIndex, passageState, doProximityCheck, distanceToIntersection) ||
            CheckIfPassage(vehicleIndex, rightPinIndex, leftPinIndex, passageState, doProximityCheck, distanceToIntersection) ||
            CheckIfPassage(vehicleIndex, rightPinIndex, originPin, passageState, doProximityCheck, distanceToIntersection))
        {
            return PASSAGE_OCCUPIED;
        }
    }

    return PASSAGE_APPROVED;
}

} // namespace RAIN
} // namespace LivingWorld
} // namespace Sk8
