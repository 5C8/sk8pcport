// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::LivingWorld::RAIN::Road: segments, pins, pedestrian node, neighbours and positions along a RAIN road.
#include "road.h"

#include "intersection.h"
#include "debug/debugoverlay.h"
#include "livingworld/livingworldmanager.h"
#include "livingworld/rainman.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "sim/sim.h"

namespace Sk8 {
namespace LivingWorld {
namespace RAIN {

#line 16
static cVarBoolRef kDebugDrawRoadSegmentEdges("AI_RAIN", "kDebugDrawRoadSegmentEdges", "Show Road Segment Edges", false, NULL);
static cVarBoolRef kDebugDrawRoadCurves("AI_RAIN", "kDebugDrawRoadCurves", "Show Road Curves", false, NULL);
static cVarBoolRef kDebugDrawRoadTangents("AI_RAIN", "kDebugDrawRoadTangents", "Show Road Tangents", false, NULL);
static cVarBoolRef kDebugDrawRoadNames("AI_RAIN", "kDebugDrawRoadNames", "Show Road Names", false, NULL);

/**
  \brief Whether a distance along the road lies before the end of a segment (upper_bound finds the segment it is in).
*/
// 0x82B5AE90
bool CompareSegmentArclengths::operator()(float distance, const Segment &segment) const
#line 24
{
    return distance < segment.GetAggregateLength();
}

/**
  \brief Wraps a pegasus road: its two end pins and one segment per pegasus segment.
  \param pPegasusRoad  The road (roads are only made from pegasus data).
*/
// 0x82B70540
Road::Road(pegasus::tRAINRoad *pPegasusRoad)
    : mpPegasusRoad(pPegasusRoad)
    , mOriginPin(&pPegasusRoad->m_OriginPin)
    , mDestPin(&pPegasusRoad->m_DestinationPin)
#line 33
{
    XCORE_ASSERT_MSG(mpPegasusRoad != NULL, "Error: Non-pegasus road generation is not allowed");

    for (unsigned int segmentIndex = 0; segmentIndex < mpPegasusRoad->m_iNumSegments; ++segmentIndex)
    {
        mSegments.push_back(Segment(&mpPegasusRoad->m_pSegments[segmentIndex]));
    }
}

// 0x82B5F638
Road::~Road()
#line 44
{
    Deinit();
    mSegments.clear();
}

// 0x82B5AED0
void Road::Init()
#line 52
{
}

/**
  \brief Fills the road's pedestrian node: the road between its two pins, and what each end leads to (another road,
         or the two crosswalks of the intersection corner).
*/
// 0x82B5AED8
void Road::PopulatePedData()
#line 58
{
    mPedRainNode.mType = PedRainNode::eType_Road;
    mPedRainNode.mThisRoad.id = GetID();
    mPedRainNode.mThisRoad.pin0 = mOriginPin.GetItemPinIndex();
    mPedRainNode.mThisRoad.pin1 = mDestPin.GetItemPinIndex();
    mPedRainNode.mReversed = false;

    if (mOriginPin.GetItemType() == pegasus::RIT_ROAD)
    {
        mPedRainNode.mIncomingRoad1.id = mOriginPin.GetItemID();
    }
    else if (mOriginPin.GetItemType() == pegasus::RIT_INTERSECTION)
    {
        mPedRainNode.mPrevCrossWalk1.id = mOriginPin.GetItemID();
        mPedRainNode.mPrevCrossWalk1.pin0 = mOriginPin.GetItemPinIndex();
        mPedRainNode.mPrevCrossWalk2.id = mOriginPin.GetItemID();
        mPedRainNode.mPrevCrossWalk2.pin0 = (mOriginPin.GetItemPinIndex() + 1) % Intersection::kINTERSECTION_SIDES;
    }

    if (mDestPin.GetItemType() == pegasus::RIT_ROAD)
    {
        mPedRainNode.mOutgoingRoad1.id = mDestPin.GetItemID();
    }
    else if (mDestPin.GetItemType() == pegasus::RIT_INTERSECTION)
    {
        mPedRainNode.mNextCrossWalk1.id = mDestPin.GetItemID();
        mPedRainNode.mNextCrossWalk1.pin0 = mDestPin.GetItemPinIndex();
        mPedRainNode.mNextCrossWalk2.id = mDestPin.GetItemID();
        mPedRainNode.mNextCrossWalk2.pin0 = (mDestPin.GetItemPinIndex() - 1) % Intersection::kINTERSECTION_SIDES;
    }
}

/// Invalidates the pins and deinitialises the segments.
// 0x82B5CE28
void Road::Deinit()
#line 106
{
    mOriginPin.Deinit();
    mDestPin.Deinit();

    for (unsigned int segmentIndex = 0; segmentIndex < GetNumSegments(); ++segmentIndex)
    {
        mSegments[segmentIndex].Deinit();
    }
}

/**
  \brief Debug-draws the road as the console variables ask: segment edges, its ends with its name, every other
         segment's start tangent, the segment curves.
  \param dT  Frame time.
*/
// 0x82B5F718
void Road::Update(float dT)
#line 118
{
    Debug::DebugOverlay &debugOverlay = SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> >::Get();

    if (kDebugDrawRoadSegmentEdges)
    {
        debugOverlay.DrawLine3D(mSegments[0].GetCornerPos(0), mSegments[0].GetCornerPos(1), 1, xcore::tRGBA::kBlue, 1);
        for (unsigned int segmentIndex = 0; segmentIndex < GetNumSegments(); ++segmentIndex)
        {
            debugOverlay.DrawLine3D(mSegments[segmentIndex].GetCornerPos(2), mSegments[segmentIndex].GetCornerPos(3), 1, xcore::tRGBA::kBlue, 1);
        }
    }

    if (kDebugDrawRoadNames)
    {
        debugOverlay.DrawLine3D(mSegments[0].GetCornerPos(0), mSegments[0].GetCornerPos(0) + rw::math::vpu::Vector3(0.0f, 5.1f, 0.0f), 1, xcore::tRGBA::kRed, 1);
        debugOverlay.DrawLine3D(mSegments[0].GetCornerPos(0), mSegments[0].GetCornerPos(1), 1, xcore::tRGBA::kRed, 1);
        debugOverlay.DrawText3D(mSegments[0].GetCornerPos(0) + rw::math::vpu::Vector3(0.0f, 5.1f, 0.0f), 100.0f, xcore::tRGBA::kOrange, ">> Begin: %I64x <<", GetID());

        debugOverlay.DrawLine3D(mSegments[GetNumSegments() - 1].GetCornerPos(2), mSegments[GetNumSegments() - 1].GetCornerPos(3), 1, xcore::tRGBA::kRed, 1);
        debugOverlay.DrawLine3D(mSegments[GetNumSegments() - 1].GetCornerPos(3), mSegments[GetNumSegments() - 1].GetCornerPos(3) + rw::math::vpu::Vector3(0.0f, 5.1f, 0.0f), 1,
                                xcore::tRGBA::kRed, 1);
        debugOverlay.DrawText3D(mSegments[GetNumSegments() - 1].GetCornerPos(3) + rw::math::vpu::Vector3(0.0f, 5.1f, 0.0f), 100.0f, xcore::tRGBA::kOrange, ">> End: %I64x <<", GetID());
    }

    if (kDebugDrawRoadTangents)
    {
        for (unsigned int segmentIndex = 0; segmentIndex < GetNumSegments(); segmentIndex += 2)
        {
            debugOverlay.DrawLine3D(mSegments[segmentIndex].GetCornerPos(0), mSegments[segmentIndex].GetCornerPos(0) + mSegments[segmentIndex].GetCornerTangent(0), 1,
                                    xcore::tRGBA::kRed, 1);
        }
    }

    if (kDebugDrawRoadCurves)
    {
        for (unsigned int segmentIndex = 0; segmentIndex < GetNumSegments(); ++segmentIndex)
        {
            mSegments[segmentIndex].Update(dT);
        }
    }
}

/**
  \brief The road the destination pin leads to.
  \return  The road, or NULL (the pin leads to an intersection).
*/
// 0x82B60038
Road *Road::GetNextRoad()
#line 167
{
    LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();

    if (mDestPin.GetItemType() != pegasus::RIT_ROAD)
    {
        return NULL;
    }
    return rainMan.GetRoad(mDestPin.GetItemID());
}

/**
  \brief The road the origin pin comes from.
  \return  The road, or NULL (the pin comes from an intersection).
*/
// 0x82B60100
Road *Road::GetPrevRoad()
#line 188
{
    LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();

    if (mOriginPin.GetItemType() != pegasus::RIT_ROAD)
    {
        return NULL;
    }
    return rainMan.GetRoad(mOriginPin.GetItemID());
}

/**
  \brief The intersection the destination pin leads to.
  \return  The intersection, or NULL (the pin leads to a road).
*/
// 0x82B601C8
Intersection *Road::GetNextIntersection()
#line 208
{
    LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();

    if (mDestPin.GetItemType() != pegasus::RIT_INTERSECTION)
    {
        return NULL;
    }
    return rainMan.GetIntersection(mDestPin.GetItemID());
}

/**
  \brief The intersection the origin pin comes from.
  \return  The intersection, or NULL (the pin comes from a road).
*/
// 0x82B60290
Intersection *Road::GetPrevIntersection()
#line 226
{
    LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();

    if (mOriginPin.GetItemType() != pegasus::RIT_INTERSECTION)
    {
        return NULL;
    }
    return rainMan.GetIntersection(mOriginPin.GetItemID());
}

/**
  \brief The segment a distance along the road falls in.
  \param distance  Distance from the start of the road.
  \return          The segment, or NULL past the end of the road.
*/
// 0x82B68E30
Segment *Road::FindSegmentFromDistance(float distance)
#line 276
{
    Segment *pSegment = NULL;
    SegmentVector::iterator it = eastl::upper_bound(mSegments.begin(), mSegments.end(), distance, CompareSegmentArclengths());
    if (it != mSegments.end())
    {
        pSegment = it;
    }
    return pSegment;
}

/**
  \brief The segment a distance along the road falls in.
  \param distance  Distance from the start of the road.
  \return          The segment, or NULL past the end of the road.
*/
// 0x82B68EB0
const Segment *Road::FindSegmentFromDistance(float distance) const
#line 292
{
    const Segment *pSegment = NULL;
    SegmentVector::const_iterator it = eastl::upper_bound(mSegments.begin(), mSegments.end(), distance, CompareSegmentArclengths());
    if (it != mSegments.end())
    {
        pSegment = it;
    }
    return pSegment;
}

/**
  \brief Position across the road of a point in a lane: lane centres sit at (2 * lane + 1) / (2 * lanes), moved by
         offsetFromLane times the road width.
  \param lane            The lane.
  \param offsetFromLane  Offset from the lane centre.
  \return                Position across the road (0 and 1 are its sides).
*/
// 0x82B5CF00
float Road::EvaluateWidthDistance(int lane, float offsetFromLane) const
#line 308
{
    const rw::math::vpu::VecFloat two(2.0f);
    const rw::math::vpu::VecFloat one(1.0f);

    return (two * rw::math::vpu::VecFloat((float)lane) + one + rw::math::vpu::VecFloat(offsetFromLane) * rw::math::vpu::VecFloat(GetWidth())) /
           (two * rw::math::vpu::VecFloat((float)GetNumLanes()));
}

/**
  \brief The transform of a point on the road.
  \param distance        Distance from the start of the road.
  \param lane            The lane.
  \param offsetFromLane  Offset from the lane centre.
  \return                The transform (the identity past the end of the road).
*/
// 0x82B68F30
rw::math::vpu::Matrix44Affine Road::EvaluateTransform(float distance, int lane, float offsetFromLane)
#line 324
{
    Segment *pSegment = FindSegmentFromDistance(distance);
    if (pSegment != NULL)
    {
        return pSegment->EvaluateTransform(pSegment->EvaluateOnCurveDistance(distance), EvaluateWidthDistance(lane, offsetFromLane));
    }
    return rw::math::vpu::GetMatrix44Affine_Identity();
}

/**
  \brief A point on the road.
  \param distance        Distance from the start of the road.
  \param lane            The lane.
  \param offsetFromLane  Offset from the lane centre.
  \return                The point (the origin past the end of the road).
*/
// 0x82B6AD80
rw::math::vpu::Vector3 Road::EvaluatePosition(float distance, int lane, float offsetFromLane)
#line 340
{
    Segment *pSegment = FindSegmentFromDistance(distance);
    if (pSegment != NULL)
    {
        return pSegment->EvaluatePosition(pSegment->EvaluateOnCurveDistance(distance), EvaluateWidthDistance(lane, offsetFromLane));
    }
    return rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
}

/**
  \brief The tangent of the road (the same in every lane).
  \param distance        Distance from the start of the road.
  \param lane            The lane.
  \param offsetFromLane  Offset from the lane centre.
  \return                The tangent (the X axis past the end of the road).
*/
// 0x82B6AEB8
rw::math::vpu::Vector3 Road::EvaluateTangent(float distance, int lane, float offsetFromLane)
#line 355
{
    Segment *pSegment = FindSegmentFromDistance(distance);
    if (pSegment != NULL)
    {
        return pSegment->EvaluateTangent(pSegment->EvaluateOnCurveDistance(distance), EvaluateWidthDistance(lane, offsetFromLane));
    }
    return rw::math::vpu::Vector3(1.0f, 0.0f, 0.0f);
}

/**
  \brief The normal of the road: its segment's normal.
  \param distance        Distance from the start of the road.
  \param lane            The lane (unused).
  \param offsetFromLane  Offset from the lane centre (unused).
  \return                The normal (the Y axis past the end of the road).
*/
// 0x82B69090
rw::math::vpu::Vector3 Road::EvaluateNormal(float distance, int lane, float offsetFromLane)
#line 372
{
    Segment *pSegment = FindSegmentFromDistance(distance);
    if (pSegment != NULL)
    {
        return pSegment->GetNormal();
    }
    return rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f);
}

/**
  \brief The binormal of the road (across it, scaled to its width).
  \param distance        Distance from the start of the road.
  \param lane            The lane (unused).
  \param offsetFromLane  Offset from the lane centre (unused).
  \return                The binormal (the Z axis past the end of the road).
*/
// 0x82B6DC90
rw::math::vpu::Vector3 Road::EvaluateBinormal(float distance, int lane, float offsetFromLane)
#line 385
{
    PROFILE_FUNCTION();

    Segment *pSegment = FindSegmentFromDistance(distance);
    if (pSegment != NULL)
    {
        const rw::math::vpu::VecFloat onCurveDistance(pSegment->EvaluateOnCurveDistance(distance));
        return pSegment->EvaluateBinormal(onCurveDistance);
    }
    return rw::math::vpu::Vector3(0.0f, 0.0f, 1.0f);
}

} // namespace RAIN
} // namespace LivingWorld
} // namespace Sk8
