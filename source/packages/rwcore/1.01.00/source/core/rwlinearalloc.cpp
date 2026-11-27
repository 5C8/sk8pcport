// (c) Electronic Arts. All Rights Reserved.

/// \file
/// A linear memory allocator (deprecated: every function reports itself on the system channel).

/*************************************************************************************************************
 Includes
 */
#include "rw/core/base/ostypes.h"
#include "rw/core/debug/debug.h"
#include "rw/core/linearalloc.h"

/*************************************************************************************************************
 Static Variables
 */

/// The heap the allocation functions work on (set by RwLinearAllocSetCurrentHeap).
static RwLinearAllocHeap *rw_Heap = NULL;

/*************************************************************************************************************
 Functions
 */

/**
  \brief Deprecated: initializes a heap on a block of memory.
  \param heap  The heap to initialize.
  \param mem   The memory allocations are taken from.
  \param size  The size of the memory in bytes.
  \return      heap.
*/
// 0x833D09A8
#line 55
RwLinearAllocHeap *
RwLinearAllocInitializeHeap(RwLinearAllocHeap *heap, void *mem, unsigned int size)
{
    // Deprecated functionality: reported on the system channel.
    rwDEPRECATED();
    rwASSERT(heap);
    rwASSERT(mem);

    heap->memory = mem;
    heap->numAllocations = 0;
    heap->numAlignmentBytes = 0;
    heap->currentUsage = 0;
    heap->heapSize = size;

    return heap;
}

/**
  \brief Deprecated: makes a heap the current one.
  \param heap  The new current heap.
  \return      The previous current heap.
*/
// 0x833D0AC8
#line 73
RwLinearAllocHeap *
RwLinearAllocSetCurrentHeap(RwLinearAllocHeap *heap)
{
    RwLinearAllocHeap *oldHeap;

    // Deprecated functionality: reported on the system channel.
    rwDEPRECATED();

    oldHeap = rw_Heap;

    rw_Heap = heap;

    return oldHeap;
}

/**
  \brief Deprecated: returns the current heap.
*/
// 0x833D0B20
#line 89
RwLinearAllocHeap *
RwLinearAllocGetCurrentHeap()
{
    // Deprecated functionality: reported on the system channel.
    rwDEPRECATED();

    return rw_Heap;
}

/**
  \brief Deprecated: allocates memory from the current heap.
  \param size       The size of the allocation in bytes.
  \param alignment  The alignment of the allocation (0 or 1: none).
  \return           The memory, or 0 if the heap does not have enough space left.
*/
// 0x833D0B68
#line 99
void *
RwLinearAllocAlloc(unsigned int size, unsigned int alignment)
{
    void        *mem;
    unsigned int padding;

    // Deprecated functionality: reported on the system channel.
    rwDEPRECATED();
    rwASSERT(rw_Heap);

    /* Calculate alignment padding */
    if (alignment > 0)
    {
        void *currentPtr = rw::MemAddOffset(rw_Heap->memory, rw_Heap->currentUsage);
        padding = static_cast<unsigned int>(reinterpret_cast<rw::HostPtr>(rw::MemAlign(currentPtr, alignment)) -
                                            reinterpret_cast<rw::HostPtr>(currentPtr));
    }
    else
    {
        padding = 0;
    }

    /* Check there is enough space */
    if ((rw_Heap->currentUsage + padding + size) > rw_Heap->heapSize)
    {
        return (void *)0;
    }

    mem = (void *)((unsigned char *)rw_Heap->memory + rw_Heap->currentUsage + padding);

    rw_Heap->numAllocations++;
    rw_Heap->numAlignmentBytes += padding;
    rw_Heap->currentUsage += (padding + size);

    return mem;
}

/**
  \brief Deprecated: saves the state of the current heap.
  \param restorePoint  Receives the allocation count, padding and bytes used.
*/
// 0x833D0CA8
#line 137
void
RwLinearAllocGetCurrentHeapRestorePoint(RwLinearAllocHeapRestorePoint *restorePoint)
{
    // Deprecated functionality: reported on the system channel.
    rwDEPRECATED();
    rwASSERT(rw_Heap != NULL);
    rwASSERT(restorePoint != NULL);

    restorePoint->numAllocations = rw_Heap->numAllocations;
    restorePoint->numAlignmentBytes = rw_Heap->numAlignmentBytes;
    restorePoint->currentUsage = rw_Heap->currentUsage;
}

/**
  \brief Deprecated: rolls the current heap back to a saved state, releasing every allocation
         taken since.
  \param restorePoint  A state saved by RwLinearAllocGetCurrentHeapRestorePoint.
*/
// 0x833D0DD0
#line 153
void
RwLinearAllocSetCurrentHeapRestorePoint(const RwLinearAllocHeapRestorePoint *restorePoint)
{
    // Deprecated functionality: reported on the system channel.
    rwDEPRECATED();
    rwASSERT(rw_Heap != NULL);
    rwASSERT(restorePoint != NULL);
    rwASSERT(rw_Heap->currentUsage >= restorePoint->currentUsage);

    rw_Heap->numAllocations = restorePoint->numAllocations;
    rw_Heap->numAlignmentBytes = restorePoint->numAlignmentBytes;
    rw_Heap->currentUsage = restorePoint->currentUsage;
}
