// (c) Electronic Arts. All Rights Reserved.

/// \file
/// TriangleKDTreeProcedural, a procedural aggregate of triangles with a KDTree spatial map.
///
/// RenderWare Physics 5.01; the inline bodies follow the later rwcollision_volumes
/// trianglekdtreeprocedural.h, which this version matches. The #line directives give the asserts
/// the line numbers the binary passes.

#ifndef RW_COLLISION_TRIANGLEKDTREEPROCEDURAL_H
#define RW_COLLISION_TRIANGLEKDTREEPROCEDURAL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "procedural.h"
#include "rw/core/arena/typereg.h"

#include <time.h>

namespace rw {
namespace collision {

class KDTree;
class VolumeBBoxQuery;
class VolumeLineQuery;

/// A procedural aggregate made of an array of indexed triangles with per-triangle edge and face
/// flags, whose spatial map is a KDTree: an efficient collision mesh.
class TriangleKDTreeProcedural : public Procedural
{
public:
    /// A triangle of the mesh: three indices into the vertex array and a user id.
    struct Triangle
    {
        unsigned int indices[3];
        unsigned int id;
    };

private:
    static Aggregate::VTable sm_vTable;
    unsigned int m_numVerts;
    TriangleKDTreeProcedural::Triangle *m_tris;
    rw::math::vpu::Vector3 *m_verts;
    KDTree *m_map;
    unsigned int *m_flags;

protected:
    TriangleKDTreeProcedural(unsigned int numVerts, unsigned int numTris, Aggregate::VTable *vTable, unsigned int classSize);

public:
    unsigned int GetSizeThis() const;

    static rw::ResourceDescriptor GetResourceDescriptor(unsigned int numVerts, unsigned int numTris, unsigned int numNodes, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &bbox, const Aggregate::VTable *vTable, unsigned int classSize);

    static TriangleKDTreeProcedural *Initialize(const rw::Resource &resource, unsigned int numVerts, unsigned int numTris, unsigned int numNodes, AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &bbox, Aggregate::VTable *vTable, unsigned int classSize);

    static void Release(TriangleKDTreeProcedural *pKDT);

    const rw::math::vpu::Vector3 *GetVertices() const;

    /**
      \return The vertex array of the triangles (GetTriangles gives the triangle indices).
    */
    // 0x83425F20
    rw::math::vpu::Vector3 *GetVertices()
    {
        return m_verts;
    }

    const TriangleKDTreeProcedural::Triangle *GetTriangles() const;

    /**
      \return The triangle array; each triangle refers by index to the vertices of GetVertices.
    */
    // 0x83425F28
    TriangleKDTreeProcedural::Triangle *GetTriangles()
    {
        return m_tris;
    }

    /**
      \brief Gets the flags of a triangle: the edge convexity flags and the one-sided flag (four bits
      stored per triangle), plus the enabled and normal-is-dirty flags, which are always set.
      \param index  The index of the triangle.
      \return       The flags of the triangle (VolumeFlags).
    */
    // 0x83425F30
    unsigned int GetTriangleFlags(unsigned int index) const
    {
#line 165
        rwASSERTM(index < m_numVolumes, ("Index %d out of range.", index));
        return (((m_flags[index >> 3] >> (4 * (index & 7))) & 15) * VOLUMEFLAG_TRIANGLEONESIDED) |
               VOLUMEFLAG_ISENABLED | VOLUMEFLAG_TRIANGLENORMALISDIRTY;
    }

    /**
      \brief Sets the flags of a triangle: new flags = (old flags & ~set0) | set1. Only the one-sided
      and edge convexity flags are stored, shifted right by 4 bits.
      \param index  The index of the triangle.
      \param set1   The flags to set, 0..15.
      \param set0   The flags to clear, 0..15.
    */
    // 0x83425FF0
    void SetTriangleFlags(unsigned int index, unsigned int set1, unsigned int set0)
    {
#line 191
        rwASSERTM(index < m_numVolumes, ("Index %d out of range.", index));
        rwASSERTM(set1 <= 15, ("new flags %d too large.", set1));
        rwASSERTM(set0 <= 15, ("new flags %d too large.", set0));
        unsigned int i, j;
        i = index >> 3;
        j = 4 * (index & 7);
        m_flags[i] = (m_flags[i] & ~(set0 << j)) | (set1 << j);
    }

    KDTree *GetKDTree();

    const KDTree *GetKDTree() const;

    unsigned int IsValid();

    void UpdateThis();

    unsigned int LineIntersectionQueryThis(VolumeLineQuery *lineQuery, const rw::math::vpu::Matrix44Affine *tm);

    unsigned int BBoxOverlapQueryThis(VolumeBBoxQuery *bboxQuery, const rw::math::vpu::Matrix44Affine *tm);

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    /**
      \brief Registers the arena fixup callback of the TriangleKDTreeProcedural object type.
    */
    // 0x830A2BB8
    static void RegisterArenaReadCallbacks()
    {
        rw::core::arena::ArenaTypeRegGetType(RWCOBJECTTYPE_TRIANGLEKDTREEPROCEDURAL)->fixupCB = TriangleKDTreeProcedural::Fixup;
    }

    static void RegisterArenaWriteCallbacks();

    float GetTriangleNormal(unsigned int i, rw::math::vpu::Vector3 &result) const;

    void AutoSetFlags(float tolerance);

private:
    unsigned int TriangleIsOutside(unsigned int i, unsigned int j, const rw::math::vpu::Vector3 &inorm) const;

    void MateTriangles(unsigned int i, unsigned int j, float eps, float inradius, const rw::math::vpu::Vector3 &inorm);
};

} // namespace collision
} // namespace rw

#endif // RW_COLLISION_TRIANGLEKDTREEPROCEDURAL_H
