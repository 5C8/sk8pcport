// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The volume-volume query: the query's memory layout (resource descriptor, in place
/// initialization with its two internal bounding box queries), the primitive pair bounding box
/// overlaps of a query volume against the input volumes, and their primitive intersections.
///
/// RenderWare Physics 5.01, in the form of the later rwcollision_volumes 6.14.00
/// rwcvolumevolumequery.cpp where this version matches (no bent normal or convexity parameters,
/// no metrics). Each function's opening brace is on its line in the original source.

#include <new>

#include "rw/collision/aggregate.h"
#include "rw/collision/volumebboxquery.h"

#include "rw/collision/primitivepairquery.h"
#include "rw/collision/volumevolumequery.h"

#include "rw/collision/aggregatevolume.h"
#include "rw/collision/procedural.h"

namespace rw {
namespace collision {

using namespace rw::math::vpu;

/// The bounding box of the collision library (the template has no shorter name in this version).
typedef AABBoxTemplate<Matrix44Affine, Vector3, AABBoxMemoryDumpPolicy> AABBox;

/// The alignment of the query's memory block and of each buffer in it.
enum
{
    rwcVOLUMEVOLUMEALIGNMENT = 16
};













/**
  \brief In place constructor: lays out the two bounding box queries and the buffers that follow
  the query in its memory block.

  \note This should not be called directly. Queries are created with
        VolumeVolumeQuery::Initialize on a preallocated memory block.

  \param stackSize      The maximum number of entries on the stack of the bounding box queries.
  \param resBufferSize  The size of the result buffers.
*/
// 0x8340FB28
VolumeVolumeQuery::VolumeVolumeQuery(unsigned int stackSize, unsigned int resBufferSize)
{
    unsigned int size;

    m_volRefPairBufferSize = resBufferSize;

    // First bounding box query
    size = rw::SizeAlign(sizeof(VolumeVolumeQuery), rwcVOLUMEVOLUMEALIGNMENT);
    m_bBoxQueryAtoB = (VolumeBBoxQuery *)((uintptr_t)this + size);

    // Second bounding box query
    size = VolumeBBoxQuery::GetResourceDescriptor(stackSize, resBufferSize).GetMemoryResourceDescriptor().GetSize();
    m_bBoxQueryBtoA = (VolumeBBoxQuery *)((uintptr_t)m_bBoxQueryAtoB + size);

    // Overlaps buffer
    m_volRefPairBuffer = (VolRefPair *)((uintptr_t)m_bBoxQueryBtoA + size);

    // Intersections buffer
    size = sizeof(VolRefPair) * m_volRefPairBufferSize;
    m_intersectionBuffer = (PrimitivePairIntersectResult *)((uintptr_t)m_volRefPairBuffer + size);
    m_intersectionBufferMaxSize = (int)m_volRefPairBufferSize;

    // Instancing scratch memory of the primitive tests
    size = sizeof(PrimitivePairIntersectResult) * resBufferSize;
    m_instancingSPR = (GPInstance *)((uintptr_t)m_intersectionBuffer + size);

    m_cullTable = NULL;
}













/**
  \brief Gets the resource requirements of a query.

  \param stackSize      The maximum number of entries on the stack of the bounding box queries.
  \param resBufferSize  The size of the result buffers: the bounding box overlaps and the
                        primitive intersections.

  \return The size and alignment of the query's memory block.
*/
// 0x8340FC58
rw::ResourceDescriptor VolumeVolumeQuery::GetResourceDescriptor(unsigned int stackSize, unsigned int resBufferSize)
{
    unsigned int size = 0;

    size += rw::SizeAlign(sizeof(VolumeVolumeQuery), rwcVOLUMEVOLUMEALIGNMENT);

    // The two internal bounding box queries
    size += 2 * VolumeBBoxQuery::GetResourceDescriptor(stackSize, resBufferSize).GetMemoryResourceDescriptor().GetSize();

    size += sizeof(VolRefPair) * resBufferSize;

    size += sizeof(PrimitivePairIntersectResult) * resBufferSize;

    // One more instance: the first entry is special (see PrimitiveBatchIntersect)
    size += sizeof(GPInstance) * (resBufferSize + 1);

    return rw::ResourceDescriptor(size, rwcVOLUMEVOLUMEALIGNMENT);
}

















/**
  \brief Initializes a memory resource as a query, with its two internal bounding box queries.

  \param resource       The memory resource the query is initialized in.
  \param stackSize      The maximum number of entries on the stack of the bounding box queries.
  \param resBufferSize  The size of the result buffers.

  \return The query.
*/
// 0x8340FBB8
VolumeVolumeQuery *VolumeVolumeQuery::Initialize(const rw::Resource &resource, unsigned int stackSize, unsigned int resBufferSize)
{
    VolumeVolumeQuery *query = new (resource.GetMemoryResource()) VolumeVolumeQuery(stackSize, resBufferSize);

    // Initialize the two internal bounding box queries
    VolumeBBoxQuery::Initialize(rw::Resource(query->m_bBoxQueryAtoB), stackSize, resBufferSize);
    VolumeBBoxQuery::Initialize(rw::Resource(query->m_bBoxQueryBtoA), stackSize, resBufferSize);

    return query;
}

















/**
  \brief Gets the primitive pairs of the query volume and the input volumes whose bounding boxes
  overlap.

  For each input volume the smaller of the two volumes' boxes is queried against the larger
  volume first, then the box of those overlaps against the smaller volume; the overlapping pairs
  go to the overlaps buffer as one VolRef1xN entry per primitive of the smaller volume. Exits
  when every input volume has been tested or the overlaps buffer is full. Overlaps may be missed
  if a buffer of the internal bounding box queries overflows.

  \return The number of primitive pair bounding box overlaps.
*/
// 0x8340FCC0
unsigned int VolumeVolumeQuery::GetPrimitiveBBoxOverlaps()
{
    AABBox queryVolBBox, inputVolBBox, *smallBBox, bigBBox;
    unsigned int i, j, numResSmallToBig, numResBigToSmall;
    VolRef *resSmallToBig, *resBigToSmall;
    const Volume *bigVolPtr, *smallVolPtr;
    const Matrix44Affine *bigVolMtxPtr, *smallVolMtxPtr;
    float queryVolVolume, inputVolVolume;
    Vector3 paddingVector(m_padding, m_padding, m_padding);

    // Get the bounding box of the query volume
    m_queryVol->GetBBox(m_queryMtx, 0, queryVolBBox);
    // Its volume decides which of the two volumes is the smaller (the product of the extents)
    queryVolVolume = (static_cast<float>(queryVolBBox.m_max.GetZ()) - static_cast<float>(queryVolBBox.m_min.GetZ())) *
                     (static_cast<float>(queryVolBBox.m_max.GetY()) - static_cast<float>(queryVolBBox.m_min.GetY())) *
                     (static_cast<float>(queryVolBBox.m_max.GetX()) - static_cast<float>(queryVolBBox.m_min.GetX()));
    queryVolBBox.m_min -= paddingVector;
    queryVolBBox.m_max += paddingVector;

    // Get the result buffers
    resSmallToBig = m_bBoxQueryAtoB->GetOverlapResultsBuffer();
    resBigToSmall = m_bBoxQueryBtoA->GetOverlapResultsBuffer();

    // The free space of the overlaps buffer, in bytes
    unsigned int bufferBytesAvailable = m_volRefPairBufferSize * sizeof(VolRefPair);
    m_volRefPairCount = 0;
    m_volRef1xNCount = 0;

    // The overlaps buffer holds variable sized VolRef1xN entries
    VolRef1xN *curRef1xN = (VolRef1xN *)m_volRefPairBuffer;

    while (bufferBytesAvailable >= sizeof(VolRef1xN) && m_currInput < m_numInputs)
    {
        // Start by assuming the query volume is the larger one
        bigVolPtr = m_queryVol;
        bigVolMtxPtr = m_queryMtx;
        smallVolPtr = m_inputVols[m_currInput];
        smallBBox = &inputVolBBox;

        // Use the input matrix array if one was given
        if (m_inputMats)
        {
            smallVolMtxPtr = m_inputMats[m_currInput];
        }
        else
        {
            smallVolMtxPtr = NULL;
        }

        // Get the bounding box of the input volume
        smallVolPtr->GetBBox(smallVolMtxPtr, 0, inputVolBBox);
        inputVolVolume = (static_cast<float>(inputVolBBox.m_max.GetZ()) - static_cast<float>(inputVolBBox.m_min.GetZ())) *
                         (static_cast<float>(inputVolBBox.m_max.GetY()) - static_cast<float>(inputVolBBox.m_min.GetY())) *
                         (static_cast<float>(inputVolBBox.m_max.GetX()) - static_cast<float>(inputVolBBox.m_min.GetX()));
        inputVolBBox.m_min -= paddingVector;
        inputVolBBox.m_max += paddingVector;

        unsigned int volumesGotSwapped = FALSE;

        // Always query with the smaller box first, so swap if the query volume is not the larger
        if (queryVolVolume < inputVolVolume)
        {
            bigVolPtr = smallVolPtr;
            bigVolMtxPtr = smallVolMtxPtr;
            smallVolPtr = m_queryVol;
            smallVolMtxPtr = m_queryMtx;
            smallBBox = &queryVolBBox;
            volumesGotSwapped = TRUE;
        }

        // Query the larger volume with the smaller box (the larger volume's transform goes in as a
        // one entry matrix array, or no array without a transform)
        m_bBoxQueryAtoB->InitQuery(&bigVolPtr, bigVolMtxPtr == NULL ? NULL : &bigVolMtxPtr, 1, *smallBBox);

        // Get all the overlaps
        numResSmallToBig = m_bBoxQueryAtoB->GetOverlaps();

        // Warn if the query did not finish (it is not reentered)
        if (!m_bBoxQueryAtoB->Finished())
        {
            rwMESSAGE(("In VolumeVolumeQuery, BBox Overlaps didn't finish due to buffer size being too small."));
        }

        // Continue if there are any overlaps
        if (numResSmallToBig)
        {
            // Build the bounding box of the results
            bigBBox = resSmallToBig[0].bBox;
            for (i = 1; i < numResSmallToBig; i++)
            {
                bigBBox = Union(bigBBox, resSmallToBig[i].bBox);
            }
            // Padded like the other boxes
            bigBBox.m_min -= paddingVector;
            bigBBox.m_max += paddingVector;

            // Initialize the second bounding box query: the box of those primitives against the
            // smaller volume
            m_bBoxQueryBtoA->InitQuery(&smallVolPtr,
                                       &smallVolMtxPtr,
                                       1,
                                       bigBBox);

            // Get the second set of overlaps
            numResBigToSmall = m_bBoxQueryBtoA->GetOverlaps();

            // Warn if the query did not finish (it is not reentered); as shipped, this tests the
            // first query again
            if (!m_bBoxQueryAtoB->Finished())
            {
                rwMESSAGE(("In VolumeVolumeQuery, BBox Overlaps didn't finish due to buffer size being too small."));
            }

            j = 0;
            while (j < numResBigToSmall && bufferBytesAvailable >= sizeof(VolRef1xN))
            {
                AABBox bb1 = resBigToSmall[j].bBox;
                bb1.m_min -= paddingVector;
                bb1.m_max += paddingVector;

                // An entry without references is never added to the list, so the entry can be
                // filled in place
                curRef1xN->vRefsNCount = 0;
                curRef1xN->volumesSwapped = volumesGotSwapped;
                curRef1xN->vRef1 = &resBigToSmall[j];

                // The base size of the entry (without its first reference)
                bufferBytesAvailable -= (sizeof(VolRef1xN) - sizeof(VolRef *));

                i = 0;
                while (i < numResSmallToBig && bufferBytesAvailable >= sizeof(VolRef *))
                {
                    if (!m_cullTable ||
                        !m_cullTable->GetBit(resBigToSmall[j].volume->GetGroup(), resSmallToBig[i].volume->GetGroup()))
                    {
                        if (resSmallToBig[i].bBox.Overlaps(bb1))
                        {
                            curRef1xN->vRefsN[curRef1xN->vRefsNCount] = &resSmallToBig[i];
                            curRef1xN->vRefsNCount++;
                            m_volRefPairCount++;
                            bufferBytesAvailable -= sizeof(VolRef *);
                        }
                    }
                    i++;
                }

                if (curRef1xN->vRefsNCount > 0)
                {
                    curRef1xN = (VolRef1xN *)((uintptr_t)curRef1xN + sizeof(VolRef1xN) + sizeof(VolRef *) * (curRef1xN->vRefsNCount - 1));
                    m_volRef1xNCount++;
                }
                else
                {
                    // The entry was not used: give its size back
                    bufferBytesAvailable += (sizeof(VolRef1xN) - sizeof(VolRef *));
                }
                j++;
            }
        }

        m_currInput++;
    }

    return m_volRefPairCount;
}














/**
  \brief Gets the primitive pair intersections of the query volume and the input volumes.

  Runs GetPrimitiveBBoxOverlaps (its results stay available through GetOverlapResultsBuffer and
  GetNumOverlaps), then the primitive tests of the overlapping pairs. Exits when every
  intersection has been added or the results buffer is full.

  \return The number of primitive pair intersections.
*/
// 0x834101D0
unsigned int VolumeVolumeQuery::GetPrimitiveIntersections()
{
    GetPrimitiveBBoxOverlaps();

    int intersectionCount = PrimitiveBatchIntersect(m_intersectionBuffer,
                                                    m_intersectionBufferMaxSize,
                                                    m_instancingSPR,
                                                    m_volRefPairBuffer,
                                                    (int)m_volRef1xNCount,
                                                    m_padding);

    return (unsigned int)intersectionCount;
}

} // namespace collision
} // namespace rw
