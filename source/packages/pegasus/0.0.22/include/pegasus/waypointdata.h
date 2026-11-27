// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tWayPointData: the waypoints of the pegasus asset.

#ifndef PEGASUS_WAYPOINTDATA_H
#define PEGASUS_WAYPOINTDATA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "pegasus/raindata.h"
#include "rw/core/objecttypes.h"
#include "rw/core/resource/resourcetarget.h"

namespace rw {
namespace core {
namespace arena {

class ArenaIterator;
struct SizeAndAlignment;

} // namespace arena
} // namespace core
} // namespace rw

namespace pegasus {

struct tWayPointGroup;

/// Pointer stored in the data file as an offset; it is fixed up to an address when the file is loaded.
union tWayPointGroupPtr
{
    tWayPointGroup *Pointer;
    unsigned int Offset;
};

/// A waypoint: position, orientation, id, the group it belongs to, name and description.
struct tWayPoint
{
    rw::math::vpu::Vector4 m_Position;
    rw::math::vpu::Vector4 m_Orientation;
    unsigned int m_ID;
    tWayPointGroupPtr m_Group;
    tStringPtr m_Name;
    tStringPtr m_Description;

    tWayPoint();
};

/// Pointer stored in the data file as an offset; it is fixed up to an address when the file is loaded.
union tWayPointPtr
{
    tWayPoint *Pointer;
    unsigned int Offset;
};

/// A group of waypoints with centroid, bounds, guids, attribute key, name and description.
struct tWayPointGroup
{
    rw::math::vpu::Vector4 m_Centroid;
    tAABB m_BBox;
    unsigned __int64 m_uiGuid;
    unsigned __int64 m_uiGuidLocal;
    tAttribPair m_AttribKey;
    unsigned int m_NumWayPoints;
    tWayPointPtr m_WayPoints;
    tStringPtr m_Name;
    tStringPtr m_Description;

    tWayPointGroup();
};

/// Pegasus arena object (type 15400986): the waypoint groups (m_WayPointGroups) and waypoints (m_WayPoints) of the world and
/// the string list (m_StringList) their names are in.
struct tWayPointData
{
    struct Parameters
    {
        unsigned int m_uiNumWayPointGroups;
        unsigned int m_uiNumWayPoints;
        unsigned int m_uiNumStrings;
        unsigned int m_uiStringSize;

        Parameters();
    };

    unsigned int m_uiNumWayPointGroups;
    unsigned int m_uiNumWayPoints;
    unsigned int m_uiNumStrings;
    tWayPointGroupPtr m_WayPointGroups;
    tWayPointPtr m_WayPoints;
    tStringPtr m_StringList;

    static rw::ResourceDescriptor GetResourceDescriptor();

    void Release();

    tWayPointData();

    static tWayPointData *Initialize(const rw::Resource &resource, const tWayPointData::Parameters &Params);

    static tWayPointData *Initialize(const rw::Resource &resource);

    static RwObjectType GetRwType();

    static unsigned int GetAlignment(unsigned int numValues);

    static unsigned int GetSize(const tWayPointData::Parameters &Params);

    static unsigned int GetSize(unsigned int numValues);

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();
};

} // namespace pegasus

#include "pegasus/versiondata.h"

#endif // PEGASUS_WAYPOINTDATA_H
