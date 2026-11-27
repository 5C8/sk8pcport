// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SmallObjectAllocator, PPMalloc's small object heap: pools of fixed-size chunks carved from
/// core blocks, with a size-to-pool index table, reports and heap validation.
///
/// The library shipped without debug info, so this file was rebuilt from the binary (names of
/// statics and locals are reconstructions; names and structure follow the PPMalloc 1.23.04
/// reference where this version matches). Function order follows the reference, which agrees with
/// the binary's emission runs; the #line directives put the asserts that reach the CRT assert on
/// the lines the binary passes (29, 826, 864).

#include "ppmalloc/EASmallObjectAllocator.h"
#include "ppmalloc/internal/shared.h"

#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <new>


/// PPM_ASSERT(pAllocator, expression, id, pDescription, pData, pExtra): on failure, calls the
/// allocator's AssertionFailure, or the CRT assert when pAllocator is NULL (as in
/// EAGeneralAllocator.h).
#ifndef PPM_ASSERT
    #define PPM_ASSERT(pAllocator, expression, id, pDescription, pData, pExtra) \
        do { \
            (void)((expression) || (pAllocator ? pAllocator->AssertionFailure(#expression, id, pDescription, pData, pExtra) : assert(!#expression), 0)); \
        } while (0)
#endif

#define PPM_Snprintf _snprintf

/// Capacity of TraceAllocatedMemory's line buffer.
#define PPM_TRACE_BUFFER_SIZE 4000


/// Returns 0 if bExpression holds, else asserts and returns 1 (so checks can both assert and count errors).
#line 26
static int PPM_VERIFY(const EA::Allocator::SmallObjectAllocator *const pAllocator, bool bExpression, int id, const char *pDescription, const void *pData, const void *pLocation)
{
    if (bExpression) return 0;
    PPM_ASSERT(pAllocator, false, id, pDescription, pData, pLocation);
    return 1;
}


namespace EA {
namespace Allocator {

// 0x82268164 - 0x82268174
const unsigned int SmallObjectAllocator::kPoolIndexInvalid;
const int SmallObjectAllocator::kPoolIndexTableIncrement;
const unsigned int SmallObjectAllocator::kPoolIndexCountMax;
const unsigned int SmallObjectAllocator::kPoolSize;
const unsigned int SmallObjectAllocator::kPoolAlignment;


/**
  \brief Returns the alignment of an address: its lowest set bit.
*/
// 0x830CCAA0
inline size_t PPM_GetAlignment(void *p)
{
    return (size_t)(((ptrdiff_t)p ^ ((ptrdiff_t)p - 1)) >> 1) + 1;
}

/**
  \brief Isolates the highest set bit (01000100 -> 01000000; 0 -> 0).
*/
// 0x830CCAB8
inline unsigned int PPM_IsolateHighestBit(unsigned int x)
{
    x |= x >> 1;
    x |= x >> 2;
    x |= x >> 4;
    x |= x >> 8;
    x |= x >> 16;

    return x ^ (x >> 1);
}

/**
  \brief Constructs an empty pool (auto-shrink on).
*/
// 0x830D9F88
SmallObjectAllocator::Pool::Pool()
  : mCoreBlockList(),
    mpCoreBlockCurrent(NULL),
    mnChunkSize(0),
    mnChunkAlignment(0),
    mnCoreBlockSize(0),
    mbAutoShrink(true)
{
}

/**
  \brief Sets the default parameters: 16 pools of 8, 16, ... 128 bytes, 32 chunks per core block.
*/
// 0x830D9FB0
SmallObjectAllocator::Parameters::Parameters()
{
    mnPoolCount = kDefaultPoolCount;
    mnMinAlignment = kDefaultMinAlignment;
    mnMaxMallocWaste = kDefaultMaxMallocWaste;
    mnMaxMallocSize = kDefaultMaxPoolSize;
    mpPoolMemory = NULL;

    for (unsigned int i = 0, n = kDefaultPoolIncrement; i < kDefaultPoolCount; ++i, n += kDefaultPoolIncrement)
    {
        mnPoolSize[i] = n;
        mnCoreBlockSize[i] = GetCoreBlockSizeFromCapacity(kDefaultCoreBlockCapacity, n);
    }
}

/**
  \brief Default constructs the allocator (Init must follow).
*/
// 0x830DF5A8
SmallObjectAllocator::SmallObjectAllocator()
{
    Construct();
}

/**
  \brief Constructs and initializes the allocator.
  \param parameters           The pool configuration.
  \param pAllocationFunction  Allocates core blocks (and the pool array), or NULL.
  \param pFreeFunction        Frees them.
  \param pContext             Context passed to both.
*/
// 0x830DF648
SmallObjectAllocator::SmallObjectAllocator(const Parameters &parameters, CoreAllocationFunction pAllocationFunction,
                                           CoreFreeFunction pFreeFunction, void *pContext)
{
    Construct();
    Init(parameters, pAllocationFunction, pFreeFunction, pContext);
}

/**
  \brief Sets every member to its uninitialized state.
*/
// 0x830DC4B8
void SmallObjectAllocator::Construct()
{
    mPoolArray = NULL;
    mnPoolCount = 0;
    mbPoolAllocated = false;
    mnCoreBlockAlignmentMask = 0;
    mnMaxMallocSize = 0;
    memset(mPoolIndexTable, 0, sizeof(mPoolIndexTable));
    mnMinAlignment = 0;
    mnMaxMallocWaste = 0;
    mpCoreAllocationFunction = NULL;
    mpCoreFreeFunction = NULL;
    mpCoreAllocationContext = NULL;
    mpAssertionFailureFunction = &AssertionFailureFunctionDefault;
    mpAssertionFailureFunctionContext = NULL;
    mpTraceFunction = &TraceFunctionDefault;
    mpTraceFunctionContext = NULL;
    mcTraceFieldDelimiter = (unsigned char)'\t';
    mcTraceRecordDelimiter = (unsigned char)'\n';
}

/**
  \brief Shuts the allocator down.
*/
// 0x830DA010
SmallObjectAllocator::~SmallObjectAllocator()
{
    Shutdown();
}

/**
  \brief Sets the allocator up: the pool array (given or allocated), each pool's chunk size and
         alignment, and the size-to-pool index table.
  \param parameters           The pool configuration.
  \param pAllocationFunction  If not NULL, replaces the core allocation function (with
                              pFreeFunction and pContext).
  \return                     true if the allocator was initialized.
*/
// 0x830DC558
bool SmallObjectAllocator::Init(const Parameters &parameters, CoreAllocationFunction pAllocationFunction,
                                CoreFreeFunction pFreeFunction, void *pContext)
{
    PPM_ASSERT(this, mPoolArray == NULL, kGAErrorInvalidInput, kGAErrorText[kGAErrorInvalidInput], NULL, NULL);

    if (pAllocationFunction)
        SetCoreAllocationFunction(pAllocationFunction, pFreeFunction, pContext);

    if (!mPoolArray) // If not already initialized...
    {
        mnPoolCount = parameters.mnPoolCount;
        mnMaxMallocSize = parameters.mnPoolSize[parameters.mnPoolCount - 1];
        mnMinAlignment = parameters.mnMinAlignment;
        mnMaxMallocWaste = parameters.mnMaxMallocWaste;

        PPM_ASSERT(this, (mnPoolCount >= 1) && (mnPoolCount <= kMaxPoolCount), kGAErrorInvalidInput, kGAErrorText[kGAErrorInvalidInput], NULL, NULL);
        PPM_ASSERT(this, PPM_IsPowerOf2(mnMinAlignment), kGAErrorRequestedAlignmentInvalid, kGAErrorText[kGAErrorRequestedAlignmentInvalid], NULL, NULL);

        if (parameters.mpPoolMemory)
        {
            mPoolArray = (Pool *)parameters.mpPoolMemory;
            mbPoolAllocated = false;
        }
        else
        {
            mPoolArray = (Pool *)AllocatePoolMemory(mnPoolCount);
            mbPoolAllocated = true;
        }

        PPM_ASSERT(this, mPoolArray != NULL, kGAErrorUninitializedHeap, kGAErrorText[kGAErrorUninitializedHeap], NULL, NULL);

        if (mPoolArray)
        {
            PPM_ASSERT(this, PPM_IsAligned(mPoolArray, kPoolAlignment), kGAErrorInvalidInput, kGAErrorText[kGAErrorInvalidInput], NULL, NULL);

            // Set up the pools.
            for (unsigned int i = 0; i < mnPoolCount; ++i)
            {
                new (mPoolArray + i) Pool;

                PPM_ASSERT(this, (parameters.mnPoolSize[i] % kPoolIndexTableIncrement) == 0, kGAErrorInvalidInput, kGAErrorText[kGAErrorInvalidInput], NULL, NULL);
                PPM_ASSERT(this, parameters.mnPoolSize[i] <= kMaxPoolSize, kGAErrorInvalidInput, kGAErrorText[kGAErrorInvalidInput], NULL, NULL);
                PPM_ASSERT(this, (i == 0) || (parameters.mnPoolSize[i] >= parameters.mnPoolSize[i - 1]), kGAErrorInvalidInput, kGAErrorText[kGAErrorInvalidInput], NULL, NULL);

                mPoolArray[i].mnCoreBlockSize = parameters.mnCoreBlockSize[i];
                mPoolArray[i].mnChunkSize = parameters.mnPoolSize[i];

                if (mPoolArray[i].mnChunkSize < kMinPoolSize)
                    mPoolArray[i].mnChunkSize = kMinPoolSize;

                mPoolArray[i].mnChunkAlignment = PPM_IsolateHighestBit(mPoolArray[i].mnChunkSize); // 7, 8, 9, 15, 16, 17, 31, 32, 33 -> 4, 8, 8, 8, 16, 16, 16, 32, 32
            }

            // Set up mPoolIndexTable: each pool owns the entries above the previous pool's size.
            for (unsigned int j = 0; j < mnPoolCount; j++)
            {
                const unsigned int nPoolIndexBegin = j ? ((mPoolArray[j - 1].mnChunkSize - 1) / kPoolIndexTableIncrement) + 1 : 0;
                const unsigned int nPoolIndexEnd = ((mPoolArray[j - 0].mnChunkSize - 1) / kPoolIndexTableIncrement) + 1;

                // Verify that mPoolIndexTable can index the highest memory size.
                PPM_ASSERT(this, nPoolIndexEnd <= kPoolIndexCountMax, kGAErrorInvalidInput, kGAErrorText[kGAErrorInvalidInput], NULL, NULL);

                for (unsigned int k = nPoolIndexBegin; (k < kPoolIndexCountMax) && (k < nPoolIndexEnd); k++)
                    mPoolIndexTable[k] = (unsigned char)j;
            }

            return true;
        }
    }

    return false;
}

/**
  \brief Frees every core block and the pool array if it was allocated here.
  \return  true.
*/
// 0x830CCAF0
bool SmallObjectAllocator::Shutdown()
{
    if (mPoolArray) // If initialized...
    {
        for (unsigned int i = 0; i < mnPoolCount; i++)
        {
            Pool *const pPool = mPoolArray + i;

            for (CoreBlock *pCoreBlock = pPool->mCoreBlockList.mpCoreBlockFirst; pCoreBlock; )
            {
                CoreBlock *const pTemp = pCoreBlock;
                pCoreBlock = pCoreBlock->mpNext;
                FreeCoreBlock(pTemp);
            }

            pPool->~Pool();
        }

        if (mbPoolAllocated)
        {
            FreePoolMemory(mPoolArray);
            mbPoolAllocated = false;
        }

        mPoolArray = NULL;
        mnPoolCount = 0;

        mnCoreBlockAlignmentMask = 0;
    }

    return true;
}

/**
  \brief Returns the size of a core block holding nCoreBlockCapacity chunks of nPoolSize bytes
         (the CoreBlock header, then the chunks; in sync with GrowPool).
*/
// 0x830CCBB0
unsigned int SmallObjectAllocator::GetCoreBlockSizeFromCapacity(unsigned int nCoreBlockCapacity, unsigned int nPoolSize)
{
    const unsigned int nCoreBlockSize = offsetof(CoreBlock, mData) + (nCoreBlockCapacity * nPoolSize);

    return nCoreBlockSize;
}

/**
  \brief Returns how many chunks of nPoolSize bytes a core block of nCoreBlockSize bytes holds.
*/
// 0x830CCBC0
unsigned int SmallObjectAllocator::GetCoreBlockCapacityFromSize(unsigned int nCoreBlockSize, unsigned int nPoolSize)
{
    const unsigned int nCoreBlockCapacity = (nCoreBlockSize - offsetof(CoreBlock, mData)) / nPoolSize;

    return nCoreBlockCapacity;
}

/**
  \brief Returns the parameters set by Init.
  \param parameters  Receives them.
  \return            true if the allocator is initialized.
*/
// 0x830CCBD0
bool SmallObjectAllocator::GetParameters(Parameters &parameters)
{
    if (mPoolArray)
    {
        parameters.mnPoolCount = mnPoolCount;
        parameters.mnMinAlignment = mnMinAlignment;
        parameters.mnMaxMallocWaste = mnMaxMallocWaste;
        parameters.mnMaxMallocSize = mnMaxMallocSize;
        parameters.mpPoolMemory = mPoolArray;

        for (unsigned int i = 0; i < mnPoolCount; ++i)
        {
            parameters.mnPoolSize[i] = mPoolArray[i].mnChunkSize;
            parameters.mnCoreBlockSize[i] = mPoolArray[i].mnCoreBlockSize;
        }

        return true;
    }

    return false;
}

/**
  \brief Sets the callbacks that allocate and free core blocks and pool memory.
*/
// 0x830CCC68
void SmallObjectAllocator::SetCoreAllocationFunction(CoreAllocationFunction pCoreAllocationFunction,
                                                     CoreFreeFunction pCoreFreeFunction,
                                                     void *pCoreBlockAllocationContext)
{
    mpCoreAllocationFunction = pCoreAllocationFunction;
    mpCoreFreeFunction = pCoreFreeFunction;
    mpCoreAllocationContext = pCoreBlockAllocationContext;
}

/**
  \brief Allocates the pool array through the core allocation function.
  \param poolCount  The number of pools.
  \return           The memory, or NULL.
*/
// 0x830DA018
void *SmallObjectAllocator::AllocatePoolMemory(unsigned int poolCount)
{
    PPM_ASSERT(this, mpCoreAllocationFunction != NULL, kGAErrorUninitializedHeap, kGAErrorText[kGAErrorUninitializedHeap], NULL, NULL); // If this fails, it is the user's fault.

    void *pPoolMemory = NULL;

    if (mpCoreAllocationFunction)
        pPoolMemory = mpCoreAllocationFunction(this, poolCount * kPoolSize, kPoolAlignment, 0, mpCoreAllocationContext);

    return pPoolMemory;
}

/**
  \brief Allocates a core block whose chunk data (after the CoreBlock header) is aligned to
         nMinChunkAlignment.
  \return  The core block, or NULL.
*/
// 0x830CCC78
SmallObjectAllocator::CoreBlock *SmallObjectAllocator::AllocateCoreBlock(unsigned int nSize, unsigned int nMinChunkAlignment)
{
    CoreBlock *pCoreBlock = NULL;

    if (mpCoreAllocationFunction)
        pCoreBlock = (CoreBlock *)mpCoreAllocationFunction(this, nSize, nMinChunkAlignment, offsetof(CoreBlock, mData), mpCoreAllocationContext);

    return pCoreBlock;
}

/**
  \brief Allocates a block from the smallest pool that fits nSize, or from a larger pool within
         the allowed waste, growing the pool when none has free chunks.
  \param nSize  The size in bytes.
  \return       The memory (kMinAlignment aligned), or NULL.
*/
// 0x830DF6F8
void *SmallObjectAllocator::Malloc(size_t nSize)
{
    if (nSize <= mnMaxMallocSize) // This should usually be true.
    {
        Top:
        size_t poolIndex = mPoolIndexTable[((int)nSize - 1) / kPoolIndexTableIncrement]; // A power-of-two divide.
        Pool *pPool = mPoolArray + poolIndex;
        CoreBlock *pCoreBlock = pPool->mpCoreBlockCurrent;

        // Verify that pPool is correctly and optimally chosen.
        PPM_ASSERT(this, (nSize <= pPool->mnChunkSize) && ((poolIndex == 0) || (nSize > pPool[-1].mnChunkSize)), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);

        if (pCoreBlock) // Usually true; if not, no core block of this pool has free memory.
        {
            Success:
            PPM_ASSERT(this, (pCoreBlock->mpChunkList != NULL) && (pCoreBlock->mnFreeChunkCount > 0), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
            PPM_ASSERT(this, pCoreBlock->mpChunkList == pCoreBlock->GetChunk(pCoreBlock->mpChunkList), kGAErrorBadUserPtr, kGAErrorText[kGAErrorBadUserPtr], NULL, NULL);

            Chunk *const pChunk = pCoreBlock->mpChunkList;

            pCoreBlock->mnFreeChunkCount--;
            pCoreBlock->mpChunkList = pChunk->mpNext;

            if (pCoreBlock->mpChunkList) // If there are more Chunks in the list (usually true)...
                return pChunk;

            // This core block is now full: allocate from the previous one with free chunks.
            do
                (pPool->mpCoreBlockCurrent = pPool->mpCoreBlockCurrent->mpPrev);
            while (pPool->mpCoreBlockCurrent && !pPool->mpCoreBlockCurrent->mpChunkList);

            return pChunk;
        }

        // The uncommon pathway: use a larger pool within the allowed waste, or grow this one.
        const Pool *const pPoolEnd = mPoolArray + mnPoolCount;

        while ((pPool < pPoolEnd) && (pPool->mnChunkSize < (nSize + mnMaxMallocWaste)))
        {
            if (pPool->mpCoreBlockCurrent)
            {
                pCoreBlock = pPool->mpCoreBlockCurrent;
                goto Success; // An upward goto keeps the code above optimized for the common pathway.
            }

            ++pPool;
        }

        // No existing memory can fund this allocation: add a CoreBlock to the pool.
        if (GrowPool(mPoolArray + poolIndex))
            goto Top;
    }

    // Verify that the user has called Init.
    PPM_ASSERT(this, mPoolArray, kGAErrorUninitializedHeap, kGAErrorText[kGAErrorUninitializedHeap], NULL, NULL);

    return NULL;
}

/**
  \brief Frees a block: returns its chunk to its core block, frees the core block if it became
         unused (auto-shrink, unless it is the current one), else keeps the list sorted.
  \param p      The block, or NULL.
  \param nSize  Its size if known (finds the pool faster), or 0.
*/
// 0x830DCA68
void SmallObjectAllocator::Free(void *p, size_t nSize)
{
    if (p)
    {
        Pool *pPool;
        CoreBlock *pCoreBlock;
        Chunk *const pChunk = (Chunk *)p;

        if (mnCoreBlockAlignmentMask) // If all core block memory comes from identically aligned pages...
        {
            PPM_ASSERT(this, GetAllocationInfo(p, nSize, pPool, pCoreBlock) == pChunk, kGAErrorBadUserPtr, kGAErrorText[kGAErrorBadUserPtr], NULL, NULL);

            pCoreBlock = (CoreBlock *)((size_t)p & mnCoreBlockAlignmentMask);
            pPool = pCoreBlock->mpPool;
        }
        else
        {
            // Search the pools for the CoreBlock that contains p, starting at the pool for nSize.
            const unsigned int poolIndex = (nSize ? (unsigned int)mPoolIndexTable[((int)nSize - 1) / kPoolIndexTableIncrement] : (unsigned int)0);
            Pool *pPoolEnd;

            for (pPool = mPoolArray + poolIndex, pPoolEnd = mPoolArray + mnPoolCount; pPool != pPoolEnd; ++pPool)
            {
                for (pCoreBlock = pPool->mCoreBlockList.mpCoreBlockFirst; pCoreBlock; pCoreBlock = pCoreBlock->mpNext)
                {
                    if (pCoreBlock->Contains(p))
                    {
                        PPM_ASSERT(this, pChunk == pCoreBlock->GetChunk(p), kGAErrorBadUserPtr, kGAErrorText[kGAErrorBadUserPtr], NULL, NULL);
                        goto Success;
                    }
                }
            }

            // The pointer is not recognized.
            PPM_ASSERT(this, false, kGAErrorBadUserPtr, kGAErrorText[kGAErrorBadUserPtr], NULL, NULL);
            return;
        }

        Success:
        pChunk->mpNext = pCoreBlock->mpChunkList;
        pCoreBlock->mpChunkList = pChunk;
        pCoreBlock->mnFreeChunkCount++;

        // Free the CoreBlock if it is now unused and the pool auto-shrinks, but not the current
        // one, to avoid repeatedly shrinking and re-growing.
        if ((pCoreBlock != pPool->mpCoreBlockCurrent) && pPool->mbAutoShrink && (pCoreBlock->mnChunkCount == pCoreBlock->mnFreeChunkCount))
        {
            pPool->mCoreBlockList.Remove(pCoreBlock);
            FreeCoreBlock(pCoreBlock);
        }
        else
        {
            // Keep the list sorted.
            pPool->mCoreBlockList.AdjustCoreBlockPositionFree(pCoreBlock);

            // If there was no CoreBlock to allocate from, this one now has space.
            if (!pPool->mpCoreBlockCurrent)
                pPool->mpCoreBlockCurrent = pCoreBlock;

            // Set mpCoreBlockCurrent to the CoreBlock with the fewest free Chunks (still more than zero).
            while (pPool->mpCoreBlockCurrent->mpNext && (pPool->mpCoreBlockCurrent->mpNext->mnFreeChunkCount > 0))
                pPool->mpCoreBlockCurrent = pPool->mpCoreBlockCurrent->mpNext;
        }
    }
}

/**
  \brief Moves a core block whose free count grew toward the front of the list: in front of
         blocks with as many chunks and no more free ones, full blocks, and blocks with more chunks.
*/
// 0x830DA0C8
void SmallObjectAllocator::CoreBlockList::AdjustCoreBlockPositionFree(CoreBlock *pCoreBlock)
{
    CoreBlock *pTemp = pCoreBlock;

    while (pTemp->mpPrev && (
            // Of an equal chunk count, the CoreBlocks with fewer free Chunks go last (they are
            // less likely to become completely free).
            ((pTemp->mnChunkCount == pTemp->mpPrev->mnChunkCount) && (pTemp->mnFreeChunkCount >= pTemp->mpPrev->mnFreeChunkCount)) ||

            // Full CoreBlocks go to the end of the list.
            !pTemp->mpPrev->mnFreeChunkCount ||

            // CoreBlocks with more Chunks are less likely to ever be completely freed.
            (pTemp->mnChunkCount < pTemp->mpPrev->mnChunkCount)))
    {
        pTemp = pTemp->mpPrev;
    }

    if (pTemp != pCoreBlock)
    {
        Remove(pCoreBlock);
        InsertBefore(pCoreBlock, pTemp);
    }
}

/**
  \brief Adds a core block to a pool and splits it into chunks; it becomes the current one.
  \param pPool  The pool.
  \return       The core block, or NULL if none could be allocated or it had no room for a chunk.
*/
// 0x830DCD88
SmallObjectAllocator::CoreBlock *SmallObjectAllocator::GrowPool(Pool *pPool)
{
    const unsigned int nSize = pPool->mnCoreBlockSize;
    CoreBlock *pCoreBlock = AllocateCoreBlock(nSize, pPool->mnChunkAlignment);

    if (pCoreBlock)
    {
        // This version checks the new block's mnSize before it is set (1.23.04 checks nSize).
        PPM_ASSERT(this, pCoreBlock->mnSize >= sizeof(CoreBlock), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);

        // If all CoreBlocks are equally aligned and each fits within one page of that alignment,
        // a pointer's CoreBlock is found by masking (see Free); give that up when one does not.
        if (mnCoreBlockAlignmentMask)
        {
            const size_t nObservedAlignment = PPM_GetAlignment(pCoreBlock);
            const size_t nObservedAlignmentMask = ~(nObservedAlignment - 1);

            // Verify that if the user specified paged CoreBlocks, they are in fact page sized and aligned.
            PPM_ASSERT(this, (nSize <= nObservedAlignment) && (nObservedAlignmentMask <= mnCoreBlockAlignmentMask), kGAErrorInvalidInput, kGAErrorText[kGAErrorInvalidInput], NULL, NULL);

            if ((nSize > nObservedAlignment) || (nObservedAlignmentMask > mnCoreBlockAlignmentMask))
                mnCoreBlockAlignmentMask = 0;
        }

        // Set up the CoreBlock.
        pCoreBlock->mnSize = nSize;
        pCoreBlock->mnChunkSize = (unsigned short)pPool->mnChunkSize;
        pCoreBlock->mnChunkCount = 0;
        pCoreBlock->mnFreeChunkCount = 0;
        pCoreBlock->mpChunkList = NULL;
        pCoreBlock->mpPool = pPool;

        // Divide the CoreBlock into Chunks.
        Chunk *pStart = (Chunk *)PPM_AlignUp(pCoreBlock->mData, pPool->mnChunkAlignment);
        Chunk *pEnd = (Chunk *)((uintptr_t)pStart + ((((uintptr_t)pCoreBlock + pCoreBlock->mnSize) - (uintptr_t)pStart) / pPool->mnChunkSize * pPool->mnChunkSize));

        PPM_ASSERT(this, pStart < pEnd, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
        PPM_ASSERT(this, PPM_IsAligned(pStart, pPool->mnChunkAlignment), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
        PPM_ASSERT(this, ((uintptr_t)pStart + pPool->mnChunkSize) < ((uintptr_t)pCoreBlock + pCoreBlock->mnSize), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);

        if (pStart < pEnd) // If there is any room (unless the user specified a very small core size)...
        {
            pCoreBlock->mpChunkData = pStart;
            pCoreBlock->mpChunkList = pStart;
            pCoreBlock->mnChunkCount = (unsigned short)(((uintptr_t)pEnd - (uintptr_t)pStart) / pPool->mnChunkSize);

            PPM_ASSERT(this, pStart == pCoreBlock->GetChunk(pStart), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);

            // Link the Chunks into the free list.
            for (unsigned int i = 0; i < pCoreBlock->mnChunkCount; i++)
            {
                PPM_ASSERT(this, ((uintptr_t)pStart + pPool->mnChunkSize) <= ((uintptr_t)pCoreBlock + pCoreBlock->mnSize), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
                PPM_ASSERT(this, PPM_IsAligned(pStart, kMinAlignment), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
                if (PPM_IsPowerOf2(pPool->mnChunkSize))
                    PPM_ASSERT(this, PPM_IsAligned(pStart, pPool->mnChunkAlignment), kGAErrorInvalidInput, kGAErrorText[kGAErrorInvalidInput], NULL, NULL);
                PPM_ASSERT(this, pStart == pCoreBlock->GetChunk(pStart), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);

                if ((i + 1) < pCoreBlock->mnChunkCount) // If there are more loops to do...
                {
                    Chunk *const pNext = (Chunk *)((uintptr_t)pStart + pPool->mnChunkSize);
                    pStart->mpNext = pNext;
                    pStart = pNext;
                }
                else
                    pStart->mpNext = NULL;
            }

            pCoreBlock->mnFreeChunkCount = pCoreBlock->mnChunkCount;
            pPool->mCoreBlockList.PushFront(pCoreBlock);
            pPool->mpCoreBlockCurrent = pCoreBlock;
        }
        else
        {
            // No room for user data: the user needs a larger Parameters::mnCoreBlockSize.
            FreeCoreBlock(pCoreBlock);
            pCoreBlock = NULL;
        }
    }

    return pCoreBlock;
}

/**
  \brief Returns the usable size of a block (its chunk size).
  \param p      The block.
  \param nSize  Its size if known, or 0.
  \return       The usable size, or (size_t)-1 if p is not recognized.
*/
// 0x830DA1A0
size_t SmallObjectAllocator::GetUsableSize(const void *p, size_t nSize) const
{
    Pool *pPool;
    CoreBlock *pCoreBlock;

    if (GetAllocationInfo(p, nSize, pPool, pCoreBlock))
        return pCoreBlock->mnChunkSize;

    return (size_t)-1;
}

/**
  \brief Finds the pool, core block and chunk of a block.
  \param p           The block.
  \param nSize       Its size if known (the search starts at its pool), or 0.
  \param pPool       Receives the pool.
  \param pCoreBlock  Receives the core block.
  \return            The chunk, or NULL if p is not recognized.
*/
// 0x830CCCA0
const SmallObjectAllocator::Chunk *SmallObjectAllocator::GetAllocationInfo(const void *p, size_t nSize, Pool *&pPool, CoreBlock *&pCoreBlock) const
{
    if (mnCoreBlockAlignmentMask) // If all core block memory comes from identically aligned pages...
    {
        // O(1) with respect to the number of CoreBlocks.
        pCoreBlock = (CoreBlock *)((size_t)p & mnCoreBlockAlignmentMask);
        pPool = pCoreBlock->mpPool;

        return (Chunk *)p;
    }
    else
    {
        // O(n) with respect to the number of CoreBlocks.
        const unsigned int poolIndex = (nSize ? (unsigned int)mPoolIndexTable[((int)nSize - 1) / kPoolIndexTableIncrement] : (unsigned int)0);
        Pool *pPoolEnd;

        for (pPool = mPoolArray + poolIndex, pPoolEnd = mPoolArray + mnPoolCount; pPool != pPoolEnd; ++pPool)
        {
            for (pCoreBlock = pPool->mCoreBlockList.mpCoreBlockFirst; pCoreBlock; pCoreBlock = pCoreBlock->mpNext)
            {
                if (pCoreBlock->Contains(p))
                {
                    Chunk *const pChunk = pCoreBlock->GetChunk(p);

                    return pChunk;
                }
            }
        }
    }

    return NULL;
}

/**
  \brief Allocates an aligned block: scans the free chunks of the pool for nSize (and of larger
         pools within the allowed waste) for one with the alignment; grows the pool once.
  \param nSize       The size in bytes.
  \param nAlignment  The alignment (at least kMinAlignment is used).
  \return            The memory, or NULL.
*/
// 0x830DD2D8
void *SmallObjectAllocator::MallocAligned(size_t nSize, size_t nAlignment)
{
    if (nSize <= mnMaxMallocSize) // This should usually be true.
    {
        int growCount = 0;

        if (nAlignment < kMinAlignment)
            nAlignment = kMinAlignment;

        Top:
        size_t poolIndex = mPoolIndexTable[((int)nSize - 1) / kPoolIndexTableIncrement]; // A power-of-two divide.
        Pool *pPool = mPoolArray + poolIndex;
        CoreBlock *pCoreBlock = pPool->mpCoreBlockCurrent;

        Loop:
        // Verify that the CoreBlock after pCoreBlock has no more free space (the list is sorted).
        PPM_ASSERT(this, !pCoreBlock || !pCoreBlock->mpNext || (pCoreBlock->mpNext->mnFreeChunkCount <= pCoreBlock->mnFreeChunkCount), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);

        while (pCoreBlock)
        {
            // Verify that pCoreBlock has free space.
            PPM_ASSERT(this, (pCoreBlock->mpChunkList != NULL) && (pCoreBlock->mnFreeChunkCount > 0), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);

            // Walk the free Chunks of the CoreBlock until one has the desired alignment.
            for (Chunk *pChunk = pCoreBlock->mpChunkList, *pChunkPrev = NULL; pChunk; pChunkPrev = pChunk, pChunk = pChunk->mpNext)
            {
                if (((uintptr_t)pChunk & (nAlignment - 1)) == 0) // If aligned appropriately...
                {
                    pCoreBlock->RemoveChunk(pChunk, pChunkPrev);
                    pCoreBlock->mnFreeChunkCount--;
                    pPool->mCoreBlockList.AdjustCoreBlockPositionMalloc(pCoreBlock);

                    if (pCoreBlock->mpChunkList) // If there are more Chunks in the list...
                        return pChunk; // The most common return pathway.

                    do
                        (pPool->mpCoreBlockCurrent = pPool->mpCoreBlockCurrent->mpPrev);
                    while (pPool->mpCoreBlockCurrent && !pPool->mpCoreBlockCurrent->mpChunkList);

                    return pChunk;
                }
            }

            pCoreBlock = pCoreBlock->mpPrev;
        }

        // The uncommon pathway: look in the larger pools within the allowed waste.
        if (mnMaxMallocWaste >= nAlignment)
        {
            ++pPool;

            for (const Pool *const pPoolEnd = mPoolArray + mnPoolCount;
                 (pPool < pPoolEnd) && (pPool->mnChunkSize < (nSize + mnMaxMallocWaste));
                 pPool++)
            {
                if (pPool->mpCoreBlockCurrent)
                {
                    pCoreBlock = pPool->mpCoreBlockCurrent;
                    goto Loop;
                }
            }
        }

        // Grow the pool only once, and only if a core block of this pool is likely to have a chunk
        // of the alignment (a small '*8' heuristic).
        if ((growCount++ == 0) && ((mPoolArray[poolIndex].mnChunkSize * 8) >= nAlignment) && ((mnMaxMallocSize >= nAlignment * 2)))
        {
            if (GrowPool(mPoolArray + poolIndex))
                goto Top;
        }
    }

    // Verify that the user has called Init.
    PPM_ASSERT(this, mPoolArray, kGAErrorUninitializedHeap, kGAErrorText[kGAErrorUninitializedHeap], NULL, NULL);

    return NULL;
}

/**
  \brief Moves a core block whose free count dropped back behind the blocks with more free
         chunks.
*/
// 0x830DA1F0
void SmallObjectAllocator::CoreBlockList::AdjustCoreBlockPositionMalloc(CoreBlock *pCoreBlock)
{
    CoreBlock *pTemp = pCoreBlock;

    while (pTemp->mpNext && (pTemp->mnFreeChunkCount < pTemp->mpNext->mnFreeChunkCount))
        pTemp = pTemp->mpNext;

    if (pTemp != pCoreBlock)
    {
        Remove(pCoreBlock);
        InsertAfter(pCoreBlock, pTemp);
    }
}

#line 804
/**
  \brief Reallocates a block (C99 semantics: a size of 0 allocates a zero-size block).
  \param pOld      The block, or NULL (then this is Malloc).
  \param nNewSize  The new size.
  \param nOldSize  The old size: needed if pOld is not recognized, else 0.
  \return          pOld if its chunk already fits the new size within the allowed waste, else
                   the new block (pOld freed), or NULL (pOld not freed).
*/
// 0x830DF980
void *SmallObjectAllocator::Realloc(void *pOld, size_t nNewSize, size_t nOldSize)
{
    if (pOld)
    {
        Pool *pPool;
        CoreBlock *pCoreBlock;
        const Chunk *pChunk = GetAllocationInfo(pOld, nOldSize, pPool, pCoreBlock);

        // If the realloc can be a no-op, make it one.
        if (pChunk && (nNewSize < pPool->mnChunkSize) && ((int)nNewSize > (int)(pPool->mnChunkSize - mnMaxMallocWaste)))
            return pOld;

        // Without a recognized pOld, the old size must be given to know how much to copy.
        PPM_ASSERT(this, (pChunk != NULL) || (nOldSize == 0), kGAErrorBadUserPtr, kGAErrorText[kGAErrorBadUserPtr], NULL, NULL);

        void *const pNew = Malloc(nNewSize);

        if (pNew)
        {
            if (pChunk)
                nOldSize = pPool->mnChunkSize;

            const size_t nCopySize = (nOldSize < nNewSize) ? nOldSize : nNewSize;
            memcpy(pNew, pOld, nCopySize);

            if (pChunk)
                Free(pOld, pPool->mnChunkSize);
        }

        return pNew;
    }

    // For a NULL pOld, C89 and C99 call for the behaviour of malloc.
    return Malloc(nNewSize);
}

#line 844
/**
  \brief Sets a runtime option (see enum Option).
  \param option  The option (an int: subclasses may extend the set).
  \param nValue  Its value.
*/
// 0x830DA2B0
void SmallObjectAllocator::SetOption(int option, int nValue)
{
    switch (option)
    {
        case kOptionMaxChunkWaste:
            mnMaxMallocWaste = (unsigned int)(unsigned)nValue;
            break;

        case kOptionGuardFill:
            // Not implemented.
            break;

        case kOptionPagedCoreBlockSize:
        {
            PPM_ASSERT(this, PPM_IsPowerOf2((unsigned)nValue), kGAErrorInvalidInput, kGAErrorText[kGAErrorInvalidInput], NULL, NULL);
            mnCoreBlockAlignmentMask = ~((unsigned int)(unsigned)nValue - 1);
            break;
        }

        case kOptionAutoShrinkAll:
            for (unsigned int i = 0; i < mnPoolCount; i++)
                mPoolArray[i].mbAutoShrink = (nValue != 0);
            break;

        default:
            if (((unsigned)option - (unsigned)kOptionAutoShrinkPoolBegin) < (unsigned)(kOptionAutoShrinkPoolBegin + mnPoolCount))
                mPoolArray[option - kOptionAutoShrinkPoolBegin].mbAutoShrink = (nValue != 0);
            else
                PPM_ASSERT(this, option == 12345678, kGAErrorInvalidInput, kGAErrorText[kGAErrorInvalidInput], NULL, NULL); // Fails for any unknown option.
            break;
    }
}

/**
  \brief Sets the callback that traps assertion failures.
*/
// 0x830CCDC8
void SmallObjectAllocator::SetAssertionFailureFunction(AssertionFailureInfoFunction pAssertionFailureFunction, void *pContext)
{
    mpAssertionFailureFunction = pAssertionFailureFunction;
    mpAssertionFailureFunctionContext = pContext;
}

/**
  \brief Reports an assertion failure to the assertion failure function, if any.
*/
// 0x830CCDD8
void SmallObjectAllocator::AssertionFailure(const char *pExpression, int nErrorId, const char *pDescription,
                                            const void *pData, const void *pExtra) const
{
    if (mpAssertionFailureFunction)
    {
        AssertionFailureInfo afi;

        afi.mpAllocator = this;
        afi.mpExpression = pExpression;
        afi.mnErrorId = nErrorId;
        afi.mpDescription = pDescription;
        afi.mpData = pData;
        afi.mpExtra = pExtra;

        mpAssertionFailureFunction(&afi, mpAssertionFailureFunctionContext);
    }
}

/**
  \brief The default assertion failure function: traces the description and breaks.
*/
// 0x830DA4C0
void SmallObjectAllocator::AssertionFailureFunctionDefault(AssertionFailureInfo *pAssertionFailureInfo, void *pContext)
{
    TraceFunctionDefault(pAssertionFailureInfo->mpDescription, pContext);
    TraceFunctionDefault("\n", pContext);
    PPM_DebugBreak();
}

/**
  \brief Sets where traces go.
*/
// 0x830CCE30
void SmallObjectAllocator::SetTraceFunction(TraceFunction pTraceFunction, void *pContext)
{
    mpTraceFunction = pTraceFunction;
    mpTraceFunctionContext = pContext;
}

/**
  \brief Traces the address of each block of the given types.
  \param pTraceFunction         Where to trace, or NULL for the member trace function.
  \param pTraceFunctionContext  Its context, or NULL for the member one.
  \param nBlockTypeFlags        The block types (enum BlockType).
*/
// 0x830DFAE0
void SmallObjectAllocator::TraceAllocatedMemory(TraceFunction pTraceFunction, void *pTraceFunctionContext, int nBlockTypeFlags)
{
    char pTraceBuffer[PPM_TRACE_BUFFER_SIZE];

    if (!pTraceFunction)
        pTraceFunction = mpTraceFunction;

    if (!pTraceFunctionContext)
        pTraceFunctionContext = mpTraceFunctionContext;

    if (pTraceFunction)
    {
        ReportContext reportContext;

        if (ReportBegin(&reportContext, nBlockTypeFlags))
        {
            for (const BlockInfo *pBlockInfo = ReportNext(&reportContext);
                 pBlockInfo;
                 pBlockInfo = ReportNext(&reportContext))
            {
                // Write the "addr" field.
                PPM_Snprintf(pTraceBuffer, PPM_TRACE_BUFFER_SIZE, "addr: 0x%08x%c", (unsigned)(uintptr_t)pBlockInfo->mpData, mcTraceFieldDelimiter);

                pTraceFunction(pTraceBuffer, pTraceFunctionContext);
            }

            ReportEnd(&reportContext);
        }
    }
}

/**
  \brief Tells whether an address is valid (see enum AddressType).
  \param pAddress     The address.
  \param addressType  What it must be.
  \return             pAddress (kAddressTypeOwned) or its chunk if valid, else NULL.
*/
// 0x830DA500
const void *SmallObjectAllocator::ValidateAddress(const void *pAddress, int addressType) const
{
    // Ask each pool whether it recognizes the address.
    for (Pool *pPool = mPoolArray, *pPoolEnd = mPoolArray + mnPoolCount; pPool != pPoolEnd; ++pPool)
    {
        for (CoreBlock *pCoreBlock = pPool->mCoreBlockList.mpCoreBlockFirst; pCoreBlock; pCoreBlock = pCoreBlock->mpNext)
        {
            if (pCoreBlock->Contains(pAddress))
            {
                if (addressType == kAddressTypeOwned)
                    return pAddress;

                Chunk *const pChunk = pCoreBlock->GetChunk(pAddress);

                if (!pCoreBlock->IsChunkFree(pChunk)) // A potentially slow call.
                {
                    if (addressType == kAddressTypeAllocated)
                        return pChunk;

                    // addressType == kAddressTypeSpecific
                    if ((const void *)pChunk == pAddress)
                        return pChunk;
                }

                return NULL;
            }
        }
    }

    return NULL;
}

/**
  \brief Checks the pools, core blocks and free lists for consistency.
  \return  true if no error was found (each one is reported to the assertion failure function).
*/
// 0x830DA600
bool SmallObjectAllocator::ValidateHeap(HeapValidationLevel /*heapValidationLevel*/)
{
    int nErrorCount = 0;

    if (mPoolArray)
    {
        unsigned int chunkSizeCurrent = 0;

        for (const Pool *pPool = mPoolArray, *pPoolEnd = mPoolArray + mnPoolCount; pPool != pPoolEnd; ++pPool)
        {
            // Verify that Pools are sorted by size.
            nErrorCount += PPM_VERIFY(this, pPool->mnChunkSize >= chunkSizeCurrent, kGAErrorInvalidInput, kGAErrorText[kGAErrorInvalidInput], NULL, NULL);
            chunkSizeCurrent = pPool->mnChunkSize;

            // Verify that Pool::mnChunkSize is sane.
            nErrorCount += PPM_VERIFY(this, pPool->mnChunkSize <= mnMaxMallocSize, kGAErrorInternal, kGAErrorText[kGAErrorInternal], pPool, NULL);

            // Verify that Pool::mpCoreBlockCurrent is sane.
            nErrorCount += PPM_VERIFY(this, !pPool->mCoreBlockList.mpCoreBlockFirst || !pPool->mpCoreBlockCurrent || pPool->mCoreBlockList.Contains(pPool->mpCoreBlockCurrent), kGAErrorInternal, kGAErrorText[kGAErrorInternal], pPool, NULL);

            unsigned int coreBlockFreeCurrent = 0xffffffff;

            for (const CoreBlock *pCoreBlock = pPool->mCoreBlockList.mpCoreBlockFirst; pCoreBlock; pCoreBlock = pCoreBlock->mpNext)
            {
                // Verify that CoreBlock list pointers are sane.
                if (pCoreBlock->mpPrev)
                    nErrorCount += PPM_VERIFY(this, pCoreBlock->mpPrev->mpNext == pCoreBlock, kGAErrorInternal, kGAErrorText[kGAErrorInternal], pCoreBlock, NULL);
                else
                    nErrorCount += PPM_VERIFY(this, pCoreBlock == pPool->mCoreBlockList.mpCoreBlockFirst, kGAErrorInternal, kGAErrorText[kGAErrorInternal], pCoreBlock, NULL);

                // Verify that CoreBlock::mpChunkData is sane.
                nErrorCount += PPM_VERIFY(this, ((unsigned char *)pCoreBlock->mpChunkData >= pCoreBlock->mData) && ((unsigned char *)pCoreBlock->mpChunkData < ((unsigned char *)pCoreBlock + pCoreBlock->mnSize)), kGAErrorCorruptedHeap, kGAErrorText[kGAErrorCorruptedHeap], pCoreBlock, NULL);

                // Verify that CoreBlock::mnChunkSize is sane.
                nErrorCount += PPM_VERIFY(this, pCoreBlock->mnChunkSize == pPool->mnChunkSize, kGAErrorInternal, kGAErrorText[kGAErrorInternal], pCoreBlock, NULL);

                // Verify that CoreBlock::mnChunkCount is sane.
                nErrorCount += PPM_VERIFY(this, ((unsigned int)pCoreBlock->mnChunkCount * (unsigned int)pCoreBlock->mnChunkSize) <= pCoreBlock->mnSize, kGAErrorInternal, kGAErrorText[kGAErrorInternal], pCoreBlock, NULL);

                // Verify that CoreBlock::mnFreeChunkCount is sane.
                nErrorCount += PPM_VERIFY(this, pCoreBlock->mnFreeChunkCount <= pCoreBlock->mnChunkCount, kGAErrorInternal, kGAErrorText[kGAErrorInternal], pCoreBlock, NULL);

                // Verify that CoreBlocks are sorted by count of free Chunks (most to least).
                nErrorCount += PPM_VERIFY(this, pCoreBlock->mnFreeChunkCount <= coreBlockFreeCurrent, kGAErrorInvalidInput, kGAErrorText[kGAErrorInvalidInput], NULL, NULL);
                coreBlockFreeCurrent = pCoreBlock->mnFreeChunkCount;

                // Walk the free list of this CoreBlock.
                for (const Chunk *pCurrent = pCoreBlock->mpChunkList; pCurrent; pCurrent = pCurrent->mpNext)
                {
                    // Verify that free Chunks in power-of-two pools are aligned as per the Pool's specification.
                    if (PPM_IsPowerOf2(pPool->mnChunkSize))
                        nErrorCount += PPM_VERIFY(this, PPM_IsAligned(pCurrent, pPool->mnChunkAlignment), kGAErrorInvalidInput, kGAErrorText[kGAErrorInvalidInput], NULL, NULL);

                    // Verify that the free Chunks belong to this CoreBlock.
                    nErrorCount += PPM_VERIFY(this, pCoreBlock->Contains(pCurrent), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);

                    // Verify that pCurrent points to the beginning of a Chunk.
                    nErrorCount += PPM_VERIFY(this, const_cast<CoreBlock *>(pCoreBlock)->GetChunk(pCurrent) == pCurrent, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
                }

                // Verify that mnCoreBlockAlignmentMask is consistent with this CoreBlock.
                if (mnCoreBlockAlignmentMask)
                {
                    // The mask of the CoreBlock's alignment: for addresses ending in 7, 8, 9, 15, 16, 17 it is 0x0, 0x7, 0x0, 0x0, 0xf, 0x0.
                    const size_t nObservedAlignmentMask = (size_t)(((ptrdiff_t)pCoreBlock ^ ((ptrdiff_t)pCoreBlock - 1)) >> 1);

                    nErrorCount += PPM_VERIFY(this, mnCoreBlockAlignmentMask >= nObservedAlignmentMask, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
                }
            }
        }
    }

    return (nErrorCount == 0);
}

/**
  \brief Starts a report of the heap's blocks.
  \param pReportContext   The report state to set up.
  \param nBlockTypeFlags  The block types to report (enum BlockType).
  \return                 pReportContext, or NULL if the allocator is not initialized.
*/
// 0x830CCE40
SmallObjectAllocator::ReportContext *SmallObjectAllocator::ReportBegin(ReportContext *pReportContext, int nBlockTypeFlags)
{
    memset(pReportContext, 0, sizeof(ReportContext));

    if (mPoolArray)
    {
        pReportContext->mnBlockTypeFlags = nBlockTypeFlags;
        pReportContext->mpPool = mPoolArray;
        pReportContext->mpCoreBlock = mPoolArray[0].mCoreBlockList.mpCoreBlockFirst;
        pReportContext->mpChunk = pReportContext->mpCoreBlock ? mPoolArray[0].mCoreBlockList.mpCoreBlockFirst->mpChunkData : NULL;

        return pReportContext;
    }

    return NULL;
}

/**
  \brief Returns the next reported block: walks every chunk of every core block of every pool,
         from where the report context left off.
  \param pReportContext   The report state (ReportBegin).
  \param nBlockTypeFlags  The block types to report, combined with the context's.
  \return                 The block's information, or NULL at the end.
*/
// 0x830DD598
const SmallObjectAllocator::BlockInfo *SmallObjectAllocator::ReportNext(ReportContext *pReportContext, int nBlockTypeFlags)
{
    if (pReportContext)
    {
        // The heap is iterated as we go: the user must not modify it meanwhile.
        nBlockTypeFlags &= pReportContext->mnBlockTypeFlags;

        // ReportContext is public and these types are protected, so it holds void pointers;
        // these references treat them as typed pointers.
        Pool *&pPool = (Pool *&)pReportContext->mpPool;
        CoreBlock *&pCoreBlock = (CoreBlock *&)pReportContext->mpCoreBlock;
        Chunk *&pChunk = (Chunk *&)pReportContext->mpChunk;

        // For each Pool...
        for (pPool = pPool ? pPool : &mPoolArray[mnPoolCount];
             pPool != &mPoolArray[mnPoolCount];
             pPool++, pCoreBlock = ((pPool != &mPoolArray[mnPoolCount]) ? pPool->mCoreBlockList.mpCoreBlockFirst : NULL), pChunk = NULL)
        {
            // For each CoreBlock in each Pool...
            for (pCoreBlock = pCoreBlock ? pCoreBlock : pPool->mCoreBlockList.mpCoreBlockFirst;
                 pCoreBlock;
                 pCoreBlock = pCoreBlock->mpNext, pChunk = (pCoreBlock ? pCoreBlock->mpChunkData : NULL))
            {
                // For each Chunk in each CoreBlock...
                for (pChunk = pChunk ? pChunk : pCoreBlock->mpChunkData;
                     pChunk && (pChunk < (Chunk *)((uintptr_t)pCoreBlock->mpChunkData + (pCoreBlock->mnChunkCount * pCoreBlock->mnChunkSize)));
                     pChunk = (Chunk *)((uintptr_t)pChunk + pCoreBlock->mnChunkSize))
                {
                    bool bChunkIsAllocated = false;

                    if (ChunkMatchesBlockType(pCoreBlock, pChunk, nBlockTypeFlags, bChunkIsAllocated))
                    {
                        // Set the next report Chunk.
                        pChunk = (Chunk *)((uintptr_t)pChunk + pCoreBlock->mnChunkSize);

                        // Set the user data (mpData is the advanced pointer, as in the reference).
                        pReportContext->mBlockInfo.mpCore = (const char *)(uintptr_t)pCoreBlock;
                        pReportContext->mBlockInfo.mnCoreSize = pCoreBlock->mnSize;
                        pReportContext->mBlockInfo.mpData = (void *)(uintptr_t)pChunk;
                        pReportContext->mBlockInfo.mnDataSize = pCoreBlock->mnChunkSize;
                        pReportContext->mBlockInfo.mBlockType = bChunkIsAllocated ? (char)kBlockTypeAllocated : (char)kBlockTypeFree;

                        return &pReportContext->mBlockInfo;
                    }
                }
            }
        }
    }

    return NULL;
}

/**
  \brief Ends a report.
*/
// 0x830CCEB8
void SmallObjectAllocator::ReportEnd(ReportContext *pReportContext)
{
    memset(pReportContext, 0, sizeof(ReportContext));
}

/**
  \brief Tells whether a chunk is of the requested block types.
  \param bChunkIsAllocated  Receives whether the chunk is allocated.
*/
// 0x830DAAB8
bool SmallObjectAllocator::ChunkMatchesBlockType(const CoreBlock *pCoreBlock, const Chunk *pChunk, int nBlockTypeFlags, bool &bChunkIsAllocated)
{
    bChunkIsAllocated = !pCoreBlock->IsChunkFree(pChunk);

    if ((nBlockTypeFlags & (kBlockTypeAllocated | kBlockTypeFree)) == (kBlockTypeAllocated | kBlockTypeFree))
        return true; // Any type.
    if (nBlockTypeFlags & kBlockTypeAllocated)
        return bChunkIsAllocated;
    if (nBlockTypeFlags & kBlockTypeFree)
        return !bChunkIsAllocated;

    return false;
}

/**
  \brief Tells whether a chunk is in the free list.
*/
// 0x830CCED8
bool SmallObjectAllocator::CoreBlock::IsChunkFree(const Chunk *pChunk) const
{
    for (const Chunk *pCurrent = mpChunkList; pCurrent; pCurrent = pCurrent->mpNext)
    {
        if (pCurrent == pChunk)
            return true;
    }

    return false;
}

/**
  \brief Constructs an empty list.
*/
// 0x830CCF08
SmallObjectAllocator::CoreBlockList::CoreBlockList()
  : mpCoreBlockFirst(NULL)
{
}

/**
  \brief Tells whether a core block is in the list.
*/
// 0x830CCF18
bool SmallObjectAllocator::CoreBlockList::Contains(const CoreBlock *pCoreBlock) const
{
    for (const CoreBlock *pCurrent = mpCoreBlockFirst; pCurrent; pCurrent = pCurrent->mpNext)
    {
        if (pCurrent == pCoreBlock)
            return true;
    }

    return false;
}

/**
  \brief Puts a core block at the front of the list.
*/
// 0x830DAB38
void SmallObjectAllocator::CoreBlockList::PushFront(CoreBlock *pCoreBlock)
{
    if (mpCoreBlockFirst)
    {
        InsertBefore(pCoreBlock, mpCoreBlockFirst);
        mpCoreBlockFirst = pCoreBlock;
    }
    else
    {
        pCoreBlock->mpPrev = NULL;
        pCoreBlock->mpNext = mpCoreBlockFirst;
        mpCoreBlockFirst = pCoreBlock;
    }
}

/**
  \brief Links pCoreBlock in front of pCoreBlockNext.
*/
// 0x830CCF48
void SmallObjectAllocator::CoreBlockList::InsertBefore(CoreBlock *pCoreBlock, CoreBlock *pCoreBlockNext)
{
    pCoreBlock->mpNext = pCoreBlockNext;
    pCoreBlock->mpPrev = pCoreBlockNext->mpPrev;

    if (pCoreBlock->mpPrev)
        pCoreBlock->mpPrev->mpNext = pCoreBlock;
    else
        mpCoreBlockFirst = pCoreBlock;

    pCoreBlockNext->mpPrev = pCoreBlock;
}

/**
  \brief Links pCoreBlock after pCoreBlockPrev.
*/
// 0x830CCF78
void SmallObjectAllocator::CoreBlockList::InsertAfter(CoreBlock *pCoreBlock, CoreBlock *pCoreBlockPrev)
{
    pCoreBlock->mpPrev = pCoreBlockPrev;
    pCoreBlock->mpNext = pCoreBlockPrev->mpNext;

    if (pCoreBlockPrev->mpNext)
        pCoreBlock->mpNext->mpPrev = pCoreBlock;

    pCoreBlockPrev->mpNext = pCoreBlock;
}

/**
  \brief Unlinks a core block (and clears its links).
*/
// 0x830CCFA0
void SmallObjectAllocator::CoreBlockList::Remove(CoreBlock *pCoreBlock)
{
    if (mpCoreBlockFirst == pCoreBlock)
    {
        mpCoreBlockFirst = mpCoreBlockFirst->mpNext;

        if (mpCoreBlockFirst)
            mpCoreBlockFirst->mpPrev = NULL;
    }
    else
        pCoreBlock->mpPrev->mpNext = pCoreBlock->mpNext;

    if (pCoreBlock->mpNext)
        pCoreBlock->mpNext->mpPrev = pCoreBlock->mpPrev;

    pCoreBlock->mpNext = NULL;
    pCoreBlock->mpPrev = NULL;
}

} // namespace Allocator
} // namespace EA
