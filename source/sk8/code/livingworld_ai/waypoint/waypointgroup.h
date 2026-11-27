// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::WaypointGroup: the living-world prop that owns the waypoints of one world waypoint group.

#ifndef LIVINGWORLD_AI_WAYPOINT_WAYPOINTGROUP_H
#define LIVINGWORLD_AI_WAYPOINT_WAYPOINTGROUP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "iwaypointgroup.h"
#include "waypoint.h"
#include "livingworld/entity/prop/prop.h"

namespace pegasus {

struct tWayPointGroup;

} // namespace pegasus

namespace Sk8 {

class ILivingEntity;
struct tPedestrianAnimConstructInfo;

/// Prop entity holding up to 64 Waypoints built from the world data (pegasus::tWayPoint list and its
/// tWayPointGroup); pedestrians reach them through the IWaypointGroup interface (lock/unlock, lookup by id).
class WaypointGroup : public Prop, public IWaypointGroup
{
    Waypoint mWaypoint[64];
    const pegasus::tWayPoint *mpData;
    const pegasus::tWayPointGroup *mpGroupData;
    unsigned int mNumWaypoints;

public:
    WaypointGroup(unsigned __int64 entityKey);

    virtual ~WaypointGroup();

    void RegisterWaypointList(unsigned int numWaypoints, const pegasus::tWayPoint *pData, const pegasus::tWayPointGroup *pGroupData);

    static ILivingEntity *Create(char *pBlock, unsigned __int64 entityKey, unsigned __int64 modelKey, const tPedestrianAnimConstructInfo *info);

    virtual Waypoint *GetFirstUnlockedWaypoint();

    // 0x82B7DD58
    virtual unsigned int GetNumWaypoints() const
    {
        return mNumWaypoints;
    }

    virtual Waypoint *GetWaypoint(unsigned int id);

    virtual void FullFPSDebugDraw();

    virtual rw::math::vpu::Vector3 GetCentroid();

    virtual unsigned int GetNumLockedWaypoints();

    virtual void Deactivate(Prop::eDeactivateOperation op);
};

} // namespace Sk8

#endif // LIVINGWORLD_AI_WAYPOINT_WAYPOINTGROUP_H
