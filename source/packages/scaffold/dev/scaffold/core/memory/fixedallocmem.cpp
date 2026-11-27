// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Allocation callbacks for the fixed-size allocators: allocate and free through the
/// EA::Allocator::ICoreAllocator passed as the context.

#include "fixedallocmem.h"

#include "coreallocator/icoreallocator_interface.h"

/**
  \brief Allocates a block for a fixed-size allocator.
  \param nSize     The size of the block.
  \param pContext  The EA::Allocator::ICoreAllocator to allocate from.
  \return          The block.
*/
// 0x837343B0
void *FixedAllocatorAlloc(unsigned int nSize, void *pContext)
{
    return static_cast<EA::Allocator::ICoreAllocator *>(pContext)->Alloc(nSize, "FixedAllocator", 0);
}

/**
  \brief Frees a block of a fixed-size allocator.
  \param mem       The block.
  \param pContext  The EA::Allocator::ICoreAllocator it came from.
*/
// 0x837343D8
void FixedAllocatorFree(void *mem, void *pContext)
{
    static_cast<EA::Allocator::ICoreAllocator *>(pContext)->Free(mem, 0);
}
