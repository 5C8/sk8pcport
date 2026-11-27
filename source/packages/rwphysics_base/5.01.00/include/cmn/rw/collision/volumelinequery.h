// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The volume line query: intersects a line segment (optionally fat) with a set of volumes,
/// walking aggregate hierarchies through a stack of volume references.
///
/// Written as the reference (rwcollision_volumes 6.14.00 volumelinequery.h) where this version
/// matches. The #line directives give the assert and the message the line numbers the binary
/// passes (their places in the original header).

#ifndef RW_COLLISION_VOLUMELINEQUERY_H
#define RW_COLLISION_VOLUMELINEQUERY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/collision/volume.h"
#include "rw/core/debug/debug.h"
#include "rw/core/resource/resourcetarget.h"
#include "rw/math/vpu/matrix44affine.h"
#include "rw/math/vpu/vector3.h"

#include <time.h>

namespace rw {
namespace collision {

/**
A line segment query against a set of volumes. Initialize lays out the query and its buffers in
one memory block; InitQuery sets up a query (the input volumes and the segment), and
GetAllIntersections, GetAnyIntersection or GetNearestIntersection run it. Aggregate volumes are
pushed on the volume reference stack and expanded; primitives go to the primitive buffer.
*/
class VolumeLineQuery
{
public:
    /// Which intersections a query collects.
    enum QueryResultsSet
    {
        ALLLINEINTERSECTIONS = 0,
        ANYLINEINTERSECTION = 1,
        NEARESTLINEINTERSECTION = 2,
    };

    const Volume **m_inputVols;
    const rw::math::vpu::Matrix44Affine **m_inputMats;
    unsigned int m_numInputs;
    unsigned int m_currInput;
    VolumeLineSegIntersectResult *m_resBuffer;
    unsigned int m_resCount;
    unsigned int m_resMax;
    unsigned int m_resBufferSize;
    rw::math::vpu::Vector3 m_pt1;
    rw::math::vpu::Vector3 m_pt2;
    float m_fatness;
    VolRef *m_stackVRefBuffer;
    VolRef m_currVRef;
    unsigned int m_stackNext;
    unsigned int m_stackMax;
    VolRef *m_primVRefBuffer;
    unsigned int m_primNext;
    unsigned int m_primBufferSize;
    Volume *m_instVolPool;
    unsigned int m_instVolCount;
    unsigned int m_instVolMax;
    unsigned int m_aggIndex;
    void *m_spatialMapQueryMem;
    void *m_curSpatialMapQuery;
    float m_endClipVal;
    VolumeLineQuery::QueryResultsSet m_resultsSet;
    unsigned int m_tag;
    unsigned char m_numTagBits;

    VolumeLineQuery(unsigned int stackMax, unsigned int primsBufferSize, unsigned int resBufferSize);

    /**
      \brief Adds a primitive volume reference to the primitive buffer.
      \param vol         The volume (not an aggregate).
      \param tm          The transform of the volume in the query frame, or NULL.
      \param tag         The tag of the volume.
      \param numTagBits  The number of tag bits used so far (children tags are shifted by it).
      \return            1 if the volume was added, 0 if the primitive buffer is full.
    */
    // 0x8340E0A8
    unsigned int AddPrimitiveRef(const Volume *vol, const rw::math::vpu::Matrix44Affine *tm, const unsigned int tag, const unsigned char numTagBits)
    {
#line 120
        rwASSERT(vol->GetType() != rw::collision::VOLUMETYPEAGGREGATE);

        if (m_primNext >= m_primBufferSize)
        {
            return 0;
        }

        m_primVRefBuffer[m_primNext].volume = vol;
        if (tm)
        {
            m_primVRefBuffer[m_primNext].tmContents = *tm;
            m_primVRefBuffer[m_primNext].tm = &m_primVRefBuffer[m_primNext].tmContents;
        }
        else
        {
            m_primVRefBuffer[m_primNext].tm = NULL;
        }
        m_primVRefBuffer[m_primNext].tag = tag;
        m_primVRefBuffer[m_primNext].numTagBits = numTagBits;
        m_primNext++;
        return 1;
    }

    /**
      \brief Adds a volume reference: a primitive goes to the primitive buffer, an aggregate to
      the stack.
      \param vol         The volume.
      \param tm          The transform of the volume in the query frame, or NULL.
      \param tag         The tag of the volume.
      \param numTagBits  The number of tag bits used so far.
      \return            1 if the volume was added, 0 if its buffer is full.
    */
    // 0x8340E1F0
    unsigned int AddVolumeRef(const Volume *vol, const rw::math::vpu::Matrix44Affine *tm, const unsigned int tag, const unsigned char numTagBits)
    {
        if (vol->GetType() != rw::collision::VOLUMETYPEAGGREGATE)
        {
            return AddPrimitiveRef(vol, tm, tag, numTagBits);
        }

        if (m_stackNext >= m_stackMax)
        {
            // The volume could not be added: the stack needs to be bigger.
#line 177
            rwMESSAGE(("VRef stack not large enough to cope with volume hierarchy."));
            return 0;
        }

        m_stackVRefBuffer[m_stackNext].volume = vol;
        if (tm)
        {
            m_stackVRefBuffer[m_stackNext].tmContents = *tm;
            m_stackVRefBuffer[m_stackNext].tm = &m_stackVRefBuffer[m_stackNext].tmContents;
        }
        else
        {
            m_stackVRefBuffer[m_stackNext].tm = NULL;
        }
        m_stackVRefBuffer[m_stackNext].tag = tag;
        m_stackVRefBuffer[m_stackNext].numTagBits = numTagBits;
        m_stackNext++;
        return 1;
    }

protected:
    unsigned int GetIntersections();

public:
    unsigned int GetAllIntersections();

    VolumeLineSegIntersectResult *GetAnyIntersection();

    VolumeLineSegIntersectResult *GetNearestIntersection();

    /**
      \brief Gets the line intersection results buffer (assigned from the query's memory block by
      Initialize).
    */
    // 0x82D05FB8
    VolumeLineSegIntersectResult *GetIntersectionResultsBuffer() const
    {
        return m_resBuffer;
    }

    static rw::ResourceDescriptor GetResourceDescriptor(unsigned int stackMax, unsigned int resBufferSize);

    static VolumeLineQuery *Initialize(void *, unsigned int, unsigned int);

    static VolumeLineQuery *Initialize(const rw::Resource &resource, unsigned int stackMax, unsigned int resBufferSize);

    /**
      \brief Releases a volume line query. The memory block it was initialized with is not freed.
    */
    // 0x82965F10
    static void Release(VolumeLineQuery * /*query*/)
    {
    }

    /**
      \brief Initializes a line segment query: the input volumes, the segment and the internal
      query state, so that a following GetAllIntersections starts from the beginning.
      \param inputVols  Array of pointers to the volumes to test.
      \param inputMats  Array of pointers to the transforms of the volumes (NULL: the volumes'
                        own transforms).
      \param numInputs  Number of volumes in the input array.
      \param pt1        Start of the line segment.
      \param pt2        End of the line segment.
      \param fatness    Radius of the fat line (0 for a thin line).
    */
    // 0x82D05FC8
    void InitQuery(const Volume **inputVols, const rw::math::vpu::Matrix44Affine **inputMats, const unsigned int numInputs, const rw::math::vpu::Vector3 &pt1, const rw::math::vpu::Vector3 &pt2, const float fatness)
    {
        // Initialize application input
        m_inputVols = inputVols;
        m_inputMats = inputMats;
        m_numInputs = numInputs;
        m_currInput = 0;

        // Initialize internal buffer states
        m_stackNext = 0;
        m_primNext = 0;
        m_currVRef.volume = NULL;
        m_aggIndex = 0;
        m_curSpatialMapQuery = NULL;
        m_resCount = 0;
        m_instVolCount = 0;

        // Initialize line segment
        m_pt1 = pt1;
        m_pt2 = pt2;
        m_endClipVal = 1.0f;
        m_fatness = fatness;

        // Default query results set
        m_resultsSet = ALLLINEINTERSECTIONS;
        m_resMax = m_resBufferSize;

        // Reset tagging
        m_tag = 0;
        m_numTagBits = 0;
    }

    /**
      \brief Checks whether the current query is finished: every input volume tested and the
      stack and primitive buffer empty (GetAllIntersections may return early when the results
      buffer is full).
      \return 1 if the query is finished, else 0.
    */
    // 0x82D06058
    unsigned int Finished()
    {
        if (m_currInput == m_numInputs && m_currVRef.volume == NULL && m_stackNext == 0 && m_primNext == 0)
        {
            return 1;
        }
        return 0;
    }
};

} // namespace collision
} // namespace rw

#endif // RW_COLLISION_VOLUMELINEQUERY_H
