// (c) Electronic Arts. All Rights Reserved.

/// \file
/// A free list implementation: pools of same-sized entries allocated in blocks, each block with a
/// bitmap (its heap) of the entries in use.

/*************************************************************************************************************
 Includes
 */
#include "eabase/eabase.h"
#include "rw/core/memory/memoryfunctions.h"
#include "rw/core/memory/linkedlist.h"
#include "rw/core/memory/freelist.h"
#include "rw/core/string.h"

#include <string.h>

namespace rw
{

/*************************************************************************************************************
 Defines
 */

/**
The default block alignment, if no alignment is specified
 */
#define rw_MALLOCALIGNMENT 8

/**
In debug mode, allocated blocks are initialized to this value.
 */
#define rw_ALLOCINITVAL  0xAA

/**
In debug mode, freed blocks are cleared to this value.
 */
#define rw_FREECLEARVAL  0xCD

// This build keeps a list of the free lists in use (the reference's rw_TRACKFREELISTS:
// rw_FreeListList) and has no master free list of free list structures (the reference's
// rw_USEMASTERFORNEWFREELISTS): a free list structure that is not passed in comes from RwMalloc.

/*************************************************************************************************************
 Static Variables
 */

/**
All the free lists in use, linked through their link member: FreeListInitialize adds each one,
FreeListRelease removes it, FreeListModuleClose releases the ones left and
FreeListPurgeAllFreeLists purges them all.
 */
static LinkList rw_FreeListList;

/**
TRUE while the free list module is open (FreeListModuleOpen to FreeListModuleClose).
 */
unsigned int rw_IsFreeListModuleOpened = FALSE;

/*************************************************************************************************************
 Internal Functions
 */

/**
  \brief Opens the free list module: initializes the list of free lists.
  \return TRUE.
*/
// 0x833C1BF0
#line 136
unsigned int
FreeListModuleOpen()
{
    // FreeListInitialize fails until the module is open.
    rwASSERT(FALSE == rw_IsFreeListModuleOpened);

    rw_IsFreeListModuleOpened = TRUE;

    LinkListInitialize(&rw_FreeListList);

    return TRUE;
}

/**
  \brief Closes the free list module (the opposite of FreeListModuleOpen): the free lists still on
  the list of free lists are released.
*/
// 0x833CA850
#line 177
void
FreeListModuleClose()
{
    // Release the free lists the client did not release.
    rwASSERT(rw_IsFreeListModuleOpened);

    LLLink       *link = LinkListGetFirstLLLink(&rw_FreeListList);
    const LLLink *lastLink = LinkListGetTerminator(&rw_FreeListList);
    while (link != lastLink)
    {
        // As shipped: the link's data is taken as the free list, but nothing sets it
        // (FreeListInitialize adds &freeList->link without LLLinkSetData, and
        // FreeListPurgeAllFreeLists takes the link itself as the free list).
        FreeList *freeList = (FreeList *)LLLinkGetData(link);
        FreeListRelease(freeList);

        // The release removed the free list from the list, so the next one is first now.
        link = LinkListGetFirstLLLink(&rw_FreeListList);
    }

    rw_IsFreeListModuleOpened = FALSE;
}

/**
  \brief Returns whether a free list block has no allocated entries.
  \param heap         The start of the block's allocation bitmap.
  \param heapEntries  The number of bytes in the allocation bitmap.
  \return             TRUE if no allocated entry bit is set.
*/
// 0x833BC648
#line 222
static unsigned int
rw_FreeListBlockIsEmpty(unsigned char *heap, unsigned int heapEntries)
{
    uint32_t i;
    uint32_t sum = 0;

    for (i = 0; i < heapEntries; i++)
    {
        sum += heap[i];
    }

    return (0 == sum);
}

/*************************************************************************************************************
 External Functions
 */

/**
  \brief Returns the size in bytes of the memory a free list structure needs, to pass to
  FreeListInitialize. The parameters are not used.
  \return sizeof(FreeList).
*/
// 0x833BC680
#line 247
unsigned int
FreeListGetSize(unsigned int /* entrySize */,
                unsigned int /* entriesPerBlock */,
                unsigned int /* alignment */,
                unsigned int /* blocks */,
                unsigned int /* maxBlocks */)
{
    return sizeof(FreeList);
}

/**
  \brief Returns the alignment of a free list structure. The parameters are not used.
  \return The default alignment, rw_MALLOCALIGNMENT.
*/
// 0x833BC688
#line 261
unsigned int
FreeListGetAlignment(unsigned int /* entrySize */,
                     unsigned int /* entriesPerBlock */,
                     unsigned int /* alignment */,
                     unsigned int /* blocks */,
                     unsigned int /* maxBlocks */)
{
    return rw_MALLOCALIGNMENT;
}

/**
  \brief Creates an empty free list, in the memory given to it if ptr is not NULL. Some blocks may
  be preallocated, so that client code requesting a new entry later does not wait for one.

  The free list must be released later with FreeListRelease.
  \param ptr              Memory for the free list structure (FreeListGetSize bytes), or NULL to
                          allocate it here (with a warning).
  \param entrySize        The size in bytes of an entry.
  \param entriesPerBlock  The number of entries in a block; this must be a multiple of 8.
  \param alignment        The alignment of the entries, a power of 2 (0 defaults to
                          rw_MALLOCALIGNMENT, with a warning).
  \param blocks           The number of blocks to preallocate.
  \param maxBlocks        The maximum number of blocks (stored only).
  \param hint             Not used; set to 0.
  \return                 The new free list, or NULL on failure.
*/
// 0x833CA918
#line 295
FreeList *
FreeListInitialize(void *       ptr,
                   unsigned int entrySize,
                   unsigned int entriesPerBlock,
                   unsigned int alignment,
                   unsigned int blocks,
                   unsigned int maxBlocks,
                   unsigned int /* hint */)
{
    uint32_t  alignedBlockSize;
    uint32_t  heapSize;
    FreeList *freeList;

    rwASSERT(entrySize);
    rwASSERT(entriesPerBlock);
    rwASSERT(!(alignment & (alignment - 1))); /* Assert power of 2 */

    // The module must be open (FreeListModuleOpen).
    if (!rw_IsFreeListModuleOpened)
    {
        rwMESSAGE(("Free List core module not opened"));
        return NULL;
    }

    rwASSERT(rw_IsFreeListModuleOpened);

    freeList = (FreeList *)ptr;

    // Check the alignment.
    if (alignment == 0)
    {
        rwMESSAGE(("Unspecified alignment, defaulting to %d, might be wasting space", rw_MALLOCALIGNMENT));
        alignment = rw_MALLOCALIGNMENT;
    }

    // Determine whether a free list structure was passed in.
    if (NULL == freeList)
    {
        rwMESSAGE(("Warning, allocating memory in FreeListInitialize - "
                   "in RW4, allocated memory should be passed in through 'ptr'"));

        // This build has no master free list of free list structures (the reference's
        // rw_USEMASTERFORNEWFREELISTS, which would take the structure from it with
        // FreeListAlloc): the structure comes from a standard allocation, which
        // FreeListRelease frees again, since its flags do not have
        // RWFREELISTFLAG_STATIC.

        freeList = (FreeList *)RwMalloc(sizeof(FreeList));
        if (NULL == freeList)
        {
            return NULL;
        }
        freeList->flags = 0;
    }
    else
    {
        // Memory passed in: FreeListRelease must not free it.
        freeList->flags = RWFREELISTFLAG_STATIC;
    }

    // Default to freeing empty blocks.
    freeList->flags |= RWFREELISTFLAG_FREEBLOCKS;

    // The size of an aligned entry: entrySize rounded up to the alignment (a power of 2).
    alignedBlockSize = (entrySize + (alignment - 1)) & ~(alignment - 1);

    // The size of a block's heap, its bitmap of used entries: one bit per entry, rounded up to
    // whole bytes.
    heapSize = (entriesPerBlock + 7) >> 3;

    // Set up the free list; the debug build also keeps the requested entry size and a
    // placeholder name.
    freeList->nonAlignedEntrySize = entrySize;
    strcpy((char *)freeList->debugName, "----");
    freeList->entrySize           = (int)alignedBlockSize;
    freeList->entriesPerBlock     = (int)entriesPerBlock;
    freeList->alignment           = (int)alignment;
    freeList->heapSize            = heapSize;
    freeList->maxBlocks           = maxBlocks;

    // Initialize the block list.
    LinkListInitialize(&freeList->blockList);

    // Preallocate the blocks asked for.
    while (blocks > 0)
    {
        void *block;

        // A block is its link on the block list, then its heap (heapSize bytes), then
        // entriesPerBlock aligned entries, with alignment - 1 bytes of room to align the first
        // one.
        block = RwMalloc(sizeof(LLLink) + heapSize +
                         (entriesPerBlock * alignedBlockSize) +
                         alignment - 1);
        if (NULL == block)
        {
            // As shipped: FreeListRelease also removes freeList->link from the list of free
            // lists, which it has not been added to yet (its pointers are not set).
            FreeListRelease(freeList);
            return NULL;
        }

        // Add the block to the block list, with an empty heap.
        LLLinkInitialize((LLLink *)block);
        LinkListAddLLLink(&freeList->blockList, (LLLink *)block);
        memset((uint8_t *)block + sizeof(LLLink), 0, heapSize);
        blocks--;
    }

    // Add the free list to the list of free lists.
    LinkListAddLLLink(&rw_FreeListList, &freeList->link);

    return freeList;
}

/**
  \brief Releases the blocks of memory of a free list, removes it from the list of free lists and,
  unless its memory was passed to FreeListInitialize, frees the free list structure itself.
  \param freeList  The free list.
  \return          TRUE (there is no failure).
  \see FreeListAlloc, FreeListInitialize, FreeListPurge, FreeListForAllUsed,
       FreeListPurgeAllFreeLists
*/
// 0x833C1CA0
#line 435
unsigned int
FreeListRelease(FreeList *freeList)
{
    LLLink       *link;
    const LLLink *lastLink;

    // The blocks are freed first; then the free list leaves the list of free lists and is
    // freed, unless its flags have RWFREELISTFLAG_STATIC.
    rwASSERT(rw_IsFreeListModuleOpened);
    rwASSERT(freeList);

    // Free the blocks.
    link     = LinkListGetFirstLLLink(&freeList->blockList);
    lastLink = LinkListGetTerminator(&freeList->blockList);
    while (link != lastLink)
    {
        LinkListRemoveLLLink(link);
        RwFree(link);
        link = LinkListGetFirstLLLink(&freeList->blockList);
    }

    // Remove the free list from the list of free lists.
    LinkListRemoveLLLink(&freeList->link);

    // Free the free list structure if this module allocated it.
    if (!(freeList->flags & RWFREELISTFLAG_STATIC))
    {
        RwFree(freeList);
    }

    return TRUE;
}

/**
  \brief Retrieves an unused entry from a free list. When no block has an unused entry (or there is
  no block yet), a new block is allocated and its first entry returned.

  In the debug build the entry's memory is filled with rw_ALLOCINITVAL.
  \param freeList  The free list.
  \param hint      Not used; set to 0.
  \return          An unused entry, or NULL if a new block could not be allocated.
  \see FreeListInitialize, FreeListFree, FreeListPurge, FreeListForAllUsed, FreeListRelease
*/
// 0x833C1E30
#line 510
void *
FreeListAlloc(FreeList *freeList,
              unsigned int /* hint */)
{
    uint8_t       heapElement, mask;        // the current heap element and a mask to find a free
                                            // entry in it
    void         *freeEntry = NULL;         // set to a free heap entry if found
    uint32_t      i, j;                     // loop variables
    uint32_t      heapEntries;              // the number of entries (bytes) in a heap
    uint8_t      *heap;                     // the current heap
    LLLink       *link;                     // traverses the block list
    const LLLink *lastLink;
    uint32_t      checkEntries;             // the number of entries not checked yet

    rwASSERT(rw_IsFreeListModuleOpened);

    // The number of heap entries of a block.
    heapEntries = freeList->heapSize;

    // Find a free entry in a heap.
    link     = LinkListGetFirstLLLink(&freeList->blockList);
    lastLink = LinkListGetTerminator(&freeList->blockList);

    while (link != lastLink && NULL == freeEntry)
    {
        heap = (uint8_t *)link + sizeof(LLLink);

        // The block's entries; the bits past them in the last heap element are not checked.
        checkEntries = (uint32_t)freeList->entriesPerBlock;

        for (i = 0; i < heapEntries; i++)
        {
            heapElement = heap[i];

            // Check for a free entry.
            if (heapElement != 0xFF)
            {
                j = 0;
                while (j < 8 && checkEntries > 0)
                {
                    mask = (uint8_t)(0x80 >> j);
                    if ((heapElement & mask) == 0)
                    {
                        heap[i] |= mask;

                        // Align the data block.
                        uint8_t *aligned = (uint8_t *)link + sizeof(LLLink) + heapEntries;
                        aligned = rw::MemAlign(aligned, (uint32_t)freeList->alignment);

                        // Get the entry.
                        freeEntry = aligned + (((i << 3) + j) * freeList->entrySize);

                        break;
                    }
                    j++;
                    checkEntries--;
                }
            }
            else
            {
                checkEntries -= 8;
            }
            if (NULL != freeEntry)
                break;
        }
        // Move on to the next block.
        link = LLLinkGetNext(link);
    }

    // Make sure an entry was found.
    if (NULL == freeEntry)
    {
        // Add a new data block.
        void *dataBlock;

        dataBlock = RwMalloc(sizeof(LLLink) + heapEntries +
                             (freeList->entriesPerBlock * freeList->entrySize) +
                             freeList->alignment - 1);
        if (NULL == dataBlock)
        {
            return NULL;
        }

        // Prepare the new heap.
        memset((uint8_t *)dataBlock + sizeof(LLLink), 0, heapEntries);

        // Add the block to the block list.
        link = (LLLink *)dataBlock;
        LLLinkInitialize(link);
        LinkListAddLLLink(&freeList->blockList, link);

        // Allocate its first entry.
        *((uint8_t *)dataBlock + sizeof(LLLink)) = 0x80;

        // Align the data block: the first entry.
        uint8_t *aligned = (uint8_t *)dataBlock + sizeof(LLLink) + heapEntries;
        aligned = rw::MemAlign(aligned, (uint32_t)freeList->alignment);

        freeEntry = aligned;
    }

    // Debug build: fill the entry with a recognizable value.
    memset(freeEntry, rw_ALLOCINITVAL, (size_t)freeList->entrySize);

    return freeEntry;
}

/**
  \brief Releases an entry that was allocated with FreeListAlloc. The block it is in is freed when
  it has no used entries left, if the free list frees empty blocks (RWFREELISTFLAG_FREEBLOCKS, the
  default).

  In the debug build the entry's memory is overwritten with rw_FREECLEARVAL.
  \param freeList  The free list the entry was allocated from.
  \param entry     The entry to free.
  \return          The free list on success, or NULL if the entry is not in any of its blocks.
*/
// 0x833C2078
#line 630
FreeList *
FreeListFree(FreeList *freeList, void *entry)
{
    uint32_t      heapEntries;
    void         *dataBlock;
    LLLink       *link;
    const LLLink *lastLink;

    rwASSERT(rw_IsFreeListModuleOpened);
    rwASSERT(freeList);

    heapEntries = freeList->heapSize;

    // Find the block the entry is in.
    link     = LinkListGetFirstLLLink(&freeList->blockList);
    lastLink = LinkListGetTerminator(&freeList->blockList);

    while (link != lastLink)
    {
        dataBlock = (void *)((uint8_t *)link + sizeof(LLLink) + heapEntries);

        if (entry >= dataBlock &&
            entry <= (void *)((uint8_t *)dataBlock +
                (freeList->entriesPerBlock * freeList->entrySize)))
        {
            uint8_t *heap;
            size_t   entryIndex;
            size_t   heapElement;
            uint8_t  mask;

            // Found the block: now determine the entry's index.
            entryIndex = (size_t)(((uint8_t *)entry - (uint8_t *)dataBlock) /
                            freeList->entrySize);

            // Get the heap element and the bit mask.
            heapElement = entryIndex >> 3;
            mask        = (uint8_t)(0x80 >> (entryIndex - (heapElement << 3)));

            // Get a pointer to the heap.
            heap = (uint8_t *)link + sizeof(LLLink);

            // Debug build: the entry must be in use.
            if ((heap[heapElement] & mask) == 0)
            {
                rwMESSAGE(("entry %p was not previously allocated", entry));
            }
            rwASSERT(heap[heapElement] & mask);

            // Stamp the entry for debugging.
            memset(entry, rw_FREECLEARVAL, freeList->nonAlignedEntrySize);

            // Mark the heap element as freed.
            heap[heapElement] &= (uint8_t)(~mask);

            // If empty blocks may be freed...
            if (freeList->flags & RWFREELISTFLAG_FREEBLOCKS)
            {
                // ...and this block is now empty, free it.
                if (rw_FreeListBlockIsEmpty(heap, heapEntries))
                {
                    LinkListRemoveLLLink(link);
                    RwFree(link);
                }
            }

            return freeList;
        }

        link = LLLinkGetNext(link);
    }

    // The entry was not found.
    rwASSERTM(FALSE, ("Entry %p was not allocated from this FreeList", entry));

    return NULL;
}

/**
  \brief Releases the memory of the blocks of a free list that have no used entries.
  \param freeList  The free list to purge.
  \return          The amount of memory freed, in bytes.
  \see FreeListAlloc, FreeListInitialize, FreeListFree, FreeListForAllUsed, FreeListRelease,
       FreeListPurgeAllFreeLists
*/
// 0x833C2378
#line 722
int
FreeListPurge(FreeList *freeList)
{
    uint32_t      heapEntries;
    LLLink       *link, *nextLink;
    const LLLink *lastLink;
    uint32_t      blocksFreed = 0;

    rwASSERT(rw_IsFreeListModuleOpened);
    rwASSERT(freeList);

    heapEntries = freeList->heapSize;

    // Free each block whose heap is all clear.
    link     = LinkListGetFirstLLLink(&freeList->blockList);
    lastLink = LinkListGetTerminator(&freeList->blockList);

    while (link != lastLink)
    {
        uint8_t *heap = (uint8_t *)link + sizeof(LLLink);

        nextLink = LLLinkGetNext(link);

        if (rw_FreeListBlockIsEmpty(heap, heapEntries))
        {
            LinkListRemoveLLLink(link);
            RwFree(link);
            blocksFreed++;
        }

        link = nextLink;
    }

    // A block is its entries, its link and its heap.
    return (int)(blocksFreed *
        (freeList->entrySize * freeList->entriesPerBlock + sizeof(LLLink) + heapEntries));
}

/**
  \brief Calls a function on every used entry of a free list, as
  fpCallBack(entry, pData).

  The callback may free entries with FreeListFree (the old implementation supported it): each
  block's heap is copied before its entries are called back, and its next block is taken first.
  \param freeList    The free list.
  \param fpCallBack  The function to call on each used entry.
  \param pData       User data passed to the callback.
  \return            The free list, or NULL if a heap copy could not be allocated.
  \see FreeListAlloc, FreeListInitialize, FreeListFree, FreeListPurge, FreeListRelease,
       FreeListPurgeAllFreeLists
*/
// 0x833C2510
#line 786
FreeList *
FreeListForAllUsed(FreeList *freeList,
                   FreeListCallBack fpCallBack,
                   void *pData)
{
    uint32_t      heapEntries;
    LLLink       *link, *nextLink;
    const LLLink *lastLink;

    rwASSERT(rw_IsFreeListModuleOpened);
    rwASSERT(freeList);
    rwASSERT(fpCallBack);

    heapEntries = freeList->heapSize;

    // For each block:
    link     = LinkListGetFirstLLLink(&freeList->blockList);
    lastLink = LinkListGetTerminator(&freeList->blockList);

    while (link != lastLink)
    {
        uint8_t  *heap, *heapCopy;
        uint32_t  heapElement;
        uint8_t   mask;
        uint32_t  i;

        // Get a pointer to the heap.
        heap = (uint8_t *)link + sizeof(LLLink);

        // Copy the heap's used-entry flags before calling back: a callback may free entries
        // with FreeListFree, which (rightly) frees the whole block once it is empty, while this
        // loop would go on reading the dead block's flags.
        //
        // The entry addresses below are still computed from the block's link, also after a
        // callback has freed the block (as shipped).

        heapCopy = (uint8_t *)RwMalloc(heapEntries);
        if (!heapCopy)
        {
            return NULL;
        }
        RwMemcpy(heapCopy, heap, heapEntries);

        // Keep the next link now: a callback may remove this block from the list (through
        // FreeListFree).
        nextLink = LLLinkGetNext(link);

        // Check each heap element for used entries.
        for (i = 0; i < heapEntries; i++)
        {
            heapElement = heapCopy[i];
            if (0 == heapElement)
            {
                continue;
            }

            // There is a used entry in here somewhere.
            for (uint32_t j = 0; j < 8; j++)
            {
                mask = (uint8_t)(0x80 >> j);
                if (0 == (heapElement & mask))
                {
                    continue;
                }

                // This one is used: align the data block to find the entry's address.
                uint8_t *aligned = (uint8_t *)link + sizeof(LLLink) + heapEntries;
                aligned = rw::MemAlign(aligned, (uint32_t)freeList->alignment);

                uint8_t *entry = aligned + (((i << 3) + j) * freeList->entrySize);

                fpCallBack((void *)entry, pData);
            }
        }

        RwFree(heapCopy);

        link = nextLink;
    }

    return freeList;
}

/**
  \brief Purges all the free lists in use (FreeListPurge on each).
  \return The amount of memory freed, in bytes.
  \see FreeListInitialize, FreeListRelease, FreeListAlloc, FreeListFree, FreeListPurge,
       FreeListForAllUsed
*/
// 0x833C27D8
#line 890
int
FreeListPurgeAllFreeLists()
{
    int memoryFreed = 0;

    // A free list's link is its first member: the link is the free list.
    LLLink       *cur = LinkListGetFirstLLLink(&rw_FreeListList);
    const LLLink *end = LinkListGetTerminator(&rw_FreeListList);
    while (cur != end)
    {
        FreeList *const freeList = (FreeList *)cur;
        memoryFreed += FreeListPurge(freeList);

        cur = LLLinkGetNext(cur);
    }

    return memoryFreed;
}

} // namespace rw
