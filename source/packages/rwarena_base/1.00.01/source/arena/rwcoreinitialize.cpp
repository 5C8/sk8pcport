// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Registration of the arena callbacks of the core types: bit tables and arena sections.

#include "rw/core/arena/arenasections.h"
#include "rw/core/atom/staticatomtable.h"
#include "rw/core/bittable/bittable.h"

namespace rw {

/**
  \brief Registers the fixup callbacks of the core arena types (bit tables, arena sections), so
         that arenas holding them can be read.
  \return  true.
*/
// 0x833E7F50
bool InitializeArenaReadCallbacks()
{
    BitTable::RegisterArenaReadCallbacks();
    core::arena::ArenaSectionRegisterArenaReadCallbacks();
    return true;
}

/**
  \brief Registers the unfix and refix callbacks of the core arena types (bit tables, arena
         sections), so that arenas holding them can be written.
  \return  true.
*/
// 0x833E7F78
bool InitializeArenaWriteCallbacks()
{
    BitTable::RegisterArenaWriteCallbacks();
    core::arena::ArenaSectionRegisterArenaWriteCallbacks();
    return true;
}

} // namespace rw
