// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The volume line query: the query's memory layout (resource descriptor, in place
/// initialization) and the line segment intersection queries (all, any and nearest
/// intersections), which walk the input volumes and their aggregate hierarchies and intersect the
/// segment with the primitives they reach.
///
/// RenderWare Physics 5.01, in the form of the later rwcollision_volumes 6.14.00
/// rwcvolumelinequery.cpp where this version matches (no input index in the results, no
/// spatial map query alignment; a full stack only prints a message). Each function's opening
/// brace is on its line in the original source.

#include <new>

#include "rw/collision/kdtree.h"
#include "rw/collision/octree.h"
#include "rw/collision/aggregate.h"
#include "rw/collision/aggregatevolume.h"
#include "rw/collision/procedural.h"
#include "rw/collision/volumelinequery.h"

namespace rw {
namespace collision {

using namespace rw::math::vpu;

enum
{
    /// The alignment of the query's memory block and of each buffer in it.
    rwcVOLUMELINEQUERYALIGNMENT = 16,

    /// The most results GetNearestIntersection gathers in one pass.
    rwcVOLUMELINEQUERYNEARESTMAXRESULTS = 5
};










































/**
  \brief In place constructor: lays out the buffers that follow the query in its memory block.

  \note This should not be called directly. Queries are created with VolumeLineQuery::Initialize
        on a preallocated memory block.

  \param stackMax         The maximum number of entries on the stack, used to process aggregate
                          volumes. It never needs to be larger than the number of aggregate
                          volumes below the top level aggregate.
  \param primsBufferSize  The size of the intermediate primitive buffer.
  \param resBufferSize    The size of the results buffer; the instanced volume buffer has the
                          same size, since every result might be instanced.
*/
// 0x8340E800
VolumeLineQuery::VolumeLineQuery(unsigned int stackMax, unsigned int primsBufferSize, unsigned int resBufferSize)
{
    m_stackMax = stackMax;
    m_primBufferSize = primsBufferSize;
    m_resBufferSize = resBufferSize;
    m_instVolMax = resBufferSize; // all the results might be instanced

    // The buffers follow the query in its memory block: the container volume stack, the primitive
    // buffer, the instanced volume buffer, the results buffer, then the spatial map query, which
    // gets the rest (it is initialized when the query is created)
    m_stackVRefBuffer = (VolRef *)((uintptr_t)this + rw::SizeAlign(sizeof(VolumeLineQuery), rwcVOLUMELINEQUERYALIGNMENT));
    m_primVRefBuffer = m_stackVRefBuffer + stackMax;
    m_instVolPool = (Volume *)(m_primVRefBuffer + primsBufferSize);
    m_resBuffer = (VolumeLineSegIntersectResult *)(m_instVolPool + resBufferSize);
    m_spatialMapQueryMem = (void *)(m_resBuffer + resBufferSize);
}





























/**
  \brief Gets the resource requirements of a query.

  \param stackMax       The maximum number of entries on the stack, used to process aggregate
                        volumes.
  \param resBufferSize  The size of the results buffer. The primitive buffer and the instanced
                        volume buffer have the same size.

  \return The size and alignment of the query's memory block.
*/
// 0x8340E858
rw::ResourceDescriptor VolumeLineQuery::GetResourceDescriptor(unsigned int stackMax, unsigned int resBufferSize)
{
    unsigned int size = 0;

    size += rw::SizeAlign(sizeof(VolumeLineQuery), rwcVOLUMELINEQUERYALIGNMENT);

    // Container volume stack
    size += sizeof(VolRef) * stackMax;

    // Intermediate primitive buffer
    size += sizeof(VolRef) * resBufferSize;

    // Instanced volume buffer
    size += sizeof(Volume) * resBufferSize;

    // Results buffer
    size += sizeof(VolumeLineSegIntersectResult) * resBufferSize;

    // Room for the largest spatial map query
    size += rw::math::fpu::Max(static_cast<unsigned int>(sizeof(KDTree::LineQuery)), static_cast<unsigned int>(sizeof(Octree::LineQuery)));

    return rw::ResourceDescriptor(size, rwcVOLUMELINEQUERYALIGNMENT);
}














/**
  \brief Initializes a memory resource as a query.

  \param resource       The memory resource the query is initialized in.
  \param stackMax       The maximum number of entries on the stack, used to process aggregate
                        volumes.
  \param resBufferSize  The size of the results buffer (and of the primitive and instanced
                        volume buffers).

  \return The query, or NULL when the resource has no memory.
*/
// 0x8340E8A0
VolumeLineQuery *VolumeLineQuery::Initialize(const rw::Resource &resource, unsigned int stackMax, unsigned int resBufferSize)
{
    VolumeLineQuery *query = new (resource.GetMemoryResource()) VolumeLineQuery(stackMax, resBufferSize, resBufferSize);

    return query;
}











/**
  \internal
  \brief Flattens the aggregate hierarchies of the input volumes into the primitive buffer and
  intersects the line segment with those primitives while there is room in the results buffer.
  Called by GetAllIntersections, GetAnyIntersection and GetNearestIntersection.

  \return The number of line intersections added to the results buffer.
*/
// 0x8340E348
unsigned int VolumeLineQuery::GetIntersections()
{
    unsigned int overflow;

    m_instVolCount = 0;
    m_resCount = 0; // reset the results buffer
    m_tag = 0;
    m_numTagBits = 0;

    // Keep going while there are volumes or primitives to process and room for results
    while ((m_currInput < m_numInputs || m_currVRef.volume || m_stackNext + m_primNext > 0) && m_resCount < m_resMax)
    {
        overflow = FALSE;

        // Flatten the volumes into the primitive buffer until it or the stack overflows
        while ((m_currInput < m_numInputs || m_currVRef.volume || m_stackNext > 0) && !overflow)
        {
            // Move the next input volume to the stack or the primitive buffer if none is being processed
            if (!m_currVRef.volume && m_stackNext == 0 && m_currInput < m_numInputs)
            {
                const Matrix44Affine *mtx;
                const Volume *vol = m_inputVols[m_currInput];

                // Skip this input volume if it is not enabled
                if (!vol->IsEnabled())
                {
                    m_currInput++;
                    continue;
                }

                // Use the input matrix array if one was given
                if (m_inputMats)
                {
                    mtx = m_inputMats[m_currInput];
                }
                else
                {
                    mtx = NULL;
                }

                // A primitive goes straight to the primitive buffer
                if (!AddVolumeRef(vol, mtx, 0, 0))
                {
#line 280
                    rwMESSAGE(("VRef stack not large enough to cope with volume hierarchy."));
                }

                m_currInput++;
            }

            // If a volume is being processed or more are on the stack
            if (m_currVRef.volume || m_stackNext)
            {
                // Get the next volume off the stack
                if (!m_currVRef.volume)
                {
                    m_currVRef = m_stackVRefBuffer[--m_stackNext];
                }

                m_tag = m_currVRef.tag;
                m_numTagBits = m_currVRef.numTagBits;

                // Process containers
                switch (m_currVRef.volume->GetType())
                {
                case rw::collision::VOLUMETYPEAGGREGATE:
                    {
                        Matrix44Affine mtx;
                        const Matrix44Affine *mtxPtr;

                        if (m_currVRef.tm)
                        {
                            mtx = (*m_currVRef.volume->GetRelativeTransform()) * (*m_currVRef.tm);
                            mtxPtr = &mtx;
                        }
                        else
                        {
                            mtxPtr = m_currVRef.volume->GetRelativeTransform();
                        }

                        Aggregate *agg = ((const AggregateVolume *)m_currVRef.volume)->GetAggregate();

                        // When the end of this aggregate has been reached, go on to the next volume reference
                        if (agg->LineIntersectionQuery(this, mtxPtr))
                        {
                            m_curSpatialMapQuery = NULL;
                            m_aggIndex = 0;            // reset for the next volume on the stack
                            m_currVRef.volume = NULL;  // get another volume reference off the stack
                        }
                        else
                        {
                            overflow = TRUE; // the primitive or stack buffer ran out of space
                        }
                    }
                    break;
                default: // add primitives to the primitive buffer
                    if (AddPrimitiveRef(m_currVRef.volume, m_currVRef.tm, m_currVRef.tag, m_currVRef.numTagBits))
                    {
                        m_currVRef.volume = NULL; // get another volume reference off the stack
                    }
                    else
                    {
                        overflow = TRUE; // the primitive buffer is full
                    }
                    break;
                }
            }
        }

        // Intersect the primitives, from the end of the primitive buffer
        while (m_primNext > 0 && m_resCount < m_resMax)
        {
            unsigned int idx = --m_primNext;
            const Volume *vol = m_primVRefBuffer[idx].volume;
            Matrix44Affine *tm = m_primVRefBuffer[idx].tm;
            VolumeLineSegIntersectResult *res = &m_resBuffer[m_resCount];

            if (vol->LineSegIntersect(m_pt1, m_pt2, tm, *res, m_fatness))
            {
                // Set the far clip for any further spatial map descents
                if (m_resultsSet != ALLLINEINTERSECTIONS)
                {
                    if (res->lineParam < m_endClipVal)
                    {
                        m_endClipVal = res->lineParam;
                    }
                }

                // The input volume the primitive came from
                res->v = m_inputVols[m_currInput - 1];

                res->vRef.volume = vol;
                if (tm)
                {
                    res->vRef.tmContents = *tm;
                    res->vRef.tm = &res->vRef.tmContents;
                }
                else
                {
                    res->vRef.tm = NULL;
                }
                res->vRef.tag = m_primVRefBuffer[idx].tag;

                // These were primitives, so each added one result
                m_resCount++;
            }
        }
    }

    return m_resCount;
}



















/**
  \brief Queries the line segment against the input volumes and adds all the intersections to
  the results buffer.

  GetAllIntersections exits when every intersection has been added or the results buffer is
  full. Then it can be called again and continues where it stopped, overwriting the results of
  the first call. Use it together with VolumeLineQuery::Finished:

  \code
  while (!lineQuery.Finished())
  {
      numRes = lineQuery.GetAllIntersections();
      results = lineQuery.GetIntersectionResultsBuffer();
      for (i = 0; i < numRes; i++)
      {
          ApplicationProcess(results[i]);
      }
  }
  \endcode

  \return The number of line intersections added to the results buffer.
*/
// 0x8340E788
unsigned int VolumeLineQuery::GetAllIntersections()
{
    m_resultsSet = ALLLINEINTERSECTIONS;

    // Use the whole results buffer
    m_resMax = m_resBufferSize;

    return GetIntersections();
}








/**
  \brief Queries the line segment against the input volumes and returns as soon as one
  intersection is found.

  \return The intersection result, or NULL if there is none.
*/
// 0x8340E7A0
VolumeLineSegIntersectResult *VolumeLineQuery::GetAnyIntersection()
{
    m_resultsSet = ANYLINEINTERSECTION;

    // Only one result is needed
    m_resMax = 1;

    if (GetIntersections())
    {
        return m_resBuffer;
    }
    else
    {
        return NULL;
    }
}







/**
  \brief Queries the line segment against the input volumes and returns the intersection
  nearest to the start of the segment.

  \return The nearest intersection result, copied to the start of the results buffer, or NULL
          if there is none.
*/
// 0x8340E908
VolumeLineSegIntersectResult *VolumeLineQuery::GetNearestIntersection()
{
    VolumeLineSegIntersectResult result;
    unsigned int found = FALSE;

    // This may be used to clip the spatial map descents
    m_resultsSet = NEARESTLINEINTERSECTION;

    // Gather the results in small batches
    m_resMax = rw::math::fpu::Min(static_cast<unsigned int>(rwcVOLUMELINEQUERYNEARESTMAXRESULTS), m_resBufferSize);

    // Get all the intersections and keep the nearest one
    while (!Finished())
    {
        unsigned int numRes = GetIntersections();

        for (unsigned int i = 0; i < numRes; i++)
        {
            if (found)
            {
                if (m_resBuffer[i].lineParam < result.lineParam)
                {
                    result = m_resBuffer[i];

                    // Set the clipping value for any further spatial map descents
                    m_endClipVal = result.lineParam;
                }
            }
            else
            {
                result = m_resBuffer[i];
                found = TRUE;
            }
        }
    }

    // Return the nearest result at the start of the results buffer
    if (found)
    {
        m_resBuffer[0] = result;
        return m_resBuffer;
    }
    else
    {
        return NULL;
    }
}

} // namespace collision
} // namespace rw
