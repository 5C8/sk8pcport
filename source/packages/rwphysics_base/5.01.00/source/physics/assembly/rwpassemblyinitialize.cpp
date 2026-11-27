// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Registration of the arena serialization callbacks of the assembly library's objects (assembly
/// definitions and assemblies).

#include "rw/core/arena/typereg.h"
#include "rw/physics/assembly.h"
#include "rw/physics/assemblydefinition.h"

namespace rw {
namespace physics {
namespace assembly {

/**
  \brief Registers the arena callbacks that fix up the assembly library's objects when an arena
  is read.
  \return  true.
*/
// 0x8342FFB8
bool InitializeArenaReadCallbacks()
{
    AssemblyDefinition::RegisterArenaReadCallbacks();
    Assembly::RegisterArenaReadCallbacks();
    return true;
}

/**
  \brief Registers the arena callbacks that unfix and refix the assembly library's objects when an
  arena is written.
  \return  true.
*/
// 0x83430010
bool InitializeArenaWriteCallbacks()
{
    AssemblyDefinition::RegisterArenaWriteCallbacks();
    Assembly::RegisterArenaWriteCallbacks();
    return true;
}

} // namespace assembly
} // namespace physics
} // namespace rw
