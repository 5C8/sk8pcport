// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::LivingWorld::RAIN::PedRainNode: positions, neighbours, navigation targets and debug drawing of a pedestrian
/// RAIN node.
#include "pedrainnode.h"

#include "intersection.h"
#include "road.h"
#include "superroad.h"
#include "debug/debugoverlay.h"
#include "livingworld/livingworldmanager.h"
#include "livingworld/rainman.h"
#include "sim/sim.h"

namespace Sk8 {
namespace LivingWorld {
namespace RAIN {

#line 14
static cVarBoolRef kDebugDrawPedNavDataCurrent("AI_RAIN_NavData", "kDebugDrawPedNavDataCurrent", "Show Intersection Ped Nav Data Current", true, NULL);
static cVarBoolRef kDebugDrawPedNavDataNextRoad1("AI_RAIN_NavData", "kDebugDrawPedNavDataNextRoad1", "Show Intersection Ped Nav Data Next Road1", true, NULL);
static cVarBoolRef kDebugDrawPedNavDataNextRoad2("AI_RAIN_NavData", "kDebugDrawPedNavDataNextRoad2", "Show Intersection Ped Nav Data Next Road2", true, NULL);
static cVarBoolRef kDebugDrawPedNavDataPrevRoad1("AI_RAIN_NavData", "kDebugDrawPedNavDataPrevRoad1", "Show Intersection Ped Nav Data Prev Road1", true, NULL);
static cVarBoolRef kDebugDrawPedNavDataPrevRoad2("AI_RAIN_NavData", "kDebugDrawPedNavDataPrevRoad2", "Show Intersection Ped Nav Data Prev Road2", true, NULL);
static cVarBoolRef kDebugDrawPedNavDataPrevCrosswalk1("AI_RAIN_NavData", "kDebugDrawPedNavDataPrevCrosswalk1", "Show Intersection Ped Nav Data Prev Crosswalk1", true, NULL);
static cVarBoolRef kDebugDrawPedNavDataPrevCrosswalk2("AI_RAIN_NavData", "kDebugDrawPedNavDataPrevCrosswalk2", "Show Intersection Ped Nav Data Prev Crosswalk2", true, NULL);
static cVarBoolRef kDebugDrawPedNavDataNextCrosswalk1("AI_RAIN_NavData", "kDebugDrawPedNavDataNextCrosswalk1", "Show Intersection Ped Nav Data Next Crosswalk1", true, NULL);
static cVarBoolRef kDebugDrawPedNavDataNextCrosswalk2("AI_RAIN_NavData", "kDebugDrawPedNavDataNextCrosswalk2", "Show Intersection Ped Nav Data Next Crosswalk2", true, NULL);

/**
  \brief Whether the crosswalk's intersection or the road of the node exists.
  \return  Whether the node is valid (never for an uninitialised node).
*/
// 0x82B62C70
bool PedRainNode::IsValid() const
#line 25
{
    LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();

    if (mType == eType_Crosswalk)
    {
        return rainMan.GetIntersection(mThisCrossWalk.id) != NULL;
    }
    else if (mType == eType_Road)
    {
        return rainMan.GetRoad(mThisRoad.id) != NULL;
    }
    return false;
}

/**
  \brief Where the node starts: the crosswalk's first corner, or for a road the outer end of its first segment's
         start edge, moved out past the parking lane (and one more metre).
  \return  The position (high above the origin for an invalid node).
*/
// 0x82B62D70
rw::math::vpu::Vector3 PedRainNode::GetStart() const
#line 41
{
    LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();

    if (mType == eType_Crosswalk)
    {
        Intersection *pIntersection = rainMan.GetIntersection(mThisCrossWalk.id);
        if (pIntersection != NULL)
        {
            return pIntersection->GetInnerCornerPos(mThisCrossWalk.pin0);
        }
    }
    else if (mType == eType_Road)
    {
        Road *pRoad = rainMan.GetRoad(mThisRoad.id);
        if (pRoad != NULL)
        {
            const Segment *pSegment = pRoad->GetSegment(0);
            rw::math::vpu::VecFloat sideOffset(0.0f);
            const rw::math::vpu::Vector3 edge = pSegment->GetCornerPos(3) - pSegment->GetCornerPos(2);
            const rw::math::vpu::Vector3 edgeDirection = rw::math::vpu::Normalize(edge);

            SuperRoad *pSuperRoad = rainMan.GetSuperRoad(pRoad->GetSuperRoadID());
            if (pSuperRoad != NULL)
            {
                sideOffset = pSuperRoad->HasParkingLane() ? pSuperRoad->GetParkingLaneWidth() : 0.0f;
                sideOffset += 1.0f;
            }

            return pSegment->GetCornerPos(2) + edge + edgeDirection * sideOffset;
        }
    }

    return rw::math::vpu::Vector3(0.0f, 1000.0f, 0.0f);
}

/**
  \brief Where the node ends: the crosswalk's second corner, or for a road the outer end of its last segment's end
         edge, moved out past the parking lane (and one more metre).
  \return  The position (high above the origin for an invalid node).
*/
// 0x82B63068
rw::math::vpu::Vector3 PedRainNode::GetEnd() const
#line 79
{
    LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();

    if (mType == eType_Crosswalk)
    {
        Intersection *pIntersection = rainMan.GetIntersection(mThisCrossWalk.id);
        if (pIntersection != NULL)
        {
            return pIntersection->GetInnerCornerPos(mThisCrossWalk.pin1);
        }
    }
    else if (mType == eType_Road)
    {
        Road *pRoad = rainMan.GetRoad(mThisRoad.id);
        if (pRoad != NULL)
        {
            const Segment *pSegment = pRoad->GetSegment(pRoad->GetNumSegments() - 1);
            rw::math::vpu::VecFloat sideOffset(0.0f);
            const rw::math::vpu::Vector3 edge = pSegment->GetCornerPos(1) - pSegment->GetCornerPos(0);
            const rw::math::vpu::Vector3 edgeDirection = rw::math::vpu::Normalize(edge);

            SuperRoad *pSuperRoad = rainMan.GetSuperRoad(pRoad->GetSuperRoadID());
            if (pSuperRoad != NULL)
            {
                sideOffset = pSuperRoad->HasParkingLane() ? pSuperRoad->GetParkingLaneWidth() : 0.0f;
                sideOffset += 1.0f;
            }

            return pSegment->GetCornerPos(0) + edge + edgeDirection * sideOffset;
        }
    }

    return rw::math::vpu::Vector3(0.0f, 1000.0f, 0.0f);
}

/**
  \brief The pedestrian node of the first outgoing road.
  \return  Its node (an uninitialised one if it does not exist).
*/
// 0x82B63388
PedRainNode PedRainNode::GetNextRoad1() const
#line 118
{
    Road *pRoad = TheSimulation::Get().GetLivingWorldManager().GetRAINMan().GetRoad(mOutgoingRoad1.id);
    if (pRoad != NULL)
    {
        return pRoad->GetPedRainNode();
    }
    return PedRainNode();
}

/**
  \brief The pedestrian node of the second outgoing road.
  \return  Its node (an uninitialised one if it does not exist).
*/
// 0x82B63508
PedRainNode PedRainNode::GetNextRoad2() const
#line 129
{
    Road *pRoad = TheSimulation::Get().GetLivingWorldManager().GetRAINMan().GetRoad(mOutgoingRoad2.id);
    if (pRoad != NULL)
    {
        return pRoad->GetPedRainNode();
    }
    return PedRainNode();
}

/**
  \brief The pedestrian node of the first incoming road.
  \return  Its node (an uninitialised one if it does not exist).
*/
// 0x82B63688
PedRainNode PedRainNode::GetPrevRoad1() const
#line 140
{
    Road *pRoad = TheSimulation::Get().GetLivingWorldManager().GetRAINMan().GetRoad(mIncomingRoad1.id);
    if (pRoad != NULL)
    {
        return pRoad->GetPedRainNode();
    }
    return PedRainNode();
}

/**
  \brief The pedestrian node of the second incoming road.
  \return  Its node (an uninitialised one if it does not exist).
*/
// 0x82B63808
PedRainNode PedRainNode::GetPrevRoad2() const
#line 151
{
    Road *pRoad = TheSimulation::Get().GetLivingWorldManager().GetRAINMan().GetRoad(mIncomingRoad2.id);
    if (pRoad != NULL)
    {
        return pRoad->GetPedRainNode();
    }
    return PedRainNode();
}

/**
  \brief The pedestrian node of the first next crosswalk.
  \return  Its node (an uninitialised one if it does not exist).
*/
// 0x82B63988
PedRainNode PedRainNode::GetNextCrossWalk1() const
#line 162
{
    Intersection *pIntersection = TheSimulation::Get().GetLivingWorldManager().GetRAINMan().GetIntersection(mNextCrossWalk1.id);
    if (pIntersection != NULL)
    {
        return pIntersection->GetPedRainNode(mNextCrossWalk1.pin0);
    }
    return PedRainNode();
}

/**
  \brief The pedestrian node of the first previous crosswalk.
  \return  Its node (an uninitialised one if it does not exist).
*/
// 0x82B63B48
PedRainNode PedRainNode::GetPrevCrossWalk1() const
#line 173
{
    Intersection *pIntersection = TheSimulation::Get().GetLivingWorldManager().GetRAINMan().GetIntersection(mPrevCrossWalk1.id);
    if (pIntersection != NULL)
    {
        return pIntersection->GetPedRainNode(mPrevCrossWalk1.pin0);
    }
    return PedRainNode();
}

/**
  \brief The pedestrian node of the second next crosswalk.
  \return  Its node (an uninitialised one if it does not exist).
*/
// 0x82B63D08
PedRainNode PedRainNode::GetNextCrossWalk2() const
#line 184
{
    Intersection *pIntersection = TheSimulation::Get().GetLivingWorldManager().GetRAINMan().GetIntersection(mNextCrossWalk2.id);
    if (pIntersection != NULL)
    {
        return pIntersection->GetPedRainNode(mNextCrossWalk2.pin0);
    }
    return PedRainNode();
}

/**
  \brief The pedestrian node of the second previous crosswalk.
  \return  Its node (an uninitialised one if it does not exist).
*/
// 0x82B63EC8
PedRainNode PedRainNode::GetPrevCrossWalk2() const
#line 195
{
    Intersection *pIntersection = TheSimulation::Get().GetLivingWorldManager().GetRAINMan().GetIntersection(mPrevCrossWalk2.id);
    if (pIntersection != NULL)
    {
        return pIntersection->GetPedRainNode(mPrevCrossWalk2.pin0);
    }
    return PedRainNode();
}

/**
  \brief Takes a free navigation target at the crosswalk's start corner.
  \return  The target, or NULL (not a crosswalk, or none free).
*/
// 0x82B64088
Sk8::LivingWorld::tNavTarget *PedRainNode::RequestStartNavTarget()
#line 206
{
    LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();

    if (mType == eType_Crosswalk)
    {
        Intersection *pIntersection = rainMan.GetIntersection(mThisCrossWalk.id);
        if (pIntersection != NULL)
        {
            return pIntersection->GetTargetList(mThisCrossWalk.pin0).RequestTarget();
        }
    }
    return NULL;
}

/**
  \brief Takes a free navigation target at the crosswalk's end corner.
  \return  The target, or NULL (not a crosswalk, or none free).
*/
// 0x82B64170
Sk8::LivingWorld::tNavTarget *PedRainNode::RequestEndNavTarget()
#line 221
{
    LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();

    if (mType == eType_Crosswalk)
    {
        Intersection *pIntersection = rainMan.GetIntersection(mThisCrossWalk.id);
        if (pIntersection != NULL)
        {
            return pIntersection->GetTargetList(mThisCrossWalk.pin1).RequestTarget();
        }
    }
    return NULL;
}

/**
  \brief One navigation target of the crosswalk's start corner.
  \param id  The target.
  \return    The target, or NULL (not a crosswalk).
*/
// 0x82B64258
Sk8::LivingWorld::tNavTarget *PedRainNode::GetStartNavTarget(int id) const
#line 236
{
    LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();

    if (mType == eType_Crosswalk)
    {
        Intersection *pIntersection = rainMan.GetIntersection(mThisCrossWalk.id);
        if (pIntersection != NULL)
        {
            return &pIntersection->GetTargetList(mThisCrossWalk.pin0).GetTarget(id);
        }
    }
    return NULL;
}

/**
  \brief One navigation target of the crosswalk's end corner.
  \param id  The target.
  \return    The target, or NULL (not a crosswalk).
*/
// 0x82B64350
Sk8::LivingWorld::tNavTarget *PedRainNode::GetEndNavTarget(int id) const
#line 251
{
    LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();

    if (mType == eType_Crosswalk)
    {
        Intersection *pIntersection = rainMan.GetIntersection(mThisCrossWalk.id);
        if (pIntersection != NULL)
        {
            return &pIntersection->GetTargetList(mThisCrossWalk.pin1).GetTarget(id);
        }
    }
    return NULL;
}

/**
  \brief Frees a navigation target of the crosswalk's start corner (no longer occupied, no entity).
  \param id  The target.
*/
// 0x82B64448
void PedRainNode::FreeStartNavTarget(int id)
#line 268
{
    LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();

    if (mType == eType_Crosswalk)
    {
        Intersection *pIntersection = rainMan.GetIntersection(mThisCrossWalk.id);
        if (pIntersection != NULL)
        {
            pIntersection->GetTargetList(mThisCrossWalk.pin0).GetTarget(id).mbOccupied = false;
            pIntersection->GetTargetList(mThisCrossWalk.pin0).GetTarget(id).mEntityId = 0;
        }
    }
}

/**
  \brief Frees a navigation target of the crosswalk's end corner (no longer occupied, no entity).
  \param id  The target.
*/
// 0x82B64558
void PedRainNode::FreeEndNavTarget(int id)
#line 283
{
    LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();

    if (mType == eType_Crosswalk)
    {
        Intersection *pIntersection = rainMan.GetIntersection(mThisCrossWalk.id);
        if (pIntersection != NULL)
        {
            pIntersection->GetTargetList(mThisCrossWalk.pin1).GetTarget(id).mbOccupied = false;
            pIntersection->GetTargetList(mThisCrossWalk.pin1).GetTarget(id).mEntityId = 0;
        }
    }
}

/**
  \brief Where the first next crosswalk starts (one of its intersection's inner corners).
  \return  The position (high above the origin if the intersection does not exist).
*/
// 0x82B64668
rw::math::vpu::Vector3 PedRainNode::GetNextCrosswalk1Start() const
#line 298
{
    Intersection *pIntersection = TheSimulation::Get().GetLivingWorldManager().GetRAINMan().GetIntersection(mNextCrossWalk1.id);
    if (pIntersection != NULL)
    {
        return pIntersection->GetInnerCornerPos(mNextCrossWalk1.pin0);
    }
    return rw::math::vpu::Vector3(0.0f, 1000.0f, 0.0f);
}

/**
  \brief Where the first next crosswalk ends (one of its intersection's inner corners).
  \return  The position (high above the origin if the intersection does not exist).
*/
// 0x82B64790
rw::math::vpu::Vector3 PedRainNode::GetNextCrosswalk1End() const
#line 309
{
    Intersection *pIntersection = TheSimulation::Get().GetLivingWorldManager().GetRAINMan().GetIntersection(mNextCrossWalk1.id);
    if (pIntersection != NULL)
    {
        return pIntersection->GetInnerCornerPos(mNextCrossWalk1.pin1);
    }
    return rw::math::vpu::Vector3(0.0f, 1000.0f, 0.0f);
}

/**
  \brief Where the first previous crosswalk starts (one of its intersection's inner corners).
  \return  The position (high above the origin if the intersection does not exist).
*/
// 0x82B648B8
rw::math::vpu::Vector3 PedRainNode::GetPrevCrosswalk1Start() const
#line 320
{
    Intersection *pIntersection = TheSimulation::Get().GetLivingWorldManager().GetRAINMan().GetIntersection(mPrevCrossWalk1.id);
    if (pIntersection != NULL)
    {
        return pIntersection->GetInnerCornerPos(mPrevCrossWalk1.pin0);
    }
    return rw::math::vpu::Vector3(0.0f, 1000.0f, 0.0f);
}

/**
  \brief Where the first previous crosswalk ends (one of its intersection's inner corners).
  \return  The position (high above the origin if the intersection does not exist).
*/
// 0x82B649E0
rw::math::vpu::Vector3 PedRainNode::GetPrevCrosswalk1End() const
#line 332
{
    Intersection *pIntersection = TheSimulation::Get().GetLivingWorldManager().GetRAINMan().GetIntersection(mPrevCrossWalk1.id);
    if (pIntersection != NULL)
    {
        return pIntersection->GetInnerCornerPos(mPrevCrossWalk1.pin1);
    }
    return rw::math::vpu::Vector3(0.0f, 1000.0f, 0.0f);
}

/**
  \brief Where the second next crosswalk starts (one of its intersection's inner corners).
  \return  The position (high above the origin if the intersection does not exist).
*/
// 0x82B64B08
rw::math::vpu::Vector3 PedRainNode::GetNextCrosswalk2Start() const
#line 343
{
    Intersection *pIntersection = TheSimulation::Get().GetLivingWorldManager().GetRAINMan().GetIntersection(mNextCrossWalk2.id);
    if (pIntersection != NULL)
    {
        return pIntersection->GetInnerCornerPos(mNextCrossWalk2.pin0);
    }
    return rw::math::vpu::Vector3(0.0f, 1000.0f, 0.0f);
}

/**
  \brief Where the second next crosswalk ends (one of its intersection's inner corners).
  \return  The position (high above the origin if the intersection does not exist).
*/
// 0x82B64C30
rw::math::vpu::Vector3 PedRainNode::GetNextCrosswalk2End() const
#line 354
{
    Intersection *pIntersection = TheSimulation::Get().GetLivingWorldManager().GetRAINMan().GetIntersection(mNextCrossWalk2.id);
    if (pIntersection != NULL)
    {
        return pIntersection->GetInnerCornerPos(mNextCrossWalk2.pin1);
    }
    return rw::math::vpu::Vector3(0.0f, 1000.0f, 0.0f);
}

/**
  \brief Where the second previous crosswalk starts (one of its intersection's inner corners).
  \return  The position (high above the origin if the intersection does not exist).
*/
// 0x82B64D58
rw::math::vpu::Vector3 PedRainNode::GetPrevCrosswalk2Start() const
#line 365
{
    Intersection *pIntersection = TheSimulation::Get().GetLivingWorldManager().GetRAINMan().GetIntersection(mPrevCrossWalk2.id);
    if (pIntersection != NULL)
    {
        return pIntersection->GetInnerCornerPos(mPrevCrossWalk2.pin0);
    }
    return rw::math::vpu::Vector3(0.0f, 1000.0f, 0.0f);
}

/**
  \brief Where the second previous crosswalk ends (one of its intersection's inner corners).
  \return  The position (high above the origin if the intersection does not exist).
*/
// 0x82B64E80
rw::math::vpu::Vector3 PedRainNode::GetPrevCrosswalk2End() const
#line 377
{
    Intersection *pIntersection = TheSimulation::Get().GetLivingWorldManager().GetRAINMan().GetIntersection(mPrevCrossWalk2.id);
    if (pIntersection != NULL)
    {
        return pIntersection->GetInnerCornerPos(mPrevCrossWalk2.pin1);
    }
    return rw::math::vpu::Vector3(0.0f, 1000.0f, 0.0f);
}

/**
  \brief Where the first outgoing road starts: corner 3 of its first segment.
  \return  The position (high above the origin if the road does not exist).
*/
// 0x82B64FA8
rw::math::vpu::Vector3 PedRainNode::GetNextRoad1Start() const
#line 388
{
    Road *pRoad = TheSimulation::Get().GetLivingWorldManager().GetRAINMan().GetRoad(mOutgoingRoad1.id);
    if (pRoad != NULL)
    {
        return pRoad->GetSegment(0)->GetCornerPos(3);
    }
    return rw::math::vpu::Vector3(0.0f, 1000.0f, 0.0f);
}

/**
  \brief Where the first incoming road starts: corner 3 of its first segment.
  \return  The position (high above the origin if the road does not exist).
*/
// 0x82B650E0
rw::math::vpu::Vector3 PedRainNode::GetPrevRoad1Start() const
#line 399
{
    Road *pRoad = TheSimulation::Get().GetLivingWorldManager().GetRAINMan().GetRoad(mIncomingRoad1.id);
    if (pRoad != NULL)
    {
        return pRoad->GetSegment(0)->GetCornerPos(3);
    }
    return rw::math::vpu::Vector3(0.0f, 1000.0f, 0.0f);
}

/**
  \brief Where the second outgoing road starts: corner 3 of its first segment.
  \return  The position (high above the origin if the road does not exist).
*/
// 0x82B65218
rw::math::vpu::Vector3 PedRainNode::GetNextRoad2Start() const
#line 411
{
    Road *pRoad = TheSimulation::Get().GetLivingWorldManager().GetRAINMan().GetRoad(mOutgoingRoad2.id);
    if (pRoad != NULL)
    {
        return pRoad->GetSegment(0)->GetCornerPos(3);
    }
    return rw::math::vpu::Vector3(0.0f, 1000.0f, 0.0f);
}

/**
  \brief Where the second incoming road starts: corner 3 of its first segment.
  \return  The position (high above the origin if the road does not exist).
*/
// 0x82B65350
rw::math::vpu::Vector3 PedRainNode::GetPrevRoad2Start() const
#line 423
{
    Road *pRoad = TheSimulation::Get().GetLivingWorldManager().GetRAINMan().GetRoad(mIncomingRoad2.id);
    if (pRoad != NULL)
    {
        return pRoad->GetSegment(0)->GetCornerPos(3);
    }
    return rw::math::vpu::Vector3(0.0f, 1000.0f, 0.0f);
}

/**
  \brief Where the first outgoing road ends: corner 3 of its last segment.
  \return  The position (high above the origin if the road does not exist).
*/
// 0x82B65488
rw::math::vpu::Vector3 PedRainNode::GetNextRoad1End() const
#line 434
{
    Road *pRoad = TheSimulation::Get().GetLivingWorldManager().GetRAINMan().GetRoad(mOutgoingRoad1.id);
    if (pRoad != NULL)
    {
        return pRoad->GetSegment(pRoad->GetNumSegments() - 1)->GetCornerPos(3);
    }
    return rw::math::vpu::Vector3(0.0f, 1000.0f, 0.0f);
}

/**
  \brief Where the first incoming road ends: corner 3 of its last segment.
  \return  The position (high above the origin if the road does not exist).
*/
// 0x82B655E8
rw::math::vpu::Vector3 PedRainNode::GetPrevRoad1End() const
#line 444
{
    Road *pRoad = TheSimulation::Get().GetLivingWorldManager().GetRAINMan().GetRoad(mIncomingRoad1.id);
    if (pRoad != NULL)
    {
        return pRoad->GetSegment(pRoad->GetNumSegments() - 1)->GetCornerPos(3);
    }
    return rw::math::vpu::Vector3(0.0f, 1000.0f, 0.0f);
}

/**
  \brief Where the second outgoing road ends: corner 3 of its last segment.
  \return  The position (high above the origin if the road does not exist).
*/
// 0x82B65748
rw::math::vpu::Vector3 PedRainNode::GetNextRoad2End() const
#line 454
{
    Road *pRoad = TheSimulation::Get().GetLivingWorldManager().GetRAINMan().GetRoad(mOutgoingRoad2.id);
    if (pRoad != NULL)
    {
        return pRoad->GetSegment(pRoad->GetNumSegments() - 1)->GetCornerPos(3);
    }
    return rw::math::vpu::Vector3(0.0f, 1000.0f, 0.0f);
}

/**
  \brief Where the second incoming road ends: corner 3 of its last segment.
  \return  The position (high above the origin if the road does not exist).
*/
// 0x82B658A8
rw::math::vpu::Vector3 PedRainNode::GetPrevRoad2End() const
#line 464
{
    Road *pRoad = TheSimulation::Get().GetLivingWorldManager().GetRAINMan().GetRoad(mIncomingRoad2.id);
    if (pRoad != NULL)
    {
        return pRoad->GetSegment(pRoad->GetNumSegments() - 1)->GetCornerPos(3);
    }
    return rw::math::vpu::Vector3(0.0f, 1000.0f, 0.0f);
}

/**
  \brief Whether the first outgoing road and its super road exist.
*/
// 0x82B65A08
bool PedRainNode::NextRoad1IsValid() const
#line 475
{
    LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();

    Road *pRoad = rainMan.GetRoad(mOutgoingRoad1.id);
    bool isValid = false;
    if (pRoad != NULL)
    {
        isValid = rainMan.GetSuperRoad(pRoad->GetSuperRoadID()) != NULL;
    }
    return isValid;
}

/**
  \brief Whether the second outgoing road and its super road exist.
*/
// 0x82B65AF0
bool PedRainNode::NextRoad2IsValid() const
#line 491
{
    LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();

    Road *pRoad = rainMan.GetRoad(mOutgoingRoad2.id);
    bool isValid = false;
    if (pRoad != NULL)
    {
        isValid = rainMan.GetSuperRoad(pRoad->GetSuperRoadID()) != NULL;
    }
    return isValid;
}

/**
  \brief Whether the first incoming road and its super road exist.
*/
// 0x82B65BD8
bool PedRainNode::PrevRoad1IsValid() const
#line 506
{
    LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();

    Road *pRoad = rainMan.GetRoad(mIncomingRoad1.id);
    bool isValid = false;
    if (pRoad != NULL)
    {
        isValid = rainMan.GetSuperRoad(pRoad->GetSuperRoadID()) != NULL;
    }
    return isValid;
}

/**
  \brief Whether the second incoming road and its super road exist.
*/
// 0x82B65CC0
bool PedRainNode::PrevRoad2IsValid() const
#line 521
{
    LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();

    Road *pRoad = rainMan.GetRoad(mIncomingRoad2.id);
    bool isValid = false;
    if (pRoad != NULL)
    {
        isValid = rainMan.GetSuperRoad(pRoad->GetSuperRoadID()) != NULL;
    }
    return isValid;
}

/// Whether the intersection of the first next crosswalk exists.
// 0x82B65DA8
bool PedRainNode::NextCrossWalk1IsValid() const
#line 537
{
    return TheSimulation::Get().GetLivingWorldManager().GetRAINMan().GetIntersection(mNextCrossWalk1.id) != NULL;
}

/// Whether the intersection of the first previous crosswalk exists.
// 0x82B65E60
bool PedRainNode::PrevCrossWalk1IsValid() const
#line 545
{
    return TheSimulation::Get().GetLivingWorldManager().GetRAINMan().GetIntersection(mPrevCrossWalk1.id) != NULL;
}

/// Whether the intersection of the second next crosswalk exists.
// 0x82B65F18
bool PedRainNode::NextCrossWalk2IsValid() const
#line 552
{
    return TheSimulation::Get().GetLivingWorldManager().GetRAINMan().GetIntersection(mNextCrossWalk2.id) != NULL;
}

/// Whether the intersection of the second previous crosswalk exists.
// 0x82B65FD0
bool PedRainNode::PrevCrossWalk2IsValid() const
#line 560
{
    return TheSimulation::Get().GetLivingWorldManager().GetRAINMan().GetIntersection(mPrevCrossWalk2.id) != NULL;
}

/**
  \brief Debug-draws the node (its start to end, green then red) and, as the console variables ask, each valid
         neighbouring crosswalk (orange then purple; next ones linked to this end in yellow) and road (with a line from
         this node).
*/
// 0x82B66088
void PedRainNode::DebugDraw() const
#line 567
{
    Debug::DebugOverlay &debugOverlay = SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> >::Get();

    const rw::math::vpu::Vector3 thisstart = GetStart() + rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f);
    const rw::math::vpu::Vector3 thisend = GetEnd() + rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f);

    if (kDebugDrawPedNavDataCurrent)
    {
        const rw::math::vpu::Vector3 mid = thisstart + rw::math::vpu::Normalize(thisend - thisstart) * rw::math::vpu::Magnitude(thisend - thisstart) * 0.5f +
                                           rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f);

        debugOverlay.DrawLine3D(thisstart, mid, 1, xcore::tRGBA::kGreen, 1);
        debugOverlay.DrawLine3D(mid, thisend, 1, xcore::tRGBA::kRed, 1);
    }

    // Next crosswalks, linked to this end.
    if (kDebugDrawPedNavDataNextCrosswalk1 && NextCrossWalk1IsValid())
    {
        const rw::math::vpu::Vector3 start = GetNextCrosswalk1Start() + rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f);
        const rw::math::vpu::Vector3 end = GetNextCrosswalk1End() + rw::math::vpu::Vector3(0.0f, 4.0f, 0.0f);
        const rw::math::vpu::Vector3 mid = start + rw::math::vpu::Normalize(end - start) * rw::math::vpu::Magnitude(end - start) * 0.5f +
                                           rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f);

        debugOverlay.DrawLine3D(start, mid, 1, xcore::tRGBA::kOrange, 1);
        debugOverlay.DrawLine3D(mid, end, 1, xcore::tRGBA::kPurple, 1);
        debugOverlay.DrawLine3D(thisend, start, 1, xcore::tRGBA::kYellow, 1);
    }

    // Previous crosswalks.
    if (kDebugDrawPedNavDataPrevCrosswalk1 && PrevCrossWalk1IsValid())
    {
        const rw::math::vpu::Vector3 start = GetPrevCrosswalk1Start() + rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f);
        const rw::math::vpu::Vector3 end = GetPrevCrosswalk1End() + rw::math::vpu::Vector3(0.0f, 4.0f, 0.0f);
        const rw::math::vpu::Vector3 mid = start + rw::math::vpu::Normalize(end - start) * rw::math::vpu::Magnitude(end - start) * 0.5f +
                                           rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f);

        debugOverlay.DrawLine3D(start, mid, 1, xcore::tRGBA::kOrange, 1);
        debugOverlay.DrawLine3D(mid, end, 1, xcore::tRGBA::kPurple, 1);
    }

    // Next crosswalks, linked to this end.
    if (kDebugDrawPedNavDataNextCrosswalk2 && NextCrossWalk2IsValid())
    {
        const rw::math::vpu::Vector3 start = GetNextCrosswalk2Start() + rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f);
        const rw::math::vpu::Vector3 end = GetNextCrosswalk2End() + rw::math::vpu::Vector3(0.0f, 4.0f, 0.0f);
        const rw::math::vpu::Vector3 mid = start + rw::math::vpu::Normalize(end - start) * rw::math::vpu::Magnitude(end - start) * 0.5f +
                                           rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f);

        debugOverlay.DrawLine3D(start, mid, 1, xcore::tRGBA::kOrange, 1);
        debugOverlay.DrawLine3D(mid, end, 1, xcore::tRGBA::kPurple, 1);
        debugOverlay.DrawLine3D(thisend, start, 1, xcore::tRGBA::kYellow, 1);
    }

    // Previous crosswalks.
    if (kDebugDrawPedNavDataPrevCrosswalk2 && PrevCrossWalk2IsValid())
    {
        const rw::math::vpu::Vector3 start = GetPrevCrosswalk2Start() + rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f);
        const rw::math::vpu::Vector3 end = GetPrevCrosswalk2End() + rw::math::vpu::Vector3(0.0f, 4.0f, 0.0f);
        const rw::math::vpu::Vector3 mid = start + rw::math::vpu::Normalize(end - start) * rw::math::vpu::Magnitude(end - start) * 0.5f +
                                           rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f);

        debugOverlay.DrawLine3D(start, mid, 1, xcore::tRGBA::kOrange, 1);
        debugOverlay.DrawLine3D(mid, end, 1, xcore::tRGBA::kPurple, 1);
    }

    // Outgoing roads, linked to this start.
    if (kDebugDrawPedNavDataNextRoad1 && NextRoad1IsValid())
    {
        const rw::math::vpu::Vector3 start = GetNextRoad1Start() + rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f);
        const rw::math::vpu::Vector3 end = GetNextRoad1End() + rw::math::vpu::Vector3(0.0f, 4.0f, 0.0f);
        const rw::math::vpu::Vector3 mid = start + rw::math::vpu::Normalize(end - start) * rw::math::vpu::Magnitude(end - start) * 0.5f +
                                           rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f);

        debugOverlay.DrawLine3D(thisstart, start, 1, xcore::tRGBA::kGreen, 1);
        debugOverlay.DrawLine3D(start, mid, 1, xcore::tRGBA::kGreen, 1);
        debugOverlay.DrawLine3D(mid, end, 1, xcore::tRGBA::kGreen, 1);
    }

    // Outgoing roads, linked to this start.
    if (kDebugDrawPedNavDataNextRoad2 && NextRoad2IsValid())
    {
        const rw::math::vpu::Vector3 start = GetNextRoad2Start() + rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f);
        const rw::math::vpu::Vector3 end = GetNextRoad2End() + rw::math::vpu::Vector3(0.0f, 4.0f, 0.0f);
        const rw::math::vpu::Vector3 mid = start + rw::math::vpu::Normalize(end - start) * rw::math::vpu::Magnitude(end - start) * 0.5f +
                                           rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f);

        debugOverlay.DrawLine3D(thisstart, start, 1, xcore::tRGBA::kYellow, 1);
        debugOverlay.DrawLine3D(start, mid, 1, xcore::tRGBA::kRed, 1);
        debugOverlay.DrawLine3D(mid, end, 1, xcore::tRGBA::kRed, 1);
    }

    // Incoming roads: the first one linked from this end.
    if (kDebugDrawPedNavDataPrevRoad1 && PrevRoad1IsValid())
    {
        const rw::math::vpu::Vector3 start = GetPrevRoad1Start() + rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f);
        const rw::math::vpu::Vector3 end = GetPrevRoad1End() + rw::math::vpu::Vector3(0.0f, 4.0f, 0.0f);
        const rw::math::vpu::Vector3 mid = start + rw::math::vpu::Normalize(end - start) * rw::math::vpu::Magnitude(end - start) * 0.5f +
                                           rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f);

        debugOverlay.DrawLine3D(thisend, end, 1, xcore::tRGBA::kPurple, 1);
        debugOverlay.DrawLine3D(start, mid, 1, xcore::tRGBA::kPurple, 1);
        debugOverlay.DrawLine3D(mid, end, 1, xcore::tRGBA::kPurple, 1);
    }

    // Incoming roads: the second one linked to this start.
    if (kDebugDrawPedNavDataPrevRoad2 && PrevRoad2IsValid())
    {
        const rw::math::vpu::Vector3 start = GetPrevRoad2Start() + rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f);
        const rw::math::vpu::Vector3 end = GetPrevRoad2End() + rw::math::vpu::Vector3(0.0f, 4.0f, 0.0f);
        const rw::math::vpu::Vector3 mid = start + rw::math::vpu::Normalize(end - start) * rw::math::vpu::Magnitude(end - start) * 0.5f +
                                           rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f);

        debugOverlay.DrawLine3D(thisstart, start, 1, xcore::tRGBA::kBlue, 1);
        debugOverlay.DrawLine3D(start, mid, 1, xcore::tRGBA::kBlue, 1);
        debugOverlay.DrawLine3D(mid, end, 1, xcore::tRGBA::kBlue, 1);
    }
}

} // namespace RAIN
} // namespace LivingWorld
} // namespace Sk8
