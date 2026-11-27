// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The clustered mesh: a procedural aggregate of triangles and quads compressed into clusters, with
/// a KDTree spatial map (creation, validity check, unit decoding, line and box queries, arena
/// callbacks).
///
/// A cluster holds the vertices of one part of the mesh and its units (triangles and quads, with
/// optional edge angles and group and surface ids). A KDTree leaf entry is the index of a cluster
/// and the byte offset of a unit in it; the units of a leaf follow each other in the clusters.
///
/// Written as the reference (rwcollision_volumes 6.14.00 rwcclusteredmeshbase.cpp,
/// rwcclusteredmeshcluster.cpp, clusteredmeshbase_methods.h and clusteredmeshcluster_methods.h)
/// where this version matches. Each function's opening brace is on its line in the original source
/// (blank stretches keep that layout), which puts every assert and message on the line the binary
/// passes.

#include "rw/collision/aabbox.h"
#include "rw/math/vpu/matrix44affine.h"

namespace rw {
namespace collision {

/// The per-node data of the KD-tree walk in ClusteredMesh::IsValid: the index of the parent branch
/// node and the node's bounding box (the KD-tree's box, split at each branch).
struct ClusteredMeshValidityCheckNodeData
{
    unsigned int parent;
    AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> bbox;
};

} // namespace collision
} // namespace rw

#include "rw/collision/clusteredmesh.h"
#include "rw/collision/kdtree.h"
#include "rw/collision/triangle.h"
#include "rw/collision/volumebboxquery.h"
#include "rw/collision/volumelinequery.h"
#include "rw/core/arena/arena.h"
#include "rw/core/base/rwptr/ptrnative.h"
#include "rw/math/fpu/constants.h"

#include <new>
#include <time.h>

namespace rw {
namespace collision {

/// The bounding box of the collision library (the template has no shorter name in this version).
typedef AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> AABBox;

// ***********************************************************************************************************
// AllocationHelper
//
// Initialize carves the clustered mesh, its KDTree, its cluster offsets and its clusters out of the
// one block of memory GetResourceDescriptor describes, one after another:
//     ClusteredMesh                   classSize bytes
//     KDTree and its branch nodes      aligned to CLUSTEREDMESH_ALIGNMENT
//     cluster offsets                  maxClusters, aligned to CLUSTEREDMESH_ALIGNMENT
//     clusters                         clusterDataSize bytes, aligned to CLUSTEREDMESH_ALIGNMENT
// ***********************************************************************************************************

/// Carves aligned blocks out of a resource's memory one after another: mem is the address of the
/// next free byte.
class AllocationHelper
{
public:
    unsigned int mem;

    AllocationHelper(rw::Resource res);

    // Defined in rwcclusteredmesh.cpp; the binary has the void and unsigned int instances.
    template <class T>
    void SubAlloc(T *&result, unsigned int size, unsigned int alignment);

    void *SubAlloc(unsigned int size, unsigned int alignment);
};

#line 49

/**
  \brief Starts allocating at the start of the main memory block of a resource.
  \param res  The resource to carve up.
*/
// 0x83413410
AllocationHelper::AllocationHelper(rw::Resource res)
{
    mem = reinterpret_cast<unsigned int>(res.GetMemoryResource());
}






















/**
  \brief Allocates an aligned block: mem is rounded up to a multiple of the alignment, and the
         block starts there.
  \param result     Receives the address of the block.
  \param size       The size of the block in bytes.
  \param alignment  The alignment of the block (a power of 2).
*/
// 0x83412F48: SubAlloc<void>
// 0x83412F78: SubAlloc<unsigned int>
template <class T>
void AllocationHelper::SubAlloc(T *&result, unsigned int size, unsigned int alignment)
{
    mem = (mem + alignment - 1) & ~(alignment - 1);
    result = reinterpret_cast<T *>(mem);
    mem += size;
}

/**
  \brief Allocates an aligned block.
  \param size       The size of the block in bytes.
  \param alignment  The alignment of the block (a power of 2; 1 for none).
  \return           The address of the block.
*/
// 0x83413428
void *AllocationHelper::SubAlloc(unsigned int size, unsigned int alignment)
{
    void *p;
    SubAlloc(p, size, alignment);
    return p;
}

} // namespace collision
} // namespace rw

// ***********************************************************************************************************
// Defines + Enums + Consts

/// The alignment of a clustered mesh, of its KDTree and of its arrays.
#define CLUSTEREDMESH_ALIGNMENT 16

/// The alignment of the clusters (the offset of each cluster from the previous one is a multiple).
#define rwcCLUSTEREDMESHCLUSTER_ALIGNMENT 16

/// The unit of the cluster's normalStart and unitDataStart: they are counted in quadwords from the
/// start of the vertex data.
#define rwcCLUSTEREDMESHCLUSTER_VERTEXDATA_ALIGNMENT 16

/// The settings of a new clustered mesh: one-sided triangles, default edge angle 128, 1 byte group
/// and surface ids, default ids 0.
#define DEFAULT_FLAGS rw::collision::CMFLAG_ONESIDED
#define DEFAULT_EDGEANGLE 128
#define DEFAULT_GROUPIDSIZE 1
#define DEFAULT_GROUPID 0
#define DEFAULT_SURFACEIDSIZE 1
#define DEFAULT_SURFACEID 0

// ***********************************************************************************************************
// Static Variables

/// The function table of the clustered mesh aggregate type (the m_vTable of every ClusteredMesh;
/// Fixup sets it again in a clustered mesh read from an arena): the object type, the size, the
/// alignment, whether it is procedural (it is), the update, and the line and box queries. The
/// aggregate's virtual functions reach the clustered mesh through it.
static rw::collision::Aggregate::VTable ClusteredMesh_vTable =
{
    rw::collision::RWCOBJECTTYPE_CLUSTEREDMESH,
    static_cast<unsigned int (rw::collision::Aggregate::*)()>(&rw::collision::ClusteredMesh::GetSizeThis),
    CLUSTEREDMESH_ALIGNMENT,
    TRUE,
    static_cast<void (rw::collision::Aggregate::*)()>(&rw::collision::ClusteredMesh::UpdateThis),
    static_cast<unsigned int (rw::collision::Aggregate::*)(rw::collision::VolumeLineQuery *, const rw::math::vpu::Matrix44Affine *)>(&rw::collision::ClusteredMesh::LineIntersectionQueryThis),
    static_cast<unsigned int (rw::collision::Aggregate::*)(rw::collision::VolumeBBoxQuery *, const rw::math::vpu::Matrix44Affine *)>(&rw::collision::ClusteredMesh::BBoxOverlapQueryThis)
};

namespace rw {
namespace collision {

// ***********************************************************************************************************
// Static Functions


/**
Gets the resource requirements of a ClusteredMesh object.

\param  maxClusters                   maximum number of clusters
\param  clusterDataSize               total size of all the cluster data (not including the array of
                                      offsets)
\param  numBranchNodes                number of branch nodes in the kdtree.
\param  maxUnits                      maximum number of units.  This parameter is only checked.
\param  bbox                          region of space containing the mesh.  This parameter is ignored.
\param  vertexCompressionGranularity  this doesn't affect the size.
\param  classSize                     size of clustered mesh.

\return a resource descriptor for the memory requirements of the proposed ClusteredMesh object.
*/
// 0x83415100
rw::ResourceDescriptor ClusteredMesh::GetResourceDescriptor(unsigned int maxClusters, unsigned int clusterDataSize, unsigned int numBranchNodes, unsigned int maxUnits, const AABBox &bbox, float vertexCompressionGranularity, unsigned int classSize)
{
    (void)vertexCompressionGranularity;

    rwASSERTM(maxUnits >= maxClusters, ("The max number of units %d must not be more than the max number of clusters %d.", maxUnits, maxClusters));

    rwASSERTM(maxUnits < 1000*maxClusters, ("Given that the maximum number of vertices per cluster is 256, it is unlikely that you could fit units %d into %d clusters.", maxUnits, maxClusters));

    rw::ResourceDescriptor kdtree = KDTree::GetResourceDescriptor(numBranchNodes, maxUnits, bbox);

    // The KDTree is carved out of the same block, with the clustered mesh's alignment.
    rwASSERTM(kdtree.GetAlignment() <= CLUSTEREDMESH_ALIGNMENT, ("KDtree alignment is more strict that clustered mesh."));

    // This is the order of things in the memory chunk.
    unsigned int size = rw::SizeAlign(classSize, CLUSTEREDMESH_ALIGNMENT);
    size += rw::SizeAlign(kdtree.GetSize(), CLUSTEREDMESH_ALIGNMENT);
    size += rw::SizeAlign(maxClusters*sizeof(unsigned int), CLUSTEREDMESH_ALIGNMENT);
    size += clusterDataSize;

    return rw::ResourceDescriptor(size, CLUSTEREDMESH_ALIGNMENT);
}


/**
Creates a new clustered mesh object using the specified resource.

\note The parameters you pass to this API must match the ones passed to the GetResourceDescriptor from
which the resource was allocated.

\param  resource                      memory for the clustered mesh (see GetResourceDescriptor)
\param  maxClusters                   maximum number of clusters
\param  clusterDataSize               total size of all the cluster data (not including the array of
                                      offsets)
\param  numBranchNodes                number of branch nodes in the kdtree
\param  maxUnits                      maximum number of units (triangle, quad, trilist, etc) this
                                      clustered mesh can hold.
\param  bbox                          region of space containing the mesh.  This is used to initialize
                                      the spatial map.
\param  vertexCompressionGranularity  the size of one step of the compressed vertices.
\param  classSize                     size of clustered mesh

The new clustered mesh has no clusters yet: AllocateNextCluster adds them, and counts their units
(UpdateThis copies the bounding box of the KDTree into the aggregate).

\return The new ClusteredMesh.
*/
// 0x83415290
ClusteredMesh *ClusteredMesh::Initialize(const rw::Resource &resource, unsigned int maxClusters, unsigned int clusterDataSize, unsigned int numBranchNodes, unsigned int maxUnits, const AABBox &bbox, float vertexCompressionGranularity, unsigned int classSize)
{
    // The clustered mesh, its KDTree and its arrays are all aligned the same way.
    rwASSERTALIGN(resource.GetMemoryResource(), CLUSTEREDMESH_ALIGNMENT);

    AllocationHelper heap(resource);

    // allocate mesh (the placement new constructs the aggregate part, with the tag bits of
    // maxUnits children; the rest is set below)
    Aggregate *agg = new (heap.SubAlloc(classSize, 1)) Aggregate(maxUnits, &ClusteredMesh_vTable);
    ClusteredMesh *mesh = static_cast<ClusteredMesh *>(agg);

    // allocate kdtree
    rw::ResourceDescriptor rd = KDTree::GetResourceDescriptor(numBranchNodes, maxUnits, bbox);
    mesh->mKDTree = KDTree::Initialize(rw::Resource(heap.SubAlloc(rd.GetSize(), rd.GetAlignment())), numBranchNodes, maxUnits, bbox);

    // allocate cluster offsets
    heap.SubAlloc(mesh->mCluster, maxClusters*sizeof(unsigned int), CLUSTEREDMESH_ALIGNMENT);

    // round up the heap pointer to correct alignment
    heap.SubAlloc(0, CLUSTEREDMESH_ALIGNMENT);

    // set offset to first cluster (the cluster offsets are relative to the clustered mesh)
    mesh->mCluster[0] = heap.mem - reinterpret_cast<rw::HostPtr>(mesh);

    // reserve space for all clusters
    heap.SubAlloc(clusterDataSize, CLUSTEREDMESH_ALIGNMENT);

    // set size of this for the GetSizeThis method
    mesh->mSizeOfThis = ClusteredMesh::GetResourceDescriptor(maxClusters, clusterDataSize, numBranchNodes,
                                                             maxUnits, bbox,
                                                             vertexCompressionGranularity,
                                                             classSize).GetSize();

    // assert that the memory allocated from the heap is not greater than the size allowed.
    rwASSERT(mesh->mSizeOfThis >= heap.mem - reinterpret_cast<rw::HostPtr>(mesh));

    // set default mesh data
    mesh->m_AABB = bbox;
    mesh->mNumClusters = 0;
    mesh->mMaxClusters = maxClusters;
    mesh->mNumUnits = 0;
    mesh->mMaxUnits = maxUnits;
    mesh->mVertexCompressionGranularity = vertexCompressionGranularity;
    mesh->mFlags = DEFAULT_FLAGS;
    mesh->mDefaultGroupId = DEFAULT_GROUPID;
    mesh->mDefaultSurfaceId = DEFAULT_SURFACEID;
    mesh->mDefaultEdgeAngle = DEFAULT_EDGEANGLE;
    mesh->mGroupIdSize = DEFAULT_GROUPIDSIZE;
    mesh->mSurfaceIdSize = DEFAULT_SURFACEIDSIZE;

    // More than 64K clusters need 20 bits of cluster index in a KDTree entry (12 bits of unit offset)
    if (maxClusters > (1u << 16))
    {
        mesh->mFlags = static_cast<unsigned short>(mesh->mFlags | CMFLAG_20BITCLUSTERINDEX);
    }

    return mesh;
}

// *********************************************************************************************************

// The KDTree walk of IsValid carries a ClusteredMeshValidityCheckNodeData (the parent branch node
// and the box of the node) with each node.

/**
Tests the ClusteredMesh for internal consistency. This function is only available in the debug library.

It checks the counts and sizes of the clustered mesh, the layout of each cluster's data, that the
leaves of the KDTree reference all the units of the clusters in order, and that each unit lies in
the box of its leaf (grown by the vertex compression granularity). The problems found are reported
on the debug channel.

\return true if and only if the ClusteredMesh is fully initialized and populated and ready to query.
*/
// 0x83415D58
unsigned int ClusteredMesh::IsValid()
{
    unsigned int ok = static_cast<unsigned int>(mKDTree != NULL);

    ok = static_cast<unsigned int>(ok && m_AABB.IsValid());
    ok = static_cast<unsigned int>(ok && mKDTree->IsValid());
    ok = static_cast<unsigned int>(ok && mCluster != NULL);
    ok = static_cast<unsigned int>(ok && mNumClusters > 0 && mMaxClusters >= mNumClusters);
    ok = static_cast<unsigned int>(ok && mNumUnits > 0 && mMaxUnits >= mNumUnits);
    ok = static_cast<unsigned int>(ok && mGroupIdSize <= 2);
    ok = static_cast<unsigned int>(ok && mSurfaceIdSize <= 2);

    // Check where the normals and the units start in each cluster
    for (unsigned int i = 0; ok && i < mNumClusters; ++i)
    {
        ClusteredMeshCluster &cluster = GetCluster(i);

        if (cluster.compressionMode == ClusteredMeshCluster::VERTICES_16BIT_COMPRESSED)
        {
            // The 16 bit vertices follow the cluster offset (three 32 bit integers)
            unsigned int bytes = 3*sizeof(int) + sizeof(ClusteredMeshCluster::Vertex16)*cluster.vertexCount;
            bytes = rw::SizeAlign(bytes, rwcCLUSTEREDMESHCLUSTER_VERTEXDATA_ALIGNMENT);
            ok = static_cast<unsigned int>(ok && cluster.normalStart == static_cast<unsigned short>(bytes / rwcCLUSTEREDMESHCLUSTER_VERTEXDATA_ALIGNMENT));
            ok = static_cast<unsigned int>(ok && cluster.unitDataStart == cluster.normalStart + cluster.normalCount);
        }
        else if (cluster.compressionMode == ClusteredMeshCluster::VERTICES_32BIT_COMPRESSED)
        {
            unsigned int bytes = sizeof(ClusteredMeshCluster::Vertex32)*cluster.vertexCount;
            bytes = rw::SizeAlign(bytes, rwcCLUSTEREDMESHCLUSTER_VERTEXDATA_ALIGNMENT);
            ok = static_cast<unsigned int>(ok && cluster.normalStart == static_cast<unsigned short>(bytes / rwcCLUSTEREDMESHCLUSTER_VERTEXDATA_ALIGNMENT));
            ok = static_cast<unsigned int>(ok && cluster.unitDataStart == cluster.normalStart + cluster.normalCount);
        }
        else
        {
            // Uncompressed vertices take a quadword each
            ok = static_cast<unsigned int>(ok && cluster.normalStart == cluster.vertexCount);
            ok = static_cast<unsigned int>(ok && cluster.unitDataStart == cluster.vertexCount + cluster.normalCount);
        }
    }

    // Now check units: the leaves of the KDTree, visited depth first left to right, must reference
    // the units of the clusters in order.
    unsigned int clusterIndex = 0;
    ClusteredMeshCluster cluster = GetCluster(0);
    unsigned int offsetIntoCluster = 0;
    unsigned int unitCount = 0, totalUnitCount = 0;

    ClusteredMeshValidityCheckNodeData curData;
    curData.bbox = mKDTree->GetBBox();
    curData.parent = 0;

    KDTree::Traversal<ClusteredMeshValidityCheckNodeData> traversal(mKDTree, curData);

    while (traversal.PopNode(curData))
    {
        if (traversal.CurrentNodeIsBranch())
        {
            unsigned int index = traversal.GetBranchIndex();
            KDTree::BranchNode &branch = mKDTree->m_branchNodes[index];
            ClusteredMeshValidityCheckNodeData childData;

            childData.parent = traversal.GetBranchIndex();

            // Push right
            childData.bbox = curData.bbox;
            childData.bbox.m_min.SetComponent(branch.m_axis, branch.m_extents[1]);
            traversal.PushChildNode(1, childData);

            // Push left
            childData.bbox = curData.bbox;
            childData.bbox.m_max.SetComponent(branch.m_axis, branch.m_extents[0]);
            traversal.PushChildNode(0, childData);
        }
        else
        {
            unsigned int first, count;
            Volume vol;
            traversal.GetLeafNodeEntries(first, count);

            // 'first' is split 16/16 (or 20/12) int: the cluster index above the unit offset
            unsigned int shift = 16 + (mFlags & CMFLAG_20BITCLUSTERINDEX);
            unsigned int mask = (1 << shift) - 1;
            unsigned int offset = first & mask;
            unsigned int index = first >> shift;

            // Check values of index & count from KDTree leaf match manually incremented values
            if (count > 0)
            {
                if (offset != offsetIntoCluster)
                {
                    rwMESSAGE(("Cluster Offset error in KDTree leaf node!"));
                    ok = FALSE;
                }

                if (index != clusterIndex)
                {
                    rwMESSAGE(("Cluster Index error in KDTree leaf node!"));
                    ok = FALSE;
                }
            }

            rw::math::vpu::VecFloat granularityImprecision(mVertexCompressionGranularity);
            AABBox bboxGranular = curData.bbox;
            // this is to work around the fact that vertex compression makes vertex coordinates
            // move around within the compression granularity
            bboxGranular.m_min -= granularityImprecision;
            bboxGranular.m_max += granularityImprecision;

            // Go through all leaf elements (the units of the leaf follow each other in the
            // clusters)
            for (unsigned int i = 0; i < count; i++)
            {
                unsigned int type = GetUnitType(clusterIndex, offsetIntoCluster);
                if (type > UNITTYPE_QUAD)
                {
                    rwMESSAGE(("Clustered Mesh Unit type %d is not a Triangle or Quad! [%d]", type, GetCluster(clusterIndex).UnitData()[offsetIntoCluster]));
                    ok = FALSE;
                    break; // It will crash on the next call
                }

                offsetIntoCluster += GetUnitVolume(clusterIndex, offsetIntoCluster, 0, &vol);
                unitCount++; // Increment the count of units

                // Increment clusterIndex when we get to numUnits
                if (unitCount == cluster.unitCount)
                {
                    // When we move to the next cluster, the offset should have moved beyond the end of the data
                    if (offsetIntoCluster < cluster.unitDataSize)
                    {
                        rwMESSAGE(("Mismatch between total unit data size and number of units in Cluster"));
                        ok = FALSE;
                    }
                    offsetIntoCluster = 0;
                    totalUnitCount += unitCount;
                    unitCount = 0;
                    clusterIndex++;

                    if (clusterIndex < mNumClusters)
                    {
                        cluster = GetCluster(clusterIndex);
                    }
                    else if (totalUnitCount < mNumUnits)
                    {
                        // Fail if we've got to the end of the Clusters but still haven't accounted for all units
                        rwMESSAGE(("Some Units not in Clusters of Clustered Mesh"));
                        ok = FALSE;
                    }
                }

                // The volume (the first triangle of the unit) must lie in the box of the leaf,
                // allowing for the vertex compression.
                AABBox bb;
                vol.GetBBox(0, 0, bb);

                // Check that leaf node bbox contains volume
                if (!bboxGranular.Contains(bb))
                {
                    rwMESSAGE(("Triangle %d outside of leaf bounding box (internal node %d).", i, curData.parent));
                    ok = FALSE;
                }
            }
        }
    }

    return ok;
}


/**
\internal
Allocates the next cluster in the memory Initialize reserved for the clusters, at the offset the
previous cluster set, and sets the offset of the one after it to the vacant memory that follows
(alignment = rwcCLUSTEREDMESHCLUSTER_ALIGNMENT).
\param datalen   size of cluster data in bytes.
\param numUnits  number of units in the cluster.
\return pointer to the next cluster memory block
*/
// 0x83412698
ClusteredMeshCluster *ClusteredMesh::AllocateNextCluster(unsigned int datalen, unsigned int numUnits)
{
    // The new cluster starts at mCluster[mNumClusters]
    rwASSERTM(mNumClusters < mMaxClusters, ("Too many clusters added."));
    unsigned int id = mNumClusters++;

    mNumUnits += numUnits;
    rwASSERTM(mNumUnits <= mMaxUnits, ("Too many units added."));

    // The cluster must fit in the memory of the clustered mesh
    rwASSERTM(mCluster[id] + datalen <= mSizeOfThis, ("ClusteredMeshCluster data cannot fit, id=%d, startoffset=%d, len=%d, maxoffset=%d.", id, mCluster[id], datalen, mSizeOfThis));

    // set the offset to the next cluster
    if (mNumClusters < mMaxClusters)
    {
        mCluster[mNumClusters] = mCluster[id] + rw::SizeAlign(datalen, rwcCLUSTEREDMESHCLUSTER_ALIGNMENT);
    }

    return &GetCluster(id);
}


// *****************************************************************************************************
//   Virtual functions required by the Aggregate interface
//
//   The aggregate reaches them through ClusteredMesh_vTable: GetSizeThis, UpdateThis,
//   LineIntersectionQueryThis and BBoxOverlapQueryThis.


/**
\see rw::collision::Procedural::GetSize.
\return The size of the memory block of the clustered mesh (as GetResourceDescriptor gave it).
*/
// 0x83412830
unsigned int ClusteredMesh::GetSizeThis()
{
    return mSizeOfThis;
}


/**
\internal
Copies the AABBox from the kdtree to the aggregate.
\see rw::collision::Procedural::Update.
*/
// 0x83412838
void ClusteredMesh::UpdateThis()
{
    // Set the aabbox
    m_AABB = mKDTree->GetBBox();
}


/**
\internal
Get the specified vertex from a cluster (inline: the binary pools its literals).
*/
// 0x83412858
inline rw::math::vpu::Vector3 ClusteredMesh::GetVertex(unsigned int index, unsigned char vertid) const
{
    // A vertex id indexes the vertices of the cluster, which decompresses the vertex with the
    // granularity of the mesh.
    rwASSERTM(vertid < GetCluster(index).vertexCount, ("ClusteredMesh::GetVertex vertex index overflow, index %d [%d]", vertid, GetCluster(index).vertexCount));
    return GetCluster(index).GetVertex(vertid, mVertexCompressionGranularity);
}

/**
\internal
Gets the unit type.
*/
// 0x83412938
unsigned int ClusteredMesh::GetUnitType(unsigned int index, unsigned int offset) const
{
    return GetCluster(index).UnitData()[offset] & UNITTYPE_MASK;
}


// *****************************************************************************************************
//   Edge data of the units: the edge cosines and the triangle flags

/**
\brief Decode the edgecos, convert a number 0..31 into the floating point cosine.
\param B the encoded edgecos value, a number from 0 to 31.
\return result = 1 - PI^2 / 2^(B+3)
*/
// 0x83412980
float DecodeEdgeCos(unsigned int B)
{
    return 1.0f - (rw::math::fpu::PI * rw::math::fpu::PI) / static_cast<float>(8 << B);
}

/**
\brief Setup the convexity flags and one-sided flags for a triangle volume.

The edge data byte of a unit holds the edge cosine code (EDGEFLAG_ANGLEMASK), whether the edge is
convex (EDGEFLAG_EDGECONVEX), whether its start vertex is disabled (EDGEFLAG_VERTEXDISABLE) and
whether no neighbouring triangle was found for it (EDGEFLAG_EDGEUNMATCHED).

\param ec0 flags for edge 0
\param ec1 flags for edge 1
\param ec2 flags for edge 2
\param meshFlags flags for the whole mesh
\return The flags
*/
// 0x834129B8
unsigned int ComputeTriangleFlags(unsigned char ec0, unsigned char ec1, unsigned char ec2, unsigned short meshFlags)
{
    // The edge flags map onto the volume flags: EDGEFLAG_EDGECONVEX is VOLUMEFLAG_TRIANGLEEDGE0CONVEX,
    // EDGEFLAG_VERTEXDISABLE << 3 is VOLUMEFLAG_TRIANGLEVERT0DISABLE and CMFLAG_ONESIDED is
    // VOLUMEFLAG_TRIANGLEONESIDED; each next edge's flags are one bit higher.
    const unsigned int mask = VOLUMEFLAG_TRIANGLEONESIDED +
        (VOLUMEFLAG_TRIANGLEEDGE0CONVEX + VOLUMEFLAG_TRIANGLEVERT0DISABLE) * 7;

    return (VOLUMEFLAG_TRIANGLEDEFAULT & ~mask) |
        (ec0 & EDGEFLAG_EDGECONVEX) |
        ((ec1 & EDGEFLAG_EDGECONVEX) << 1) |
        ((ec2 & EDGEFLAG_EDGECONVEX) << 2) |
        ((ec0 & EDGEFLAG_VERTEXDISABLE) << 3) |
        ((ec1 & EDGEFLAG_VERTEXDISABLE) << 4) |
        ((ec2 & EDGEFLAG_VERTEXDISABLE) << 5) |
        (meshFlags & CMFLAG_ONESIDED);
}


/**
\brief Given two adjacent triangles (0,1,2) and (3,2,1) compute the edgecos and convexity flag of the common edge
between v1 and v2 (inline: the binary pools its literals).

The edgecos is the cosine of the angle between the normals of the triangles (1 for a flat edge,
and for a degenerate triangle). Whether the edge is convex follows from the direction of the cross
product of the normals along the edge.

\param convexFlag OUTPUT zero if edge is reflex, and EDGEFLAG_EDGECONVEX if not.
\param v0 vertex 0
\param v1 vertex 1
\param v2 vertex 2
\param v3 vertex 3
\return the edgecos of the common edge, from -1 to 1.
*/
// 0x834134C8
inline float ComputeEdgeCos(signed char &convexFlag, const rw::math::vpu::Vector3 &v0, const rw::math::vpu::Vector3 &v1, const rw::math::vpu::Vector3 &v2, const rw::math::vpu::Vector3 &v3)
{
    float ec = 1.0f;   // the edgecos of a degenerate triangle: its edges count as flat

    // The (unnormalized) normals of the two triangles
    rw::math::vpu::Vector3 n1 = Cross(v1 - v0, v2 - v0);
    rw::math::vpu::Vector3 n2 = Cross(v2 - v3, v1 - v3);

    // Convex when the cross product of the normals points from v1 to v2
    convexFlag = static_cast<signed char>(Dot(v2 - v1, Cross(n1, n2)) > 0.0f ? EDGEFLAG_EDGECONVEX : 0);

    // The squared lengths of the normals: zero for a degenerate triangle
    float len1 = MagnitudeSquared(n1);
    float len2 = MagnitudeSquared(n2);

    if ((len1 > rw::math::fpu::MIN_FLOAT) && (len2 > rw::math::fpu::MIN_FLOAT))
    {
        ec = Dot(n1, n2) * rw::math::vpu::InvSqrt(len1) * rw::math::vpu::InvSqrt(len2);
    }
    else
    {
        // Report the first 99 degenerate triangles only
        static unsigned int counter = 0;
        if (++counter < 100)
        {
            rwMESSAGE(("Triangle with zero area found near (%g %g %g)", v0.GetX().GetFloat(), v0.GetY().GetFloat(), v0.GetZ().GetFloat()));
        }
    }
    return ec;
}

// *****************************************************************************************************
//   The units of the clusters

/**
\internal
Report the number of volumes in this unit (inline: the binary pools its literals) (1 for triangles,
2 for quads that encode 2 adjacent triangles,
or possibly a larger number in the case of trilist/strip units).
\param index cluster index
\param offset byte offset of unit within cluster
\return number of volumes contained in this unit
*/
// 0x83412A08
inline unsigned int ClusteredMesh::NumVolumesInUnit(unsigned int index, unsigned int offset) const
{
    unsigned char *data = &GetCluster(index).UnitData()[offset];

    // The unit type is in the low 4 bits of the first byte; a trilist keeps its count in the second.
    rwASSERT((data[0] & UNITTYPE_MASK) <= UNITTYPE_TRILIST);

    switch (data[0] & UNITTYPE_MASK)
    {
    case UNITTYPE_QUAD:    return 2;
    case UNITTYPE_TRILIST: return data[1];
    }
    return 1;
}


/**
\internal
Get the bbox of the whole unit from its vertices (inline: the binary pools its literals).
\param index cluster index
\param offset byte offset of unit within cluster
\return bbox of the unit
*/
// 0x83413708
inline AABBox ClusteredMesh::GetUnitBBox(unsigned int index, unsigned int offset) const
{
    unsigned char *data = &GetCluster(index).UnitData()[offset];
    unsigned char *vert = data + 1;

    rw::math::vpu::Vector3 v[4];
    AABBox bb;       // Result

    // Only triangles and quads: their vertex ids come right after the type
    rwASSERT((data[0] & UNITTYPE_MASK) <= UNITTYPE_QUAD);

    if ((data[0] & UNITTYPE_MASK) == UNITTYPE_QUAD)
    {
        GetCluster(index).Get4Vertices(v, vert[0], vert[1], vert[2], vert[3], mVertexCompressionGranularity);
        bb.Set(Min(Min(v[0], v[1]), Min(v[2], v[3])), Max(Max(v[0], v[1]), Max(v[2], v[3])));
    }
    else   // UNITTYPE_TRIANGLE and UNITTYPE_OLDTRIANGLE
    {
        GetCluster(index).Get3Vertices(v, vert[0], vert[1], vert[2], mVertexCompressionGranularity);
        bb.Set(Min(Min(v[0], v[1]), v[2]), Max(Max(v[0], v[1]), v[2]));
    }

    return bb;
}


/**
\internal
Get the size of the whole unit in bytes: its type, the triangle count of a trilist, the vertex ids,
then the optional edge data, group id and surface id.
\param index cluster index
\param offset byte offset of unit within cluster
\return size of the unit in bytes
*/
// 0x83412AE8
unsigned int ClusteredMesh::GetUnitSize(unsigned int index, unsigned int offset) const
{
    unsigned char *data = &GetCluster(index).UnitData()[offset];
    unsigned int i = 1;
    unsigned int triangleCount = 1;

    switch (data[0] & UNITTYPE_MASK)
    {
    case UNITTYPE_QUAD:
        triangleCount = 2;
        break;
    case UNITTYPE_TRILIST:
        triangleCount = data[i++];
        break;
    }
    i += triangleCount + 2;            // skip over vertex data
    if (data[0] & UNITFLAG_EDGEANGLE)
    {
        i += triangleCount + 2;
    }
    if (data[0] & UNITFLAG_GROUPID)
    {
        i += mGroupIdSize;
    }
    if (data[0] & UNITFLAG_SURFACEID)
    {
        i += mSurfaceIdSize;
    }
    return i;
}



/**
\internal
Initialize a volume from the given unit index and and subindex.
Note the subindex is to get complex units as separate triangles, such as a quad as two triangles.
Note it is much more efficient to get all the volumes at once, so we should not call this function.
(A quad is decoded into two volumes on the stack, and the one asked for is copied.) (inline: the binary pools its literals)

\param index cluster index
\param offset byte offset of unit within cluster
\param subindex triangle within the unit
\param vol OUTPUT volume
\return size of the unit in bytes.
*/
// 0x834154F0
inline unsigned int ClusteredMesh::GetUnitVolume(unsigned int index, unsigned int offset, unsigned int subindex, Volume *vol) const
{
    unsigned int triCount, size;

    // UNITTYPE_OLDTRIANGLE or UNITTYPE_TRIANGLE
    if (GetUnitType(index, offset) <= UNITTYPE_TRIANGLE)     // only one triangle
    {
        rwASSERT(subindex == 0);
        size = GetUnitVolumes(index, offset, vol, triCount);
    }
    else
    {
        Volume triList[2];
        size = GetUnitVolumes(index, offset, triList, triCount);
        rwASSERT(subindex < triCount);
        *vol = triList[subindex];
    }
    return size;
}

/// \brief Instances the triangles of a unit that overlap bbox as GPTriangles in the space of
/// transform; numPrimitivesInUnit receives their number. \return The size of the unit in bytes.
// 0x834138A8
unsigned int ClusteredMesh::UnitGetOverlappingGPInstances(unsigned int index, unsigned int offset, const AABBox &bbox, const rw::math::vpu::Matrix44Affine *transform, GPTriangle *instances, unsigned int &numPrimitivesInUnit) const
{
    unsigned char *dataStream = &GetCluster(index).UnitData()[offset];
    unsigned int unitType = (unsigned int)(dataStream[0] & UNITTYPE_MASK);
    rwASSERT(unitType <= UNITTYPE_TRILIST);
    unsigned int triCount;

    // The unit data: the type and flags byte, the triangle count (trilists only), the vertex ids
    // (triCount + 2), the edge data (triCount + 2, with UNITFLAG_EDGEANGLE), then the group id and
    // the surface id (1 or 2 bytes each, with UNITFLAG_GROUPID and UNITFLAG_SURFACEID). They are
    // located without branches: each type mask is all ones for a unit of its type, zero otherwise.

    // compute unit type masks: -(type ^ T) is negative unless the type is T, so its sign spread
    // over the word (>> 31) is all ones for the other types, and its complement is the mask.
    unsigned int triangleMask = ~(unsigned int)((-(int)((unsigned char)UNITTYPE_TRIANGLE ^ (unsigned char)unitType)) >> 31);
    unsigned int quadMask     = ~(unsigned int)((-(int)((unsigned char)UNITTYPE_QUAD     ^ (unsigned char)unitType)) >> 31);
    unsigned int triListMask  = ~(unsigned int)((-(int)((unsigned char)UNITTYPE_TRILIST  ^ (unsigned char)unitType)) >> 31);

    // branch free triangle count computation
    triCount = (1 & triangleMask) + (2 & quadMask) + (*(dataStream + 1) & triListMask);

    // The vertex indices follow the type and optional count
    unsigned char *vIndex = (dataStream + 1) + (triListMask & 1);

    // The optional edge angles follow the vertex indices
    unsigned char *edge = vIndex + triCount + 2;

    // Miscellaneous data follows the optional edge angles
    unsigned int edgeAngleMask  = (unsigned int)((-(int)((unsigned char)UNITFLAG_EDGEANGLE  & dataStream[0])) >> 31);
    unsigned char *misc = edge + ( edgeAngleMask & (triCount + 2) );

    // The default ids are zero, see volume.hpp
    unsigned int groupId = 0;
    unsigned int surfaceId = 0;

    //  Parse the misc data, will be put into the userTag
    //  (a 2 byte id is stored low byte first)
    if (dataStream[0] & UNITFLAG_GROUPID)
    {
        groupId = *(misc++);
        groupId += (mGroupIdSize==2) ? *(misc++) * 256 : 0;
    }
    if (dataStream[0] & UNITFLAG_SURFACEID)
    {
        surfaceId = *(misc++);
        surfaceId += (mSurfaceIdSize==2) ? *(misc++) * 256 : 0;
    }

    unsigned int size = (unsigned int)(misc - dataStream);
    rw::math::vpu::Vector3 v[4];


    // The volume tag of the instances is the clustered mesh.
    unsigned int volumeRef = reinterpret_cast<unsigned int>(this);

    // Only triangles and quads are instanced (trilists are not implemented). The box test is done
    // in the space of the mesh, before the vertices are transformed.

    if (triCount == 1)          // Single triangle
    {
        // Decompress the vertices
        GetCluster(index).Get3Vertices(v, vIndex[0], vIndex[1], vIndex[2], mVertexCompressionGranularity);

        // generate an AABBox from the vertices
        AABBox unitBBox(Min(Min(v[0], v[1]), v[2]), Max(Max(v[0], v[1]), v[2]));

        // if not overlapping, do not generate triangle instance
        if (!bbox.Overlaps(unitBBox))
        {
            numPrimitivesInUnit = 0;
            return size;
        }

        // transform the vertices into world space
        v[0] = TransformPoint(v[0], *transform);
        v[1] = TransformPoint(v[1], *transform);
        v[2] = TransformPoint(v[2], *transform);

        // generate the triangle normal (from the transformed vertices: the instance is in the space
        // of transform)
        rw::math::vpu::Vector3 normal =Normalize(Cross((v[1] - v[0]), (v[2] - v[0])));

        // default triangle flags
        unsigned int triflags = GPInstance::FLAG_TRIANGLEDEFAULT;
        float edgeCos0, edgeCos1, edgeCos2;

        // this initialization to removes 'possibly uninitialized variable' warnings
        edgeCos0 = edgeCos1 = edgeCos2 = 0.0f;

        // The flags and edge cosines come from the edge data, or from the type byte of an old
        // triangle.
        if (unitType == UNITTYPE_OLDTRIANGLE)
        {
            // For "old triangles" just copy the upper nibble of the unitflags onto the triangle flags
            // and turn off the "edgecos" flag.

            triflags = (unsigned int)(dataStream[0] & GPInstance::FLAG_TRIANGLEOLDMASK);
        }
        else if (dataStream[0] & UNITFLAG_EDGEANGLE)
        {
            edgeCos0 = DecodeEdgeCos((unsigned int)(edge[0] & EDGEFLAG_ANGLEMASK));
            edgeCos1 = DecodeEdgeCos((unsigned int)(edge[1] & EDGEFLAG_ANGLEMASK));
            edgeCos2 = DecodeEdgeCos((unsigned int)(edge[2] & EDGEFLAG_ANGLEMASK));
            triflags = ComputeTriangleFlags(edge[0], edge[1], edge[2], mFlags);
        }

        instances[0].Initialize(v[0], v[1], v[2],                 // vertices
                                0.0f,                             // fatness
                                triflags,
                                edgeCos0, edgeCos1, edgeCos2,
                                volumeRef,                        // volume tag
                                (groupId | (surfaceId<<16)),      // user tag
                                normal);
    }
    else if (triCount == 2)        // Quad
    {
        // Decompress the vertices
        GetCluster(index).Get4Vertices(v, vIndex[0], vIndex[1], vIndex[2], vIndex[3], mVertexCompressionGranularity);

        // generate an AABBox from the vertices
        AABBox unitBBox(Min(Min(v[0], v[1]), Min(v[2], v[3])), Max(Max(v[0], v[1]), Max(v[2], v[3])));

        // if not overlapping, do not generate quad instance
        if (!bbox.Overlaps(unitBBox))
        {
            numPrimitivesInUnit = 0;
            return size;
        }

        // transform the vertices into world space
        v[0] = TransformPoint(v[0], *transform);
        v[1] = TransformPoint(v[1], *transform);
        v[2] = TransformPoint(v[2], *transform);
        v[3] = TransformPoint(v[3], *transform);

        // generate normals for the triangles (from the transformed vertices: the instances are in
        // the space of transform)
        rw::math::vpu::Vector3 normal0 = Normalize(Cross((v[1] - v[0]), (v[2] - v[0])));
        rw::math::vpu::Vector3 normal1 = Normalize(Cross((v[2] - v[3]), (v[1] - v[3])));

        // default triangle flags
        unsigned int triflags0 = GPInstance::FLAG_TRIANGLEDEFAULT;
        unsigned int triflags1 = GPInstance::FLAG_TRIANGLEDEFAULT;
        float edgeCos0, edgeCos1, edgeCos2, edgeCos3, edgeCos4, edgeCos5;

        // this initialization to removes 'possibly uninitialized variable' warnings
        edgeCos0 = edgeCos1 = edgeCos2 = edgeCos3 = edgeCos4 = edgeCos5 = 0.0f;

        // The quad stores the edge data of its four outer edges; that of the inner edge (1,2),
        // shared by the two triangles, is computed.
        if (dataStream[0] & UNITFLAG_EDGEANGLE)
        {
            signed char innerFlags;

            // Compute the edge cosine and flags for the interior edge.
            float innerEdgeCos = ComputeEdgeCos(innerFlags, v[0], v[1], v[2], v[3]);

            // decode edgecos and flags of FIRST TRIANGLE
            edgeCos0  = DecodeEdgeCos((unsigned int)(edge[0] & EDGEFLAG_ANGLEMASK));
            edgeCos1  = innerEdgeCos;
            edgeCos2  = DecodeEdgeCos((unsigned int)(edge[2] & EDGEFLAG_ANGLEMASK));
            triflags0 = ComputeTriangleFlags(edge[0], static_cast<unsigned char>
                ((edge[1] & EDGEFLAG_VERTEXDISABLE) | innerFlags), edge[2], mFlags);

            // decode edgecos and flags of SECOND TRIANGLE
            edgeCos3  = DecodeEdgeCos((unsigned int)(edge[3] & EDGEFLAG_ANGLEMASK));
            edgeCos4  = innerEdgeCos;
            edgeCos5  = DecodeEdgeCos((unsigned int)(edge[1] & EDGEFLAG_ANGLEMASK));
            triflags1 = ComputeTriangleFlags(edge[3], static_cast<unsigned char>
                ((edge[2] & EDGEFLAG_VERTEXDISABLE) | innerFlags), edge[1], mFlags);
        }

        // FIRST TRIANGLE (0,1,2)
        instances[0].Initialize(v[0], v[1], v[2],                 // vertices
                                0.0f,                             // fatness
                                triflags0,
                                edgeCos0, edgeCos1, edgeCos2,
                                volumeRef,                        // volume tag
                                (groupId | (surfaceId<<16)),      // user tag
                                normal0);

        // SECOND TRIANGLE (3,2,1)
        instances[1].Initialize(v[3], v[2], v[1],                 // vertices
                                0.0f,                             // fatness
                                triflags1,
                                edgeCos3, edgeCos4, edgeCos5,
                                volumeRef,                        // volume tag
                                (groupId | (surfaceId<<16)),      // user tag
                                normal1);
    }
    else
    {
        // A trilist
        rwASSERTM(FALSE, ("Trilist size > 2 not implemented yet."));
    }

    numPrimitivesInUnit = triCount;
    return size;
}

/**
Initialize a list of volumes from the given unit.

\param index cluster index
\param offset byte offset of unit within cluster
\param triList OUTPUT array of volumes
\param triCount OUTPUT number of volumes created in triList
\return size of the unit in bytes.

Note the caller MUST ensure that the output array is large enough.
*/
// 0x834141B0
unsigned int ClusteredMesh::GetUnitVolumes(unsigned int index, unsigned int offset, Volume *triList, unsigned int &triCount) const
{
    unsigned char *data = &GetCluster(index).UnitData()[offset];
    unsigned int unitType = (unsigned int)data[0] & UNITTYPE_MASK;

    rwASSERT(unitType <= UNITTYPE_TRILIST);
    unsigned char *vert = data + 1;     // The vertices come right after the type and count

    triCount = 1;

    if (unitType == UNITTYPE_QUAD)
    {
        triCount = 2;
    }
    else if (unitType == UNITTYPE_TRILIST)
    {
        triCount = *(vert++);
    }

    unsigned char *edge = vert + triCount + 2;    // The edges come right after the vertices
    unsigned char *misc = edge + ((data[0] & UNITFLAG_EDGEANGLE) ? triCount + 2 : 0);

    // The default ids are zero, see volume.hpp
    unsigned int groupId = 0;
    unsigned int surfaceId = 0;

    //  Parse the misc data

    if (data[0] & UNITFLAG_GROUPID)
    {
        groupId = *(misc++);
        groupId += (mGroupIdSize==2) ? *(misc++) * 256 : 0;
    }
    if (data[0] & UNITFLAG_SURFACEID)
    {
        surfaceId = *(misc++);
        surfaceId += (mSurfaceIdSize==2) ? *(misc++) * 256 : 0;
    }
    unsigned int size = (unsigned int) (misc - data);
    rw::math::vpu::Vector3 v[4];

    if (triCount == 1)          // Single triangle
    {
        TriangleVolume *tri;

        // Decompress the vertices
        GetCluster(index).Get3Vertices(v, vert[0], vert[1], vert[2], mVertexCompressionGranularity);

        tri = TriangleVolume::Initialize(rw::Resource(&triList[0]), v[0], v[1], v[2]);
        tri->SetGroup(groupId);
        tri->SetSurface(surfaceId);

        if (unitType == UNITTYPE_OLDTRIANGLE)
        {
            // For "old triangles" just copy the upper nibble of the unitflags onto the triangle flags
            // and turn off the "edgecos" flag.

            tri->SetFlags((tri->GetFlags() & ~0x1F0) | (data[0] & 0xF0));
        }
        else if (data[0] & UNITFLAG_EDGEANGLE)
        {
            tri->SetEdgeCos(DecodeEdgeCos((unsigned int)edge[0] & EDGEFLAG_ANGLEMASK),
                            DecodeEdgeCos((unsigned int)edge[1] & EDGEFLAG_ANGLEMASK),
                            DecodeEdgeCos((unsigned int)edge[2] & EDGEFLAG_ANGLEMASK));
            tri->SetFlags(VOLUMEFLAG_TRIANGLENORMALISDIRTY | ComputeTriangleFlags(edge[0], edge[1], edge[2], mFlags));
        }
    }
    else if (triCount == 2)        // Quad
    {
        TriangleVolume *tri0, *tri1;

        float innerEdgeCos = 0.0f;
        signed char innerFlags;

        // Decompress the vertices
        GetCluster(index).Get4Vertices(v, vert[0], vert[1], vert[2], vert[3], mVertexCompressionGranularity);

        // FIRST TRIANGLE (0,1,2)
        tri0 = TriangleVolume::Initialize(rw::Resource(&triList[0]), v[0], v[1], v[2]);
        tri0->SetGroup(groupId);
        tri0->SetSurface(surfaceId);

        // SECOND TRIANGLE (3,2,1)
        tri1 = TriangleVolume::Initialize(rw::Resource(&triList[1]), v[3], v[2], v[1]);
        tri1->SetGroup(groupId);
        tri1->SetSurface(surfaceId);

        if (data[0] & UNITFLAG_EDGEANGLE)
        {
            // Compute the edgecos and flags for the interior edge.
            innerEdgeCos = ComputeEdgeCos(innerFlags, v[0], v[1], v[2], v[3]);

            // Set flags and edgecos of FIRST TRIANGLE
            tri0->SetEdgeCos(DecodeEdgeCos((unsigned int)edge[0] & EDGEFLAG_ANGLEMASK),
                             innerEdgeCos,
                             DecodeEdgeCos((unsigned int)edge[2] & EDGEFLAG_ANGLEMASK));
            tri0->SetFlags(VOLUMEFLAG_TRIANGLENORMALISDIRTY | ComputeTriangleFlags(edge[0], static_cast<unsigned char>
                    ((edge[1] & EDGEFLAG_VERTEXDISABLE) | innerFlags), edge[2], mFlags));

            // Set flags and edgecos of SECOND TRIANGLE
            tri1->SetEdgeCos(DecodeEdgeCos((unsigned int)edge[3] & EDGEFLAG_ANGLEMASK),
                             innerEdgeCos,
                             DecodeEdgeCos((unsigned int)edge[1] & EDGEFLAG_ANGLEMASK));
            tri1->SetFlags(VOLUMEFLAG_TRIANGLENORMALISDIRTY | ComputeTriangleFlags(edge[3], static_cast<unsigned char>
                    ((edge[2] & EDGEFLAG_VERTEXDISABLE) | innerFlags), edge[1], mFlags));
        }
    }
    else
    {
        // A trilist
        rwASSERTM(FALSE, ("Trilist size > 2 not implemented yet."));
    }

    return size;
}


/**
Gets the number of units that are in a specified cluster of the clustered mesh.
\return the numUnits in cluster
*/
// 0x83412BA8
unsigned int ClusteredMesh::GetNumUnitInCluster(unsigned int clusterId) const
{
    return GetCluster(clusterId).unitCount;
}


/**
\internal
The number of bits needed to store a value (0 for 0): the queries use it for the number of bits of
a cluster index in the tags of the triangles.
*/
// 0x83412BD0
static unsigned int HowManyBits(unsigned int val)
{
    unsigned int bits = 0;
    while (val)
    {
        val >>= 1;
        bits++;
    }
    return bits;
}


/**
\internal
This tests the input line query against the collision data in the clustered mesh.
The input line query structure contains the results buffer and this function
can be called multiple times to retrieve all intersections in the case of the
buffer becoming full.

The KDTree query returns leaves: the first unit of each (its cluster index and unit offset) and
the number of units, which follow each other in the clusters. Each triangle of the units is
instanced into the line query's volume pool, and kept there only if the line hits it.

\param lineQuery Initialized line query structure.
\param tm The transform of the aggregate in the query frame.

\return TRUE if the query finished, FALSE if the results buffer overflowed and
        LineIntersectionQuery needs to be called again.
\see rw::collision::Aggregate::LineIntersectionQuery.
*/
// 0x83414798
unsigned int ClusteredMesh::LineIntersectionQueryThis(VolumeLineQuery *lineQuery, const rw::math::vpu::Matrix44Affine *tm)
{
    // Map line into spatial map space
    rw::math::vpu::Matrix44Affine invTm(*tm);
    invTm = InverseOfMatrixWithOrthonormal3x3(invTm);
    rw::math::vpu::Vector3 localLineStart = TransformPoint(lineQuery->m_pt1, invTm);
    rw::math::vpu::Vector3 localLineEnd   = TransformPoint(lineQuery->m_pt2, invTm);
    rw::math::vpu::Vector3 localLineDelta = localLineEnd - localLineStart;
    // See whether to start a new query
    KDTree::LineQuery *mapQuery = (KDTree::LineQuery *)lineQuery->m_curSpatialMapQuery;
    if (!mapQuery)
    {
        // The line is fattened by the vertex compression granularity (as the leaf boxes are)
        mapQuery = new (lineQuery->m_spatialMapQueryMem)
            KDTree::LineQuery(mKDTree, localLineStart, localLineEnd, lineQuery->m_fatness + mVertexCompressionGranularity);
        lineQuery->m_curSpatialMapQuery = (void *)mapQuery;
    }

    // Far clip val might have been set by another volume hit
    if (lineQuery->m_resultsSet != VolumeLineQuery::ALLLINEINTERSECTIONS)
    {
        mapQuery->ClipEnd(lineQuery->m_endClipVal);
    }

    // A triangle's tag: its child index (cluster index, unit offset) above the query's tag bits
    unsigned char numTagBits = static_cast<unsigned char>(lineQuery->m_numTagBits + m_numTagBits);
    unsigned int numClusterBits = HowManyBits(mMaxClusters);

    unsigned int shift = 16 + (mFlags & CMFLAG_20BITCLUSTERINDEX);   // 'index' is split 16/16 (or 20/12) int
    unsigned int mask = (1 << shift) - 1;
    unsigned int index, count;
    while ((lineQuery->m_resCount < lineQuery->m_resMax)
        && (lineQuery->m_instVolCount < lineQuery->m_instVolMax))
    {
        if (!mapQuery->GetNext(index, count))
        {
            // No more results
            return TRUE;
        }
        unsigned int offset = index & mask;
        index >>= shift;

        // Go through all leaf elements
        for (unsigned int i = 0; i < count; i++)
        {
            VolumeLineSegIntersectResult *res = &lineQuery->m_resBuffer[lineQuery->m_resCount];
            rwASSERT(GetUnitType(index, offset) <= UNITTYPE_QUAD);

            rw::math::vpu::Vector3 v0, v1, v2;   // the first triangle of the unit (0,1,2)
            unsigned char *data = &GetCluster(index).UnitData()[offset];
            v0 = GetVertex(index, data[1]);
            v1 = GetVertex(index, data[2]);
            v2 = GetVertex(index, data[3]);

            // Instance the triangle volumes of the unit at the end of the volume pool
            Volume *vol = &lineQuery->m_instVolPool[lineQuery->m_instVolCount];
            unsigned int volCount;
            offset += GetUnitVolumes(index, offset, vol, volCount);

            if (TriangleLineSegIntersect(*res, localLineStart, localLineDelta, v0, v1, v2, lineQuery->m_fatness))
            {
                // We have a hit
                lineQuery->m_resCount++;
                lineQuery->m_instVolCount++;

                // Clip the line to min distance (the KDTree query drops the leaves beyond the end)
                if (lineQuery->m_resultsSet != VolumeLineQuery::ALLLINEINTERSECTIONS)
                {
                    if (res->lineParam < lineQuery->m_endClipVal)
                    {
                        lineQuery->m_endClipVal = res->lineParam;
                        mapQuery->ClipEnd(lineQuery->m_endClipVal);
                    }
                }

                // The input volume being tested
                res->v = lineQuery->m_inputVols[lineQuery->m_currInput-1];

                // The reference to the instanced triangle, with the transform of the aggregate
                // (in future the vref should be in a freelist)
                res->vRef.volume = vol;
                res->vRef.tmContents = *tm;
                res->vRef.tm = &res->vRef.tmContents;

                // Map intersect result back into query space
                res->position = TransformPoint(res->position, *tm);
                rwASSERT(vol->GetType() == VOLUMETYPETRIANGLE);
                static_cast<TriangleVolume *>(vol)->GetNormal(res->normal, tm);

                // Setup tag to this triangle
                res->vRef.numTagBits = numTagBits;
                res->vRef.tag = (((index << (m_numTagBits - numClusterBits)) + (offset >> 2)) << lineQuery->m_numTagBits) | lineQuery->m_tag;

                if (lineQuery->m_resCount == lineQuery->m_resMax || lineQuery->m_instVolCount == lineQuery->m_instVolMax)
                {
                    // The buffers are full: the query resumes from the next leaf
                    break;
                }
                res++;
                vol++;
            }
            else if (volCount > 1)
            {
                // The first triangle missed: the second one takes its place in the volume pool
                *vol = vol[1];
            }

            if (volCount > 1)
            {
                // The second triangle of a quad (3,2,1), from its instanced volume
                static_cast<TriangleVolume *>(vol)->GetPoints(v0, v1, v2, NULL);
                if (TriangleLineSegIntersect(*res, localLineStart, localLineDelta, v0, v1, v2, lineQuery->m_fatness))
                {
                    // We have a hit
                    lineQuery->m_resCount++;
                    lineQuery->m_instVolCount++;

                    // Clip the line to min distance (the KDTree query drops the leaves beyond the end)
                    if (lineQuery->m_resultsSet != VolumeLineQuery::ALLLINEINTERSECTIONS)
                    {
                        if (res->lineParam < lineQuery->m_endClipVal)
                        {
                            lineQuery->m_endClipVal = res->lineParam;
                            mapQuery->ClipEnd(lineQuery->m_endClipVal);
                        }
                    }

                    // The input volume being tested
                    res->v = lineQuery->m_inputVols[lineQuery->m_currInput-1];

                    // The reference to the instanced triangle, with the transform of the aggregate
                    // (in future the vref should be in a freelist)
                    res->vRef.volume = vol;
                    res->vRef.tmContents = *tm;
                    res->vRef.tm = &res->vRef.tmContents;

                    // Map intersect result back into query space
                    res->position = TransformPoint(res->position, *tm);
                    rwASSERT(vol->GetType() == VOLUMETYPETRIANGLE);
                    static_cast<TriangleVolume *>(vol)->GetNormal(res->normal, tm);

                    // Setup tag to this triangle
                    res->vRef.numTagBits = numTagBits;
                    res->vRef.tag = (((index << (m_numTagBits - numClusterBits)) + (offset >> 2)) << lineQuery->m_numTagBits) | lineQuery->m_tag;

                    if (lineQuery->m_resCount == lineQuery->m_resMax || lineQuery->m_instVolCount == lineQuery->m_instVolMax)
                    {
                        // The buffers are full: the query resumes from the next leaf
                        break;
                    }
                }
            }

            // The units of a leaf continue in the next cluster after the end of this one
            if (offset >= GetCluster(index).unitDataSize)
            {
                index++;
                offset = 0;
            }
        }
    }

    // The buffers are full: the query is not finished, unless they had no room at all
    return static_cast<unsigned int>(lineQuery->m_resCount == 0);
}


/**
\internal
Tests the input bounding box query against the collision data in the clustered mesh.
The input bbox query structure contains the VolRef results buffer and this function
can be called multiple times to retrieve all overlaps in the case of the
buffer becoming full.

The triangles of each unit whose box overlaps the query box are instanced into the query's volume
pool and added to its primitive buffer, with their boxes in the query frame.

\param bboxQuery Initialized bounding box query structure.
\param tm The transform of the aggregate in the query frame.

\return TRUE if the query finished, FALSE if the results buffer could not hold
all the results and BBoxOverlapQuery needs to be called again.
*/
// 0x83415638
unsigned int ClusteredMesh::BBoxOverlapQueryThis(VolumeBBoxQuery *bboxQuery, const rw::math::vpu::Matrix44Affine *tm)
{
    KDTree::BBoxQuery *mapQuery = (KDTree::BBoxQuery *)bboxQuery->m_curSpatialMapQuery;
    //See whether to start a new query
    if (!mapQuery)
    {
        AABBox *localBBox;
        AABBox tempbb;
        //map bb into spatial map space
        if (tm)
        {
            rw::math::vpu::Matrix44Affine invTm(*tm);
            invTm = InverseOfMatrixWithOrthonormal3x3(invTm);
            tempbb = bboxQuery->m_aabb.Transform(&invTm);
            localBBox = &tempbb;
        }
        else
        {
            localBBox = &bboxQuery->m_aabb;
        }

        // grow the query bbox by vertex compression granularity
        rw::math::vpu::VecFloat granularityImprecision(mVertexCompressionGranularity);
        AABBox bboxGranular = *localBBox;
        // (vertex compression moves vertex coordinates around within the granularity)
        bboxGranular.m_min -= granularityImprecision;
        bboxGranular.m_max += granularityImprecision;

        // Initialize query
        mapQuery = new (bboxQuery->m_spatialMapQueryMem) KDTree::BBoxQuery(mKDTree, bboxGranular);
        bboxQuery->m_curSpatialMapQuery = (void *)mapQuery;
    }

    // A triangle's tag: its child index (cluster index, unit offset) above the query's tag bits
    unsigned char numTagBits = static_cast<unsigned char>(bboxQuery->m_numTagBits + m_numTagBits);
    unsigned int numClusterBits = HowManyBits(mMaxClusters);

    // 'index' is split 16/16 (or 20/12) int
    unsigned int shift = 16 + (mFlags & CMFLAG_20BITCLUSTERINDEX);
    unsigned int mask = (1 << shift) - 1;
    unsigned int index, count;
    //Keep going as long as the volume and primitive buffers have room for 16 more triangles
    while ((bboxQuery->m_instVolCount + 16 <= bboxQuery->m_instVolMax)
        && (bboxQuery->m_primNext + 16 <= bboxQuery->m_primBufferSize))
    {
        if (!mapQuery->GetNext(index, count))
        {
            // No more results
            return TRUE;
        }
        unsigned int offset = index & mask;
        index >>= shift;

        // Go through all leaf elements
        for (unsigned int i = 0; i < count; i++)
        {
            unsigned int numVol = NumVolumesInUnit(index, offset);

            // Make sure all the volumes of this unit fit (the rest of the leaf is lost otherwise)
            if ((bboxQuery->m_primNext + numVol > bboxQuery->m_primBufferSize)
                || (bboxQuery->m_instVolCount + numVol > bboxQuery->m_instVolMax))
            {
                if (bboxQuery->m_primNext + numVol > bboxQuery->m_primBufferSize)
                {
                    rwMESSAGE(("ClusteredMesh BBox Query has lost results - primBuffer's size %d not enough", bboxQuery->m_primBufferSize));
                }

                if (bboxQuery->m_instVolCount + numVol > bboxQuery->m_instVolMax)
                {
                    rwMESSAGE(("ClusteredMesh BBox Query has lost results - instVolPool's size %d not enough", bboxQuery->m_instVolMax));
                }
                break;
            }
            // Test the bbox of the unit against the query bbox.
            if (mapQuery->m_bbox.Overlaps(GetUnitBBox(index, offset)))
            {
                // Instance the triangle volumes of the unit
                Volume *vol = &bboxQuery->m_instVolPool[bboxQuery->m_instVolCount];
                bboxQuery->m_instVolCount += numVol;

                unsigned int nv;
                offset += GetUnitVolumes(index, offset, vol, nv);
                rwASSERT(nv == numVol);

                // Setup tag to these triangles
                unsigned int tag = (((index << (m_numTagBits - numClusterBits)) + (offset >> 2)) << bboxQuery->m_numTagBits) | bboxQuery->m_tag;

                // Add them to the primitive buffer, with their boxes in the query frame
                for (; numVol > 0; numVol--, vol++)
                {
                    AABBox bb;
                    vol->GetBBox(tm, TRUE, bb);
                    bboxQuery->AddPrimitiveRef(vol, tm, bb, tag, numTagBits);
                }
            }
            else
            {
                offset += GetUnitSize(index, offset);
            }

            // The units of a leaf continue in the next cluster after the end of this one
            if (offset >= GetCluster(index).unitDataSize)
            {
                index++;
                offset = 0;
            }
        }
    }

    // The buffers are full: the query is not finished, unless they had no room at all
    return static_cast<unsigned int>(bboxQuery->m_primNext == 0);
}

// *********************************************************************************************************
// Arena callbacks
//
// A clustered mesh can be stored in an arena. Unfix turns its pointers (the KDTree and the array of
// cluster offsets) into offsets from the start of the arena before it is written, Refix restores
// them afterwards, and Fixup turns them back into pointers when the arena is read, and sets the
// function table. The cluster offsets themselves are relative to the clustered mesh already.



/**
\brief Arena unfix callback: turns the pointers of a clustered mesh into offsets from the base of
       the arena before it is written.
\param ptr     The clustered mesh.
\param offset  The unfix context; its base is where the arena starts.
The KDTree, which is part of the same block, is unfixed here too.
\return        The unfix context (from the aggregate's unfix).
*/
// 0x83415B18
rw::core::arena::SizeAndAlignment *ClusteredMesh::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
    ClusteredMesh *clusteredMesh = reinterpret_cast<ClusteredMesh *>(ptr);
    rwASSERT((ptr != NULL) && (offset != NULL));

    KDTree::Unfix(clusteredMesh->mKDTree, offset);

    unsigned int relocation = reinterpret_cast<rw::HostPtr>(ptr) - reinterpret_cast<rw::HostPtr>(offset->base);

    // The clusters are in the byte order of the target already: nothing to swap on this platform
    // (each cluster index is still checked).
    for (unsigned int i = 0; i < clusteredMesh->mNumClusters; i++)
    {
        clusteredMesh->GetCluster(i);
    }

    clusteredMesh->mKDTree = RwPtrSubtractOffset(clusteredMesh->mKDTree, relocation);
    clusteredMesh->mCluster = RwPtrSubtractOffset(clusteredMesh->mCluster, relocation);

    return Procedural::Unfix(ptr, offset);
}

// (The blank lines below keep the original line numbers.)








































/**
\brief Arena refix callback: restores the pointers of a clustered mesh after it was written.
\param ptr       The clustered mesh.
\param base      The base the offsets are relative to.
\param iterator  The arena iterator.
*/
// 0x83416658
void ClusteredMesh::Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator)
{
    ClusteredMesh *clusteredMesh = reinterpret_cast<ClusteredMesh *>(ptr);

    Procedural::Refix(ptr, base, iterator);
    clusteredMesh->CommonFixupCode(base);
    KDTree::Refix(clusteredMesh->mKDTree, base, iterator);
}













/**
\brief Arena fixup callback: turns the offsets of a clustered mesh read from an arena back into
       pointers and sets its function table.
\param ptr       The clustered mesh.
\param iterator  The arena iterator.
\return          TRUE on success.
*/
// 0x83416698
unsigned int ClusteredMesh::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
    ClusteredMesh *clusteredMesh = reinterpret_cast<ClusteredMesh *>(ptr);
    rwASSERT((ptr != NULL) && (iterator != NULL));

    if (!Procedural::Fixup(ptr, iterator))
    {
        return FALSE;
    }

    // The offsets are relative to the start of the arena, which is now at iterator->offset; the
    // clusters are read in place.
    rwASSERTALIGN(clusteredMesh, CLUSTEREDMESH_ALIGNMENT);
    clusteredMesh->CommonFixupCode(iterator->offset);
    KDTree::Fixup(clusteredMesh->mKDTree, iterator);

    // The function table is not part of the arena data: it is that of this executable.
    clusteredMesh->m_vTable = &ClusteredMesh_vTable;

    // The data read must make a valid clustered mesh (IsValid reports what is wrong; it is
    // checked in debug builds only)

    rwASSERT(clusteredMesh->IsValid());
    return TRUE;
}

/**
\internal
Turns the offsets of the clustered mesh, relative to base, into pointers (shared by Refix and
Fixup).
The clusters hold no pointers.
\param base  The address the offsets are relative to.
*/
// 0x83415C38
void ClusteredMesh::CommonFixupCode(void *base)
{
    unsigned int relocation = reinterpret_cast<rw::HostPtr>(this) - reinterpret_cast<rw::HostPtr>(base);

    mKDTree = RwPtrAddOffset(mKDTree, relocation);
    mCluster = RwPtrAddOffset(mCluster, relocation);

    // As in Unfix, the clusters need nothing on this platform (each cluster index is checked).
    for (unsigned int i = 0; i < mNumClusters; i++)
    {
        GetCluster(i);
    }
}

} // namespace collision
} // namespace rw

// Compiler output of this unit that has no source line (PDB: compiler generated).
// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x83412628: rw::collision::ClusteredMeshCluster::operator=(const rw::collision::ClusteredMeshCluster &) (compiler-generated)
// 0x83412D98: rw::collision::ClusteredMeshValidityCheckNodeData::operator=(const rw::collision::ClusteredMeshValidityCheckNodeData &) (compiler-generated)
// 0x83413450: rw::collision::ClusteredMeshCluster::ClusteredMeshCluster(const rw::collision::ClusteredMeshCluster &) (compiler-generated)
// 0x834134C0: rw::collision::ClusteredMeshValidityCheckNodeData::ClusteredMeshValidityCheckNodeData (compiler-generated)
// 0x834150A8: rw::collision::KDTree::Traversal<rw::collision::ClusteredMeshValidityCheckNodeData>::StackValue::StackValue (compiler-generated)
