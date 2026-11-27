// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The volume bounding box query: the query's memory layout (resource descriptor, in place
/// initialization) and GetOverlaps, which walks the input volumes and their aggregate hierarchies
/// and collects the primitives whose bounding boxes overlap the query box.
///
/// RenderWare Physics 5.01, in the form of the later rwcollision_volumes 6.14.00
/// rwcvolumebboxquery.cpp where this version matches (it has no status flags: a full stack only
/// prints a message). Each function's opening brace is on its line in the original source.

#include <new>

#include "rw/collision/kdtree.h"
#include "rw/collision/octree.h"
#include "rw/collision/aggregate.h"
#include "rw/collision/aggregatevolume.h"
#include "rw/collision/procedural.h"
#include "rw/collision/trianglekdtreeprocedural.h"
#include "rw/collision/volumebboxquery.h"

namespace rw {
namespace collision {

using namespace rw::math::vpu;

/// The alignment of the query's memory block and of each buffer in it.
enum
{
    rwcVOLUMEBBOXALIGNMENT = 16
};










































/**
  \brief In place constructor: lays out the buffers that follow the query in its memory block.

  \note This should not be called directly. Queries are created with VolumeBBoxQuery::Initialize
        on a preallocated memory block.

  \param stackMax           The maximum number of entries on the stack, used to process aggregate
                            volumes. It never needs to be larger than the number of aggregate
                            volumes below the top level aggregate.
  \param instVolBufferSize  The maximum number of volumes that can be instanced from a procedural
                            container.
  \param primsBufferSize    The size of the primitive (results) buffer. GetOverlaps exits when it
                            is full.
*/
// 0x83410228
VolumeBBoxQuery::VolumeBBoxQuery(unsigned int stackMax, unsigned int instVolBufferSize, unsigned int primsBufferSize)
{
    m_stackMax = stackMax;
    m_primBufferSize = primsBufferSize;
    m_instVolMax = instVolBufferSize;

    // The buffers follow the query in its memory block: the container volume stack, the instanced
    // volume buffer, the results buffer, then the spatial map query, which gets the rest (it is
    // initialized when the query is created)
    m_stackVRefBuffer = (VolRef *)((uintptr_t)this + rw::SizeAlign(sizeof(VolumeBBoxQuery), rwcVOLUMEBBOXALIGNMENT));
    m_instVolPool = (Volume *)(m_stackVRefBuffer + stackMax);
    m_primVRefBuffer = (VolRef *)(m_instVolPool + instVolBufferSize);
    m_spatialMapQueryMem = (void *)(m_primVRefBuffer + primsBufferSize);
}




























/**
  \brief Gets the resource requirements of a query.

  \param stackMax       The maximum number of entries on the stack, used to process aggregate
                        volumes.
  \param resBufferSize  The size of the results buffer. The instanced volume buffer has the same
                        size, since at most every result was instanced.

  \return The size and alignment of the query's memory block.
*/
// 0x83410270
rw::ResourceDescriptor VolumeBBoxQuery::GetResourceDescriptor(unsigned int stackMax, unsigned int resBufferSize)
{
    unsigned int size = 0;

    size += rw::SizeAlign(sizeof(VolumeBBoxQuery), rwcVOLUMEBBOXALIGNMENT);

    size += sizeof(VolRef) * stackMax;

    size += sizeof(VolRef) * resBufferSize;

    size += sizeof(Volume) * resBufferSize;

    // Room for the largest spatial map query
    size += rw::math::fpu::Max(static_cast<unsigned int>(sizeof(KDTree::BBoxQuery)), static_cast<unsigned int>(sizeof(Octree::BBoxQuery)));

    return rw::ResourceDescriptor(size, rwcVOLUMEBBOXALIGNMENT);
}




















/**
  \brief Initializes a memory resource as a query.

  \param resource       The memory resource the query is initialized in.
  \param stackMax       The maximum number of entries on the stack, used to process aggregate
                        volumes.
  \param resBufferSize  The size of the results buffer (and of the instanced volume buffer).

  \return The query, or NULL when the resource has no memory.
*/
// 0x834102C8
VolumeBBoxQuery *VolumeBBoxQuery::Initialize(const rw::Resource &resource, unsigned int stackMax, unsigned int resBufferSize)
{
    VolumeBBoxQuery *query = new (resource.GetMemoryResource()) VolumeBBoxQuery(stackMax, resBufferSize, resBufferSize);

    return query;
}












/**
  \brief Determines whether a matrix is the identity, using a very strict condition.

  \note This assumes orthonormality.
  \note Forced inline: GetOverlaps has it inlined and the unreferenced out of line copy is still
        emitted, as __forceinline does here (plain inline is not inlined into GetOverlaps).
*/
// 0x83410320
static __forceinline unsigned int IsIdentity(const Matrix44Affine &m)
{
    return static_cast<unsigned int>(
        rw::math::fpu::Abs(float(m.GetX().GetX()) - 1.0f) < EPSILON &&
        rw::math::fpu::Abs(float(m.GetY().GetY()) - 1.0f) < EPSILON &&
        static_cast<float>(MagnitudeSquared(m.GetW())) < MINIMUM_RECIPROCAL);
}



















/**
  \brief Queries the query box against the input volumes and adds the overlapping primitives to
  the results buffer.

  GetOverlaps exits when every overlap has been added or the results buffer is full. Then it can
  be called again and continues where it stopped, overwriting the results of the first call. Use
  it together with VolumeBBoxQuery::Finished:

  \code
  while (!bboxQuery.Finished())
  {
      numRes = bboxQuery.GetOverlaps();
      results = bboxQuery.GetOverlapResultsBuffer();
      for (i = 0; i < numRes; i++)
      {
          ApplicationProcess(results[i]);
      }
  }
  \endcode

  \return The number of overlaps added to the results buffer.
*/
// 0x834103A8
unsigned int VolumeBBoxQuery::GetOverlaps()
{
    unsigned int overflow;

    m_primNext = 0; // reset the results buffer
    m_instVolCount = 0;
    m_numTagBits = 0;

    overflow = FALSE;

    // More to do on the stack and space in the primitive buffer
    while ((m_currInput < m_numInputs || m_currVRef.volume || m_stackNext > 0) && !overflow)
    {
        // Move the next input volume to the stack or the primitive buffer if none is being processed
        if (!m_currVRef.volume && m_stackNext == 0 && m_currInput < m_numInputs)
        {
            const Matrix44Affine *mtx;
            AABBoxTemplate<Matrix44Affine, Vector3, AABBoxMemoryDumpPolicy> bb;
            const Volume *vol = m_inputVols[m_currInput];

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

            vol->GetBBox(mtx, 0, bb);

            // If overlapping, add it to the volume stack (a primitive goes straight to the primitive buffer)
            if (m_aabb.Overlaps(bb))
            {
                if (!AddVolumeRef(vol, mtx, bb, 0, 0))
                {
#line 319
                    rwMESSAGE(("VRef stack not large enough to cope with volume hierarchy."));
                }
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

                        // For efficiency, an identity matrix is passed as a NULL pointer
                        if (IsIdentity(*mtxPtr))
                        {
                            mtxPtr = NULL;
                        }
                    }

                    Aggregate *agg = ((const AggregateVolume *)m_currVRef.volume)->GetAggregate();

                    // When the end of this aggregate has been reached, go on to the next volume reference
                    if (agg->BBoxOverlapQuery(this, mtxPtr))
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
                if (AddPrimitiveRef(m_currVRef.volume, m_currVRef.tm, m_currVRef.bBox, m_currVRef.tag, m_currVRef.numTagBits))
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

    return m_primNext; // the number of primitives
}

} // namespace collision
} // namespace rw
