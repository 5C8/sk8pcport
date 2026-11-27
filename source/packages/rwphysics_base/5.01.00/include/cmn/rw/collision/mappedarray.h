// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The mapped array: the base of the aggregates whose child volumes are stored in an array.
///
/// Written as the reference (rwcollision_volumes 6.14.00 mappedarray.h) where this version
/// matches. The #line directive gives the assert the line number the binary passes (its place in
/// the original header).

#ifndef RW_COLLISION_MAPPEDARRAY_H
#define RW_COLLISION_MAPPEDARRAY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "aggregate.h"
#include "rw/core/debug/debug.h"

namespace rw {
namespace collision {

class Volume;

/**
An aggregate whose child volumes are kept in an array (m_volumes, m_numVolumes entries); the
base of SimpleMappedArray, KDTreeMappedArray and the other array aggregates. A child's index in
the array is its tag at this level.
*/
class MappedArray : public Aggregate
{
protected:
    Volume *m_volumes;

public:
    /**
      \brief Gets a child volume.
      \param index  Index of the child in the volume array.
    */
    // 0x829E7308
    Volume *GetVolume(unsigned short index) const
    {
#line 58
        rwASSERT(index < m_numVolumes);
        return m_volumes + index;
    }

    /**
      \brief Gets the memory of the child volume array.
    */
    // 0x8343A5B0
    Volume *GetVolumeArray()
    {
        return m_volumes;
    }

    /**
      \brief Constructs the aggregate part; called by the Initialize functions of the derived
      classes.
      \param numVolumes  Number of child volumes.
      \param vTable      The derived class's function table.
    */
    // 0x8340F758
    MappedArray(unsigned int numVolumes, Aggregate::VTable *vTable)
        : Aggregate(numVolumes, vTable)
    {
    }

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);
};

} // namespace collision
} // namespace rw

#endif // RW_COLLISION_MAPPEDARRAY_H
