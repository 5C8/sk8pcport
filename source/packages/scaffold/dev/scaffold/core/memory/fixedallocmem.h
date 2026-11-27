// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Allocation callbacks for the fixed-size allocators: allocate and free through the
/// EA::Allocator::ICoreAllocator passed as the context.

#ifndef SCAFFOLD_CORE_MEMORY_FIXEDALLOCMEM_H
#define SCAFFOLD_CORE_MEMORY_FIXEDALLOCMEM_H

#if defined _MSC_VER
    #pragma once
#endif

void *FixedAllocatorAlloc(unsigned int nSize, void *pContext);

void FixedAllocatorFree(void *mem, void *pContext);

#endif // SCAFFOLD_CORE_MEMORY_FIXEDALLOCMEM_H
