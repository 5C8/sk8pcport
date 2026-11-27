// (c) Electronic Arts. All Rights Reserved.

/// \file
/// fixed_pool_base::init: carves a fixed-size pool's buffer into nodes and links them into the
/// free list.

#include "EASTL/internal/fixed_pool.h"

namespace eastl {

/**
  \brief Makes the free list: aligns the start of pMemory to alignment and links the nodes of
         nodeSize bytes that fit in the buffer into the list, in address order. Resets the
         usage counters.

  The last node is found from the unaligned buffer start ((memorySize / nodeSize - 1) nodes on),
  so with an unaligned buffer the list ends one node early rather than past the buffer.

  \param pMemory          The buffer.
  \param memorySize       Size of the buffer in bytes.
  \param nodeSize         Size of a node in bytes (raised to the size of a Link, aligned, if smaller).
  \param alignment        Alignment of the nodes: a power of 2 (0 counts as 1).
  \param alignmentOffset  Not supported (ignored).
*/
// 0x8371C910
void fixed_pool_base::init(void *pMemory, size_t memorySize, size_t nodeSize, size_t alignment, size_t /*alignmentOffset*/)
{
    // To do: Support alignmentOffset.

    mnCurrentSize = 0;
    mnPeakSize    = 0;

    // Assert that alignment is a power of 2 value (e.g. 1, 2, 4, 8, 16, etc.)
    EASTL_ASSERT((alignment & (alignment - 1)) == 0);

    // Make sure alignment is a valid value.
    if (alignment < 1)
        alignment = 1;

    // The node size must be at least as big as a Link, which itself is sizeof(void *).
    if (nodeSize < sizeof(Link))
        nodeSize = ((sizeof(Link) + (alignment - 1))) & ~(alignment - 1);

    Link *pNode           = (Link *)(((size_t)pMemory + (alignment - 1)) & ~(alignment - 1));
    Link *const pNodeLast = (Link *)((char *)pMemory + ((memorySize / nodeSize) - 1) * nodeSize);

    for (mpHead = pNode; pNode < pNodeLast; pNode = pNode->mpNext)
        pNode->mpNext = (Link *)((char *)pNode + nodeSize);

    pNode->mpNext = NULL;
}

} // namespace eastl
