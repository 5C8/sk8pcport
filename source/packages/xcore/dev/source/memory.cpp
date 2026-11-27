// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore memory: the global operator new and delete, which take every block from an
/// EA::Allocator::ICoreAllocator (the default allocator unless one is passed).

#include "coreallocator/icoreallocator_interface.h"
#include "xcore/impl/memory.h"

/// Flag operator new[] adds to the flags it passes to the allocator: the block holds an array.
enum { kMemFlagArray = 0x1000000 };

// 0x8390FDB0
void *operator new(size_t size)
{
    return EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(size, "Unnamed", EA::Allocator::MEM_PERM);
}

// 0x8390FE00
void *operator new[](size_t size)
{
    return EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(size, "Unnamed", EA::Allocator::MEM_PERM | kMemFlagArray);
}

// 0x8390FE50
void operator delete(void *ptr)
{
    // Size 0: unknown.
    EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Free(ptr, 0);
}

// 0x8390FE98
void operator delete[](void *ptr)
{
    EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Free(ptr, 0);
}

// 0x8390FEE0
void operator delete(void *ptr, size_t size)
{
    EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Free(ptr, size);
}

// 0x8390FF30
void operator delete[](void *ptr, size_t size)
{
    EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Free(ptr, size);
}

// 0x8390FF80
void *operator new(size_t size, const char *debug_name, unsigned int flags, EA::Allocator::ICoreAllocator *allocator)
{
    return allocator->Alloc(size, debug_name, flags);
}

// 0x8390FFA8
void *operator new[](size_t size, const char *debug_name, unsigned int flags, EA::Allocator::ICoreAllocator *allocator)
{
    return allocator->Alloc(size, debug_name, flags | kMemFlagArray);
}

// 0x8390FFD0
void *operator new(size_t size, const char *debug_name, unsigned int flags, int alignment, int alignOffset, EA::Allocator::ICoreAllocator *allocator)
{
    return allocator->Alloc(size, debug_name, flags, alignment, alignOffset);
}

// 0x83910000
void *operator new[](size_t size, const char *debug_name, unsigned int flags, int alignment, int alignOffset, EA::Allocator::ICoreAllocator *allocator)
{
    return allocator->Alloc(size, debug_name, flags | kMemFlagArray, alignment, alignOffset);
}
