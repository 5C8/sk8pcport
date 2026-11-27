// (c) Electronic Arts. All Rights Reserved.
/// \file
/// A RAIN super road: a chain of roads between two intersections, with the vehicles on its lanes.

#ifndef LIVINGWORLD_RAIN_SUPERROAD_H
#define LIVINGWORLD_RAIN_SUPERROAD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "pegasus/raindata.h"
#include "rw/math/vpu/detail/vec_float_operation_inline.h"
#include "packages/EASTL/1.05.01/include/EASTL/vector.h"
#include "packages/EASTL/1.05.01/include/EASTL/list.h"
#line 14

namespace Sk8 {
namespace LivingWorld {
namespace RAIN {

class Road;

/// Predicates over the roads of a super road: by aggregate length (FindRoadFromDistance) and by
/// start segment index.
struct CompareRoadLengths
{
    bool operator()(float distance, const Road *pRoad) const;
};

struct FindRoadByStartSegmentIndex
{
    bool operator()(const Road *pRoad, unsigned int startSegmentIndex) const;
};

struct SortRoadsByStartSegmentIndex
{
    bool operator()(const Road *pRoad1, const Road *pRoad2) const;
};

/// A super road: the pegasus super road data (ids, end intersections, length, lanes, speed limit),
/// its roads, and the vehicles registered on each lane and on the parking lane with their positions
/// and total lengths.
class SuperRoad
{
    typedef eastl::vector<Road *,eastl::allocator> RoadContainer;
    typedef eastl::list<unsigned int,eastl::allocator> IndexList;
    typedef eastl::vector<eastl::list<unsigned int,eastl::allocator>,eastl::allocator> IndexContainer;
    typedef eastl::list<rw::math::vpu::VecFloat,eastl::allocator> PositionList;
    typedef eastl::vector<rw::math::vpu::VecFloat,eastl::allocator> LengthContainer;
    pegasus::tRAINSuperRoad mPegasusSuperRoad;
    eastl::vector<Road *,eastl::allocator> mRoads;
    eastl::list<unsigned int,eastl::allocator> mVehicleIndicesOnParkingLane;
    eastl::vector<eastl::list<unsigned int,eastl::allocator>,eastl::allocator> mVehicleIndicesOnLanes;
    eastl::list<rw::math::vpu::VecFloat,eastl::allocator> mVehiclePositionsOnParkingLane;
    eastl::vector<rw::math::vpu::VecFloat,eastl::allocator> mVehicleTotalLengthsOnLanes;

public:
    SuperRoad(pegasus::tRAINSuperRoad *pPegasusSuperRoad);

    virtual ~SuperRoad();

    void Init();

    void Deinit();

    void Update(float dT);

    Road *FindRoadFromDistance(float distance);

    rw::math::vpu::Matrix44Affine EvaluateRoadPointTransform(float distance, unsigned int lane, float offsetFromLane);

    rw::math::vpu::Vector3 EvaluateRoadPointPosition(float distance, unsigned int lane, float offsetFromLane);

    rw::math::vpu::Vector3 EvaluateRoadPointTangent(float distance, unsigned int lane, float offsetFromLane);

    rw::math::vpu::Vector3 EvaluateRoadPointNormal(float distance, unsigned int lane, float offsetFromLane);

    rw::math::vpu::Vector3 EvaluateRoadPointBinormal(float distance, unsigned int lane, float offsetFromLane);

    bool IsGoodToPutVehicleOnPos(float roadPos, unsigned int toLane, float vehicleLength, float vehicleSpeed, bool bChangingLane);

    const eastl::vector<eastl::list<unsigned int,eastl::allocator>,eastl::allocator> &GetVehicleIndicesOnLanes() const;

    // 0x82AC86E0
    eastl::vector<eastl::list<unsigned int,eastl::allocator>,eastl::allocator> &GetVehicleIndicesOnLanes()
    {
        return mVehicleIndicesOnLanes;
    }

    const eastl::list<unsigned int,eastl::allocator> &GetVehicleIndicesOnParkingLane() const;

    // 0x82AC86F0
    eastl::list<unsigned int,eastl::allocator> &GetVehicleIndicesOnParkingLane()
    {
        return mVehicleIndicesOnParkingLane;
    }

    // 0x82B5CC00
    // Total length of the vehicles on the lane per unit of road length.
    float GetLaneDensity(unsigned int lane) const
    {
        return mVehicleTotalLengthsOnLanes[lane] / GetLength();
    }

    // 0x82B5CCE0
    bool IsLaneEmpty(unsigned int lane) const
    {
        return mVehicleIndicesOnLanes[lane].empty();
    }

    unsigned int GetNearestMostEmptyLane(unsigned int lane, bool checkDensity);

    float FindBestParkingSpotDistance(unsigned int vehicleIndex);

    unsigned int GetFrontVehicleIndex(unsigned int lane, unsigned int vehicleIndex);

    unsigned int GetRearVehicleIndex(unsigned int lane, unsigned int vehicleIndex);

    // 0x82B5CD78
    // Index of the first vehicle registered on the lane, 0 when the lane is empty.
    unsigned int GetFirstVehicleInLane(unsigned int lane) const
    {
        if (mVehicleIndicesOnLanes[lane].empty())
        {
            return 0;
        }
        return mVehicleIndicesOnLanes[lane].front();
    }

    // 0x82B27578
    // Index of the last vehicle registered on the lane, 0 when the lane is empty.
    unsigned int GetLastVehicleInLane(unsigned int lane) const
    {
        if (mVehicleIndicesOnLanes[lane].empty())
        {
            return 0;
        }
        return mVehicleIndicesOnLanes[lane].back();
    }

    void RegisterVehicleToLane(unsigned int vehicleIndex, unsigned int lane, float distance, float lengthSpan);

    void UnregisterVehicleFromLane(unsigned int vehicleIndex, unsigned int lane, float lengthSpan);

    void RegisterVehicleToParkingLane(unsigned int vehicleIndex, float distance);

    void UnregisterVehicleFromParkingLane(unsigned int vehicleIndex);

    void AddRoad(Road *pRoad);

    void RemoveRoad(Road *pRoad);

    // 0x82AD6488
    unsigned int GetNumRoads() const
    {
        return mRoads.size();
    }

    // 0x82AC8700
    unsigned __int64 GetID() const
    {
        return mPegasusSuperRoad.m_NameID;
    }

    // 0x82AC8710
    unsigned int GetNumLanes() const
    {
        return mPegasusSuperRoad.m_uiNumLanes;
    }

    // 0x82B5AE58
    unsigned __int64 GetDestinationIntersectionID() const
    {
        return mPegasusSuperRoad.m_DestinationIntersectionID;
    }

    // 0x82B7AC68
    unsigned int GetDestinationPinIndex() const
    {
        return mPegasusSuperRoad.m_DestinationPinIndex;
    }

    // 0x82B7AC78
    unsigned __int64 GetOriginIntersectionID() const
    {
        return mPegasusSuperRoad.m_OriginIntersectionID;
    }

    unsigned int GetOriginPinIndex() const;

    // 0x82B7AC88
    float GetSpeedLimit() const
    {
        return mPegasusSuperRoad.m_fSpeedLimit;
    }

    // 0x82AC8720
    float GetLength() const
    {
        return mPegasusSuperRoad.m_fLength;
    }

    float GetWidth() const;

    // 0x82B20EF0
    unsigned int HasParkingLane() const
    {
        return mPegasusSuperRoad.m_uiFlags & pegasus::tRAINSuperRoad::eParkingLane;
    }

    // 0x82B5AE68
    float GetParkingLaneWidth() const
    {
        return mPegasusSuperRoad.m_fParkingLaneWidth;
    }

    // 0x82B20F00
    unsigned int IsLaneChangingAllowed() const
    {
        return mPegasusSuperRoad.m_uiFlags & pegasus::tRAINSuperRoad::eLaneChanging;
    }
};

/// What a road ends at: a crosswalk, another road, or nothing.
enum eIRoadTerminatorType
{
    eIRoadTerminatorType_Crosswalk = 0,
    eIRoadTerminatorType_Road = 1,
    eIRoadTerminatorType_NONE = 2,
};

} // namespace RAIN
} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_RAIN_SUPERROAD_H
