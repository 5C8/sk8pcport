// (c) Electronic Arts. All Rights Reserved.

/// \file
/// IWaypointGroup, the UCOM interface of a group of waypoints.

#ifndef LIVINGWORLD_AI_WAYPOINT_IWAYPOINTGROUP_H
#define LIVINGWORLD_AI_WAYPOINT_IWAYPOINTGROUP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/vector3.h"
#include "scaffold/util/UCOM.h"

#include <xobjbase.h>

namespace Sk8 {

class Waypoint;

/// UCOM interface of a group of waypoints (the WaypointGroup prop): the waypoints, their centroid and how
/// many are locked by pedestrians.
class IWaypointGroup : public UCOM::IUnknown
{
public:
    // 0x828BD9C8
    static const char *_IName()
    {
        return "IWaypointGroup";
    }

    // 0x828BD9D8
    static const char *(*_IHandle())()
    {
        return _IName;
    }

    // 0x82B74880
    // UCOM::IUnknown's destructor removes the interface from its object.
    virtual ~IWaypointGroup()
    {
    }

private:
    IWaypointGroup(const IWaypointGroup &);

protected:
    // 0x82B748A0
    // Registers the interface with owner under _IName.
    IWaypointGroup(UCOM::Object *owner)
        : UCOM::IUnknown(owner, _IName)
    {
    }

private:
    const IWaypointGroup &operator=(const IWaypointGroup &);

public:
    virtual unsigned int GetNumWaypoints() const = 0;

    virtual Waypoint *GetWaypoint(unsigned int) = 0;

    virtual rw::math::vpu::Vector3 GetCentroid() = 0;

    virtual unsigned int GetNumLockedWaypoints() = 0;
};

} // namespace Sk8

#endif // LIVINGWORLD_AI_WAYPOINT_IWAYPOINTGROUP_H
