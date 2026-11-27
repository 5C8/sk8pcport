// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The volume bounding box query: finds the primitive volumes of a set of volumes that overlap a
/// bounding box, walking aggregate hierarchies through a stack of volume references.
///
/// Written as the reference (rwcollision_volumes 6.14.00 volumebboxquery.h) where this version
/// matches; this one has no status flags. The #line directive gives the assert the line number the
/// binary passes (its place in the original header).

#ifndef RW_COLLISION_VOLUMEBBOXQUERY_H
#define RW_COLLISION_VOLUMEBBOXQUERY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/collision/volume.h"
#include "rw/core/debug/debug.h"
#include "rw/core/resource/resourcetarget.h"
#include "rw/math/vpu/matrix44affine.h"

#include <time.h>

namespace rw {
namespace collision {

/**
A bounding box query against a set of volumes. Initialize lays out the query and its buffers in one
memory block; InitQuery sets up a query (the input volumes and the box), and GetOverlaps runs it.
Aggregate volumes are pushed on the volume reference stack and expanded; the overlapping
primitives go to the primitive (results) buffer.
*/
class VolumeBBoxQuery
{
public:
    const Volume **m_inputVols;
    const rw::math::vpu::Matrix44Affine **m_inputMats;
    unsigned int m_numInputs;
    unsigned int m_currInput;
    AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> m_aabb;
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
    unsigned int m_tag;
    unsigned char m_numTagBits;

    VolumeBBoxQuery(unsigned int stackMax, unsigned int instVolBufferSize, unsigned int primsBufferSize);

    /**
      \brief Adds a primitive volume reference to the primitive buffer.
      \param vol         The volume (not an aggregate).
      \param tm          The transform of the volume in the query frame, or NULL.
      \param bb          The bounding box of the volume.
      \param tag         The tag of the volume.
      \param numTagBits  The number of tag bits used so far.
      \return            1 if the volume was added, 0 if the primitive buffer is full.
    */
    // 0x8340F4A0
    unsigned int AddPrimitiveRef(const Volume *vol, const rw::math::vpu::Matrix44Affine *tm, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &bb, const unsigned int tag, const unsigned char numTagBits)
    {
#line 66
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
        m_primVRefBuffer[m_primNext].bBox = bb;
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
      \param bb          The bounding box of the volume.
      \param tag         The tag of the volume.
      \param numTagBits  The number of tag bits used so far.
      \return            1 if the volume was added, 0 if its buffer is full.
    */
    // 0x8340F610
    unsigned int AddVolumeRef(const Volume *vol, const rw::math::vpu::Matrix44Affine *tm, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &bb, const unsigned int tag, const unsigned char numTagBits)
    {
        if (vol->GetType() != rw::collision::VOLUMETYPEAGGREGATE)
        {
            return AddPrimitiveRef(vol, tm, bb, tag, numTagBits);
        }

        if (m_stackNext >= m_stackMax)
        {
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
        m_stackVRefBuffer[m_stackNext].bBox = bb;
        m_stackVRefBuffer[m_stackNext].tag = tag;
        m_stackVRefBuffer[m_stackNext].numTagBits = numTagBits;
        m_stackNext++;
        return 1;
    }

    unsigned int GetOverlaps();

    /**
      \brief Gets the bounding box overlap results buffer (assigned from the query's memory block
      by Initialize).
    */
    // 0x82D060A8
    VolRef *GetOverlapResultsBuffer() const
    {
        return m_primVRefBuffer;
    }

    unsigned int GetOverlapResultsBufferCount() const;

    static rw::ResourceDescriptor GetResourceDescriptor(unsigned int stackMax, unsigned int resBufferSize);

    static VolumeBBoxQuery *Initialize(const rw::Resource &resource, unsigned int stackMax, unsigned int resBufferSize);

    /**
      \brief Releases a query. The memory block it was initialized with is not freed.
    */
    // 0x82D060B8
    static void Release(VolumeBBoxQuery * /*query*/)
    {
    }

    /**
      \brief Initializes a new bounding box query with the input volumes to test and the query
      box, and resets the internal query state so that GetOverlaps starts from the beginning.
      \param inputVols  Array of pointers to the volumes to test.
      \param inputMats  Array of pointers to the parent transform of each input volume, or NULL to
                        use only the volumes' own transforms.
      \param numInputs  Number of volumes in the input array.
      \param aabb       The axis aligned bounding box to query against the input volumes.
    */
    // 0x82D060C0
    void InitQuery(const Volume **inputVols, const rw::math::vpu::Matrix44Affine **inputMats, const unsigned int numInputs, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &aabb)
    {
        // Initialize application input
        m_inputVols = inputVols;
        m_inputMats = inputMats;
        m_numInputs = numInputs;
        m_currInput = 0;

        // initialize internal buffer states
        m_stackNext = 0;
        m_primNext = 0;
        m_currVRef.volume = NULL;
        m_aggIndex = 0;
        m_curSpatialMapQuery = NULL;
        m_instVolCount = 0;

        // initialize bbox data
        m_aabb = aabb;

        // reset tagging
        m_tag = 0;
        m_numTagBits = 0;
    }

    /**
      \brief Tests whether the current query has returned all overlaps, or still has input volumes
      or references to test (GetOverlaps stopped on a full buffer).
      \return 1 if the query is finished, 0 otherwise.
    */
    // 0x82D06128
    unsigned int Finished()
    {
        if (m_currInput == m_numInputs && m_currVRef.volume == NULL && m_stackNext == 0)
        {
            return 1;
        }
        return 0;
    }
};

} // namespace collision
} // namespace rw

#endif // RW_COLLISION_VOLUMEBBOXQUERY_H
