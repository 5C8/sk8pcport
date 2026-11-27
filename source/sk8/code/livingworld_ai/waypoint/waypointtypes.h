// (c) Electronic Arts. All Rights Reserved.

/// \file
/// tWaypointState, the state of one living world waypoint.

#ifndef LIVINGWORLD_AI_WAYPOINT_WAYPOINTTYPES_H
#define LIVINGWORLD_AI_WAYPOINT_WAYPOINTTYPES_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>

namespace Sk8 {

class Pedestrian;
class WaypointGroup;

/// A waypoint's state: its id, the WaypointGroup it belongs to and the pedestrian that has locked it.
struct tWaypointState
{
    unsigned int waypointId;
    WaypointGroup *pGroup;
    Pedestrian *pLockingEntity;

    // 0x82B74A10
    tWaypointState()
    : waypointId(0),
          pGroup(NULL),
          pLockingEntity(NULL)
    {
    }
};

} // namespace Sk8

#endif // LIVINGWORLD_AI_WAYPOINT_WAYPOINTTYPES_H
