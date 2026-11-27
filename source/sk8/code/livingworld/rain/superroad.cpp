// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::LivingWorld::RAIN::SuperRoad: the roads of a super road and the vehicles registered on its lanes and parking lane.
#include "superroad.h"

#include "road.h"
#include "EASTL/algorithm.h"
#include "EASTL/fixed_vector.h"
#include "EASTL/sort.h"
#include "livingworld/entity/vehicle/vehicle.h"
#include "livingworld/livingworldmanager.h"
#include "rw/math/random.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "sim/sim.h"

namespace Sk8 {
namespace LivingWorld {
namespace RAIN {

// 0x82B5AFD8
bool FindRoadByStartSegmentIndex::operator()(const Road *pRoad, unsigned int startSegmentIndex) const
#line 18
{
    return pRoad->GetSuperRoadStartSegmentIndex() < startSegmentIndex;
}

// 0x82B5AFF8
bool SortRoadsByStartSegmentIndex::operator()(const Road *pRoad1, const Road *pRoad2) const
#line 26
{
    return pRoad1->GetSuperRoadStartSegmentIndex() < pRoad2->GetSuperRoadStartSegmentIndex();
}

// 0x82B5B020
bool CompareRoadLengths::operator()(float distance, const Road *pRoad) const
#line 34
{
    return distance < pRoad->GetAggregateLength();
}

/// Most vehicles one lane (or the parking lane) of a super road holds (PDB constant).
const unsigned int kMaxVehiclesPerRoadLane = 32;

/// Most roads one super road holds (PDB constant).
const unsigned int kMaxRoadsPerSuperRoad = 8;

/**
  \brief Copies the pegasus super road and makes an empty vehicle list and a zero total vehicle length for each
         lane, the parking lane included.
  \param pPegasusSuperRoad  The pegasus super road data.
*/
// 0x82B72050
SuperRoad::SuperRoad(pegasus::tRAINSuperRoad *pPegasusSuperRoad)
    : mPegasusSuperRoad(*pPegasusSuperRoad)
#line 41
{
    unsigned int numLanes = GetNumLanes();
    if (HasParkingLane())
    {
        ++numLanes;
    }

    const IndexList emptyList;
    for (unsigned int lane = 0; lane < numLanes; ++lane)
    {
        mVehicleIndicesOnLanes.push_back(emptyList);
        mVehicleTotalLengthsOnLanes.push_back(rw::math::vpu::VecFloat(0.0f));
    }
}

/// Removes the vehicles (Deinit) and empties the lane lists.
// 0x82B722D0
SuperRoad::~SuperRoad()
#line 59
{
    Deinit();
    mVehicleIndicesOnLanes.clear();
    mVehicleTotalLengthsOnLanes.clear();
}

// 0x82B5B048
void SuperRoad::Init()
#line 68
{
}

/**
  \brief Takes every vehicle off the road network and asks it to be culled (the vehicles of every lane, then of the
         parking lane), then empties the lane and parking lane lists.
*/
// 0x82B70DF0
void SuperRoad::Deinit()
#line 72
{
    RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();

    unsigned int numLanes = GetNumLanes();
    if (HasParkingLane())
    {
        ++numLanes;
    }

    {
        // The vehicles are collected first: taking one off the road network unregisters it from these lists.
        eastl::vector<Vehicle *> vehicles;
        for (unsigned int lane = 0; lane < numLanes; ++lane)
        {
            for (IndexList::iterator it = mVehicleIndicesOnLanes[lane].begin(); it != mVehicleIndicesOnLanes[lane].end(); ++it)
            {
                Vehicle *pVehicle = rainMan.GetVehicle(*it);
#line 94
                XCORE_ASSERT(pVehicle != 0);
                if (pVehicle != NULL)
                {
                    vehicles.push_back(pVehicle);
                }
            }
        }

        for (IndexList::iterator it = mVehicleIndicesOnParkingLane.begin(); it != mVehicleIndicesOnParkingLane.end(); ++it)
        {
            Vehicle *pVehicle = rainMan.GetVehicle(*it);
#line 108
            XCORE_ASSERT(pVehicle != 0);
            if (pVehicle != NULL)
            {
                vehicles.push_back(pVehicle);
            }
        }

        for (eastl::vector<Vehicle *>::iterator it = vehicles.begin(); it != vehicles.end(); ++it)
        {
            Vehicle *pVehicle = *it;
            if (pVehicle != NULL)
            {
                pVehicle->RemoveFromRoadNetwork();
                pVehicle->RequestExplicitCull();
            }
        }
    }

    for (unsigned int lane = 0; lane < numLanes; ++lane)
    {
        mVehicleIndicesOnLanes[lane].clear();
    }
    mVehicleIndicesOnParkingLane.clear();
}

// 0x82B5B050
void SuperRoad::Update(float dT)
#line 139
{
}

/**
  \brief The road of the super road a distance falls on.
  \param distance  Distance from the start of the super road.
  \return          The road, or NULL when the distance is off the super road.
*/
// 0x82B69158
Road *SuperRoad::FindRoadFromDistance(float distance)
#line 143
{
    RoadContainer::iterator it = eastl::upper_bound(mRoads.begin(), mRoads.end(), distance, CompareRoadLengths());
    // The aggregate length is the super road length up to the end of the road.
    Road *pRoad = NULL;
    if (it != mRoads.end() && distance >= (*it)->GetAggregateLength() - (*it)->GetLength())
    {
        pRoad = *it;
    }
    return pRoad;
}

/**
  \brief The transform of a point on the super road.
  \param distance        Distance from the start of the super road.
  \param lane            The lane.
  \param offsetFromLane  Offset from the lane centre.
  \return                The transform (the identity off the super road).
*/
// 0x82B6DDE8
rw::math::vpu::Matrix44Affine SuperRoad::EvaluateRoadPointTransform(float distance, unsigned int lane, float offsetFromLane)
#line 165
{
    PROFILE_FUNCTION();

    Road *pRoad = FindRoadFromDistance(distance);
    rw::math::vpu::Matrix44Affine transform(rw::math::vpu::GetMatrix44Affine_Identity());
    if (pRoad != NULL)
    {
        transform = pRoad->EvaluateTransform(distance - (pRoad->GetAggregateLength() - pRoad->GetLength()), lane, offsetFromLane);
    }
    return transform;
}

/**
  \brief A point on the super road.
  \param distance        Distance from the start of the super road.
  \param lane            The lane.
  \param offsetFromLane  Offset from the lane centre.
  \return                The point (the origin off the super road).
*/
// 0x82B6DF48
rw::math::vpu::Vector3 SuperRoad::EvaluateRoadPointPosition(float distance, unsigned int lane, float offsetFromLane)
#line 182
{
    PROFILE_FUNCTION();

    Road *pRoad = FindRoadFromDistance(distance);
    rw::math::vpu::Vector3 position(0.0f, 0.0f, 0.0f);
    if (pRoad != NULL)
    {
        position = pRoad->EvaluatePosition(distance - (pRoad->GetAggregateLength() - pRoad->GetLength()), lane, offsetFromLane);
    }
    return position;
}

/**
  \brief The tangent of the super road.
  \param distance        Distance from the start of the super road.
  \param lane            The lane.
  \param offsetFromLane  Offset from the lane centre.
  \return                The tangent (the X axis off the super road).
*/
// 0x82B6E058
rw::math::vpu::Vector3 SuperRoad::EvaluateRoadPointTangent(float distance, unsigned int lane, float offsetFromLane)
#line 198
{
    PROFILE_FUNCTION();

    Road *pRoad = FindRoadFromDistance(distance);
    rw::math::vpu::Vector3 tangent(1.0f, 0.0f, 0.0f);
    if (pRoad != NULL)
    {
        tangent = pRoad->EvaluateTangent(distance - (pRoad->GetAggregateLength() - pRoad->GetLength()), lane, offsetFromLane);
    }
    return tangent;
}

/**
  \brief The normal of the super road.
  \param distance        Distance from the start of the super road.
  \param lane            The lane.
  \param offsetFromLane  Offset from the lane centre.
  \return                The normal (the Y axis off the super road).
*/
// 0x82B6E170
rw::math::vpu::Vector3 SuperRoad::EvaluateRoadPointNormal(float distance, unsigned int lane, float offsetFromLane)
#line 214
{
    PROFILE_FUNCTION();

    Road *pRoad = FindRoadFromDistance(distance);
    rw::math::vpu::Vector3 normal(0.0f, 1.0f, 0.0f);
    if (pRoad != NULL)
    {
        normal = pRoad->EvaluateNormal(distance - (pRoad->GetAggregateLength() - pRoad->GetLength()), lane, offsetFromLane);
    }
    return normal;
}

/**
  \brief The binormal of the super road.
  \param distance        Distance from the start of the super road.
  \param lane            The lane.
  \param offsetFromLane  Offset from the lane centre.
  \return                The binormal (the Z axis off the super road).
*/
// 0x82B6E288
rw::math::vpu::Vector3 SuperRoad::EvaluateRoadPointBinormal(float distance, unsigned int lane, float offsetFromLane)
#line 230
{
    PROFILE_FUNCTION();

    Road *pRoad = FindRoadFromDistance(distance);
    rw::math::vpu::Vector3 binormal(0.0f, 0.0f, 1.0f);
    if (pRoad != NULL)
    {
        binormal = pRoad->EvaluateBinormal(distance - (pRoad->GetAggregateLength() - pRoad->GetLength()), lane, offsetFromLane);
    }
    return binormal;
}

/**
  \brief Whether a vehicle fits on a lane at a position: it must be on the road, clear of the rear of the vehicle
         ahead by its speed, and the vehicle behind must be clear of its rear by that vehicle's speed.
  \param roadPos        Position of the vehicle's front along the super road.
  \param toLane         The lane.
  \param vehicleLength  Length of the vehicle.
  \param vehicleSpeed   Speed of the vehicle.
  \param bChangingLane  The vehicle changes lane (toLane must then be another real lane).
  \return               Whether the position is free.
*/
// 0x82B60360
bool SuperRoad::IsGoodToPutVehicleOnPos(float roadPos, unsigned int toLane, float vehicleLength, float vehicleSpeed, bool bChangingLane)
#line 247
{
    if (GetNumLanes() == 0 || roadPos < vehicleLength || roadPos > GetLength() - vehicleLength)
    {
        return false;
    }
    if (bChangingLane && (GetNumLanes() < 2 || toLane >= GetNumLanes()))
    {
        return false;
    }

    RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();

    // The lane's vehicles are sorted by position: find the first one ahead of roadPos and the last one behind it.
    IndexList::iterator frontVehicleIt = mVehicleIndicesOnLanes[toLane].end();
    IndexList::iterator rearVehicleIt = mVehicleIndicesOnLanes[toLane].end();
    for (IndexList::iterator it = mVehicleIndicesOnLanes[toLane].begin(); it != mVehicleIndicesOnLanes[toLane].end(); ++it)
    {
        Vehicle *pVehicle = rainMan.GetVehicle(*it);
#line 272
        XCORE_ASSERT(pVehicle != 0);
        if (pVehicle != NULL)
        {
            if (roadPos < pVehicle->GetSuperRoadPos())
            {
                frontVehicleIt = it;
                break;
            }
            rearVehicleIt = it;
        }
    }

    if (frontVehicleIt != mVehicleIndicesOnLanes[toLane].end())
    {
        Vehicle *frontVehiclePtr = rainMan.GetVehicle(*frontVehicleIt);
#line 292
        XCORE_ASSERT(frontVehiclePtr != 0);
        if (frontVehiclePtr != NULL
            && roadPos + vehicleLength + vehicleSpeed > frontVehiclePtr->GetSuperRoadPos() - frontVehiclePtr->GetLength() * 0.5f)
        {
            return false;
        }
    }

    if (rearVehicleIt != mVehicleIndicesOnLanes[toLane].end())
    {
        Vehicle *rearVehiclePtr = rainMan.GetVehicle(*rearVehicleIt);
#line 307
        XCORE_ASSERT(rearVehiclePtr != 0);
        if (rearVehiclePtr != NULL
            && rearVehiclePtr->GetSuperRoadPos() + rearVehiclePtr->GetLength() + rearVehiclePtr->GetSpeed() > roadPos - vehicleLength * 0.5f)
        {
            return false;
        }
    }

    return true;
}

/**
  \brief A lane next to a lane: the least dense of the lane and its neighbours, or a random neighbour.
  \param lane          The lane.
  \param checkDensity  Pick the least dense lane (else a random neighbour).
  \return              The lane picked (lane itself when it has no neighbour or is the least dense).
*/
// 0x82B711F0
unsigned int SuperRoad::GetNearestMostEmptyLane(unsigned int lane, bool checkDensity)
#line 322
{
    unsigned int bestLane = lane;
    eastl::fixed_vector<unsigned int, 4, false> neighbourLanes;
    if (GetNumLanes() > 1 && lane < GetNumLanes() - 1)
    {
        neighbourLanes.push_back(lane + 1);
    }
    if (lane > 0 && lane <= GetNumLanes() - 1)
    {
        neighbourLanes.push_back(lane - 1);
    }

    if (checkDensity)
    {
        float bestDensity = GetLaneDensity(lane);
        for (unsigned int neighbourIndex = 0; neighbourIndex < neighbourLanes.size(); ++neighbourIndex)
        {
            const float density = GetLaneDensity(neighbourLanes[neighbourIndex]);
            if (density < bestDensity)
            {
                bestLane = neighbourLanes[neighbourIndex];
                bestDensity = density;
            }
        }
    }
    else if (!neighbourLanes.empty())
    {
        return neighbourLanes[rw::math::Random() % neighbourLanes.size()];
    }
    return bestLane;
}

/**
  \brief A free spot on the parking lane for a vehicle: midway in the first gap, walking back from the end of the
         road's parking stretch (its middle half), that is long enough and far enough ahead of the vehicle.
  \param vehicleIndex  The vehicle.
  \return              Distance along the super road of the spot, or -1 when there is none.
*/
// 0x82B60770
float SuperRoad::FindBestParkingSpotDistance(unsigned int vehicleIndex)
#line 370
{
    RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();

    Vehicle *vehiclePtr = rainMan.GetVehicle(vehicleIndex);
#line 376
    XCORE_ASSERT(vehiclePtr != 0);
    if (vehiclePtr == NULL)
    {
        return -1.0f;
    }

    // Vehicles park between a quarter and three quarters of the road.
    const float minDistance = GetLength() * 0.25f;
    float maxDistance = GetLength() * 0.75f;
    if (mVehicleIndicesOnParkingLane.empty())
    {
        return (maxDistance + minDistance) * 0.5f;
    }

    const float speed = vehiclePtr->GetSpeed();
    const float vehicleLength = vehiclePtr->GetLength();
    // The spot must leave room to slow down and pull in ahead of the vehicle.
    const float minSpotDistance = vehicleLength * 1.5f + speed + vehiclePtr->GetSuperRoadPos();

    // Walk the parked vehicles from the far end; maxDistance is the start of the free stretch ahead of the gap.
    PositionList::reverse_iterator positionIt = mVehiclePositionsOnParkingLane.rbegin();
    const IndexList::reverse_iterator indexEnd = mVehicleIndicesOnParkingLane.rend();
    for (IndexList::reverse_iterator indexIt = mVehicleIndicesOnParkingLane.rbegin(); indexIt != indexEnd; ++indexIt, ++positionIt)
    {
        Vehicle *parkedVehiclePtr = rainMan.GetVehicle(*indexIt);
#line 403
        XCORE_ASSERT(parkedVehiclePtr != 0);
        if (parkedVehiclePtr != NULL)
        {
            const float parkedVehicleFront = *positionIt + parkedVehiclePtr->GetLength().GetFloat() * 0.5f;
            if (parkedVehicleFront < maxDistance)
            {
                const float spotDistance = (parkedVehicleFront + maxDistance) * 0.5f;
                if (spotDistance > minSpotDistance && maxDistance - parkedVehicleFront > vehicleLength + 5.0f)
                {
                    return spotDistance;
                }
                maxDistance = parkedVehicleFront - parkedVehiclePtr->GetLength();
            }
        }
    }
    return -1.0f;
}

/**
  \brief The vehicle ahead of a vehicle on a lane.
  \param lane          The lane.
  \param vehicleIndex  The vehicle (registered on the lane).
  \return              The index of the vehicle ahead, 0 when the vehicle is the last one.
*/
// 0x82B60AF0
unsigned int SuperRoad::GetFrontVehicleIndex(unsigned int lane, unsigned int vehicleIndex)
#line 431
{
    if (GetLastVehicleInLane(lane) != vehicleIndex)
    {
        IndexList::iterator it = eastl::find(mVehicleIndicesOnLanes[lane].begin(), mVehicleIndicesOnLanes[lane].end(), vehicleIndex);
        ++it;
        return *it;
    }
    return 0;
}

/**
  \brief The vehicle behind a vehicle on a lane.
  \param lane          The lane.
  \param vehicleIndex  The vehicle (registered on the lane).
  \return              The index of the vehicle behind, 0 when the vehicle is the first one.
*/
// 0x82B60B98
unsigned int SuperRoad::GetRearVehicleIndex(unsigned int lane, unsigned int vehicleIndex)
#line 446
{
    if (GetFirstVehicleInLane(lane) != vehicleIndex)
    {
        IndexList::iterator it = eastl::find(mVehicleIndicesOnLanes[lane].begin(), mVehicleIndicesOnLanes[lane].end(), vehicleIndex);
        --it;
        return *it;
    }
    return 0;
}

/**
  \brief Registers a vehicle on a lane, before the first vehicle ahead of it, and adds its length to the lane's total.
  \param vehicleIndex  The vehicle.
  \param lane          The lane.
  \param distance      Position of the vehicle along the super road.
  \param lengthSpan    Length the vehicle takes on the lane.
*/
// 0x82B6B000
void SuperRoad::RegisterVehicleToLane(unsigned int vehicleIndex, unsigned int lane, float distance, float lengthSpan)
#line 461
{
    XCORE_ASSERT_MSG(mVehicleIndicesOnLanes[lane].size() < kMaxVehiclesPerRoadLane, "Vehicle: %d cannot be registered to SuperRoad: %I64x Lane: %d because of kMaxVehiclesPerRoadLane\n", vehicleIndex, GetID(), lane);

    RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();

    IndexList &laneVehicles = mVehicleIndicesOnLanes[lane];
    IndexList::iterator it = laneVehicles.begin();
    for (; it != laneVehicles.end(); ++it)
    {
        Vehicle *pVehicle = rainMan.GetVehicle(*it);
#line 473
        XCORE_ASSERT(pVehicle != 0);
        if (pVehicle != NULL && distance < pVehicle->GetSuperRoadPos())
        {
            break;
        }
    }
    laneVehicles.insert(it, vehicleIndex);

    mVehicleTotalLengthsOnLanes[lane] += lengthSpan;

#line 487
    XCORE_PRINT("Traffic", "Vehicle: %d is registered to SuperRoad: %I64x Lane: %d\n", vehicleIndex, GetID(), lane);
}

/**
  \brief Unregisters a vehicle from a lane and takes its length off the lane's total.
  \param vehicleIndex  The vehicle.
  \param lane          The lane.
  \param lengthSpan    Length the vehicle took on the lane.
*/
// 0x82B69210
void SuperRoad::UnregisterVehicleFromLane(unsigned int vehicleIndex, unsigned int lane, float lengthSpan)
#line 491
{
    IndexList &laneVehicles = mVehicleIndicesOnLanes[lane];
    for (IndexList::iterator it = laneVehicles.begin(); it != laneVehicles.end(); ++it)
    {
        if (vehicleIndex == *it)
        {
            laneVehicles.erase(it);

            mVehicleTotalLengthsOnLanes[lane] -= lengthSpan;

#line 504
            XCORE_PRINT("Traffic", "Vehicle: %d is unregistered from SuperRoad: %I64x Lane: %d\n", vehicleIndex, GetID(), lane);
            return;
        }
    }
}

/**
  \brief Registers a vehicle on the parking lane, before the first vehicle parked past it, with its position.
  \param vehicleIndex  The vehicle.
  \param distance      Position of the vehicle along the super road.
*/
// 0x82B6B2F8
void SuperRoad::RegisterVehicleToParkingLane(unsigned int vehicleIndex, float distance)
#line 512
{
    XCORE_ASSERT_MSG(mVehicleIndicesOnParkingLane.size() < kMaxVehiclesPerRoadLane, "Vehicle: %d cannot be registered to parking lane on SuperRoad: %I64x because of kMaxVehiclesPerRoadLane\n", vehicleIndex, GetID());

    IndexList::iterator indexIt = mVehicleIndicesOnParkingLane.begin();
    PositionList::iterator positionIt = mVehiclePositionsOnParkingLane.begin();
    for (; indexIt != mVehicleIndicesOnParkingLane.end(); ++indexIt, ++positionIt)
    {
        if (*positionIt > distance)
        {
            break;
        }
    }
    mVehicleIndicesOnParkingLane.insert(indexIt, vehicleIndex);
    mVehiclePositionsOnParkingLane.insert(positionIt, rw::math::vpu::VecFloat(distance));

#line 530
    XCORE_PRINT("Traffic", "Vehicle: %d is registered to parking lane on SuperRoad: %I64x\n", vehicleIndex, GetID());
}

/**
  \brief Unregisters a vehicle from the parking lane with its position.
  \param vehicleIndex  The vehicle.
*/
// 0x82B693B0
void SuperRoad::UnregisterVehicleFromParkingLane(unsigned int vehicleIndex)
#line 534
{
    IndexList::iterator indexIt = mVehicleIndicesOnParkingLane.begin();
    PositionList::iterator positionIt = mVehiclePositionsOnParkingLane.begin();
    for (; indexIt != mVehicleIndicesOnParkingLane.end(); ++indexIt, ++positionIt)
    {
        if (vehicleIndex == *indexIt)
        {
            mVehicleIndicesOnParkingLane.erase(indexIt);
            mVehiclePositionsOnParkingLane.erase(positionIt);

#line 546
            XCORE_PRINT("Traffic", "Vehicle: %d is unregistered from parking lane on SuperRoad: %I64x\n", vehicleIndex, GetID());
            return;
        }
    }
}

/**
  \brief Adds a road and keeps the roads sorted by start segment. Shipped bug, kept: the assert message has a stray
         %d between the two IDs.
  \param pRoad  The road.
*/
// 0x82B707A0
void SuperRoad::AddRoad(Road *pRoad)
#line 555
{
    XCORE_ASSERT_MSG(mRoads.size() < kMaxRoadsPerSuperRoad, "Road: %I64x could not %d be added to the SuperRoad: %I64x because of kMaxRoadsPerSuperRoad\n", pRoad->GetID(), GetID());
    mRoads.push_back(pRoad);
    eastl::sort(mRoads.begin(), mRoads.end(), SortRoadsByStartSegmentIndex());
}

/**
  \brief Removes a road: the vehicles on it (lanes and parking lane) are taken off the road network and culled first.
  \param pRoad  The road.
*/
// 0x82B71430
void SuperRoad::RemoveRoad(Road *pRoad)
#line 563
{
    RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();

    RoadContainer::iterator roadIt = eastl::lower_bound(mRoads.begin(), mRoads.end(), pRoad->GetSuperRoadStartSegmentIndex(), FindRoadByStartSegmentIndex());

    unsigned int numLanes = GetNumLanes();
    if (HasParkingLane())
    {
        ++numLanes;
    }

    if (roadIt != mRoads.end())
    {
        eastl::fixed_vector<Vehicle *, 128, false> vehicles;
        for (unsigned int lane = 0; lane < numLanes; ++lane)
        {
            for (IndexList::iterator it = mVehicleIndicesOnLanes[lane].begin(); it != mVehicleIndicesOnLanes[lane].end(); ++it)
            {
                Vehicle *pVehicle = rainMan.GetVehicle(*it);
#line 592
                XCORE_ASSERT(pVehicle != 0);
                if (pVehicle != NULL && pVehicle->GetCurrentRAINItemID() == pRoad->GetID())
                {
#line 598
                    XCORE_PRINT("Traffic", "Road is about to be removed: %I64x Removing vehicle from road: %d\n", pRoad->GetID(), static_cast<unsigned int>(pVehicle->GetID()));
                    vehicles.push_back(pVehicle);
                }
            }
        }

        for (IndexList::iterator it = mVehicleIndicesOnParkingLane.begin(); it != mVehicleIndicesOnParkingLane.end(); ++it)
        {
            Vehicle *pVehicle = rainMan.GetVehicle(*it);
#line 610
            XCORE_ASSERT(pVehicle != 0);
            if (pVehicle != NULL && pVehicle->GetCurrentRAINItemID() == pRoad->GetID())
            {
#line 616
                XCORE_PRINT("Traffic", "Road is about to be removed: %I64x Removing vehicle from road's parking lane: %d\n", pRoad->GetID(), static_cast<unsigned int>(pVehicle->GetID()));
                vehicles.push_back(pVehicle);
            }
        }

        for (eastl::fixed_vector<Vehicle *, 128, false>::iterator it = vehicles.begin(); it != vehicles.end(); ++it)
        {
            (*it)->RemoveFromRoadNetwork();
            (*it)->RequestExplicitCull();
        }
        vehicles.clear();

        mRoads.erase(roadIt);
        eastl::sort(mRoads.begin(), mRoads.end(), SortRoadsByStartSegmentIndex());
    }
}

} // namespace RAIN
} // namespace LivingWorld
} // namespace Sk8
