// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The volume-volume query: finds the bounding box overlaps and the primitive intersections of
/// one query volume against a set of input volumes.
///
/// Written as the reference (rwcollision_volumes 6.14.00 volumevolumequery.h) where this version
/// matches; this version has no bent-normal or convexity parameters.

#ifndef RW_COLLISION_VOLUMEVOLUMEQUERY_H
#define RW_COLLISION_VOLUMEVOLUMEQUERY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/bittable/bittable.h"
#include "rw/core/resource/resourcetarget.h"
#include "rw/math/vpu/matrix44affine.h"

namespace rw {
namespace collision {

struct GPInstance;
struct PrimitivePairIntersectResult;
struct VolRef1xN;
struct VolRefPair;
class Volume;
class VolumeBBoxQuery;

/**
A volume-volume collision query. Initialize lays out the query and its result buffers in one
memory block; InitQuery then sets up one query (a volume against many), and
GetPrimitiveBBoxOverlaps / GetPrimitiveIntersections run it.
*/
class VolumeVolumeQuery
{
public:
    const Volume **m_inputVols;
    const rw::math::vpu::Matrix44Affine **m_inputMats;
    unsigned int m_numInputs;
    unsigned int m_currInput;
    const rw::BitTable *m_cullTable;
    float m_padding;
    VolRefPair *m_volRefPairBuffer;
    unsigned int m_volRefPairCount;
    unsigned int m_volRefPairBufferSize;
    VolRef1xN *m_volRef1xNBuffer;
    unsigned int m_volRef1xNCount;
    GPInstance *m_instancingSPR;
    PrimitivePairIntersectResult *m_intersectionBuffer;
    int m_intersectionBufferMaxSize;
    const Volume *m_queryVol;
    const rw::math::vpu::Matrix44Affine *m_queryMtx;
    VolumeBBoxQuery *m_bBoxQueryAtoB;
    VolumeBBoxQuery *m_bBoxQueryBtoA;

    VolumeVolumeQuery(unsigned int stackSize, unsigned int resBufferSize);

    unsigned int GetPrimitiveBBoxOverlaps();

    unsigned int GetPrimitiveIntersections();

    static rw::ResourceDescriptor GetResourceDescriptor(unsigned int stackSize, unsigned int resBufferSize);

    static VolumeVolumeQuery *Initialize(const rw::Resource &resource, unsigned int stackSize, unsigned int resBufferSize);

    static void Release(VolumeVolumeQuery *);

    VolRefPair *GetOverlapResultsBuffer() const;

    unsigned int GetNumOverlaps() const;

    /**
      \brief Gets the volume-volume intersection results buffer.
      \return The internally assigned PrimitivePairIntersectResult buffer.
    */
    // 0x82D063F8
    PrimitivePairIntersectResult *GetIntersectionResultsBuffer() const
    {
        return m_intersectionBuffer;
    }

    /**
      \brief Initializes a specific volume-volume query: in general one volume queried against
      many. Initialize must have been called before, to lay out the query buffers.
      \param inputVols  Array of pointers to the volumes to test.
      \param inputMats  Array of pointers to the parent transforms of the input volumes (NULL: no
                        transforms; a NULL entry: no transform for that volume).
      \param numInputs  Number of volumes in the input array.
      \param queryVol   The volume queried against the input volumes.
      \param queryMtx   Transform of the query volume (NULL: no transform).
      \param cullTable  Optional culling table of volume groups that do not collide.
      \param padding    Collision is detected between surfaces up to this distance apart.
    */
    // 0x83439BE0
    void InitQuery(const Volume **inputVols, const rw::math::vpu::Matrix44Affine **inputMats, const unsigned int numInputs, const Volume *queryVol, const rw::math::vpu::Matrix44Affine *queryMtx, const rw::BitTable *cullTable, float padding)
    {
        // Initialize application input
        m_inputVols = inputVols;
        m_inputMats = inputMats;
        m_numInputs = numInputs;
        m_currInput = 0;

        // Initialize internal buffer states
        m_volRefPairCount = 0;
        m_queryVol = queryVol;
        m_queryMtx = queryMtx;

        m_padding = padding;

        m_cullTable = cullTable;
    }
};

} // namespace collision
} // namespace rw

#endif // RW_COLLISION_VOLUMEVOLUMEQUERY_H
