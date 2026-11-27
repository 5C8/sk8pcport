// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PlasmaSDK's EASTL (namespace plasma_eastl): fixed_pool_base::init, which links a pool's nodes.

#include "eastl/internal/fixed_pool.h"

namespace plasma_eastl {


/**
  \brief Makes the free list: links the nodes that fit in the buffer, in address order.
  \param pMemory     The buffer (its start is aligned up to alignment).
  \param memorySize  Size of the buffer in bytes.
  \param nodeSize    Size of a node in bytes (raised to the size of a Link, aligned, if smaller).
  \param alignment   Alignment of the nodes: a power of 2 (0 counts as 1).
*/
// 0x83252250
void fixed_pool_base::init(void *pMemory, size_t memorySize, size_t nodeSize, size_t alignment, size_t /*alignmentOffset*/)
{
    // To do: Support alignmentOffset.


    mnCurrentSize = 0;
    mnPeakSize    = 0;


    // Assert that alignment is a power of 2 value (e.g. 1, 2, 4, 8, 16, etc.)
    PLASMA_EASTL_ASSERT((alignment & (alignment - 1)) == 0);

    // Make sure alignment is a valid value.
    if (alignment < 1)
        alignment = 1;

    // The node size must be at least as big as a Link, which itself is sizeof(void *).
    if (nodeSize < sizeof(Link))
        nodeSize = ((sizeof(Link) + (alignment - 1))) & ~(alignment - 1);


    // Only whole nodes count.
    memorySize = (memorySize / nodeSize) * nodeSize;

    // The end is counted from the unaligned start: an unaligned buffer loses its last node.
    Link *pCurrent = (Link *)(((size_t)pMemory + (alignment - 1)) & ~(alignment - 1));
    Link *pEnd     = (Link *)((char *)pMemory + memorySize - nodeSize);

    for (mpHead = pCurrent; pCurrent < pEnd; pCurrent = pCurrent->mpNext)
        pCurrent->mpNext = (Link *)((char *)pCurrent + nodeSize);

    pCurrent->mpNext = NULL;
}

} // namespace plasma_eastl
