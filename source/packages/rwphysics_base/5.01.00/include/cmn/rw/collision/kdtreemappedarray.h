// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The KD tree mapped array: an aggregate of an array of volumes spatially indexed by a KD tree.
///
/// Declarations only: none of these functions is in the binary (the class is known from the PDB
/// types). Parameter names as in the reference (rwcollision_volumes 6.14.00 kdtreemappedarray.h).

#ifndef RW_COLLISION_KDTREEMAPPEDARRAY_H
#define RW_COLLISION_KDTREEMAPPEDARRAY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "mappedarray.h"

namespace rw {
namespace collision {

class KDTree;
class VolumeBBoxQuery;
class VolumeLineQuery;

/**
An aggregate whose child volumes are kept in an array (MappedArray) and found through a KD tree
(m_map) that indexes them spatially; built by the conditioning pipeline.
*/
class KDTreeMappedArray : public MappedArray
{
    static Aggregate::VTable sm_vTable;
    KDTree *m_map;

protected:
    KDTreeMappedArray(unsigned int numVols, Aggregate::VTable *vTable, unsigned int classSize);

public:
    KDTree *GetKDTreeMap();

    static rw::ResourceDescriptor GetResourceDescriptor(unsigned int numVols, unsigned int numNodes, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &bbox, const Aggregate::VTable *vTable, unsigned int classSize);

    static KDTreeMappedArray *Initialize(void *ptr, unsigned int numVols, unsigned int numNodes, AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &bbox, Aggregate::VTable *vTable, unsigned int classSize);

    static KDTreeMappedArray *Initialize(const rw::Resource &resource, unsigned int numVols, unsigned int numNodes, AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &bbox, Aggregate::VTable *vTable, unsigned int classSize);

    void Release();

    unsigned int IsValid();

    unsigned int GetSizeThis() const;

    void UpdateThis();

    unsigned int LineIntersectionQueryThis(VolumeLineQuery *lineQuery, const rw::math::vpu::Matrix44Affine *tm);

    unsigned int BBoxOverlapQueryThis(VolumeBBoxQuery *bboxQuery, const rw::math::vpu::Matrix44Affine *tm);

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();
};

} // namespace collision
} // namespace rw

#endif // RW_COLLISION_KDTREEMAPPEDARRAY_H
