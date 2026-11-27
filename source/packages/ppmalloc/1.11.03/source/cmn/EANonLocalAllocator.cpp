// (c) Electronic Arts. All Rights Reserved.

/// \file
/// NonLocalAllocator, PPMalloc's heap for memory the CPU should not touch (graphics or other
/// non-local memory): each block is described by a Node in local memory (from callbacks), found
/// by address through a hash table; free nodes sit in size-sorted bins.
///
/// The library shipped without debug info, so this file was rebuilt from the binary (layout,
/// names of statics and locals are reconstructions; names and structure follow the PPMalloc
/// 1.23.04 reference where this version matches). Function order follows the reference, which
/// agrees with the Skate 2 (PPMalloc 1.13.01) line table and the binary's emission runs; the #line
/// directives put each assert on the line the binary passes.

#include "ppmalloc/eanonlocalallocator.h"
#include "ppmalloc/EAGeneralAllocatorDebug.h"
#include "ppmalloc/internal/mutex.inl"
#include "ppmalloc/internal/shared.h"

#include <stdio.h>
#include <string.h>
#include <xtl.h>


/// PPM_ASSERT_STATIC(expression, id, pDescription, pData, pExtra): the assert of code that has
/// no allocator to report to: the CRT assert.
#ifndef PPM_ASSERT_STATIC
    #define PPM_ASSERT_STATIC(expression, id, pDescription, pData, pExtra) \
        do { \
            (void)((expression) || (assert(!#expression), 0)); \
        } while (0)
#endif

/// PPM_DEBUG_FAILURE(pAllocator, pExpression, id, pDescription, pData, pExtra): reports a
/// detected failure (not a failed expression) to the allocator's assertion failure function.
#define PPM_DEBUG_FAILURE(pAllocator, pExpression, id, pDescription, pData, pExtra) \
    ((pAllocator) ? (pAllocator)->AssertionFailure(pExpression, id, pDescription, pData, pExtra) : assert(!pExpression))

#define PPM_Snprintf _snprintf

#define PPM_MIN(a, b) (((a) < (b)) ? (a) : (b))

/// Capacity of TraceAllocatedMemory's line buffer.
#define PPM_TRACE_BUFFER_SIZE 4000

/// The smallest block size of the first free-list bin: bin i holds blocks of 2^(i + 6) bytes and
/// up (the last bin all larger ones).
enum { kFirstBinPower = 6 };


/// Returns 0 if bExpression holds, else asserts and returns 1 (so checks can both assert and
/// count errors).
#line 27
static int PPM_VERIFY(const EA::Allocator::NonLocalAllocator* const pAllocator, bool bExpression, int id, const char* pDescription, const void* pData, const void* pLocation)
{   if(bExpression) return 0; PPM_ASSERT(pAllocator, false, id, pDescription, (void*)pData, (void*)pLocation); return 1; }


namespace EA {
namespace Allocator {


// 0x8226814C
const unsigned int NonLocalAllocator::kMinAllocSize;
// 0x82268150
const unsigned int NonLocalAllocator::kMaxAllocSize;
// 0x82268154
const unsigned int NonLocalAllocator::kMinAlignment;
// 0x82268158
const unsigned int NonLocalAllocator::kSizeTypeSize;
// 0x8226815C
const unsigned int NonLocalAllocator::kMinAlignmentMask;
// 0x82268160
const unsigned int NonLocalAllocator::kBinCount;


/**
  \brief Constructs an allocator with no local memory functions and no core (Init adds them).
*/
// 0x830DE3E8
NonLocalAllocator::NonLocalAllocator()
{
    Construct();
}


/**
  \brief Constructs and initializes an allocator (Init).
  \param pLocalAllocationFunction  Allocates the bookkeeping (local) memory.
  \param pLocalFreeFunction        Frees it.
  \param pLocalAllocationContext   Passed to both.
  \param pCore                     The managed (core) memory.
  \param nSize                     Its size.
  \param pCoreFreeFunction         Frees the core at shutdown, or NULL.
  \param pCoreFreeFunctionContext  Passed to it.
*/
// 0x830DE4B8
NonLocalAllocator::NonLocalAllocator(LocalAllocationFunction pLocalAllocationFunction, LocalFreeFunction pLocalFreeFunction, void* pLocalAllocationContext,
                                     void* pCore, size_t nSize, CoreFreeFunction pCoreFreeFunction, void* pCoreFreeFunctionContext)
{
    Construct();
    Init(pLocalAllocationFunction, pLocalFreeFunction, pLocalAllocationContext, pCore, nSize, pCoreFreeFunction, pCoreFreeFunctionContext);
}


/**
  \brief Sets the default state shared by the constructors (thread safety on, debug features
         off, empty core block list and free lists).
*/
// 0x830DBB40
void NonLocalAllocator::Construct()
{
    mbInitialized       = false;
    mbEnableDebugReads  = false;
    mbEnableDebugWrites = false;
    mMinSplitSize       = kMinAllocSize;

    mpMemcpyFunction          = memcpy;
    mpMemsetFunction          = memset;
    mpMemoryFillCheckFunction = MemoryFillCheck;

    mpLocalAllocationFunction = NULL;
    mpLocalFreeFunction       = NULL;
    mpLocalAllocationContext  = NULL;

    mpLocalDebugAllocationFunction = NULL;
    mpLocalDebugFreeFunction       = NULL;
    mpLocalDebugAllocationContext  = NULL;

    mpMallocFailureFunction        = NULL;
    mpMallocFailureFunctionContext = NULL;
    mnMaxMallocFailureCount        = 4;

    mpAssertionFailureFunction        = &AssertionFailureFunctionDefault;
    mpAssertionFailureFunctionContext = NULL;

    mpTraceFunction        = &TraceFunctionDefault;
    mpTraceFunctionContext = NULL;
    mcTraceFieldDelimiter  = (unsigned char)'\t';
    mcTraceRecordDelimiter = (unsigned char)'\n';

    mbHeapValidationActive = false;

    mAutoHeapValidationLevel       = kHeapValidationLevelNone;
    mnAutoHeapValidationFrequency  = 0;
    mnAutoHeapValidationEventCount = 0;

    mpMutex = NULL;
    memset(mpMutexData, 0, sizeof(mpMutexData));
    SetOption(kOptionEnableThreadSafety, 1); // Thread safety is on by default.

    memset(&mDebugDataInfo, 0, sizeof(mDebugDataInfo));
    mnDebugDataFlags = 0;
    mnCurrentGroupId = 0;

    mfGuardSizeRatio = 0.25f;
    mnMinGuardSize   = 8;
    mnMaxGuardSize   = 10000;

    mnFillFree        = kDefaultFillValueFree;
    mnFillDelayedFree = kDefaultFillValueDelayedFree;
    mnFillNew         = kDefaultFillValueNew;
    mnFillGuard       = kDefaultFillValueGuard;
    mnFillUnusedCore  = kDefaultFillValueUnusedCore;

    mpHookFunction        = NULL;
    mpHookFunctionContext = NULL;

    // (This version leaves the metrics uninitialized.)

    memset(&mHeadCoreBlock, 0, sizeof(mHeadCoreBlock));
    mHeadCoreBlock.mpListNext = &mHeadCoreBlock;
    mHeadCoreBlock.mpListPrev = &mHeadCoreBlock;

    memset(&mCoreBlockFirst, 0, sizeof(mCoreBlockFirst));

    memset(mFreeListArray, 0, sizeof(mFreeListArray));
    for(size_t i = 0; i < kBinCount; i++)
    {
        mFreeListArray[i].mpListNext = &mFreeListArray[i];
        mFreeListArray[i].mpListPrev = &mFreeListArray[i];
    }
}


/**
  \brief Shuts the allocator down.
*/
// 0x830DBD58
NonLocalAllocator::~NonLocalAllocator()
{
    NonLocalAllocator::Shutdown(); // Destructors do not dispatch virtually.
}


/**
  \brief Initializes the allocator: sets the local memory functions (for nodes, the hash table
         and debug data) and adds the first core.
  \param pLocalAllocationFunction  Allocates the bookkeeping (local) memory, or NULL to keep the
                                   current functions.
  \param pLocalFreeFunction        Frees it.
  \param pLocalAllocationContext   Passed to both.
  \param pCore                     The managed (core) memory.
  \param nSize                     Its size.
  \param pCoreFreeFunction         Frees the core at shutdown, or NULL.
  \param pCoreFreeFunctionContext  Passed to it.
  \return                          AddCore's result.
*/
// 0x830CB5D0
bool NonLocalAllocator::Init(LocalAllocationFunction pLocalAllocationFunction, LocalFreeFunction pLocalFreeFunction, void* pLocalAllocationContext,
                             void* pCore, size_t nSize, CoreFreeFunction pCoreFreeFunction, void* pCoreFreeFunctionContext)
{
    mbInitialized = true;

    if(pLocalAllocationFunction)
    {
        SetLocalAllocationFunction(pLocalAllocationFunction, pLocalFreeFunction, pLocalAllocationContext);
        SetLocalDebugAllocationFunction(pLocalAllocationFunction, pLocalFreeFunction, pLocalAllocationContext);
    }

    return AddCore(pCore, nSize, pCoreFreeFunction, pCoreFreeFunctionContext);
}


/**
  \brief Shuts the allocator down: unlinks every core block and frees it through its free
         function. In this version the nodes and the hash table are not freed, and the mutex is
         only forgotten.
  \return  true.
*/
// 0x830D63A0
bool NonLocalAllocator::Shutdown()
{
    if(mbInitialized)
    {
        mbInitialized = false;

        while(mHeadCoreBlock.mpListNext != &mHeadCoreBlock) // While the CoreBlock list is not empty...
        {
            CoreBlock* const pCoreBlock = (CoreBlock*)mHeadCoreBlock.mpListNext;

            pCoreBlock->RemoveFromFreeList(); // Remove pCoreBlock from the mHeadCoreBlock list.

            if(pCoreBlock->mpCoreFreeFunction) // (The raw size field: the in-use bit is passed too.)
                pCoreBlock->mpCoreFreeFunction(this, pCoreBlock->mpBlock, pCoreBlock->mnBlockSize, pCoreBlock->mpCoreFreeFunctionContext);

            if(pCoreBlock != &mCoreBlockFirst) // mCoreBlockFirst is a member, not allocated.
                DeallocateCoreBlock(pCoreBlock);
        }
    }

    if(mpMutex)
        mpMutex = NULL;

    return true;
}


/**
  \brief Sets the functions nodes, core blocks and the hash table are allocated with.
  \param pLocalAllocationFunction  Allocates local memory.
  \param pLocalFreeFunction        Frees it.
  \param pLocalAllocationContext   Passed to both.
*/
// 0x830D6470
void NonLocalAllocator::SetLocalAllocationFunction(LocalAllocationFunction pLocalAllocationFunction,
                                                   LocalFreeFunction pLocalFreeFunction, void* pLocalAllocationContext)
{
    mpLocalAllocationFunction = pLocalAllocationFunction;
    mpLocalFreeFunction       = pLocalFreeFunction;
    mpLocalAllocationContext  = pLocalAllocationContext;

    mHashTable.SetAllocationFunction(this, pLocalAllocationFunction, pLocalFreeFunction, pLocalAllocationContext);
}


/**
  \brief Sets the functions debug data blocks are allocated with.
  \param pLocalAllocationFunction  Allocates local memory.
  \param pLocalFreeFunction        Frees it.
  \param pLocalAllocationContext   Passed to both (the free path passes mpLocalAllocationContext).
*/
// 0x830CB668
void NonLocalAllocator::SetLocalDebugAllocationFunction(LocalAllocationFunction pLocalAllocationFunction,
                                                        LocalFreeFunction pLocalFreeFunction, void* pLocalAllocationContext)
{
    mpLocalDebugAllocationFunction = pLocalAllocationFunction;
    mpLocalDebugFreeFunction       = pLocalFreeFunction;
    mpLocalDebugAllocationContext  = pLocalAllocationContext;
}


/**
  \brief Adds core memory to manage: a CoreBlock (mCoreBlockFirst for the first) and one free
         Node covering it.
  \param pCore                     The memory (16-byte aligned, at least 1024 bytes).
  \param nSize                     Its size.
  \param pCoreFreeFunction         Frees it at shutdown, or NULL.
  \param pCoreFreeFunctionContext  Passed to it.
  \return                          false if the bookkeeping could not be allocated.
*/
// 0x830D6490
bool NonLocalAllocator::AddCore(void* pCore, size_t nSize, CoreFreeFunction pCoreFreeFunction, void* pCoreFreeFunctionContext)
{
    PPMAutoMutex autoMutex(mpMutex);

    PPM_ASSERT(this, pCore != NULL,            kGAErrorSuppliedCoreInvalid, kGAErrorText[kGAErrorSuppliedCoreInvalid], NULL, NULL);  // If this fails, it is the user's fault.
    PPM_ASSERT(this, PPM_IsAligned(pCore, 16), kGAErrorSuppliedCoreInvalid, kGAErrorText[kGAErrorSuppliedCoreInvalid], NULL, pCore); // If this fails, it is the user's fault.
    PPM_ASSERT(this, nSize >= (1024),          kGAErrorSuppliedCoreInvalid, kGAErrorText[kGAErrorSuppliedCoreInvalid], NULL, pCore); // If this fails, it is the user's fault.

    Node* const pNode = AllocateNode(); // New core needs at least the one node that covers it.

    if(pNode)
    {
        // The first core goes into mCoreBlockFirst; later ones get an allocated CoreBlock,
        // appended to the CoreBlock list (headed by mHeadCoreBlock).
        CoreBlock* const pCoreBlock = mCoreBlockFirst.mpBlock ? AllocateCoreBlock() : &mCoreBlockFirst;

        if(pCoreBlock)
        {
            // Set up the CoreBlock
            memset(pCoreBlock, 0, sizeof(CoreBlock));

            pCoreBlock->mpBlock                   = (char*)pCore;
            pCoreBlock->SetSize((size_type)nSize);
            pCoreBlock->mpMemPrev                 = pCoreBlock;
            pCoreBlock->mpMemNext                 = pCoreBlock;
            pCoreBlock->mpCoreFreeFunction        = pCoreFreeFunction;
            pCoreBlock->mpCoreFreeFunctionContext = pCoreFreeFunctionContext;
            pCoreBlock->SetIsInUse(true);
            pCoreBlock->InsertIntoFreeList(mHeadCoreBlock.mpListPrev);

            // Set up the Node
            pNode->mpBlock = (char*)pCore;
            pNode->SetSize((size_type)nSize);
            pNode->mpData      = NULL;
            pNode->mpDebugData = NULL;

            if(mbEnableDebugWrites && mpMemsetFunction)
                mpMemsetFunction(pCore, mnFillFree, nSize); // The free fill, as the node is made a free block below.

            pNode->InsertIntoMemList(pCoreBlock);
            pNode->SetIsInUse(false);
            AddNodeToFreeList(pNode);

            return true;
        }

        DeallocateNode(pNode);
    }

    return false;
}


/**
  \brief Extends a core block by memory that directly follows it: the last node grows if it is
         free, else a new free node covers the extension.
  \param pCore  The core block's memory (as given to AddCore).
  \param nSize  The extension (a multiple of kMinAllocSize).
  \return       false if pCore is no core block or a node could not be allocated.
*/
// 0x830D6708
bool NonLocalAllocator::ExtendCore(void* pCore, size_t nSize)
{
    const bool bIsAligned = PPM_IsAligned(nSize, kMinAllocSize);
#line 308
    PPM_ASSERT(this, bIsAligned, kGAErrorSuppliedCoreInvalid, kGAErrorText[kGAErrorSuppliedCoreInvalid], pCore, &nSize);

    if(bIsAligned)
    {
        for(CoreBlock* pCoreBlock  = (CoreBlock*)mHeadCoreBlock.mpListNext;
                       pCoreBlock != &mHeadCoreBlock;
                       pCoreBlock  = (CoreBlock*)pCoreBlock->mpListNext)
        {
            if(pCoreBlock->mpBlock == (char*)pCore)
            {
                // The last block of this core grows if it is free; else a new node is added.
                Node* const pNodeLast = pCoreBlock->mpMemPrev;

                PPM_ASSERT(this, pNodeLast->mpBlock + pNodeLast->GetSize() == pCoreBlock->mpBlock + pCoreBlock->GetSize(), kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pNodeLast, pNodeLast);

                pCoreBlock->mnBlockSize += (size_type)nSize;

                if(pNodeLast->IsInUse())
                {
                    Node* const pNode = AllocateNode();

                    if(pNode)
                    {
                        pNode->mpDebugData = NULL;
                        pNode->mpBlock     = (pNodeLast->mpBlock + pNodeLast->GetSize());
                        pNode->SetSize((size_type)nSize);
                        pNode->InsertIntoMemList(pNodeLast);
                        pNode->SetIsInUse(false);
                        AddNodeToFreeList(pNode);

                        return true;
                    }
                }
                else
                {
                    pNodeLast->RemoveFromFreeList(); // The free lists are sorted by size, which changes here.
                    pNodeLast->SetSize(pNodeLast->GetSize() + (size_type)nSize);
                    AddNodeToFreeList(pNodeLast);

                    return true;
                }
            }
        }
    }

    return false;
}


/**
  \brief Returns the core block holding an address.
  \param pAddress  The address.
  \return          The core block, or NULL.
*/
// 0x830CB678
NonLocalAllocator::CoreBlock* NonLocalAllocator::FindCoreBlockForAddress(const void* pAddress) const
{
    for(CoreBlock* pCoreBlock  = (CoreBlock*)mHeadCoreBlock.mpListPrev;
                   pCoreBlock != &mHeadCoreBlock;
                   pCoreBlock  = (CoreBlock*)pCoreBlock->mpListPrev)
    {
        // (The raw size field: core blocks carry the in-use bit.)
        if((pAddress >= (void*)pCoreBlock->mpBlock) && (pAddress < ((char*)pCoreBlock->mpBlock + pCoreBlock->mnBlockSize)))
            return pCoreBlock;
    }

    return NULL;
}


/**
  \brief Allocates memory: the debug records of the current settings go to a separate block
         and the guard fill after the user data.
  \param nSize             Bytes.
  \param nAllocationFlags  AllocationFlags.
  \return                  The memory, or NULL.
*/
// 0x830DE550
void* NonLocalAllocator::Malloc(size_t nSize, int nAllocationFlags)
{
#line 378
    PPM_ASSERT(this, nSize < kMaxAllocSize, kGAErrorRequestedSizeTooLarge, kGAErrorText[kGAErrorRequestedSizeTooLarge], NULL, NULL); // If this fails, it is probably the user's fault.

    if(nSize < kMaxAllocSize)
    {
        PPMAutoMutex autoMutex(mpMutex);

        if(mAutoHeapValidationLevel && (++mnAutoHeapValidationEventCount >= mnAutoHeapValidationFrequency))
        {
            mnAutoHeapValidationEventCount = 0;
            ValidateHeap(mAutoHeapValidationLevel);
        }

        GetDebugInfoForAllocation(mDebugDataInfo, nSize, nAllocationFlags, kMinAlignment, 0);
        PPM_ASSERT(this, nSize < (kMaxAllocSize - mDebugDataInfo.mnGuardFillSize), kGAErrorRequestedSizeTooLarge, kGAErrorText[kGAErrorRequestedSizeTooLarge], NULL, NULL); // If this fails, it is probably the user's fault.
        nSize += mDebugDataInfo.mnGuardFillSize;

        // The hook is called with the mutex locked: mDebugDataInfo is in use.
        if(mpHookFunction)
        {
            const HookInfo hookInfo = { this, true, kHookTypeMalloc, kHookSubTypeMalloc, nSize, NULL, 0, nSize, NULL, 0, nAllocationFlags, NULL, NULL, 0 };
            mpHookFunction(&hookInfo, mpHookFunctionContext);
        }

        Node* const pNode = MallocNode(nSize, nAllocationFlags);

        if(pNode)
        {
            AttachDebugDataToNode(mDebugDataInfo, pNode);
            mHashTable.Insert(pNode);
            CollectMetrics(pNode, true);

            // In this version the exit hook is called only for a successful allocation.
            if(mpHookFunction)
            {
                const HookInfo hookInfo = { this, false, kHookTypeMalloc, kHookSubTypeMalloc, nSize, NULL, 0, nSize, NULL, 0, nAllocationFlags, pNode->mpData, NULL, 0 };
                mpHookFunction(&hookInfo, mpHookFunctionContext);
            }

            return pNode->mpData;
        }
    }

    return NULL;
}


/**
  \brief Finds and takes a free node for an allocation: the smallest fitting free block (the
         bins are sorted by size), split if the rest is big enough; with kAllocationFlagPerm the
         highest fitting block, scanning memory from the end. Calls the malloc failure function
         when nothing fits.
  \param nSize             Bytes.
  \param nAllocationFlags  AllocationFlags.
  \return                  The node, or NULL.
*/
// 0x830D6908
NonLocalAllocator::Node* NonLocalAllocator::MallocNode(size_t nSize, int nAllocationFlags)
{
    unsigned        nMallocFailureCount   = 0;
    int             nAllocationFlagsSaved = nAllocationFlags;
    const size_type sizeRequired          = (nSize > kMinAllocSize) ? (size_type)PPM_AlignUp(nSize, kMinAllocSize) : kMinAllocSize;

#line 450
    PPM_ASSERT(this, sizeRequired <= kMaxAllocSize, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);

    MallocTop:

    if((nAllocationFlags & kAllocationFlagPerm) == 0)
    {
        for(unsigned binIndex = GetBinIndex(sizeRequired);
                     binIndex < kBinCount;
                     binIndex++)
        {
            for(Node* pNodeCurrent  =  mFreeListArray[binIndex].mpListNext;
                      pNodeCurrent != &mFreeListArray[binIndex];
                      pNodeCurrent  =  pNodeCurrent->mpListNext)
            {
#line 464
                PPM_ASSERT(this, binIndex == GetBinIndex(pNodeCurrent->GetSize()), kGAErrorInternal, kGAErrorText[kGAErrorInternal], pNodeCurrent, pNodeCurrent);
                PPM_ASSERT(this, pNodeCurrent->IsInUse() == 0, kGAErrorInternal, kGAErrorText[kGAErrorInternal], pNodeCurrent, pNodeCurrent);

                const size_type blockSize = pNodeCurrent->GetSize();

                if(sizeRequired <= blockSize) // If pNodeCurrent can accommodate the request...
                {
                    // kAllocationFlagBestFit can be ignored: the bins are sorted from smallest
                    // to largest, so this is always the best fit.
                    pNodeCurrent->RemoveFromFreeList();
                    pNodeCurrent->SetIsInUse(true);
                    pNodeCurrent->mpData = pNodeCurrent->mpBlock;

#line 478
                    PPM_ASSERT(this, pNodeCurrent->mpData + sizeRequired <= pNodeCurrent->mpBlock + blockSize, kGAErrorInternal, kGAErrorText[kGAErrorInternal], pNodeCurrent, pNodeCurrent);

                    const size_type trailingSpace = (blockSize - sizeRequired);

                    if(trailingSpace >= mMinSplitSize) // If there is enough to split this block...
                    {
                        Node* const pNodeNext = AllocateNode();

                        if(pNodeNext)
                        {
                            pNodeCurrent->SplitNext(sizeRequired, pNodeNext);
                            pNodeNext->SetIsInUse(false);
                            AddNodeToFreeList(pNodeNext);
                        } // Else out of nodes: the block is used whole.
                    }

                    PPM_ASSERT(this, pNodeCurrent->GetSize() >= kMinAllocSize, kGAErrorInternal, kGAErrorText[kGAErrorInternal], pNodeCurrent, pNodeCurrent);
                    PPM_ASSERT(this, PPM_IsAligned(pNodeCurrent->mpBlock, kMinAlignment), kGAErrorInternal, kGAErrorText[kGAErrorInternal], pNodeCurrent, pNodeCurrent);

                    return pNodeCurrent;
                }
            }
        }
    }
    else
    {
        // Semi-permanent memory goes high: scan memory, not the free lists, from the last core
        // block and its last node backwards, and take the end of the first block that fits.
        for(CoreBlock* pCoreBlock  = (CoreBlock*)mHeadCoreBlock.mpListPrev;
                       pCoreBlock != &mHeadCoreBlock;
                       pCoreBlock  = (CoreBlock*)pCoreBlock->mpListPrev)
        {
            for(Node* pNodeCurrent  = pCoreBlock->mpMemPrev;
                      pNodeCurrent != pCoreBlock;
                      pNodeCurrent  = pNodeCurrent->mpMemPrev)
            {
                if(!pNodeCurrent->IsInUse())
                {
                    const size_type blockSize = pNodeCurrent->GetSize();

                    if(sizeRequired <= blockSize) // If pNodeCurrent can accommodate the request...
                    {
                        pNodeCurrent->RemoveFromFreeList();
                        pNodeCurrent->SetIsInUse(true);
                        pNodeCurrent->mpData = pNodeCurrent->mpBlock + blockSize - sizeRequired;

                        // Possibly split off leading memory.
                        const size_type leadingSpace = (size_type)(pNodeCurrent->mpData - pNodeCurrent->mpBlock);
                        PPM_ASSERT(this, leadingSpace <= pNodeCurrent->GetSize(), kGAErrorInternal, kGAErrorText[kGAErrorInternal], pNodeCurrent, pNodeCurrent);
                        PPM_ASSERT(this, PPM_IsAligned(leadingSpace, kMinAlignment), kGAErrorInternal, kGAErrorText[kGAErrorInternal], pNodeCurrent, pNodeCurrent);

                        if(leadingSpace >= mMinSplitSize) // If there is enough to split this block...
                        {
                            Node* const pNodePrev = AllocateNode();

                            if(pNodePrev)
                            {
                                pNodeCurrent->SplitPrev(leadingSpace, pNodePrev);
                                pNodePrev->SetIsInUse(false);
                                AddNodeToFreeList(pNodePrev);
                            } // Else out of nodes: the block is used whole.
                        }

                        PPM_ASSERT(this, pNodeCurrent->GetSize() >= kMinAllocSize, kGAErrorInternal, kGAErrorText[kGAErrorInternal], pNodeCurrent, pNodeCurrent);
                        PPM_ASSERT(this, PPM_IsAligned(pNodeCurrent->mpBlock, kMinAlignment), kGAErrorInternal, kGAErrorText[kGAErrorInternal], pNodeCurrent, pNodeCurrent);

                        return pNodeCurrent;
                    }
                }
            }
        }
    }

    // There was no free memory.
    if(mpMallocFailureFunction && (++nMallocFailureCount < mnMaxMallocFailureCount))
    {
        // The callback is called with the mutex fully unlocked (it is locked here, so its lock
        // count can be read).
        int i, nSavedLockCount = PPMMutexGetLockCount(mpMutex);
        for(i = 0; i < nSavedLockCount; i++)
            PPMMutexUnlock(mpMutex);

        const bool bResult = mpMallocFailureFunction(this, nSize, sizeRequired, mpMallocFailureFunctionContext);

        for(i = 0; i < nSavedLockCount; i++)
            PPMMutexLock(mpMutex);

        if(bResult)
        {
            nAllocationFlags = nAllocationFlagsSaved;
            goto MallocTop;
        }
    }

    return NULL;
}


/**
  \brief Returns the free-list bin of a block size: log2(size) - kFirstBinPower, within 0 and
         kBinCount - 1.
  \param blockSize  The block size.
  \return           The bin index.
*/
// 0x830CB6C0
unsigned int NonLocalAllocator::GetBinIndex(size_type blockSize)
{
    // Maps 64, 128, 256, ... to bins 0, 1, 2, ... (smaller sizes to bin 0).
    size_type binIndex = PPM_Log2(blockSize);

    if(binIndex < kFirstBinPower)
        binIndex = kFirstBinPower;

    binIndex -= kFirstBinPower;

    if(binIndex >= kBinCount)
        binIndex = (kBinCount - 1);

    return binIndex;
}


/**
  \brief Enters an allocated node in the table (keyed by its user address), growing the table
         when it is half full (a failed rehash keeps the old table).
  \param pNode  The node.
*/
// 0x830D6F80
void NonLocalAllocator::HashTable::Insert(Node* pNode)
{
    if((4 * (mnElementCount + 1)) >= (2 * mnBucketCount)) // If we should expand the table...
    {
        size_t nNewBucketCount = (2 * mnBucketCount) + 1;

        if(nNewBucketCount < mnBucketCountMin)
           nNewBucketCount = mnBucketCountMin;

        ReHash(nNewBucketCount);
    }

    const size_t h = Hash(pNode->mpData);

    pNode->mpListNext = mpBucketArray[h];
    mpBucketArray[h]  = pNode;
    mnElementCount++;
}


/**
  \brief Frees memory: frees its debug data, writes the free fill, and returns the node to the
         free lists, coalesced with free neighbours.
  \param pData  The memory, or NULL.
*/
// 0x830D7030
void NonLocalAllocator::Free(void* pData)
{
    if(pData)
    {
        if(mpHookFunction)
        {
            const HookInfo hookInfo = { this, true, kHookTypeFree, kHookSubTypeNone, 0, pData, 0, 0, NULL, 0, 0, NULL, NULL, 0 };
            mpHookFunction(&hookInfo, mpHookFunctionContext);
        }

        {
            PPMAutoMutex autoMutex(mpMutex);

            if(mAutoHeapValidationLevel && (++mnAutoHeapValidationEventCount >= mnAutoHeapValidationFrequency))
            {
                mnAutoHeapValidationEventCount = 0;
                ValidateHeap(mAutoHeapValidationLevel);
            }

            Node* pNode = mHashTable.Find(pData);
            PPM_ASSERT(this, pNode, kGAErrorBadUserPtr, kGAErrorText[kGAErrorBadUserPtr], pData, pData);

            if(pNode)
            {
                CollectMetrics(pNode, false);
                mHashTable.Remove(pNode);

                if(pNode->mpDebugData)
                {
                    DebugDataLengthType blockSize;

                    memcpy(&blockSize, pNode->mpDebugData, sizeof(blockSize));
                    mpLocalDebugFreeFunction(this, pNode->mpDebugData, blockSize, mpLocalAllocationContext);
                    pNode->mpDebugData = NULL;
                }

                if(mbEnableDebugWrites && mpMemsetFunction)
                    mpMemsetFunction(pNode->mpBlock, mnFillFree, pNode->GetSize());

                pNode->SetIsInUse(false);

                if(!pNode->mpMemNext->IsInUse())
                {
                    Node* const pNodeNext = pNode->CoalesceWithNext(pNode->mpMemNext);
                    pNodeNext->RemoveFromFreeList();
                    DeallocateNode(pNodeNext);
                }

                if(!pNode->mpMemPrev->IsInUse())
                {
                    pNode = pNode->mpMemPrev;
                    pNode->RemoveFromFreeList(); // Coalescing moves it within the free lists.

                    Node* const pNodeNext = pNode->CoalesceWithNext(pNode->mpMemNext); // The freed node, which is in no free list.
                    DeallocateNode(pNodeNext);
                }

                AddNodeToFreeList(pNode);
            }
        }

        if(mpHookFunction)
        {
            const HookInfo hookInfo = { this, false, kHookTypeFree, kHookSubTypeNone, 0, pData, 0, 0, NULL, 0, 0, NULL, NULL, 0 };
            mpHookFunction(&hookInfo, mpHookFunctionContext);
        }
    }
}


/**
  \brief Removes the node of a user address from the table.
  \param pData  The user address.
  \return       The node, or NULL.
*/
// 0x830CB708
NonLocalAllocator::Node* NonLocalAllocator::HashTable::Remove(const void* pData)
{
    if(mpBucketArray)
    {
        const size_t h = Hash(pData);

        for(Node* pNode = mpBucketArray[h], *pPrev = NULL;
                  pNode;
                  pNode = pNode->mpListNext)
        {
            if(pNode->mpData == pData) // If we found our node...
            {
                if(pPrev)
                    pPrev->mpListNext = pNode->mpListNext;
                else
                    mpBucketArray[h] = pNode->mpListNext;

                mnElementCount--;

                return pNode;
            }

            pPrev = pNode;
        }
    }

    return NULL;
}


/**
  \brief Puts a free node into its bin, before the first node at least as big.
  \param pNode  The node.
*/
// 0x830CB7A0
void NonLocalAllocator::AddNodeToFreeList(Node* pNode)
{
#line 766
    PPM_ASSERT(this, (pNode->IsInUse() == 0) && (pNode->mpDebugData == NULL), kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pNode, pNode);

    const size_type blockSize = pNode->GetSize();
    const unsigned  binIndex  = GetBinIndex(blockSize);

    Node* pNodeCurrent;
    Node* pNodePrev;

    for(pNodeCurrent  = mFreeListArray[binIndex].mpListNext, pNodePrev = &mFreeListArray[binIndex];
        pNodeCurrent != &mFreeListArray[binIndex] && (blockSize > pNodeCurrent->GetSize()); // > rather than >=
        pNodeCurrent  = pNodeCurrent->mpListNext)
    {
        pNodePrev = pNodeCurrent;
    }

    pNode->InsertIntoFreeList(pNodePrev);
}


/**
  \brief Allocates aligned memory (a plain Malloc when the alignment is the minimum one).
  \param nSize             Bytes.
  \param nAlignment        The alignment (a power of 2).
  \param nAlignmentOffset  The offset into the block that is to be aligned (a multiple of
                           kMinAlignment).
  \param nAllocationFlags  AllocationFlags.
  \return                  The memory, or NULL.
*/
// 0x830DE7F0
void* NonLocalAllocator::MallocAligned(size_t nSize, size_t nAlignment, size_t nAlignmentOffset, int nAllocationFlags)
{
#line 787
    PPM_ASSERT(this, nSize < kMaxAllocSize,                           kGAErrorRequestedSizeTooLarge,     kGAErrorText[kGAErrorRequestedSizeTooLarge],     &nSize,      &nAlignment);       // If this fails, it is probably the user's fault.
    PPM_ASSERT(this, (nAlignment == 0) || PPM_IsPowerOf2(nAlignment), kGAErrorRequestedAlignmentInvalid, kGAErrorText[kGAErrorRequestedAlignmentInvalid], &nAlignment, &nAlignmentOffset);
    PPM_ASSERT(this, nAlignment <= 0x10000000,                        kGAErrorRequestedAlignmentInvalid, kGAErrorText[kGAErrorRequestedAlignmentInvalid], &nAlignment, &nAlignmentOffset);
    PPM_ASSERT(this, (nAlignmentOffset % kMinAlignment) == 0,         kGAErrorRequestedAlignmentInvalid, kGAErrorText[kGAErrorRequestedAlignmentInvalid], &nAlignment, &nAlignmentOffset); // If this fails, the user is at fault.
    PPM_ASSERT(this, nAlignmentOffset <= 0x10000000,                  kGAErrorRequestedAlignmentInvalid, kGAErrorText[kGAErrorRequestedAlignmentInvalid], &nAlignment, &nAlignmentOffset);

    if(nSize < kMaxAllocSize)
    {
        if((nAlignment > kMinAlignment) || nAlignmentOffset) // If an aligned allocation is really needed...
        {
            PPMAutoMutex autoMutex(mpMutex);

            if(mAutoHeapValidationLevel && (++mnAutoHeapValidationEventCount >= mnAutoHeapValidationFrequency))
            {
                mnAutoHeapValidationEventCount = 0;
                ValidateHeap(mAutoHeapValidationLevel);
            }

            GetDebugInfoForAllocation(mDebugDataInfo, nSize, nAllocationFlags, nAlignment, nAlignmentOffset);
            PPM_ASSERT(this, nSize < (kMaxAllocSize - mDebugDataInfo.mnGuardFillSize), kGAErrorRequestedSizeTooLarge, kGAErrorText[kGAErrorRequestedSizeTooLarge], NULL, NULL); // If this fails, it is probably the user's fault.
            nSize += mDebugDataInfo.mnGuardFillSize;

            if(mpHookFunction)
            {
                const HookInfo hookInfo = { this, true, kHookTypeMalloc, kHookSubTypeMallocAligned, nSize, NULL, 0, nSize, NULL, nAlignment, nAllocationFlags, NULL, NULL, nAlignmentOffset };
                mpHookFunction(&hookInfo, mpHookFunctionContext);
            }

            Node* const pNode = MallocNodeAligned(nSize, nAlignment, nAlignmentOffset, nAllocationFlags);

            if(pNode)
            {
                AttachDebugDataToNode(mDebugDataInfo, pNode);
                mHashTable.Insert(pNode);
                CollectMetrics(pNode, true);

                if(mpHookFunction)
                {
                    const HookInfo hookInfo = { this, false, kHookTypeMalloc, kHookSubTypeMallocAligned, nSize, NULL, 0, nSize, NULL, nAlignment, nAllocationFlags, pNode->mpData, NULL, nAlignmentOffset };
                    mpHookFunction(&hookInfo, mpHookFunctionContext);
                }

                return pNode->mpData;
            }
        }
        else
            return Malloc(nSize, nAllocationFlags);
    }

    return NULL;
}


/**
  \brief Finds and takes a free node for an aligned allocation: first a block big enough to
         align within (or, with kAllocationFlagBestFit, one already aligned), split before and
         after the aligned data; with kAllocationFlagPerm the highest fitting block. Retries
         without best fit, then calls the malloc failure function.
  \param nSize             Bytes.
  \param nAlignment        The alignment (a power of 2).
  \param nAlignmentOffset  The offset into the block that is to be aligned.
  \param nAllocationFlags  AllocationFlags.
  \return                  The node, or NULL.
*/
// 0x830D7310
NonLocalAllocator::Node* NonLocalAllocator::MallocNodeAligned(size_t nSize, size_t nAlignment, size_t nAlignmentOffset, int nAllocationFlags)
{
    unsigned  nMallocFailureCount   = 0;
    int       nAllocationFlagsSaved = nAllocationFlags;
    size_type sizeRequired;

    if(nSize >= kMinAllocSize)
        nSize = PPM_AlignUp(nSize, kMinAlignment);
    else
        nSize = kMinAllocSize;

    if(nAlignment < kMinAllocSize)
        nAlignment = kMinAllocSize;

    MallocTop:

    if((nAllocationFlags & kAllocationFlagPerm) == 0)
    {
        if(nAllocationFlags & kAllocationFlagBestFit)
        {
            // Look for a block that is aligned as it is (it may be in a smaller bin than the
            // size below).
            sizeRequired = (size_type)nSize;
        }
        else
        {
            // The most that size, alignment and offset can need. (A free block smaller than this
            // that could still be aligned is not considered.)
            sizeRequired = (size_type)PPM_AlignUp(nSize + nAlignment + nAlignmentOffset, kMinAlignment);
        }

        if(sizeRequired >= nSize) // If the size above didn't wrap around...
        {
            for(unsigned binIndex = GetBinIndex(sizeRequired);
                         binIndex < kBinCount;
                         binIndex++)
            {
                for(Node* pNodeCurrent  =  mFreeListArray[binIndex].mpListNext;
                          pNodeCurrent != &mFreeListArray[binIndex];
                          pNodeCurrent  =  pNodeCurrent->mpListNext)
                {
                    const size_type blockSize = pNodeCurrent->GetSize();

                    if(sizeRequired <= blockSize) // If the size is right...
                    {
                        // Without best fit the block was over-sized and can always be aligned
                        // within; with it the block itself must have the alignment.
                        if(((nAllocationFlags & kAllocationFlagBestFit) == 0) ||
                            PPM_IsAligned(pNodeCurrent->mpBlock + nAlignmentOffset, nAlignment))
                        {
                            // Leading or trailing memory may be split off below.
#line 905
                            PPM_ASSERT(this, PPM_IsAligned(pNodeCurrent->mpBlock, kMinAlignment), kGAErrorInternal, kGAErrorText[kGAErrorInternal], pNodeCurrent, pNodeCurrent);

                            // Set up pNodeCurrent
                            pNodeCurrent->RemoveFromFreeList();
                            pNodeCurrent->SetIsInUse(true);
                            pNodeCurrent->mpData = (char*)((intptr_t)(pNodeCurrent->mpBlock + nAlignmentOffset + (nAlignment - 1)) & -(intptr_t)nAlignment) - nAlignmentOffset;

#line 912
                            PPM_ASSERT(this, pNodeCurrent->mpData >= pNodeCurrent->mpBlock, kGAErrorInternal, kGAErrorText[kGAErrorInternal], pNodeCurrent, pNodeCurrent);
                            PPM_ASSERT(this, pNodeCurrent->mpData + nSize <= pNodeCurrent->mpBlock + blockSize, kGAErrorInternal, kGAErrorText[kGAErrorInternal], pNodeCurrent, pNodeCurrent);
                            PPM_ASSERT(this, PPM_IsAligned(pNodeCurrent->mpData + nAlignmentOffset, nAlignment), kGAErrorInternal, kGAErrorText[kGAErrorInternal], pNodeCurrent, pNodeCurrent);

                            // Possibly split off trailing memory.
                            const size_type trailingSpace = (size_type)((pNodeCurrent->mpBlock + blockSize) - (pNodeCurrent->mpData + nSize));
#line 918
                            PPM_ASSERT(this, trailingSpace <= blockSize, kGAErrorInternal, kGAErrorText[kGAErrorInternal], pNodeCurrent, pNodeCurrent);

                            if(trailingSpace >= mMinSplitSize) // If there is enough to split this block...
                            {
                                Node* const pNodeNext = AllocateNode();

                                if(pNodeNext)
                                {
                                    pNodeCurrent->SplitNext(blockSize - trailingSpace, pNodeNext);
                                    pNodeNext->SetIsInUse(false);
                                    AddNodeToFreeList(pNodeNext);
                                } // Else out of nodes: the trailing memory stays in the block.
                            }

                            // Possibly split off leading memory.
                            const size_type leadingSpace = (size_type)(pNodeCurrent->mpData - pNodeCurrent->mpBlock);
                            PPM_ASSERT(this, leadingSpace <= pNodeCurrent->GetSize(), kGAErrorInternal, kGAErrorText[kGAErrorInternal], pNodeCurrent, pNodeCurrent);
                            PPM_ASSERT(this, PPM_IsAligned(leadingSpace, kMinAlignment), kGAErrorInternal, kGAErrorText[kGAErrorInternal], pNodeCurrent, pNodeCurrent);

                            if(leadingSpace >= mMinSplitSize) // If there is enough to split this block...
                            {
                                Node* const pNodePrev = AllocateNode();

                                if(pNodePrev)
                                {
                                    pNodeCurrent->SplitPrev(leadingSpace, pNodePrev);
                                    pNodePrev->SetIsInUse(false);
                                    AddNodeToFreeList(pNodePrev);
                                } // Else out of nodes: the leading memory stays in the block.
                            }

                            PPM_ASSERT(this, pNodeCurrent->GetSize() >= kMinAllocSize, kGAErrorInternal, kGAErrorText[kGAErrorInternal], pNodeCurrent, pNodeCurrent);
                            PPM_ASSERT(this, PPM_IsAligned(pNodeCurrent->mpData + nAlignmentOffset, nAlignment), kGAErrorInternal, kGAErrorText[kGAErrorInternal], pNodeCurrent, pNodeCurrent);

                            return pNodeCurrent;
                        }
                    }
                }
            }
        }

        // Nothing found: retry without best fit before giving up.
        if(nAllocationFlags & kAllocationFlagBestFit)
        {
            nAllocationFlags &= ~kAllocationFlagBestFit;
            goto MallocTop;
        }
    }
    else
    {
        // Semi-permanent memory goes high: scan memory, not the free lists, from the last core
        // block and its last node backwards, and align within the end of the first block that
        // fits.
        sizeRequired = (size_type)PPM_AlignUp(nSize + nAlignment + nAlignmentOffset, kMinAlignment); // The most that size, alignment and offset can need.

        for(CoreBlock* pCoreBlock  = (CoreBlock*)mHeadCoreBlock.mpListPrev;
                       pCoreBlock != &mHeadCoreBlock;
                       pCoreBlock  = (CoreBlock*)pCoreBlock->mpListPrev)
        {
            for(Node* pNodeCurrent  = pCoreBlock->mpMemPrev;
                      pNodeCurrent != pCoreBlock;
                      pNodeCurrent  = pNodeCurrent->mpMemPrev)
            {
                if(!pNodeCurrent->IsInUse())
                {
                    const size_type blockSize = pNodeCurrent->GetSize();

                    if(sizeRequired <= blockSize) // If pNodeCurrent can accommodate the request...
                    {
                        pNodeCurrent->RemoveFromFreeList();
                        pNodeCurrent->SetIsInUse(true);

                        // The data as high as possible; if aligning it pushed it past the end,
                        // from the end less the most that alignment can need.
                        pNodeCurrent->mpData = (char*)((intptr_t)(pNodeCurrent->mpBlock + blockSize - nSize + nAlignmentOffset + (nAlignment - 1)) & -(intptr_t)nAlignment) - nAlignmentOffset;

                        if((pNodeCurrent->mpData + nSize) > (pNodeCurrent->mpBlock + blockSize))
                            pNodeCurrent->mpData = (char*)((intptr_t)(pNodeCurrent->mpBlock + blockSize - sizeRequired + nAlignmentOffset + (nAlignment - 1)) & -(intptr_t)nAlignment) - nAlignmentOffset;

                        PPM_ASSERT(this, pNodeCurrent->mpData >= pNodeCurrent->mpBlock, kGAErrorInternal, kGAErrorText[kGAErrorInternal], pNodeCurrent, pNodeCurrent);
                        PPM_ASSERT(this, pNodeCurrent->mpData + nSize <= pNodeCurrent->mpBlock + blockSize, kGAErrorInternal, kGAErrorText[kGAErrorInternal], pNodeCurrent, pNodeCurrent);
                        PPM_ASSERT(this, PPM_IsAligned(pNodeCurrent->mpData + nAlignmentOffset, nAlignment), kGAErrorInternal, kGAErrorText[kGAErrorInternal], pNodeCurrent, pNodeCurrent);

                        // Possibly split off trailing memory.
                        const size_type trailingSpace = (size_type)((pNodeCurrent->mpBlock + blockSize) - (pNodeCurrent->mpData + nSize));
                        PPM_ASSERT(this, trailingSpace <= blockSize, kGAErrorInternal, kGAErrorText[kGAErrorInternal], pNodeCurrent, pNodeCurrent);

                        if(trailingSpace >= mMinSplitSize) // If there is enough to split this block...
                        {
                            Node* const pNodeNext = AllocateNode();

                            if(pNodeNext)
                            {
                                pNodeCurrent->SplitNext(blockSize - trailingSpace, pNodeNext);
                                pNodeNext->SetIsInUse(false);
                                AddNodeToFreeList(pNodeNext);
                            } // Else out of nodes: the trailing memory stays in the block.
                        }

                        // Possibly split off leading memory.
                        const size_type leadingSpace = (size_type)(pNodeCurrent->mpData - pNodeCurrent->mpBlock);
                        PPM_ASSERT(this, leadingSpace <= pNodeCurrent->GetSize(), kGAErrorInternal, kGAErrorText[kGAErrorInternal], pNodeCurrent, pNodeCurrent);
                        PPM_ASSERT(this, PPM_IsAligned(leadingSpace, kMinAlignment), kGAErrorInternal, kGAErrorText[kGAErrorInternal], pNodeCurrent, pNodeCurrent);

                        if(leadingSpace >= mMinSplitSize) // If there is enough to split this block...
                        {
                            Node* const pNodePrev = AllocateNode();

                            if(pNodePrev)
                            {
                                pNodeCurrent->SplitPrev(leadingSpace, pNodePrev);
                                pNodePrev->SetIsInUse(false);
                                AddNodeToFreeList(pNodePrev);
                            } // Else out of nodes: the leading memory stays in the block.
                        }

                        PPM_ASSERT(this, pNodeCurrent->GetSize() >= kMinAllocSize, kGAErrorInternal, kGAErrorText[kGAErrorInternal], pNodeCurrent, pNodeCurrent);
                        PPM_ASSERT(this, PPM_IsAligned(pNodeCurrent->mpData + nAlignmentOffset, nAlignment), kGAErrorInternal, kGAErrorText[kGAErrorInternal], pNodeCurrent, pNodeCurrent);

                        return pNodeCurrent;
                    }
                }
            }
        }

        // Retry without Perm, with best fit.
        nAllocationFlags &= ~kAllocationFlagPerm;
        nAllocationFlags |=  kAllocationFlagBestFit;
        goto MallocTop;
    }

    // There was no free memory. Call the malloc failure function (not too often, and not for a
    // size that wrapped around).
    if(mpMallocFailureFunction && (++nMallocFailureCount < mnMaxMallocFailureCount) && (sizeRequired >= nSize))
    {
        int i, nSavedLockCount = PPMMutexGetLockCount(mpMutex); // It is locked, so this is safe.
        for(i = 0; i < nSavedLockCount; i++)
            PPMMutexUnlock(mpMutex);

        const bool bResult = mpMallocFailureFunction(this, nSize, sizeRequired, mpMallocFailureFunctionContext);

        for(i = 0; i < nSavedLockCount; i++)
            PPMMutexLock(mpMutex);

        if(bResult)
        {
            nAllocationFlags = nAllocationFlagsSaved;
            goto MallocTop;
        }
    }

    return NULL;
}


/**
  \brief Allocates several aligned blocks, all or none.
  \param count                  How many.
  \param pSizeArray             Their sizes.
  \param pAlignmentArray        Their alignments.
  \param pAlignmentOffsetArray  Their alignment offsets.
  \param pResultArray           Receives the blocks.
  \param nAllocationFlags       AllocationFlags.
  \return                       pResultArray, or NULL (with nothing allocated).
*/
// 0x830CB8E8
void** NonLocalAllocator::MallocMultiple(size_t count, const size_t* pSizeArray, const size_t* pAlignmentArray,
                                         const size_t* pAlignmentOffsetArray, void* pResultArray[], int nAllocationFlags)
{
    size_t i;

    for(i = 0; i < count; i++)
    {
        pResultArray[i] = MallocAligned(pSizeArray[i], pAlignmentArray[i], pAlignmentOffsetArray[i], nAllocationFlags);

        if(pResultArray[i] == NULL)
            break;
    }

    if(i == count) // If all requests could be satisfied...
        return pResultArray;

    for(size_t j = 0; j < i; j++)
        Free(pResultArray[j]);

    return NULL;
}


/**
  \brief Reallocates memory: growing moves the data to a new node (with the debug data);
         shrinking keeps the block and widens the guard fill. A NULL pointer is a Malloc.
  \param pData             The memory, or NULL.
  \param nNewSize          The new size.
  \param nAllocationFlags  AllocationFlags.
  \return                  The new memory; NULL when growing failed, and (in this version) also
                           after shrinking.
*/
// 0x830D7DA0
void* NonLocalAllocator::Realloc(void* pData, size_t nNewSize, int nAllocationFlags)
{
    void* pReturnValue = NULL;

    if(pData)
    {
        PPMAutoMutex autoMutex(mpMutex);

        if(mAutoHeapValidationLevel && (++mnAutoHeapValidationEventCount >= mnAutoHeapValidationFrequency))
        {
            mnAutoHeapValidationEventCount = 0;
            ValidateHeap(mAutoHeapValidationLevel);
        }

        Node* pNode = mHashTable.Find(pData);
        PPM_ASSERT(this, pNode, kGAErrorBadUserPtr, kGAErrorText[kGAErrorBadUserPtr], pData, pData);

        if(pNode)
        {
            const size_t guardSize    = GetGuardSize(pNode);
            const size_t userSize     = (pNode->GetUserSize() - guardSize);
            const size_t newSizeTotal = nNewSize + guardSize;

            if(mpHookFunction)
            {
                const HookInfo hookInfo = { this, true, kHookTypeMalloc, kHookSubTypeRealloc, newSizeTotal, pData, 0, newSizeTotal, NULL, 0, nAllocationFlags, NULL, NULL, 0 };
                mpHookFunction(&hookInfo, mpHookFunctionContext);
            }

            if(nNewSize > userSize) // If we need to grow...
            {
                // A new node gets the data and the debug data; the old one is freed.
                Node* const pNodeNew = MallocNode(newSizeTotal, nAllocationFlags);

                if(pNodeNew)
                {
                    pNodeNew->mpDebugData = pNode->mpDebugData;
                    pNode->mpDebugData    = NULL;

                    if(mpMemcpyFunction)
                        mpMemcpyFunction(pNodeNew->mpData, pNode->mpData, userSize);

                    if(mbEnableDebugWrites && mpMemsetFunction)
                        WriteGuardFill(pNodeNew, guardSize);

                    mHashTable.Insert(pNodeNew);
                    Free(pData);
                    CollectMetrics(pNodeNew, true);

                    pReturnValue = pNodeNew->mpData;
                }
            }
            else if(nNewSize < userSize) // Else we need to shrink...
            {
                // The node stays as it is, the guard fill grows over the freed user space.
                CollectMetrics(pNode, false);

                if(mbEnableDebugWrites)
                    SetGuardSize(pNode, guardSize + (userSize - nNewSize), pNode->mpData + nNewSize, true);

                CollectMetrics(pNode, true);
            }
            else // Else there is nothing to do.
                pReturnValue = pData;

            if(mpHookFunction)
            {
                const HookInfo hookInfo = { this, false, kHookTypeMalloc, kHookSubTypeRealloc, nNewSize, pData, 0, nNewSize, NULL, 0, nAllocationFlags, pReturnValue, NULL, 0 };
                mpHookFunction(&hookInfo, mpHookFunctionContext);
            }
        }
    }
    else
        pReturnValue = Malloc(nNewSize, nAllocationFlags); // Reallocating NULL is a Malloc.

    return pReturnValue;
}


/**
  \brief Aligned reallocation: not implemented.
  \return  NULL.
*/
// 0x830CB9B8
void* NonLocalAllocator::ReallocAligned(void* /*p*/, size_t /*nNewSize*/, size_t /*nAlignment*/, size_t /*nAlignmentOffset*/, int /*nAllocationFlags*/)
{
    return NULL;
}


/**
  \brief Malloc with a name, a place and extra debug records for this allocation.
  \param nSize             Bytes.
  \param nAllocationFlags  AllocationFlags.
  \param nDebugDataFlags   Extra debug records (bits by DebugDataId).
  \param pName             The allocation's name, or NULL.
  \param pFile             The allocating file, or NULL.
  \param nLine             The allocating line.
  \return                  The memory, or NULL.
*/
// 0x830D80B0
void* NonLocalAllocator::MallocDebug(size_t nSize, int nAllocationFlags, unsigned nDebugDataFlags, const char* pName, const char* pFile, int nLine)
{
    PPMAutoMutex autoMutex(mpMutex);

    mDebugDataInfo.mnNextDebugDataFlags = nDebugDataFlags;
    mDebugDataInfo.mpNextAllocationName = pName;
    mDebugDataInfo.mpNextAllocationFile = pFile;
    mDebugDataInfo.mnNextAllocationLine = nLine;

    void* const pResult = Malloc(nSize, nAllocationFlags);

    mDebugDataInfo.mnNextDebugDataFlags = 0;
    mDebugDataInfo.mpNextAllocationName = NULL;
    mDebugDataInfo.mpNextAllocationFile = NULL;

    return pResult;
}


/**
  \brief MallocAligned with a name, a place and extra debug records for this allocation.
  \param nSize             Bytes.
  \param nAlignment        The alignment.
  \param nAlignmentOffset  The alignment offset.
  \param nAllocationFlags  AllocationFlags.
  \param nDebugDataFlags   Extra debug records (bits by DebugDataId).
  \param pName             The allocation's name, or NULL.
  \param pFile             The allocating file, or NULL.
  \param nLine             The allocating line.
  \return                  The memory, or NULL.
*/
// 0x830D8160
void* NonLocalAllocator::MallocAlignedDebug(size_t nSize, size_t nAlignment, size_t nAlignmentOffset, int nAllocationFlags,
                                            unsigned nDebugDataFlags, const char* pName, const char* pFile, int nLine)
{
    PPMAutoMutex autoMutex(mpMutex);

    mDebugDataInfo.mnNextDebugDataFlags = nDebugDataFlags;
    mDebugDataInfo.mpNextAllocationName = pName;
    mDebugDataInfo.mpNextAllocationFile = pFile;
    mDebugDataInfo.mnNextAllocationLine = nLine;

    void* const pResult = MallocAligned(nSize, nAlignment, nAlignmentOffset, nAllocationFlags);

    mDebugDataInfo.mnNextDebugDataFlags = 0;
    mDebugDataInfo.mpNextAllocationName = NULL;
    mDebugDataInfo.mpNextAllocationFile = NULL;

    return pResult;
}


/**
  \brief MallocMultiple with a name, a place and extra debug records for these allocations.
  \param count                  How many.
  \param pSizeArray             Their sizes.
  \param pAlignmentArray        Their alignments.
  \param pAlignmentOffsetArray  Their alignment offsets.
  \param pResultArray           Receives the blocks.
  \param nAllocationFlags       AllocationFlags.
  \param nDebugDataFlags        Extra debug records (bits by DebugDataId).
  \param pName                  The allocations' name, or NULL.
  \param pFile                  The allocating file, or NULL.
  \param nLine                  The allocating line.
  \return                       pResultArray, or NULL.
*/
// 0x830D8220
void** NonLocalAllocator::MallocMultipleDebug(size_t count, const size_t* pSizeArray, const size_t* pAlignmentArray,
                                              const size_t* pAlignmentOffsetArray, void* pResultArray[], int nAllocationFlags,
                                              unsigned nDebugDataFlags, const char* pName, const char* pFile, int nLine)
{
    PPMAutoMutex autoMutex(mpMutex);

    mDebugDataInfo.mnNextDebugDataFlags = nDebugDataFlags;
    mDebugDataInfo.mpNextAllocationName = pName;
    mDebugDataInfo.mpNextAllocationFile = pFile;
    mDebugDataInfo.mnNextAllocationLine = nLine;

    void** const pResult = MallocMultiple(count, pSizeArray, pAlignmentArray, pAlignmentOffsetArray, pResultArray, nAllocationFlags);

    mDebugDataInfo.mnNextDebugDataFlags = 0;
    mDebugDataInfo.mpNextAllocationName = NULL;
    mDebugDataInfo.mpNextAllocationFile = NULL;

    return pResult;
}


/**
  \brief Realloc with a name, a place and extra debug records for a new allocation.
  \param p                 The memory, or NULL.
  \param nNewSize          The new size.
  \param nAllocationFlags  AllocationFlags.
  \param nDebugDataFlags   Extra debug records (bits by DebugDataId).
  \param pName             The allocation's name, or NULL.
  \param pFile             The allocating file, or NULL.
  \param nLine             The allocating line.
  \return                  The memory, or NULL.
*/
// 0x830D82F0
void* NonLocalAllocator::ReallocDebug(void* p, size_t nNewSize, int nAllocationFlags,
                                      unsigned nDebugDataFlags, const char* pName, const char* pFile, int nLine)
{
    PPMAutoMutex autoMutex(mpMutex);

    mDebugDataInfo.mnNextDebugDataFlags = nDebugDataFlags;
    mDebugDataInfo.mpNextAllocationName = pName;
    mDebugDataInfo.mpNextAllocationFile = pFile;
    mDebugDataInfo.mnNextAllocationLine = nLine;

    void* const pResult = Realloc(p, nNewSize, nAllocationFlags);

    mDebugDataInfo.mnNextDebugDataFlags = 0;
    mDebugDataInfo.mpNextAllocationName = NULL;
    mDebugDataInfo.mpNextAllocationFile = NULL;

    return pResult;
}


/**
  \brief ReallocAligned with a name, a place and extra debug records.
  \param p                 The memory, or NULL.
  \param nNewSize          The new size.
  \param nAlignment        The alignment.
  \param nAlignmentOffset  The alignment offset.
  \param nAllocationFlags  AllocationFlags.
  \param nDebugDataFlags   Extra debug records (bits by DebugDataId).
  \param pName             The allocation's name, or NULL.
  \param pFile             The allocating file, or NULL.
  \param nLine             The allocating line.
  \return                  ReallocAligned's result.
*/
// 0x830D83A8
void* NonLocalAllocator::ReallocAlignedDebug(void* p, size_t nNewSize, size_t nAlignment, size_t nAlignmentOffset, int nAllocationFlags,
                                             unsigned nDebugDataFlags, const char* pName, const char* pFile, int nLine)
{
    PPMAutoMutex autoMutex(mpMutex);

    mDebugDataInfo.mnNextDebugDataFlags = nDebugDataFlags;
    mDebugDataInfo.mpNextAllocationName = pName;
    mDebugDataInfo.mpNextAllocationFile = pFile;
    mDebugDataInfo.mnNextAllocationLine = nLine;

    void* const pResult = ReallocAligned(p, nNewSize, nAlignment, nAlignmentOffset, nAllocationFlags);

    mDebugDataInfo.mnNextDebugDataFlags = 0;
    mDebugDataInfo.mpNextAllocationName = NULL;
    mDebugDataInfo.mpNextAllocationFile = NULL;

    return pResult;
}


/**
  \brief Sets the function called when an allocation fails, which may free memory and ask for a
         retry.
  \param pMallocFailureFunction  The function, or NULL.
  \param pContext                Passed to it.
*/
// 0x830CB9C0
void NonLocalAllocator::SetMallocFailureFunction(MallocFailureFunction pMallocFailureFunction, void* pContext)
{
    mpMallocFailureFunction        = pMallocFailureFunction;
    mpMallocFailureFunctionContext = pContext;
}


/**
  \brief Sets the copy function Realloc moves data with (NULL: no copy).
  \param pMemcpyFunction  The function.
*/
// 0x830CB9D0
void NonLocalAllocator::SetMemcpyFunction(MemcpyFunction pMemcpyFunction)
{
    mpMemcpyFunction = pMemcpyFunction;
}


/**
  \brief Sets the fill function the debug fills are written with (NULL: no fills).
  \param pMemsetFunction  The function.
*/
// 0x830CB9D8
void NonLocalAllocator::SetMemsetFunction(MemsetFunction pMemsetFunction)
{
    mpMemsetFunction = pMemsetFunction;
}


/**
  \brief Sets the function the debug fills are checked with (NULL: no checks).
  \param pMemoryFillCheckFunction  The function.
*/
// 0x830CB9E0
void NonLocalAllocator::SetMemoryFillCheckFunction(MemoryFillCheckFunction pMemoryFillCheckFunction)
{
    mpMemoryFillCheckFunction = pMemoryFillCheckFunction;
}


/**
  \brief The default assertion failure function: traces the description and breaks into the
         debugger.
  \param pAssertionFailureInfo  The failure.
  \param pContext               Unused.
*/
// 0x830D8470
void NonLocalAllocator::AssertionFailureFunctionDefault(AssertionFailureInfo* pAssertionFailureInfo, void* pContext)
{
    TraceFunctionDefault(pAssertionFailureInfo->mpDescription, pContext);
    TraceFunctionDefault("\n", pContext);
    PPM_DebugBreak();
}


/**
  \brief Reports a fill error to the assertion failure function: the message followed by a
         description of the node.
  \param pNode     The node.
  \param pMessage  The message.
  \param id        The GAError.
*/
// 0x830DBE58
void NonLocalAllocator::DoFailureNotification(const Node* pNode, const char* pMessage, int id) const
{
    char         messageString[768];
    const size_t nStringLength  = (sizeof(messageString) / sizeof(messageString[0])) - 1;
    const size_t nMessageLength = strlen(pMessage);

#line 1500
    PPM_ASSERT(this, (nMessageLength + 1) < nStringLength, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
    if((nMessageLength + 1) < nStringLength) // '+1' for the '\n' we append to the end.
    {
        strcpy(messageString, pMessage);
        messageString[nMessageLength] = '\n';
        DescribeNode(pNode, messageString + (nMessageLength + 1), nStringLength - (nMessageLength + 1), true);
#line 1506
        PPM_DEBUG_FAILURE(this, messageString, id, kGAErrorText[id], pNode, pNode);
    }
}


/**
  \brief Sets the function called when a heap assertion fails.
  \param pAssertionFailureFunction  The function, or NULL.
  \param pContext                   Passed to it.
*/
// 0x830CB9E8
void NonLocalAllocator::SetAssertionFailureFunction(AssertionFailureInfoFunction pAssertionFailureFunction, void* pContext)
{
    mpAssertionFailureFunction        = pAssertionFailureFunction;
    mpAssertionFailureFunctionContext = pContext;
}


/**
  \brief Reports a failed heap assertion to the assertion failure function, if there is one.
  \param pExpression   The expression that failed.
  \param nErrorId      The GAError.
  \param pDescription  Its description.
  \param pData         The node or data concerned, or NULL.
  \param pExtra        More data, or NULL.
*/
// 0x830CB9F8
void NonLocalAllocator::AssertionFailure(const char* pExpression, int nErrorId, const char* pDescription, const void* pData, const void* pExtra) const
{
    if(mpAssertionFailureFunction)
    {
        AssertionFailureInfo afi;

        afi.mpAllocator   = this;
        afi.mpExpression  = pExpression;
        afi.mnErrorId     = nErrorId;
        afi.mpDescription = pDescription;
        afi.mpData        = pData;
        afi.mpExtra       = pExtra;

        mpAssertionFailureFunction(&afi, mpAssertionFailureFunctionContext);
    }
}


/**
  \brief Sets the function called on entry and exit of each allocation and free.
  \param pHookFunction  The function, or NULL.
  \param pContext       Passed to it.
*/
// 0x830CBA50
void NonLocalAllocator::SetHookFunction(HookFunction pHookFunction, void* pContext)
{
    mpHookFunction        = pHookFunction;
    mpHookFunctionContext = pContext;
}


/**
  \brief Sets an option (Option). Turning thread safety off only forgets the mutex.
  \param option  The option.
  \param nValue  Its value.
*/
// 0x830D84B0
void NonLocalAllocator::SetOption(int option, int nValue)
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
                    PPMMutexLock(mpMutex);
                    void* const pMutex = mpMutex;
                    mpMutex = NULL;
                    PPMMutexUnlock(pMutex);
                }
            }
            break;

        case kOptionEnableHighAllocation:
            // High allocation is always enabled: it costs little in this class.
            break;

        case kOptionMaxMallocFailureCount:
            mnMaxMallocFailureCount = (unsigned)nValue;
            break;

        case kOptionEnableDebugReads:
            mbEnableDebugReads = (nValue != 0);
            break;

        case kOptionEnableDebugWrites:
            mbEnableDebugWrites = (nValue != 0);
            break;

        case kOptionEnableMetrics:
            mbMetricsEnabled = (nValue != 0);
            break;

        case kOptionMinSplitSize:
            mMinSplitSize = ((size_type)nValue > kMinAllocSize) ? (size_type)nValue : kMinAllocSize;
            break;

        default:
#line 1604
            PPM_ASSERT(this, option == 12345678, kGAErrorInvalidInput, kGAErrorText[kGAErrorInvalidInput], NULL, NULL); // A bogus assertion, to flag an unknown option.
            break;
    }
}


/**
  \brief Returns an option's value (Option).
  \param option  The option.
  \return        Its value, or 0 for an unknown option.
*/
// 0x830CBA60
int NonLocalAllocator::GetOption(int option) const
{
    switch (option)
    {
        case kOptionEnableThreadSafety:
            return mpMutex ? 1 : 0;

        case kOptionEnableHighAllocation:
            return 1;

        case kOptionMaxMallocFailureCount:
            return (int)mnMaxMallocFailureCount;

        case kOptionEnableDebugReads:
            return mbEnableDebugReads ? 1 : 0;

        case kOptionEnableDebugWrites:
            return mbEnableDebugWrites ? 1 : 0;

        case kOptionEnableMetrics:
            return mbMetricsEnabled ? 1 : 0;

        case kOptionMinSplitSize:
            return (int)mMinSplitSize;
    }

#line 1644
    PPM_ASSERT(this, option == 12345678, kGAErrorInvalidInput, kGAErrorText[kGAErrorInvalidInput], NULL, NULL); // A bogus assertion, to flag an unknown option.
    return 0;
}


/**
  \brief Validates the heap: core blocks (not overlapping, at Full level), every node (address
         order, alignment, fills, debug data, coalescing) and, from the Detail level, the free
         lists (each node in its bin and sorted) and the hash table chains.
  \param heapValidationLevel  The level.
  \return                     true if no error was found.
*/
// 0x830DEC58
bool NonLocalAllocator::ValidateHeap(HeapValidationLevel heapValidationLevel)
{
    int nErrorCount = 0;

    PPMAutoMutex autoMutex(mpMutex);

    if(!mbHeapValidationActive) // Check for recursion.
    {
        mbHeapValidationActive = true;

        for(const CoreBlock* pCoreBlock  = (CoreBlock*)mHeadCoreBlock.mpListNext;
                             pCoreBlock != &mHeadCoreBlock;
                             pCoreBlock  = (CoreBlock*)pCoreBlock->mpListNext)
        {
            const char* const pCoreMin = pCoreBlock->mpBlock;
            const char* const pNodeMin = pCoreBlock->mpMemNext->mpBlock;
            const char* const pCoreMax = pCoreBlock->mpBlock + pCoreBlock->GetSize();

            if(heapValidationLevel >= kHeapValidationLevelFull)
            {
                // Verify that this core block doesn't overlap any other core block.
                for(const CoreBlock* pCoreBlock2  = (CoreBlock*)mHeadCoreBlock.mpListNext;
                                     pCoreBlock2 != &mHeadCoreBlock;
                                     pCoreBlock2  = (CoreBlock*)pCoreBlock2->mpListNext)
                {
                    if(pCoreBlock2 != pCoreBlock)
                    {
                        const char* const pCore2Min = pCoreBlock2->mpBlock;
                        const char* const pCore2Max = pCoreBlock2->mpBlock + pCoreBlock2->GetSize();

                        nErrorCount += PPM_VERIFY(this, (pCore2Max <= pCoreMin) || (pCoreMax <= pCore2Min), kGAErrorSuppliedCoreInvalid, kGAErrorText[kGAErrorSuppliedCoreInvalid], pCoreBlock, pCoreBlock2);
                    }
                }
            }

            // Verify individual nodes.
            const Node* pNodeLast = pCoreBlock->mpMemPrev;
            const char* pCurrent  = pNodeMin;

            // The first node must not point before the core block.
            nErrorCount += PPM_VERIFY(this, pNodeMin >= pCoreMin, kGAErrorCorruptedHeap, kGAErrorText[kGAErrorCorruptedHeap], pNodeMin, pCoreMin);

            // The last node must end at the end of the core block.
            size_type s = pNodeLast->GetSize();
            nErrorCount += PPM_VERIFY(this, (pNodeLast->mpBlock + s) == pCoreMax, kGAErrorCorruptedHeap, kGAErrorText[kGAErrorCorruptedHeap], pNodeLast, pNodeLast);

            for(const Node* pNode  = pCoreBlock->mpMemNext, *pMemPrev = pCoreBlock;
                            pNode != pCoreBlock;
                            pNode  = pNode->mpMemNext)
            {
                // The block is of minimum alignment.
                nErrorCount += PPM_VERIFY(this, PPM_IsAligned(pNode->mpBlock, kMinAlignment), kGAErrorInternal, kGAErrorText[kGAErrorInternal], pNode, pNode);

                // The address-order list is sane.
                nErrorCount += PPM_VERIFY(this, (pNode->mpMemNext->mpMemPrev == pNode), kGAErrorCorruptedHeap, kGAErrorText[kGAErrorCorruptedHeap], pNode, pNode);

                // The block begins where the previous one ends.
                nErrorCount += PPM_VERIFY(this, pNode->mpBlock == pCurrent, kGAErrorCorruptedHeap, kGAErrorText[kGAErrorCorruptedHeap], pNode, pNode);

                // The block ends within the core block (written so that it cannot wrap around).
                s = pNode->GetSize();
                nErrorCount += PPM_VERIFY(this, (pCoreMax - s) >= pNode->mpBlock, kGAErrorCorruptedHeap, kGAErrorText[kGAErrorCorruptedHeap], pNode, pNode);

                if(pNode->IsInUse()) // If it is a node allocated by the user...
                {
                    // The user data is of minimum alignment.
                    nErrorCount += PPM_VERIFY(this, PPM_IsAligned(pNode->mpData, kMinAlignment), kGAErrorInternal, kGAErrorText[kGAErrorInternal], pNode, pNode);

                    // The guard fill is intact.
                    nErrorCount += PPM_VERIFY(this, VerifyGuardFill(pNode), kGAErrorChunkFillError, kGAErrorText[kGAErrorChunkFillError], pNode, pNode);

                    // The debug data is consistent with the block (where that can be tested).
                    if(pNode->mpDebugData)
                    {
                        void*  pDebugData      = NULL;
                        size_t debugDataLength = GetDebugDataLength(pNode, &pDebugData);

                        // The debug data length is sane.
                        nErrorCount += PPM_VERIFY(this, debugDataLength < 16000000, kGAErrorCorruptedHeap, kGAErrorText[kGAErrorCorruptedHeap], pNode, pNode);

                        // pDebugData is sane.
                        nErrorCount += PPM_VERIFY(this, pDebugData >= pNode->mpDebugData, kGAErrorCorruptedHeap, kGAErrorText[kGAErrorCorruptedHeap], pNode, pNode);
                    }
                }
                else // Else the node refers to free memory.
                {
                    // The free fill is intact.
                    if(mbEnableDebugWrites)
                        nErrorCount += PPM_VERIFY(this, VerifyFreeFill(pNode), kGAErrorChunkFillError, kGAErrorText[kGAErrorChunkFillError], pNode, pNode);

                    // Free memory has no debug data attached to it (checked twice).
                    nErrorCount += PPM_VERIFY(this, pNode->mpDebugData == NULL, kGAErrorInternal, kGAErrorText[kGAErrorInternal], pNode, pNode);
                    nErrorCount += PPM_VERIFY(this, pNode->mpDebugData == NULL, kGAErrorInternal, kGAErrorText[kGAErrorInternal], pNode, pNode);

                    // Free nodes are coalesced: no two contiguous free nodes.
                    nErrorCount += PPM_VERIFY(this, (pMemPrev->IsInUse() != 0) && (pNode->mpMemNext->IsInUse() != 0), kGAErrorInternal, kGAErrorText[kGAErrorInternal], pNode, pNode);

                    if(heapValidationLevel >= kHeapValidationLevelDetail)
                    {
                        // The free node is in a free list (allocated ones are checked with the
                        // free lists below).
                        nErrorCount += PPM_VERIFY(this, FindNodeInFreeList(pNode) != NULL, kGAErrorCorruptedHeap, kGAErrorText[kGAErrorCorruptedHeap], pNode, pNode);
                    }
                }

                pCurrent = pNode->mpBlock + pNode->GetSize();
                pMemPrev = pNode;
            } // For each node
        } // For each core block

        // Each free-list entry is in the bin of its size, sorted, and not marked allocated.
        if(heapValidationLevel >= kHeapValidationLevelDetail)
        {
            for(unsigned binIndex = 0;
                         binIndex < kBinCount;
                         binIndex++)
            {
                for(Node* pNode  =  mFreeListArray[binIndex].mpListNext, *pNodePrev = &mFreeListArray[binIndex];
                          pNode != &mFreeListArray[binIndex];
                          pNode  =  pNode->mpListNext)
                {
                    // The node refers to heap memory.
                    CoreBlock* const pCoreBlock1 = FindCoreBlockForAddress(pNode->mpBlock);
                    CoreBlock* const pCoreBlock2 = FindCoreBlockForAddress(pNode->mpBlock + (pNode->GetSize() - 1)); // The last byte, not one after it.
                    nErrorCount += PPM_VERIFY(this, (pCoreBlock1 != NULL) && (pCoreBlock2 != NULL), kGAErrorChunkOutsideHeap, kGAErrorText[kGAErrorChunkOutsideHeap], pNode, pNode);

                    // The node isn't marked as allocated.
                    nErrorCount += PPM_VERIFY(this, pNode->IsInUse() == 0, kGAErrorCorruptedHeap, kGAErrorText[kGAErrorCorruptedHeap], pNode, pNode);

                    // The node is in the expected bin.
                    const unsigned expectedBinIndex = GetBinIndex(pNode->GetSize());
                    nErrorCount += PPM_VERIFY(this, expectedBinIndex == binIndex, kGAErrorInternal, kGAErrorText[kGAErrorInternal], pNode, pNode);

                    // The node is sorted properly.
                    nErrorCount += PPM_VERIFY(this, pNode->GetSize() >= pNodePrev->GetSize(), kGAErrorInternal, kGAErrorText[kGAErrorInternal], pNode, pNode);

                    pNodePrev = pNode;
                }
            }
        }

        // The hash table chains are not overlong (nor endless loops).
        if(heapValidationLevel >= kHeapValidationLevelDetail)
        {
            if(mHashTable.mpBucketArray)
            {
                for(size_t b = 0; b < mHashTable.mnBucketCount; b++)
                {
                    size_t count = 0;
                    const size_t kMaxCount = 16384;

                    for(const Node* p = mHashTable.mpBucketArray[b]; p && (count < kMaxCount); p = p->mpListNext)
                        ++count;

                    nErrorCount += PPM_VERIFY(this, count < kMaxCount, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
                }
            }
        }

        mbHeapValidationActive = false;
    }

    return (nErrorCount == 0);
}


/**
  \brief Sets automatic heap validation on allocation and free.
  \param heapValidationLevel  The level (kHeapValidationLevelNone to turn it off).
  \param nFrequency           Validate every nFrequency operations (0 counts as 1).
*/
// 0x830CBBF0
void NonLocalAllocator::SetAutoHeapValidation(HeapValidationLevel heapValidationLevel, size_t nFrequency)
{
    mnAutoHeapValidationFrequency  = ((nFrequency > 0) ? nFrequency : 1);
    mAutoHeapValidationLevel       = heapValidationLevel;
    mnAutoHeapValidationEventCount = 0;
}


/**
  \brief Sets the function heap traces are written to.
  \param pTraceFunction  The function, or NULL.
  \param pContext        Passed to it.
*/
// 0x830CBC10
void NonLocalAllocator::SetTraceFunction(TraceFunction pTraceFunction, void* pContext)
{
    mpTraceFunction        = pTraceFunction;
    mpTraceFunctionContext = pContext;
}


/**
  \brief Traces a description of every node of the given block types.
  \param pTraceFunction         Receives each line, or NULL for the trace function.
  \param pTraceFunctionContext  Passed to it, or NULL for the trace function's context.
  \param nBlockTypeFlags        The block types to trace.
*/
// 0x830DBFA0
void NonLocalAllocator::TraceAllocatedMemory(TraceFunction pTraceFunction, void* pTraceFunctionContext, int nBlockTypeFlags)
{
    PPMAutoMutex autoMutex(mpMutex);

    char pTraceBuffer[PPM_TRACE_BUFFER_SIZE];

    if(!pTraceFunction)
         pTraceFunction = mpTraceFunction;

    if(!pTraceFunctionContext)
         pTraceFunctionContext = mpTraceFunctionContext;

    if(pTraceFunction)
    {
        ReportContext reportContext;

        if(ReportBegin(&reportContext, nBlockTypeFlags))
        {
            for(const BlockInfo* pBlockInfo = ReportNext(&reportContext, kBlockTypeAll);
                                 pBlockInfo;
                                 pBlockInfo = ReportNext(&reportContext, kBlockTypeAll))
            {
                const Node* const pNode = (const Node*)pBlockInfo->mpNode;

                DescribeNode(pNode, pTraceBuffer, sizeof(pTraceBuffer) / sizeof(pTraceBuffer[0]), true);
                pTraceFunction(pTraceBuffer, pTraceFunctionContext);
            }

            ReportEnd(&reportContext);
        }
    }
}


/**
  \brief Describes an allocation (DescribeNode).
  \param pData          The allocation.
  \param pBuffer        The output buffer.
  \param nBufferLength  Its capacity.
  \return               The length written, or 0 for an unknown pointer.
*/
// 0x830DC0D0
size_t NonLocalAllocator::DescribeData(const void* pData, char* pBuffer, size_t nBufferLength)
{
    PPMAutoMutex autoMutex(mpMutex);

    Node* const pNode = mHashTable.Find(pData);

    if(pNode)
        return DescribeNode(pNode, pBuffer, nBufferLength, true);

    return 0;
}


/**
  \brief Validates an address: an allocation's user address always; else (not for
         kAddressTypeSpecific) any address in the heap for kAddressTypeOwned, or the user address
         of the node holding it (in use, for kAddressTypeAllocated).
  \param pAddress     The address.
  \param addressType  kAddressTypeOwned, kAddressTypeAllocated or kAddressTypeSpecific.
  \return             The valid address, or NULL.
*/
// 0x830D8680
const void* NonLocalAllocator::ValidateAddress(const void* pAddress, int addressType) const
{
    const void* pReturnValue;

    PPMAutoMutex autoMutex(mpMutex);

    if(mHashTable.Find(pAddress))
        pReturnValue = pAddress; // Regardless of addressType, success.
    else
    {
        pReturnValue = NULL;

        if(addressType != kAddressTypeSpecific)
        {
            const CoreBlock* const pCoreBlock = FindCoreBlockForAddress(pAddress);

            if(pCoreBlock) // If the address is in a core block (and thus in some node)...
            {
                if(addressType == kAddressTypeOwned) // If the user only asks whether the heap owns it...
                    pReturnValue = pAddress;
                else
                {
                    for(const Node* pNode  = pCoreBlock->mpMemNext;
                                    pNode != pCoreBlock;
                                    pNode  = pNode->mpMemNext)
                    {
                        if(((char*)pAddress >= pNode->mpBlock) && ((char*)pAddress < (pNode->mpBlock + pNode->GetSize())))
                        {
                            if((addressType == kAddressTypeAllocated) && !pNode->IsInUse())
                                return pReturnValue; // NULL.

                            pReturnValue = pNode->mpData;
                            break;
                        }
                    }
                }
            }
        }
    }

    return pReturnValue;
}


/**
  \brief Reports every block of the given types to a function (until it returns false).
  \param pHeapReportFunction  The function.
  \param pContext             Passed to it.
  \param nBlockTypeFlags      The block types.
  \return                     false if the function stopped the report (or there was none).
*/
// 0x830CBC20
bool NonLocalAllocator::ReportHeap(HeapReportFunction pHeapReportFunction, void* pContext, int nBlockTypeFlags)
{
    bool bReturnValue = false;

    // ReportBegin/ReportEnd lock.

    if(pHeapReportFunction)
    {
        ReportContext  reportContext;
        ReportContext* pReportContext = ReportBegin(&reportContext, nBlockTypeFlags);

        if(pReportContext)
        {
            bReturnValue = true;

            for(const BlockInfo* pBlockInfo = ReportNext(pReportContext, nBlockTypeFlags);
                                 pBlockInfo && bReturnValue;
                                 pBlockInfo = ReportNext(pReportContext, nBlockTypeFlags))
            {
                bReturnValue = pHeapReportFunction(pBlockInfo, pContext);
            }
        }

        ReportEnd(pReportContext);
    }

    return bReturnValue;
}


/**
  \brief Starts a heap report (locks the allocator until ReportEnd).
  \param pReportContext   The report state.
  \param nBlockTypeFlags  The block types to report.
  \return                 pReportContext.
*/
// 0x830CBCF8
NonLocalAllocator::ReportContext* NonLocalAllocator::ReportBegin(ReportContext* pReportContext, int nBlockTypeFlags)
{
    Lock(true);

    pReportContext->mnBlockTypeFlags   = nBlockTypeFlags;
    pReportContext->mpCurrentCoreBlock = (CoreBlock*)mHeadCoreBlock.mpListNext;
    pReportContext->mpCurrentNode      = NULL;
    memset(&pReportContext->mBlockInfo, 0, sizeof(BlockInfo));

    return pReportContext;
}


/**
  \brief Returns the next block of a heap report (walking the heap as it goes: it must not
         change meanwhile).
  \param pReportContext   The report state.
  \param nBlockTypeFlags  The block types (and those of ReportBegin).
  \return                 The block's information, or NULL at the end.
*/
// 0x830D8808
const NonLocalAllocator::BlockInfo* NonLocalAllocator::ReportNext(ReportContext* pReportContext, int nBlockTypeFlags)
{
    if(pReportContext)
    {
        nBlockTypeFlags &= pReportContext->mnBlockTypeFlags;

        for(CoreBlock* pCoreBlock  = pReportContext->mpCurrentCoreBlock;
                       pCoreBlock != &mHeadCoreBlock;
                       pCoreBlock  = pReportContext->mpCurrentCoreBlock)
        {
            const Node* const pEndNode = pCoreBlock;

            if(pCoreBlock->GetSize())
            {
                if(pReportContext->mpCurrentNode)
                    pReportContext->mpCurrentNode = pReportContext->mpCurrentNode->mpMemNext;
                else
                    pReportContext->mpCurrentNode = pCoreBlock->mpMemNext;

                while(((Node*)pReportContext->mpCurrentNode != pEndNode) && !NodeMatchesBlockType((Node*)pReportContext->mpCurrentNode, nBlockTypeFlags))
                    pReportContext->mpCurrentNode = pReportContext->mpCurrentNode->mpMemNext; // Next node in memory.

                if(pReportContext->mpCurrentNode != pEndNode)
                    break; // The next matching node.
            }

            if(!pCoreBlock->GetSize() || (pReportContext->mpCurrentNode == pEndNode)) // If we should move onto the next core block...
            {
                do{
                    pCoreBlock                         = (CoreBlock*)pReportContext->mpCurrentCoreBlock->mpListNext;
                    pReportContext->mpCurrentCoreBlock = pCoreBlock;
                } while((pCoreBlock != &mHeadCoreBlock) && !pCoreBlock->GetSize());

                pReportContext->mpCurrentNode = NULL;
            }
        }

        if(pReportContext->mpCurrentCoreBlock != &mHeadCoreBlock) // If mpCurrentNode comes from a core block...
        {
            GetBlockInfoForNode(pReportContext->mpCurrentNode, &pReportContext->mBlockInfo,
                                pReportContext->mpCurrentCoreBlock->mpMemNext->mpBlock);

            return &pReportContext->mBlockInfo;
        }
    }

    return NULL;
}


/**
  \brief Ends a heap report (unlocks).
  \param pReportContext  The report state (cleared).
*/
// 0x830CBD60
void NonLocalAllocator::ReportEnd(ReportContext* pReportContext)
{
    memset(pReportContext, 0, sizeof(ReportContext));

    Lock(false);
}


/**
  \brief Tells whether a node is of the given block types (allocated or free).
  \param pNode            The node.
  \param nBlockTypeFlags  kBlockTypeAllocated and/or kBlockTypeFree.
  \return                 Non-zero if it is.
*/
// 0x830CBD90
NonLocalAllocator::size_type NonLocalAllocator::NodeMatchesBlockType(const Node* pNode, int nBlockTypeFlags)
{
    if((nBlockTypeFlags & (kBlockTypeAllocated | kBlockTypeFree)) == (kBlockTypeAllocated | kBlockTypeFree))
        return 1; // Any type of block.

    const size_type bIsAllocated = pNode->IsInUse();

    if(nBlockTypeFlags & kBlockTypeAllocated)
        return bIsAllocated;
    else if(nBlockTypeFlags & kBlockTypeFree)
        return bIsAllocated ? (size_type)0 : (size_type)1;

    return 0;
}


/**
  \brief Returns the usable size of an allocation (less its guard fill).
  \param pData  The allocation.
  \return       The size, or (size_t)-1 for an unknown pointer.
*/
// 0x830D8990
size_t NonLocalAllocator::GetUsableSize(const void* pData) const
{
    PPMAutoMutex autoMutex(mpMutex);

    const Node* const pNode = mHashTable.Find(pData);

    if(pNode)
    {
        const size_t guardSize = GetGuardSize(pNode);
        const size_t userSize  = (pNode->GetUserSize() - guardSize);

        return userSize;
    }

    return (size_t)-1;
}


/**
  \brief Returns the largest free block (the last node of the highest non-empty bin).
  \return  Its size, or 0.
*/
// 0x830D8A88
size_t NonLocalAllocator::GetLargestFreeBlock()
{
    PPMAutoMutex autoMutex(mpMutex);

    // Walk the bins from largest to smallest.
    for(int i = (kBinCount - 1); i >= 0; i--)
    {
        const Node* const pNodeLast = mFreeListArray[i].mpListPrev;

        if(pNodeLast != &mFreeListArray[i]) // If the list is non-empty...
            return pNodeLast->GetSize();
    }

    return 0;
}


/**
  \brief Finds a free node in its bin (heap validation).
  \param pNode  The node.
  \return       The node before it in the free list (where it would be inserted), or NULL if it
                is not there.
*/
// 0x830CBDD8
NonLocalAllocator::Node* NonLocalAllocator::FindNodeInFreeList(const Node* pNode)
{
    const size_type blockSize = pNode->GetSize();
    const unsigned  binIndex  = GetBinIndex(blockSize);

    Node* pNodeCurrent;
    Node* pNodePrev;

    for(pNodeCurrent  = mFreeListArray[binIndex].mpListNext, pNodePrev = &mFreeListArray[binIndex];
        pNodeCurrent != &mFreeListArray[binIndex] && (blockSize >= pNodeCurrent->GetSize()); // >= rather than >
        pNodeCurrent  = pNodeCurrent->mpListNext)
    {
        if(pNode == pNodeCurrent)
            return pNodePrev;

        pNodePrev = pNodeCurrent;
    }

    return NULL;
}


/**
  \brief Prepares a new allocation's node: the 'new' fill and the guard fill (with debug
         writes on), then the debug records.
  \param debugDataInfo  The records, from GetDebugInfoForAllocation.
  \param pNode          The node.
*/
// 0x830DC1C0
void NonLocalAllocator::AttachDebugDataToNode(const DebugDataInfo& debugDataInfo, Node* pNode)
{
    if(mbEnableDebugWrites && mpMemsetFunction)
    {
        // Write the 'new' fill.
        if(mnFillNew != kDefaultFillValueDisabled)
            mpMemsetFunction(pNode->mpData, mnFillNew, pNode->GetUserSize());

        // Write the guard fill.
        if(debugDataInfo.mnGuardFillSize) // If there is any guard fill...
            WriteGuardFill(pNode, debugDataInfo.mnGuardFillSize);
    }

    SetDebugInfoForAllocation(debugDataInfo, pNode);
}


/**
  \brief Writes the guard fill: over any space before the user data and over the last nSize
         bytes of the user size.
  \param pNode  The node.
  \param nSize  The guard size.
*/
// 0x830CBE78
void NonLocalAllocator::WriteGuardFill(const Node* pNode, size_t nSize)
{
    if(mpMemsetFunction)
    {
        const size_t userSize         = (size_t)pNode->GetUserSize();
        const size_t leadingSpaceSize = (size_t)(pNode->mpData - pNode->mpBlock);

        PPM_ASSERT(this, nSize <= userSize, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL); // If this fails, PPMalloc is probably at fault.
        PPM_ASSERT(this, pNode->mpBlock + pNode->GetSize() == pNode->mpData + userSize, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL); // If this fails, PPMalloc is probably at fault.

        if(leadingSpaceSize) // If there is any leading space...
            mpMemsetFunction(pNode->mpBlock, mnFillGuard, leadingSpaceSize);

        mpMemsetFunction(pNode->mpData + (userSize - nSize), mnFillGuard, nSize);
    }
}


/**
  \brief Merges the next node in memory into this one (both free).
  \param pMemNext  The next node.
  \return          pMemNext, now unlinked (the caller frees it).
*/
// 0x830CBF88
NonLocalAllocator::Node* NonLocalAllocator::Node::CoalesceWithNext(Node* pMemNext)
{
#line 2202
    PPM_ASSERT_STATIC((IsInUse() == 0) && (pMemNext->IsInUse() == 0), kGAErrorInternal, kGAErrorText[kGAErrorInternal], this, pMemNext); // If this fails, PPMalloc is probably at fault.

    mpMemNext = pMemNext->mpMemNext;
    mpMemNext->mpMemPrev = this;

    SetSize(GetSize() + pMemNext->GetSize());

    pMemNext->mpMemPrev = NULL;
    pMemNext->mpMemNext = NULL;

    return pMemNext;
}


/**
  \brief Splits the node: a new node after it takes all but its first nNewSize bytes.
  \param nNewSize     This node's new size.
  \param pMemNewNext  The new node (cleared here).
*/
// 0x830CC028
void NonLocalAllocator::Node::SplitNext(size_type nNewSize, Node* pMemNewNext)
{
    memset(pMemNewNext, 0, sizeof(Node));

    pMemNewNext->mpMemNext = mpMemNext;
    mpMemNext->mpMemPrev   = pMemNewNext;
    pMemNewNext->mpMemPrev = this;
    mpMemNext              = pMemNewNext;

    pMemNewNext->mpBlock = mpBlock + nNewSize;
    pMemNewNext->SetSize(GetSize() - nNewSize);
    SetSize(nNewSize);
}


/**
  \brief Splits the node: a new node before it takes its first nNewPrevSize bytes.
  \param nNewPrevSize  The new node's size.
  \param pMemNewPrev   The new node (cleared here).
*/
// 0x830CC090
void NonLocalAllocator::Node::SplitPrev(size_type nNewPrevSize, Node* pMemNewPrev)
{
    memset(pMemNewPrev, 0, sizeof(Node));

    pMemNewPrev->mpMemPrev = mpMemPrev;
    mpMemPrev->mpMemNext   = pMemNewPrev;
    pMemNewPrev->mpMemNext = this;
    mpMemPrev              = pMemNewPrev;

    pMemNewPrev->mpBlock = mpBlock;
    pMemNewPrev->SetSize(nNewPrevSize);
    mpBlock = pMemNewPrev->mpBlock + nNewPrevSize;
    SetSize(GetSize() - nNewPrevSize);
}


/**
  \brief Makes an empty table (the buckets are allocated on first insert, at least 4096).
*/
// 0x830CC108
NonLocalAllocator::HashTable::HashTable()
  : mpBucketArray(NULL),
    mnBucketCount(0),
    mnBucketCountMin(4096),
    mnElementCount(0),
    mpNonLocalAllocator(NULL),
    mpAllocationFunction(NULL),
    mpFreeFunction(NULL),
    mpFunctionContext(NULL),
    mbReHashing(false)
{
}


/**
  \brief Frees the bucket array.
*/
// 0x830D8B48
NonLocalAllocator::HashTable::~HashTable()
{
    Clear(true);
}


/**
  \brief Looks up the node of a user address.
  \param pData  The user address.
  \return       The node, or NULL.
*/
// 0x830CC138
NonLocalAllocator::Node* NonLocalAllocator::HashTable::Find(const void* pData) const
{
    if(mpBucketArray)
    {
        const size_t h = Hash(pData);

        for(Node* pNode = mpBucketArray[h];
                  pNode;
                  pNode = pNode->mpListNext)
        {
            if(pNode->mpData == pData)
                return pNode;
        }
    }

    return NULL;
}


/**
  \brief Removes a node from the table.
  \param pNodeRemove  The node.
  \return             true if it was in the table.
*/
// 0x830CC190
bool NonLocalAllocator::HashTable::Remove(Node* pNodeRemove)
{
    if(mpBucketArray)
    {
        const size_t h = Hash(pNodeRemove->mpData);

        for(Node* pNode = mpBucketArray[h], *pPrev = NULL;
                  pNode;
                  pNode = pNode->mpListNext)
        {
            if(pNode->mpData == pNodeRemove->mpData) // If we found our node...
            {
                if(pPrev)
                    pPrev->mpListNext = pNode->mpListNext;
                else
                    mpBucketArray[h] = pNode->mpListNext;

                mnElementCount--;

                return true;
            }

            pPrev = pNode;
        }
    }

    return false;
}


/**
  \brief Empties the table (the nodes are not freed; their chain links are cleared).
  \param bDestroyTable  Also frees the bucket array.
*/
// 0x830CC230
void NonLocalAllocator::HashTable::Clear(bool bDestroyTable)
{
    if(mpBucketArray)
    {
        for(size_t i = 0; i < mnBucketCount; i++)
        {
            for(Node* pNode = mpBucketArray[i], *pNext;
                      pNode;
                      pNode = pNext)
            {
                pNext = pNode->mpListNext;
                pNode->mpListNext = NULL;
            }

            mpBucketArray[i] = NULL;
        }

        if(bDestroyTable)
        {
            if(mpFreeFunction)
                mpFreeFunction(mpNonLocalAllocator, mpBucketArray, sizeof(Node*) * mnBucketCount, mpFunctionContext);

            mpBucketArray = NULL;
            mnBucketCount = 0;
        }

        mnElementCount = 0;
    }
}


/**
  \brief Moves every node into a new bucket array of another size.
  \param nNewBucketCount  The new bucket count.
  \return                 true (also when the new array could not be allocated: the old one
                          stays).
*/
// 0x830CC308
bool NonLocalAllocator::HashTable::ReHash(size_t nNewBucketCount)
{
    bool bReturnValue = true;

    if(!mbReHashing) // Re-entrancy prevention
    {
        mbReHashing = true;

        const size_t nBucketCountOld  = mnBucketCount;
        Node** const ppBucketArrayOld = mpBucketArray;
        Node** const ppBucketArrayNew = (Node**)mpAllocationFunction(mpNonLocalAllocator, sizeof(Node*) * nNewBucketCount, mpFunctionContext);

        if(ppBucketArrayNew)
        {
            memset(ppBucketArrayNew, 0, sizeof(Node*) * nNewBucketCount); // The allocation above could trigger table reads or writes.

            mnBucketCount = nNewBucketCount; // Assigned after the new table's allocation, which can re-enter the table.
            mpBucketArray = ppBucketArrayNew;

            for(size_t i = 0; i < nBucketCountOld; i++)
            {
                for(Node* pNode = ppBucketArrayOld[i], *pNext;
                          pNode;
                          pNode = pNext)
                {
                    const size_t h = Hash(pNode->mpData); // Hash uses the new bucket count.

                    pNext               = pNode->mpListNext;
                    pNode->mpListNext   = ppBucketArrayNew[h];
                    ppBucketArrayNew[h] = pNode;
                }
            }

            if(ppBucketArrayOld)
                mpFreeFunction(mpNonLocalAllocator, ppBucketArrayOld, sizeof(Node*) * nBucketCountOld, mpFunctionContext);

            bReturnValue = true;
        }

        mbReHashing = false;
    }

    return bReturnValue;
}


/**
  \brief Sets the functions the bucket array is allocated with.
  \param pNonLocalAllocator    The allocator (passed to the functions).
  \param pAllocationFunction   Allocates local memory.
  \param pFreeFunction         Frees it.
  \param pFunctionContext      Passed to both.
*/
// 0x830CC418
void NonLocalAllocator::HashTable::SetAllocationFunction(NonLocalAllocator* pNonLocalAllocator, LocalAllocationFunction pAllocationFunction,
                                                         LocalFreeFunction pFreeFunction, void* pFunctionContext)
{
    mpNonLocalAllocator  = pNonLocalAllocator;
    mpAllocationFunction = pAllocationFunction;
    mpFreeFunction       = pFreeFunction;
    mpFunctionContext    = pFunctionContext;
}


/**
  \brief Works out the debug records an allocation gets (from the default and next-allocation
         flags, name and place) and the size of its separate debug block; the guard fill size
         goes into mnGuardFillSize (the guard itself is in the block).
  \param debugDataInfo     Receives the records' sizes and values.
  \param nSize             The user size.
  \param nAllocationFlags  The allocation flags.
  \param nAlignment        The requested alignment.
  \param nAlignmentOffset  The requested alignment offset.
*/
// 0x830D8B50
void NonLocalAllocator::GetDebugInfoForAllocation(DebugDataInfo& debugDataInfo, size_t nSize,
                                                  int nAllocationFlags, size_t nAlignment, size_t nAlignmentOffset)
{
    const unsigned nCurrentDebugDataFlags = (mnDebugDataFlags | mDebugDataInfo.mnNextDebugDataFlags);
    DebugDataInfoShared* pInfo;

    memset(debugDataInfo.mShared, 0, sizeof(debugDataInfo.mShared));
    debugDataInfo.mnUserSize      = nSize;
    debugDataInfo.mnSeparateUsage = 2 * sizeof(DebugDataLengthType); // The debug block's size at its start and its debug data size at its end.
    debugDataInfo.mnGuardFillSize = 0;

    // Allocator field.
    if(nCurrentDebugDataFlags & (1 << kDebugDataIdAllocator))
    {
        pInfo = &debugDataInfo.mShared[kDebugDataIdAllocator];
        pInfo->mnRecordDataSize        = sizeof(NonLocalAllocator*);
        pInfo->mnRecordSize            = sizeof(NonLocalAllocator*) + kDebugRecordOverheadSize;
        debugDataInfo.mnSeparateUsage += pInfo->mnRecordSize;
    }

    // Size field.
    if(nCurrentDebugDataFlags & (1 << kDebugDataIdSize))
    {
        pInfo = &debugDataInfo.mShared[kDebugDataIdSize];
        pInfo->mnRecordDataSize        = sizeof(debugDataInfo.mnUserSize);
        pInfo->mnRecordSize            = sizeof(debugDataInfo.mnUserSize) + kDebugRecordOverheadSize;
        debugDataInfo.mnSeparateUsage += pInfo->mnRecordSize;
    }

    // Allocation flags field (only for non-zero flags).
    if((nCurrentDebugDataFlags & (1 << kDebugDataIdFlags)) && nAllocationFlags)
    {
        pInfo = &debugDataInfo.mShared[kDebugDataIdFlags];
        pInfo->mnRecordDataSize         = sizeof(debugDataInfo.mnAllocationFlags);
        pInfo->mnRecordSize             = sizeof(debugDataInfo.mnAllocationFlags) + kDebugRecordOverheadSize;
        debugDataInfo.mnSeparateUsage  += pInfo->mnRecordSize;
        debugDataInfo.mnAllocationFlags = nAllocationFlags;
    }

    // Alignment field: the alignment, and the offset when there is one.
    if(nCurrentDebugDataFlags & (1 << kDebugDataIdAlignment))
    {
        pInfo = &debugDataInfo.mShared[kDebugDataIdAlignment];
        pInfo->mnRecordDataSize         = nAlignment ? (nAlignmentOffset ? 2 * sizeof(size_t) : sizeof(size_t)) : 0;
        pInfo->mnRecordSize             = GetDebugDataRecordLength(pInfo->mnRecordDataSize);
        debugDataInfo.mnSeparateUsage  += pInfo->mnRecordSize;
        debugDataInfo.mnAlignment       = nAlignment;
        debugDataInfo.mnAlignmentOffset = nAlignmentOffset;
    }

    // Allocation name (whenever one was given; the flag is not checked).
    if(mDebugDataInfo.mpNextAllocationName)
    {
        pInfo = &debugDataInfo.mShared[kDebugDataIdName];
        pInfo->mnRecordDataSize        = strlen(mDebugDataInfo.mpNextAllocationName) + 1; // '+ 1' for trailing 0.
        pInfo->mnRecordSize            = pInfo->mnRecordDataSize + kDebugRecordOverheadSize;
        debugDataInfo.mnSeparateUsage += pInfo->mnRecordSize;
    }

    // Allocation place (whenever one was given).
    if(mDebugDataInfo.mpNextAllocationFile)
    {
        pInfo = &debugDataInfo.mShared[kDebugDataIdPlace];
        pInfo->mnRecordDataSize            = sizeof(FileLineInfo);
        pInfo->mnRecordSize                = sizeof(FileLineInfo) + kDebugRecordOverheadSize;
        debugDataInfo.mnSeparateUsage     += pInfo->mnRecordSize;
        debugDataInfo.mFileLineInfo.mpFile = mDebugDataInfo.mpNextAllocationFile; // The pointer, not a copy: the file name is assumed constant.
        debugDataInfo.mFileLineInfo.mnLine = mDebugDataInfo.mnNextAllocationLine;
    }

    // Call stack field.
    if(nCurrentDebugDataFlags & (1 << kDebugDataIdCallStack))
    {
        pInfo = &debugDataInfo.mShared[kDebugDataIdCallStack];
        pInfo->mnRecordDataSize        = sizeof(void*) * GetCallStack(debugDataInfo.mpReturnAddressArray, 24);
        pInfo->mnRecordSize            = GetDebugDataRecordLength(pInfo->mnRecordDataSize);
        debugDataInfo.mnSeparateUsage += pInfo->mnRecordSize;
    }

    // Checksum field.
    if(nCurrentDebugDataFlags & (1 << kDebugDataIdChecksum))
    {
        pInfo = &debugDataInfo.mShared[kDebugDataIdChecksum];
        pInfo->mnRecordDataSize        = sizeof(size_t);
        pInfo->mnRecordSize            = sizeof(size_t) + kDebugRecordOverheadSize;
        debugDataInfo.mnSeparateUsage += pInfo->mnRecordSize;
    }

    // Historical count field.
    if(nCurrentDebugDataFlags & (1 << kDebugDataIdAllocationCount))
    {
        pInfo = &debugDataInfo.mShared[kDebugDataIdAllocationCount];
        pInfo->mnRecordDataSize        = sizeof(mnAllocationCountHistorical);
        pInfo->mnRecordSize            = sizeof(mnAllocationCountHistorical) + kDebugRecordOverheadSize;
        debugDataInfo.mnSeparateUsage += pInfo->mnRecordSize;
    }

    // Time field.
    if(nCurrentDebugDataFlags & (1 << kDebugDataIdAllocationTime))
    {
        pInfo = &debugDataInfo.mShared[kDebugDataIdAllocationTime];
        pInfo->mnRecordDataSize        = sizeof(size_t);
        pInfo->mnRecordSize            = sizeof(size_t) + kDebugRecordOverheadSize;
        debugDataInfo.mnSeparateUsage += pInfo->mnRecordSize;
    }

    // Guard fill field: unlike GeneralAllocatorDebug, only the guard fill's size is a record.
    if(nCurrentDebugDataFlags & (1 << kDebugDataIdGuard))
    {
        pInfo = &debugDataInfo.mShared[kDebugDataIdGuard];
        pInfo->mnRecordDataSize        = sizeof(size_t);
        pInfo->mnRecordSize            = sizeof(size_t) + kDebugRecordOverheadSize;
        debugDataInfo.mnGuardFillSize  = GetGuardSizeForBlock(nSize);
        debugDataInfo.mnSeparateUsage += pInfo->mnRecordSize;
    }

    // Overhead field.
    if(nCurrentDebugDataFlags & (1 << kDebugDataIdOverhead))
    {
        pInfo = &debugDataInfo.mShared[kDebugDataIdOverhead];
        pInfo->mnRecordDataSize        = sizeof(size_t);
        pInfo->mnRecordSize            = sizeof(size_t) + kDebugRecordOverheadSize;
        debugDataInfo.mnSeparateUsage += pInfo->mnRecordSize;
    }

    // Group id field.
    if(nCurrentDebugDataFlags & (1 << kDebugDataIdGroup))
    {
        pInfo = &debugDataInfo.mShared[kDebugDataIdGroup];
        pInfo->mnRecordDataSize        = sizeof(mnCurrentGroupId);
        pInfo->mnRecordSize            = sizeof(mnCurrentGroupId) + kDebugRecordOverheadSize;
        debugDataInfo.mnSeparateUsage += pInfo->mnRecordSize;
    }
}


/**
  \brief Allocates a node's separate debug block and writes its debug records (no guard size
         record in this version).
  \param debugDataInfo  The records, from GetDebugInfoForAllocation.
  \param pNode          The node.
  \return               true.
*/
// 0x830D8E38
bool NonLocalAllocator::SetDebugInfoForAllocation(const DebugDataInfo& debugDataInfo, Node* pNode)
{
    if(debugDataInfo.mnSeparateUsage) // If there is debug info...
    {
        const DebugDataLengthType blockSize = (DebugDataLengthType)debugDataInfo.mnSeparateUsage;

        pNode->mpDebugData = (char*)mpLocalDebugAllocationFunction(this, blockSize, mpLocalAllocationContext);
        PPM_ASSERT(this, pNode->mpDebugData != NULL, kGAErrorDebugMemoryExhaustion, kGAErrorText[kGAErrorDebugMemoryExhaustion], NULL, NULL);

        if(pNode->mpDebugData)
        {
            memcpy(pNode->mpDebugData, &blockSize, sizeof(blockSize));

            // The debug data size, zero until records are added below.
            char* const pDebugInfoSize = pNode->mpDebugData + blockSize - sizeof(DebugDataLengthType);
            memset(pDebugInfoSize, 0, sizeof(DebugDataLengthType));

            // Allocator field.
            const DebugDataInfoShared* pInfo = &debugDataInfo.mShared[kDebugDataIdAllocator];
            if(pInfo->mnRecordSize)
            {
                PPM_ASSERT(this, pInfo->mnRecordDataSize == sizeof(NonLocalAllocator*), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
                const NonLocalAllocator* const pThis = this;
                SetDebugData(pNode, kDebugDataIdAllocator, &pThis, pInfo->mnRecordDataSize);
            }

            // Size field.
            pInfo = &debugDataInfo.mShared[kDebugDataIdSize];
            if(pInfo->mnRecordSize)
            {
                PPM_ASSERT(this, pInfo->mnRecordDataSize == sizeof(debugDataInfo.mnUserSize), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
                SetDebugData(pNode, kDebugDataIdSize, &debugDataInfo.mnUserSize, pInfo->mnRecordDataSize);
            }

            // Allocation flags field.
            pInfo = &debugDataInfo.mShared[kDebugDataIdFlags];
            if(pInfo->mnRecordSize)
            {
                PPM_ASSERT(this, pInfo->mnRecordDataSize == sizeof(debugDataInfo.mnAllocationFlags), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
                SetDebugData(pNode, kDebugDataIdFlags, &debugDataInfo.mnAllocationFlags, pInfo->mnRecordDataSize);
            }

            // Alignment field.
            pInfo = &debugDataInfo.mShared[kDebugDataIdAlignment];
            if(pInfo->mnRecordSize)
            {
                if(debugDataInfo.mnAlignmentOffset)
                {
                    const size_t pArray[2] = { debugDataInfo.mnAlignment, debugDataInfo.mnAlignmentOffset };
                    PPM_ASSERT(this, pInfo->mnRecordDataSize == sizeof(pArray), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
                    SetDebugData(pNode, kDebugDataIdAlignment, pArray, pInfo->mnRecordDataSize);
                }
                else
                {
                    PPM_ASSERT(this, pInfo->mnRecordDataSize == sizeof(debugDataInfo.mnAlignment), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
                    SetDebugData(pNode, kDebugDataIdAlignment, &debugDataInfo.mnAlignment, pInfo->mnRecordDataSize);
                }
            }

            // Name field.
            pInfo = &debugDataInfo.mShared[kDebugDataIdName];
            if(pInfo->mnRecordSize)
            {
                // Protect against an mpNextAllocationName that is NULL, though that shouldn't happen.
                if(mDebugDataInfo.mpNextAllocationName)
                {
                    PPM_ASSERT(this, pInfo->mnRecordDataSize == (strlen(mDebugDataInfo.mpNextAllocationName) + 1), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
                    SetDebugData(pNode, kDebugDataIdName, mDebugDataInfo.mpNextAllocationName, pInfo->mnRecordDataSize);
                }
                else
                {
                    const char emptyName = 0;
                    SetDebugData(pNode, kDebugDataIdName, &emptyName, 1);
                }
            }

            // Place field.
            pInfo = &debugDataInfo.mShared[kDebugDataIdPlace];
            if(pInfo->mnRecordSize)
            {
                PPM_ASSERT(this, pInfo->mnRecordDataSize == sizeof(debugDataInfo.mFileLineInfo), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
                SetDebugData(pNode, kDebugDataIdPlace, &debugDataInfo.mFileLineInfo, pInfo->mnRecordDataSize);
            }

            // Call stack field.
            pInfo = &debugDataInfo.mShared[kDebugDataIdCallStack];
            if(pInfo->mnRecordSize)
                SetDebugData(pNode, kDebugDataIdCallStack, debugDataInfo.mpReturnAddressArray, pInfo->mnRecordDataSize);

            // Checksum field.
            pInfo = &debugDataInfo.mShared[kDebugDataIdChecksum];
            if(pInfo->mnRecordSize)
            {
                size_t zero(0);
                PPM_ASSERT(this, pInfo->mnRecordDataSize == sizeof(zero), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
                SetDebugData(pNode, kDebugDataIdChecksum, &zero, pInfo->mnRecordDataSize);
            }

            // Count field.
            pInfo = &debugDataInfo.mShared[kDebugDataIdAllocationCount];
            if(pInfo->mnRecordSize)
            {
                PPM_ASSERT(this, pInfo->mnRecordDataSize == sizeof(mnAllocationCountHistorical), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
                SetDebugData(pNode, kDebugDataIdAllocationCount, &mnAllocationCountHistorical, pInfo->mnRecordDataSize);
            }

            // Time field.
            pInfo = &debugDataInfo.mShared[kDebugDataIdAllocationTime];
            if(pInfo->mnRecordSize)
            {
                const size_t nCurrentTime = (size_t)GetPPMallocDebugTime();
                PPM_ASSERT(this, pInfo->mnRecordDataSize == sizeof(nCurrentTime), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
                SetDebugData(pNode, kDebugDataIdAllocationTime, &nCurrentTime, pInfo->mnRecordDataSize);
            }

            // Overhead field: the node and the debug block.
            pInfo = &debugDataInfo.mShared[kDebugDataIdOverhead];
            if(pInfo->mnRecordSize)
            {
                const size_t nOverhead = sizeof(Node) + debugDataInfo.mnSeparateUsage;
                PPM_ASSERT(this, pInfo->mnRecordDataSize == sizeof(nOverhead), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
                SetDebugData(pNode, kDebugDataIdOverhead, &nOverhead, pInfo->mnRecordDataSize);
            }

            // Group id field.
            pInfo = &debugDataInfo.mShared[kDebugDataIdGroup];
            if(pInfo->mnRecordSize)
            {
                PPM_ASSERT(this, pInfo->mnRecordDataSize == sizeof(mnCurrentGroupId), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
                SetDebugData(pNode, kDebugDataIdGroup, &mnCurrentGroupId, pInfo->mnRecordDataSize);
            }
        }
    }

    return true;
}


/**
  \brief Sets the guard fill size: a ratio of the block size, within a minimum and a maximum
         (a ratio or maximum of 0 turns guard records off).
  \param fGuardSizeRatio  The ratio (0 to 8).
  \param nMinGuardSize    The minimum.
  \param nMaxGuardSize    The maximum.
*/
// 0x830D9440
void NonLocalAllocator::SetGuardSize(float fGuardSizeRatio, size_t nMinGuardSize, size_t nMaxGuardSize)
{
    PPMAutoMutex autoMutex(mpMutex);

    mfGuardSizeRatio = fGuardSizeRatio;
    mnMinGuardSize   = nMinGuardSize;
    mnMaxGuardSize   = nMaxGuardSize;

    if(mfGuardSizeRatio < 0.f)
       mfGuardSizeRatio = 0.f;

    if(mfGuardSizeRatio > 8.f)
       mfGuardSizeRatio = 8.f;

    if(mnMinGuardSize > nMaxGuardSize)
       mnMinGuardSize = nMaxGuardSize;

    if((mfGuardSizeRatio == 0) || (mnMaxGuardSize == 0))
        mnDebugDataFlags &= ~(1 << kDebugDataIdGuard);
}


/**
  \brief Returns the guard fill size for a block size (0 while guard records are off).
  \param nBlockSize  The user size.
  \return            The guard size.
*/
// 0x830CC430
size_t NonLocalAllocator::GetGuardSizeForBlock(size_t nBlockSize)
{
    size_t nGuardSize = 0;

    if(mnDebugDataFlags & (1 << kDebugDataIdGuard)) // If guards are enabled...
    {
        // Multiplied as float: double would be promoted, slow or missing on some platforms.
        nGuardSize = (size_t)((float)nBlockSize * mfGuardSizeRatio);

        if(nGuardSize < mnMinGuardSize)
           nGuardSize = mnMinGuardSize;

        if(nGuardSize > mnMaxGuardSize)
           nGuardSize = mnMaxGuardSize;
    }

    return nGuardSize;
}


/**
  \brief Returns the size of an allocation's debug data (GetDebugDataLength of its node).
  \param pData        The allocation.
  \param ppDebugData  Receives the start of the debug data, or NULL.
  \return             The size, or 0.
*/
// 0x830D9510
size_t NonLocalAllocator::GetDebugDataLength(const void* pData, void** ppDebugData) const
{
    PPMAutoMutex autoMutex(mpMutex);

    const Node* const pNode = mHashTable.Find(pData);

    return GetDebugDataLength(pNode, ppDebugData);
}


/**
  \brief Returns the size of a node's debug data (records and size field) at the end of its
         debug block.
  \param pNode        The node, or NULL.
  \param ppDebugData  Receives the start of the debug data, or NULL.
  \return             The size, or 0 if there is none.
*/
// 0x830CC4A0
size_t NonLocalAllocator::GetDebugDataLength(const Node* pNode, void** ppDebugData) const
{
    if(pNode && pNode->mpDebugData)
    {
        const DebugDataLengthType nDebugBlockLength  = *((DebugDataLengthType*)pNode->mpDebugData); // The whole block's size, this field included.
        const char* const         pPositionDebugSize = pNode->mpDebugData + nDebugBlockLength - sizeof(DebugDataLengthType);

        DebugDataLengthType nDebugDataSize; // Size of all debug data, not including this size field.
        memcpy(&nDebugDataSize, pPositionDebugSize, sizeof(DebugDataLengthType));

#line 2804
        PPM_ASSERT(this, (int)(nDebugDataSize + sizeof(DebugDataLengthType)) <= (int)nDebugBlockLength, kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], NULL, pNode->mpDebugData); // The user probably corrupted the heap.
        if(ppDebugData)
            *ppDebugData = const_cast<char*>(((pNode->mpDebugData + nDebugBlockLength) - (nDebugDataSize + sizeof(DebugDataLengthType))));

        return (size_t)(nDebugDataSize + sizeof(DebugDataLengthType));
    }

    return 0;
}


/**
  \brief Reads one debug record of an allocation.
  \param pData              The allocation.
  \param id                 The DebugDataId.
  \param pDebugData         Receives the record's data, or NULL.
  \param nDataLength        Its capacity.
  \param pActualDataLength  Receives the record's size, or NULL.
  \return                   The record's data in the debug block, or NULL.
*/
// 0x830D95D8
void* NonLocalAllocator::GetDebugData(const void* pData, DebugDataIdType id, void* pDebugData, size_t nDataLength, size_t* pActualDataLength) const
{
    PPMAutoMutex autoMutex(mpMutex);

    const Node* const pNode = mHashTable.Find(pData);

    return GetDebugData(pNode, id, pDebugData, nDataLength, pActualDataLength);
}


/**
  \brief Reads one debug record of a node (GeneralAllocatorDebug::GetDebugDataStatic on its
         debug block).
  \param pNode              The node, or NULL.
  \param id                 The DebugDataId.
  \param pDebugData         Receives the record's data, or NULL.
  \param nDataLength        Its capacity.
  \param pActualDataLength  Receives the record's size, or NULL.
  \return                   The record's data, or NULL.
*/
// 0x830CC568
void* NonLocalAllocator::GetDebugData(const Node* pNode, DebugDataIdType id, void* pDebugData, size_t nDataLength, size_t* pActualDataLength)
{
    if(pNode && pNode->mpDebugData)
    {
        const DebugDataLengthType blockSize = *((DebugDataLengthType*)pNode->mpDebugData); // The whole block's size, this field included.

        return GeneralAllocatorDebug::GetDebugDataStatic(pNode->mpDebugData, blockSize, id, pDebugData, nDataLength, pActualDataLength);
    }

    return NULL;
}


/**
  \brief Writes one debug record of an allocation.
  \param pData        The allocation.
  \param id           The DebugDataId.
  \param pDebugData   The record's data, or NULL.
  \param nDataLength  Its size.
  \return             The record's data in the debug block, or NULL.
*/
// 0x830D96C8
void* NonLocalAllocator::SetDebugData(void* pData, DebugDataIdType id, const void* pDebugData, size_t nDataLength)
{
    PPMAutoMutex autoMutex(mpMutex);

    Node* const pNode = mHashTable.Find(pData);

    return SetDebugData(pNode, id, pDebugData, nDataLength);
}


/**
  \brief Writes one debug record of a node (GeneralAllocatorDebug::SetDebugDataStatic on its
         debug block).
  \param pNode        The node, or NULL.
  \param id           The DebugDataId.
  \param pDebugData   The record's data, or NULL.
  \param nDataLength  Its size.
  \return             The record's data, or NULL.
*/
// 0x830CC5A0
void* NonLocalAllocator::SetDebugData(Node* pNode, DebugDataIdType id, const void* pDebugData, size_t nDataLength)
{
    if(pNode && pNode->mpDebugData)
    {
        const DebugDataLengthType blockSize = *((DebugDataLengthType*)pNode->mpDebugData); // The whole block's size, this field included.

        return GeneralAllocatorDebug::SetDebugDataStatic(pNode->mpDebugData, blockSize, id, pDebugData, nDataLength);
    }

    return NULL;
}


/**
  \brief Returns the name and place set for the next allocation (MallocDebug and so on).
  \param pAllocationName  Receives the name.
  \param pAllocationFile  Receives the file.
  \param nAllocationLine  Receives the line.
  \return                 true if both a name and a file are set.
*/
// 0x830D97B0
bool NonLocalAllocator::GetMallocDebugInfo(const char*& pAllocationName, const char*& pAllocationFile, int& nAllocationLine)
{
    PPMAutoMutex autoMutex(mpMutex);

    pAllocationName = mDebugDataInfo.mpNextAllocationName;
    pAllocationFile = mDebugDataInfo.mpNextAllocationFile;
    nAllocationLine = mDebugDataInfo.mnNextAllocationLine;

    return ((pAllocationName != NULL) && (pAllocationFile != NULL));
}


/**
  \brief Describes a node: address, size, a data preview (with debug reads on), free space, and
         the allocation flags, name, place and call stack records.
  \param pNode           The node.
  \param pBuffer         The output buffer.
  \param nBufferLength   Its capacity.
  \param bAppendLineEnd  Whether to end with the record delimiter.
  \return                The length written.
*/
// 0x830D9850
size_t NonLocalAllocator::DescribeNode(const Node* pNode, char* pBuffer, size_t nBufferLength, bool bAppendLineEnd) const
{
    PPMAutoMutex autoMutex(mpMutex);

    int               nCount;
    char* const       pBufferStart = pBuffer;
    const char* const pBufferEnd   = pBuffer + nBufferLength;
    const size_type   nDataSize    = pNode->IsInUse() ? pNode->GetUserSize() : pNode->GetSize();
    const char* const pData        = pNode->IsInUse() ? pNode->mpData        : pNode->mpBlock;

    // The "addr" field.
    size_t nRequiredSpace = 20; // "addr: 0x12345678\t\0" + 2

    if(nBufferLength >= nRequiredSpace)
    {
        nCount = PPM_Snprintf(pBuffer, nBufferLength, "addr: 0x%08x%c", (unsigned)(uintptr_t)pNode->mpData, mcTraceFieldDelimiter);
        PPM_ASSERT(this, nCount > 0, kGAErrorDebugMemoryExhaustion, kGAErrorText[kGAErrorDebugMemoryExhaustion], NULL, NULL); // PPMalloc's fault, or not enough memory supplied.
        pBuffer       += (size_t)nCount;
        nBufferLength -= (size_t)nCount;
    }

    // The "size" field.
    nRequiredSpace = 31; // "size: 1234567890 (12345678)\t\0" + 2

    if(nBufferLength >= nRequiredSpace)
    {
        nCount = PPM_Snprintf(pBuffer, nBufferLength, "size: %10u (%8x)%c", nDataSize, nDataSize, mcTraceFieldDelimiter);
        PPM_ASSERT(this, nCount > 0, kGAErrorDebugMemoryExhaustion, kGAErrorText[kGAErrorDebugMemoryExhaustion], NULL, NULL); // PPMalloc's fault, or not enough memory supplied.
        pBuffer       += (size_t)nCount;
        nBufferLength -= (size_t)nCount;
    }

    // The "data" field (always the full preview, so that the output stays consistent).
    nRequiredSpace = 256 + 10;

    if((nBufferLength >= nRequiredSpace) && mbEnableDebugReads)
    {
        const unsigned kDataStringCapacity = 256;
        char           dataString[kDataStringCapacity] = { 0 };

        GetDataPreview(pData, nDataSize, dataString, NULL, kDataStringCapacity);
        nCount = PPM_Snprintf(pBuffer, nBufferLength, "data: %s%c", dataString, mcTraceFieldDelimiter);
        PPM_ASSERT(this, nCount > 0, kGAErrorDebugMemoryExhaustion, kGAErrorText[kGAErrorDebugMemoryExhaustion], NULL, NULL); // PPMalloc's fault, or not enough memory supplied.
        pBuffer       += (size_t)nCount;
        nBufferLength -= (size_t)nCount;
    }

    // The "space" field of a free node.
    if(!pNode->IsInUse())
    {
        nRequiredSpace = 11; // "<space>\t\0" + 2

        if(nBufferLength >= nRequiredSpace)
        {
            nCount = PPM_Snprintf(pBuffer, nBufferLength, "<space>%c", mcTraceFieldDelimiter);
            PPM_ASSERT(this, nCount > 0, kGAErrorDebugMemoryExhaustion, kGAErrorText[kGAErrorDebugMemoryExhaustion], NULL, NULL); // PPMalloc's fault, or not enough memory supplied.
            pBuffer       += (size_t)nCount;
            nBufferLength -= (size_t)nCount;
        }
    }

    // Allocation flags. (These 4-argument GetDebugData calls go to the virtual overload, which
    // looks the node up as a user address.)
    int nAllocationFlags = 0;

    if(GetDebugData(pNode, kDebugDataIdFlags, &nAllocationFlags, sizeof(nAllocationFlags)) && nAllocationFlags)
    {
        if((pBufferEnd - pBuffer) >= 24) // If there is enough space for the worst case...
        {
            strcpy(pBuffer, "flags:");
            pBuffer += 6; // += strlen("flags:");

            if(nAllocationFlags & kAllocationFlagHigh)
            {
                strcpy(pBuffer, " high");
                pBuffer += 5; // += strlen(" high");
            }

            if(nAllocationFlags & kAllocationFlagEndFit)
            {
                strcpy(pBuffer, " end-fit");
                pBuffer += 8; // += strlen(" end-fit");
            }

            *pBuffer++ = (char)mcTraceFieldDelimiter;
            *pBuffer = 0;
        }
    }

    // Allocation name.
    char   messageString[256] = { 0 };
    size_t nFieldDataLength   = sizeof(messageString) / sizeof(messageString[0]);

    if(GetDebugData(pNode, kDebugDataIdName, messageString, nFieldDataLength, &nFieldDataLength) && nFieldDataLength)
    {
        if((size_t)(pBufferEnd - pBuffer) >= (nFieldDataLength + 12)) // If there is enough space...
        {
            const size_t nLength = (size_t)PPM_Snprintf(pBuffer, (size_t)(pBufferEnd - pBuffer), "name: %s%c", messageString, mcTraceFieldDelimiter);
            PPM_ASSERT(this, nLength > 0, kGAErrorDebugMemoryExhaustion, kGAErrorText[kGAErrorDebugMemoryExhaustion], NULL, NULL); // PPMalloc's fault, or not enough memory supplied.
            pBuffer += nLength;
        }
    }

    // Allocation place.
    FileLineInfo fileLineInfo = { NULL, 0 };

    if(GetDebugData(pNode, kDebugDataIdPlace, &fileLineInfo, sizeof(fileLineInfo)))
    {
        const size_t nFileNameLength = strlen(fileLineInfo.mpFile);

        if((size_t)(pBufferEnd - pBuffer) >= (nFileNameLength + 22)) // If there is enough space...
        {
            const size_t nLength = (size_t)PPM_Snprintf(pBuffer, (size_t)(pBufferEnd - pBuffer), "loc: %s, %d%c", fileLineInfo.mpFile, fileLineInfo.mnLine, mcTraceFieldDelimiter);
            PPM_ASSERT(this, nLength > 0, kGAErrorDebugMemoryExhaustion, kGAErrorText[kGAErrorDebugMemoryExhaustion], NULL, NULL); // PPMalloc's fault, or not enough memory supplied.
            pBuffer += nLength;
        }
    }

    // Allocation call stack.
    void* pReturnAddressArray[24] = { 0 };

    if(GetDebugData(pNode, kDebugDataIdCallStack, pReturnAddressArray, sizeof(pReturnAddressArray), &nFieldDataLength) && nFieldDataLength)
    {
        if((pBufferEnd - pBuffer) > 32) // If there's room for at least "stack: 0x12345678\t\0"
        {
            strcpy(pBuffer, "stack: ");
            pBuffer += 7; // += strlen("stack: ");

            const size_t nOutputCapacity = (size_t)(pBufferEnd - pBuffer) - 4; // Room for the field and record delimiters.
            const size_t nCharsWritten   = DescribeCallStack((const void**)pReturnAddressArray, nFieldDataLength / sizeof(void*), pBuffer, nOutputCapacity);
            pBuffer += nCharsWritten;

            PPM_ASSERT(this, (pBufferEnd - pBuffer) > 0, kGAErrorDebugMemoryExhaustion, kGAErrorText[kGAErrorDebugMemoryExhaustion], NULL, NULL); // PPMalloc's fault, or not enough memory supplied.
            *pBuffer++ = (char)mcTraceFieldDelimiter;
            *pBuffer   = 0;
        }
    }

    if(bAppendLineEnd)
    {
        // The logic above always leaves at least one free byte at the end.
        PPM_ASSERT(this, (pBufferEnd - pBuffer) > 0, kGAErrorDebugMemoryExhaustion, kGAErrorText[kGAErrorDebugMemoryExhaustion], NULL, NULL);
        *pBuffer++ = (char)mcTraceRecordDelimiter;
        *pBuffer   = 0;
    }

    return (size_t)(pBuffer - pBufferStart);
}


/**
  \brief Fills a heap report entry for a core block.
  \param pCoreBlock  The core block.
  \param pBlockInfo  Receives the entry.
*/
// 0x830CC5D8
void NonLocalAllocator::GetBlockInfoForCoreBlock(const CoreBlock* pCoreBlock, BlockInfo* pBlockInfo) const
{
    pBlockInfo->mpCore     = pCoreBlock->mpBlock;
    pBlockInfo->mpNode     = (const char*)pCoreBlock;
    pBlockInfo->mnSize     = pCoreBlock->GetSize();
    pBlockInfo->mpData     = pCoreBlock->mpBlock;
    pBlockInfo->mnDataSize = pCoreBlock->GetSize();
    pBlockInfo->mBlockType = kBlockTypeCore;
}


/**
  \brief Fills a heap report entry for a node.
  \param pNode       The node.
  \param pBlockInfo  Receives the entry.
  \param pCore       The start of its core block.
*/
// 0x830CC610
void NonLocalAllocator::GetBlockInfoForNode(const Node* pNode, BlockInfo* pBlockInfo, const void* pCore) const
{
    pBlockInfo->mpCore     = (const char*)pCore;
    pBlockInfo->mpNode     = (const char*)pNode;
    pBlockInfo->mnSize     = pNode->GetSize();
    pBlockInfo->mpData     = pNode->mpData;
    pBlockInfo->mnDataSize = pNode->GetUserSize();
    pBlockInfo->mBlockType = (char)(pNode->IsInUse() ? kBlockTypeAllocated : kBlockTypeFree);
}


/**
  \brief Returns a node's guard fill size (its kDebugDataIdGuard record).
  \param pNode  The node, or NULL.
  \return       The size, or 0.
*/
// 0x830CC668
size_t NonLocalAllocator::GetGuardSize(const Node* pNode)
{
    const void* const pGuardFillSize = GetDebugData(pNode, kDebugDataIdGuard, NULL, 0, NULL);

    if(pGuardFillSize) // If there is a fill...
    {
        size_t guardFillSize;
        memcpy(&guardFillSize, pGuardFillSize, sizeof(guardFillSize));
        return guardFillSize;
    }

    return 0;
}


/**
  \brief Changes a node's guard fill size record (only an existing one), filling the added
         part.
  \param pNode            The node.
  \param nSize            The new guard size.
  \param pGuardFillBegin  Where the added guard fill starts.
  \param bDoFill          Whether to fill it.
  \return                 false if there was no record (or debug writes are off).
*/
// 0x830CC730
bool NonLocalAllocator::SetGuardSize(const Node* pNode, size_t nSize, void* pGuardFillBegin, bool bDoFill)
{
    if(mbEnableDebugWrites && mpMemsetFunction)
    {
        void* const pGuardFillSize = GetDebugData(pNode, kDebugDataIdGuard, NULL, 0, NULL);

        if(pGuardFillSize) // If there is an existing fill...
        {
            size_t guardFillSize;
            memcpy(&guardFillSize, pGuardFillSize, sizeof(guardFillSize));
            memcpy(pGuardFillSize, &nSize, sizeof(nSize));

            if(bDoFill && (nSize > guardFillSize)) // If the new guard is larger than the existing one...
                mpMemsetFunction(pGuardFillBegin, mnFillGuard, nSize - guardFillSize);

            return true;
        }
    }

    // No fill record is added where there was none.
    return false;
}


/**
  \brief Checks a node's guard fills (at most the first 64 bytes of the leading space and of the
         guard after the user data).
  \param pNode  The node.
  \return       false (after a failure notification) if a fill was overwritten.
*/
// 0x830DC250
bool NonLocalAllocator::VerifyGuardFill(const Node* pNode) const
{
    if(mpMemoryFillCheckFunction)
    {
        size_t guardFillSize;
        const void* const pGuardFillSize = GetDebugData(pNode, kDebugDataIdGuard, NULL, 0, NULL);

        if(pGuardFillSize) // If there is a fill...
        {
            memcpy(&guardFillSize, pGuardFillSize, sizeof(guardFillSize));

            const size_t userSize          = pNode->GetUserSize();
            const size_t leadingSpaceSize  = (size_t)(pNode->mpData - pNode->mpBlock);
            const size_t trailingSpaceSize = (size_t)(pNode->mpData + userSize - guardFillSize); // (An address, not a size: the end of the block less the guard.)

            PPM_ASSERT(this, leadingSpaceSize + userSize + guardFillSize <= pNode->GetSize(), kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pNode, pNode); // The user probably corrupted the heap.

            if(leadingSpaceSize) // If there is any leading space...
            {
                const size_t leadingCheckSize = PPM_MIN(leadingSpaceSize, 64); // Longer checks take too long.

                if(!mpMemoryFillCheckFunction((const unsigned char*)pNode->mpBlock, leadingCheckSize, mnFillGuard))
                {
                    DoFailureNotification(pNode, "NonLocalAllocator::VerifyGuardFill failure.", kGAErrorChunkFillError);
                    return false;
                }
            }

            const size_t trailingCheckSize = PPM_MIN(trailingSpaceSize, 64); // Longer checks take too long.

            if(!mpMemoryFillCheckFunction((const unsigned char*)pNode->mpData + userSize, trailingCheckSize, mnFillGuard))
            {
                DoFailureNotification(pNode, "NonLocalAllocator::VerifyGuardFill failure.", kGAErrorChunkFillError);
                return false;
            }
        }
    }

    return true;
}


/**
  \brief Checks a free node's free fill (with debug writes on).
  \param pNode  The node.
  \return       false (after a failure notification) if the fill was overwritten.
*/
// 0x830DC420
bool NonLocalAllocator::VerifyFreeFill(const Node* pNode) const
{
    if(mbEnableDebugWrites && mpMemoryFillCheckFunction && !mpMemoryFillCheckFunction((const unsigned char*)pNode->mpBlock, pNode->GetSize(), mnFillFree))
    {
        DoFailureNotification(pNode, "NonLocalAllocator::VerifyFreeFill failure.", kGAErrorChunkFillError);
        return false;
    }

    return true;
}


/**
  \brief Returns the metrics of one kind of allocation.
  \param metricsType  The MetricType.
  \return             Its metrics (the counts are those of kMetricTypeAll).
*/
// 0x830D9E40
const NonLocalAllocator::Metrics* NonLocalAllocator::GetMetrics(MetricType metricsType)
{
    PPMAutoMutex autoMutex(mpMutex);

    if(metricsType != kMetricTypeAll)
    {
        // Replicate data which is normally only maintained in mAllocationMetrics[kMetricTypeAll].
        mAllocationMetrics[metricsType].mnAllocationCount           = mAllocationMetrics[kMetricTypeAll].mnAllocationCount;
        mAllocationMetrics[metricsType].mnAllocationCountHistorical = mAllocationMetrics[kMetricTypeAll].mnAllocationCountHistorical;
        mAllocationMetrics[metricsType].mnAllocationCountMax        = mAllocationMetrics[kMetricTypeAll].mnAllocationCountMax;
        mAllocationMetrics[metricsType].mnFreeCountHistorical       = mAllocationMetrics[kMetricTypeAll].mnFreeCountHistorical;
    }

    return mAllocationMetrics + metricsType;
}


/**
  \brief Counts an allocation or free in the metrics (the allocation count always, the rest when
         metrics are enabled).
  \param pNode    The node, or NULL.
  \param bMalloc  true for an allocation, false for a free.
*/
// 0x830CC848
void NonLocalAllocator::CollectMetrics(const Node* pNode, bool bMalloc)
{
    // The historical count is kept even with metrics disabled, for kDebugDataIdAllocationCount.
    if(bMalloc)
        mnAllocationCountHistorical++;

    if(mbMetricsEnabled && pNode)
    {
        const size_t nBlockSize   = pNode->GetSize();
        const size_t nLeadingSize = (size_t)(pNode->mpData - pNode->mpBlock);
        const size_t nGuardSize   = GetGuardSize(pNode);
        const size_t nDebugSize   = nLeadingSize + nGuardSize;
        const size_t nUserSize    = nBlockSize - nDebugSize;
        const size_t nSystemSize  = sizeof(Node) + (pNode->mpDebugData ? *((DebugDataLengthType*)pNode->mpDebugData) : 0);

        if(bMalloc) // If this is from allocating, and not freeing...
        {
            // kMetricTypeAll
            mAllocationMetrics[kMetricTypeAll].mnAllocationCount++;
            mAllocationMetrics[kMetricTypeAll].mnAllocationCountHistorical++;
            mAllocationMetrics[kMetricTypeAll].mnAllocationVolume           += nBlockSize;
            mAllocationMetrics[kMetricTypeAll].mnAllocationVolumeHistorical += nBlockSize;

            if(mAllocationMetrics[kMetricTypeAll].mnAllocationCountMax  < mAllocationMetrics[kMetricTypeAll].mnAllocationCount)
               mAllocationMetrics[kMetricTypeAll].mnAllocationCountMax  = mAllocationMetrics[kMetricTypeAll].mnAllocationCount;
            if(mAllocationMetrics[kMetricTypeAll].mnAllocationVolumeMax < mAllocationMetrics[kMetricTypeAll].mnAllocationVolume)
               mAllocationMetrics[kMetricTypeAll].mnAllocationVolumeMax = mAllocationMetrics[kMetricTypeAll].mnAllocationVolume;

            // kMetricTypeSystem
            mAllocationMetrics[kMetricTypeSystem].mnAllocationVolume           += nSystemSize;
            mAllocationMetrics[kMetricTypeSystem].mnAllocationVolumeHistorical += nSystemSize;

            // kMetricTypeDebug
            mAllocationMetrics[kMetricTypeDebug].mnAllocationVolume           += nDebugSize;
            mAllocationMetrics[kMetricTypeDebug].mnAllocationVolumeHistorical += nDebugSize;

            // kMetricTypeUser
            mAllocationMetrics[kMetricTypeUser].mnAllocationVolume           += nUserSize;
            mAllocationMetrics[kMetricTypeUser].mnAllocationVolumeHistorical += nUserSize;
        }
        else // Else this is from freeing.
        {
            // kMetricTypeAll
            mAllocationMetrics[kMetricTypeAll].mnAllocationCount--;
            mAllocationMetrics[kMetricTypeAll].mnAllocationVolume     -= nBlockSize;
            mAllocationMetrics[kMetricTypeAll].mnFreeCountHistorical++;
            mAllocationMetrics[kMetricTypeAll].mnFreeVolumeHistorical += nBlockSize;

            // kMetricTypeSystem
            mAllocationMetrics[kMetricTypeSystem].mnAllocationVolume     -= nSystemSize;
            mAllocationMetrics[kMetricTypeSystem].mnFreeVolumeHistorical += nSystemSize;

            // kMetricTypeDebug
            mAllocationMetrics[kMetricTypeDebug].mnAllocationVolume     -= nDebugSize;
            mAllocationMetrics[kMetricTypeDebug].mnFreeVolumeHistorical += nDebugSize;

            // kMetricTypeUser
            mAllocationMetrics[kMetricTypeUser].mnAllocationVolume      -= nUserSize;
            mAllocationMetrics[kMetricTypeUser].mnFreeVolumeHistorical  += nUserSize;
        }
    }
}


} // namespace Allocator
} // namespace EA
