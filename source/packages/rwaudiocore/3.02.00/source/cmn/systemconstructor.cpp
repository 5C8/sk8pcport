// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::System::System: the system constructor, and the memory its stack allocator lives in.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// so its contents and their order come from the code addresses and the names of locals are reconstructions.

#include <new>

#include "rw/audio/core/system.h"
#include "rw/audio/core/stackallocator.h"

namespace rw {
namespace audio {
namespace core {

/// Memory of the system's StackAllocator (placement-constructed by System::System; only that constructor uses it).
char gStackAllocatorClassMem[sizeof(StackAllocator)];

/**
  \brief Constructs the system: empty voice and timer lists, the timer manager (inlined: empty collections, timer
  period -1), and a zeroed StackAllocator in gStackAllocatorClassMem. Everything else is set by CreateInstance.
*/
// 0x8316E450
System::System()
{
    // Value-initialized: the binary clears the allocator's four words (StackAllocator has no constructor).
    mpStackAllocator = new (gStackAllocatorClassMem) StackAllocator();
}

} // namespace core
} // namespace audio
} // namespace rw
