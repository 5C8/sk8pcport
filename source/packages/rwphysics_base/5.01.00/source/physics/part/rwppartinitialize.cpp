// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Registration of the arena serialization callbacks of the part library's objects.
///
/// rwppartdefinition.cpp precedes this file in the bulk-build unit (BB_runtime.rwppart.obj), so
/// the compiler inlined the PartDefinition registration functions into these two.

#include "rw/core/arena/typereg.h"
#include "rw/physics/partdefinition.h"

namespace rw {
namespace physics {
namespace part {

/**
  \brief Registers the arena callbacks that fix up the part library's objects when an arena is
  read.
  \return  true.
*/
// 0x8343F580
bool InitializeArenaReadCallbacks()
{
    PartDefinition::RegisterArenaReadCallbacks();
    return true;
}

/**
  \brief Registers the arena callbacks that unfix and refix the part library's objects when an
  arena is written.
  \return  true.
*/
// 0x8343F5C0
bool InitializeArenaWriteCallbacks()
{
    PartDefinition::RegisterArenaWriteCallbacks();
    return true;
}

} // namespace part
} // namespace physics
} // namespace rw
