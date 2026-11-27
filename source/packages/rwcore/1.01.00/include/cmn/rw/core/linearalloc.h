// (c) Electronic Arts. All Rights Reserved.

/// \file
/// A linear memory allocator (deprecated in this version: every function prints a deprecation
/// message): allocations are taken in order from one block of memory and released by going back
/// to a restore point.

#ifndef RW_CORE_LINEARALLOC_H
#define RW_CORE_LINEARALLOC_H

#if defined _MSC_VER
    #pragma once
#endif

typedef struct RwLinearAllocHeap RwLinearAllocHeap;
typedef struct RwLinearAllocHeapRestorePoint RwLinearAllocHeapRestorePoint;

/// The state of a linear allocation heap: its block of memory, the allocations taken from it and
/// the bytes used (alignment padding counted separately).
struct RwLinearAllocHeap
{
    void *memory;
    unsigned int numAllocations;
    unsigned int numAlignmentBytes;
    unsigned int currentUsage;
    unsigned int heapSize;
};

/// A saved heap state (allocation count, padding, bytes used) to roll the current heap back to.
struct RwLinearAllocHeapRestorePoint
{
    unsigned int numAllocations;
    unsigned int numAlignmentBytes;
    unsigned int currentUsage;
};

RwLinearAllocHeap *RwLinearAllocInitializeHeap(RwLinearAllocHeap *heap, void *mem, unsigned int size);

RwLinearAllocHeap *RwLinearAllocSetCurrentHeap(RwLinearAllocHeap *heap);

RwLinearAllocHeap *RwLinearAllocGetCurrentHeap();

void *RwLinearAllocAlloc(unsigned int size, unsigned int alignment);

void RwLinearAllocGetCurrentHeapRestorePoint(RwLinearAllocHeapRestorePoint *restorePoint);

void RwLinearAllocSetCurrentHeapRestorePoint(const RwLinearAllocHeapRestorePoint *restorePoint);

#endif // RW_CORE_LINEARALLOC_H
