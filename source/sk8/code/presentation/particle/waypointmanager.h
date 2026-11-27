// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The particle waypoint manager: KD trees of the leaf, steam and camera flash waypoints placed in
/// the world, for the world particle effects.

#ifndef PRESENTATION_PARTICLE_WAYPOINTMANAGER_H
#define PRESENTATION_PARTICLE_WAYPOINTMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/containers/xfixed_hash_map.h"
#include "EASTL/fixed_hash_map.h"
#include "xcore/containers/xcontainer_common.h"
#include "assman/assetid.h"
#include "pegasus/raindata.h"
#include "util/kdtree.h"

namespace pegasus {

struct tWayPointData;

} // namespace pegasus

namespace Sk8 {
namespace Particle {

/// Keeps the waypoint data blocks (pegasus tWayPointData assets) added by asset id and puts their
/// waypoints in three 2D KD trees, chosen by the attribute key of the waypoint group: leaf, steam
/// and camera flash waypoints (one flash key per direction: north, south, east, west). Answers
/// queries for the waypoints of each kind within a radius of a point.
class cWaypointManager
{
    typedef xcore::xfixed_hash_map<assman::cAssetID,pegasus::tWayPointData const *,33,0,256,257,0,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,0> tParticleWaypointBlockMap;
    KDTree<Sk8::util::tListProxy<pegasus::tWayPoint>,rw::math::vpu::Vector2,2> mLeafWaypointTree;
    KDTree<Sk8::util::tListProxy<pegasus::tWayPoint>,rw::math::vpu::Vector2,2> mSteamWaypointTree;
    KDTree<Sk8::util::tListProxy<pegasus::tWayPoint>,rw::math::vpu::Vector2,2> mFlashWaypointTree;
    Sk8::util::tListProxy<pegasus::tWayPoint> mProxyList[50];
    xcore::xfixed_hash_map<assman::cAssetID,pegasus::tWayPointData const *,33,0,256,257,0,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,0> mParticleWaypointBlockMap;
    unsigned __int64 mLeafAttribKey;
    unsigned __int64 mSteamAttribKey;
    unsigned __int64 mFlashAttribKeyN;
    unsigned __int64 mFlashAttribKeyS;
    unsigned __int64 mFlashAttribKeyE;
    unsigned __int64 mFlashAttribKeyW;
    bool mIsLeafTreeFull;
    bool mIsFlashTreeFull;
    bool mIsSteamTreeFull;

public:
    cWaypointManager();

    ~cWaypointManager();

    void DebugDrawAllWaypointsInMemory();

    void AddWaypointData(assman::cAssetID assetID);

    void RemWaypointData(assman::cAssetID assetID);

    void GetLeafWaypointsWithinRange(const rw::math::vpu::Vector2 &point, float radius, unsigned int maxWaypoints, pegasus::tWayPoint **pArray, float *distanceArray, unsigned int &numWaypoints);

    void GetSteamWaypointsWithinRange(const rw::math::vpu::Vector2 &point, float radius, unsigned int maxWaypoints, pegasus::tWayPoint **pArray, float *distanceArray, unsigned int &numWaypoints);

    void GetFlashWaypointsWithinRange(const rw::math::vpu::Vector2 &point, float radius, unsigned int maxWaypoints, pegasus::tWayPoint **pArray, float *distanceArray, unsigned int &numWaypoints);

    unsigned __int64 GetNorthFlashKey() const;

    // 0x82E3BAB8
    unsigned __int64 GetSouthFlashKey() const
    {
        return mFlashAttribKeyS;
    }

    // 0x82E3BAC8
    unsigned __int64 GetEastFlashKey() const
    {
        return mFlashAttribKeyE;
    }

    // 0x82E3BAD8
    unsigned __int64 GetWestFlashKey() const
    {
        return mFlashAttribKeyW;
    }

private:
    // 0x82E3BAE8
    bool IsLeafWaypoint(unsigned __int64 key) const
    {
        return mLeafAttribKey == key;
    }

    // 0x82E3BB10
    bool IsSteamWaypoint(unsigned __int64 key) const
    {
        return mSteamAttribKey == key;
    }

    // 0x82E3BB38
    bool IsFlashWaypoint(unsigned __int64 key) const
    {
        return mFlashAttribKeyN == key || mFlashAttribKeyS == key || mFlashAttribKeyE == key || mFlashAttribKeyW == key;
    }

    void RegenerateKDTree();

    bool AddBlockToKDTree(const pegasus::tWayPointData *pNewBlock);

    bool RegenerateWaypointTree(const pegasus::tWayPointData *);

    bool AddGroupToKDTree(pegasus::tWayPointGroup *pGroup, KDTree<Sk8::util::tListProxy<pegasus::tWayPoint>,rw::math::vpu::Vector2,2> *pKDTree, bool *isTreeFull);
};

} // namespace Particle
} // namespace Sk8

#endif // PRESENTATION_PARTICLE_WAYPOINTMANAGER_H
