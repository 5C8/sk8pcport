// (c) Electronic Arts. All Rights Reserved.

/// \file
/// TriangleKDTreeProcedural: a procedural aggregate of indexed triangles with a KDTree spatial map
/// (creation, line and box queries, arena callbacks, automatic edge and face flags, validity
/// check).
///
/// Written as the reference (rwcollision_volumes 6.14.00 rwctrianglekdtreeprocedural.cpp) where
/// this version matches. Differences of this version: the queries return as soon as a buffer is
/// full and TRUE when the map query is done, the child tag is computed inline (no
/// UpdateTagWithChildIndex), MateTriangles returns early, and there are arena callbacks. Each
/// function's opening brace is on its line in the original source (blank stretches keep that
/// layout), which puts every assert and message on the line the binary passes.

#include "rw/collision/aabbox.h"
#include "rw/math/vpu/matrix44affine.h"

namespace rw {
namespace collision {

/// The per-node data of the KD-tree walk in TriangleKDTreeProcedural::IsValid: the index of the parent
/// branch node and the node's bounding box (the KD-tree's box, split at each branch).
struct TriangleValidityCheckNodeData
{
    unsigned int parent;
    AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> bbox;
};

} // namespace collision
} // namespace rw
#line 16
#include "rw/collision/kdtree.h"
#include "rw/collision/triangle.h"
#include "rw/collision/trianglekdtreeprocedural.h"
#include "rw/collision/volumebboxquery.h"
#include "rw/collision/volumelinequery.h"
#include "rw/core/arena/arena.h"
#include "rw/core/base/endianswap.h"
#include "rw/core/base/rwptr/ptrnative.h"
#include "rw/math/fpu/constants.h"

#include <new>
#include <time.h>

/// The alignment of a TriangleKDTreeProcedural block and of its vertex array: that of a Vector3
/// (RWMATH_VECTOR3_ALIGNMENT in the reference).
#define rwcTRIANGLEKDTREEPROCEDURALALIGNMENT 16

namespace rw {
namespace collision {

using namespace rw::math::vpu;

/// The bounding box of the collision library (the template has no shorter name in this version).
typedef AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> AABBox;

// ***********************************************************************************************************
// Static Variables + Static Data Member Definitions

/// The function table of the triangle KD-tree procedural (the m_vTable of every
/// TriangleKDTreeProcedural; Fixup sets it again in one read from an arena): the object type, the
/// size, the alignment, whether it is procedural (it is), the update, and the line and box
/// queries.
Aggregate::VTable TriangleKDTreeProcedural::sm_vTable =
{
    RWCOBJECTTYPE_TRIANGLEKDTREEPROCEDURAL,
    // GetSizeThis is const and the table's slot is not: only a reinterpret_cast converts it.
    reinterpret_cast<unsigned int (Aggregate::*)()>(&TriangleKDTreeProcedural::GetSizeThis),
    rwcTRIANGLEKDTREEPROCEDURALALIGNMENT,
    TRUE,
    static_cast<void (Aggregate::*)()>(&TriangleKDTreeProcedural::UpdateThis),
    static_cast<unsigned int (Aggregate::*)(VolumeLineQuery *, const rw::math::vpu::Matrix44Affine *)>(&TriangleKDTreeProcedural::LineIntersectionQueryThis),
    static_cast<unsigned int (Aggregate::*)(VolumeBBoxQuery *, const rw::math::vpu::Matrix44Affine *)>(&TriangleKDTreeProcedural::BBoxOverlapQueryThis)
};

// ***********************************************************************************************************
// Class Member Functions











































/**
\brief Constructor for an rw::collision::TriangleKDTreeProcedural. This should only be called
       from Initialize or a derived class.
\param numVerts   The number of vertices in this TriangleKDTreeProcedural.
\param numTris    The number of triangles in this TriangleKDTreeProcedural.
\param vTable     Pointer to the function table.
\param classSize  Size in bytes of the actual class structure (may be derived from
                  TriangleKDTreeProcedural); the vertex, triangle and flag arrays and the KDTree
                  follow it in memory.
*/
// 0x83426740
TriangleKDTreeProcedural::TriangleKDTreeProcedural(unsigned int numVerts, unsigned int numTris, Aggregate::VTable *vTable, unsigned int classSize)
    : Procedural(numTris, vTable),
      m_numVerts(numVerts)
{
    rw::HostPtr addr = reinterpret_cast<rw::HostPtr>(this) + classSize;

    // Set the pointer to the data for the vertices
    addr = rw::SizeAlign(addr, rwcTRIANGLEKDTREEPROCEDURALALIGNMENT);
    m_verts = reinterpret_cast<Vector3 *>(addr);
    addr += numVerts * sizeof(Vector3);

    // Set the ptr to the tri indices just after the vtx data
    m_tris = reinterpret_cast<Triangle *>(addr);
    addr += numTris * sizeof(Triangle);

    // The flags: four bits per triangle
    m_flags = reinterpret_cast<unsigned int *>(addr);
    addr += ((numTris + 7) >> 3) * sizeof(unsigned int);

    // Set the ptr to the spatial map just after the flags
    addr = rw::SizeAlign(addr, rwcKDTREE_ALIGNMENT);
    m_map = reinterpret_cast<KDTree *>(addr);
}













/**
\brief Initializes a TriangleKDTreeProcedural into a resource. The KDTree is initialized too, but
       its nodes, the vertices and the triangles are left for the caller to fill in; every
       triangle's flags are set.
\param resource   The memory resource the TriangleKDTreeProcedural is initialized into.
\param numVerts   The number of vertices in this TriangleKDTreeProcedural.
\param numTris    The number of triangles in this TriangleKDTreeProcedural.
\param numNodes   The number of nodes in the indexed KDTree map.
\param bbox       Reference to the axis-aligned bounding box.
\param vTable     Pointer to the function table.
\param classSize  Size in bytes of the actual class structure (may be derived from
                  TriangleKDTreeProcedural).
\return           The new TriangleKDTreeProcedural.
*/
// 0x834267C0
TriangleKDTreeProcedural *TriangleKDTreeProcedural::Initialize(const rw::Resource &resource, unsigned int numVerts, unsigned int numTris, unsigned int numNodes, AABBox &bbox, Aggregate::VTable *vTable, unsigned int classSize)
{
    unsigned int i, n = (numTris + 7) >> 3;
    TriangleKDTreeProcedural *agg = new (resource.GetMemoryResource()) TriangleKDTreeProcedural(numVerts, numTris, vTable, classSize);

    KDTree::Initialize(rw::Resource(agg->m_map), numNodes, numTris, bbox);

    for (i = 0; i < n; ++i)
    {
        agg->m_flags[i] = 0xffffffff;
    }

    return agg;
}






/**
\brief Releases a block of memory that was being used for a TriangleKDTreeProcedural.
\param pKDT  The TriangleKDTreeProcedural to release.
*/
// 0x83426150
void TriangleKDTreeProcedural::Release(TriangleKDTreeProcedural *pKDT)
{
    pKDT->m_map->Release();
}






/**
\internal
\brief Internal vTable function: the bounding box of the aggregate is that of its KDTree.
*/
// 0x83426158
void TriangleKDTreeProcedural::UpdateThis()
{
    // Update overall BBox
    m_AABB = m_map->GetBBox();
}

// Disable "assignment within conditional" warning, as it is used intentionally below.
#if defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable: 4706)
#endif

/**
\internal
\brief Internal vTable function: intersects the line of a line query with the triangles its KDTree
       query finds, from where the query got to. Each triangle hit is instanced as a
       TriangleVolume in the query's volume pool, with a result in its result buffer.
\param lineQuery  The line query.
\param tm         The transform of this aggregate in the query frame.
\return           TRUE when the KDTree query is done, FALSE when the result buffer or the volume
                  pool is full (the query resumes later).
\see rw::collision::Aggregate::LineIntersectionQuery.
*/
// 0x834270A8
unsigned int TriangleKDTreeProcedural::LineIntersectionQueryThis(VolumeLineQuery *lineQuery, const Matrix44Affine *tm)
{
    // Map line into spatial map space
    Matrix44Affine invTm(*tm);
    invTm = InverseOfMatrixWithOrthonormal3x3(invTm);
    Vector3 localLineStart = TransformPoint(lineQuery->m_pt1, invTm);
    Vector3 localLineEnd   = TransformPoint(lineQuery->m_pt2, invTm);
    Vector3 localLineDelta = localLineEnd - localLineStart;

    // See whether to start a new query
    KDTree::LineQuery *mapQuery = static_cast<KDTree::LineQuery *>(lineQuery->m_curSpatialMapQuery);
    if (!mapQuery)
    {
        mapQuery = new (lineQuery->m_spatialMapQueryMem) KDTree::LineQuery(m_map, localLineStart, localLineEnd, lineQuery->m_fatness);
        lineQuery->m_curSpatialMapQuery = mapQuery;
    }

    // Far clip val might have been set by another volume hit
    if (lineQuery->m_resultsSet != VolumeLineQuery::ALLLINEINTERSECTIONS)
    {
        mapQuery->ClipEnd(lineQuery->m_endClipVal);
    }

    // Process the triangles of the map query while there is room in the buffers.
    unsigned int index;
    unsigned int roomLeft;
    while ((roomLeft = ((lineQuery->m_resCount < lineQuery->m_resMax) && (lineQuery->m_instVolCount < lineQuery->m_instVolMax))) &&
           mapQuery->GetNext(index))
    {
        VolumeLineSegIntersectResult *res = &lineQuery->m_resBuffer[lineQuery->m_resCount];
        TriangleKDTreeProcedural::Triangle &tri = m_tris[index];
        Vector3 v0, v1, v2;

        v0 = m_verts[tri.indices[0]];
        v1 = m_verts[tri.indices[1]];
        v2 = m_verts[tri.indices[2]];

        if (TriangleLineSegIntersect(*res, localLineStart, localLineDelta, v0, v1, v2, lineQuery->m_fatness))
        {
            // We have a hit
            lineQuery->m_resCount++;

            // Instance triangle volume
            TriangleVolume *triVol = TriangleVolume::Initialize(rw::Resource(&lineQuery->m_instVolPool[lineQuery->m_instVolCount++]), v0, v1, v2);

            triVol->SetGroup(tri.id);
            triVol->SetSurface(tri.id);
            triVol->SetFlags(GetTriangleFlags(index));

            // Clip the line to min distance
            if (lineQuery->m_resultsSet != VolumeLineQuery::ALLLINEINTERSECTIONS)
            {
                if (res->lineParam < lineQuery->m_endClipVal)
                {
                    lineQuery->m_endClipVal = res->lineParam;
                    mapQuery->ClipEnd(lineQuery->m_endClipVal);
                }
            }

            res->v = lineQuery->m_inputVols[lineQuery->m_currInput - 1];

            // In future the vref should be in a freelist
            res->vRef.volume = triVol;
            res->vRef.tmContents = *tm;
            res->vRef.tm = &res->vRef.tmContents;

            // Map intersect result back into query space
            res->position = TransformPoint(res->position, *tm);

            // Let's set up the triangle's normal in the result
            triVol->GetNormal(res->normal, NULL);
            res->normal = TransformVector(res->normal, *tm);

            // Set up tag to this triangle: its index + 1 above the tag bits used so far
            res->vRef.tag = ((index + 1) << lineQuery->m_numTagBits) | lineQuery->m_tag;
            res->vRef.numTagBits = static_cast<unsigned char>(m_numTagBits + lineQuery->m_numTagBits);
        }
    }

    // Return false if we failed to complete query due to lack of buffer space (will resume later).
    return roomLeft;
}



/**
\internal
\brief Internal vTable function: adds the triangles the KDTree query of a bounding box query
       finds, from where the query got to, to its primitive buffer. Each is instanced as a
       TriangleVolume in the query's volume pool.
\param bboxQuery  The bounding box query.
\param tm         The transform of this aggregate in the query frame.
\return           TRUE when the KDTree query is done, FALSE when the volume pool or the primitive
                  buffer is full (the query resumes later): whether there was room left when the
                  loop ended.
\see rw::collision::Aggregate::BBoxOverlapQuery.
*/
// 0x83427B58
unsigned int TriangleKDTreeProcedural::BBoxOverlapQueryThis(VolumeBBoxQuery *bboxQuery, const Matrix44Affine *tm)
{
    KDTree::BBoxQuery *mapQuery = static_cast<KDTree::BBoxQuery *>(bboxQuery->m_curSpatialMapQuery);

    // See whether to start a new query
    if (!mapQuery)
    {
        AABBox *localBBox;
        AABBox tempbb;

        // Map bb into spatial map space
        if (tm)
        {
            Matrix44Affine invTm(*tm);
            invTm = InverseOfMatrixWithOrthonormal3x3(invTm);
            tempbb = bboxQuery->m_aabb.Transform(&invTm);
            localBBox = &tempbb;
        }
        else
        {
            localBBox = &bboxQuery->m_aabb;
        }

        // Initialize query
        mapQuery = new (bboxQuery->m_spatialMapQueryMem) KDTree::BBoxQuery(m_map, *localBBox);
        bboxQuery->m_curSpatialMapQuery = mapQuery;
    }

    // Process the triangles of the map query while there is room in the buffers.
    unsigned int index;
    unsigned int roomLeft;
    while ((roomLeft = ((bboxQuery->m_instVolCount < bboxQuery->m_instVolMax) && (bboxQuery->m_primNext < bboxQuery->m_primBufferSize))) &&
           mapQuery->GetNext(index))
    {
        Vector3 v[3], vtemp[3], *vw;
        TriangleKDTreeProcedural::Triangle &tri = m_tris[index];

        v[0] = m_verts[tri.indices[0]];
        v[1] = m_verts[tri.indices[1]];
        v[2] = m_verts[tri.indices[2]];

        // Get world space vertices and bbox
        if (tm)
        {
            TransformPoints(v, 3, *tm, vtemp);
            vw = vtemp;
        }
        else
        {
            vw = v;
        }

        AABBox bb;
        bb.m_min = Min(vw[0], Min(vw[1], vw[2]));
        bb.m_max = Max(vw[0], Max(vw[1], vw[2]));

        // We're overlapping this tri so instance into volume buffer and then add to primitive
        // buffer
        TriangleVolume *vol = TriangleVolume::Initialize(rw::Resource(&bboxQuery->m_instVolPool[bboxQuery->m_instVolCount++]), v[0], v[1], v[2]);
        vol->SetGroup(tri.id);
        vol->SetSurface(tri.id);
        vol->SetFlags(GetTriangleFlags(index));

        // Set up tag to this triangle: its index + 1 above the tag bits used so far
        unsigned int tag = ((index + 1) << bboxQuery->m_numTagBits) | bboxQuery->m_tag;
        unsigned char numTagBits = static_cast<unsigned char>(m_numTagBits + bboxQuery->m_numTagBits);

        bboxQuery->AddPrimitiveRef(vol, tm, bb, tag, numTagBits);
    }

    // Return false if we failed to complete query due to lack of buffer space (will resume later).
    return roomLeft;
}

#if defined(_MSC_VER)
#pragma warning(pop)
#endif




















/**
\brief Get the resource requirements of the TriangleKDTreeProcedural.
\param numVerts  The number of vertices in this TriangleKDTreeProcedural.
\param numTris   The number of triangles in this TriangleKDTreeProcedural.
\param numNodes  The number of nodes in the indexed KDTree map.
\param bbox      Reference to the axis-aligned bounding box.
\return          The resource descriptor of the block: the class, the vertices, the triangles, the
                 flags and the KDTree.
*/
// 0x83427558
rw::ResourceDescriptor TriangleKDTreeProcedural::GetResourceDescriptor(unsigned int numVerts, unsigned int numTris, unsigned int numNodes, const AABBox &bbox, const Aggregate::VTable * /*vTable*/, unsigned int /*classSize*/)
{
    unsigned int size;

    // Class structure
    size = sizeof(TriangleKDTreeProcedural);

    // m_verts
    size = rw::SizeAlign(size, rwcTRIANGLEKDTREEPROCEDURALALIGNMENT);
    size += numVerts * sizeof(Vector3);

    // m_tris
    size += numTris * sizeof(Triangle);

    // m_flags
    size += ((numTris + 7) >> 3) * sizeof(unsigned int);

    // Spatialmap
    rw::ResourceDescriptor kdTreeResDesc = KDTree::GetResourceDescriptor(numNodes, numTris, bbox);
    size = RwRoundUp(size, kdTreeResDesc.GetAlignment());
    size += kdTreeResDesc.GetSize();

    return rw::ResourceDescriptor(size, rwcTRIANGLEKDTREEPROCEDURALALIGNMENT);
}



/**
\internal
\brief Internal vTable function.
\return  The size of this TriangleKDTreeProcedural's block.
\see rw::collision::Procedural::GetSize.
*/
// 0x834275D0
unsigned int TriangleKDTreeProcedural::GetSizeThis() const
{
    return TriangleKDTreeProcedural::GetResourceDescriptor(m_numVerts, m_numVolumes, m_map->GetNumBranchNodes(), m_AABB, m_vTable, sizeof(TriangleKDTreeProcedural)).GetSize();
}








/**
\brief Arena unfix callback: unfixes the KDTree of a TriangleKDTreeProcedural, then turns its
       pointers into ones relative to the start of the arena.
\param ptr     The TriangleKDTreeProcedural.
\param offset  The unfix context; its base is where the arena starts.
\return        The unfix context (from the aggregate's unfix).
*/
// 0x83427668
rw::core::arena::SizeAndAlignment *TriangleKDTreeProcedural::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
    TriangleKDTreeProcedural *triKDTree = reinterpret_cast<TriangleKDTreeProcedural *>(ptr);
    unsigned int relocation;

    rwASSERT((ptr != NULL) && (offset != NULL));

    // The KDTree is part of the same block: unfix it while its pointer is still valid.
    KDTree::Unfix(triKDTree->m_map, offset);

    // The arrays are put in the byte order of the target (nothing to do on this platform).
    EndianSwapArray(triKDTree->m_verts, triKDTree->m_numVerts);
    EndianSwapArray(triKDTree->m_tris, triKDTree->m_numVolumes);
    EndianSwapArray(triKDTree->m_flags, (triKDTree->m_numVolumes + 7) >> 3);

    // Every array follows the TriangleKDTreeProcedural in its block: move the pointers by the
    // distance from the start of the arena to it.
    relocation = reinterpret_cast<rw::HostPtr>(ptr) - reinterpret_cast<rw::HostPtr>(offset->base);
    triKDTree->m_tris = RwPtrSubtractOffset(triKDTree->m_tris, relocation);
    triKDTree->m_verts = RwPtrSubtractOffset(triKDTree->m_verts, relocation);
    triKDTree->m_map = RwPtrSubtractOffset(triKDTree->m_map, relocation);
    triKDTree->m_flags = RwPtrSubtractOffset(triKDTree->m_flags, relocation);

    EndianSwap(triKDTree->m_tris);
    EndianSwap(triKDTree->m_verts);
    EndianSwap(triKDTree->m_map);
    EndianSwap(triKDTree->m_flags);

    return Aggregate::Unfix(ptr, offset);
}









/**
\brief Arena refix callback: restores the pointers of a TriangleKDTreeProcedural after the arena
       was written, then refixes its KDTree.
\param ptr       The TriangleKDTreeProcedural.
\param base      The address the pointers were made relative to.
\param iterator  The arena iterator.
*/
// 0x83427738
void TriangleKDTreeProcedural::Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator)
{
    TriangleKDTreeProcedural *triKDTree = reinterpret_cast<TriangleKDTreeProcedural *>(ptr);

    Aggregate::Refix(ptr, base, iterator);

    // Back to the byte order of this platform (nothing to do on it).
    EndianSwap(triKDTree->m_tris);
    EndianSwap(triKDTree->m_verts);
    EndianSwap(triKDTree->m_map);
    EndianSwap(triKDTree->m_flags);

    unsigned int relocation = reinterpret_cast<rw::HostPtr>(ptr) - reinterpret_cast<rw::HostPtr>(base);
    triKDTree->m_tris = RwPtrAddOffset(triKDTree->m_tris, relocation);
    triKDTree->m_verts = RwPtrAddOffset(triKDTree->m_verts, relocation);
    triKDTree->m_map = RwPtrAddOffset(triKDTree->m_map, relocation);
    triKDTree->m_flags = RwPtrAddOffset(triKDTree->m_flags, relocation);

    EndianSwapArray(triKDTree->m_verts, triKDTree->m_numVerts);
    EndianSwapArray(triKDTree->m_tris, triKDTree->m_numVolumes);
    EndianSwapArray(triKDTree->m_flags, (triKDTree->m_numVolumes + 7) >> 3);

    KDTree::Refix(triKDTree->m_map, base, iterator);
}

















/**
\brief Arena fixup callback: turns the pointers of a TriangleKDTreeProcedural read from an arena
       back into pointers, fixes up its KDTree and sets its function table.
\param ptr       The TriangleKDTreeProcedural.
\param iterator  The arena iterator; its offset is the address the pointers were made relative to.
\return          TRUE on success.
*/
// 0x83427EF8
unsigned int TriangleKDTreeProcedural::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
    TriangleKDTreeProcedural *triKDTree = reinterpret_cast<TriangleKDTreeProcedural *>(ptr);
    rwASSERT((ptr != NULL) && (iterator != NULL));

    if (!Aggregate::Fixup(ptr, iterator))
    {
        return FALSE;
    }

    // The arrays and the KDTree follow the TriangleKDTreeProcedural in its block, which the arena
    // keeps aligned.
    rwASSERTALIGN(triKDTree, rwcTRIANGLEKDTREEPROCEDURALALIGNMENT);

    // The offsets are relative to the start of the arena, which is now at iterator->offset.
    unsigned int relocation = reinterpret_cast<rw::HostPtr>(ptr) - reinterpret_cast<rw::HostPtr>(iterator->offset);

    // Triangles
    triKDTree->m_tris = RwPtrAddOffset(triKDTree->m_tris, relocation);

    // Vertices
    triKDTree->m_verts = RwPtrAddOffset(triKDTree->m_verts, relocation);

    // Spatial map
    triKDTree->m_map = RwPtrAddOffset(triKDTree->m_map, relocation);

    // Triangle flags
    triKDTree->m_flags = RwPtrAddOffset(triKDTree->m_flags, relocation);

    // The KDTree is fixed up in place (its result is not checked).
    KDTree::Fixup(triKDTree->m_map, iterator);

    // The function table is not part of the arena data: it is that of this executable.
    triKDTree->m_vTable = &sm_vTable;

    // (The blank lines below keep the original line numbers.)






    rwASSERT(triKDTree->IsValid());
    return TRUE;
}

// ***********************************************************************************************************
// Triangle flags calculation












/**
\brief Compute a sphere which inscribes the given triangle (see
       http://mathworld.wolfram.com/Incircle.html).
\param center     Output center of the sphere.
\param p0         Triangle vertex.
\param p1         Triangle vertex.
\param p2         Triangle vertex.
\param perimeter  Optional output: the perimeter of the triangle.
\return           Radius of the inscribed sphere.
*/
// 0x83426178
static float SphereInsideTriangle(Vector3 &center, const Vector3 &p0, const Vector3 &p1, const Vector3 &p2, float *perimeter = NULL)
{
    VecFloat s0, s1, s2;   // length of sides
    VecFloat area, semi;

    s0 = Magnitude(p1 - p2);
    s1 = Magnitude(p2 - p0);
    s2 = Magnitude(p0 - p1);

    semi = (s0 + s1 + s2) * VecFloat(0.5f);                     // semi perimeter
    area = Sqrt(Abs(semi * (semi - s0) * (semi - s1) * (semi - s2)));   // heron's formula for area

    if (semi < VecFloat(MINIMUM_RECIPROCAL))   // perimeter is zero?
    {
        semi = 1.0f;
        center = p0;
    }
    else
    {
        center = p0 * s0 + p1 * s1 + p2 * s2;
        center *= VecFloat(0.5f) / semi;
    }
    if (perimeter)
    {
        *perimeter = s0 + s1 + s2;
    }
    return area / semi;
}







/**
\brief Get triangle face normal.
\param i       Index of triangle.
\param result  The triangle face normal.
\return        Two times the area of the triangle. Or zero on failure.
*/
// 0x83426868
float TriangleKDTreeProcedural::GetTriangleNormal(unsigned int i, Vector3 &result) const
{
    Vector3 &v0 = m_verts[m_tris[i].indices[0]];
    Vector3 &v1 = m_verts[m_tris[i].indices[1]];
    Vector3 &v2 = m_verts[m_tris[i].indices[2]];
    float len;

    result.SetX(v0.GetY() * (v1.GetZ() - v2.GetZ()) + v1.GetY() * (v2.GetZ() - v0.GetZ()) + v2.GetY() * (v0.GetZ() - v1.GetZ()));
    result.SetY(v0.GetZ() * (v1.GetX() - v2.GetX()) + v1.GetZ() * (v2.GetX() - v0.GetX()) + v2.GetZ() * (v0.GetX() - v1.GetX()));
    result.SetZ(v0.GetX() * (v1.GetY() - v2.GetY()) + v1.GetX() * (v2.GetY() - v0.GetY()) + v2.GetX() * (v0.GetY() - v1.GetY()));
    len = Magnitude(result);
    if (len > MINIMUM_RECIPROCAL)
    {
        result /= VecFloat(len);
        return len;
    }
    return 0.0f;
}




/**
\internal
\param i, j   Triangle indices.
\param inorm  Face normal of triangle i.
\return       TRUE if triangle j is entirely outside any of the edges of i.
*/
// 0x834263A0
unsigned int TriangleKDTreeProcedural::TriangleIsOutside(unsigned int i, unsigned int j, const Vector3 &inorm) const
{
    unsigned int i0, i1;
    Vector3 exn;
    float d;
    unsigned int *vi, *vj;

    vi = m_tris[i].indices;
    vj = m_tris[j].indices;

    // Test each edge of i against all vertices of j

    for (i0 = 2, i1 = 0; i1 < 3; i0 = i1++)
    {
        exn = Cross(m_verts[vi[i1]] - m_verts[vi[i0]], inorm);
        d = Dot(exn, m_verts[vi[i0]]);

        if (static_cast<float>(Dot(exn, m_verts[vj[0]])) > d &&
            static_cast<float>(Dot(exn, m_verts[vj[1]])) > d &&
            static_cast<float>(Dot(exn, m_verts[vj[2]])) > d)
        {
            return TRUE;
        }
    }
    return FALSE;
}










/**
\internal
\brief Test if any edges of the second triangle mate with any of the first, and if so, set
       appropriate flags in the first triangle. It is assumed that all flags are set to 1 by
       default (edges enabled, face one sided) so this only changes the flags to 0.
\param i         Index of triangle of which the flags are to be changed.
\param j         Index of a potential mate of the other triangle.
\param eps       Tolerance to test the distance squared between two coincident vertices.
\param inradius  Inscribed radius of triangle i, used for testing back to back.
\param inorm     Face normal of the i triangle.
*/
// 0x83426A18
void TriangleKDTreeProcedural::MateTriangles(unsigned int i, unsigned int j, float eps, float inradius, const Vector3 &inorm)
{
    unsigned int i0, j0, i1, j1, vi0, vi1, vj0, vj1;
    Vector3 jnorm, nxn, edge;
    float cos_theta, sin_theta, distance, jarea;

    // The following assignments are to avoid a compiler warning about local variables not
    // initialized
    vi0 = 0;
    vj1 = 0;

    jarea = GetTriangleNormal(j, jnorm);

    // Ignore triangles with zero area
    if (jarea < MINIMUM_RECIPROCAL)
    {
        return;
    }
    cos_theta = Dot(inorm, jnorm);

    // Try to match every edge of tri[i] against every edge of tri[j]

    for (i0 = 2, i1 = 0; i1 < 3; i0 = i1++)
    {
        // Get the vertex indices for the edge endpoints
        vi0 = m_tris[i].indices[i0];
        vi1 = m_tris[i].indices[i1];

        for (j0 = 2, j1 = 0; j1 < 3; j0 = j1++)
        {
            // Get the vertex indices for the other edge endpoints
            vj0 = m_tris[j].indices[j0];
            vj1 = m_tris[j].indices[j1];

            // Test for match

            if ((vi0 == vj1 || static_cast<float>(MagnitudeSquared(m_verts[vi0] - m_verts[vj1])) < eps) &&
                (vi1 == vj0 || static_cast<float>(MagnitudeSquared(m_verts[vi1] - m_verts[vj0])) < eps))
            {
                nxn = Cross(inorm, jnorm);
                edge = m_verts[vj1] - m_verts[vj0];
                edge = Normalize(edge);
                sin_theta = Dot(edge, nxn);

                // theta is the angle between the two triangle normals
                // sin_theta < 0 implies convex.  cos_theta < 0 implies acute.

                if (sin_theta > 0.0f || (sin_theta > -0.2f && cos_theta > 0.5f))
                {
                    // edge is mostly reflex, disable it
                    SetTriangleFlags(i, 0, 2 << i0);
                }
                else if (sin_theta < 0.0f && cos_theta < -0.2f)
                {
                    // edge is very convex, mark triangle two-sided
                    SetTriangleFlags(i, 0, 1);
                }

                // If not back-to-back, done. If back-to-back, we have to keep looking because
                // maybe the other two edges are also mates.

                if (cos_theta > -0.99f)
                {
                    return;
                }
            }
        }
    }

    // One last test, its possible that j is back to back with i, even though none of the edges
    // are matched.  If so, mark i as two sided.   Ignore j if area is very small.

    if (cos_theta < -0.99f && (GetTriangleFlags(i) & VOLUMEFLAG_TRIANGLEONESIDED) &&
        jarea > inradius * inradius * 0.01f)
    {
        // ensure j is behind i.

        distance = Dot(m_verts[vj1] - m_verts[vi0], inorm);

        if (distance < eps * 0.01f && distance > -inradius)
        {
            if (!TriangleIsOutside(i, j, inorm) && !TriangleIsOutside(j, i, jnorm))
            {
                SetTriangleFlags(i, 0, 1);   // mark triangle two-sided
            }
        }
    }
}







/**
\brief Automatically set the edge and face flags for all triangles.
\param tolerance  Used to decide if two vertices are coincident. The tolerance is scaled by the
                  radius of the inscribed sphere of the triangle being tested, thus 0.1 means two
                  vertices match if the distance between them is less than 10% of the inradius. If
                  you set tolerance to zero, it means that only vertices that have the same index
                  in the m_verts table will match.
*/
// 0x83426D40
void TriangleKDTreeProcedural::AutoSetFlags(float tolerance)
{
    unsigned int i, j;
    Vector3 center, inorm;
    float radius, eps, perimeter;
    AABBox bbox;

    //  For each triangle, perform a query to find its neighbors.

    for (i = 0; i < m_numVolumes; ++i)
    {
        //  Ignore triangles with zero area
        if (GetTriangleNormal(i, inorm) < MINIMUM_RECIPROCAL)
        {
            continue;
        }

        radius = SphereInsideTriangle(center, m_verts[m_tris[i].indices[0]],
               m_verts[m_tris[i].indices[1]], m_verts[m_tris[i].indices[2]], &perimeter);

        //  Ignore very small or very thin triangles
        if (perimeter < MINIMUM_RECIPROCAL || radius < 1e-3f * perimeter)
        {
            continue;
        }

        eps = radius * tolerance;
        eps *= eps;
        radius = Max(radius * 1.2f, perimeter * 0.05f);
        bbox.Set(center - Vector3(radius, radius, radius), center + Vector3(radius, radius, radius));

        SetTriangleFlags(i, 15, 15);   // default all set

        KDTree::BBoxQuery query(m_map, bbox);

        while (query.GetNext(j))
        {
            if (i != j)
            {
                MateTriangles(i, j, eps, radius, inorm);
            }
        }
    }
}













/**
\brief Check validity of TriangleKDTreeProcedural: the KDTree, its leaf entries (in order, each
       triangle once) and that every triangle is inside the bounding box of its leaf.
\return  TRUE if object is internally consistent.
*/
// 0x83427810
unsigned int TriangleKDTreeProcedural::IsValid()
{
    unsigned int isValid = TRUE;

    // Check KDTree
    if (!m_map->IsValid())
    {
        return FALSE;
    }

    // Now check triangles
    TriangleValidityCheckNodeData curData;
    curData.bbox = m_map->GetBBox();
    curData.parent = 0;

    KDTree::Traversal<TriangleValidityCheckNodeData> traversal(m_map, curData);

    unsigned int expectedNextLeafEntryIndex = 0;
    const Vector3 *verts = GetVertices();
    const TriangleKDTreeProcedural::Triangle *tris = GetTriangles();

    while (traversal.PopNode(curData))
    {
        if (traversal.CurrentNodeIsBranch())
        {
            KDTree::BranchNode &branch = m_map->m_branchNodes[traversal.GetBranchIndex()];
            TriangleValidityCheckNodeData childData;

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
            traversal.GetLeafNodeEntries(first, count);

            // The leaves must refer to consecutive runs of entries, in order.
            if (first != expectedNextLeafEntryIndex)
            {
                rwMESSAGE(("Invalid leaf entry index (referenced from node %d).", curData.parent));
                isValid = FALSE;
            }

            expectedNextLeafEntryIndex = first + count;

            // For all triangles
            for (unsigned int i = first; i < (first + count); i++)
            {
                Vector3 v0, v1, v2;

                v0 = verts[tris[i].indices[0]];
                v1 = verts[tris[i].indices[1]];
                v2 = verts[tris[i].indices[2]];

                AABBox bb(Min(Min(v0, v1), v2),
                          Max(Max(v0, v1), v2));

                // Check that leaf node bbox contains triangle
                if (!curData.bbox.Contains(bb))
                {
                    rwMESSAGE(("Triangle %d outside of leaf bounding box (internal node %d).", i, curData.parent));
                    isValid = FALSE;
                }
            }
        }
    }

    // Should have found all the triangles
    if (expectedNextLeafEntryIndex != m_numVolumes)
    {
        rwMESSAGE(("KDTree only indexed %d out of %d triangles.", expectedNextLeafEntryIndex, m_numVolumes));
        isValid = FALSE;
    }

    return isValid;
}

} // namespace collision
} // namespace rw

// Compiler output of this unit that has no source line (PDB: compiler generated).
// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x83426638: rw::collision::TriangleValidityCheckNodeData::operator=(const rw::collision::TriangleValidityCheckNodeData &) (compiler-generated)
// 0x83426F58: rw::collision::TriangleValidityCheckNodeData::TriangleValidityCheckNodeData (compiler-generated)
// 0x83427080: rw::collision::KDTree::Traversal<rw::collision::TriangleValidityCheckNodeData>::StackValue::StackValue (compiler-generated)
