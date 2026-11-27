// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The procedural aggregate: the base class of the aggregates that store their child volume data
/// in a compressed form instead of as an array of volumes.
///
/// Written as the reference (rwcollision_volumes 6.14.00 procedural.h) where this version matches;
/// here the arena callbacks forward to the Aggregate ones.

#ifndef RW_COLLISION_PROCEDURAL_H
#define RW_COLLISION_PROCEDURAL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "aggregate.h"

namespace rw {
namespace collision {

/**
\brief Aggregate data consisting of compressed volume data.

An abstract class for procedural collision containers, where the data is not stored as raw volumes
as in a MappedArray. Only derived classes (TriangleKDTreeProcedural, ClusteredMesh) are instanced;
they define the data format and perform the line and bounding box queries.
*/
class Procedural : public Aggregate
{
protected:
    /**
    \brief Construct the aggregate part of a derived procedural.
    \param numVolumes  The number of child volumes.
    \param vTable      The derived type's function table.
    */
    // 0x83426708
    Procedural(unsigned int numVolumes, Aggregate::VTable *vTable)
        : Aggregate(numVolumes, vTable)
    {
    }

    /**
    \brief Arena unfix callback: that of the aggregate.
    */
    // 0x83412120
    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
    {
        return Aggregate::Unfix(ptr, offset);
    }

    /**
    \brief Arena refix callback: that of the aggregate.
    */
    // 0x83412128
    static void Refix(void *ptr, void *offset, rw::core::arena::ArenaIterator *iterator)
    {
        Aggregate::Refix(ptr, offset, iterator);
    }

    /**
    \brief Arena fixup callback: that of the aggregate.
    */
    // 0x83412130
    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
    {
        return Aggregate::Fixup(ptr, iterator);
    }
};

} // namespace collision
} // namespace rw

#endif // RW_COLLISION_PROCEDURAL_H
