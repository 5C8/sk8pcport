// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tSplineData: the splines of the pegasus asset.

#ifndef PEGASUS_SPLINEDATA_H
#define PEGASUS_SPLINEDATA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "pegasus/instancedata.h"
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

struct tSplineSegment;

/// Pointer stored in the data file as an offset; it is fixed up to an address when the file is loaded.
union tSplineSegmentPtr
{
    tSplineSegment *Pointer;
    unsigned int Offset;
};

/// Header of a spline: guids, the instance it belongs to and its first and last segment.
struct tSplineHeader
{
    unsigned __int64 m_uiGuid;
    unsigned __int64 m_uiGuidLocal;
    tInstancePtr m_Instance;
    tSplineSegmentPtr m_Head;
    tSplineSegmentPtr m_Tail;
    unsigned int m_Pad;
};

/// Pointer stored in the data file as an offset; it is fixed up to an address when the file is loaded.
union tSplineHeaderPtr
{
    tSplineHeader *Pointer;
    unsigned int Offset;
};

/// One segment of a spline: basis matrix, bounds, length, distance along the spline and the neighbouring segments.
struct tSplineSegment
{
    rw::math::vpu::Matrix44 m_BasisMatrix;
    rw::math::vpu::Vector4 m_Inverse;
    tAABB m_BBox;
    float m_fLength;
    float m_fDistance;
    tSplineHeaderPtr m_Spline;
    tSplineSegmentPtr m_Prev;
    tSplineSegmentPtr m_Next;

    tSplineSegment();
};

/// Pegasus arena object (type 15400964): the splines (m_Splines, tSplineHeader) of the world and their segments
/// (m_Segments, tSplineSegment).
struct tSplineData
{
    unsigned int m_uiNumSplines;
    unsigned int m_uiNumSegments;
    tSplineHeaderPtr m_Splines;
    tSplineSegmentPtr m_Segments;

    static rw::ResourceDescriptor GetResourceDescriptor();

    void Release();

    tSplineData();

    static tSplineData *Initialize(const rw::Resource &resource);

    static RwObjectType GetRwType();

    static unsigned int GetAlignment(unsigned int numValues);

    static unsigned int GetSize(unsigned int numSplines, unsigned int numSegments, unsigned int numAABBs);

    static unsigned int GetSize(unsigned int numValues);

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();
};

} // namespace pegasus

#include "pegasus/simpletrimeshdata.h"

#endif // PEGASUS_SPLINEDATA_H
