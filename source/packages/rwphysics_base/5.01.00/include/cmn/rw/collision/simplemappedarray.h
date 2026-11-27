// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The simple mapped array: an aggregate whose volumes are all tested by every query.

#ifndef RW_COLLISION_SIMPLEMAPPEDARRAY_H
#define RW_COLLISION_SIMPLEMAPPEDARRAY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "mappedarray.h"

#include <time.h>

/// The alignment of a SimpleMappedArray block (that of its volume array).
#define rwcSIMPLEMAPPEDARRAYALIGNMENT rwcVOLUMEALIGNMENT

namespace rw {
namespace collision {

class VolumeBBoxQuery;
class VolumeLineQuery;

/**
\brief A simple type of rw::collision::Aggregate consisting of an array of volumes.

During intersection queries, all entries in a SimpleMappedArray are tested. No spatialmap is used
to speedup the query. This has the advantage that the volumes in the array can be procedurally
moved or modified in some way, without having to rebuild any indexing structure. On the other hand,
large volume arrays can not be queried efficiently.
*/
class SimpleMappedArray : public MappedArray
{
    static Aggregate::VTable sm_vTable;

protected:
    SimpleMappedArray(unsigned int numVols, Aggregate::VTable *vTable, unsigned int classSize);

public:
    unsigned int GetSizeThis() const;

    // The default arguments are those of the reference and the only values the binary's callers
    // pass (&sm_vTable, which is private, and 0x40): game code can only have passed them this way.
    static rw::ResourceDescriptor GetResourceDescriptor(unsigned int numVols, const Aggregate::VTable *vTable = &sm_vTable, unsigned int classSize = sizeof(SimpleMappedArray));

    static SimpleMappedArray *Initialize(const rw::Resource &resource, unsigned int numVols, Aggregate::VTable *vTable = &sm_vTable, unsigned int classSize = sizeof(SimpleMappedArray));

    void Release();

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

#endif // RW_COLLISION_SIMPLEMAPPEDARRAY_H
