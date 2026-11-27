// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The clustered mesh: a procedural aggregate of compressed triangles and quads, stored in clusters
/// of vertices and units, with a KDTree spatial map.
///
/// Written as the reference (rwcollision_volumes 6.14.00 clusteredmeshbase.h, clusteredmeshcluster.h,
/// clusteredmeshunit.h and their _methods.h) where this version matches: here the cluster offsets
/// are relative to the clustered mesh, and the vertex decompression is one function per vertex
/// count with the compression mode tested inside. The #line directives give the asserts the line
/// numbers the binary passes (their places in the original header).

#ifndef RW_COLLISION_CLUSTEREDMESH_H
#define RW_COLLISION_CLUSTEREDMESH_H

#if defined _MSC_VER
    #pragma once
#endif

#include "procedural.h"
#include "rw/core/arena/typereg.h"

#include <time.h>

namespace rw {
namespace collision {

struct GPTriangle;
class KDTree;
class Volume;
class VolumeBBoxQuery;
class VolumeLineQuery;
class ClusteredMeshCluster;

/**
\brief A procedural aggregate of triangles and quads compressed into clusters.

Each cluster holds the vertices and the units (triangles, quads and triangle lists, with their
optional edge angles, group and surface ids) of one part of the mesh; mCluster holds the offset of
each cluster from the clustered mesh. The KDTree finds the units overlapping a query.
*/
class ClusteredMesh : public Procedural
{
public:
    KDTree *mKDTree;
    unsigned int *mCluster;
    unsigned int mNumClusters;
    unsigned int mMaxClusters;
    unsigned int mNumUnits;
    unsigned int mMaxUnits;
    float mVertexCompressionGranularity;
    unsigned int mSizeOfThis;
    unsigned short mFlags;
    unsigned short mDefaultGroupId;
    unsigned short mDefaultSurfaceId;
    unsigned char mDefaultEdgeAngle;
    unsigned char mGroupIdSize;
    unsigned char mSurfaceIdSize;

private:
    ClusteredMesh();

public:
    static rw::ResourceDescriptor GetResourceDescriptor(unsigned int maxClusters, unsigned int clusterDataSize, unsigned int numBranchNodes, unsigned int maxUnits, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &bbox, float vertexCompressionGranularity, unsigned int classSize);

    static ClusteredMesh *Initialize(const rw::Resource &resource, unsigned int maxClusters, unsigned int clusterDataSize, unsigned int numBranchNodes, unsigned int maxUnits, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &bbox, float vertexCompressionGranularity, unsigned int classSize);

    void Release();

    ClusteredMeshCluster *AllocateNextCluster(unsigned int datalen, unsigned int numUnits);

    /**
    \brief Get the KDTree spatial map of the clustered mesh.
    */
    // 0x82D06810
    KDTree *GetKDTree() const
    {
        return mKDTree;
    }

    /**
    \brief Get the number of clusters in use.
    */
    // 0x82A1D460
    unsigned int GetNumCluster() const
    {
        return mNumClusters;
    }

    /**
    \brief Get the number of clusters the clustered mesh has room for.
    */
    // 0x82D06820
    unsigned int GetMaxCluster() const
    {
        return mMaxClusters;
    }

    /**
    \brief Get a cluster.
    \param index  The index of the cluster.
    \return       The cluster.
    */
    // 0x82A1D470
    ClusteredMeshCluster &GetCluster(unsigned int index) const
    {
#line 1018
        rwASSERT(index < mNumClusters);
        // The cluster data is stored at the given offset from the clustered mesh.
        char *baseAddress = (char *)this;
        return *reinterpret_cast<ClusteredMeshCluster *>(baseAddress + mCluster[index]);
    }

    unsigned int GetNumUnits() const;

    unsigned int GetNumUnitInCluster(unsigned int clusterId) const;

    unsigned int GetMaxUnits() const;

    unsigned int GetUnitVolumes(unsigned int index, unsigned int offset, Volume *triList, unsigned int &triCount) const;

    unsigned int UnitGetOverlappingGPInstances(unsigned int index, unsigned int offset, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &bbox, const rw::math::vpu::Matrix44Affine *transform, GPTriangle *instances, unsigned int &numPrimitivesInUnit) const;

    unsigned short GetFlags() const;

    unsigned short GetDefaultGroupId() const;

    void SetDefaultGroupId(unsigned short);

    unsigned short GetDefaultSurfaceId() const;

    void SetDefaultSurfaceId(unsigned short);

    unsigned char GetDefaultEdgeAngle() const;

    void SetDefaultEdgeAngle(unsigned char);

    /**
    \brief Get the size in bytes (1 or 2) of the group ids in the units.
    */
    // 0x82A1D530
    unsigned char GetGroupIdSize() const
    {
        return mGroupIdSize;
    }

    void SetGroupIdSize(unsigned char);

    /**
    \brief Get the size in bytes (1 or 2) of the surface ids in the units.
    */
    // 0x82A1D540
    unsigned char GetSurfaceIdSize() const
    {
        return mSurfaceIdSize;
    }

    void SetSurfaceIdSize(unsigned char);

    unsigned int IsOneSided() const;

    void SetOneSided(unsigned int);

    /**
    \brief Get the granularity of the compressed vertices (the size of one integer step).
    */
    // 0x82A1D550
    const float &GetVertexCompressionGranularity() const
    {
        return mVertexCompressionGranularity;
    }

    unsigned int IsValid();

    unsigned int GetSizeThis();

    void UpdateThis();

    unsigned int LineIntersectionQueryThis(VolumeLineQuery *lineQuery, const rw::math::vpu::Matrix44Affine *tm);

    unsigned int BBoxOverlapQueryThis(VolumeBBoxQuery *bboxQuery, const rw::math::vpu::Matrix44Affine *tm);

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    /**
    \brief Register the arena callback that fixes up a clustered mesh read from an arena.
    */
    // 0x830A2C00
    static void RegisterArenaReadCallbacks()
    {
        rw::core::arena::ArenaTypeRegGetType(RWCOBJECTTYPE_CLUSTEREDMESH)->fixupCB = ClusteredMesh::Fixup;
    }

    static void RegisterArenaWriteCallbacks();

private:
    void CommonFixupCode(void *base);

    rw::math::vpu::Vector3 GetVertex(unsigned int index, unsigned char vertid) const;

    unsigned int GetUnitType(unsigned int index, unsigned int offset) const;

    AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> GetUnitBBox(unsigned int index, unsigned int offset) const;

    unsigned int GetUnitSize(unsigned int index, unsigned int offset) const;

    unsigned int NumVolumesInUnit(unsigned int index, unsigned int offset) const;

    unsigned int GetUnitVolume(unsigned int index, unsigned int offset, unsigned int subindex, Volume *vol) const;
};

/**
\brief One cluster of a clustered mesh: its vertices (uncompressed, or 16 or 32 bit integers
       scaled by the vertex compression granularity), followed by the normals and the unit data.

unitDataStart and normalStart are offsets in quadwords from the start of the vertices. 16-bit
vertices are offsets from a cluster offset of three 32-bit integers that comes first.
*/
class ClusteredMeshCluster
{
public:
    enum
    {
        VERTICES_UNCOMPRESSED = 0,
        VERTICES_16BIT_COMPRESSED = 1,
        VERTICES_32BIT_COMPRESSED = 2,
    };

    /// A 16-bit compressed vertex (an offset from the cluster offset).
    struct Vertex16
    {
        unsigned short x;
        unsigned short y;
        unsigned short z;
    };

    /// A 32-bit compressed vertex.
    struct Vertex32
    {
        int x;
        int y;
        int z;
    };

    unsigned short unitCount;
    unsigned short unitDataSize;
    unsigned short unitDataStart;
    unsigned short normalStart;
    unsigned char vertexCount;
    unsigned char normalCount;
    unsigned char compressionMode;
    unsigned char padding[5];
    rw::math::vpu::Vector3 vertexArray[1];

private:
    ClusteredMeshCluster();

public:
    /**
    \brief Decompress and return a single vertex.
    \param vertid             The id of the vertex to decompress.
    \param vertexGranularity  The vertex compression granularity.
    \return                   The vertex.
    */
    // 0x82A1D2B0
    rw::math::vpu::Vector3 GetVertex(unsigned char vertid, const float &vertexGranularity)
    {
        if (compressionMode == VERTICES_16BIT_COMPRESSED)
        {
            const int *vertexOffsetData = reinterpret_cast<const int *>(vertexArray);
            const Vertex16 *vertData = reinterpret_cast<const Vertex16 *>(vertexArray) + 2; // skip the 12 bytes of the cluster offset

            // first vector in cluster - is quadword aligned
#line 217
            rwASSERT((reinterpret_cast<int>(vertexOffsetData) & 0xf) == 0);
            __vector4 zero = __vspltisb(0);
            __vector4 vert_offset = __lvx(vertexOffsetData, 0);
            __vector4 vert_l = __lvlx(&vertData[vertid].x, 0);
            __vector4 vert_r = __lvrx(&vertData[vertid].x, 16);
            __vector4 vert_i = __vor(vert_l, vert_r);
#if !defined(EA_PLATFORM_XENON)
            // PC: Vertex16 is little-endian uint16 x, y, z (the converter swaps each one); the
            // vector image has its halves swapped per word, so put them in console order first.
            vert_i = sk8_vmx_halves(vert_i);
#endif
            vert_i = __vmrghh(zero, vert_i);
            vert_i = __vaddsws(vert_i, vert_offset);
            __vector4 floatvert = __vcfsx(vert_i, 0);
            __vector4 vertGran = __lvlx(&vertexGranularity, 0);
            vertGran = __vspltw(vertGran, 0);
            return rw::math::vpu::Vector3(__vmulfp(floatvert, vertGran));
        }
        else if (compressionMode == VERTICES_32BIT_COMPRESSED)
        {
            const Vertex32 *vertData = reinterpret_cast<const Vertex32 *>(vertexArray);

            __vector4 vert_l = __lvlx(&vertData[vertid].x, 0);
            __vector4 vert_r = __lvrx(&vertData[vertid].x, 16);
            __vector4 vert_i = __vor(vert_l, vert_r);
            __vector4 floatvert = __vcfsx(vert_i, 0);
            __vector4 vertGran = __lvlx(&vertexGranularity, 0);
            vertGran = __vspltw(vertGran, 0);
            return rw::math::vpu::Vector3(__vmulfp(floatvert, vertGran));
        }
        return vertexArray[vertid];
    }

    /**
    \brief Decompress three vertices.
    \param out     The three vertices.
    \param v0      The id of the first vertex.
    \param v1      The id of the second vertex.
    \param v2      The id of the third vertex.
    \param g       The vertex compression granularity.
    */
    // 0x83412138
    void Get3Vertices(rw::math::vpu::Vector3 *out, unsigned char v0, unsigned char v1, unsigned char v2, const float &g)
    {
        if (compressionMode == VERTICES_16BIT_COMPRESSED)
        {
            const int *offset = reinterpret_cast<const int *>(vertexArray);
            const Vertex16 *vert = reinterpret_cast<const Vertex16 *>(vertexArray) + 2; // skip the 12 bytes of the cluster offset

            // first vector in cluster - is quadword aligned
#line 339
            rwASSERT((reinterpret_cast<int>(offset) & 0xf) == 0);
            __vector4 vert_offset = __lvx(offset, 0);
            __vector4 vertGran = __lvlx(&g, 0);
            vertGran = __vspltw(vertGran, 0);
            __vector4 zero = __vspltisb(0);

            // operations for all 3 vertices interleaved

            // left unaligned load for all vertices
            __vector4 vert_0_l = __lvlx(&vert[v0].x, 0);
            __vector4 vert_1_l = __lvlx(&vert[v1].x, 0);
            __vector4 vert_2_l = __lvlx(&vert[v2].x, 0);

            // right unaligned load for all vertices
            __vector4 vert_0_r = __lvrx(&vert[v0].x, 16);
            __vector4 vert_1_r = __lvrx(&vert[v1].x, 16);
            __vector4 vert_2_r = __lvrx(&vert[v2].x, 16);

            // combine unaligned loads for all vertices
            __vector4 vert_0_i = __vor(vert_0_l, vert_0_r);
            __vector4 vert_1_i = __vor(vert_1_l, vert_1_r);
            __vector4 vert_2_i = __vor(vert_2_l, vert_2_r);

            // expand unsigned shorts to words for all vertices
#if !defined(EA_PLATFORM_XENON)
            // PC: Vertex16 is little-endian uint16 x, y, z (the converter swaps each one); the
            // vector image has its halves swapped per word, so put them in console order first.
            vert_0_i = sk8_vmx_halves(vert_0_i);
            vert_1_i = sk8_vmx_halves(vert_1_i);
            vert_2_i = sk8_vmx_halves(vert_2_i);
#endif
            vert_0_i = __vmrghh(zero, vert_0_i);
            vert_1_i = __vmrghh(zero, vert_1_i);
            vert_2_i = __vmrghh(zero, vert_2_i);

            // add cluster offset to all vertices
            vert_0_i = __vaddsws(vert_0_i, vert_offset);
            vert_1_i = __vaddsws(vert_1_i, vert_offset);
            vert_2_i = __vaddsws(vert_2_i, vert_offset);

            // convert all vertices to floating point
            __vector4 floatvert_0 = __vcfsx(vert_0_i, 0);
            __vector4 floatvert_1 = __vcfsx(vert_1_i, 0);
            __vector4 floatvert_2 = __vcfsx(vert_2_i, 0);

            // multiply all vertices by granularity and store results
            out[0] = rw::math::vpu::Vector3(__vmulfp(floatvert_0, vertGran));
            out[1] = rw::math::vpu::Vector3(__vmulfp(floatvert_1, vertGran));
            out[2] = rw::math::vpu::Vector3(__vmulfp(floatvert_2, vertGran));
        }
        else if (compressionMode == VERTICES_32BIT_COMPRESSED)
        {
            const Vertex32 *vert = reinterpret_cast<const Vertex32 *>(vertexArray);

            __vector4 vertGran = __lvlx(&g, 0);
            vertGran = __vspltw(vertGran, 0);

            // operations for all 3 vertices interleaved

            // left unaligned load for all vertices
            __vector4 vert_0_l = __lvlx(&vert[v0].x, 0);
            __vector4 vert_1_l = __lvlx(&vert[v1].x, 0);
            __vector4 vert_2_l = __lvlx(&vert[v2].x, 0);

            // right unaligned load for all vertices
            __vector4 vert_0_r = __lvrx(&vert[v0].x, 16);
            __vector4 vert_1_r = __lvrx(&vert[v1].x, 16);
            __vector4 vert_2_r = __lvrx(&vert[v2].x, 16);

            // combine unaligned loads for all vertices
            __vector4 vert_0_i = __vor(vert_0_l, vert_0_r);
            __vector4 vert_1_i = __vor(vert_1_l, vert_1_r);
            __vector4 vert_2_i = __vor(vert_2_l, vert_2_r);

            // convert all vertices to floating point
            __vector4 floatvert_0 = __vcfsx(vert_0_i, 0);
            __vector4 floatvert_1 = __vcfsx(vert_1_i, 0);
            __vector4 floatvert_2 = __vcfsx(vert_2_i, 0);

            // multiply all vertices by granularity and store results
            out[0] = rw::math::vpu::Vector3(__vmulfp(floatvert_0, vertGran));
            out[1] = rw::math::vpu::Vector3(__vmulfp(floatvert_1, vertGran));
            out[2] = rw::math::vpu::Vector3(__vmulfp(floatvert_2, vertGran));
        }
        else
        {
            out[0] = vertexArray[v0];
            out[1] = vertexArray[v1];
            out[2] = vertexArray[v2];
        }
    }

    /**
    \brief Decompress four vertices.
    \param out     The four vertices.
    \param v0      The id of the first vertex.
    \param v1      The id of the second vertex.
    \param v2      The id of the third vertex.
    \param v3      The id of the fourth vertex.
    \param g       The vertex compression granularity.
    */
    // 0x83412370
    void Get4Vertices(rw::math::vpu::Vector3 *out, unsigned char v0, unsigned char v1, unsigned char v2, unsigned char v3, const float &g)
    {
        if (compressionMode == VERTICES_16BIT_COMPRESSED)
        {
            const int *offset = reinterpret_cast<const int *>(vertexArray);
            const Vertex16 *vert = reinterpret_cast<const Vertex16 *>(vertexArray) + 2; // skip the 12 bytes of the cluster offset

            // first vector in cluster - is quadword aligned
#line 550
            rwASSERT((reinterpret_cast<int>(offset) & 0xf) == 0);
            __vector4 vert_offset = __lvx(offset, 0);
            __vector4 vertGran = __lvlx(&g, 0);
            vertGran = __vspltw(vertGran, 0);
            __vector4 zero = __vspltisb(0);

            // operations for all 4 vertices interleaved

            // left unaligned load for all vertices
            __vector4 vert_0_l = __lvlx(&vert[v0].x, 0);
            __vector4 vert_1_l = __lvlx(&vert[v1].x, 0);
            __vector4 vert_2_l = __lvlx(&vert[v2].x, 0);
            __vector4 vert_3_l = __lvlx(&vert[v3].x, 0);

            // right unaligned load for all vertices
            __vector4 vert_0_r = __lvrx(&vert[v0].x, 16);
            __vector4 vert_1_r = __lvrx(&vert[v1].x, 16);
            __vector4 vert_2_r = __lvrx(&vert[v2].x, 16);
            __vector4 vert_3_r = __lvrx(&vert[v3].x, 16);

            // combine unaligned loads for all vertices
            __vector4 vert_0_i = __vor(vert_0_l, vert_0_r);
            __vector4 vert_1_i = __vor(vert_1_l, vert_1_r);
            __vector4 vert_2_i = __vor(vert_2_l, vert_2_r);
            __vector4 vert_3_i = __vor(vert_3_l, vert_3_r);

            // expand unsigned shorts to words for all vertices
#if !defined(EA_PLATFORM_XENON)
            // PC: Vertex16 is little-endian uint16 x, y, z (the converter swaps each one); the
            // vector image has its halves swapped per word, so put them in console order first.
            vert_0_i = sk8_vmx_halves(vert_0_i);
            vert_1_i = sk8_vmx_halves(vert_1_i);
            vert_2_i = sk8_vmx_halves(vert_2_i);
            vert_3_i = sk8_vmx_halves(vert_3_i);
#endif
            vert_0_i = __vmrghh(zero, vert_0_i);
            vert_1_i = __vmrghh(zero, vert_1_i);
            vert_2_i = __vmrghh(zero, vert_2_i);
            vert_3_i = __vmrghh(zero, vert_3_i);

            // add cluster offset to all vertices
            vert_0_i = __vaddsws(vert_0_i, vert_offset);
            vert_1_i = __vaddsws(vert_1_i, vert_offset);
            vert_2_i = __vaddsws(vert_2_i, vert_offset);
            vert_3_i = __vaddsws(vert_3_i, vert_offset);

            // convert all vertices to floating point
            __vector4 floatvert_0 = __vcfsx(vert_0_i, 0);
            __vector4 floatvert_1 = __vcfsx(vert_1_i, 0);
            __vector4 floatvert_2 = __vcfsx(vert_2_i, 0);
            __vector4 floatvert_3 = __vcfsx(vert_3_i, 0);

            // multiply all vertices by granularity and store results
            out[0] = rw::math::vpu::Vector3(__vmulfp(floatvert_0, vertGran));
            out[1] = rw::math::vpu::Vector3(__vmulfp(floatvert_1, vertGran));
            out[2] = rw::math::vpu::Vector3(__vmulfp(floatvert_2, vertGran));
            out[3] = rw::math::vpu::Vector3(__vmulfp(floatvert_3, vertGran));
        }
        else if (compressionMode == VERTICES_32BIT_COMPRESSED)
        {
            const Vertex32 *vert = reinterpret_cast<const Vertex32 *>(vertexArray);

            __vector4 vertGran = __lvlx(&g, 0);
            vertGran = __vspltw(vertGran, 0);

            // operations for all 4 vertices interleaved

            // left unaligned load for all vertices
            __vector4 vert_0_l = __lvlx(&vert[v0].x, 0);
            __vector4 vert_1_l = __lvlx(&vert[v1].x, 0);
            __vector4 vert_2_l = __lvlx(&vert[v2].x, 0);
            __vector4 vert_3_l = __lvlx(&vert[v3].x, 0);

            // right unaligned load for all vertices
            __vector4 vert_0_r = __lvrx(&vert[v0].x, 16);
            __vector4 vert_1_r = __lvrx(&vert[v1].x, 16);
            __vector4 vert_2_r = __lvrx(&vert[v2].x, 16);
            __vector4 vert_3_r = __lvrx(&vert[v3].x, 16);

            // combine unaligned loads for all vertices
            __vector4 vert_0_i = __vor(vert_0_l, vert_0_r);
            __vector4 vert_1_i = __vor(vert_1_l, vert_1_r);
            __vector4 vert_2_i = __vor(vert_2_l, vert_2_r);
            __vector4 vert_3_i = __vor(vert_3_l, vert_3_r);

            // convert all vertices to floating point
            __vector4 floatvert_0 = __vcfsx(vert_0_i, 0);
            __vector4 floatvert_1 = __vcfsx(vert_1_i, 0);
            __vector4 floatvert_2 = __vcfsx(vert_2_i, 0);
            __vector4 floatvert_3 = __vcfsx(vert_3_i, 0);

            // multiply all vertices by granularity and store results
            out[0] = rw::math::vpu::Vector3(__vmulfp(floatvert_0, vertGran));
            out[1] = rw::math::vpu::Vector3(__vmulfp(floatvert_1, vertGran));
            out[2] = rw::math::vpu::Vector3(__vmulfp(floatvert_2, vertGran));
            out[3] = rw::math::vpu::Vector3(__vmulfp(floatvert_3, vertGran));
        }
        else
        {
            out[0] = vertexArray[v0];
            out[1] = vertexArray[v1];
            out[2] = vertexArray[v2];
            out[3] = vertexArray[v3];
        }
    }

    /**
    \brief Get the start of the unit data.
    */
    // 0x82A1D440
    unsigned char *UnitData()
    {
        return reinterpret_cast<unsigned char *>(&vertexArray[unitDataStart]);
    }

    rw::math::vpu::Vector3 *NormalArray();
};

/**
\brief A proxy to query and modify a unit stored in a clustered mesh cluster.

Since this is a proxy (it points to the data, but does not contain it) all the methods are const,
even the ones that modify the data. Sample usage:
\code
for (ClusteredMeshUnit unit(cm, i); !unit.AtEnd(); unit.Next())
{
    for (e = 0; e < unit.GetEdgeCount(); ++e)
    {
        if (unit.GetEdgeData(e) & EDGEFLAG_EDGEUNMATCHED)
        {
            // disable collision with unmatched edges
            unit.SetEdgeData(e, EDGEFLAG_ANGLEZERO);
        }
    }
}
\endcode
*/
class ClusteredMeshUnit
{
protected:
    ClusteredMesh *mClusteredMesh;
    ClusteredMeshCluster *mCluster;
    unsigned char *mUnitData;

public:
    /**
    \brief Construct a unit proxy pointing to the first unit in a cluster.
    \param cm         A clustered mesh.
    \param clusterId  The index of the cluster to iterate over.
    */
    // 0x82A1D560
    ClusteredMeshUnit(ClusteredMesh *cm, unsigned int clusterId)
    {
        mClusteredMesh = cm;
        mCluster = &cm->GetCluster(clusterId);
        mUnitData = mCluster->UnitData();
    }

    /**
    \brief Test whether the unit proxy is at the end of the cluster (after the last unit).
    */
    // 0x82A1D5D0
    bool AtEnd() const
    {
        return mUnitData >= mCluster->UnitData() + mCluster->unitDataSize;
    }

    /**
    \brief Advance the unit proxy to the next unit in the cluster.
    */
    // 0x82A2D848
    void Next()
    {
        mUnitData += GetMemberOffset(0);
    }

    /**
    \brief Test whether the unit proxy points to a unit of the clustered mesh.
    */
    // 0x82A1D610
    bool IsValid() const
    {
#if defined(SK8_PC)
        // `this != NULL` is folded to true by clang (this cannot be null in well-defined C++); the
        // console compiler tested it, so a proxy reached through a NULL pointer was invalid. The
        // address passes through an empty asm, which clang cannot see through, to keep the test.
        const void *self = this;
        __asm__("" : "+r"(self));
        bool ok = self != NULL && mClusteredMesh != NULL;
#else
        bool ok = this != NULL && mClusteredMesh != NULL;
#endif
        ok = ok && mCluster >= &mClusteredMesh->GetCluster(0);
        ok = ok && mClusteredMesh->GetNumCluster() > 0;
        ok = ok && mCluster <= &mClusteredMesh->GetCluster(mClusteredMesh->GetNumCluster() - 1);
        ok = ok && mUnitData >= mCluster->UnitData();
        ok = ok && mUnitData < mCluster->UnitData() + mCluster->unitDataSize;
        return ok;
    }

    /**
    \brief Get the type of the unit (UNITTYPE_TRIANGLE, UNITTYPE_QUAD or UNITTYPE_TRILIST).
    */
    // 0x82A24988
    unsigned int GetType() const
    {
        return GetTypeAndFlags() & UNITTYPE_MASK;
    }

    /**
    \brief Get the type and flags of the unit (enum UnitTypeAndFlags).
    */
    // 0x82A1D798
    unsigned char GetTypeAndFlags() const
    {
#line 1494
        rwASSERT(IsValid());
        return mUnitData[0];
    }

    /**
    \brief Get the number of triangles in the unit.
    */
    // 0x82A249B8
    unsigned int GetTriangleCount() const
    {
#line 1506
        rwASSERT(IsValid());
        switch (GetType())
        {
        case UNITTYPE_QUAD:       return 2;
        case UNITTYPE_TRILIST:    return mUnitData[1];
        }
        return 1;
    }

    unsigned int GetSize() const;

    unsigned int GetSurfaceId() const;

    void SetSurfaceId(unsigned int) const;

    /**
    \brief Get the group id of the unit; undefined if the unit has none.
    */
    // 0x82D1DF60
    unsigned int GetGroupId() const
    {
#line 1587
        rwASSERT(GetTypeAndFlags() & UNITFLAG_GROUPID);
        unsigned int i = GetMemberOffset(UNITFLAG_GROUPID);
        unsigned int id = mUnitData[i];
        if (mClusteredMesh->GetGroupIdSize() == 2)
        {
            id += 256 * mUnitData[i + 1];
        }
        return id;
    }

    void SetGroupId(unsigned int) const;

    /**
    \brief Get the number of vertices in the unit (the number of triangles + 2).
    */
    // 0x82A24AC0
    unsigned int GetVertexCount() const
    {
        return GetTriangleCount() + 2;
    }

    unsigned char GetVertexId(unsigned int) const;

    void SetVertexId(unsigned int, unsigned char) const;

    /**
    \brief Get a vertex of the unit.
    \param i  The vertex index in the unit, below GetVertexCount().
    \return   The vertex coordinates.
    */
    // 0x82A2A740
    rw::math::vpu::Vector3 GetVertex(unsigned int i) const
    {
#line 1638
        rwASSERT(i < GetVertexCount());
        i += GetMemberOffset(1);
        return mCluster->GetVertex(mUnitData[i], mClusteredMesh->GetVertexCompressionGranularity());
    }

    /**
    \brief Get the number of edges in the unit (the number of triangles + 2).
    */
    // 0x82D12BE0
    unsigned int GetEdgeCount() const
    {
        return GetTriangleCount() + 2;
    }

    /**
    \brief Get the encoded edge cosine and edge flags of an edge of the unit.
    \param i  The edge index in the unit.
    \return   The edge cosine code (0 to 26) plus the UnitEdgeFlags.
    */
    // 0x82D1E0B0
    unsigned char GetEdgeData(unsigned int i) const
    {
#line 1678
        rwASSERT(GetTypeAndFlags() & UNITFLAG_EDGEANGLE);
        rwASSERT(i < GetEdgeCount());
        i += GetMemberOffset(UNITFLAG_EDGEANGLE);
        return mUnitData[i];
    }

    /**
    \brief Set the encoded edge cosine and edge flags of an edge of the unit.
    \param i       The edge index in the unit.
    \param newval  The edge cosine code (0 to 26) plus the UnitEdgeFlags.
    */
    // 0x82D1E238
    void SetEdgeData(unsigned int i, unsigned char newval) const
    {
#line 1698
        rwASSERT(GetTypeAndFlags() & UNITFLAG_EDGEANGLE);
        rwASSERT(i < GetEdgeCount());
        i += GetMemberOffset(UNITFLAG_EDGEANGLE);
        mUnitData[i] = newval;
    }

protected:
    /**
    \brief Get the offset of a member of the unit data (no check that the member exists).
    \param flag  0 for the size of the unit, 1 for the offset of the vertex ids, or one of
                 UNITFLAG_NORMAL, UNITFLAG_EDGEANGLE, UNITFLAG_GROUPID, UNITFLAG_SURFACEID.
    \return      The offset of the member.
    */
    // 0x82A2A608
    unsigned int GetMemberOffset(unsigned int flag) const
    {
        unsigned int i = 1;
        unsigned int triangleCount = 1;
        if (GetType() == UNITTYPE_QUAD)
        {
            triangleCount = 2;
        }
        else if (GetType() == UNITTYPE_TRILIST)
        {
            triangleCount = mUnitData[i++];
        }

        if (flag == 1)                            // offset to vertices
        {
            return i;
        }
        i += triangleCount + 2;                   // skip over vertex data
        if (flag == UNITFLAG_NORMAL)
        {
            return i;
        }
        if (mUnitData[0] & UNITFLAG_NORMAL)
        {
            ++i;
        }
        if (flag == UNITFLAG_EDGEANGLE)
        {
            return i;
        }
        if (mUnitData[0] & UNITFLAG_EDGEANGLE)
        {
            i += triangleCount + 2;
        }
        if (flag == UNITFLAG_GROUPID)
        {
            return i;
        }
        if (mUnitData[0] & UNITFLAG_GROUPID)
        {
            i += mClusteredMesh->GetGroupIdSize();
        }
        if (flag == UNITFLAG_SURFACEID)
        {
            return i;
        }
        if (mUnitData[0] & UNITFLAG_SURFACEID)
        {
            i += mClusteredMesh->GetSurfaceIdSize();
        }
        return i;
    }
};

} // namespace collision
} // namespace rw

#endif // RW_COLLISION_CLUSTEREDMESH_H
