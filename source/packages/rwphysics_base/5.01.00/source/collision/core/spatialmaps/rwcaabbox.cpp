// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The arena memory dump callbacks of the axis aligned bounding box (AABBoxMemoryDumpPolicy): a
/// box holds no pointers, so it needs no fixups; the Register functions install the callbacks for
/// the box's arena object type.
///
/// Each function's opening brace is on its line in the original source.

#include "rw/collision/aabbox.h"
#include "rw/collision/volumedata.h"
#include "rw/core/arena/typereg.h"

namespace rw {
namespace collision {





















































/**
  \brief Prepares a box for a memory dump. A box holds no pointers, so there is nothing to unfix.
  \param ptr     The box.
  \param offset  The size and alignment of the memory dumped so far.
  \return        offset, unchanged.
*/
// 0x8342CEC8
rw::core::arena::SizeAndAlignment *AABBoxMemoryDumpPolicy::Unfix(void * /*ptr*/, rw::core::arena::SizeAndAlignment *offset)
{
    return offset;
}




















/**
  \brief Restores a box after a memory dump. A box holds no pointers, so there is nothing to
  refix.
*/
// 0x8342CED0
void AABBoxMemoryDumpPolicy::Refix(void * /*ptr*/, void *, rw::core::arena::ArenaIterator *)
{
}





















/**
  \brief Fixes up a box read from an arena. A box holds no pointers, so there is nothing to fix.
  \return  1 (success).
*/
// 0x8342CED8
unsigned int AABBoxMemoryDumpPolicy::Fixup(void *, rw::core::arena::ArenaIterator *)
{
    return 1;
}
















/**
  \brief Installs the box's arena read callback (fixup).
*/
// 0x8342CEE0
void AABBoxMemoryDumpPolicy::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeRegGetType(RWCOBJECTTYPE_BBOX)->fixupCB = AABBoxMemoryDumpPolicy::Fixup;
}
















/**
  \brief Installs the box's arena write callbacks (unfix and refix).
*/
// 0x8342CF18
void AABBoxMemoryDumpPolicy::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(RWCOBJECTTYPE_BBOX);

    typeReg->unfixCB = AABBoxMemoryDumpPolicy::Unfix;
    typeReg->refixCB = AABBoxMemoryDumpPolicy::Refix;
}

} // namespace collision
} // namespace rw
