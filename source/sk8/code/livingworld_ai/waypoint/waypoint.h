// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Waypoint, one waypoint of a waypoint group: its world data and lock state.

#ifndef LIVINGWORLD_AI_WAYPOINT_WAYPOINT_H
#define LIVINGWORLD_AI_WAYPOINT_WAYPOINT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "waypointtypes.h"
#include "rw/math/vpu/vector3.h"

#include <stddef.h>

namespace pegasus {

struct tWayPoint;

} // namespace pegasus

namespace Sk8 {

class Pedestrian;
class WaypointGroup;

/// A waypoint pedestrians walk to: the world's tWayPoint data (location and orientation) and its state, i.e. its
/// id, the WaypointGroup it belongs to and the pedestrian that has locked it.
class Waypoint
{
    friend class WaypointGroup;     // RegisterWaypointList sets up mData and mState directly

    const pegasus::tWayPoint *mData;
    tWaypointState mState;

public:
    // 0x82B74A30
    Waypoint()
        : mData(NULL)
    {
    }

    // 0x82B74A60
    virtual ~Waypoint()
    {
    }

    bool IsLocked() const;

    void LockWaypoint(Pedestrian *pPedestrian);

    void UnLockWaypoint(const Pedestrian *pPedestrian);

    Pedestrian *GetLockingEntity();

    // 0x82B22590
    unsigned int GetWaypointId() const
    {
        return mState.waypointId;
    }

    virtual rw::math::vpu::Vector3 GetLocation();

    virtual rw::math::vpu::Vector3 GetOrientation();

    // 0x82B225A0
    WaypointGroup *GetWaypointGroup()
    {
        return mState.pGroup;
    }
};

} // namespace Sk8

#endif // LIVINGWORLD_AI_WAYPOINT_WAYPOINT_H
