// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Free lists: pools of same-sized entries allocated in blocks, for fast allocation and freeing.

#ifndef RW_CORE_MEMORY_FREELIST_H
#define RW_CORE_MEMORY_FREELIST_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/memory/linkedlist.h"
#include "rw/core/resource/resourcetarget.h"

namespace rw {

/**
 Free list flag (FreeList::flags): blocks that have no used entries are freed immediately. New free
 lists have it set.
*/
#define RWFREELISTFLAG_FREEBLOCKS 1

/**
 Free list flag (FreeList::flags): the free list was made in memory passed to FreeListInitialize,
 which FreeListRelease must not free.
*/
#define RWFREELISTFLAG_STATIC     2

/// The callback FreeListForAllUsed calls on each used entry.
typedef void (*FreeListCallBack)(void *entry, void *pData);

/// A free list: same-sized entries (entrySize, rounded up to the alignment) allocated in blocks of
/// entriesPerBlock (blockList; at most maxBlocks, 0 for no maximum), each block with a bitmap of its
/// free entries (heapSize bytes). link chains all the free lists.
struct FreeList
{
    LLLink link;
    unsigned int nonAlignedEntrySize;
    unsigned char debugName[5];
    int entrySize;
    int entriesPerBlock;
    unsigned int maxBlocks;
    int alignment;
    unsigned int hint;
    unsigned int heapSize;
    LinkListTag blockList;
    unsigned int flags;
};

/// Nonzero while the free list module is open (FreeListModuleOpen).
extern unsigned int rw_IsFreeListModuleOpened;

unsigned int FreeListModuleOpen();

void FreeListModuleClose();

unsigned int FreeListGetSize(unsigned int entrySize, unsigned int entriesPerBlock, unsigned int alignment, unsigned int blocks, unsigned int maxBlocks);

unsigned int FreeListGetAlignment(unsigned int entrySize, unsigned int entriesPerBlock, unsigned int alignment, unsigned int blocks, unsigned int maxBlocks);

FreeList *FreeListInitialize(void *ptr, unsigned int entrySize, unsigned int entriesPerBlock, unsigned int alignment, unsigned int blocks, unsigned int maxBlocks, unsigned int hint);

unsigned int FreeListRelease(FreeList *freeList);

void *FreeListAlloc(FreeList *freeList, unsigned int hint);

FreeList *FreeListFree(FreeList *freeList, void *entry);

int FreeListPurge(FreeList *freeList);

FreeList *FreeListForAllUsed(FreeList *freeList, FreeListCallBack fpCallBack, void *pData);

int FreeListPurgeAllFreeLists();

} // namespace rw

#endif // RW_CORE_MEMORY_FREELIST_H
