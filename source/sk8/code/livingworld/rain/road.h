// (c) Electronic Arts. All Rights Reserved.

/// \file
/// A road of the RAIN road network: its segments, end pins and pedestrian node.

#ifndef LIVINGWORLD_RAIN_ROAD_H
#define LIVINGWORLD_RAIN_ROAD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "irainitem.h"
#include "pedrainnode.h"
#include "pin.h"
#include "segment.h"
#include "EASTL/vector.h"
#include "pegasus/raindata.h"
#include "livingworld/rain/intersection.h"
#line 19

namespace Sk8 {
namespace LivingWorld {
namespace RAIN {

class Intersection;

/// Orders a distance along a road against the arc lengths of its segments (upper_bound over the
/// segments finds the one a distance falls in).
struct CompareSegmentArclengths
{
    bool operator()(float distance, const Segment &segment) const;
};

/// A road of the RAIN road network (224 bytes): the pegasus road data it was built from, its segments
/// in order of arc length, the pins at its origin and destination ends and its pedestrian node.
class Road : public IRAINItem
{
    typedef eastl::vector<Segment,eastl::allocator> SegmentVector;
    pegasus::tRAINRoad *mpPegasusRoad;
    eastl::vector<Segment,eastl::allocator> mSegments;
    Pin mOriginPin;
    Pin mDestPin;
    PedRainNode mPedRainNode;

public:
    Road(pegasus::tRAINRoad *pPegasusRoad);

    virtual ~Road();

    // 0x82B5F708
    virtual Sk8::LivingWorld::eRAINItemType GetType() const
    {
        return eRAINItemType_Road;
    }

    void Init();

    void Deinit();

    void Update(float dT);

    const Segment *FindSegmentFromDistance(float distance) const;

    Segment *FindSegmentFromDistance(float distance);

    float EvaluateWidthDistance(int lane, float offsetFromLane) const;

    rw::math::vpu::Matrix44Affine EvaluateTransform(float distance, int lane, float offsetFromLane);

    rw::math::vpu::Vector3 EvaluatePosition(float distance, int lane, float offsetFromLane);

    rw::math::vpu::Vector3 EvaluateTangent(float distance, int lane, float offsetFromLane);

    rw::math::vpu::Vector3 EvaluateNormal(float distance, int lane, float offsetFromLane);

    rw::math::vpu::Vector3 EvaluateBinormal(float distance, int lane, float offsetFromLane);

    // 0x82AC8680
    Pin &GetOriginPin()
    {
        return mOriginPin;
    }

    // 0x82AC8690
    Pin &GetDestPin()
    {
        return mDestPin;
    }

    Road *GetNextRoad();

    Road *GetPrevRoad();

    Intersection *GetNextIntersection();

    Intersection *GetPrevIntersection();

    // 0x82AC86A0
    unsigned __int64 GetID() const
    {
        return mpPegasusRoad->m_NameID;
    }

    // 0x82B5ABF0
    unsigned int GetNumLanes() const
    {
        return mpPegasusRoad->m_iNumLanes;
    }

    // 0x82AC86B0
    unsigned __int64 GetSuperRoadID() const
    {
        return mpPegasusRoad->m_SuperRoadID;
    }

    // 0x82B5AC00
    unsigned int GetSuperRoadStartSegmentIndex() const
    {
        return mpPegasusRoad->m_iStartSegment;
    }

    void PopulatePedData();

    // 0x82AD6440
    unsigned int GetNumSegments() const
    {
        return mSegments.size();
    }

    // 0x82AD6478
    Segment *GetSegment(int segmentIndex)
    {
        return &mSegments[segmentIndex];
    }

    // 0x82AC86C0
    float GetLength() const
    {
        return mpPegasusRoad->m_fLength;
    }

    // 0x82AC86D0
    float GetAggregateLength() const
    {
        return mpPegasusRoad->m_fAggregateLength;
    }

    // 0x82B5AC10
    float GetWidth() const
    {
        return mpPegasusRoad->m_fWidth;
    }

    // 0x82B20EE0
    float GetSpeedLimit() const
    {
        return mpPegasusRoad->m_fSpeedLimit;
    }

    // 0x82B5AC20
    PedRainNode GetPedRainNode()
    {
        return mPedRainNode;
    }
};

} // namespace RAIN
} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_RAIN_ROAD_H
