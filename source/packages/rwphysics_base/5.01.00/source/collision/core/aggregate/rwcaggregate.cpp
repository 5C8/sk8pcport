// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The arena callbacks of the aggregate base class: an aggregate's only part of its own is its
/// bounding box, so unfix, refix and fixup forward to those of the box (the derived aggregates'
/// callbacks call these first or last).
///
/// Each function's opening brace is on its line in the original source (blank stretches keep that
/// layout), which puts the asserts on the lines the binary passes.

#include "rw/collision/aggregate.h"
#include "rw/core/arena/arena.h"
#include "rw/collision/aabbox.h"

namespace rw {
namespace collision {

/// The bounding box of the collision library (the template has no shorter name in this version).
typedef AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> AABBox;
































/**
\brief Arena unfix callback: unfixes the bounding box of an aggregate.
\param ptr     The aggregate.
\param offset  The unfix context.
\return        The unfix context.
*/
// 0x83428288
rw::core::arena::SizeAndAlignment *Aggregate::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
    Aggregate *aggregate = reinterpret_cast<Aggregate *>(ptr);
    rwASSERT(ptr);
    rwASSERT(offset);

    AABBox::Unfix(&aggregate->m_AABB, offset);
    return offset;
}

















/**
\brief Arena refix callback: refixes the bounding box of an aggregate.
\param ptr       The aggregate.
\param base      The address the pointers were made relative to.
\param iterator  The arena iterator.
*/
// 0x83428340
void Aggregate::Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator)
{
    Aggregate *aggregate = reinterpret_cast<Aggregate *>(ptr);

    AABBox::Refix(&aggregate->m_AABB, base, iterator);
}



















/**
\brief Arena fixup callback: fixes up the bounding box of an aggregate.
\param ptr       The aggregate.
\param iterator  The arena iterator.
\return          The result of the bounding box's fixup.
*/
// 0x83428348
unsigned int Aggregate::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
    Aggregate *aggregate = reinterpret_cast<Aggregate *>(ptr);

    return AABBox::Fixup(&aggregate->m_AABB, iterator);
}

} // namespace collision
} // namespace rw
