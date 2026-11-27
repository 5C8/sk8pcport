// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tWayPointData: construction, sizes and arena callbacks (pointer fixup) of the waypoint groups and
/// waypoints.

#include "pegasus/waypointdata.h"
#include "rw/core/arena/typereg.h"

namespace pegasus {

/**
  \brief Constructs an empty waypoint list.
*/
// 0x8375F080
#line 16
tWayPointData::tWayPointData()
{
    m_uiNumWayPointGroups = 0;
    m_uiNumWayPoints = 0;
    m_uiNumStrings = 0;
    m_StringList.Offset = 0;
}

/**
  \brief Empties the list (the memory belongs to the resource).
*/
// 0x8375F098
#line 27
void tWayPointData::Release()
{
    m_uiNumWayPointGroups = 0;
    m_uiNumWayPoints = 0;
    m_uiNumStrings = 0;
    m_StringList.Offset = 0;
}

/**
  \brief Returns the arena object type of tWayPointData.
*/
// 0x8375F0B0
#line 38
RwObjectType tWayPointData::GetRwType()
{
    return static_cast<RwObjectType>(RWOBJECTTYPE_WAYPOINTDATA);
}

/**
  \brief Memory of an empty tWayPointData: its size rounded up to the alignment.
*/
// 0x83769030
#line 44
rw::ResourceDescriptor tWayPointData::GetResourceDescriptor()
{

    return rw::ResourceDescriptor(ALIGNSIZE32(sizeof(tWayPointData), GetAlignment(0)), GetAlignment(0));
}

/**
  \brief Alignment of a tWayPointData.
*/
// 0x8375F0C0
#line 53
unsigned int tWayPointData::GetAlignment(unsigned int numValues)
{
    return 16;
}

/**
  \brief Size of the tWayPointData structure alone; not meant to be called (asserts): use
         GetSize(const Parameters &).
*/
// 0x8375F0C8
#line 59
unsigned int tWayPointData::GetSize(unsigned int numValues)
{
    rwASSERT(false);

    return sizeof(tWayPointData);
}

/**
  \brief Constructs an empty tWayPointData in a resource.
  \return The tWayPointData (NULL when the resource has no memory).
*/
// 0x83764C38
#line 69
tWayPointData *tWayPointData::Initialize(const rw::Resource &resource)
{
    return new (resource.GetMemoryResource()) tWayPointData;
}

/**
  \brief Size of a tWayPointData with its data: the structure (rounded up to the alignment), the groups, the
         waypoints and the string list.
  \param Params  The number of groups and waypoints and the size of the string list.
*/
// 0x8375F120
#line 82
unsigned int tWayPointData::GetSize(const tWayPointData::Parameters &Params)
{
    return ALIGNSIZE32(sizeof(tWayPointData), GetAlignment(0)) + Params.m_uiNumWayPointGroups * sizeof(tWayPointGroup) + Params.m_uiNumWayPoints * sizeof(tWayPoint) + Params.m_uiStringSize;
}

/**
  \brief Constructs a tWayPointData in a resource with its groups (16-byte aligned), then its waypoints
         (16-byte aligned), then the string list, behind it.
  \param resource  Memory of GetSize(Params) bytes.
  \param Params    The number of groups, waypoints and strings.
  \return          The tWayPointData.
*/
// 0x83764C68
#line 89
tWayPointData *tWayPointData::Initialize(const rw::Resource &resource, const tWayPointData::Parameters &Params)
{
    tWayPointData *pWayPointData = new (resource.GetMemoryResource()) tWayPointData;

    // (Lines 92-93 of the original produced no code.)
#line 94
    pWayPointData->m_uiNumWayPointGroups = Params.m_uiNumWayPointGroups;
    pWayPointData->m_uiNumWayPoints = Params.m_uiNumWayPoints;
    pWayPointData->m_WayPointGroups.Pointer = ALIGNPTR<tWayPointGroup>(pWayPointData + 1, 16);
    pWayPointData->m_WayPoints.Pointer = ALIGNPTR<tWayPoint>(pWayPointData->m_WayPointGroups.Pointer + Params.m_uiNumWayPointGroups, 16);
    pWayPointData->m_StringList.Pointer = reinterpret_cast<unsigned char *>(pWayPointData->m_WayPoints.Pointer + Params.m_uiNumWayPoints);
    pWayPointData->m_uiNumStrings = Params.m_uiNumStrings;
    return pWayPointData;
}

/**
  \brief Prepares the waypoints for saving: the group, waypoint and string list pointers become offsets from the
         tWayPointData, and so do each group's waypoint list, name and description and each waypoint's group,
         name and description (when set).
  \param ptr     The tWayPointData.
  \param offset  Unfix context.
  \return        offset.
*/
// 0x83764CF0
#line 104
rw::core::arena::SizeAndAlignment *tWayPointData::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
    tWayPointData *pWayPointData = static_cast<tWayPointData *>(ptr);
    rwASSERT(offset->iterator->GetArena());

    // The tables are walked through their addresses, read before they become offsets.
    // (Lines 110-121 of the original produced no code of their own.)
#line 122
    tWayPointGroup *pWayPointGroup = pWayPointData->m_WayPointGroups.Pointer;
    unsigned int numWayPointGroups = pWayPointData->m_uiNumWayPointGroups;
    unsigned int numWayPoints = pWayPointData->m_uiNumWayPoints;
    tWayPoint *pWayPoint = pWayPointData->m_WayPoints.Pointer;
    Addr2Offset(ptr, pWayPointData->m_WayPointGroups.Pointer);
    Addr2Offset(ptr, pWayPointData->m_WayPoints.Pointer);
    Addr2Offset(ptr, pWayPointData->m_StringList.Pointer);

    for (unsigned int i = 0; i < numWayPointGroups; ++i)
    {
        tWayPointGroup &wayPointGroup = pWayPointGroup[i];

        if (wayPointGroup.m_WayPoints.Pointer != NULL)
            Addr2Offset(ptr, wayPointGroup.m_WayPoints.Pointer);

        if (wayPointGroup.m_Name.Pointer != NULL)
            Addr2Offset(ptr, wayPointGroup.m_Name.Pointer);

        if (wayPointGroup.m_Description.Pointer != NULL)
            Addr2Offset(ptr, wayPointGroup.m_Description.Pointer);
    }

    // (Lines 143-150 of the original produced no code.)
#line 151
    for (unsigned int i = 0; i < numWayPoints; ++i)
    {
        tWayPoint &wayPoint = pWayPoint[i];

        // (Lines 155-156 of the original produced no code.)
#line 157
        if (wayPoint.m_Group.Pointer != NULL)
            Addr2Offset(ptr, wayPoint.m_Group.Pointer);

        if (wayPoint.m_Name.Pointer != NULL)
            Addr2Offset(ptr, wayPoint.m_Name.Pointer);

        if (wayPoint.m_Description.Pointer != NULL)
            Addr2Offset(ptr, wayPoint.m_Description.Pointer);
    }

    // (Lines 166-170 of the original produced no code.)
#line 171
    return offset;
}

/**
  \brief Turns the offsets of unfixed waypoints back into pointers (as Fixup).
*/
// 0x83769068
#line 176
void tWayPointData::Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator)
{
    Fixup(ptr, iterator);
}

/**
  \brief Fixes up loaded waypoints: the group, waypoint and string list offsets become pointers, and so do each
         group's waypoint list, name and description offsets and each waypoint's group, name and description
         offsets (when set).
  \param ptr       The tWayPointData.
  \param iterator  Arena iterator (only asserted).
  \return          1 (success).
*/
// 0x83764E78
#line 183
unsigned int tWayPointData::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
    tWayPointData *pWayPointData = static_cast<tWayPointData *>(ptr);

    // (Lines 186-187 of the original produced no code.)
#line 188
    rwASSERT(iterator->GetArena());

    // (Lines 189-200 of the original produced no code.) Both tables are first converted in a local copy that
    // is never used; the calls are kept because the binary makes them.
#line 201
    { tWayPointGroup *pWayPointGroup = pWayPointData->m_WayPointGroups.Pointer; Offset2Addr(ptr, pWayPointGroup); }


    { tWayPoint *pWayPoint = pWayPointData->m_WayPoints.Pointer; Offset2Addr(ptr, pWayPoint); }

    // (Lines 205-235 of the original produced no code.)
#line 236
    rwASSERT(iterator->GetArena());

    Offset2Addr(ptr, pWayPointData->m_WayPointGroups.Pointer);
    Offset2Addr(ptr, pWayPointData->m_WayPoints.Pointer);
    Offset2Addr(ptr, pWayPointData->m_StringList.Pointer);

    unsigned int numWayPointGroups = pWayPointData->m_uiNumWayPointGroups;
    unsigned int numWayPoints = pWayPointData->m_uiNumWayPoints;

    tWayPointGroup *pWayPointGroup = pWayPointData->m_WayPointGroups.Pointer;
    tWayPoint *pWayPoint = pWayPointData->m_WayPoints.Pointer;

    for (unsigned int i = 0; i < numWayPointGroups; ++i)
    {
        if (pWayPointGroup[i].m_WayPoints.Pointer != NULL)
            Offset2Addr(ptr, pWayPointGroup[i].m_WayPoints.Pointer);
        if (pWayPointGroup[i].m_Name.Pointer != NULL)
            Offset2Addr(ptr, pWayPointGroup[i].m_Name.Pointer);
        if (pWayPointGroup[i].m_Description.Pointer != NULL)
            Offset2Addr(ptr, pWayPointGroup[i].m_Description.Pointer);
    }

    for (unsigned int i = 0; i < numWayPoints; ++i)
    {
        if (pWayPoint[i].m_Group.Pointer != NULL)
            Offset2Addr(ptr, pWayPoint[i].m_Group.Pointer);
        if (pWayPoint[i].m_Name.Pointer != NULL)
            Offset2Addr(ptr, pWayPoint[i].m_Name.Pointer);
        if (pWayPoint[i].m_Description.Pointer != NULL)
            Offset2Addr(ptr, pWayPoint[i].m_Description.Pointer);
    }

    // (Lines 267-268 of the original produced no code.)
#line 269
    return 1;
}

/**
  \brief Registers the callback that fixes up tWayPointData objects when an arena is read (no destructor).
*/
// 0x837652D0
#line 274
void tWayPointData::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->destructCB = NULL;
    typeReg->fixupCB = Fixup;
}

/**
  \brief Registers the callbacks that unfix and refix tWayPointData objects when an arena is written.
*/
// 0x83769070
#line 283
void tWayPointData::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->unfixCB = Unfix;
    typeReg->refixCB = Refix;
}

} // namespace pegasus
