// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcCore memory: the library's allocation functions and its named EASTL allocator.
/// The library shipped without debug info: this header was rebuilt from the PDB file lists (memalloc.h is named by
/// every realmemcard_xenon module), the declarations the generator had put in message.h and the binary.

#ifndef REALMEMCARD_CORE_MEMALLOC_H
#define REALMEMCARD_CORE_MEMALLOC_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/allocator.h"

namespace EA {
namespace Allocator {
class ICoreAllocator;
}
}

namespace RealmcCore {

// The library's memory functions (source/lib/memcard_memalloc.cpp). GetMemAllocator sets the
// allocator when given one and returns the current one (asserting that one is set); the others
// allocate and free through it, the allocations named for the memory tracking.
EA::Allocator::ICoreAllocator *GetMemAllocator(EA::Allocator::ICoreAllocator *allocator = NULL);

void *AllocateMem(const char *name, unsigned int size);

void FreeMem(void *ptr);

void FreeMemSize(void *ptr, unsigned int size);

/// The library's EASTL allocator: allocations are made with a name for the memory tracking.
class allocator : public eastl::allocator
{
public:
    allocator(const allocator &, const char *);

    allocator(const allocator &x);

    allocator(const char *);

    allocator &operator=(const allocator &x);

    // The flags default to 0 as in eastl::allocator: EASTL containers call allocate(n).
    void *allocate(unsigned int n, unsigned int alignment, unsigned int offset, int flags = 0);

    void *allocate(unsigned int n, int flags = 0);

    void deallocate(void *, unsigned int);
};

} // namespace RealmcCore

#endif // REALMEMCARD_CORE_MEMALLOC_H
