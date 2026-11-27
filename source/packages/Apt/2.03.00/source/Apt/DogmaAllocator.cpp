// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DOGMA_PoolManager: Apt's pool allocator. Small blocks (up to mnMaxSizeAllocation, in 4-byte
/// size classes) come from per-size free lists or the unused end of a chain of pools (overflow
/// pools are added as needed); bigger ones go to the game's allocator, optionally tracked in a
/// list. SizeVerifyAllocate / SizeVerifyDeallocate store the size in front of the block and check
/// it on free.
/// Apt.lib shipped without debug info: this file was rebuilt from the binary (names of locals are
/// reconstructions); Apt 3.02.02 DogmaAllocator.cpp is the model and gives the definition order.
/// The binary's asserts name this file "DogmaAllocator.cpp" without a path; the #line directives
/// give that name and the binary's lines. Version 2.03 differences from 3.02.02: one byte counter
/// (mnBytesAllocated) for pool and outside blocks, GetTotalBytesUsed sums the pools, the extra
/// counters are always on, no 0xCD fill of allocated blocks (freed blocks are filled with 0xCD),
/// an overflow pool is made even when its size is 0 (after the assert).

#include <string.h>

#include "_Apt.h"
#include "DogmaAllocator.h"

/// Block sizes are multiples of this.
#define DOGMA_ALLOCATION_GRANULARITY    4

/**
  \brief The next pool of the chain.
  \return  The pool, or NULL.
*/
// 0x839F0A08
_DOGMA_MemPool *_DOGMA_MemPool::GetNextPool() const
{
    return mpNextPool;
}

/**
  \brief Allocates a pool manager from the game's allocator.
  \param size  Size of the object in bytes.
  \return      The memory.
*/
// 0x839F0A10
void *DOGMA_PoolManager::operator new(unsigned int size)
{
    return gAptFuncs.pfnMemAlloc(size);
}

/**
  \brief Frees a pool manager.
  \param p     The memory.
  \param size  Size of the object in bytes.
*/
// 0x839F0A20
void DOGMA_PoolManager::operator delete(void *p, unsigned int size)
{
    gAptFuncs.pfnMemFreeSize(p, size);
}

/**
  \brief Arrays of pool managers are not supported (asserts).
  \param size  Size in bytes.
  \return      The memory.
*/
// 0x839F0A38
void *DOGMA_PoolManager::operator new[](unsigned int size)
{
#line 136 "DogmaAllocator.cpp"
    APT_ASSERT(false && "Garbage collected Objects should never be created in Arrays!!!");
    return gAptFuncs.pfnMemAlloc(size);
}

/**
  \brief Arrays of pool managers are not supported (asserts).
  \param p  The memory.
*/
// 0x839F0AA0
void DOGMA_PoolManager::operator delete[](void *p)
{
#line 141 "DogmaAllocator.cpp"
    APT_ASSERT(false && "Garbage collected Objects should never be created in Arrays!!!");
    gAptFuncs.pfnMemFree(p);
}

/**
  \brief Makes a pool manager with its main pool.
  \param mainPoolSizeBytes             Size of the main pool (header included).
  \param overflowPoolSizeBytes         Size of each overflow pool.
  \param minSizeAllocation             Smallest block size.
  \param maxSizeAllocation             Biggest block size served from the pools.
  \param nOffsetToStoreNextInFreeItem  Byte offset of the next link in a free block.
  \param bStoreFreeBlockSize           Whether free blocks keep their size (checked on reuse).
  \param nOffsetToStoreSizeInFreeItem  Byte offset of that size in a free block.
  \param bTrackOusideAllocations       Whether blocks from the game's allocator are listed.
*/
// 0x839F0B08
DOGMA_PoolManager::DOGMA_PoolManager(unsigned int mainPoolSizeBytes,
        unsigned int overflowPoolSizeBytes,
        unsigned int minSizeAllocation,
        unsigned int maxSizeAllocation,
        unsigned char nOffsetToStoreNextInFreeItem,
        bool bStoreFreeBlockSize, unsigned char nOffsetToStoreSizeInFreeItem,
        bool bTrackOusideAllocations)
: mpaFirstFreeBySize(NULL),
  mpFirstPool(NULL),
  mnOverflowPoolSize(overflowPoolSizeBytes),
  mnMaxSizeAllocation(maxSizeAllocation),
  mnMinimumAllocationSize(minSizeAllocation),
  mbStoreFreeBlockSize(bStoreFreeBlockSize),
  mbTrackOutsideAllocations(bTrackOusideAllocations),
  mpFirstOutSideAllocation(NULL),
  mnItemsAllocated(0),
  mnItemsFreed(0)
{
    // The minimum block must have room for the next link (and the size if kept) at their
    // offsets.
    unsigned int minSizeForNextPtrAndSize = nOffsetToStoreNextInFreeItem + sizeof(unsigned int);
    if (bStoreFreeBlockSize)
    {
        unsigned int minSizeForSize = nOffsetToStoreSizeInFreeItem + sizeof(unsigned int);
        if (minSizeForSize > minSizeForNextPtrAndSize)
        {
            minSizeForNextPtrAndSize = minSizeForSize;
        }
    }
    if (mnMinimumAllocationSize < minSizeForNextPtrAndSize)
    {
        mnMinimumAllocationSize = minSizeForNextPtrAndSize;
    }
#line 179 "DogmaAllocator.cpp"
    APT_ASSERT(mnMaxSizeAllocation >= mnMinimumAllocationSize);

    mnBytesAllocated = 0;
    mnBytesInFreeLists = 0;

    // the statistics per size class, cleared
    mpaAllocDataPerSize = (AllocationDataPerSize *)gAptFuncs.pfnMemAlloc(((mnMaxSizeAllocation / DOGMA_ALLOCATION_GRANULARITY) + 1) * sizeof(AllocationDataPerSize));
    for (unsigned int i = 0; i < (mnMaxSizeAllocation / DOGMA_ALLOCATION_GRANULARITY) + 1; i++)
    {
        mpaAllocDataPerSize[i].nAllocationCount = 0;
        mpaAllocDataPerSize[i].nCurrentlyAllocated = 0;
        mpaAllocDataPerSize[i].nMaxAllocatedAtAnyOneTime = 0;
    }

    // one free list head per size class
    mpaFirstFreeBySize = (unsigned int **)gAptFuncs.pfnMemAlloc(((mnMaxSizeAllocation / DOGMA_ALLOCATION_GRANULARITY) * sizeof(void *)) + sizeof(unsigned int));
    mpFirstPool = (DOGMA_MemPool *)gAptFuncs.pfnMemAlloc(mainPoolSizeBytes);
    memset(mpaFirstFreeBySize, 0, ((mnMaxSizeAllocation / DOGMA_ALLOCATION_GRANULARITY) * sizeof(void *)) + sizeof(unsigned int));
    memset(mpFirstPool, 0x0d, mainPoolSizeBytes);

    mnOffsetToStoreNext = nOffsetToStoreNextInFreeItem / sizeof(void *);
    mnOffsetToStoreSize = nOffsetToStoreSizeInFreeItem / sizeof(void *);

    mpFirstPool->SetupPool(NULL, mainPoolSizeBytes);
}

/**
  \brief Frees the free list heads, the statistics, every pool and the tracked outside
         allocations.
*/
// 0x839F0CD0
DOGMA_PoolManager::~DOGMA_PoolManager()
{
    gAptFuncs.pfnMemFreeSize(mpaFirstFreeBySize, ((mnMaxSizeAllocation / DOGMA_ALLOCATION_GRANULARITY) * sizeof(void *)) + sizeof(unsigned int));
    gAptFuncs.pfnMemFreeSize(mpaAllocDataPerSize, ((mnMaxSizeAllocation / DOGMA_ALLOCATION_GRANULARITY) + 1) * sizeof(AllocationDataPerSize));

    {
        DOGMA_MemPool *pPool = mpFirstPool;
        DOGMA_MemPool *pNextPool = NULL;

        do
        {
            pNextPool = pPool->GetNextPool();
            gAptFuncs.pfnMemFree(pPool);
            pPool = pNextPool;
        } while (pPool);
    }

    if (mbTrackOutsideAllocations)
    {
        OutsideAllocationT *pCurrent = mpFirstOutSideAllocation;
        while (pCurrent != NULL)
        {
            OutsideAllocationT *pNext = pCurrent->pNext;
            gAptFuncs.pfnMemFree(pCurrent);
            pCurrent = pNext;
        }
    }
}

/**
  \brief The first tracked outside allocation.
  \return  Its memory, or NULL (none, or not tracked).
*/
// 0x839F0D90
void *DOGMA_PoolManager::GetFirstOutsideAllocation()
{
    if (!mbTrackOutsideAllocations)
        return NULL;

    OutsideAllocationT *pHead = mpFirstOutSideAllocation;

    if (pHead == NULL)
        return NULL;

    return pHead->GetReturnedPointer();
}

/**
  \brief The tracked outside allocation after another.
  \param pCurrent  The memory of the current one.
  \return          The next one's memory, or NULL.
*/
// 0x839F0DC0
void *DOGMA_PoolManager::GetNextOutsideAllocation(const void *pCurrent)
{
    OutsideAllocationT *poa = OutsideAllocationT::GetStructPointerFromReturnedPointer(pCurrent)->pNext;

    if (poa == NULL)
        return NULL;

    return poa->GetReturnedPointer();
}

/**
  \brief Allocates a block that keeps its size in front of it (SizeVerifyDeallocate checks it).
  \param nAllocatedSize  Size in bytes.
  \return                The block.
*/
// 0x83A00A30
void *DOGMA_PoolManager::SizeVerifyAllocate(unsigned int nAllocatedSize)
{
#line 357 "DogmaAllocator.cpp"
    APT_ASSERT(nAllocatedSize != 0);
    unsigned int *pBuffer = (unsigned int *)Allocate(nAllocatedSize + sizeof(unsigned int));
    *pBuffer = nAllocatedSize;
    return ++pBuffer;
}

/**
  \brief Frees a block from SizeVerifyAllocate, checking its size.
  \param pNowFree        The block.
  \param nAllocatedSize  Its size in bytes.
  \return                Whether it went back to a pool.
*/
// 0x83A00AA8
bool DOGMA_PoolManager::SizeVerifyDeallocate(void *pNowFree, unsigned int nAllocatedSize)
{
    unsigned int *pBuffer = (unsigned int *)pNowFree;
    pBuffer--;
#line 388 "DogmaAllocator.cpp"
    APT_ASSERT( *pBuffer == nAllocatedSize && "Buffer Deallocated with the wrong Size!!!!");
    return Deallocate(pBuffer, nAllocatedSize + sizeof(unsigned int));
}

/**
  \brief Allocates a block: from the free list of its size, else the end of a pool, else a new
         overflow pool; blocks bigger than mnMaxSizeAllocation come from the game's allocator.
  \param nAllocatedSize  Size in bytes.
  \return                The block.
*/
// 0x839FBDD8
void *DOGMA_PoolManager::Allocate(unsigned int nAllocatedSize)
{
    void *pReturn = NULL;
    unsigned int nSize = ToNextValidSize(nAllocatedSize);

    mnItemsAllocated++;
    mnBytesAllocated += nSize;

    if (nSize <= mnMaxSizeAllocation)
    {
        mpaAllocDataPerSize[nSize / DOGMA_ALLOCATION_GRANULARITY].nAllocationCount++;
        mpaAllocDataPerSize[nSize / DOGMA_ALLOCATION_GRANULARITY].nCurrentlyAllocated++;
        if (mpaAllocDataPerSize[nSize / DOGMA_ALLOCATION_GRANULARITY].nCurrentlyAllocated > mpaAllocDataPerSize[nSize / DOGMA_ALLOCATION_GRANULARITY].nMaxAllocatedAtAnyOneTime)
        {
            mpaAllocDataPerSize[nSize / DOGMA_ALLOCATION_GRANULARITY].nMaxAllocatedAtAnyOneTime = mpaAllocDataPerSize[nSize / DOGMA_ALLOCATION_GRANULARITY].nCurrentlyAllocated;
        }
    }

    if (nSize > mnMaxSizeAllocation)
    {
        if (!mbTrackOutsideAllocations)
        {
            return gAptFuncs.pfnMemAlloc(nAllocatedSize);
        }
        else
        {
            nAllocatedSize += OutsideAllocationT::GetStructOverHead();
            OutsideAllocationT *poa = (OutsideAllocationT *)gAptFuncs.pfnMemAlloc(nAllocatedSize);
            poa->pPrev = NULL;

            poa->pNext = mpFirstOutSideAllocation;
            if (poa->pNext != NULL)
            {
                poa->pNext->pPrev = poa;
            }
            mpFirstOutSideAllocation = poa;

            pReturn = poa->GetReturnedPointer();
            return (pReturn);
        }
    }

    // a free block of this size
    pReturn = ConsumeFreeBlockBySize(nSize);
    if (pReturn)
    {
        return (pReturn);
    }

    // free memory at the end of a pool
    {
        DOGMA_MemPool *pPool = mpFirstPool;

        do
        {
            if (pPool->CanFitBytes(nSize))
            {
                pReturn = pPool->ConsumeBytes(nSize);
                return (pReturn);
            }

            pPool = pPool->GetNextPool();
        } while (pPool);
    }

    // a new overflow pool, put first once the block is taken from it
    {
#line 638 "DogmaAllocator.cpp"
        APT_ASSERT(mnOverflowPoolSize != 0 && "Attempting to allocate a overflow pool of 0 bytes");
        DOGMA_MemPool *pPool = (DOGMA_MemPool *)gAptFuncs.pfnMemAlloc(mnOverflowPoolSize);
        memset(pPool, 0x0d, mnOverflowPoolSize);
        pPool->SetupPool(mpFirstPool, mnOverflowPoolSize);
#line 649 "DogmaAllocator.cpp"
        APT_ASSERT( pPool->CanFitBytes( nSize ) );
        pReturn = pPool->ConsumeBytes(nSize);
        mpFirstPool = pPool;
        return (pReturn);
    }
}

/**
  \brief Frees a block: a pool block (which must be in one of the pools) goes onto the free list
         of its size, a bigger one back to the game's allocator.
  \param pNowFree        The block.
  \param nAllocatedSize  Its size in bytes.
  \return                Whether it went back to a pool.
*/
// 0x839FC000
bool DOGMA_PoolManager::Deallocate(void *pNowFree, unsigned int nAllocatedSize)
{
#line 687 "DogmaAllocator.cpp"
    APT_ASSERT(pNowFree != NULL && "Attempting to Deallocate NULL pointer!")
    unsigned int nSize = ToNextValidSize(nAllocatedSize);

    mnItemsAllocated--;
    mnBytesAllocated -= nSize;

    if (nSize <= mnMaxSizeAllocation)
    {
        mpaAllocDataPerSize[nSize / DOGMA_ALLOCATION_GRANULARITY].nCurrentlyAllocated--;
    }

    if (nSize > mnMaxSizeAllocation)
    {
        if (!mbTrackOutsideAllocations)
        {
            gAptFuncs.pfnMemFreeSize(pNowFree, nAllocatedSize);
        }
        else
        {
            nAllocatedSize += OutsideAllocationT::GetStructOverHead();

            OutsideAllocationT *poa = OutsideAllocationT::GetStructPointerFromReturnedPointer(pNowFree);

            if (poa->pNext)
                poa->pNext->pPrev = poa->pPrev;
            if (poa->pPrev)
                poa->pPrev->pNext = poa->pNext;

            if (mpFirstOutSideAllocation == poa)
                mpFirstOutSideAllocation = poa->pNext;

            gAptFuncs.pfnMemFreeSize(poa, nAllocatedSize);
        }
        return false;
    }

    {
        // the block must be one of ours
        DOGMA_MemPool *pPool = mpFirstPool;

        bool bFound = false;
        do
        {
            if (pPool->PtrIsInThisPool(pNowFree))
            {
                bFound = true;
                break;
            }

            pPool = pPool->GetNextPool();
        } while (pPool);

#line 750 "DogmaAllocator.cpp"
        APT_ASSERT(bFound && "Error! Deallocate recieved pointer to object that was not allocated here!");

        if (bFound == false)
        {
            // crash: this is bad
            char *ptr = NULL;
            *ptr = 0;
        }
    }

    memset(pNowFree, 0xCD, nSize);

    // onto the free list of its size
    AddFreeBlockBySize(pNowFree, nSize);

    return true;
}

/**
  \brief Takes the first block of a size's free list.
  \param nSize  The block size (a size class).
  \return       The block, or NULL.
*/
// 0x839F0DD8
void *DOGMA_PoolManager::ConsumeFreeBlockBySize(unsigned int nSize)
{
    unsigned int nArrayIndex = (nSize / DOGMA_ALLOCATION_GRANULARITY);     // one list per 4 bytes
    unsigned int *pReturn;

    pReturn = mpaFirstFreeBySize[nArrayIndex];

    if (pReturn == NULL)
        return NULL;

    unsigned int *pNextBuffer = (unsigned int *)pReturn[mnOffsetToStoreNext];

    mpaFirstFreeBySize[nArrayIndex] = pNextBuffer;

    if (mbStoreFreeBlockSize)
    {
#line 816 "DogmaAllocator.cpp"
        APT_ASSERT(pReturn[mnOffsetToStoreSize] == (nSize));
    }

    mnItemsFreed--;
    mnBytesInFreeLists -= nSize;

    return (void *)pReturn;
}

/**
  \brief Puts a block at the head of its size's free list.
  \param pNowFree  The block.
  \param nSize     The block size (a size class).
*/
// 0x839F0E88
void DOGMA_PoolManager::AddFreeBlockBySize(void *pNowFree, unsigned int nSize)
{
#line 857 "DogmaAllocator.cpp"
    APT_ASSERT(pNowFree != NULL && "Attempting to Deallocate a NULL Pointer!");
    unsigned int nArrayIndex = nSize / DOGMA_ALLOCATION_GRANULARITY;
    unsigned int *pNewHead = (unsigned int *)pNowFree;
    unsigned int *pOldHead;

    mnItemsFreed++;
    mnBytesInFreeLists += nSize;

    pOldHead = mpaFirstFreeBySize[nArrayIndex];
    pNewHead[mnOffsetToStoreNext] = (unsigned int)pOldHead;

    // finish the block before it is linked in
    if (mbStoreFreeBlockSize)
    {
        pNewHead[mnOffsetToStoreSize] = (nSize);
    }

    mpaFirstFreeBySize[nArrayIndex] = pNewHead;

    return;
}

/**
  \brief The block size used for a request: rounded up to 4 bytes, at least the minimum.
  \param nSize  The requested size.
  \return       The block size.
*/
// 0x839F0F28
unsigned int DOGMA_PoolManager::ToNextValidSize(unsigned int nSize)
{
    // align to the next 4-byte boundary
    if (nSize & (DOGMA_ALLOCATION_GRANULARITY - 1))
    {
        nSize &= ~(DOGMA_ALLOCATION_GRANULARITY - 1);
        nSize += DOGMA_ALLOCATION_GRANULARITY;
    }

    if (nSize < mnMinimumAllocationSize)
    {
        nSize = mnMinimumAllocationSize;
    }
    return nSize;
}

/**
  \brief The bytes handed out from all the pools (free list blocks included).
  \return  The byte count.
*/
// 0x839F0F50
unsigned int DOGMA_PoolManager::GetTotalBytesUsed()
{
    unsigned int nBytesUsed = 0;
    DOGMA_MemPool *pPool = mpFirstPool;

    do
    {
        nBytesUsed += pPool->GetBytesUsed();
        pPool = pPool->GetNextPool();
    } while (pPool);

    return (nBytesUsed);
}
