// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tSplineData: construction, sizes and arena callbacks (pointer fixup) of the world splines and their
/// segments.

#include "pegasus/splinedata.h"

#include "rw/core/arena/typereg.h"

namespace pegasus {

/**
  \brief Constructs an empty spline list.
*/
// 0x8375EDB8
#line 16
tSplineData::tSplineData()
{
    m_uiNumSplines = 0;
    m_uiNumSegments = 0;
    m_Splines.Offset = 0;
    m_Segments.Offset = 0;
}

/**
  \brief Empties the list (the memory belongs to the resource).
*/
// 0x8375EDD0
#line 27
void tSplineData::Release()
{
    m_uiNumSplines = 0;
    m_uiNumSegments = 0;
    m_Splines.Offset = 0;
    m_Segments.Offset = 0;
}

/**
  \brief Returns the arena object type of tSplineData.
*/
// 0x8375EDE8
#line 38
RwObjectType tSplineData::GetRwType()
{
    return static_cast<RwObjectType>(RWOBJECTTYPE_SPLINEDATA);
}

/**
  \brief Memory of an empty tSplineData: its size rounded up to the alignment.
*/
// 0x83768A28
#line 44
rw::ResourceDescriptor tSplineData::GetResourceDescriptor()
{

    return rw::ResourceDescriptor(ALIGNSIZE32(GetSize(0), GetAlignment(0)), GetAlignment(0));
}

/**
  \brief Alignment of a tSplineData.
*/
// 0x8375EDF8
#line 53
unsigned int tSplineData::GetAlignment(unsigned int numValues)
{
    return 16;
}

/**
  \brief Size of the tSplineData structure alone.
*/
// 0x8375EE00
#line 61
unsigned int tSplineData::GetSize(unsigned int numValues)
{
    return sizeof(tSplineData);
}

/**
  \brief Size of a tSplineData with its data: the structure and the spline headers (rounded up to the
         alignment), then the segments.
  \param numSplines   Number of splines.
  \param numSegments  Number of segments of all splines.
  \param numAABBs     Not used.
*/
// 0x8375EE08
#line 71
unsigned int tSplineData::GetSize(unsigned int numSplines, unsigned int numSegments, unsigned int numAABBs)
{
    // The segments hold their own bounding boxes.
    return ALIGNSIZE32(GetSize(0) + numSplines * sizeof(tSplineHeader), GetAlignment(0)) + numSegments * sizeof(tSplineSegment);
}

/**
  \brief Constructs an empty tSplineData in a resource.
  \return The tSplineData (NULL when the resource has no memory).
*/
// 0x83764278
#line 80
tSplineData *tSplineData::Initialize(const rw::Resource &resource)
{
    return new (resource.GetMemoryResource()) tSplineData;
}

/**
  \brief Prepares the splines for saving: the spline and segment table pointers become offsets from the
         tSplineData, and so do the head and tail segment of each spline and the spline, previous and next
         segment of each segment (when set).
  \param ptr     The tSplineData.
  \param offset  Unfix context.
  \return        offset.
*/
// 0x837642A8
#line 87
rw::core::arena::SizeAndAlignment *tSplineData::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
    tSplineData *pSplineData = static_cast<tSplineData *>(ptr);
    rwASSERT(offset->iterator->GetArena());

    // The tables are walked through their addresses, read before they become offsets.
    // (Lines 93-97 and 99-107 of the original produced no code of their own.)
#line 98
    tSplineHeader *pSplines = pSplineData->m_Splines.Pointer;
    unsigned int numSplines = pSplineData->m_uiNumSplines;
    unsigned int numSegments = pSplineData->m_uiNumSegments;
    tSplineSegment *pSegments = pSplineData->m_Segments.Pointer;
    Addr2Offset(ptr, pSplineData->m_Splines.Pointer);
    Addr2Offset(ptr, pSplineData->m_Segments.Pointer);

#line 108
    for (unsigned int i = 0; i < numSplines; ++i)
    {
        tSplineHeader &spline = pSplines[i];
        if (spline.m_Head.Pointer != NULL)
            Addr2Offset(ptr, spline.m_Head.Pointer);

        if (spline.m_Tail.Pointer != NULL)
            Addr2Offset(ptr, spline.m_Tail.Pointer);
    }

    // (Lines 117-119 of the original produced no code.)
#line 120
    for (unsigned int i = 0; i < numSegments; ++i)
    {
        tSplineSegment &segment = pSegments[i];

        // (Lines 124-133 of the original produced no code.)
#line 134
        if (segment.m_Spline.Pointer != NULL)
            Addr2Offset(ptr, segment.m_Spline.Pointer);

        // A segment's neighbours are NULL at both ends of its spline.
        if (segment.m_Prev.Pointer != NULL)
            Addr2Offset(ptr, segment.m_Prev.Pointer);

        // (Line 140 of the original produced no code.)
#line 141
        if (segment.m_Next.Pointer != NULL)
            Addr2Offset(ptr, segment.m_Next.Pointer);
    }

    // (Lines 144-148 of the original produced no code.)
#line 149
    return offset;
}

/**
  \brief Turns the offsets of unfixed splines back into pointers (as Fixup).
*/
// 0x83768A60
#line 154
void tSplineData::Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator)
{
    Fixup(ptr, iterator);
}

/**
  \brief Fixes up loaded splines: the spline and segment table offsets become pointers, and so do the head and
         tail segment offsets of each spline and the spline, previous and next segment offsets of each segment
         (when set).
  \param ptr       The tSplineData.
  \param iterator  Arena iterator (only asserted).
  \return          1 (success).
*/
// 0x83764408
#line 161
unsigned int tSplineData::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
    tSplineData *pSplineData = static_cast<tSplineData *>(ptr);

    // (Lines 164-165 of the original produced no code.)
#line 166
    rwASSERT(iterator->GetArena());

    // (Lines 167-176 of the original produced no code.) Both tables are first converted in a local copy that
    // is never used; the calls are kept because the binary makes them.
#line 177
    { tSplineHeader *pSplines = pSplineData->m_Splines.Pointer; Offset2Addr(ptr, pSplines); }


    { tSplineSegment *pSegments = pSplineData->m_Segments.Pointer; Offset2Addr(ptr, pSegments); }

    // (Lines 181-211 of the original produced no code; the check below is on line 212.)
#line 212
    rwASSERT(iterator->GetArena());


    Offset2Addr(ptr, pSplineData->m_Splines.Pointer);


    Offset2Addr(ptr, pSplineData->m_Segments.Pointer);

    unsigned int numSplines = pSplineData->m_uiNumSplines;
    unsigned int numSegments = pSplineData->m_uiNumSegments;

    tSplineHeader *pSplines = pSplineData->m_Splines.Pointer;

    // (Lines 224-226 of the original produced no code.)
#line 227
    tSplineSegment *pSegments = pSplineData->m_Segments.Pointer;
    for (unsigned int i = 0; i < numSplines; ++i)
    {
        if (pSplines[i].m_Head.Pointer != NULL)
            Offset2Addr(ptr, pSplines[i].m_Head.Pointer);
        if (pSplines[i].m_Tail.Pointer != NULL)
            Offset2Addr(ptr, pSplines[i].m_Tail.Pointer);
    }
    for (unsigned int i = 0; i < numSegments; ++i)
    {
        tSplineSegment &segment = pSegments[i];

        if (segment.m_Spline.Pointer != NULL)
            Offset2Addr(ptr, segment.m_Spline.Pointer);
        if (segment.m_Prev.Pointer != NULL)
            Offset2Addr(ptr, segment.m_Prev.Pointer);
        if (segment.m_Next.Pointer != NULL)
            Offset2Addr(ptr, segment.m_Next.Pointer);
    }

    // (Lines 246-247 of the original produced no code.)
#line 248
    return 1;
}

/**
  \brief Registers the callback that fixes up tSplineData objects when an arena is read (no destructor).
*/
// 0x837647B0
#line 253
void tSplineData::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->destructCB = NULL;
    typeReg->fixupCB = Fixup;
}

/**
  \brief Registers the callbacks that unfix and refix tSplineData objects when an arena is written.
*/
// 0x83768A68
#line 262
void tSplineData::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->unfixCB = Unfix;
    typeReg->refixCB = Refix;
}

} // namespace pegasus
