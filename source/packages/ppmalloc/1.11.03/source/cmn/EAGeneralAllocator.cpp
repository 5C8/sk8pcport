// (c) Electronic Arts. All Rights Reserved.

/// \file
/// GeneralAllocator (a.k.a. PPMalloc), EA's dlmalloc-based general purpose heap: core block
/// management, fast/small/large bins, the top chunk, memory-mapped large allocations, heap
/// validation, reports and snapshots.
///
/// The library shipped without debug info, so this file was rebuilt from the binary (layout,
/// names of statics and locals are reconstructions; names and structure follow the PPMalloc
/// 1.23.04 reference where this version matches). Function order follows Skate It's PPMalloc
/// 1.11.03 line table; the #line directives put each assert on the line the binary passes.

#include "ppmalloc/EAGeneralAllocator.h"
#include "ppmalloc/internal/mutex.inl"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <xtl.h>
#include <new>


/// Xenon's large physical page size: a core block of exactly this size is allocated with
/// XPhysicalAlloc in 16MB pages.
#define PPM_16MB_PAGE_SIZE (16 * 1024 * 1024)

/// Default core sizes (kOptionNewCoreSize, kOptionCoreIncrementSize).
#define PPM_NEW_CORE_SIZE_DEFAULT       (16 * 1024 * 1024)
#define PPM_CORE_INCREMENT_SIZE_DEFAULT ( 4 * 1024 * 1024)

/// Capacity of TraceAllocatedMemory's line buffer.
#define PPM_TRACE_BUFFER_SIZE 4000

#define PPM_Snprintf _snprintf


/// LocalChunkClear(pData, nSize): clears a chunk's data, word by word when it is small, else
/// with memset (a macro: the binary has it expanded in place).
#define LocalChunkClear(pData, nSize)                                       \
    if((size_t)(nSize) > (size_t)(8 * sizeof(size_t)))                      \
        memset((pData), 0, (nSize));                                        \
    else                                                                    \
    {                                                                       \
        size_t* pDataDestN = (size_t*)(pData);                              \
                                                                            \
        switch ((nSize) / sizeof(size_t))                                   \
        {                                                                   \
            case 8:                                                         \
                *pDataDestN++ = 0; /* fall through */                       \
            case 7:                                                         \
                *pDataDestN++ = 0; /* fall through */                       \
            case 6:                                                         \
                *pDataDestN++ = 0; /* fall through */                       \
            case 5:                                                         \
                *pDataDestN++ = 0; /* fall through */                       \
            case 4:                                                         \
                *pDataDestN++ = 0; /* fall through */                       \
            case 3:                                                         \
                *pDataDestN++ = 0; /* fall through */                       \
            case 2:                                                         \
                *pDataDestN++ = 0; /* fall through */                       \
            case 1:                                                         \
                *pDataDestN   = 0;                                          \
        }                                                                   \
    }

/// LocalChunkCopy(pDest, pSrc, nSize): copies a chunk's data, word by word when it is small,
/// else with memcpy.
#define LocalChunkCopy(pDest, pSrc, nSize)                                  \
    if((size_t)(nSize) > (size_t)(8 * sizeof(size_t)))                      \
        memcpy((pDest), (pSrc), (nSize));                                   \
    else                                                                    \
    {                                                                       \
        size_t* pDataDestN = (size_t*)(pDest);                              \
        size_t* pDataSrcN  = (size_t*)(pSrc);                               \
                                                                            \
        switch ((nSize) / sizeof(size_t))                                   \
        {                                                                   \
            case 8:                                                         \
                *pDataDestN++ = *pDataSrcN++; /* fall through */            \
            case 7:                                                         \
                *pDataDestN++ = *pDataSrcN++; /* fall through */            \
            case 6:                                                         \
                *pDataDestN++ = *pDataSrcN++; /* fall through */            \
            case 5:                                                         \
                *pDataDestN++ = *pDataSrcN++; /* fall through */            \
            case 4:                                                         \
                *pDataDestN++ = *pDataSrcN++; /* fall through */            \
            case 3:                                                         \
                *pDataDestN++ = *pDataSrcN++; /* fall through */            \
            case 2:                                                         \
                *pDataDestN++ = *pDataSrcN++; /* fall through */            \
            case 1:                                                         \
                *pDataDestN   = *pDataSrcN;                                 \
        }                                                                   \
    }


/// Returns 0 if bExpression holds, else asserts and returns 1 (so checks can both assert and count errors).
#line 100
static int PPM_VERIFY(const EA::Allocator::GeneralAllocator *const pPPMalloc, bool bExpression, int id, const char *pDescription, const void *pData, const void *pLocation)
{   if(bExpression) return 0; PPM_ASSERT(pPPMalloc, false, id, pDescription, pData, pLocation); return 1; }


namespace EA {
namespace Allocator {


// 0x84597184
volatile GeneralAllocator::InitCallbackNode *GeneralAllocator::mpInitCallbackNode = NULL;

// 0x82268144
const int GeneralAllocator::kTypeId;


#line 310
/**
  \brief Constructs the allocator and initializes it (Init) with an optional initial core block.
  \param pInitialCore                  Initial core memory, or NULL.
  \param nInitialCoreSize              Its size (or the size to allocate when pInitialCore is NULL).
  \param bShouldFreeInitialCore        Whether the core is freed when no longer used.
  \param bShouldTrimInitialCore        Whether the core may be trimmed.
  \param pInitialCoreFreeFunction      Frees the core, or NULL.
  \param pInitialCoreFreeFunctionContext       Context passed to pInitialCoreFreeFunction.
*/
// 0x830DAFD8
GeneralAllocator::GeneralAllocator(void *pInitialCore, unsigned int nInitialCoreSize, bool bShouldFreeInitialCore, bool bShouldTrimInitialCore,
                                   CoreFreeFunction pInitialCoreFreeFunction, void *pInitialCoreFreeFunctionContext)
{
    // General state
    mbInitialized = false;
    mnMaxFastBinChunkSize = 0;
    memset(mpFastBinArray, 0, sizeof(mpFastBinArray));
    memset(mpBinArray, 0, sizeof(mpBinArray));
    memset(mBinBitmap, 0, sizeof(mBinBitmap));
    mpTopChunk = NULL;
    mpLastRemainderChunk = NULL;
    memset(&mHeadCoreBlock, 0, sizeof(mHeadCoreBlock));
    mpHighFence = NULL;
    mbHighFenceInternallyDisabled = false;
    mbSystemAllocEnabled = true;
    mnCheckChunkReentrancyCount = 0;
    mcTraceFieldDelimiter  = (unsigned char)'\t';
    mcTraceRecordDelimiter = (unsigned char)'\n';

    // Auto heap validation
    mAutoHeapValidationLevel       = kHeapValidationLevelNone;
    mnAutoHeapValidationFrequency  = 0;
    mnAutoHeapValidationEventCount = 0;
    mbHeapValidationActive         = false;

    // Memory map support
    mnMMapCount       = 0;
    mnMMapMallocTotal = 0;
    mnMMapMaxAllowed  = 0;
    mnMMapThreshold   = 0;
    mbMMapTopDown     = false;
    memset(&mHeadMMapChunk, 0, sizeof(mHeadMMapChunk));

    // Callbacks
    mpHookFunction        = NULL;
    mpHookFunctionContext = NULL;

    mpMallocFailureFunction        = NULL;
    mpMallocFailureFunctionContext = NULL;
    mnMaxMallocFailureCount        = 256;

    // Misc
    mnTrimThreshold       = 0;
    mnTopPad              = 0;
    mpInitialTopChunk     = NULL;
    mnPageSize            = GetPageSize();
    mnNewCoreSize         = PPM_NEW_CORE_SIZE_DEFAULT;
    mnCoreIncrementSize   = PPM_CORE_INCREMENT_SIZE_DEFAULT;
    mbTraceInternalMemory = false;

    // Thread safety
    mpMutex = NULL;
    memset(mpMutexData, 0, sizeof(mpMutexData));

    // Debug fill values
    mnFillFree        = kDefaultFillValueFree;
    mnFillDelayedFree = kDefaultFillValueDelayedFree;
    mnFillNew         = kDefaultFillValueNew;
    mnFillGuard       = kDefaultFillValueGuard;
    mnFillUnusedCore  = kDefaultFillValueUnusedCore;

    mpName = NULL;

    mNotifyInitState = kNotifyInitStateInit;

    // Set last, so that they are always set.
    mpAssertionFailureFunction        = &AssertionFailureFunctionDefault;
    mpAssertionFailureFunctionContext = this;

    mpTraceFunction        = &TraceFunctionDefault;
    mpTraceFunctionContext = this;

    GeneralAllocator::Init(pInitialCore, nInitialCoreSize, bShouldFreeInitialCore, bShouldTrimInitialCore, pInitialCoreFreeFunction, pInitialCoreFreeFunctionContext); // Not virtual from a constructor.
}


#line 404
/**
  \brief Shuts the allocator down (frees the core it owns).
*/
// 0x830DB190
GeneralAllocator::~GeneralAllocator()
{
    GeneralAllocator::Shutdown(); // The virtual function mechanism doesn't work in destructors.
}


#line 413
/**
  \brief Sets the allocator up for use (once) and adds an initial core block, if one is given.
  \param pInitialCore                     Initial core memory, or NULL.
  \param nInitialCoreSize                 Its size (or the size to allocate when pInitialCore is NULL).
  \param bShouldFreeInitialCore           Whether the core is freed when no longer used.
  \param bShouldTrimInitialCore           Whether the core may be trimmed.
  \param pInitialCoreFreeFunction         Frees the core, or NULL.
  \param pInitialCoreFreeFunctionContext  Context passed to pInitialCoreFreeFunction.
  \return                                 true.
*/
// 0x830CDE68
bool GeneralAllocator::Init(void *pInitialCore, unsigned int nInitialCoreSize, bool bShouldFreeInitialCore, bool bShouldTrimInitialCore,
                            CoreFreeFunction pInitialCoreFreeFunction, void *pInitialCoreFreeFunctionContext)
{
    if(!mbInitialized) // If we haven't been initialized...
    {
        mbInitialized = true;

        // Thread safety
        SetOption(kOptionEnableThreadSafety, 1);
        PPMAutoMutex autoMutex(mpMutex);

        // State
        mnMaxFastBinChunkSize = kFastBinDefaultMaxDataSize;
        memset(mpFastBinArray, 0, sizeof(mpFastBinArray));
        memset(mpBinArray, 0, sizeof(mpBinArray));
        for(int i = 1; i < kBinCount; ++i)
        {   // Establish circular links for normal bins.
            Chunk* const pBin = GetBin(i);
            pBin->mpNextChunk = pBin->mpPrevChunk = pBin;
        }
        memset(mBinBitmap, 0, sizeof(mBinBitmap));
        mpTopChunk = GetInitialTopChunk();
        mpLastRemainderChunk = NULL;
        memset(&mHeadCoreBlock, 0, sizeof(mHeadCoreBlock));
        mHeadCoreBlock.mpNextCoreBlock = mHeadCoreBlock.mpPrevCoreBlock = &mHeadCoreBlock;
        mpHighFence = NULL;
        mbHighFenceInternallyDisabled = false;
        SetMaxFastBinDataSize(kFastBinDefaultMaxDataSize);

        // Memory map support
        mnMMapCount       = 0;
        mnMMapMallocTotal = 0;
        mnMMapMaxAllowed  = kDefaultMMapMaxCount;
        mnMMapThreshold   = kDefaultMMapThreshold;
        mbMMapTopDown     = false;
        memset(&mHeadMMapChunk, 0, sizeof(mHeadMMapChunk));
        mHeadMMapChunk.mpNextChunk = mHeadMMapChunk.mpPrevChunk = &mHeadMMapChunk;

        // Misc
        mnTrimThreshold   = kDefaultTrimThreshold;
        mnTopPad          = kDefaultTopPad;
        mpInitialTopChunk = (char *)mpTopChunk;
        mnPageSize        = GetPageSize();
    }

    if(pInitialCore || nInitialCoreSize)
        AddCore(pInitialCore, nInitialCoreSize, bShouldFreeInitialCore, bShouldTrimInitialCore, pInitialCoreFreeFunction, pInitialCoreFreeFunctionContext);

    // Possibly notify users of our initialization.
    if(mNotifyInitState == kNotifyInitStateInit)
    {
        mNotifyInitState = kNotifyInitStateShutdown;
        for(volatile InitCallbackNode *pCurrent = mpInitCallbackNode; pCurrent; pCurrent = pCurrent->mpNext)
            pCurrent->mpInitCallbackFunction(this, true, pCurrent->mpContext);
    }

    return true;
}


#line 496
// The binary's Shutdown is unoptimized code (its inline helpers are called, every local lives on
// the stack): optimization was off for this function.
#pragma optimize("", off)
/**
  \brief Frees all memory-mapped chunks and core blocks and returns the allocator to the
         uninitialized state; notifies the init callbacks first.
  \return  true.
*/
// 0x830CE088
bool GeneralAllocator::Shutdown()
{
    // Possibly notify users of our shutdown.
    if(mNotifyInitState == kNotifyInitStateShutdown)
    {
        mNotifyInitState = kNotifyInitStateInit;
        for(volatile InitCallbackNode *pCurrent = mpInitCallbackNode; pCurrent; pCurrent = pCurrent->mpNext)
            pCurrent->mpInitCallbackFunction(this, false, pCurrent->mpContext);
    }

    if(mpMutex)
        PPMMutexLock(mpMutex);

    if(mbInitialized)
    {
        mbInitialized = false;

        if(GetFastBinChunksExist())
            ClearFastBins();

        // Free any memory-mapped memory.
        while(mHeadMMapChunk.mpNextChunk != &mHeadMMapChunk)
        {
            const Chunk* const pMMappedChunk = GetMMapChunkFromMMapListChunk(mHeadMMapChunk.mpNextChunk);
            FreeInternal(GetDataPtrFromChunkPtr(pMMappedChunk));
        }

        // Free core memory.
        while(mHeadCoreBlock.mpNextCoreBlock != &mHeadCoreBlock)
        {
            CoreBlock* const pCoreBlock = mHeadCoreBlock.mpNextCoreBlock;

            if(mpHookFunction)
            {
                const HookInfo hookInfo = { this, true, kHookTypeCoreFree, kHookSubTypeNone, pCoreBlock->mnSize, pCoreBlock->mpCore, 0, pCoreBlock->mnSize, NULL, 0, 0, NULL, NULL, pCoreBlock->mnSize };
                mpHookFunction(&hookInfo, mpHookFunctionContext);
            }

            UnlinkCoreBlock(pCoreBlock);
            FreeCore(pCoreBlock, true); // 'true' because we are in Shutdown.
        }

        mpTopChunk = GetInitialTopChunk();

        mpHighFence = NULL;
        mbHighFenceInternallyDisabled = false;
    }

    if(mpMutex)
    {
        void* const pMutex = mpMutex;
        mpMutex = NULL;
        PPMMutexUnlock(pMutex);
        PPMMutexDestroy(pMutex);
    }

    return true;
}
#pragma optimize("", on)


#line 600
/**
  \brief Returns this allocator as the interface a type id names.
  \param id  The type id.
  \return    this for GeneralAllocator::kTypeId, else NULL.
*/
// 0x830C8608
void *GeneralAllocator::AsInterface(int id)
{
    if(id == GeneralAllocator::kTypeId)
        return static_cast<GeneralAllocator *>(this);
    return NULL;
}


#line 612
/**
  \brief Sets one of the allocator's options.
  \param option  The Option.
  \param nValue  The value.
*/
// 0x830CE338
void GeneralAllocator::SetOption(int option, int nValue)
{
    switch (option)
    {
        case kOptionEnableThreadSafety:
            if(nValue)
            {
                if(!mpMutex)
                {
                    mpMutex = PPMMutexCreate(mpMutexData);
                    PPM_ASSERT(this, mpMutex != NULL, kGAErrorOS, kGAErrorText[kGAErrorOS], NULL, NULL); // If this fails, the system kernel is exhausted or corrupted.
                }
            }
            else
            {
                if(mpMutex)
                {
                    // This version leaves the mutex itself in place (PPMMutexDestroy is not called).
                    PPMMutexLock(mpMutex);
                    void* const pMutex = mpMutex;
                    mpMutex = NULL;
                    PPMMutexUnlock(pMutex);
                }
            }
            break;

        case kOptionEnableHighAllocation:
        {
            PPMAutoMutex autoMutex(mpMutex);

            if(nValue)
            {
                if(!mbHighFenceInternallyDisabled)
                {
                    if(!mpHighFence)
                        mpHighFence = (void *)1; // Any non-NULL value; AdjustHighFence sets the real fence.
                    AdjustHighFence();
                }
            }
            else
                mpHighFence = NULL;
            break;
        }

        case kOptionEnableSystemAlloc:
            mbSystemAllocEnabled = (nValue != 0);
            break;

        case kOptionNewCoreSize:
            if(nValue == 0)
                mnNewCoreSize = PPM_NEW_CORE_SIZE_DEFAULT;
            else
                mnNewCoreSize = PPM_AlignUp(((size_t)nValue > mnPageSize ? (size_t)nValue : mnPageSize), mnPageSize);
            break;

        case kOptionCoreIncrementSize:
            if(nValue == 0)
                mnCoreIncrementSize = PPM_CORE_INCREMENT_SIZE_DEFAULT;
            else
            {
                mnCoreIncrementSize = ((size_t)nValue > mnPageSize ? (size_t)nValue : mnPageSize);
                mnCoreIncrementSize = PPM_AlignUp(mnCoreIncrementSize, mnPageSize);
                if(mnCoreIncrementSize > mnNewCoreSize)
                    mnCoreIncrementSize = mnNewCoreSize;
            }
            break;

        case kOptionMaxFastBinRequestSize:
        {
            PPMAutoMutex autoMutex(mpMutex);

            ClearFastBins(); // Ensure that we are initialized and 'consolidated', which means fast bins are cleared, etc.
            SetMaxFastBinDataSize((size_type)nValue);
            break;
        }

        case kOptionTrimThreshold:
            mnTrimThreshold = (size_type)nValue;
            break;

        case kOptionTopPad:
            mnTopPad = (size_type)nValue;
            break;

        case kOptionMMapThreshold:
            mnMMapThreshold = (size_type)nValue;
            break;

        case kOptionMMapMaxAllowed:
            mnMMapMaxAllowed = nValue;
            break;

        case kOptionMMapTopDown:
            mbMMapTopDown = (nValue != 0);
            break;

        case kOptionTraceInternalMemory:
            mbTraceInternalMemory = (nValue != 0);
            break;

        case kOptionMaxMallocFailureCount:
            mnMaxMallocFailureCount = (unsigned)nValue;
            break;
    }
}


#line 735
/**
  \brief Adds or removes a global callback that is notified when any GeneralAllocator is
         initialized or shut down (not thread safe).
  \param pInitCallbackNode  The callback node (owned by the caller).
  \param bSet               true to add it (at the end of the list), false to remove it.
*/
// 0x830C8620
void GeneralAllocator::SetInitCallback(InitCallbackNode *pInitCallbackNode, bool bSet)
{
    if(bSet)
    {
        if(mpInitCallbackNode)
        {
            volatile InitCallbackNode *pCurrent = mpInitCallbackNode; // Having a volatile local variable seems silly, but the compiler errors without it.

            while(pCurrent->mpNext)
                pCurrent = pCurrent->mpNext;

            pCurrent->mpNext = pInitCallbackNode;
        }
        else
            mpInitCallbackNode = pInitCallbackNode;

        pInitCallbackNode->mpNext = NULL;
    }
    else
    {
        if(mpInitCallbackNode)
        {
            volatile InitCallbackNode *pCurrent  = mpInitCallbackNode;
            volatile InitCallbackNode *pPrevious = NULL;

            while(pCurrent)
            {
                if(pCurrent == pInitCallbackNode)
                {
                    if(pPrevious)
                        pPrevious->mpNext = pCurrent->mpNext;
                    else
                        mpInitCallbackNode = pCurrent->mpNext;
                    break;
                }

                pPrevious = pCurrent;
                pCurrent  = pCurrent->mpNext;
            }
        }
    }
}


#line 777
/**
  \brief Sets the function called when an allocation fails (it may free memory and ask for a retry).
  \param pMallocFailureFunction  The function, or NULL.
  \param pContext                Its context.
*/
// 0x830C86C8
void GeneralAllocator::SetMallocFailureFunction(MallocFailureFunction pMallocFailureFunction, void *pContext)
{
    mpMallocFailureFunction        = pMallocFailureFunction;
    mpMallocFailureFunctionContext = pContext;
}


/**
  \brief Sets the function called on entry to and exit from each allocation and free.
  \param pHookFunction  The function, or NULL.
  \param pContext       Its context.
*/
// 0x830C86D8
void GeneralAllocator::SetHookFunction(HookFunction pHookFunction, void *pContext)
{
    mpHookFunction        = pHookFunction;
    mpHookFunctionContext = pContext;
}


/**
  \brief Sets the function heap traces and reports are written to.
  \param pTraceFunction  The function, or NULL.
  \param pContext        Its context.
*/
// 0x830C86E8
void GeneralAllocator::SetTraceFunction(TraceFunction pTraceFunction, void *pContext)
{
    mpTraceFunction        = pTraceFunction;
    mpTraceFunctionContext = pContext;
}


/**
  \brief Sets the characters that separate fields and records in traces.
  \param fieldDelimiter   Between fields (default tab).
  \param recordDelimiter  After each record (default newline).
*/
// 0x830C86F8
void GeneralAllocator::SetTraceFieldDelimiters(unsigned char fieldDelimiter, unsigned char recordDelimiter)
{
    mcTraceFieldDelimiter  = fieldDelimiter;
    mcTraceRecordDelimiter = recordDelimiter;
}


/**
  \brief Returns the chunk before this one in memory.
  \param pChunk  The chunk (not memory-mapped).
  \return        The prior chunk, or NULL for the first chunk of a core block.
*/
// 0x830CE678
GeneralAllocator::Chunk *GeneralAllocator::FindPriorChunk(const Chunk *pChunk) const
{
#line 812
    PPM_ASSERT(this, !GetChunkIsMMapped(pChunk), kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pChunk, pChunk); // If this fails, the user probably corrupted the heap.

    if(pChunk->mnPriorSize > 0) // If this is not the first chunk of a core block...
    {
        // This build keeps the prior size field valid (it is never overrun by user data).
        return (Chunk *)((const char *)pChunk - pChunk->mnPriorSize);
    }
    return NULL;
}


#line 841
/**
  \brief Returns the large bin of a chunk size (dlmalloc's largebin_index).
  \param nSize  The chunk size (at least kLargeBinMinChunkSize).
  \return       The bin index (64 to 126).
*/
// 0x830C8708
int GeneralAllocator::GetLargeBinIndexFromChunkSize(size_type nSize)
{
    return (int)(((nSize >>  6) <= 32) ?  56 + (nSize >>  6) : // The lowest value this expression will generate is 64: (56 + (512 >> 6) == 64).
                 ((nSize >>  9) <= 20) ?  91 + (nSize >>  9) :
                 ((nSize >> 12) <= 10) ? 110 + (nSize >> 12) :
                 ((nSize >> 15) <=  4) ? 119 + (nSize >> 15) :
                 ((nSize >> 18) <=  2) ? 124 + (nSize >> 18) : 126);
}


#line 856
/**
  \brief Picks a new top chunk from the free chunks of the core blocks (after the previous top
         chunk was used up or freed away): the first free chunk above 8KB or at the end of its
         core block, else the largest free chunk.
  \return  The new top chunk (the initial top chunk if there is no free chunk).
*/
// 0x830C8770
GeneralAllocator::Chunk *GeneralAllocator::FindAndSetNewTopChunk()
{
    Chunk     *pBestFit = GetInitialTopChunk();
    size_type  nBestFitChunkSize = 0;

    // Walk all core blocks.
    for(CoreBlock *pCoreBlock = mHeadCoreBlock.mpPrevCoreBlock; pCoreBlock != &mHeadCoreBlock; pCoreBlock = pCoreBlock->mpPrevCoreBlock)
    {
        // Walk all chunks in this block.
        Chunk *pChunk      = (Chunk *)pCoreBlock->mpCore;
        Chunk *pFenceChunk = GetFenceChunk(pCoreBlock);

        while(pChunk < pFenceChunk)
        {
            Chunk* const pNextChunk = GetNextChunk(pChunk);

            if(!GetChunkIsInUse(pChunk)) // If the chunk is free...
            {
                const size_type nChunkSize = GetChunkSize(pChunk);

                if((nChunkSize > 8192) || (pNextChunk == pFenceChunk)) // Anything beyond a certain size is good enough.
                {
                    pBestFit = pChunk;
                    goto End; // Break out of our double-loop.
                }

                if(nChunkSize > nBestFitChunkSize)
                {
                    pBestFit          = pChunk;
                    nBestFitChunkSize = nChunkSize;
                }
            }

            pChunk = pNextChunk;
        }
    }

    End:
    if(pBestFit != GetInitialTopChunk())
    {
        UnlinkChunk(pBestFit); // Remove it from whatever list it is in.
        pBestFit->mpPrevChunk = pBestFit->mpNextChunk = pBestFit;
    }
    mpTopChunk = pBestFit;

    return mpTopChunk;
}


#line 926
/**
  \brief Tells whether a chunk is one of the fence chunks at the end of a core block.
  \param pChunk  The chunk.
  \return        true if it is.
*/
// 0x830CE738
bool GeneralAllocator::GetChunkIsFenceChunk(const Chunk *pChunk) const
{
    const size_type nChunkSize = GetChunkSize(pChunk);
    if(nChunkSize < kMinChunkSize) // Quick first level check. Fence chunks are fake undersized chunks.
    {
#line 931
        PPM_ASSERT(this, nChunkSize == kFenceChunkSize, kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pChunk, pChunk); // If this fails, the user probably corrupted the heap.

        // There are one or two fence chunks at the top of a core block.
        const CoreBlock* const pCoreBlock = FindCoreBlockForAddress(pChunk);
        if(pCoreBlock && (pChunk >= GetFenceChunk(pCoreBlock)))
            return true;

        // Only fence chunks may be of a size smaller than min chunk size.
        PPM_ASSERT(this, false, kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pChunk, pChunk); // If this fails, the user probably corrupted the heap.
    }

    const CoreBlock* const pCoreBlock = FindCoreBlockForAddress(pChunk);
    PPM_ASSERT(this, (pCoreBlock == NULL) || (pChunk <= GetFenceChunk(pCoreBlock)), kGAErrorChunkOutsideHeap, kGAErrorText[kGAErrorChunkOutsideHeap], pChunk, pChunk); // If this fails, the user probably corrupted the heap or removed a core block that was in use.

    return false;
}


/**
  \brief Finds which kind of bin a free chunk is in (a heap validation helper).
  \param pChunk  The chunk.
  \return        kBinTypeTop, kBinTypeFast, kBinTypeNormal, or kBinTypeNone if it is in no bin.
*/
// 0x830CE8C8
GeneralAllocator::BinType GeneralAllocator::FindChunkBin(const Chunk *pChunk) const
{
    // Check top chunk.
    if(pChunk == mpTopChunk)
    {
        PPM_ASSERT(this, (pChunk->mpNextChunk == pChunk) && (pChunk->mpPrevChunk == pChunk), kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pChunk, pChunk); // If this fails, the user probably corrupted the heap.
        return kBinTypeTop;
    }

    const size_type nChunkSize = GetChunkSize(pChunk);
    int nIndex;

    // Check fast bins, first pass quick check.
    if((nChunkSize >= kMinChunkSize) && (nChunkSize <= mnMaxFastBinChunkSize))
    {
        nIndex = (int)GetFastBinIndexFromChunkSize(nChunkSize);
        PPM_ASSERT(this, nIndex < (int)(sizeof(mpFastBinArray)/sizeof(mpFastBinArray[0])), kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pChunk, pChunk); // If this fails, the user probably corrupted the heap.

        for(const Chunk *pChunkCurrent = mpFastBinArray[nIndex]; pChunkCurrent; pChunkCurrent = pChunkCurrent->mpNextChunk) // Fast bins are singly linked.
        {
            if(pChunkCurrent == pChunk)
                return kBinTypeFast;
        }
    }

    // Check regular bins, first pass quick check.
    if(((const char *)pChunk >= (const char *)mpBinArray) && ((const char *)pChunk < ((const char *)mpBinArray + sizeof(mpBinArray)))) // A bin list head...
        nIndex = (int)((Chunk **)pChunk - mpBinArray) + 2;
    else
        nIndex = GetBinIndexFromChunkSize(nChunkSize);
    PPM_ASSERT(this, nIndex < (int)(sizeof(mpBinArray)/sizeof(mpBinArray[0])), kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pChunk, pChunk); // If this fails, the user probably corrupted the heap.

    const Chunk* const pBin = mpBinArray[nIndex];
    for(const Chunk *pChunkCurrent = pBin->mpNextChunk; pChunkCurrent != pBin; pChunkCurrent = pChunkCurrent->mpNextChunk)
    {
        if(pChunkCurrent == pChunk)
            return kBinTypeNormal;
    }

    // At this point, the chunk is either in no bin or is in the wrong bin. The only way it
    // should be in no bin is if it is in use.
    PPM_ASSERT(this, GetChunkIsInUse(pChunk), kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pChunk, pChunk); // If this fails, the user probably corrupted the heap.

    // Check each fast bin, one by one, for the chunk.
    for(nIndex = 0; nIndex < (int)(sizeof(mpFastBinArray)/sizeof(mpFastBinArray[0])); nIndex++)
    {
        for(const Chunk *pChunkCurrent = mpFastBinArray[nIndex]; pChunkCurrent; pChunkCurrent = pChunkCurrent->mpNextChunk)
        {
            if(pChunkCurrent == pChunk)
                return kBinTypeFast;
        }
    }

    // Check each regular bin, one by one, for the chunk.
    for(nIndex = 2; nIndex < (int)(sizeof(mpBinArray)/sizeof(mpBinArray[0])); nIndex += 2) // Start at 2 because the first two are unused. '+=2' because entries are doubled.
    {
        for(const Chunk *pChunkCurrent = mpBinArray[nIndex]->mpNextChunk; pChunkCurrent != mpBinArray[nIndex]; pChunkCurrent = pChunkCurrent->mpNextChunk)
        {
            if(pChunkCurrent == pChunk)
                return kBinTypeNormal;
        }
    }

    return kBinTypeNone;
}


#line 1033
/**
  \brief Puts the high fence (the boundary between low and high allocations) in the middle of
         the top chunk.
*/
// 0x830C8848
void GeneralAllocator::AdjustHighFence()
{
    if(mpHighFence && mpTopChunk)
        mpHighFence = (char *)mpTopChunk + (GetChunkSize(mpTopChunk) / 2);
}


#line 1043
/**
  \brief Makes a chunk the top chunk.
  \param pNewTopChunk            The new top chunk.
  \param bFreePreviousTopChunk   Whether the previous top chunk goes to the unsorted bin.
*/
// 0x830CEBA8
void GeneralAllocator::SetNewTopChunk(Chunk *pNewTopChunk, bool bFreePreviousTopChunk)
{
    PPM_ASSERT(this, !GetChunkIsInUse(mpTopChunk), kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pNewTopChunk, pNewTopChunk); // If this fails, the user probably corrupted the heap.

    Chunk* const pPreviousTopChunk = mpTopChunk;
    mpTopChunk = pNewTopChunk;
    mpTopChunk->mpPrevChunk = mpTopChunk->mpNextChunk = mpTopChunk;

    if((pPreviousTopChunk != GetInitialTopChunk()) && bFreePreviousTopChunk)
    {
        Chunk* const pUnsortedBinHeadChunk = GetUnsortedBin();
        LinkChunk(pPreviousTopChunk, pUnsortedBinHeadChunk, pUnsortedBinHeadChunk->mpNextChunk);
    }

    if(!mbHighFenceInternallyDisabled)
        AdjustHighFence();
}


#line 1074
/**
  \brief Sets the size of the (recently set) top chunk.
  \param pTopChunk   The top chunk.
  \param nChunkSize  Its new size.
*/
// 0x830CECB0
void GeneralAllocator::AdjustTopChunk(Chunk *pTopChunk, size_type nChunkSize)
{
    // pNextChunk will often be the top fencepost, but not if high allocation is enabled and in
    // use or possibly if multiple core blocks exist.
    Chunk* const pNextChunk = GetChunkAtOffset(pTopChunk, (int)nChunkSize);
    pTopChunk->mpPrevChunk = pTopChunk->mpNextChunk = pTopChunk; // The top chunk is standalone, so have it point to itself.
    SetChunkSize(pTopChunk, nChunkSize | kChunkFlagPrevInUse);
    pNextChunk->mnPriorSize = nChunkSize;
#line 1081
    PPM_ASSERT(this, !GetPrevChunkIsInUse(pNextChunk), kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pNextChunk, pNextChunk); // If this fails, the user probably corrupted the heap.

    AdjustHighFence();
}


#line 1090
/**
  \brief Tells whether a chunk lies entirely in the high or in the low area (above or below the
         high fence); with no high fence every chunk matches.
  \param bHigh       Non-zero for the high area.
  \param pChunk      The chunk.
  \param nChunkSize  Its size.
  \return            true if it matches.
*/
// 0x830C8878
bool GeneralAllocator::ChunkMatchesLowHigh(int bHigh, const Chunk *pChunk, const size_type nChunkSize) const
{
    if(mpHighFence)
    {
        if(bHigh)
            return (((char *)pChunk + nChunkSize) >= mpHighFence);
        else
            return (pChunk < mpHighFence);
    }

    return true;
}


/**
  \brief Tells whether a chunk is of one of the requested block types (reports, snapshots).
  \param pChunk           The chunk.
  \param nBlockTypeFlags  BlockType flags.
  \return                 Non-zero if it matches.
*/
// 0x830C88B8
int GeneralAllocator::ChunkMatchesBlockType(const Chunk *pChunk, int nBlockTypeFlags)
{
    if((nBlockTypeFlags & kBlockTypeInternal) || !GetChunkIsInternal(pChunk))
    {
        if((nBlockTypeFlags & (kBlockTypeAllocated | kBlockTypeFree)) == (kBlockTypeAllocated | kBlockTypeFree))
            return 1;

        const int bIsAllocated = GetChunkIsInUse(pChunk) && !GetChunkIsFastBin(pChunk); // Fast bin chunks appear to be allocated but are merely cached.

        if(nBlockTypeFlags & kBlockTypeAllocated)
            return bIsAllocated;
        else if(nBlockTypeFlags & kBlockTypeFree)
            return bIsAllocated ? 0 : 1;
    }

    return 0;
}


/**
  \brief Writes the pair of fence chunks that ends a core block right after a chunk.
  \param pChunk      The chunk.
  \param nChunkSize  Its size.
*/
// 0x830C8948
void GeneralAllocator::SetFencepostAfterChunk(const Chunk *pChunk, size_type nChunkSize)
{
    Chunk *pFenceChunk = GetChunkAtOffset(pChunk, (int)nChunkSize);
    pFenceChunk->mnPriorSize = nChunkSize;
    SetChunkSize(pFenceChunk, kFenceChunkSize); // The kChunkFlagPrevInUse flag is not set.

    pFenceChunk = (Chunk *)((size_t)pFenceChunk + kFenceChunkSize); // Move to the second of the pair.
    pFenceChunk->mnPriorSize = kFenceChunkSize;
    SetChunkSize(pFenceChunk, kFenceChunkSize | kChunkFlagPrevInUse);
}


#line 1176
/**
  \brief Shrinks a chunk to put a pair of fence chunks at its end.
  \param pChunk           The chunk.
  \param nPrevChunkFlags  Flags for the first fence chunk.
*/
// 0x830C8968
void GeneralAllocator::AddDoubleFencepost(Chunk *pChunk, int nPrevChunkFlags)
{
    size_type nChunkSize = GetChunkSize(pChunk);

    // Shrink pChunk to insert the fenceposts, keeping the size a multiple of kMinAlignment.
    nChunkSize = (nChunkSize - kDoubleFenceChunkSize + kMinAlignmentMask) & ~kMinAlignmentMask;
    SetChunkSizePreserveFlags(pChunk, nChunkSize);

    Chunk *pFenceChunk = GetChunkAtOffset(pChunk, (int)nChunkSize);
    pFenceChunk->mnPriorSize = nChunkSize;
    SetChunkSize(pFenceChunk, kFenceChunkSize | nPrevChunkFlags);

    // The top fence chunk has the previous chunk flagged in use, so that no code ever tries to
    // coalesce it with the chunk before it.
    pFenceChunk = GetChunkAtOffset(pChunk, (int)(nChunkSize + kFenceChunkSize));
    pFenceChunk->mnPriorSize = kFenceChunkSize;
    SetChunkSize(pFenceChunk, kFenceChunkSize | kChunkFlagPrevInUse);
}


/**
  \brief Makes a free chunk of a whole core memory block, double fence included; the chunk itself
         is not marked in use.
  \param pCore      The core memory.
  \param nCoreSize  Its size.
  \param nFlags     Chunk flags.
  \return           The chunk.
*/
// 0x830C89A8
GeneralAllocator::Chunk *GeneralAllocator::MakeChunkFromCore(void *pCore, unsigned int nCoreSize, int nFlags)
{
    Chunk* const pChunk = reinterpret_cast<Chunk *>(pCore);
    pChunk->mnPriorSize = 0;
    SetChunkSize(pChunk, (size_type)(nCoreSize | nFlags));
    AddDoubleFencepost(pChunk, 0);
    return pChunk;
}


/**
  \brief Describes a core block for reports.
  \param pCoreBlock  The core block.
  \param pBlockInfo  Receives the description.
*/
// 0x830C89F0
void GeneralAllocator::GetBlockInfoForCoreBlock(const CoreBlock *pCoreBlock, BlockInfo *pBlockInfo) const
{
    pBlockInfo->mpCore         = pCoreBlock->mpCore;
    pBlockInfo->mBlockType     = kBlockTypeCore;
    pBlockInfo->mpBlock        = pCoreBlock->mpCore;
    pBlockInfo->mnBlockSize    = pCoreBlock->mnSize;
    pBlockInfo->mbMemoryMapped = false; // We don't distinguish between mapped and unmapped core.
}


/**
  \brief Describes a chunk for reports.
  \param pChunk      The chunk.
  \param pBlockInfo  Receives the description.
  \param pCore       The core block it is in.
*/
// 0x830C8A20
void GeneralAllocator::GetBlockInfoForChunk(const Chunk *pChunk, BlockInfo *pBlockInfo, const void *pCore) const
{
    const int       bIsAllocated = GetChunkIsInUse(pChunk);
    const int       bIsMMapped   = GetChunkIsMMapped(pChunk);
    const size_type nChunkSize   = GetChunkSize(pChunk);

    pBlockInfo->mpCore = pCore;

    if(bIsAllocated)
    {
        const size_type bIsInternal = GetChunkIsInternal(pChunk);
        const size_t    nUsableSize = GetUsableSize(GetDataPtrFromChunkPtr(pChunk));

        if(bIsMMapped)
        {
            pBlockInfo->mBlockType     = (char)(bIsInternal ? kBlockTypeInternal : kBlockTypeAllocated);
            pBlockInfo->mpBlock        = pChunk;
            pBlockInfo->mnBlockSize    = pChunk->mnPriorSize + nChunkSize + kMinChunkSize; // kMinChunkSize is the trailing chunk appended to mmapped chunks.
            pBlockInfo->mpData         = GetDataPtrFromChunkPtr(pChunk);
            pBlockInfo->mnDataSize     = nUsableSize;
            pBlockInfo->mbMemoryMapped = true;
        }
        else
        {
            pBlockInfo->mBlockType     = (char)(bIsInternal ? kBlockTypeInternal : kBlockTypeAllocated);
            pBlockInfo->mpBlock        = pChunk;
            pBlockInfo->mnBlockSize    = nChunkSize;
            pBlockInfo->mpData         = GetDataPtrFromChunkPtr(pChunk);
            pBlockInfo->mnDataSize     = nUsableSize;
            pBlockInfo->mbMemoryMapped = false;
        }
    }
    else
    {
        pBlockInfo->mBlockType     = kBlockTypeFree;
        pBlockInfo->mpBlock        = pChunk;
        pBlockInfo->mnBlockSize    = nChunkSize;
        pBlockInfo->mpData         = GetPostHeaderPtrFromChunkPtr(pChunk); // A different offset than the data pointer of an allocated chunk.
        pBlockInfo->mnDataSize     = GetChunkSize(pChunk) - sizeof(Chunk);
        pBlockInfo->mbMemoryMapped = false;
    }
}

#line 1260
/**
  \brief Checks a chunk's header against the heap: it belongs to a core block, its neighbours do
         too, its size fields agree, it lies inside its core block; memory-mapped chunks are
         checked against the page size. Not re-entered more than once (CheckFreeChunk and the
         others call it).
  \param pChunk  The chunk.
  \return        The number of errors found.
*/
// 0x830CED98
int GeneralAllocator::CheckChunk(const Chunk *pChunk)
{
    PPMAutoMutex autoMutex(mpMutex);

    int       nErrorCount = 0;
    int       result;
    size_type nChunkSize;

    if(mnCheckChunkReentrancyCount <= 1) // We allow it to be zero or one, but no more.
    {
        mnCheckChunkReentrancyCount++;

        const int bChunkIsMMapped = GetChunkIsMMapped(pChunk);

        if(!bChunkIsMMapped)
        {
            const CoreBlock* const pCoreBlockCurrent = FindCoreBlockForAddress(pChunk);
            result = PPM_VERIFY(this, pCoreBlockCurrent != NULL, kGAErrorChunkOutsideHeap, kGAErrorText[kGAErrorChunkOutsideHeap], pChunk, pChunk);
            nErrorCount += result;
            if(result != 0) // If there was a problem...
                goto End;

            nChunkSize = GetChunkSize(pChunk);
            const CoreBlock* const pCoreBlockNext = FindCoreBlockForAddress((const char *)pChunk + nChunkSize);
            result = PPM_VERIFY(this, pCoreBlockNext == pCoreBlockCurrent, kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pChunk, pChunk);
            nErrorCount += result;
            if(result != 0)
                goto End;

            // This build keeps every chunk's prior size field valid, so the previous chunk is
            // always checked.
            const Chunk* const pPrevChunk = GetPrevChunk(pChunk);
            const CoreBlock* const pCoreBlockPrev = FindCoreBlockForAddress(pPrevChunk);
            result = PPM_VERIFY(this, pCoreBlockPrev == pCoreBlockCurrent, kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pPrevChunk, pPrevChunk);
            nErrorCount += result;
            if(result != 0)
                goto End;

            const size_type nNextChunkPrevSize = GetNextChunkPrevSize(pChunk, nChunkSize);
            result = PPM_VERIFY(this, nNextChunkPrevSize == nChunkSize, kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pChunk, pChunk);
            nErrorCount += result;
            if(result != 0)
                goto End;
        }

        nChunkSize = GetChunkSize(pChunk);

        if(bChunkIsMMapped)
        {
            nErrorCount += PPM_VERIFY(this, true, kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pChunk, pChunk); // Memory mapping is supported.

            const CoreBlock* const pCoreBlock = FindCoreBlockForAddress(pChunk);
            nErrorCount += PPM_VERIFY(this, pCoreBlock == NULL, kGAErrorCorruptedHeap, kGAErrorText[kGAErrorCorruptedHeap], pChunk, pChunk);

            nErrorCount += PPM_VERIFY(this, PPM_IsAligned((const char *)pChunk - pChunk->mnPriorSize, mnPageSize), kGAErrorInternal, kGAErrorText[kGAErrorInternal], pChunk, pChunk);
            nErrorCount += PPM_VERIFY(this, PPM_IsAligned((const char *)pChunk + nChunkSize + kMinChunkSize, mnPageSize), kGAErrorInternal, kGAErrorText[kGAErrorInternal], pChunk, pChunk);
            nErrorCount += PPM_VERIFY(this, GetIsMinAligned(GetDataPtrFromChunkPtr(pChunk)), kGAErrorInternal, kGAErrorText[kGAErrorInternal], pChunk, pChunk);
        }
        else
        {
            const size_type nNextChunkPrevSize = GetNextChunkPrevSize(pChunk, nChunkSize);
            nErrorCount += PPM_VERIFY(this, nNextChunkPrevSize == nChunkSize, kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pChunk, pChunk);

            const CoreBlock* const pCoreBlock = FindCoreBlockForAddress(pChunk);
            nErrorCount += PPM_VERIFY(this, pCoreBlock != NULL, kGAErrorChunkOutsideHeap, kGAErrorText[kGAErrorChunkOutsideHeap], pChunk, pChunk); // Assert that this is connected to a core block.

            nErrorCount += PPM_VERIFY(this, (const char *)pChunk >= pCoreBlock->mpCore, kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pChunk, pChunk);
            nErrorCount += PPM_VERIFY(this, (const char *)pChunk < (pCoreBlock->mpCore + pCoreBlock->mnSize), kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pChunk, pChunk);
            nErrorCount += PPM_VERIFY(this, ((const char *)pChunk + nChunkSize) < (pCoreBlock->mpCore + pCoreBlock->mnSize), kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pChunk, pChunk);

            if(pChunk == mpTopChunk)
            {
                nErrorCount += PPM_VERIFY(this, (pChunk->mpPrevChunk == pChunk) && (pChunk->mpNextChunk == pChunk), kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pChunk, pChunk);
                nErrorCount += PPM_VERIFY(this, nChunkSize >= kMinChunkSize, kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pChunk, pChunk);
                nErrorCount += PPM_VERIFY(this, GetPrevChunkIsInUse(pChunk) != 0, kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pChunk, pChunk);
            }
            else if(GetCoreIsContiguous())
            {
                nErrorCount += PPM_VERIFY(this, (const char *)pChunk >= pCoreBlock->mpCore, kGAErrorChunkOutsideHeap, kGAErrorText[kGAErrorChunkOutsideHeap], pChunk, pChunk);

                const Chunk* const pFenceChunk = GetFenceChunk(pCoreBlock);
                nErrorCount += PPM_VERIFY(this, (((const char *)pChunk + nChunkSize) <= (const char *)pFenceChunk) || (pChunk == pFenceChunk), kGAErrorChunkOutsideHeap, kGAErrorText[kGAErrorChunkOutsideHeap], pChunk, pChunk);
            }
        }

        End:
        mnCheckChunkReentrancyCount--;
    }

    return nErrorCount;
}


#line 1486
/**
  \brief Checks a free chunk: CheckChunk, not in use, not memory-mapped, sizes, alignment, list
         links; a fence chunk only by its size.
  \param pChunk  The chunk.
  \return        The number of errors found.
*/
// 0x830CF2A0
int GeneralAllocator::CheckFreeChunk(const Chunk *pChunk)
{
    PPMAutoMutex autoMutex(mpMutex);

    int nErrorCount = 0;

    const size_type    nChunkSize = GetChunkSize(pChunk);
    const Chunk* const pNextChunk = GetChunkAtOffset(pChunk, (int)nChunkSize);

    nErrorCount += CheckChunk(pChunk);
    nErrorCount += PPM_VERIFY(this, !GetChunkIsInUse(pChunk), kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pChunk, pChunk);
    nErrorCount += PPM_VERIFY(this, !GetChunkIsMMapped(pChunk), kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pChunk, pChunk);

    if(nChunkSize >= kMinChunkSize) // If it's a normal (and not a fence) chunk...
    {
        nErrorCount += PPM_VERIFY(this, (nChunkSize & kMinAlignmentMask) == 0, kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pChunk, pChunk);
        nErrorCount += PPM_VERIFY(this, GetIsMinAligned(GetDataPtrFromChunkPtr(pChunk)), kGAErrorInternal, kGAErrorText[kGAErrorInternal], pChunk, pChunk);
        nErrorCount += PPM_VERIFY(this, pNextChunk->mnPriorSize == nChunkSize, kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pNextChunk, pNextChunk);
        nErrorCount += PPM_VERIFY(this, GetPrevChunkIsInUse(pChunk) != 0, kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pChunk, pChunk);
        nErrorCount += PPM_VERIFY(this, (pChunk == mpTopChunk) || GetChunkIsInUse(pNextChunk), kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pChunk, pChunk);
        nErrorCount += PPM_VERIFY(this, pChunk->mpNextChunk->mpPrevChunk == pChunk, kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pChunk, pChunk);
        nErrorCount += PPM_VERIFY(this, pChunk->mpPrevChunk->mpNextChunk == pChunk, kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pChunk, pChunk);

        if((pChunk == pChunk->mpNextChunk) || (pChunk == pChunk->mpPrevChunk)) // Only the top chunk lists itself.
        {
            nErrorCount += PPM_VERIFY(this, pChunk->mpPrevChunk == pChunk->mpNextChunk, kGAErrorInternal, kGAErrorText[kGAErrorInternal], pChunk, pChunk);
            nErrorCount += PPM_VERIFY(this, pChunk == mpTopChunk, kGAErrorInternal, kGAErrorText[kGAErrorInternal], pChunk, pChunk);
        }
    }
    else // Fence chunks: GetChunkSize masks away the low bits of their small size.
        nErrorCount += PPM_VERIFY(this, nChunkSize <= kSizeTypeSize, kGAErrorInternal, kGAErrorText[kGAErrorInternal], pChunk, pChunk);

    return nErrorCount;
}


#line 1549
/**
  \brief Checks an allocated chunk and its neighbours in memory.
  \param pChunk  The chunk.
  \return        The number of errors found.
*/
// 0x830CF5A0
int GeneralAllocator::CheckUsedChunk(const Chunk *pChunk)
{
    PPMAutoMutex autoMutex(mpMutex);

    int nErrorCount = 0;

    nErrorCount += CheckChunk(pChunk);

    if(nErrorCount == 0)
    {
        if(!GetChunkIsMMapped(pChunk)) // Memory mapped chunks have no next/prev.
        {
            nErrorCount += PPM_VERIFY(this, GetChunkIsInUse(pChunk) != 0, kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pChunk, pChunk);

            if(!GetPrevChunkIsInUse(pChunk))
            {
                const Chunk* const pPrevChunk = GetPrevChunk(pChunk);
                nErrorCount += PPM_VERIFY(this, GetNextChunk(pPrevChunk) == pChunk, kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pPrevChunk, pChunk);
            }

            const Chunk* const pNextChunk = GetNextChunk(pChunk);
            nErrorCount += CheckChunk(pNextChunk);

            if((nErrorCount == 0) && (pNextChunk == mpTopChunk))
            {
                nErrorCount += PPM_VERIFY(this, GetPrevChunkIsInUse(pNextChunk) != 0, kGAErrorInternal, kGAErrorText[kGAErrorInternal], pNextChunk, pNextChunk);
                nErrorCount += PPM_VERIFY(this, GetChunkSize(pNextChunk) >= kMinChunkSize, kGAErrorInternal, kGAErrorText[kGAErrorInternal], pNextChunk, pNextChunk);
            }
        }
    }

    return nErrorCount;
}


/**
  \brief Checks a chunk that was just reallocated.
  \param pChunk               The chunk.
  \param nRequestedChunkSize  The chunk size that was asked for.
  \return                     The number of errors found.
*/
// 0x830CF758
int GeneralAllocator::CheckRemallocedChunk(const Chunk *pChunk, size_type nRequestedChunkSize)
{
    PPMAutoMutex autoMutex(mpMutex);

    int nErrorCount = 0;

    const size_type nChunkSize = GetChunkSize(pChunk);

    nErrorCount += CheckUsedChunk(pChunk);
    nErrorCount += PPM_VERIFY(this, (nChunkSize & kMinAlignmentMask) == 0, kGAErrorCorruptedHeap, kGAErrorText[kGAErrorCorruptedHeap], pChunk, pChunk);
    nErrorCount += PPM_VERIFY(this, nChunkSize >= kMinChunkSize, kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pChunk, pChunk);
    nErrorCount += PPM_VERIFY(this, GetIsMinAligned(GetDataPtrFromChunkPtr(pChunk)), kGAErrorCorruptedHeap, kGAErrorText[kGAErrorCorruptedHeap], pChunk, pChunk);
    nErrorCount += PPM_VERIFY(this, nChunkSize >= kDataPtrOffset, kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pChunk, pChunk);
    nErrorCount += PPM_VERIFY(this, (nRequestedChunkSize + kMinChunkSize) > nChunkSize, kGAErrorInternal, kGAErrorText[kGAErrorInternal], pChunk, pChunk);

    return nErrorCount;
}


/**
  \brief Checks a chunk that was just allocated.
  \param pChunk               The chunk.
  \param nRequestedChunkSize  The chunk size that was asked for.
  \param bNewlyMalloced       Whether it was just allocated (not reallocated).
  \param bAllowPrevNotInUse   Whether the chunk before it may be free.
  \return                     The number of errors found.
*/
// 0x830CF8C8
int GeneralAllocator::CheckMallocedChunk(const Chunk *pChunk, size_type nRequestedChunkSize, bool bNewlyMalloced, bool bAllowPrevNotInUse)
{
    PPMAutoMutex autoMutex(mpMutex);

    int nErrorCount = 0;

    nErrorCount += PPM_VERIFY(this, GetChunkIsInUse(pChunk) != 0, kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pChunk, pChunk);
    nErrorCount += CheckRemallocedChunk(pChunk, nRequestedChunkSize);

    if(bNewlyMalloced && !bAllowPrevNotInUse)
        nErrorCount += PPM_VERIFY(this, GetPrevChunkIsInUse(pChunk) != 0, kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pChunk, pChunk);

    return nErrorCount;
}


/**
  \brief Checks a memory-mapped chunk: CheckChunk, the mapped flag, and that the mmap list has it.
  \param pChunk  The chunk.
  \return        The number of errors found.
*/
// 0x830CF9E0
int GeneralAllocator::CheckMMappedChunk(const Chunk *pChunk)
{
    PPMAutoMutex autoMutex(mpMutex);

    int nErrorCount = 0;

    nErrorCount += CheckChunk(pChunk);
    nErrorCount += PPM_VERIFY(this, GetChunkIsMMapped(pChunk) != 0, kGAErrorInternal, kGAErrorText[kGAErrorInternal], pChunk, pChunk);

    const Chunk *pCurrentChunk = mHeadMMapChunk.mpNextChunk;

    while(pCurrentChunk != &mHeadMMapChunk)
    {
        const Chunk* const pMMappedChunk = GetMMapChunkFromMMapListChunk(pCurrentChunk);

        if(pMMappedChunk == pChunk)
            break;
        pCurrentChunk = pCurrentChunk->mpNextChunk;
    }

    nErrorCount += PPM_VERIFY(this, pCurrentChunk != &mHeadMMapChunk, kGAErrorInternal, kGAErrorText[kGAErrorInternal], pCurrentChunk, pCurrentChunk);

    return nErrorCount;
}


#line 1692
/**
  \brief Checks the whole heap. Basic: the top chunk and the mmap counts; detail: every fast bin,
         bin and the bin bitmap, every free chunk and the allocated chunks after it, the mmap
         list; full: every memory-mapped chunk and every chunk of every core block.
  \param heapValidationLevel  How much to check.
  \return                     The number of errors found.
*/
// 0x830CFAE8
int GeneralAllocator::CheckState(HeapValidationLevel heapValidationLevel)
{
    PPMAutoMutex autoMutex(mpMutex);

    int nErrorCount = 0;
    int i;

    if(heapValidationLevel >= kHeapValidationLevelBasic)
    {
        size_type nSizeTotal = 0;

        nErrorCount += PPM_VERIFY(this, sizeof(size_type) <= sizeof(char *), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);

        if(!mpTopChunk || (mpTopChunk == GetInitialTopChunk())) // If the heap is empty...
            return nErrorCount;

        nErrorCount += PPM_VERIFY(this, GetMaxFastBinChunkSize() <= kFastBinMaxDataSize, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);

        if(heapValidationLevel >= kHeapValidationLevelDetail)
        {
            // Fast bins: each chunk is in the heap and marked fast bin and internal, and no list
            // is circular (they are linear with a NULL at the end).
            for(i = 0; i < kFastBinCount; i++)
            {
                const int jMax = 2000000;
                int j = 0;

                for(const Chunk *pChunk = mpFastBinArray[i]; pChunk && (j < jMax); )
                {
                    const CoreBlock* const pCoreBlock = FindCoreBlockForAddress(pChunk);
                    nErrorCount += PPM_VERIFY(this, pCoreBlock != NULL, kGAErrorCorruptedHeap, kGAErrorText[kGAErrorCorruptedHeap], pChunk, pChunk);
                    nErrorCount += PPM_VERIFY(this, GetChunkIsFastBin(pChunk) != 0, kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pChunk, pChunk);
                    nErrorCount += PPM_VERIFY(this, GetChunkIsInternal(pChunk) != 0, kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pChunk, pChunk);

                    pChunk = pChunk->mpNextChunk;
                    j++;
                    nErrorCount += PPM_VERIFY(this, j < jMax, kGAErrorCorruptedHeap, kGAErrorText[kGAErrorCorruptedHeap], NULL, NULL);
                }
            }

            // Bins: mpBinArray[i] is a bin's mpPrevChunk (its last chunk). Bins 0 is unused and
            // NULL; every other list goes once through its bin head and only through chunks in the heap.
            for(i = 0; i < (int)(sizeof(mpBinArray) / sizeof(mpBinArray[0])); i += 2)
            {
                const Chunk* const pLastChunk = mpBinArray[i];

                if(i >= 2)
                {
                    nErrorCount += PPM_VERIFY(this, pLastChunk != NULL, kGAErrorCorruptedHeap, kGAErrorText[kGAErrorCorruptedHeap], NULL, NULL);

                    const Chunk* const pBin = GetBin(i / 2);
                    const Chunk *pChunk = pLastChunk->mpNextChunk;
                    int nBinHeadCount = (pChunk == pBin);

                    for(; pChunk != pLastChunk; pChunk = pChunk->mpNextChunk)
                    {
                        if(pChunk == pBin)
                            nBinHeadCount++;
                        else
                        {
                            const CoreBlock* const pCoreBlock = FindCoreBlockForAddress(pChunk);
                            nErrorCount += PPM_VERIFY(this, pCoreBlock != NULL, kGAErrorCorruptedHeap, kGAErrorText[kGAErrorCorruptedHeap], pChunk, pChunk);
                        }
                    }

                    nErrorCount += PPM_VERIFY(this, nBinHeadCount != 0, kGAErrorCorruptedHeap, kGAErrorText[kGAErrorCorruptedHeap], NULL, NULL);
                }
                else
                    nErrorCount += PPM_VERIFY(this, pLastChunk == NULL, kGAErrorCorruptedHeap, kGAErrorText[kGAErrorCorruptedHeap], NULL, NULL);
            }

            nErrorCount += PPM_VERIFY(this, mnTopPad < 100000, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL); // Should be some sane value.
            nErrorCount += PPM_VERIFY(this, mpInitialTopChunk != NULL, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
            nErrorCount += PPM_VERIFY(this, (mnPageSize & (mnPageSize - 1)) == 0, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL); // Page size should be a power of 2.

            // Fast bins again: sizes, and the fast-bin-chunks-exist flag.
            const unsigned nMaxFastBinChunkSize = GetMaxFastBinChunkSize();
            const unsigned nLastFastBinIndex    = GetFastBinIndexFromChunkSize(nMaxFastBinChunkSize);

            nErrorCount += PPM_VERIFY(this, nMaxFastBinChunkSize <= GetChunkSizeFromDataSize(kFastBinMaxDataSize), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);

            for(i = 0; i < kFastBinCount; ++i)
            {
                const Chunk *pChunk = mpFastBinArray[i];

                if(i > (int)nLastFastBinIndex)
                    nErrorCount += PPM_VERIFY(this, pChunk == NULL, kGAErrorCorruptedHeap, kGAErrorText[kGAErrorCorruptedHeap], NULL, NULL);

                while(pChunk)
                {
                    nSizeTotal += GetChunkSize(pChunk);
                    nErrorCount += PPM_VERIFY(this, GetFastBinIndexFromChunkSize(GetChunkSize(pChunk)) == (unsigned)i, kGAErrorCorruptedHeap, kGAErrorText[kGAErrorCorruptedHeap], pChunk, pChunk);
                    pChunk = pChunk->mpNextChunk;
                }
            }

            if(nSizeTotal)
                nErrorCount += PPM_VERIFY(this, GetFastBinChunksExist() != 0, kGAErrorCorruptedHeap, kGAErrorText[kGAErrorCorruptedHeap], NULL, NULL);
            else if(!GetFastBinChunksExist())
                nErrorCount += PPM_VERIFY(this, nSizeTotal == 0, kGAErrorCorruptedHeap, kGAErrorText[kGAErrorCorruptedHeap], NULL, NULL);

            // Bins: the bitmap, every free chunk (in its right bin, large bins sorted) and the
            // allocated chunks that follow it in memory.
            for(i = 1; i < kBinCount; ++i) // For each bin... (bin index 0 is unaccessible)
            {
                const Chunk* const pBin = GetBin(i);

                if(i >= 2) // The unsorted bin has no bitmap bit.
                {
                    const bool bBitmapBitIsSet = (GetBinBitmapBit(i) != 0);
                    const bool bBinNotEmpty    = (pBin != GetLastChunkInBin(pBin));

                    // A set bit only says the bin may hold chunks; a clear bit says it holds none.
                    if(!bBitmapBitIsSet)
                        nErrorCount += PPM_VERIFY(this, !bBinNotEmpty, kGAErrorCorruptedHeap, kGAErrorText[kGAErrorCorruptedHeap], NULL, NULL);
                    else if(bBinNotEmpty)
                        nErrorCount += PPM_VERIFY(this, bBitmapBitIsSet, kGAErrorCorruptedHeap, kGAErrorText[kGAErrorCorruptedHeap], NULL, NULL);
                }

                for(const Chunk *pChunk = GetLastChunkInBin(pBin); pChunk != pBin; pChunk = pChunk->mpPrevChunk)
                {
                    nErrorCount += CheckFreeChunk(pChunk);

                    const size_type nChunkSize = GetChunkSize(pChunk);
                    nSizeTotal += nChunkSize;

                    if(i >= 2)
                    {
                        const int nBinIndex = GetBinIndexFromChunkSize(nChunkSize);
                        nErrorCount += PPM_VERIFY(this, nBinIndex == i, kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pChunk, pChunk);

                        if(!SizeIsWithinSmallBinRange(nChunkSize)) // Large bins are sorted, largest first.
                            nErrorCount += PPM_VERIFY(this, (pChunk->mpPrevChunk == pBin) || (GetChunkSize(pChunk->mpPrevChunk) >= nChunkSize), kGAErrorCorruptedHeap, kGAErrorText[kGAErrorCorruptedHeap], NULL, NULL);
                    }

                    for(const Chunk *pChunk2 = GetNextChunk(pChunk);
                         !GetChunkIsFenceChunk(pChunk2) && GetChunkIsInUse(pChunk2) && (GetChunkSize(pChunk2) >= kMinChunkSize);
                         pChunk2 = GetNextChunk(pChunk2))
                    {
                        nErrorCount += CheckUsedChunk(pChunk2);
                    }
                }
            }

            // Memory-mapped chunks: the list chunks and the chunks they stand for are marked mapped.
            for(const Chunk *pCurrentChunk = mHeadMMapChunk.mpNextChunk; pCurrentChunk != &mHeadMMapChunk; pCurrentChunk = pCurrentChunk->mpNextChunk)
            {
                nErrorCount += PPM_VERIFY(this, GetChunkIsMMapped(pCurrentChunk) != 0, kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pCurrentChunk, pCurrentChunk);

                const Chunk* const pMMappedChunk = GetMMapChunkFromMMapListChunk(pCurrentChunk);
                nErrorCount += PPM_VERIFY(this, GetChunkIsMMapped(pMMappedChunk) != 0, kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pMMappedChunk, pMMappedChunk);
            }
        }

        nErrorCount += CheckChunk(mpTopChunk);
        nErrorCount += PPM_VERIFY(this, mnMMapCount >= 0,                kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
        nErrorCount += PPM_VERIFY(this, mnMMapCount <= mnMMapMaxAllowed, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
    }

    if(heapValidationLevel >= kHeapValidationLevelFull)
    {
        for(const Chunk *pChunk = mHeadMMapChunk.mpNextChunk; pChunk != &mHeadMMapChunk; pChunk = pChunk->mpNextChunk)
            nErrorCount += CheckMMappedChunk(GetMMapChunkFromMMapListChunk(pChunk));

        for(CoreBlock *pCoreBlock = mHeadCoreBlock.mpNextCoreBlock; (pCoreBlock != &mHeadCoreBlock) && (nErrorCount == 0); pCoreBlock = pCoreBlock->mpNextCoreBlock)
        {
            const Chunk*       pChunk      = (Chunk *)pCoreBlock->mpCore;
            const Chunk* const pFenceChunk = GetFenceChunk(pCoreBlock);

            while(pChunk < pFenceChunk) // For each chunk in the core block...
            {
                const size_type bIsInUse = GetChunkIsInUse(pChunk);

                if(bIsInUse)
                    nErrorCount += CheckUsedChunk(pChunk);
                else
                    nErrorCount += CheckFreeChunk(pChunk);

                if(nErrorCount)
                    break;

                if(!bIsInUse && (pChunk == pChunk->mpNextChunk)) // Only the top chunk points to itself; it ends the walk.
                {
                    nErrorCount += PPM_VERIFY(this, pChunk == mpTopChunk, kGAErrorInternal, kGAErrorText[kGAErrorInternal], pChunk, pChunk);
                    break;
                }

                pChunk = GetNextChunk(pChunk);
            }
        }
    }

    return nErrorCount;
}


/**
  \brief Writes a printable preview of some data (shared.cpp's GetDataPreview).
  \param pDataVoid      The data.
  \param nDataSize      Its size.
  \param pBuffer        Receives the narrow preview.
  \param pBufferW       Receives the wide preview, or NULL.
  \param nBufferLength  Capacity of the buffers.
  \return               What the data looks like.
*/
// 0x830D0538
DataPreviewType GeneralAllocator::GetDataPreview(const void *pDataVoid, unsigned int nDataSize, char *pBuffer, wchar_t *pBufferW, unsigned int nBufferLength) const
{
    return EA::Allocator::GetDataPreview(pDataVoid, nDataSize, pBuffer, pBufferW, nBufferLength);
}


#line 2024
/**
  \brief The default assertion failure function: traces the description and breaks into the
         debugger.
  \param pAssertionFailureInfo  The failure.
  \param pContext               The trace context.
*/
// 0x830D0550
void GeneralAllocator::AssertionFailureFunctionDefault(AssertionFailureInfo *pAssertionFailureInfo, void *pContext)
{
    TraceFunctionDefault(pAssertionFailureInfo->mpDescription, pContext);
    TraceFunctionDefault("\n", pContext);
    PPM_DebugBreak();
}


/**
  \brief Sets the function called when a heap assertion fails.
  \param pAssertionFailureFunction  The function, or NULL.
  \param pContext                   Its context.
*/
// 0x830C8B18
void GeneralAllocator::SetAssertionFailureFunction(AssertionFailureInfoFunction pAssertionFailureFunction, void *pContext)
{
    mpAssertionFailureFunction        = pAssertionFailureFunction;
    mpAssertionFailureFunctionContext = pContext;
}


#line 2045
/**
  \brief Deprecated form of SetAssertionFailureFunction; does nothing.
*/
// 0x830C8B28
void GeneralAllocator::SetAssertionFailureFunction(AssertionFailureFunction /*pAssertionFailureFunction*/, void * /*pContext*/)
{
}


/**
  \brief Reports a failed heap assertion to the assertion failure function, if there is one.
  \param pExpression   The expression that failed.
  \param nErrorId      The GAError.
  \param pDescription  Its description.
  \param pData         The chunk or data concerned, or NULL.
  \param pExtra        More data, or NULL.
*/
// 0x830C8B30
void GeneralAllocator::AssertionFailure(const char *pExpression, int nErrorId, const char *pDescription, const void *pData, const void *pExtra) const
{
    if(mpAssertionFailureFunction)
    {
        AssertionFailureInfo afi;

        afi.mpGeneralAllocator = this;
        afi.mpExpression       = pExpression;
        afi.mnErrorId          = nErrorId;
        afi.mpDescription      = pDescription;
        afi.mpData             = pData;
        afi.mpExtra            = pExtra;

        mpAssertionFailureFunction(&afi, mpAssertionFailureFunctionContext);
    }
}


#line 2072
/**
  \brief Describes a chunk as one trace line: address, size, data preview, attributes, and
         whether it is free; only the fields that fit are written.
  \param pChunk          The chunk.
  \param pBuffer         Receives the text.
  \param nBufferLength   The buffer's capacity.
  \param bAppendLineEnd  Whether to end the line with the record delimiter.
  \return                The length written.
*/
// 0x830C8B88
unsigned int GeneralAllocator::DescribeChunk(const Chunk *pChunk, char *pBuffer, unsigned int nBufferLength, bool bAppendLineEnd) const
{
    int             nCount;
    char* const     pBufferStart = pBuffer;
    const void*     pData = (char *)GetDataPtrFromChunkPtr(pChunk);
    const size_type nDataSize = GetChunkSize(pChunk) - kDataPtrOffset; // The size the user asked for may be smaller than this.

    // See if we can write the "addr" field.
    size_t nRequiredSpace = 20; // "addr: 0x12345678\t\0" + 2

    if(nBufferLength >= nRequiredSpace)
    {
        nCount = PPM_Snprintf(pBuffer, nBufferLength, "addr: 0x%08x%c", (unsigned)(size_t)pData, mcTraceFieldDelimiter);
        PPM_ASSERT(this, nCount > 0, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL); // If this fails, PPMalloc is at fault or the user didn't supply enough memory.
        pBuffer       += (size_t)nCount;
        nBufferLength -= (size_t)nCount;
    }

    // See if we can write the "size" field.
    nRequiredSpace = 31; // "size: 1234567890 (12345678)\t\0" + 2

    if(nBufferLength >= nRequiredSpace)
    {
        nCount = PPM_Snprintf(pBuffer, nBufferLength, "size: %10u (%8x)%c", (unsigned)nDataSize, (unsigned)nDataSize, mcTraceFieldDelimiter);
        PPM_ASSERT(this, nCount > 0, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
        pBuffer       += (size_t)nCount;
        nBufferLength -= (size_t)nCount;
    }

    // See if we can write the "data" field.
    nRequiredSpace = 256 + 10; // We could write less data, but the output would be inconsistent.

    if(nBufferLength >= nRequiredSpace)
    {
        const unsigned kDataStringCapacity = 256;
        char           dataString[kDataStringCapacity] = { 0 };

        GetDataPreview(pData, nDataSize, dataString, NULL, kDataStringCapacity);
        nCount = PPM_Snprintf(pBuffer, nBufferLength, "data: %s%c", dataString, mcTraceFieldDelimiter);
        PPM_ASSERT(this, nCount > 0, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
        pBuffer       += (size_t)nCount;
        nBufferLength -= (size_t)nCount;
    }

    // See if we can write the "attr" field.
    if(GetChunkIsInternal(pChunk) || GetChunkIsMMapped(pChunk))
    {
        nRequiredSpace = 25; // "attr: internal mapped\t\0" + 2

        if(nBufferLength >= nRequiredSpace)
        {
            nCount = PPM_Snprintf(pBuffer, nBufferLength, "attr: %s %s%c", GetChunkIsInternal(pChunk) ? "internal" : "", GetChunkIsMMapped(pChunk) ? "mapped" : "", mcTraceFieldDelimiter);
            PPM_ASSERT(this, nCount > 0, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
            pBuffer       += (size_t)nCount;
            nBufferLength -= (size_t)nCount;
        }
    }

    // See if we can write the "space" field.
    if(!GetChunkIsInUse(pChunk))
    {
        nRequiredSpace = 11; // "<space>\t\0" + 2

        if(nBufferLength >= nRequiredSpace)
        {
            nCount = PPM_Snprintf(pBuffer, nBufferLength, "<space>%c", mcTraceFieldDelimiter);
            PPM_ASSERT(this, nCount > 0, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
            pBuffer       += (size_t)nCount;
            nBufferLength -= (size_t)nCount;
        }
    }

    if(bAppendLineEnd)
    {
        // The above logic always leaves at least one free byte at the end.
#line 2170
        PPM_ASSERT(this, nBufferLength > 0, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL); // If this fails, PPMalloc is at fault.
        *pBuffer++ = (char)mcTraceRecordDelimiter;
        *pBuffer   = 0;
    }

    return (unsigned int)(pBuffer - pBufferStart);
}


/**
  \brief Describes an allocated block (DescribeChunk with a line end).
  \param pData          The block's data pointer.
  \param pBuffer        Receives the text.
  \param nBufferLength  The buffer's capacity.
  \return               The length written.
*/
// 0x830D0590
unsigned int GeneralAllocator::DescribeData(const void *pData, char *pBuffer, unsigned int nBufferLength)
{
    PPMAutoMutex autoMutex(mpMutex);

    return DescribeChunk(GetChunkPtrFromDataPtr(pData), pBuffer, nBufferLength, true);
}


/**
  \brief Traces every block of the heap, one line each (internal blocks only if
         kOptionTraceInternalMemory is set); keeps the mutex locked throughout, so the trace
         function must not use the heap.
  \param pTraceFunction         The trace function, or NULL for the allocator's.
  \param pTraceFunctionContext  Its context, or NULL for the allocator's.
  \param pStorage               Memory for the report context, or NULL.
  \param nStorageSize           Its size.
  \param nBlockTypeFlags        BlockType flags to trace.
*/
// 0x830D0620
void GeneralAllocator::TraceAllocatedMemory(TraceFunction pTraceFunction, void *pTraceFunctionContext, void *pStorage, unsigned int nStorageSize, int nBlockTypeFlags)
{
    char pTraceBuffer[PPM_TRACE_BUFFER_SIZE];

    PPMAutoMutex autoMutex(mpMutex); // We keep the mutex locked throughout this operation, even though we call externally.

    if(GetFastBinChunksExist()) // Fast bin chunks look allocated, so they are cleared first.
        ClearFastBins();

    if(!pTraceFunction)
         pTraceFunction = mpTraceFunction;
    if(!pTraceFunctionContext)
         pTraceFunctionContext = mpTraceFunctionContext;

    if(pTraceFunction)
    {
        // Iterate the heap in place ('false': no snapshot copy).
        const void* const pContext = ReportBegin(NULL, nBlockTypeFlags, false, pStorage, nStorageSize);

        for(const BlockInfo *pBlockInfo = ReportNext(pContext, kBlockTypeAll); pBlockInfo; pBlockInfo = ReportNext(pContext, kBlockTypeAll))
        {
            // The report context itself may come from this heap; it is internal and so not traced.
            const Chunk *pChunk = (const Chunk *)pBlockInfo->mpBlock;

            if(mbTraceInternalMemory || !GetChunkIsInternal(pChunk))
            {
                DescribeChunk(pChunk, pTraceBuffer, sizeof(pTraceBuffer) / sizeof(pTraceBuffer[0]), true);
                pTraceFunction(pTraceBuffer, pTraceFunctionContext);
            }
        }

        ReportEnd(pContext);
    }
}


/**
  \brief Calls a function for every block of the heap until it returns false.
  \param pHeapReportFunction  The function.
  \param pContext             Its context.
  \param nBlockTypeFlags      BlockType flags to report.
  \param bMakeCopy            Whether to take a snapshot first (else the heap is walked in place).
  \param pStorage             Memory for the snapshot, or NULL.
  \param nStorageSize         Its size.
  \return                     The last value the function returned (false if nothing was reported).
*/
// 0x830C8F30
bool GeneralAllocator::ReportHeap(HeapReportFunction pHeapReportFunction, void *pContext, int nBlockTypeFlags,
                                  bool bMakeCopy, void *pStorage, unsigned int nStorageSize)
{
    bool bReturnValue(false);

    if(pHeapReportFunction)
    {
        Snapshot* const pSnapshot = (Snapshot *)ReportBegin(NULL, nBlockTypeFlags, bMakeCopy, pStorage, nStorageSize);

        if(pSnapshot)
        {
            const BlockInfo *pBlockInfo = ReportNext(pSnapshot, nBlockTypeFlags);
            bReturnValue = true;

            while(bReturnValue && pBlockInfo)
            {
                bReturnValue = pHeapReportFunction(pBlockInfo, pContext);
                pBlockInfo   = ReportNext(pSnapshot, nBlockTypeFlags);
            }
        }

        ReportEnd(pSnapshot);
    }

    return bReturnValue;
}


/**
  \brief Starts a heap report: takes a snapshot (a copy, or an in-place iterator), or checks a
         snapshot the user passes.
  \param pContext         A snapshot from TakeSnapshot, or NULL to take one.
  \param nBlockTypeFlags  BlockType flags to report.
  \param bMakeCopy        Whether the snapshot is a copy.
  \param pStorage         Memory for the snapshot, or NULL.
  \param nStorageSize     Its size.
  \return                 The report context for ReportNext and ReportEnd, or NULL.
*/
// 0x830C9010
const void *GeneralAllocator::ReportBegin(void *pContext, int nBlockTypeFlags, bool bMakeCopy, void *pStorage, unsigned int nStorageSize)
{
    Snapshot *pSnapshot;

    if(pContext)
    {
        pSnapshot = (Snapshot *)pContext;

        if(pSnapshot->mnMagicNumber != Snapshot::kSnapshotMagicNumber)
            pSnapshot = NULL;
    }
    else
    {
        pSnapshot = (Snapshot *)TakeSnapshot(nBlockTypeFlags, bMakeCopy, pStorage, nStorageSize);

        if(pSnapshot)
            pSnapshot->mbReport = true; // ReportEnd frees it.
    }

    return pSnapshot;
}


/**
  \brief Returns the next block of a heap report: from the snapshot's recorded array, or, for an
         in-place iterator, the next matching chunk of the core blocks and then the next
         memory-mapped chunk.
  \param pContext         The report context (ReportBegin).
  \param nBlockTypeFlags  BlockType flags to report.
  \return                 The block, or NULL at the end.
*/
// 0x830D07B0
const GeneralAllocator::BlockInfo *GeneralAllocator::ReportNext(const void *pContext, int nBlockTypeFlags)
{
    Snapshot* const pSnapshot = (Snapshot *)pContext;

    if(pSnapshot)
    {
#line 2309
        PPM_ASSERT(this, pSnapshot->mnMagicNumber == Snapshot::kSnapshotMagicNumber, kGAErrorInvalidReportContext, kGAErrorText[kGAErrorInvalidReportContext], NULL, NULL); // If this fails, it is probably the user's fault.

        if(pSnapshot->mnMagicNumber == Snapshot::kSnapshotMagicNumber) // If this appears to be a true snapshot...
        {
            if(pSnapshot->mbDynamic)
            {
                // Iterate the heap as we go. The user must not modify the heap meanwhile.
                nBlockTypeFlags &= pSnapshot->mnBlockTypeFlags;

                while(pSnapshot->mpCurrentCoreBlock != &mHeadCoreBlock)
                {
                    const Chunk *pFenceChunk = NULL;

                    if(pSnapshot->mpCurrentCoreBlock->mnSize)
                    {
                        pFenceChunk = GetFenceChunk(pSnapshot->mpCurrentCoreBlock);

                        if(pSnapshot->mpCurrentChunk)
                        {
                            pSnapshot->mpCurrentChunk = GetNextChunk(pSnapshot->mpCurrentChunk); // Go to the next chunk in contiguous memory.
                            PPM_ASSERT(this, FindCoreBlockForAddress(pSnapshot->mpCurrentChunk), kGAErrorChunkOutsideHeap, kGAErrorText[kGAErrorChunkOutsideHeap], pSnapshot->mpCurrentChunk, pSnapshot->mpCurrentChunk); // If this fails, the user probably corrupted the heap or removed a core block that was in use.
                        }
                        else
                        {
                            pSnapshot->mpCurrentChunk = (Chunk *)pSnapshot->mpCurrentCoreBlock->mpCore; // Go to the first chunk in the core block.
#line 2336
                            PPM_ASSERT(this, !GetChunkIsFenceChunk(pSnapshot->mpCurrentChunk), kGAErrorCorruptedHeap, kGAErrorText[kGAErrorCorruptedHeap], pSnapshot->mpCurrentChunk, pSnapshot->mpCurrentChunk); // If this fails, the user probably corrupted the heap.
                        }

                        while((pSnapshot->mpCurrentChunk != pFenceChunk) &&
                                !ChunkMatchesBlockType(pSnapshot->mpCurrentChunk, nBlockTypeFlags))
                        {
                            pSnapshot->mpCurrentChunk = GetNextChunk(pSnapshot->mpCurrentChunk);
                            PPM_ASSERT(this, FindCoreBlockForAddress(pSnapshot->mpCurrentChunk), kGAErrorChunkOutsideHeap, kGAErrorText[kGAErrorChunkOutsideHeap], pSnapshot->mpCurrentChunk, pSnapshot->mpCurrentChunk);
                        }

                        if(pSnapshot->mpCurrentChunk != pFenceChunk)
                        {
#line 2348
                            PPM_ASSERT(this, !GetChunkIsFenceChunk(pSnapshot->mpCurrentChunk), kGAErrorCorruptedHeap, kGAErrorText[kGAErrorCorruptedHeap], pSnapshot->mpCurrentChunk, pSnapshot->mpCurrentChunk);
                            break; // We have found the next matching chunk.
                        }
                    }

                    if(!pSnapshot->mpCurrentCoreBlock->mnSize || (pSnapshot->mpCurrentChunk == pFenceChunk)) // If we should move onto the next core block...
                    {
                        do{
                            pSnapshot->mpCurrentCoreBlock = pSnapshot->mpCurrentCoreBlock->mpNextCoreBlock;
                        } while((pSnapshot->mpCurrentCoreBlock != &mHeadCoreBlock) && !pSnapshot->mpCurrentCoreBlock->mnSize);

                        pSnapshot->mpCurrentChunk = NULL;
                    }
                }

                if(pSnapshot->mpCurrentCoreBlock != &mHeadCoreBlock) // If mpCurrentChunk comes from a core block...
                {
                    // mpCurrentChunk is already the chunk we return.
#line 2365
                    PPM_ASSERT(this, !GetChunkIsFenceChunk(pSnapshot->mpCurrentChunk), kGAErrorCorruptedHeap, kGAErrorText[kGAErrorCorruptedHeap], pSnapshot->mpCurrentChunk, pSnapshot->mpCurrentChunk);
                    GetBlockInfoForChunk(pSnapshot->mpCurrentChunk, &pSnapshot->mBlockInfo[0], pSnapshot->mpCurrentCoreBlock->mpCore);
                    return &pSnapshot->mBlockInfo[0];
                }
                else if(nBlockTypeFlags & kBlockTypeAllocated) // Then the memory-mapped chunks, which are always allocated.
                {
                    while(pSnapshot->mpCurrentMChunk != &mHeadMMapChunk)
                    {
                        const Chunk* const pChunk = GetMMapChunkFromMMapListChunk(pSnapshot->mpCurrentMChunk);
#line 2378
                        PPM_ASSERT(this, GetChunkIsMMapped(pChunk), kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pChunk, pChunk); // If this fails, the user probably corrupted the block/heap.
                        pSnapshot->mpCurrentMChunk = pSnapshot->mpCurrentMChunk->mpNextChunk;

                        if((nBlockTypeFlags & kBlockTypeInternal) || !GetChunkIsInternal(pChunk))
                        {
                            GetBlockInfoForChunk(pChunk, &pSnapshot->mBlockInfo[0], (char *)pChunk - pChunk->mnPriorSize);
                            return &pSnapshot->mBlockInfo[0];
                        }
                    }
                }
            }
            else // Else the snapshot is a recorded array.
            {
                while((pSnapshot->mnBlockInfoIndex < pSnapshot->mnBlockInfoCount) && !(pSnapshot->mBlockInfo[pSnapshot->mnBlockInfoIndex].mBlockType & nBlockTypeFlags))
                    ++pSnapshot->mnBlockInfoIndex;

                if(pSnapshot->mnBlockInfoIndex < pSnapshot->mnBlockInfoCount)
                    return (pSnapshot->mBlockInfo + pSnapshot->mnBlockInfoIndex++);
            }
        }
    }

    return NULL;
}


/**
  \brief Ends a heap report: frees the snapshot ReportBegin took, or rewinds a user's snapshot.
  \param pContext  The report context.
*/
// 0x830C90A8
void GeneralAllocator::ReportEnd(const void *pContext)
{
    Snapshot* const pSnapshot = (Snapshot *)pContext;

    if(pSnapshot)
    {
        if(pSnapshot->mnMagicNumber == Snapshot::kSnapshotMagicNumber)
        {
            if(pSnapshot->mbReport)
                FreeSnapshot((void *)pContext);
            else
                pSnapshot->mnBlockInfoIndex = 0;
        }
    }
}


/**
  \brief Constructs an empty snapshot header in nSizeOfThis bytes (cleared first).
  \param nSizeOfThis      The snapshot's size, its BlockInfo array included.
  \param nBlockTypeFlags  BlockType flags it records.
*/
// 0x830C90F0
GeneralAllocator::Snapshot::Snapshot(unsigned int nSizeOfThis, int nBlockTypeFlags)
{
    memset(this, 0, nSizeOfThis);
    mnSizeOfThis       = nSizeOfThis;
    mnBlockTypeFlags   = nBlockTypeFlags;
    mnMagicNumber      = kSnapshotMagicNumber;
    mbUserAllocated    = false;
    mbReport           = false;
    mbDynamic          = false;
    mpCurrentCoreBlock = NULL;
    mpCurrentChunk     = NULL;
    mpCurrentMChunk    = NULL;
    mnBlockInfoCount   = 0;
    mnBlockInfoIndex   = 0;
}


/**
  \brief Takes a snapshot of the heap: a copy of the BlockInfo of every matching block (two
         passes: count, then record), or an in-place iterator.
  \param nBlockTypeFlags  BlockType flags to record.
  \param bMakeCopy        Whether to record a copy.
  \param pStorage         Memory for the snapshot, or NULL to allocate it (as internal memory).
  \param nStorageSize     Its size.
  \return                 The snapshot, or NULL.
*/
// 0x830D0D90
void *GeneralAllocator::TakeSnapshot(int nBlockTypeFlags, bool bMakeCopy, void *pStorage, unsigned int nStorageSize)
{
    PPMAutoMutex autoMutex(mpMutex);

    Snapshot *pSnapshot = NULL;

    if(bMakeCopy)
    {
        // Clear fast bins so that the snapshot doesn't change on us while we are taking it.
        if(GetFastBinChunksExist())
            ClearFastBins();

        size_t nBlockCount = 0;

        // The first pass counts the blocks, the second one records them.
        for(size_t nPass = 0; nPass < 2; nPass++)
        {
            size_t nBlockIndex = 0;

            if(nPass) // If this is the second time through this loop...
            {
                PPM_ASSERT(this, !GetFastBinChunksExist(), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL); // If this fails, PPMalloc is at fault.

                const size_t kBlockCountExtra = 4;
                nBlockCount += kBlockCountExtra; // MallocInternal below may add blocks.

                const size_t nSizeOfSnapshot = sizeof(Snapshot) + (nBlockCount * sizeof(BlockInfo));

                if(pStorage && (nStorageSize < nSizeOfSnapshot)) // If the user supplied memory but it wasn't enough...
                {                                                // Pretend the user didn't supply any.
                    pStorage = NULL;
                    PPM_ASSERT(this, nStorageSize >= nSizeOfSnapshot, kGAErrorShapshotMemoryExhaustion, kGAErrorText[kGAErrorShapshotMemoryExhaustion], NULL, NULL); // If this fails, the user didn't pass enough space to store the snapshot.
                }

                void* const pData = pStorage ? pStorage : MallocInternal(nSizeOfSnapshot, kAllocationFlagInternal);

                if(pData)
                {
                    if(!pStorage) // If pData was internally allocated...
                        SetChunkIsInternal(GetChunkPtrFromDataPtr(pData));

                    pSnapshot = new(pData) Snapshot(nSizeOfSnapshot, nBlockTypeFlags);
                    pSnapshot->mnSizeOfThis     = nSizeOfSnapshot;
                    pSnapshot->mbUserAllocated  = (pStorage != NULL);
                    pSnapshot->mbDynamic        = false;
                    pSnapshot->mnBlockInfoCount = nBlockCount;
                    pSnapshot->mnBlockInfoIndex = 0;
                }

                if(nBlockCount == kBlockCountExtra) // If there were no blocks, there is nothing to record.
                    break;
            }

            // Core chunks
            for(CoreBlock *pCoreBlock = mHeadCoreBlock.mpNextCoreBlock; pCoreBlock != &mHeadCoreBlock; pCoreBlock = pCoreBlock->mpNextCoreBlock)
            {
                if(nBlockTypeFlags & kBlockTypeCore)
                {
                    if(nPass && (nBlockIndex < nBlockCount)) // Check the index again in case something changed in the meantime.
                        GetBlockInfoForCoreBlock(pCoreBlock, &pSnapshot->mBlockInfo[nBlockIndex]);
                    nBlockIndex++;
                }

                if(nBlockTypeFlags & (kBlockTypeAllocated | kBlockTypeFree)) // If the user wants any chunks at all...
                {
                    const Chunk*       pChunk      = (Chunk *)pCoreBlock->mpCore;
                    const Chunk* const pFenceChunk = GetFenceChunk(pCoreBlock);

                    while(pChunk < pFenceChunk) // Walk all chunks in this core.
                    {
                        const int bIsInUse = GetChunkIsInUse(pChunk);

                        if(bIsInUse)
                        {
                            if(nBlockTypeFlags & kBlockTypeAllocated)
                            {
                                if((nBlockTypeFlags & kBlockTypeInternal) || !GetChunkIsInternal(pChunk))
                                {
                                     if(nPass && (nBlockIndex < nBlockCount))
                                         GetBlockInfoForChunk(pChunk, &pSnapshot->mBlockInfo[nBlockIndex], pCoreBlock->mpCore);
                                     nBlockIndex++;
                                }
                            }
                        }
                        else
                        {
                            if(nBlockTypeFlags & kBlockTypeFree)
                            {
                                if((nBlockTypeFlags & kBlockTypeInternal) || !GetChunkIsInternal(pChunk))
                                {
                                     if(nPass && (nBlockIndex < nBlockCount))
                                         GetBlockInfoForChunk(pChunk, &pSnapshot->mBlockInfo[nBlockIndex], pCoreBlock->mpCore);
                                     nBlockIndex++;
                                }
                            }
                        }

                        if(!bIsInUse && (pChunk == pChunk->mpNextChunk)) // The top chunk points to itself; we would loop forever on it.
                            break;

                        pChunk = GetNextChunk(pChunk);
                    }
                }
            }

            // Memory-mapped chunks, which are always allocated.
            if(nBlockTypeFlags & kBlockTypeAllocated)
            {
                for(const Chunk *pChunk = mHeadMMapChunk.mpNextChunk; pChunk != &mHeadMMapChunk; pChunk = pChunk->mpNextChunk)
                {
                    const Chunk* const pMMappedChunk = GetMMapChunkFromMMapListChunk(pChunk);
                    PPM_ASSERT(this, GetChunkIsMMapped(pMMappedChunk), kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pMMappedChunk, pMMappedChunk); // If this fails, the user probably corrupted the block/heap.

                    if((nBlockTypeFlags & kBlockTypeInternal) || !GetChunkIsInternal(pChunk))
                    {
                        if(nPass && (nBlockIndex < nBlockCount))
                            GetBlockInfoForChunk(pMMappedChunk, &pSnapshot->mBlockInfo[nBlockIndex], (char *)pMMappedChunk - pChunk->mnPriorSize);
                        nBlockIndex++;
                    }
                }
            }

            nBlockCount = nBlockIndex; // Save this for the next time through the loop.

            if(nPass)
            {
                PPM_ASSERT(this, nBlockIndex <= pSnapshot->mnBlockInfoCount, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL); // If this fails, PPMalloc is probably at fault.
                pSnapshot->mnBlockInfoCount = nBlockIndex;
            }
        }
    }
    else // Else the snapshot is an iterator instead of a full copy.
    {
        if(pStorage && (nStorageSize < sizeof(Snapshot))) // If the user supplied memory but it wasn't enough...
        {
            pStorage = NULL;
            PPM_ASSERT(this, nStorageSize >= sizeof(Snapshot), kGAErrorShapshotMemoryExhaustion, kGAErrorText[kGAErrorShapshotMemoryExhaustion], NULL, NULL); // If this fails, the user didn't pass enough space to store the snapshot.
        }

        const size_t nSizeOfSnapshot = sizeof(Snapshot);
        void* const  pData           = pStorage ? pStorage : MallocInternal(nSizeOfSnapshot, kAllocationFlagInternal);

        if(pData)
        {
            if(!pStorage) // If pData was internally allocated...
                SetChunkIsInternal(GetChunkPtrFromDataPtr(pData));

            pSnapshot = new(pData) Snapshot(nSizeOfSnapshot, nBlockTypeFlags);
            pSnapshot->mnSizeOfThis       = nSizeOfSnapshot;
            pSnapshot->mbUserAllocated    = (pStorage != NULL);
            pSnapshot->mbDynamic          = true;
            pSnapshot->mpCurrentCoreBlock = mHeadCoreBlock.mpNextCoreBlock;
            pSnapshot->mpCurrentChunk     = NULL;
            pSnapshot->mpCurrentMChunk    = mHeadMMapChunk.mpNextChunk;
        }
    }

    return pSnapshot;
}


/**
  \brief Frees a snapshot TakeSnapshot allocated (a user-supplied one is left alone).
  \param pContext  The snapshot.
*/
// 0x830C9158
void GeneralAllocator::FreeSnapshot(void *pContext)
{
    Snapshot* const pSnapshot = (Snapshot *)pContext;

    if((pSnapshot->mnMagicNumber == Snapshot::kSnapshotMagicNumber) && !pSnapshot->mbUserAllocated)
        FreeInternal(pSnapshot);
}


#line 2635
/**
  \brief Tells whether an address belongs to the heap.
  \param pAddress     The address.
  \param addressType  kAddressTypeOwned (anywhere in the heap), kAddressTypeAllocated (inside an
                      allocated block), kAddressTypeSpecific (the start of an allocated block).
  \return             pAddress (owned) or the block's data pointer, or NULL.
*/
// 0x830D13D8
const void *GeneralAllocator::ValidateAddress(const void *pAddress, int addressType) const
{
    PPMAutoMutex autoMutex(mpMutex);

    const CoreBlock* const pCoreBlock = FindCoreBlockForAddress(pAddress);

    if(pCoreBlock) // If this address is part of a core block (and thus of some chunk)...
    {
        if(addressType == kAddressTypeOwned)
            return pAddress;

        // There is no way to find the chunk header from an address but to walk the chunks
        // until we cross it.
        const Chunk *pCurrentChunk = (Chunk *)pCoreBlock->mpCore;
        const Chunk *pNextChunk    = GetNextChunk(pCurrentChunk);

        while((pNextChunk < pAddress) && (pNextChunk != pCurrentChunk)) // '!=' stops at the core end fence chunks.
        {
            pCurrentChunk = pNextChunk;
            pNextChunk    = GetNextChunk(pNextChunk);
        }

        if(GetChunkIsInUse(pCurrentChunk) && !GetChunkIsFastBin(pCurrentChunk)) // Fast bin chunks look allocated.
        {
            const void* const pData = GetDataPtrFromChunkPtr(pCurrentChunk);

            if(addressType == kAddressTypeSpecific)
            {
                if(pAddress == pData)
                    return pData;
            }
            else if((pAddress >= pData) && ((Chunk *)pAddress < pNextChunk))
                return pData;
        }
    }

    for(const Chunk *pMMapChunk = mHeadMMapChunk.mpNextChunk; pMMapChunk != &mHeadMMapChunk; pMMapChunk = pMMapChunk->mpNextChunk)
    {
        const Chunk* const pMMappedChunk = GetMMapChunkFromMMapListChunk(pMMapChunk);
        const void*  const pData         = GetDataPtrFromChunkPtr(pMMappedChunk);

        if(addressType == kAddressTypeSpecific)
        {
            if(pAddress == pData)
                return pData;
        }
        else
        {
            const size_type n = GetUsableChunkSize(pMMappedChunk);

            if((pAddress >= pData) && ((const char *)pAddress < (const char *)pData + n))
            {
                if(addressType == kAddressTypeOwned)
                    return pAddress;
                else
                    return pData;
            }
        }
    }

    return NULL;
}


/**
  \brief Tells whether an address is in the high area (above the high fence) of its core block.
  \param pAddress  The address.
  \return          true if it is.
*/
// 0x830C9190
bool GeneralAllocator::IsAddressHigh(const void *pAddress)
{
    for(CoreBlock *pCoreBlock = mHeadCoreBlock.mpNextCoreBlock; pCoreBlock != &mHeadCoreBlock; pCoreBlock = pCoreBlock->mpNextCoreBlock)
    {
        if((pAddress >= (void *)pCoreBlock->mpCore) && // If the address belongs to this core block...
           (pAddress <  (void *)(pCoreBlock->mpCore + pCoreBlock->mnSize)))
        {
            return (pAddress > mpHighFence);
        }
    }

    return false;
}


#line 2759
/**
  \brief Validates the heap (CheckState), unless a validation is already running.
  \param heapValidationLevel  How much to check.
  \return                     true if no error was found.
*/
// 0x830C91E8
bool GeneralAllocator::ValidateHeap(HeapValidationLevel heapValidationLevel)
{
    int nErrorCount = 0;

    if(!mbHeapValidationActive) // Check for recursion.
    {
        mbHeapValidationActive = true;
        nErrorCount += CheckState(heapValidationLevel);
        mbHeapValidationActive = false;
    }

    return (nErrorCount == 0);
}


/**
  \brief Makes the allocator validate the heap every nFrequency allocations and frees.
  \param heapValidationLevel  How much to check (kHeapValidationLevelNone turns it off).
  \param nFrequency           Every how many events (0 means 1).
*/
// 0x830C9250
void GeneralAllocator::SetAutoHeapValidation(HeapValidationLevel heapValidationLevel, unsigned int nFrequency)
{
    mnAutoHeapValidationFrequency  = ((nFrequency > 0) ? nFrequency : 1);
    mAutoHeapValidationLevel       = heapValidationLevel;
    mnAutoHeapValidationEventCount = 0;
}


#line 2790
/**
  \brief Allocates memory (locking the mutex, calling the hook function before and after).
  \param nSize             Bytes to allocate.
  \param nAllocationFlags  AllocationFlags.
  \return                  The memory, or NULL.
*/
// 0x830D15A0
void *GeneralAllocator::Malloc(unsigned int nSize, int nAllocationFlags)
{
    void *pReturnValue;

    if(mpHookFunction)
    {
        const HookInfo hookInfo = { this, true, kHookTypeMalloc, kHookSubTypeMalloc, nSize, NULL, 0, nSize, NULL, 0, nAllocationFlags, NULL, NULL, 0 };
        mpHookFunction(&hookInfo, mpHookFunctionContext);
    }

    {
        PPMAutoMutex autoMutex(mpMutex);
        pReturnValue = MallocInternal(nSize, nAllocationFlags);
    }

    if(mpHookFunction)
    {
        const HookInfo hookInfo = { this, false, kHookTypeMalloc, kHookSubTypeMalloc, nSize, NULL, 0, nSize, NULL, 0, nAllocationFlags, pReturnValue, NULL, 0 };
        mpHookFunction(&hookInfo, mpHookFunctionContext);
    }

    return pReturnValue;
}


#line 2840
/**
  \brief Allocates memory (dlmalloc's algorithm): an exact fit from the fast bins or the small
         bin, then the unsorted bin (which is sorted into the bins on the way), then the best fit
         from the large bins and the bins above, then the top chunk; when that is too small,
         memory-mapped memory, the other area (high/low), new core, and the malloc failure
         function.
  \param nSize             Bytes to allocate.
  \param nAllocationFlags  AllocationFlags.
  \return                  The memory, or NULL.
*/
// 0x830D16D0
void *GeneralAllocator::MallocInternal(unsigned int nSize, int nAllocationFlags)
{
    void*     pData;                    // Resulting data from resulting chunk.
    size_type nRequestedChunkSize;      // Requested chunk size, chunk overhead included.
    Chunk*    pResultChunk;             // Chunk for the returned data.
    size_type nResultChunkSize;         // Size of the result chunk.
    Chunk*    pRemainderChunk;          // Chunk left after a split.
    size_type nRemainderChunkSize;      // Size of the remainder chunk.
    Chunk*    pBin;                     // Bin temp.
    int       nBinIndex;                // Bin index of the request.
    Chunk*    pPrevChunk;               // Temp
    unsigned  nBinBitmapWordIndex;      // Current word index.
    unsigned  nBinBitmapBitIndex;       // Current bit of the mBinBitmap word.
    unsigned  nBinBitmapWordValue;      // Current word of mBinBitmap.
    unsigned  nMallocFailureCount = 0;  // How many times the malloc failure function was called.

    if(mAutoHeapValidationLevel && (++mnAutoHeapValidationEventCount >= mnAutoHeapValidationFrequency))
    {
        ValidateHeap(mAutoHeapValidationLevel);
        mnAutoHeapValidationEventCount = 0;
    }

    nSize += kSizeTypeSize; // This build keeps the next chunk's prior size field out of the user data.
    pData = NULL;

    PPM_ASSERT(this, RequestIsWithinRange(nSize), kGAErrorRequestedSizeTooLarge, kGAErrorText[kGAErrorRequestedSizeTooLarge], NULL, NULL); // If this fails, it is probably the user's fault. The allocation size is too big.

    if(nAllocationFlags & kAllocationFlagMMap)
        return MMapMalloc(nSize);

    MallocInternalTop:
    const int bHigh = (nAllocationFlags & kAllocationFlagHigh);
    nRequestedChunkSize = GetChunkSizeFromDataSize(nSize);

    // Fast bins: exact fits for small low requests.
    if((nRequestedChunkSize <= mnMaxFastBinChunkSize) && !bHigh)
    {
        Chunk** const ppFastBin = mpFastBinArray + GetFastBinIndexFromChunkSize(nRequestedChunkSize);
        pResultChunk = *ppFastBin;

        if(pResultChunk) // The fast bins are singly-linked lists ending with NULL.
        {
            pResultChunk->mnSize &= ~(size_type)(kChunkFlagInternal | kChunkFlagFastBin);
            *ppFastBin = pResultChunk->mpNextChunk;
            pData = GetDataPtrFromChunkPtr(pResultChunk);
            PPM_ASSERT(this, (GetChunkSize(pResultChunk) <= (nSize + 32)) && (GetChunkSize(pResultChunk) > nSize), kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pResultChunk, pResultChunk); // Assert that the chunk was not mis-returned or in the wrong cache.
            return pData;
        }
    }

    if(SizeIsWithinSmallBinRange(nRequestedChunkSize))
    {
        // Small bins hold chunks of one size: take the oldest one.
        nBinIndex    = GetSmallBinIndexFromChunkSize(nRequestedChunkSize);
        pBin         = GetBin(nBinIndex);
        pResultChunk = GetLastChunkInBin(pBin);

        if(pResultChunk != pBin) // If the bin was not empty...
        {
            PPM_ASSERT(this, pResultChunk, kGAErrorUninitializedHeap, kGAErrorText[kGAErrorUninitializedHeap], NULL, NULL); // If this fails, it is probably the user's fault.

            if(ChunkMatchesLowHigh(bHigh, pResultChunk, nRequestedChunkSize))
            {
                SetChunkInUseOffset(pResultChunk, (int)nRequestedChunkSize); // A chunk is marked used in the next chunk's 'prev in use' flag.
                UnlinkChunk(pResultChunk);
                pData = GetDataPtrFromChunkPtr(pResultChunk);
                PPM_ASSERT(this, (GetChunkSize(pResultChunk) <= (nSize + 32)) && (GetChunkSize(pResultChunk) > nSize), kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pResultChunk, pResultChunk);
                return pData;
            }
        }
    }
    else
    {
        nBinIndex = GetLargeBinIndexFromChunkSize(nRequestedChunkSize);

        if(GetFastBinChunksExist()) // Consolidate the fast bins before a large request, against fragmentation.
            ClearFastBins();
    }

    Chunk* const pUnsortedBin = GetUnsortedBin();

    for(;;)
    {
        // Go through the unsorted bin, oldest first: use an exact fit or split the last
        // remainder, and put every other chunk into its bin.
        while((pResultChunk = pUnsortedBin->mpPrevChunk) != pUnsortedBin)
        {
            nResultChunkSize = GetChunkSize(pResultChunk);
            pPrevChunk       = pResultChunk->mpPrevChunk;

            const bool bFlagsMatch = ChunkMatchesLowHigh(bHigh, pResultChunk, nResultChunkSize);

            if(SizeIsWithinSmallBinRange(nRequestedChunkSize) &&
                (pResultChunk == mpLastRemainderChunk) &&
                (pPrevChunk == pUnsortedBin) &&
                (nResultChunkSize > (nRequestedChunkSize + kMinAllocSize)) &&
                bFlagsMatch) // If a small request can be split from the last remainder (locality for runs of small allocations)...
            {
                nRemainderChunkSize = nResultChunkSize - nRequestedChunkSize;
                pRemainderChunk     = GetChunkAtOffset(pResultChunk, (int)nRequestedChunkSize);

                pUnsortedBin->mpPrevChunk = pUnsortedBin->mpNextChunk = pRemainderChunk;
                mpLastRemainderChunk = pRemainderChunk;
                pRemainderChunk->mpPrevChunk = pRemainderChunk->mpNextChunk = pUnsortedBin;

                SetChunkSize(pResultChunk, nRequestedChunkSize | kChunkFlagPrevInUse);
                SetNextChunkPrevSize(pResultChunk, nRequestedChunkSize);
                SetChunkSize(pRemainderChunk, nRemainderChunkSize | kChunkFlagPrevInUse);
                SetNextChunkPrevSize(pRemainderChunk, nRemainderChunkSize);

                pData = GetDataPtrFromChunkPtr(pResultChunk);
                PPM_ASSERT(this, (GetChunkSize(pResultChunk) <= (nSize + 32)) && (GetChunkSize(pResultChunk) > nSize), kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pResultChunk, pResultChunk);
                return pData;
            }

            // Remove it from the unsorted bin.
            pUnsortedBin->mpPrevChunk = pPrevChunk;
            pPrevChunk->mpNextChunk   = pUnsortedBin;

            if((nResultChunkSize == nRequestedChunkSize) && bFlagsMatch)
            {
                SetChunkInUseOffset(pResultChunk, (int)nResultChunkSize);
                pData = GetDataPtrFromChunkPtr(pResultChunk);
                PPM_ASSERT(this, (GetChunkSize(pResultChunk) <= (nSize + 32)) && (GetChunkSize(pResultChunk) > nSize), kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pResultChunk, pResultChunk);
                return pData;
            }

            // Place it in its bin: small bins at the front; large bins are kept sorted, largest first.
            int    nChunkBinIndex;
            Chunk *pBack;
            Chunk *pForward;

            if(SizeIsWithinSmallBinRange(nResultChunkSize))
            {
                nChunkBinIndex = GetSmallBinIndexFromChunkSize(nResultChunkSize);
                pBack          = GetBin(nChunkBinIndex);
                pForward       = pBack->mpNextChunk;
            }
            else
            {
                nChunkBinIndex = GetLargeBinIndexFromChunkSize(nResultChunkSize);
                pBack          = GetBin(nChunkBinIndex);
                pForward       = pBack->mpNextChunk;

                if(pForward != pBack) // If the bin is not empty...
                {
                    if(nResultChunkSize < pBack->mpPrevChunk->mnSize) // Smaller than the smallest: it goes last.
                    {
                        pForward = pBack;
                        pBack    = pBack->mpPrevChunk;
                    }
                    else
                    {
                        while(nResultChunkSize < GetChunkSize(pForward))
                            pForward = pForward->mpNextChunk;
                        pBack = pForward->mpPrevChunk;
                    }
                }
            }

            MarkBinBitmapBit(nChunkBinIndex);
            pResultChunk->mpPrevChunk = pBack;
            pResultChunk->mpNextChunk = pForward;
            pForward->mpPrevChunk     = pResultChunk;
            pBack->mpNextChunk        = pResultChunk;
        }

        if(!SizeIsWithinSmallBinRange(nRequestedChunkSize))
        {
            // The request's large bin, smallest chunk first: take the first one that fits.
            pBin = GetBin(nBinIndex);

            for(pResultChunk = GetLastChunkInBin(pBin); pResultChunk != pBin; pResultChunk = pResultChunk->mpPrevChunk)
            {
                nResultChunkSize = GetChunkSize(pResultChunk);

                if((nResultChunkSize >= nRequestedChunkSize) && ChunkMatchesLowHigh(bHigh, pResultChunk, nResultChunkSize))
                {
                    nRemainderChunkSize = nResultChunkSize - nRequestedChunkSize;
                    UnlinkChunk(pResultChunk);

                    if(nRemainderChunkSize < kMinChunkSize) // Too small to split: the whole chunk is used.
                    {
                        SetChunkInUseOffset(pResultChunk, (int)nResultChunkSize);
                        pData = GetDataPtrFromChunkPtr(pResultChunk);
                        PPM_ASSERT(this, (GetChunkSize(pResultChunk) <= (nSize + 32)) && (GetChunkSize(pResultChunk) > nSize), kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pResultChunk, pResultChunk);
                        return pData;
                    }
                    else // Split, and put the remainder in the unsorted bin.
                    {
                        pRemainderChunk = GetChunkAtOffset(pResultChunk, (int)nRequestedChunkSize);
                        pUnsortedBin->mpPrevChunk = pUnsortedBin->mpNextChunk = pRemainderChunk;
                        pRemainderChunk->mpPrevChunk = pRemainderChunk->mpNextChunk = pUnsortedBin;
                        SetChunkSize(pResultChunk, nRequestedChunkSize | kChunkFlagPrevInUse);
                        SetNextChunkPrevSize(pResultChunk, nRequestedChunkSize);
                        SetChunkSize(pRemainderChunk, nRemainderChunkSize | kChunkFlagPrevInUse);
                        SetNextChunkPrevSize(pRemainderChunk, nRemainderChunkSize);

                        pData = GetDataPtrFromChunkPtr(pResultChunk);
                        PPM_ASSERT(this, (GetChunkSize(pResultChunk) <= (nSize + 32)) && (GetChunkSize(pResultChunk) > nSize), kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pResultChunk, pResultChunk);
                        return pData;
                    }
                }
            }
        }

        // The bins above the request's, found with the bin bitmap: any chunk in them is large enough.
        nBinIndex++;
        pBin = GetBin(nBinIndex);
        nBinBitmapWordIndex = (unsigned)GetBinBitmapWordFromBinIndex(nBinIndex);
        nBinBitmapWordValue = mBinBitmap[nBinBitmapWordIndex];
        nBinBitmapBitIndex  = (unsigned)GetBinBitmapBitFromBinIndex(nBinIndex);

        for(;;)
        {
            if((nBinBitmapBitIndex > nBinBitmapWordValue) || (nBinBitmapBitIndex == 0)) // If there are no more bits set in this word...
            {
                do
                {
                    if(++nBinBitmapWordIndex >= kBinBitmapWordCount) // If we are completely out of bins...
                        goto UseTopChunk;
                } while((nBinBitmapWordValue = mBinBitmap[nBinBitmapWordIndex]) == 0);

                pBin = GetBin((int)(nBinBitmapWordIndex << kBinBitmapShift)); // Go to the bin found directly above.
                nBinBitmapBitIndex = 1;
            }

            while((nBinBitmapBitIndex & nBinBitmapWordValue) == 0)
            {
                pBin = GetNextBin(pBin);
                nBinBitmapBitIndex <<= 1;
                PPM_ASSERT(this, nBinBitmapBitIndex != 0, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL); // If this fails, PPMalloc is probably at fault, though a rare kind of heap corruption could cause this.
            }

            pResultChunk = GetLastChunkInBin(pBin);

            if(pResultChunk == pBin) // If the bin is empty, clear the bin bitmap bit (bits are cleared lazily).
            {
                mBinBitmap[nBinBitmapWordIndex] = (nBinBitmapWordValue &= ~nBinBitmapBitIndex);
                pBin = GetNextBin(pBin);
                nBinBitmapBitIndex <<= 1;
            }
            else
            {
                nResultChunkSize = GetChunkSize(pResultChunk);

                while((pResultChunk != pBin) && !ChunkMatchesLowHigh(bHigh, pResultChunk, nResultChunkSize))
                {
                    pResultChunk     = pResultChunk->mpPrevChunk;
                    nResultChunkSize = GetChunkSize(pResultChunk);
                }

                if(pResultChunk == pBin) // If this bin couldn't service the request, move on (without clearing its bit).
                {
                    pBin = GetNextBin(pBin);
                    nBinBitmapBitIndex <<= 1;
                }
                else
                {
                    UnlinkChunk(pResultChunk);
                    PPM_ASSERT(this, nResultChunkSize >= nRequestedChunkSize, kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pResultChunk, pResultChunk); // If this fails, the user probably corrupted the heap.
                    nRemainderChunkSize = nResultChunkSize - nRequestedChunkSize;

                    if(nRemainderChunkSize < kMinChunkSize) // Too small to split: the whole chunk is used.
                    {
                        SetChunkInUseOffset(pResultChunk, (int)nResultChunkSize);
                        pData = GetDataPtrFromChunkPtr(pResultChunk);
                        PPM_ASSERT(this, (GetChunkSize(pResultChunk) <= (nSize + 32)) && (GetChunkSize(pResultChunk) > nSize), kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pResultChunk, pResultChunk);
                        return pData;
                    }
                    else // Split, and put the remainder in the unsorted bin.
                    {
                        pRemainderChunk = GetChunkAtOffset(pResultChunk, (int)nRequestedChunkSize);
                        pUnsortedBin->mpPrevChunk = pUnsortedBin->mpNextChunk = pRemainderChunk;
                        pRemainderChunk->mpPrevChunk = pRemainderChunk->mpNextChunk = pUnsortedBin;

                        if(SizeIsWithinSmallBinRange(nRequestedChunkSize)) // Advertise the remainder of a small request.
                            mpLastRemainderChunk = pRemainderChunk;

                        SetChunkSize(pResultChunk, nRequestedChunkSize | kChunkFlagPrevInUse);
                        SetNextChunkPrevSize(pResultChunk, nRequestedChunkSize);
                        SetChunkSize(pRemainderChunk, nRemainderChunkSize | kChunkFlagPrevInUse);
                        SetNextChunkPrevSize(pRemainderChunk, nRemainderChunkSize);

                        pData = GetDataPtrFromChunkPtr(pResultChunk);
                        PPM_ASSERT(this, (GetChunkSize(pResultChunk) <= (nSize + 32)) && (GetChunkSize(pResultChunk) > nSize), kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pResultChunk, pResultChunk);
                        return pData;
                    }
                }
            }
        }

        UseTopChunk: // The above checks failed, so use the top-most chunk.
        pResultChunk     = mpTopChunk;
        nResultChunkSize = GetChunkSize(mpTopChunk);

        if(nResultChunkSize >= (nRequestedChunkSize + kMinAllocSize)) // If the top chunk has enough for the requested allocation...
        {
            if(mpHighFence && bHigh) // If high (permanent) memory is requested, take it from the top chunk's end.
            {
                pRemainderChunk = mpTopChunk;
                pResultChunk    = (Chunk *)(((size_t)pRemainderChunk + nResultChunkSize) - nRequestedChunkSize);

                if(PPM_IsAligned(pResultChunk, kMinAlignment))
                    nRemainderChunkSize = nResultChunkSize - nRequestedChunkSize;
                else
                {
                    pResultChunk        = (Chunk *)((size_t)pResultChunk & ~(size_t)kMinAlignmentMask); // Align downward.
                    nRemainderChunkSize = (size_type)((char *)pResultChunk - (char *)pRemainderChunk);
                    nRequestedChunkSize = nResultChunkSize - nRemainderChunkSize;
                }

                PPM_ASSERT(this, ((char*)pRemainderChunk + kMinChunkSize) <= (char*)pResultChunk, kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pRemainderChunk, pRemainderChunk); // Assert that this was possible without screwing up the lower chunk.

                SetChunkSize(pResultChunk, nRequestedChunkSize); // kChunkFlagPrevInUse is off: the remainder below stays free.

                Chunk* const pNextChunk1 = GetChunkAtOffset(pResultChunk, (int)nRequestedChunkSize); // The top fencepost, or a high chunk allocated earlier.
                pNextChunk1->mnPriorSize = nRequestedChunkSize;
                pNextChunk1->mnSize     |= kChunkFlagPrevInUse;
            }
            else
            {
                nRemainderChunkSize = nResultChunkSize - nRequestedChunkSize;
                SetChunkSize(pResultChunk, nRequestedChunkSize | kChunkFlagPrevInUse);
                SetNextChunkPrevSize(pResultChunk, nRequestedChunkSize);
                pRemainderChunk = GetChunkAtOffset(pResultChunk, (int)nRequestedChunkSize);
                SetChunkSize(pRemainderChunk, nRemainderChunkSize | kChunkFlagPrevInUse);
            }

            mpTopChunk = pRemainderChunk;
            AdjustTopChunk(mpTopChunk, nRemainderChunkSize); // This sets its size, puts it in a standalone self-list, etc.

            pData = GetDataPtrFromChunkPtr(pResultChunk);
            PPM_ASSERT(this, (GetChunkSize(pResultChunk) <= (nSize + 32)) && (GetChunkSize(pResultChunk) > nSize), kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pResultChunk, pResultChunk);
            return pData;
        }
        else if(GetFastBinChunksExist()) // Consolidate the fast bins and try the bins again.
        {
            PPM_ASSERT(this, SizeIsWithinSmallBinRange(nRequestedChunkSize), kGAErrorCorruptedHeap, kGAErrorText[kGAErrorCorruptedHeap], NULL, NULL); // Large requests cleared them above.
            ClearFastBins();
            nBinIndex = GetSmallBinIndexFromChunkSize(nRequestedChunkSize); // Restore the original bin index.
        }
        else
        {
            if(mbSystemAllocEnabled && (nRequestedChunkSize >= mnMMapThreshold) && (mnMMapCount < mnMMapMaxAllowed))
            {
                pData = MMapMalloc(nSize);
                if(pData)
                    return pData;
            }

            if(mpHighFence && !(nAllocationFlags & kAllocationFlagRetry)) // If we haven't tried the other area (high or low) yet...
            {
                nAllocationFlags |= kAllocationFlagRetry;

                // The direct (non-virtual) call; nSize already has its kSizeTypeSize.
                if(bHigh)
                    return GeneralAllocator::MallocInternal(nSize, nAllocationFlags & ~(kAllocationFlagHigh | kAllocationFlagEndFit));
                else
                    return GeneralAllocator::MallocInternal(nSize, nAllocationFlags | kAllocationFlagHigh);
            }

            if(mbSystemAllocEnabled)
            {
                pResultChunk = ExtendCoreInternal(nRequestedChunkSize);

                if(pResultChunk)
                {
                    SetChunkIsInUse(pResultChunk);
                    pData = GetDataPtrFromChunkPtr(pResultChunk);
                    PPM_ASSERT(this, (GetChunkSize(pResultChunk) <= (nSize + 32)) && (GetChunkSize(pResultChunk) > nSize), kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pResultChunk, pResultChunk);
                }
            }

            break; // Out of the 'for' loop, whether or not the system allocation succeeded.
        }
    }

    if(!pData)
    {
        if(mpMallocFailureFunction && (++nMallocFailureCount < mnMaxMallocFailureCount))
        {
            // Release the mutex completely while the failure function runs (it may free memory
            // from other threads), then take it as often as before.
            const int nLockCount = PPMMutexGetLockCount(mpMutex);

            for(int i = 0; i < nLockCount; i++)
                PPMMutexUnlock(mpMutex);

            const bool bResult = mpMallocFailureFunction(this, nSize, nSize + (4 * kMinChunkSize), mpMallocFailureFunctionContext);

            for(int i = 0; i < nLockCount; i++)
                PPMMutexLock(mpMutex);

            if(bResult)
                goto MallocInternalTop; // Try again.
        }
    }

    PPM_ASSERT(this, !pData || ((GetChunkSize(pResultChunk) <= (nSize + 32)) && (GetChunkSize(pResultChunk) > nSize)), kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pResultChunk, pResultChunk); // If this fails, the user probably corrupted the heap.
    return pData;
}


#line 3484
/**
  \brief Frees memory (locking the mutex, calling the hook function before and after).
  \param pData  The memory, or NULL.
*/
// 0x830D25E8
void GeneralAllocator::Free(void *pData)
{
    if(mpHookFunction)
    {
        const HookInfo hookInfo = { this, true, kHookTypeFree, kHookSubTypeNone, 0, pData, 0, 0, NULL, 0, 0, NULL, NULL, 0 };
        mpHookFunction(&hookInfo, mpHookFunctionContext);
    }

    {
        PPMAutoMutex autoMutex(mpMutex);
        FreeInternal(pData);
    }

    if(mpHookFunction)
    {
        const HookInfo hookInfo = { this, false, kHookTypeFree, kHookSubTypeNone, 0, pData, 0, 0, NULL, 0, 0, NULL, NULL, 0 };
        mpHookFunction(&hookInfo, mpHookFunctionContext);
    }
}


#line 3528
/**
  \brief Frees memory: small chunks go to the fast bins as they are; others are coalesced with
         free neighbours and put in the unsorted bin (or merged into the top chunk, which may
         trim the core); memory-mapped chunks are unmapped.
  \param pData  The memory, or NULL.
*/
// 0x830D2708
void GeneralAllocator::FreeInternal(void *pData)
{
    if(pData)
    {
        Chunk*      pChunk;                // Chunk to be freed.
        size_type   nChunkSize;            // Size of chunk to be freed.
        Chunk*      pNextChunkContig;      // Next contiguous chunk.
        size_type   nNextChunkSizeContig;  // Next contiguous chunk size.
        size_type   nPrevChunkSizeContig;  // Size of previous contiguous chunk.

        // (sizeof(this) is the pointer's size: only the allocator's first bytes are checked.)
#line 3548
        PPM_ASSERT(this, (((char*)pData <= (char*)this) || ((char*)pData >= ((char*)this + sizeof(this)))), kGAErrorChunkOutsideHeap, kGAErrorText[kGAErrorChunkOutsideHeap], pData, pData); // If this fails, it is the user's fault.

        if(mAutoHeapValidationLevel && (++mnAutoHeapValidationEventCount >= mnAutoHeapValidationFrequency))
        {
            ValidateHeap(mAutoHeapValidationLevel);
            mnAutoHeapValidationEventCount = 0;
        }

        pChunk     = GetChunkPtrFromDataPtr(pData);
        nChunkSize = GetChunkSize(pChunk);

        if((nChunkSize <= mnMaxFastBinChunkSize) && ChunkMatchesLowHigh(kAllocationFlagLow, pChunk, nChunkSize)) // High chunks don't go into the fast bins.
        {
            SetFastBinChunksExist(true);

            Chunk** const ppFastBin = mpFastBinArray + GetFastBinIndexFromChunkSize(nChunkSize);

            // Fast bin chunks are marked internal: they look allocated but belong to the allocator's cache.
            pChunk->mpNextChunk = *ppFastBin;
            pChunk->mnSize |= (kChunkFlagInternal | kChunkFlagFastBin);
            *ppFastBin = pChunk;
        }
        else if(!GetChunkIsMMapped(pChunk)) // Consolidate other non-mmapped chunks as they arrive.
        {
            pNextChunkContig     = GetChunkAtOffset(pChunk, (int)nChunkSize);
            nNextChunkSizeContig = GetChunkSize(pNextChunkContig);
            PPM_ASSERT(this, nNextChunkSizeContig > 0, kGAErrorCorruptedHeap, kGAErrorText[kGAErrorCorruptedHeap], NULL, NULL); // If this fails, the user probably corrupted the heap.

            if(!GetPrevChunkIsInUse(pChunk)) // Coalesce with the previous contiguous chunk.
            {
                nPrevChunkSizeContig = pChunk->mnPriorSize;
                nChunkSize += nPrevChunkSizeContig;
                pChunk = GetChunkAtOffset(pChunk, -(int)nPrevChunkSizeContig);
                SetChunkSize(pChunk, nChunkSize | kChunkFlagPrevInUse);
                pNextChunkContig->mnPriorSize = nChunkSize;
                UnlinkChunk(pChunk); // Remove the chunk from whatever list it is in (the top chunk lists itself).
            }

            if(GetChunkInUseOffset(pNextChunkContig, (int)nNextChunkSizeContig)) // If the next contiguous chunk is in use...
            {
                pNextChunkContig->mnPriorSize = nChunkSize;
                ClearChunkInUseOffset(pNextChunkContig, 0); // Clear its 'prev in use' flag (which refers to us).
            }
            else // Coalesce with the next contiguous chunk.
            {
                nChunkSize += nNextChunkSizeContig;
                UnlinkChunk(pNextChunkContig);
                SetChunkSize(pChunk, nChunkSize | kChunkFlagPrevInUse);
                SetNextChunkPrevSize(pChunk, nChunkSize);
            }

            if((pChunk != mpTopChunk) && (pNextChunkContig != mpTopChunk)) // If the top chunk wasn't affected by any coalescing above...
            {
                Chunk* const pUnsortedBinHeadChunk = GetUnsortedBin();
                LinkChunk(pChunk, pUnsortedBinHeadChunk, pUnsortedBinHeadChunk->mpNextChunk);
            }
            else // The freed chunk coalesced with the top chunk.
            {
                mpTopChunk = pChunk;
                AdjustTopChunk(mpTopChunk, nChunkSize);
            }

            if(nChunkSize >= kFastBinConsolidationThreshold) // A large free chunk at the top of its core may be trimmed.
            {
                if(GetChunkIsFenceChunk(GetChunkAtOffset(pChunk, (int)nChunkSize)) && (nChunkSize >= mnTrimThreshold))
                    TrimCore(mnTopPad);
            }
        }
        else // Else the chunk is a memory-mapped chunk.
        {
            char* const pMMapMemory = (char *)pChunk - pChunk->mnPriorSize;
            PPM_ASSERT(this, PPM_IsAligned(pMMapMemory, mnPageSize), kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pChunk, pChunk); // If this fails, the user probably corrupted the block/heap.

            const size_type nMMapMemorySize = pChunk->mnPriorSize + nChunkSize + kMinChunkSize;
            Chunk* const pFenceChunk = GetChunkAtOffset(pChunk, (int)nChunkSize);
            PPM_ASSERT(this, PPM_IsAligned((char*)pFenceChunk + kMinChunkSize, mnPageSize), kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pChunk, pChunk); // If this fails, the user probably corrupted the heap.

            UnlinkChunk(pFenceChunk); // Remove the chunk from the mHeadMMapChunk list.

            PPM_ASSERT(this, mnMMapMallocTotal >= nMMapMemorySize, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL); // If this fails, PPMalloc is probably at fault.
            mnMMapMallocTotal -= nMMapMemorySize;
            PPM_ASSERT(this, mnMMapCount > 0, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL); // If this fails, PPMalloc is probably at fault.
            mnMMapCount--;

            MMapFreeInternal(pMMapMemory, nMMapMemorySize);
        }
    }
}


#line 3715
/**
  \brief Allocates aligned memory (locking the mutex, calling the hook function before and after).
  \param nSize             Bytes to allocate.
  \param nAlignment        The alignment (a power of two, or 0).
  \param nAlignmentOffset  Offset into the block that gets the alignment.
  \param nAllocationFlags  AllocationFlags.
  \return                  The memory, or NULL.
*/
// 0x830D2B88
void *GeneralAllocator::MallocAligned(unsigned int nSize, unsigned int nAlignment, unsigned int nAlignmentOffset, int nAllocationFlags)
{
    void *pReturnValue;

    if(mpHookFunction)
    {
        const HookInfo hookInfo = { this, true, kHookTypeMalloc, kHookSubTypeMallocAligned, nSize, NULL, 0, nSize, NULL, nAlignment, nAllocationFlags, NULL, NULL, nAlignmentOffset };
        mpHookFunction(&hookInfo, mpHookFunctionContext);
    }

    {
        PPMAutoMutex autoMutex(mpMutex);
        pReturnValue = MallocAlignedInternal(nSize, nAlignment, nAlignmentOffset, nAllocationFlags);
    }

    if(mpHookFunction)
    {
        const HookInfo hookInfo = { this, false, kHookTypeMalloc, kHookSubTypeMallocAligned, nSize, NULL, 0, nSize, NULL, nAlignment, nAllocationFlags, pReturnValue, NULL, nAlignmentOffset };
        mpHookFunction(&hookInfo, mpHookFunctionContext);
    }

    return pReturnValue;
}


/**
  \brief Allocates aligned memory: with kAllocationFlagBestFit an already aligned free chunk of
         the exact size is taken when there is one; otherwise a larger chunk is allocated and
         the space before and after the aligned block is freed again.
  \param nSize             Bytes to allocate.
  \param nAlignment        The alignment (a power of two, or 0).
  \param nAlignmentOffset  Offset into the block that gets the alignment (a multiple of kMinAlignment).
  \param nAllocationFlags  AllocationFlags.
  \return                  The memory, or NULL.
*/
// 0x830D2CD0
void *GeneralAllocator::MallocAlignedInternal(unsigned int nSize, unsigned int nAlignment, unsigned int nAlignmentOffset, int nAllocationFlags)
{
    void*     pMallocValue;        // The unaligned return value from MallocInternal.
    void*     pReturnValue;        // The returned memory, may be same as pMallocValue.
    Chunk*    pChunk;              // Chunk for allocated memory.
    Chunk*    pReturnChunk;        // Chunk to return.
    size_type nNewChunkSize;       // Size of chunk to return.
    size_type nLeadingSize;        // Space before the alignment point.
    Chunk*    pRemainderChunk;
    size_type nRemainderChunkSize;

#line 3773
    PPM_ASSERT(this, (nAlignment == 0) || PPM_IsPowerOf2(nAlignment), kGAErrorRequestedAlignmentInvalid, kGAErrorText[kGAErrorRequestedAlignmentInvalid], NULL, NULL); // Alignments must be a power of 2. If this fails, it is the user's fault.
    PPM_ASSERT(this, nAlignment <= (1024 * 1024), kGAErrorRequestedAlignmentInvalid, kGAErrorText[kGAErrorRequestedAlignmentInvalid], NULL, NULL); // Some arbitrarily high limit. If this fails, it is the user's fault.

    if((nAlignment <= kMinAlignment) && (nAlignmentOffset == 0)) // Every chunk has the minimum alignment.
    {
        pReturnValue = MallocInternal(nSize, nAllocationFlags);
        PPM_ASSERT(this, (nAlignment == 0) || PPM_IsAligned((char*)pReturnValue + nAlignmentOffset, nAlignment), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL); // If this fails, PPMalloc is at fault.
        return pReturnValue;
    }

    if(nAlignment < kMinAllocSize)
        nAlignment = kMinAllocSize;

    if(nAlignment & (nAlignment - 1)) // Round up to a power of two.
    {
        nAlignment--;
        nAlignment |= (nAlignment >> 1);
        nAlignment |= (nAlignment >> 2);
        nAlignment |= (nAlignment >> 4);
        nAlignment |= (nAlignment >> 8);
        nAlignment |= (nAlignment >> 16);
        nAlignment++;
    }

#line 3801
    PPM_ASSERT(this, PPM_IsPowerOf2(nAlignment), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL); // If this fails, PPMalloc is at fault.

    // nAlignmentOffset must be a multiple of kMinAlignment; round it up otherwise.
    PPM_ASSERT(this, (nAlignmentOffset % kMinAlignment) == 0, kGAErrorRequestedAlignmentInvalid, kGAErrorText[kGAErrorRequestedAlignmentInvalid], NULL, NULL); // If this fails, the user is at fault.
    if(nAlignmentOffset % kMinAlignment)
        nAlignmentOffset = PPM_AlignUp(nAlignmentOffset, kMinAlignment);

    const size_type nChunkSize = GetChunkSizeFromDataSize(nSize);

    if(nAllocationFlags & kAllocationFlagBestFit)
    {
        // Look for a free chunk of exactly this size that is already aligned: in the unsorted
        // bin, then in the size's bin. (This version indexes mpBinArray with the bin index
        // itself, which is not where that bin's list is.)
        Chunk* const pUnsortedBin = GetUnsortedBin();

        for(pChunk = pUnsortedBin->mpNextChunk; pChunk != pUnsortedBin; pChunk = pChunk->mpNextChunk)
        {
            if((GetChunkSize(pChunk) == nChunkSize) && ((nAlignment == 0) || PPM_IsAligned((char*)GetDataPtrFromChunkPtr(pChunk) + nAlignmentOffset, nAlignment)))
                goto FoundChunk;
        }

        {
            const Chunk* const pBin = mpBinArray[GetBinIndexFromChunkSize(nChunkSize)];

            for(pChunk = pBin->mpNextChunk; pChunk != pBin; pChunk = pChunk->mpNextChunk)
            {
                if((GetChunkSize(pChunk) == nChunkSize) && ((nAlignment == 0) || PPM_IsAligned((char*)GetDataPtrFromChunkPtr(pChunk) + nAlignmentOffset, nAlignment)))
                    goto FoundChunk;
            }
        }

        goto AllocateChunk;

        FoundChunk:
        SetChunkInUseOffset(pChunk, (int)nChunkSize);
        UnlinkChunk(pChunk);
        return GetDataPtrFromChunkPtr(pChunk);
    }

    AllocateChunk:
    // Allocate enough extra space to align the result within the chunk and split off the rest.
    pMallocValue = MallocInternal(nChunkSize + nAlignment + nAlignmentOffset + kMinAllocSize, nAllocationFlags);

    if(!pMallocValue)
        return NULL;

    pChunk = GetChunkPtrFromDataPtr(pMallocValue);
    PPM_ASSERT(this, GetChunkSize(pChunk) >= (nChunkSize + nAlignment + nAlignmentOffset + kMinAllocSize), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL); // If this fails, PPMalloc is at fault.

    if(((size_t)pMallocValue + nAlignmentOffset) % nAlignment) // If the returned value isn't already aligned as required...
    {
        void* const pAlignedAddress = (void *)((intptr_t)((char*)pMallocValue + nAlignmentOffset + (nAlignment - 1)) & (-(intptr_t)nAlignment));
        char*       pAlignedChunk   = (char *)GetChunkPtrFromDataPtr(pAlignedAddress) - nAlignmentOffset;

        if((size_t)(pAlignedChunk - (char*)pChunk) < kMinAllocSize) // The leading part must be a chunk of its own.
            pAlignedChunk += nAlignment; // We allocated enough space above for this.

        pReturnChunk  = (Chunk *)pAlignedChunk;
        nLeadingSize  = (size_type)(pAlignedChunk - (char*)pChunk);
        nNewChunkSize = GetChunkSize(pChunk) - nLeadingSize;

        if(GetChunkIsMMapped(pChunk)) // A mapped chunk just starts later (its mnPriorSize says where the mapping starts).
        {
            SetChunkSize(pReturnChunk, nNewChunkSize | kChunkFlagMMapped);
            pReturnChunk->mnPriorSize = pChunk->mnPriorSize + nLeadingSize;
            SetNextChunkPrevSize(pReturnChunk, nNewChunkSize); // Fix up mnPriorSize of the link chunk at the end of the mapping.
            pReturnValue = GetDataPtrFromChunkPtr(pReturnChunk);
            PPM_ASSERT(this, PPM_IsAligned((char*)pReturnValue + nAlignmentOffset, nAlignment), kGAErrorInternal, kGAErrorText[kGAErrorInternal], pReturnChunk, pReturnChunk); // If this fails, PPMalloc is probably at fault.
            return pReturnValue;
        }
        else // Free the leading part.
        {
            SetChunkSize(pReturnChunk, nNewChunkSize | kChunkFlagPrevInUse); // Prev in use because pChunk is freed below.
            SetNextChunkPrevSize(pReturnChunk, nNewChunkSize);
            SetChunkInUseOffset(pReturnChunk, (int)nNewChunkSize);
            SetChunkSizePreserveFlags(pChunk, nLeadingSize);
            pReturnChunk->mnPriorSize = nLeadingSize;

            const HeapValidationLevel hvlSaved(mAutoHeapValidationLevel);
            mAutoHeapValidationLevel = kHeapValidationLevelNone; // Temporarily disable heap validation while in the middle of an operation.
            FreeInternal(GetDataPtrFromChunkPtr(pChunk));
            mAutoHeapValidationLevel = hvlSaved;

            pChunk = pReturnChunk;
            PPM_ASSERT(this, (nNewChunkSize >= nChunkSize) && (((size_t)GetDataPtrFromChunkPtr(pChunk) + nAlignmentOffset) % nAlignment) == 0, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL); // If this fails, PPMalloc is probably at fault.
        }
    }

    if(!GetChunkIsMMapped(pChunk)) // Free the trailing part, if it is big enough.
    {
        nNewChunkSize = GetChunkSize(pChunk);

        if(nNewChunkSize > (nChunkSize + kMinAllocSize)) // If the chunk can be split...
        {
            nRemainderChunkSize = nNewChunkSize - nChunkSize;
            pRemainderChunk = GetChunkAtOffset(pChunk, (int)nChunkSize);
            SetChunkSize(pRemainderChunk, nRemainderChunkSize | kChunkFlagPrevInUse);
            SetNextChunkPrevSize(pRemainderChunk, nRemainderChunkSize);
            pRemainderChunk->mnPriorSize = nChunkSize;
            SetChunkSizePreserveFlags(pChunk, nChunkSize);

            Chunk* const pNextChunk = (Chunk *)((size_t)pRemainderChunk + nRemainderChunkSize);

            if(GetChunkIsInUse(pNextChunk))
            {
                const HeapValidationLevel hvlSaved(mAutoHeapValidationLevel);
                mAutoHeapValidationLevel = kHeapValidationLevelNone;
                FreeInternal(GetDataPtrFromChunkPtr(pRemainderChunk));
                mAutoHeapValidationLevel = hvlSaved;
            }
            else // Else coalesce the remainder with the free chunk after it.
            {
                const size_type nNextChunkSize = GetChunkSize(pNextChunk);
                UnlinkChunk(pNextChunk);
                nRemainderChunkSize += nNextChunkSize;
                SetChunkSize(pRemainderChunk, nRemainderChunkSize | kChunkFlagPrevInUse);
                SetNextChunkPrevSize(pRemainderChunk, nRemainderChunkSize);

                if((pRemainderChunk != mpTopChunk) && (pNextChunk != mpTopChunk)) // If the top chunk wasn't affected...
                {
                    Chunk* const pUnsortedBinHeadChunk = GetUnsortedBin();
                    LinkChunk(pRemainderChunk, pUnsortedBinHeadChunk, pUnsortedBinHeadChunk->mpNextChunk);
                }
                else // Else the remainder coalesced with the top chunk.
                {
                    mpTopChunk = pRemainderChunk;
                    AdjustTopChunk(mpTopChunk, nRemainderChunkSize);
                }
            }
        }
    }

    pReturnValue = GetDataPtrFromChunkPtr(pChunk);
    PPM_ASSERT(this, PPM_IsAligned((char*)pReturnValue + nAlignmentOffset, nAlignment), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL); // If this fails, PPMalloc is at fault.
    return pReturnValue;
}


#line 4005
/**
  \brief Resizes memory (locking the mutex, calling the hook function before and after).
  \param pData             The memory, or NULL.
  \param nNewSize          The new size.
  \param nAllocationFlags  AllocationFlags.
  \return                  The memory (possibly moved), or NULL.
*/
// 0x830D3450
void *GeneralAllocator::Realloc(void *pData, unsigned int nNewSize, int nAllocationFlags)
{
    void *pReturnValue;

    if(mpHookFunction)
    {
        const HookInfo hookInfo = { this, true, kHookTypeMalloc, kHookSubTypeRealloc, nNewSize, pData, 0, nNewSize, NULL, 0, nAllocationFlags, NULL, NULL, 0 };
        mpHookFunction(&hookInfo, mpHookFunctionContext);
    }

    {
        PPMAutoMutex autoMutex(mpMutex);
        pReturnValue = ReallocInternal(pData, nNewSize, nAllocationFlags);
    }

    if(mpHookFunction)
    {
        const HookInfo hookInfo = { this, false, kHookTypeMalloc, kHookSubTypeRealloc, nNewSize, pData, 0, nNewSize, NULL, 0, nAllocationFlags, pReturnValue, NULL, 0 };
        mpHookFunction(&hookInfo, mpHookFunctionContext);
    }

    return pReturnValue;
}


#line 4104
/**
  \brief Resizes memory in place when it can (shrinking, growing into the top chunk or into a
         free next chunk), else moves it to a new allocation.
  \param pData             The memory, or NULL (then this is MallocInternal).
  \param nNewSize          The new size.
  \param nAllocationFlags  AllocationFlags.
  \return                  The memory (possibly moved), or NULL.
*/
// 0x830D3590
void *GeneralAllocator::ReallocInternal(void *pData, unsigned int nNewSize, int nAllocationFlags)
{
    void*       pReturnValue = NULL;
    Chunk*      pOldChunk;
    size_type   nOldChunkSize;
    size_type   nNewChunkRequestSize;
    Chunk*      pNewChunk;
    size_type   nNewChunkSize;
    Chunk*      pNextChunkContig;
    Chunk*      pRemainderChunk;
    size_type   nRemainderChunkSize;

    if(pData == NULL)
    {
        pReturnValue = MallocInternal(nNewSize, nAllocationFlags);
        return pReturnValue;
    }

    if(mAutoHeapValidationLevel && (++mnAutoHeapValidationEventCount >= mnAutoHeapValidationFrequency))
    {
        ValidateHeap(mAutoHeapValidationLevel);
        mnAutoHeapValidationEventCount = 0;
    }

    nNewChunkRequestSize = GetChunkSizeFromDataSize((size_type)nNewSize);
    pOldChunk            = GetChunkPtrFromDataPtr(pData);
    nOldChunkSize        = GetChunkSize(pOldChunk);

    if(!GetChunkIsMMapped(pOldChunk)) // If we have a normally allocated chunk...
    {
        if(nNewChunkRequestSize <= nOldChunkSize) // If the user is requesting a no-op or a shrink...
        {
            pNewChunk     = pOldChunk; // We'll possibly do a split below.
            nNewChunkSize = nOldChunkSize;
        }
        else // Else the user is requesting growth...
        {
            pNextChunkContig = GetChunkAtOffset(pOldChunk, (int)nOldChunkSize);

            if((pNextChunkContig == mpTopChunk) && // If the top chunk follows and has enough space...
                (nNewChunkSize = nOldChunkSize + GetChunkSize(pNextChunkContig)) >= (nNewChunkRequestSize + kMinAllocSize))
            {
                SetChunkSizePreserveFlags(pOldChunk, nNewChunkRequestSize);
                mpTopChunk = GetChunkAtOffset(pOldChunk, (int)nNewChunkRequestSize);
                mpTopChunk->mnPriorSize = nNewChunkRequestSize;
                AdjustTopChunk(mpTopChunk, nNewChunkSize - nNewChunkRequestSize);
                pReturnValue = GetDataPtrFromChunkPtr(pOldChunk);
                return pReturnValue;
            }
            else if((pNextChunkContig != mpTopChunk) &&   // If the next contiguous chunk is free
                    !GetChunkIsInUse(pNextChunkContig) && // and has enough space...
                    (nNewChunkSize = (nOldChunkSize + GetChunkSize(pNextChunkContig))) >= nNewChunkRequestSize)
            {
                pNewChunk = pOldChunk;
                UnlinkChunk(pNextChunkContig);
            }
            else // Else we need to allocate completely new space.
            {
                pReturnValue = MallocInternal(nNewChunkRequestSize - kMinAlignmentMask, nAllocationFlags);

                if(pReturnValue)
                {
                    pNewChunk     = GetChunkPtrFromDataPtr(pReturnValue);
                    nNewChunkSize = GetChunkSize(pNewChunk);

                    if(pNewChunk == pNextChunkContig) // If the new chunk is the next contiguous chunk, merge the chunks and fall through.
                    {
                        nNewChunkSize += nOldChunkSize;
                        pNewChunk      = pOldChunk;
                    }
                    else
                    {
                        const HeapValidationLevel hvlSaved(mAutoHeapValidationLevel);
                        mAutoHeapValidationLevel = kHeapValidationLevelNone; // Temporarily disable heap validation while in the middle of an operation.
                        LocalChunkCopy(pReturnValue, pData, nOldChunkSize - kSizeTypeSize);
                        FreeInternal(pData);
                        mAutoHeapValidationLevel = hvlSaved;
                        pReturnValue = GetDataPtrFromChunkPtr(pNewChunk);
                        return pReturnValue;
                    }
                }
                else // Else the malloc failed.
                    return NULL;
            }
        }

        PPM_ASSERT(this, nNewChunkSize >= nNewChunkRequestSize, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL); // If this fails, PPMalloc is at fault.
        nRemainderChunkSize = nNewChunkSize - nNewChunkRequestSize;

        if(nRemainderChunkSize < kMinAllocSize) // If there isn't enough space to trim the chunk...
        {
            SetChunkSizePreserveFlags(pNewChunk, nNewChunkSize);
            SetChunkInUseOffset(pNewChunk, (int)nNewChunkSize);
            SetNextChunkPrevSize(pNewChunk, nNewChunkSize);
        }
        else // Else split off the remainder and free it.
        {
            pRemainderChunk = GetChunkAtOffset(pNewChunk, (int)nNewChunkRequestSize);
            SetChunkSizePreserveFlags(pNewChunk, nNewChunkRequestSize);
            SetChunkSize(pRemainderChunk, nRemainderChunkSize | kChunkFlagPrevInUse);
            pRemainderChunk->mnPriorSize = nNewChunkRequestSize;
            SetNextChunkPrevSize(pRemainderChunk, nRemainderChunkSize);
            SetChunkInUseOffset(pRemainderChunk, (int)nRemainderChunkSize);

            const HeapValidationLevel hvlSaved(mAutoHeapValidationLevel);
            mAutoHeapValidationLevel = kHeapValidationLevelNone;
            FreeInternal(GetDataPtrFromChunkPtr(pRemainderChunk));
            mAutoHeapValidationLevel = hvlSaved;
        }

        pReturnValue = GetDataPtrFromChunkPtr(pNewChunk);
    }
    else // Else the chunk is memory-mapped.
    {
        if((nNewChunkRequestSize + kSizeTypeSize) <= nOldChunkSize) // A mapped chunk has room for the next chunk's prior size field too.
            pReturnValue = pData; // Do nothing.
        else // Else we must allocate a new larger block.
        {
            pReturnValue = MallocInternal(nNewChunkRequestSize - kMinAlignmentMask, nAllocationFlags);

            if(pReturnValue)
            {
                memcpy(pReturnValue, pData, nOldChunkSize - kDataPtrOffset);

                const HeapValidationLevel hvlSaved(mAutoHeapValidationLevel);
                mAutoHeapValidationLevel = kHeapValidationLevelNone;
                FreeInternal(pData);
                mAutoHeapValidationLevel = hvlSaved;
            }
        }
    }

    return pReturnValue;
}


#line 4292
/**
  \brief Allocates zeroed memory for an array (locking the mutex, calling the hook function
         before and after).
  \param nElementCount     Number of elements.
  \param nElementSize      Size of each.
  \param nAllocationFlags  AllocationFlags.
  \return                  The memory, or NULL.
*/
// 0x830D39C8
void *GeneralAllocator::Calloc(unsigned int nElementCount, unsigned int nElementSize, int nAllocationFlags)
{
    void *pReturnValue;

    if(mpHookFunction)
    {
        const HookInfo hookInfo = { this, true, kHookTypeMalloc, kHookSubTypeCalloc, nElementCount * nElementSize, NULL, nElementCount, nElementSize, NULL, 0, nAllocationFlags, NULL, NULL, 0 };
        mpHookFunction(&hookInfo, mpHookFunctionContext);
    }

    {
        PPMAutoMutex autoMutex(mpMutex);
        pReturnValue = CallocInternal(nElementCount, nElementSize, nAllocationFlags);
    }

    if(mpHookFunction)
    {
        const HookInfo hookInfo = { this, false, kHookTypeMalloc, kHookSubTypeCalloc, nElementCount * nElementSize, NULL, nElementCount, nElementSize, NULL, 0, nAllocationFlags, pReturnValue, NULL, 0 };
        mpHookFunction(&hookInfo, mpHookFunctionContext);
    }

    return pReturnValue;
}


#line 4335
/**
  \brief Allocates memory and clears all of the chunk's data.
  \param nElementCount     Number of elements.
  \param nElementSize      Size of each.
  \param nAllocationFlags  AllocationFlags.
  \return                  The memory, or NULL.
*/
// 0x830C9270
void *GeneralAllocator::CallocInternal(unsigned int nElementCount, unsigned int nElementSize, int nAllocationFlags)
{
    void* const pReturnValue = MallocInternal(nElementCount * nElementSize, nAllocationFlags);

    if(pReturnValue)
    {
        const Chunk* const pChunk     = GetChunkPtrFromDataPtr(pReturnValue);
        const size_type    nChunkSize = GetChunkSize(pChunk);

        LocalChunkClear(pReturnValue, nChunkSize - kDataPtrOffset); // '- kDataPtrOffset' for the chunk's mnPriorSize and mnSize.
    }

    return pReturnValue;
}


/**
  \brief Allocates nElementCount blocks of one size as one chunk split in place (locking the
         mutex, calling the hook function before and after).
  \param nElementCount     Number of blocks.
  \param nElementSize      Size of each.
  \param pResultArray      Receives the blocks, or NULL to allocate the array too.
  \param nAllocationFlags  AllocationFlags.
  \return                  The array of blocks, or NULL.
*/
// 0x830D3B10
void **GeneralAllocator::MallocMultiple(unsigned int nElementCount, unsigned int nElementSize, void *pResultArray[], int nAllocationFlags)
{
    void **ppReturnValue;

    if(mpHookFunction)
    {
        const HookInfo hookInfo = { this, true, kHookTypeMalloc, kHookSubTypeMallocMultiple1, nElementCount * nElementSize, NULL, nElementCount, nElementSize, NULL, 0, nAllocationFlags, NULL, pResultArray, 0 };
        mpHookFunction(&hookInfo, mpHookFunctionContext);
    }

    {
        PPMAutoMutex autoMutex(mpMutex);
        ppReturnValue = MallocMultipleInternal(nElementCount, 1, &nElementSize, pResultArray, nAllocationFlags);
    }

    if(mpHookFunction)
    {
        const HookInfo hookInfo = { this, false, kHookTypeMalloc, kHookSubTypeMallocMultiple1, nElementCount * nElementSize, NULL, nElementCount, nElementSize, NULL, 0, nAllocationFlags, NULL, ppReturnValue, 0 };
        mpHookFunction(&hookInfo, mpHookFunctionContext);
    }

    return ppReturnValue;
}


/**
  \brief Allocates nElementCount blocks of the given sizes as one chunk split in place (locking
         the mutex, calling the hook function before and after).
  \param nElementCount     Number of blocks.
  \param pElementSizes     Size of each.
  \param pResultArray      Receives the blocks, or NULL to allocate the array too.
  \param nAllocationFlags  AllocationFlags.
  \return                  The array of blocks, or NULL.
*/
// 0x830D3C68
void **GeneralAllocator::MallocMultiple(unsigned int nElementCount, const unsigned int pElementSizes[], void *pResultArray[], int nAllocationFlags)
{
    void      **ppReturnValue;
    size_type   nSizeTotal = 0;

    if(mpHookFunction)
    {
        for(size_t i = 0; i < nElementCount; i++)
            nSizeTotal += pElementSizes[i];

        const HookInfo hookInfo = { this, true, kHookTypeMalloc, kHookSubTypeMallocMultiple2, nElementCount * nSizeTotal, NULL, nElementCount, nSizeTotal, pElementSizes, 0, nAllocationFlags, NULL, pResultArray, 0 };
        mpHookFunction(&hookInfo, mpHookFunctionContext);
    }

    {
        PPMAutoMutex autoMutex(mpMutex);
        ppReturnValue = MallocMultipleInternal(nElementCount, nElementCount, pElementSizes, pResultArray, nAllocationFlags);
    }

    if(mpHookFunction)
    {
        const HookInfo hookInfo = { this, false, kHookTypeMalloc, kHookSubTypeMallocMultiple2, nElementCount * nSizeTotal, NULL, nElementCount, nSizeTotal, pElementSizes, 0, nAllocationFlags, NULL, ppReturnValue, 0 };
        mpHookFunction(&hookInfo, mpHookFunctionContext);
    }

    return ppReturnValue;
}


/**
  \brief Allocates one chunk big enough for all the blocks (and the result array, if the caller
         gives none) and splits it into the blocks.
  \param nElementCount     Number of blocks.
  \param nSizeCount        Number of entries in pElementSizes.
  \param pElementSizes     Size of each block.
  \param pResultArray      Receives the blocks, or NULL to allocate the array too.
  \param nAllocationFlags  AllocationFlags.
  \return                  The array of blocks, or NULL.
*/
// 0x830C9370
void **GeneralAllocator::MallocMultipleInternal(unsigned int nElementCount, unsigned int nSizeCount, const unsigned int pElementSizes[], void *pResultArray[], int nAllocationFlags)
{
    Chunk*    pReturnArrayChunk;
    void**    pReturnArray;           // Holds either 'pResultArray' or a newly allocated array.
    size_type nReturnArraySize;       // If we need to allocate pReturnArray here, this holds its size. Otherwise zero.
    void*     pAggregateMemory;
    size_type nAggregateMemorySize;
    Chunk*    pAggregateMemoryChunk;
    size_type nChunkMemorySize;       // Size of the blocks' chunks (without the return array).
    size_type nRemainderChunkSize;
    size_t    i;

    if(pResultArray)
    {
        if(nElementCount == 0)
            return pResultArray;

        pReturnArray     = pResultArray;
        nReturnArraySize = 0;
    }
    else
    {
        if(nElementCount == 0)
        {
            pResultArray = (void **)MallocInternal(0, nAllocationFlags);
            return pResultArray;
        }

        pReturnArray     = NULL;
        nReturnArraySize = GetChunkSizeFromDataSize((size_type)(nElementCount * sizeof(void *)));
    }

    for(i = 0, nChunkMemorySize = 0; i < nSizeCount; i++)
        nChunkMemorySize += GetChunkSizeFromDataSize((size_type)pElementSizes[i]);

    nAggregateMemorySize = nChunkMemorySize + nReturnArraySize - kMinAlignmentMask; // MallocInternal adds it back.

    if(GetFastBinChunksExist())
        ClearFastBins();

    // Memory mapping is disabled for this allocation: the chunk must be splittable.
    const int nMMapMaxAllowedSaved = mnMMapMaxAllowed;
    mnMMapMaxAllowed = 0;
    pAggregateMemory = MallocInternal(nAggregateMemorySize, nAllocationFlags);
    mnMMapMaxAllowed = nMMapMaxAllowedSaved;

    if(pAggregateMemory)
    {
        pAggregateMemoryChunk = GetChunkPtrFromDataPtr(pAggregateMemory);
        PPM_ASSERT(this, !GetChunkIsMMapped(pAggregateMemoryChunk), kGAErrorInternal, kGAErrorText[kGAErrorInternal], pAggregateMemoryChunk, pAggregateMemoryChunk); // If this fails, PPMalloc is at fault.
        nRemainderChunkSize = GetChunkSize(pAggregateMemoryChunk);

        if(pReturnArray == 0) // If we allocate the return array ourselves, it is the last chunk.
        {
            pReturnArrayChunk   = GetChunkAtOffset(pAggregateMemoryChunk, (int)nChunkMemorySize);
            pReturnArray        = (void **)GetDataPtrFromChunkPtr(pReturnArrayChunk);
            SetChunkSize(pReturnArrayChunk, (nRemainderChunkSize - nChunkMemorySize) | kChunkFlagPrevInUse);
            nRemainderChunkSize = nChunkMemorySize;
        }

        for(i = 0; ; ++i)
        {
            pReturnArray[i] = GetDataPtrFromChunkPtr(pAggregateMemoryChunk);

            if(i < (nElementCount - 1))
            {
                nAggregateMemorySize = GetChunkSizeFromDataSize((size_type)pElementSizes[i]);
                nRemainderChunkSize -= nAggregateMemorySize;
                SetChunkSize(pAggregateMemoryChunk, nAggregateMemorySize | kChunkFlagPrevInUse);
                pAggregateMemoryChunk = GetChunkAtOffset(pAggregateMemoryChunk, (int)nAggregateMemorySize);
            }
            else // The last block gets the rest.
            {
                PPM_ASSERT(this, nRemainderChunkSize > 0, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL); // If this fails, PPMalloc is probably at fault.
                SetChunkSize(pAggregateMemoryChunk, nRemainderChunkSize | kChunkFlagPrevInUse);
                break;
            }
        }
    }
    else
        pReturnArray = NULL;

    return pReturnArray;
}


/**
  \brief Empties the allocator's caches (the fast bins).
*/
// 0x830D3DE8
void GeneralAllocator::ClearCache()
{
    PPMAutoMutex autoMutex(mpMutex);
    ClearFastBins();
}


#line 4566
/**
  \brief Frees the fast bin chunks for real: each is coalesced with its free neighbours and put
         in the unsorted bin (or merged into the top chunk). Initializes the allocator if it
         was not.
*/
// 0x830D3E68
void GeneralAllocator::ClearFastBins()
{
    Chunk**     ppFastBin;              // Current fastbin being consolidated.
    Chunk**     ppFastBinLast;          // Last FastBin (for loop control).
    Chunk*      pChunk;                 // Current chunk being consolidated.
    Chunk*      pNextChunkClear;        // Next chunk to clear.
    Chunk*      pBinUnsorted;           // Bin for newly freed chunks.
    Chunk*      pNextChunkContig;
    size_type   nChunkSize;
    size_type   nNextChunkSizeContig;
    size_type   nPrevChunkSizeContig;

    PPM_ASSERT(this, !mpMutex || PPMMutexGetLockCount(mpMutex) > 0, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, mpMutex); // Verify that the mutex is in fact locked. If this fails, PPMalloc is at fault.

    if(mnMaxFastBinChunkSize) // If mnMaxFastBinChunkSize is 0, we haven't been initialized.
    {
        pBinUnsorted  = GetUnsortedBin();
        ppFastBinLast = mpFastBinArray + GetFastBinIndexFromChunkSize(mnMaxFastBinChunkSize);
        ppFastBin     = mpFastBinArray;

        do
        {
            pChunk = *ppFastBin;

            if(pChunk)
            {
                *ppFastBin = NULL; // We are clearing this bin.

                do
                {
                    pNextChunkClear      = pChunk->mpNextChunk;
                    pChunk->mnSize      &= ~(size_type)(kChunkFlagInternal | kChunkFlagFastBin);
                    nChunkSize           = GetChunkSize(pChunk);
                    pNextChunkContig     = GetChunkAtOffset(pChunk, (int)nChunkSize);
                    nNextChunkSizeContig = GetChunkSize(pNextChunkContig);
                    PPM_ASSERT(this, nNextChunkSizeContig > 0, kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pChunk, pChunk); // If this fails, the user probably corrupted the heap.

                    if(!GetPrevChunkIsInUse(pChunk)) // Coalesce with the previous chunk in memory.
                    {
                        nPrevChunkSizeContig = pChunk->mnPriorSize;
                        nChunkSize += nPrevChunkSizeContig;
                        pChunk = GetChunkAtOffset(pChunk, -(int)nPrevChunkSizeContig);
                        SetChunkSize(pChunk, nChunkSize | kChunkFlagPrevInUse);
                        pNextChunkContig->mnPriorSize = nChunkSize;
                        UnlinkChunk(pChunk);
                    }

                    if(GetChunkInUseOffset(pNextChunkContig, (int)nNextChunkSizeContig)) // If the next contiguous chunk is in use...
                    {
                        pNextChunkContig->mnPriorSize = nChunkSize;
                        ClearChunkInUseOffset(pNextChunkContig, 0); // Clear its 'prev in use' flag (which refers to us).
                    }
                    else // Coalesce with the next contiguous chunk.
                    {
                        nChunkSize += nNextChunkSizeContig;
                        UnlinkChunk(pNextChunkContig);
                        SetChunkSize(pChunk, nChunkSize | kChunkFlagPrevInUse);
                        SetNextChunkPrevSize(pChunk, nChunkSize);
                    }

                    if((pChunk != mpTopChunk) && (pNextChunkContig != mpTopChunk)) // If the top chunk wasn't affected by any coalescing above...
                        LinkChunk(pChunk, pBinUnsorted, pBinUnsorted->mpNextChunk);
                    else // The chunk coalesced with the top chunk.
                    {
                        mpTopChunk = pChunk;
                        AdjustTopChunk(mpTopChunk, nChunkSize);
                    }

                    pChunk = pNextChunkClear;
                } while(pChunk);
            }
        } while(ppFastBin++ != ppFastBinLast);

        SetFastBinChunksExist(false);
    }
    else
        Init(NULL, 0, true, false, NULL, NULL);

    PPM_ASSERT(this, !GetFastBinChunksExist(), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL); // If this fails, PPMalloc is at fault.
}


#line 4713
/**
  \brief Returns how much of an allocated block can be used.
  \param pData  The block's data pointer, or NULL.
  \return       The usable size, or 0 when pData is NULL or not allocated.
*/
// 0x830D40F8
unsigned int GeneralAllocator::GetUsableSize(const void *pData) const
{
    PPMAutoMutex autoMutex(mpMutex);

    if(pData)
    {
        const Chunk* const pChunk     = GetChunkPtrFromDataPtr(pData);
        const size_type    nChunkSize = GetChunkSize(pChunk);

        if(GetChunkIsMMapped(pChunk))
            return nChunkSize - kDataPtrOffset; // '- kDataPtrOffset' for the chunk's mnPriorSize and mnSize.
        else if(GetChunkIsInUse(pChunk))
            return nChunkSize - kDataPtrOffset; // The next chunk's mnPriorSize field is not the user's in this build.
    }

    return 0;
}


#line 4750
/**
  \brief Returns the size of the chunk that holds a block.
  \param pData    The block's data pointer.
  \param bNetSize Whether to leave out the next chunk's prior size field.
  \return         The chunk size.
*/
// 0x830D41D0
unsigned int GeneralAllocator::GetBlockSize(const void *pData, bool bNetSize) const
{
    PPMAutoMutex autoMutex(mpMutex);

    const Chunk* const pChunk = GetChunkPtrFromDataPtr(pData);
    size_t nChunkSize = GetChunkSize(pChunk);

    if(bNetSize)
        nChunkSize -= kSizeTypeSize;

    return nChunkSize;
}


#line 4772
/**
  \brief Returns (about) the largest block that could be allocated without new core: the top
         chunk, the last chunk of the highest non-empty bin, the unsorted chunks and, unless the
         cache is cleared first, the largest fast bin chunk.
  \param bClearCache  Whether to clear the fast bins first.
  \return             The size.
*/
// 0x830D4248
unsigned int GeneralAllocator::GetLargestFreeBlock(bool bClearCache)
{
    PPMAutoMutex autoMutex(mpMutex); // This is a user-level function, so we lock the mutex.

    size_t nLargest = 0;

    if(mpTopChunk) // If we have been initialized...
    {
        if(bClearCache)
            ClearFastBins();

        nLargest = GetChunkSize(mpTopChunk);

        // mpBinArray[i] is a bin's last chunk: the first non-empty bin from the top.
        for(size_t i = (sizeof(mpBinArray) / sizeof(mpBinArray[0])) - 2; i >= 2; i -= 2)
        {
            const Chunk* const pChunk = mpBinArray[i];

            if(pChunk->mpNextChunk != pChunk) // If this bin is non-empty...
            {
                const size_t n = GetChunkSize(pChunk);
                if(n > nLargest)
                    nLargest = n;
                break;
            }
        }

        const Chunk* const pBegin = GetUnsortedBin();

        for(const Chunk *pChunk = pBegin->mpNextChunk; pChunk != pBegin; pChunk = pChunk->mpNextChunk)
        {
            const size_t n = GetChunkSize(pChunk);
            if(n > nLargest)
                nLargest = n;
        }

        if(!bClearCache && (nLargest < mnMaxFastBinChunkSize))
        {
            for(int i = (kFastBinCount - 1); i >= 0; i--)
            {
                const Chunk* const pChunk = mpFastBinArray[i];

                if(pChunk)
                {
                    const size_t n = GetChunkSize(pChunk);
                    if(n > nLargest)
                        nLargest = n;
                    break;
                }
            }
        }
    }

    return nLargest;
}


#line 4840
/**
  \brief Inserts a core block into the core block list before another.
  \param pCoreBlock  The core block.
  \param pNext       The block it goes before.
*/
// 0x830C95E8
void GeneralAllocator::LinkCoreBlock(CoreBlock *pCoreBlock, CoreBlock *pNext)
{
    pCoreBlock->mpNextCoreBlock = pNext;
    pCoreBlock->mpPrevCoreBlock = pNext->mpPrevCoreBlock;
    pNext->mpPrevCoreBlock = pCoreBlock;
    pCoreBlock->mpPrevCoreBlock->mpNextCoreBlock = pCoreBlock;
}


#line 4849
/**
  \brief Removes a core block from the core block list.
  \param pCoreBlock  The core block.
*/
// 0x830C9608
void GeneralAllocator::UnlinkCoreBlock(CoreBlock *pCoreBlock)
{
    pCoreBlock->mpPrevCoreBlock->mpNextCoreBlock = pCoreBlock->mpNextCoreBlock;
    pCoreBlock->mpNextCoreBlock->mpPrevCoreBlock = pCoreBlock->mpPrevCoreBlock;
}


#line 4854
/**
  \brief Finds the core block that holds an address.
  \param pAddress  The address.
  \return          The core block, or NULL.
*/
// 0x830C9628
GeneralAllocator::CoreBlock *GeneralAllocator::FindCoreBlockForAddress(const void *pAddress) const
{
    for(CoreBlock *pCoreBlock = mHeadCoreBlock.mpPrevCoreBlock; pCoreBlock != &mHeadCoreBlock; pCoreBlock = pCoreBlock->mpPrevCoreBlock)
    {
        if((pAddress >= (void *)pCoreBlock) && (pAddress < (void *)((char *)pCoreBlock + pCoreBlock->mnSize)))
            return pCoreBlock;
    }

    return NULL;
}


#line 4878
/**
  \brief Adds core memory: a block the user supplies (it becomes the new top chunk), or, when
         pCore is NULL, a new block of nCoreSize from the system.
  \param pCore                      The memory, or NULL.
  \param nCoreSize                  Its size (rounded down to whole pages).
  \param bShouldFreeCore            Whether the core is freed when no longer used (and at shutdown).
  \param bShouldTrimCore            Whether the core may be trimmed.
  \param pCoreFreeFunction          Frees the core, or NULL.
  \param pCoreFreeFunctionContext   Context passed to pCoreFreeFunction.
  \return                           true if core was added.
*/
// 0x830D43A0
bool GeneralAllocator::AddCore(void *pCore, unsigned int nCoreSize, bool bShouldFreeCore, bool bShouldTrimCore,
                               CoreFreeFunction pCoreFreeFunction, void *pCoreFreeFunctionContext)
{
    PPMAutoMutex autoMutex(mpMutex);

    if(pCore)
    {
        if(nCoreSize < (4 * kMinChunkSize))
        {
            PPM_ASSERT(this, nCoreSize >= (4 * kMinChunkSize), kGAErrorSuppliedCoreInvalid, kGAErrorText[kGAErrorSuppliedCoreInvalid], NULL, pCore); // If this fails, it is the user's fault.
            return false;
        }

        PPM_ASSERT(this, PPM_IsAligned(pCore, kMinAlignment), kGAErrorSuppliedCoreInvalid, kGAErrorText[kGAErrorSuppliedCoreInvalid], NULL, pCore); // If this fails, it is the user's fault.

        if(nCoreSize % mnPageSize) // Use whole pages only.
            nCoreSize &= ~(mnPageSize - 1);
        if(nCoreSize & 15)
            nCoreSize &= ~15;

        // The core block header is at the start of the core.
        CoreBlock* const pCoreBlock = (CoreBlock *)pCore;

        pCoreBlock->mnSize                    = nCoreSize;
        pCoreBlock->mnReservedSize            = nCoreSize;
        pCoreBlock->mbMMappedMemory           = false;
        pCoreBlock->mbShouldFree              = bShouldFreeCore;
        pCoreBlock->mbShouldFreeOnShutdown    = bShouldFreeCore;
        pCoreBlock->mbShouldTrim              = bShouldTrimCore;
        pCoreBlock->mpCoreFreeFunction        = pCoreFreeFunction;
        pCoreBlock->mpCore                    = PPM_AlignUp(pCoreBlock + 1, kMinAlignment); // Right after the CoreBlock header.
        pCoreBlock->mpCoreFreeFunctionContext = pCoreFreeFunctionContext;

        LinkCoreBlock(pCoreBlock, &mHeadCoreBlock);

        if(mpHookFunction)
        {
            const HookInfo hookInfo = { this, false, kHookTypeCoreAlloc, kHookSubTypeNone, nCoreSize, NULL, 0, nCoreSize, NULL, 0, 0, pCoreBlock->mpCore, NULL, nCoreSize };
            mpHookFunction(&hookInfo, mpHookFunctionContext);
        }

        Chunk* const pChunk = MakeChunkFromCore(pCoreBlock->mpCore, (size_t)((char *)pCoreBlock + nCoreSize - pCoreBlock->mpCore), kChunkFlagPrevInUse);
        SetNewTopChunk(pChunk, mpTopChunk != GetInitialTopChunk()); // The old top chunk, if any, goes to the unsorted bin.
        return true;
    }
    else if(nCoreSize)
    {
        Chunk* const pChunk = AddCoreInternal(PPM_AlignUp(nCoreSize, mnPageSize));

        if(pChunk)
        {
            SetNewTopChunk(pChunk, true);
            return true;
        }
    }

    return false;
}


#line 4985
/**
  \brief Gets new core big enough for a chunk, makes it the top chunk and splits it so that the
         returned chunk has nMinSize bytes (the rest is the new top chunk).
  \param nMinSize  The chunk size needed.
  \return          The chunk (not yet marked in use), or NULL.
*/
// 0x830D46A8
GeneralAllocator::Chunk *GeneralAllocator::ExtendCoreInternal(unsigned int nMinSize)
{
    Chunk* const pChunk = AddCoreInternal(nMinSize);

    if(pChunk)
    {
        SetNewTopChunk(pChunk, true);
        const size_type nChunkSize = GetChunkSize(pChunk);
        PPM_ASSERT(this, !pChunk || !GetChunkIsInUse(pChunk), kGAErrorCorruptedHeap, kGAErrorText[kGAErrorCorruptedHeap], pChunk, pChunk); // If this fails, PPMalloc is at fault.

        if(nChunkSize > nMinSize) // Split; the rest becomes the top chunk.
        {
            SetChunkSize(pChunk, nMinSize | kChunkFlagPrevInUse);
            SetNextChunkPrevSize(pChunk, nMinSize);

            Chunk* const pRemainderChunk = GetChunkAtOffset(pChunk, (int)nMinSize);
            SetChunkSize(pRemainderChunk, nChunkSize - nMinSize);
            SetNextChunkPrevSize(pRemainderChunk, nChunkSize - nMinSize);
            SetNewTopChunk(pRemainderChunk, false);
        }

        PPM_ASSERT(this, !GetChunkIsInUse(pChunk), kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pChunk, pChunk); // If this fails, PPMalloc is at fault.
    }

    return pChunk;
}


#line 5155
/**
  \brief Allocates a new core block from the system: malloc (XPhysicalAlloc in 16MB pages for a
         block of exactly 16MB), retrying smaller down to the needed size, then mapped memory.
  \param nMinSize  The size needed (rounded up to whole pages; at least kOptionNewCoreSize is allocated).
  \return          A free chunk of the whole block, or NULL.
*/
// 0x830C9670
GeneralAllocator::Chunk *GeneralAllocator::AddCoreInternal(unsigned int nMinSize)
{
    void*     pCore       = NULL;
    size_type nChunkFlags = kChunkFlagPrevInUse;

    nMinSize = PPM_AlignUp(nMinSize, mnPageSize);

    size_t nCoreSize = nMinSize;
    if(nCoreSize < mnNewCoreSize)
        nCoreSize = PPM_AlignUp(mnNewCoreSize, mnPageSize);

    const size_t nCoreSizeSaved = nCoreSize; // For the mapped memory fallback.

    // Try to allocate nCoreSize, reducing it down to nMinSize on failure.
    for(;;)
    {
        if(nCoreSize == PPM_16MB_PAGE_SIZE)
            pCore = XPhysicalAlloc(nCoreSize, MAXULONG_PTR, 0, PAGE_READWRITE | MEM_16MB_PAGES);
        else
            pCore = malloc(nCoreSize);

        if(pCore)
            break;

        nCoreSize = nCoreSize * 3 / 4;
        if(nCoreSize < nMinSize)
            break;
    }

    if(!pCore) // Mapped memory fallback.
    {
        nCoreSize = nCoreSizeSaved;
        pCore = MMapAllocInternal(nCoreSize, &nCoreSize);

        if(pCore)
            nChunkFlags |= kChunkFlagMMapped;
    }

    if(pCore)
    {
        CoreBlock* const pCoreBlock = (CoreBlock *)pCore;

        pCoreBlock->mpCore                    = PPM_AlignUp(pCoreBlock + 1, kMinAlignment); // Right after the CoreBlock header.
        pCoreBlock->mnSize                    = nCoreSize;
        pCoreBlock->mnReservedSize            = nCoreSize;
        pCoreBlock->mbMMappedMemory           = ((nChunkFlags & kChunkFlagMMapped) != 0);
        pCoreBlock->mbShouldFree              = (mHeadCoreBlock.mpNextCoreBlock != &mHeadCoreBlock); // The first core block is kept.
        pCoreBlock->mbShouldFreeOnShutdown    = true; // Memory we allocate ourselves is always freed on shutdown.
        pCoreBlock->mbShouldTrim              = pCoreBlock->mbShouldFree;
        pCoreBlock->mpCoreFreeFunction        = NULL;
        pCoreBlock->mpCoreFreeFunctionContext = NULL;

        LinkCoreBlock(pCoreBlock, &mHeadCoreBlock);

        if(mpHighFence && !GetCoreIsContiguous()) // With two or more core blocks, high vs. low has lost its meaning.
        {
            mpHighFence = NULL;
            mbHighFenceInternallyDisabled = true;
        }

        if(mpHookFunction)
        {
            const HookInfo hookInfo = { this, false, kHookTypeCoreAlloc, kHookSubTypeNone, nCoreSize, NULL, 0, nCoreSize, NULL, 0, 0, pCoreBlock->mpCore, NULL, nCoreSize };
            mpHookFunction(&hookInfo, mpHookFunctionContext);
        }

        Chunk* const pChunk = MakeChunkFromCore(pCoreBlock->mpCore, (size_t)((char *)pCoreBlock - pCoreBlock->mpCore) + nCoreSize, nChunkFlags);
        return pChunk;
    }

    return NULL;
}


#line 5307
/**
  \brief Frees a core block if it may be freed (always in shutdown when it was ours).
  \param pCoreBlock   The core block.
  \param bInShutdown  Whether the allocator is shutting down.
  \return             true if the memory was freed.
*/
// 0x830C98A8
bool GeneralAllocator::FreeCore(CoreBlock *pCoreBlock, bool bInShutdown)
{
    bool bReturnValue = false;

    if(pCoreBlock->mbShouldFree || (bInShutdown && pCoreBlock->mbShouldFreeOnShutdown))
    {
        if(pCoreBlock->mpCoreFreeFunction)
        {
            // The return value is ignored: the block is disposed of regardless.
            pCoreBlock->mpCoreFreeFunction(this, pCoreBlock, pCoreBlock->mnSize, pCoreBlock->mpCoreFreeFunctionContext);
            bReturnValue = true;
        }
        else
        {
            if(pCoreBlock->mnSize == PPM_16MB_PAGE_SIZE) // AddCoreInternal allocated it in 16MB pages.
                XPhysicalFree(pCoreBlock);
            else
                free(pCoreBlock);
            bReturnValue = true;
        }
    }

    return bReturnValue;
}


#line 5365
/**
  \brief Frees every freeable core block that is entirely free.
  \param nPadding  Unused in this version.
  \return          The number of bytes freed.
*/
// 0x830D47F0
unsigned int GeneralAllocator::TrimCore(unsigned int /*nPadding*/)
{
    PPMAutoMutex autoMutex(mpMutex);

    size_t nCoreTrimmed = 0;

    for(CoreBlock *pCoreBlock = mHeadCoreBlock.mpPrevCoreBlock; pCoreBlock != &mHeadCoreBlock; pCoreBlock = pCoreBlock->mpPrevCoreBlock)
    {
        if(pCoreBlock->mbShouldFree)
        {
            const Chunk* const pFenceChunk = GetFenceChunk(pCoreBlock);

            if(!GetPrevChunkIsInUse(pFenceChunk)) // If the highest chunk is free...
            {
                Chunk* const pHighestChunk = GetPrevChunk(pFenceChunk);

                // If the highest chunk is the only chunk. (Not compared with mpCore, which may not
                // have been aligned perfectly for chunk storage.)
                if((char *)pHighestChunk < (pCoreBlock->mpCore + kMinChunkSize))
                {
                    if(mpHookFunction)
                    {
                        const HookInfo hookInfo = { this, true, kHookTypeCoreFree, kHookSubTypeNone, pCoreBlock->mnSize, pCoreBlock->mpCore, 0, pCoreBlock->mnSize, NULL, 0, 0, NULL, NULL, pCoreBlock->mnSize };
                        mpHookFunction(&hookInfo, mpHookFunctionContext);
                    }

                    Chunk* const pPrevChunk = pHighestChunk->mpPrevChunk; // To put it back if the core can't be freed.
                    Chunk* const pNextChunk = pHighestChunk->mpNextChunk;
                    UnlinkChunk(pHighestChunk);

                    CoreBlock* const pCoreBlockSaved = pCoreBlock;
                    pCoreBlock = pCoreBlock->mpNextCoreBlock; // So the loop continues with the right block.
                    UnlinkCoreBlock(pCoreBlockSaved);

                    const size_t nCoreBlockSize = pCoreBlockSaved->mnSize;

                    if(FreeCore(pCoreBlockSaved, false))
                    {
                        nCoreTrimmed += nCoreBlockSize;

                        if(pHighestChunk == mpTopChunk)
                        {
                            mpTopChunk = GetInitialTopChunk();
                            FindAndSetNewTopChunk();
                        }
                    }
                    else
                    {
                        LinkChunk(pHighestChunk, pPrevChunk, pNextChunk);
                        LinkCoreBlock(pCoreBlockSaved, pCoreBlock);
                        pCoreBlock = pCoreBlockSaved; // So we don't loop forever.
                    }
                }
            }
        }
    }

    return nCoreTrimmed;
}


#line 5480
/**
  \brief Allocates a block in memory of its own, mapped from the system (large requests).
  \param nSize  Bytes to allocate.
  \return       The memory, or NULL.
*/
// 0x830C9958
void *GeneralAllocator::MMapMalloc(unsigned int nSize)
{
    PPM_ASSERT(this, mnNewCoreSize >= mnMMapThreshold, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL); // Else some requests fit neither core nor mapped memory. If this fails, PPMalloc is at fault.

    size_t nMMapChunkSize = GetMMapChunkSizeFromDataSize((size_type)nSize);

    if(nMMapChunkSize >= nSize) // If the size calculation didn't wrap around...
    {
        Chunk *pResultChunk = (Chunk *)MMapAllocInternal(nMMapChunkSize, &nMMapChunkSize); // Chunk for the returned data.

        if(pResultChunk)
        {
            mnMMapCount++;
            mnMMapMallocTotal += nMMapChunkSize;
            nMMapChunkSize -= kMinChunkSize; // For the list chunk at the end.

            // The chunk starts at the first minimum-aligned address; its mnPriorSize says how
            // far the mapping starts before it.
            size_t nOffset = (size_t)pResultChunk & kMinAlignmentMask;

            if(nOffset)
            {
                nOffset = kMinAlignment - nOffset;
                pResultChunk = (Chunk *)((char *)pResultChunk + nOffset);
                PPM_ASSERT(this, GetIsMinAligned(pResultChunk), kGAErrorInternal, kGAErrorText[kGAErrorInternal], pResultChunk, pResultChunk); // If this fails, PPMalloc is at fault.
                pResultChunk->mnPriorSize = nOffset;
                nMMapChunkSize -= nOffset;
                SetChunkSize(pResultChunk, (size_type)((nMMapChunkSize - nOffset) | kChunkFlagMMapped));
            }
            else
            {
                pResultChunk->mnPriorSize = 0;
                SetChunkSize(pResultChunk, (size_type)(nMMapChunkSize | kChunkFlagMMapped));
            }

            Chunk* const pFenceChunk = GetChunkAtOffset(pResultChunk, (int)nMMapChunkSize);
            pFenceChunk->mnPriorSize = (size_type)nMMapChunkSize;
            pFenceChunk->mnSize      = kMinChunkSize | kChunkFlagPrevInUse | kChunkFlagMMapped;
            LinkChunk(pFenceChunk, &mHeadMMapChunk, mHeadMMapChunk.mpNextChunk); // Add the chunk to the mapped chunk list.

            PPM_ASSERT(this, GetChunkSize(pResultChunk) > nSize, kGAErrorInternal, kGAErrorText[kGAErrorInternal], pResultChunk, pResultChunk); // If this fails, PPMalloc is at fault.
            return GetDataPtrFromChunkPtr(pResultChunk);
        }
    }

    return NULL;
}


/**
  \brief Maps memory from the system (VirtualAlloc).
  \param nSize           Bytes to map (a multiple of the page size).
  \param pSizeAllocated  If not NULL, receives the size mapped.
  \return                The memory, or NULL.
*/
// 0x830C9B50
void *GeneralAllocator::MMapAllocInternal(unsigned int nSize, unsigned int *pSizeAllocated)
{
    PPM_ASSERT(this, (nSize % mnPageSize) == 0, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL); // If this fails, PPMalloc is at fault.

    DWORD dwFlags = MEM_RESERVE | MEM_COMMIT;

    if(mbMMapTopDown)
        dwFlags |= MEM_TOP_DOWN;

    void* const pReturnValue = VirtualAlloc(NULL, nSize, dwFlags, PAGE_READWRITE);

    MEMORY_BASIC_INFORMATION mbi;
    memset(&mbi, 0, sizeof(mbi));
    VirtualQuery(pReturnValue, &mbi, sizeof(mbi));
    PPM_ASSERT(this, mbi.BaseAddress == pReturnValue, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL); // If this fails, PPMalloc is at fault.
    PPM_ASSERT(this, (pReturnValue == NULL) || (mbi.RegionSize >= nSize), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL); // There may be more pages with the same attributes. If this fails, PPMalloc is at fault.

    if(pReturnValue && pSizeAllocated)
        *pSizeAllocated = nSize;

    return pReturnValue;
}


/**
  \brief Unmaps memory MMapAllocInternal mapped.
  \param pAddress  The memory.
  \param nSize     Its size (unused: VirtualFree releases the whole mapping).
*/
// 0x830C9CD8
void GeneralAllocator::MMapFreeInternal(void *pAddress, unsigned int /*nSize*/)
{
    const BOOL bResult = VirtualFree(pAddress, 0, MEM_RELEASE);
#line 5660
    PPM_ASSERT(this, bResult, kGAErrorChunkOutsideHeap, kGAErrorText[kGAErrorChunkOutsideHeap], NULL, NULL); // If this fails, the address was not mapped by MMapAllocInternal.
}



} // namespace Allocator
} // namespace EA
