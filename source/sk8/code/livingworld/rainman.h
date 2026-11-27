// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The living world road network (RAIN): intersections, roads, traffic lights and their memory.

#ifndef LIVINGWORLD_RAINMAN_H
#define LIVINGWORLD_RAINMAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/fixed_hash_map.h"
#include "assman/assetid.h"
#include "generated/attribsys/classes/debugmanager.h"
#include "generated/attribsys/classes/livingworld.h"
#include "livingworld/datatypes.h"
#include "livingworld/rain/trafficlight.h"
#include "scaffold/core/memory/memcategories.h"
#include "util/kdtree.h"
#include "util/memstore.h"
#include "livingworld/populationcriteria.h"
namespace Sk8 {
namespace Debug {

class DebugOverlay;

} // namespace Debug

namespace LivingWorld {
namespace RAIN {

class Intersection;
class Road;
class SuperRoad;

} // namespace RAIN

struct tEntityLivingWorldID;

} // namespace LivingWorld

class Pedestrian;
class Vehicle;

} // namespace Sk8

namespace xcore {

class MemCategoryID;

} // namespace xcore

namespace pegasus {

struct tRAINData;

} // namespace pegasus

namespace Sk8 {
namespace LivingWorld {

/// The road network's memory: one fixed-size block pool (MemStore) per kind of RAIN item.
struct RAINMemory
{
    /// The block pools, one per kind of item.
    enum eRAINMemStore
    {
        eRAINMemStore_Intersections = 0,
        eRAINMemStore_Roads = 1,
        eRAINMemStore_SuperRoads = 2,
        eRAINMemStore_ItemPoints = 3,
        eRAINMemStore_NUMDATASTORES = 4,
    };

private:
    Sk8::MemStore mMemStore[4];

public:
    // 0x82AC8840
    char *RequestBlock(RAINMemory::eRAINMemStore mem)
    {
        return mMemStore[mem].RequestBlock();
    }

    // 0x82AC8860
    void FreeBlock(RAINMemory::eRAINMemStore mem, void *ptr)
    {
        mMemStore[mem].FreeBlock(ptr);
    }

    // 0x82AC8888
    void Init(RAINMemory::eRAINMemStore mem, unsigned int maxMemberSize, unsigned int maxMemberCount, const char *debug_name)
    {
        mMemStore[mem].Init(maxMemberSize, maxMemberCount, kMemCategory_LivingWorld, debug_name);
    }

    // 0x82AC88D0
    void Reset(RAINMemory::eRAINMemStore mem)
    {
        mMemStore[mem].Reset();
    }

    // 0x82AC88F0
    void DeInit(RAINMemory::eRAINMemStore mem)
    {
        mMemStore[mem].DeInit();
    }

    void MemoryStatistics(Sk8::Debug::DebugOverlay &);
};

/// The road network manager: loads the RAIN chunks (pegasus tRAINData assets), keeps their
/// intersections, roads and super roads, KD trees of their points for nearest-item queries, the
/// traffic lights and the vehicle vision checking points on the network.
class RAINMan
{
    typedef Sk8::util::tListProxy<tRAINItemData> proxy_t;
    typedef KDTree<Sk8::util::tListProxy<tRAINItemData>,rw::math::vpu::Vector2,2> kdtree_t;
    typedef KDObject<Sk8::util::tListProxy<tRAINItemData>,rw::math::vpu::Vector2,2> kdobject_t;
    typedef KDObjDist<Sk8::util::tListProxy<tRAINItemData> > kdobjectdistance_t;
    typedef eastl::vector<tVehicleVisionCheckingPoint,eastl::allocator> VehicleVisionCheckingPointContainer_t;
    RAIN::TrafficLight mTrafficLights[4];
    rw::math::vpu::Vector2 mRAINDataOffset;
    rw::math::vpu::Vector2 mRAINDataWidth;
    RAINMemory *mpMemory;
    eastl::hash_map<assman::cAssetID,pegasus::tRAINData *,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,eastl::allocator,0> mRAINChunks;
    eastl::hash_map<assman::cAssetID,pegasus::tRAINData *,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,eastl::allocator,0> mRAINChunksPendingForKDTree;
    eastl::fixed_hash_map<unsigned __int64,RAIN::Intersection *,72,73,1,eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,0,eastl::allocator> mIntersections;
    eastl::fixed_hash_map<unsigned __int64,RAIN::Road *,144,145,1,eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,0,eastl::allocator> mRoads;
    eastl::fixed_hash_map<unsigned __int64,RAIN::SuperRoad *,144,145,1,eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,0,eastl::allocator> mSuperRoads;
    KDTree<Sk8::util::tListProxy<tRAINItemData>,rw::math::vpu::Vector2,2> mIntersectionPoints;
    KDTree<Sk8::util::tListProxy<tRAINItemData>,rw::math::vpu::Vector2,2> mRoadPoints;
    eastl::vector<tVehicleVisionCheckingPoint,eastl::allocator> mEntityPointsOnRoadNetwork;
    eastl::vector<tVehicleVisionCheckingPoint,eastl::allocator> mSkaterPointsOnRoadNetwork;
    Attrib::Gen::livingworld mTrafficLightAttribs;
    Attrib::Gen::livingworld mRAINAttribs;
    Attrib::Gen::debugmanager mDebugAttribs;
    static Sk8::util::tListProxy<tRAINItemData> sproxyList[16];

public:
    RAINMan();

    virtual ~RAINMan();

    void Init();

    void DeInit();

    void InitMemory();

    void DeInitMemory();

    void AddRAINData(assman::cAssetID assetID);

    void RemoveRAINData(assman::cAssetID assetID);

    void PopulateRAINZones(assman::cAssetID assetID);

    void BalanceRAINZones();

    void RecalculateBoundingBox();

    void ConnectItem(RAIN::Intersection *pIntersection);

    void ConnectItem(RAIN::Road *pRoad);

    void DisconnectItem(RAIN::Intersection *pIntersection);

    void DisconnectItem(RAIN::Road *pRoad);

    // 0x82AD64E0
    unsigned int GetNumIntersections() const
    {
        return mIntersections.size();
    }

    RAIN::Intersection *GetIntersection(unsigned __int64);

    // 0x82AD64F0
    unsigned int GetNumRoads()
    {
        return mRoads.size();
    }

    RAIN::Road *GetRoad(unsigned __int64);

    unsigned int GetNumSuperRoads();

    RAIN::SuperRoad *GetSuperRoad(unsigned __int64);

    // 0x82AC8910
    RAIN::TrafficLight &GetTrafficLight(unsigned int index)
    {
        return mTrafficLights[index];
    }

    // 0x82DF1F08
    const RAIN::TrafficLight &GetTrafficLight(unsigned int index) const
    {
        return mTrafficLights[index];
    }

    Sk8::Vehicle *GetVehicle(unsigned int index);

    Sk8::Pedestrian *GetPedestrian(unsigned int index);

    void UpdateOnRoadPoints();

    // 0x82B21EE8
    eastl::vector<tVehicleVisionCheckingPoint,eastl::allocator> &GetEntityPointsOnRoadNetwork()
    {
        return mEntityPointsOnRoadNetwork;
    }

    // 0x82B21EF8
    eastl::vector<tVehicleVisionCheckingPoint,eastl::allocator> &GetSkaterPointsOnRoadNetwork()
    {
        return mSkaterPointsOnRoadNetwork;
    }

    void Update(float dT);

    bool PointOnRAIN(const rw::math::vpu::Vector3 &point3D);

    bool PointOnRoadNetworkNavCells(const rw::math::vpu::Vector3 &point3D);

    bool PointOnRoadNetwork(const rw::math::vpu::Vector3 &point3D, bool bCheckNavCells, float fNavCellScore);

    // 0x82B27CC8
    bool IsRAINRead() const
    {
        return !mRAINChunks.empty();
    }

    static bool SameSide(const rw::math::vpu::Vector3 &p, const rw::math::vpu::Vector3 &p_prime, const rw::math::vpu::Vector3 &a, const rw::math::vpu::Vector3 &b);

    static bool PointInQuad(const rw::math::vpu::Vector3 &p, const rw::math::vpu::Vector3 *pointList);

    static bool PointInCross(const rw::math::vpu::Vector3 &p, const rw::math::vpu::Vector3 *pointList);

    static bool CircleLineIntersection(const rw::math::vpu::Vector3 &center, float radius, const rw::math::vpu::Vector3 &linePoint1, const rw::math::vpu::Vector3 &linePoint2);

    RAIN::Intersection *GetNearestIntersection(const rw::math::vpu::Vector2 &point);

    RAIN::Road *GetNearestRoad(const rw::math::vpu::Vector2 &point);

    tRAINItemData GetNearestIntersectionData(const rw::math::vpu::Vector2 &point);

    tRAINItemData GetNearestRoadData(const rw::math::vpu::Vector2 &point);

    tRAINItemData *GetIntersectionData(const rw::math::vpu::Vector2 &point);

    tRAINItemData *GetRoadData(const rw::math::vpu::Vector2 &point);

    KDTree<Sk8::util::tListProxy<tRAINItemData>,rw::math::vpu::Vector2,2> &GetRoadPoints();

    const tRAINItemData *GetPointRAINData(const rw::math::vpu::Vector3 &point3D);

    const tRAINItemData *GetPointRoadData(const rw::math::vpu::Vector3 &point3D, bool bCheckNavCells, float fNavCellScore);

    rw::math::vpu::Vector2 GetRAINDataOffset();

    rw::math::vpu::Vector2 GetRAINDataWidth();

    // 0x82B21F08
    const Attrib::Gen::livingworld &GetRAINAttribs() const
    {
        return mRAINAttribs;
    }

    // 0x82AC8928
    const Attrib::Gen::livingworld &GetTrafficLightAttribs() const
    {
        return mTrafficLightAttribs;
    }

    bool Debug_CheckThatVehicleDoesNotExists(const tEntityLivingWorldID &VehicleID);

private:
    void AllocKDBuffers();

    void DeAllocKDBuffers();

    void ClearKDBuffers();
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_RAINMAN_H
