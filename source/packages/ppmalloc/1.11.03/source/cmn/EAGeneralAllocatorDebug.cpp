// (c) Electronic Arts. All Rights Reserved.

/// \file
/// GeneralAllocatorDebug, PPMalloc's user-level debug layer on GeneralAllocator: debug records at
/// the end of each block or in a separate hash table, guard fills, delayed frees, pointer
/// validation and allocation metrics.
///
/// The library shipped without debug info, so this file was rebuilt from the binary (layout,
/// names of statics and locals are reconstructions; names and structure follow the PPMalloc
/// 1.23.04 reference where this version matches). Function order follows the reference, which
/// agrees with Skate It's PPMalloc 1.11.03 line table and the binary's emission runs; the #line
/// directives put each assert on the line the binary passes.

#include "ppmalloc/EAGeneralAllocatorDebug.h"
#include "ppmalloc/internal/mutex.inl"
#include "ppmalloc/internal/shared.h"

#include <stdio.h>
#include <string.h>
#include <new>


/// PPM_ASSERT_STATIC(expression, id, pDescription, pData, pExtra): the assert of static
/// functions, which have no allocator to report to: the CRT assert.
#ifndef PPM_ASSERT_STATIC
    #define PPM_ASSERT_STATIC(expression, id, pDescription, pData, pExtra) \
        do { \
            (void)((expression) || (assert(!#expression), 0)); \
        } while (0)
#endif

#ifndef UINT16_MAX
    #define UINT16_MAX 65535
#endif

#define PPM_Snprintf _snprintf

#define PPM_MIN(a, b) (((a) < (b)) ? (a) : (b))


namespace EA {
namespace Allocator {


// 0x82268148
const int GeneralAllocatorDebug::kTypeId;


/**
  \brief Removes every entry of the table.
  \param bDestroyTable  Also frees the bucket array.
  \param bFreeValues    Also frees each entry's value.
*/
// 0x830C9DA0
void GeneralAllocatorDebug::HashTable::Clear(bool bDestroyTable, bool bFreeValues)
{
    if(mppHashTable)
    {
        for(size_t i = 0; i < mnHashTableSize; i++)
        {
            HashPair* p = mppHashTable[i];

            while(p)
            {
                HashPair* const pNext = p->mpNext;
                if(p->mpValue && bFreeValues)
                    mpFreeFunction(p->mpValue, mpFunctionContext);
                p->~HashPair();
                mpFreeFunction(p, mpFunctionContext);
                p = pNext;
            }
            mppHashTable[i] = NULL;
        }

        if(bDestroyTable)
        {
            mpFreeFunction(mppHashTable, mpFunctionContext);
            mppHashTable    = NULL;
            mnHashTableSize = 0;
        }

        mnHashElementCount = 0;
    }
}


/**
  \brief Forgets the table without freeing anything (its memory is already gone).
*/
// 0x830C9E88
void GeneralAllocatorDebug::HashTable::Nuke()
{
    mppHashTable       = NULL;
    mbReHashing        = false;
    mnHashTableSize    = 0;
    mnHashElementCount = 0;
}


/**
  \brief Adds an entry, growing the table first when it is half full.
  \param pKey    The key (a block address).
  \param pValue  The value.
  \return        false if memory ran out.
*/
// 0x830D49C8
bool GeneralAllocatorDebug::HashTable::Insert(const void* pKey, char* pValue)
{
    if((4 * (mnHashElementCount + 1)) >= (2 * mnHashTableSize))
    {
        size_t nTableSizeNew = (2 * mnHashTableSize) + 1;
        if(nTableSizeNew < mnHashTableSizeMin)
            nTableSizeNew = mnHashTableSizeMin;
        if(!ReHash(nTableSizeNew))
            return false;
    }

    void* const pMemory = mpAllocationFunction(sizeof(HashPair), mpFunctionContext);
    if(pMemory)
    {
        const size_t h = Hash(pKey);
        HashPair* const pHashPair    = mppHashTable[h];
        HashPair* const pHashPairNew = new(pMemory) HashPair(pKey, pValue, pHashPair);
        mppHashTable[h] = pHashPairNew;
        mnHashElementCount++;
    }

    return (pMemory != NULL);
}


/**
  \brief Looks a key up.
  \param pKey      The key.
  \param pppValue  Receives the address of the entry's value, or NULL.
  \return          true if the key is in the table.
*/
// 0x830C9EA0
bool GeneralAllocatorDebug::HashTable::Find(const void* pKey, char*** pppValue) const
{
    if(mppHashTable)
    {
        const size_t h = Hash(pKey);

        for(HashPair* p = mppHashTable[h]; p; p = p->mpNext)
        {
            if(p->mpKey == pKey)
            {
                // The caller gets the address of the char* value, so it can change it.
                if(pppValue)
                  *pppValue = &p->mpValue;
                return true;
            }
        }
    }
    return false;
}


/**
  \brief Removes a key's entry.
  \param pKey        The key.
  \param bFreeValue  Also frees its value.
  \return            true if the key was in the table.
*/
// 0x830C9F10
bool GeneralAllocatorDebug::HashTable::Remove(const void* pKey, bool bFreeValue)
{
    if(mppHashTable)
    {
        const size_t h  = Hash(pKey);
        HashPair* p     = mppHashTable[h];
        HashPair* pPrev = NULL;

        while(p)
        {
            HashPair* pNext = p->mpNext;

            if(p->mpKey == pKey)
            {
                if(pPrev)
                    pPrev->mpNext = p->mpNext;
                else
                    mppHashTable[h] = p->mpNext;
                if(p->mpValue && bFreeValue)
                    mpFreeFunction(p->mpValue, mpFunctionContext);
                p->~HashPair();
                mpFreeFunction(p, mpFunctionContext);
                mnHashElementCount--;
                return true;
            }

            pPrev = p;
            p     = pNext;
        }
    }

    return false;
}


/**
  \brief Moves every entry into a new bucket array of another size.
  \param nTableSizeNew  The new bucket count.
  \return               false if the new array could not be allocated.
*/
// 0x830CA008
bool GeneralAllocatorDebug::HashTable::ReHash(size_t nTableSizeNew)
{
    bool bReturnValue = true;

    if(!mbReHashing) // Re-entrancy prevention
    {
        mbReHashing = true;

        const size_t nTableSizeOld  = mnHashTableSize;
        HashPair** const ppTableOld = mppHashTable;
        HashPair** const ppTableNew = (HashPair**)mpAllocationFunction(sizeof(HashPair*) * nTableSizeNew, mpFunctionContext);

        bReturnValue = (ppTableNew != NULL);
        if(ppTableNew)
        {
            memset(ppTableNew, 0, sizeof(HashPair*) * nTableSizeNew); // The allocation above could trigger hash table reads or writes.

            mnHashTableSize = nTableSizeNew; // Assigned after the new table's allocation, which can re-enter the table.
            mppHashTable    = ppTableNew;

            for(size_t i = 0; i < nTableSizeOld; i++)
            {
                HashPair* p = ppTableOld[i];

                while(p)
                {
                    const size_t h = Hash(p->mpKey); // Hash uses the new table size.
                    HashPair* const pNext = p->mpNext;
                    p->mpNext = ppTableNew[h];
                    ppTableNew[h] = p;
                    p = pNext;
                }
            }

            if(ppTableOld)
                mpFreeFunction(ppTableOld, mpFunctionContext);
        }

        mbReHashing = false;
    }

    return bReturnValue;
}


/**
  \brief Constructs the allocator (GeneralAllocator's constructor sets up the heap with the given
         core) with the debug layer off: no debug records, no delayed frees, no metrics.
  \param pInitialCore                     Initial core memory, or NULL.
  \param nInitialCoreSize                 Its size.
  \param bShouldFreeInitialCore           Whether the core is freed when no longer used.
  \param bShouldTrimInitialCore           Whether the core may be trimmed.
  \param pInitialCoreFreeFunction         Frees the core, or NULL.
  \param pInitialCoreFreeFunctionContext  Context passed to pInitialCoreFreeFunction.
*/
// 0x830E18D8
GeneralAllocatorDebug::GeneralAllocatorDebug(void* pInitialCore, size_t nInitialCoreSize, bool bShouldFreeInitialCore, bool bShouldTrimInitialCore,
                                             CoreFreeFunction pInitialCoreFreeFunction, void* pInitialCoreFreeFunctionContext)
    : GeneralAllocator(pInitialCore, nInitialCoreSize, bShouldFreeInitialCore, bShouldTrimInitialCore,
                       pInitialCoreFreeFunction, pInitialCoreFreeFunctionContext)
{
    mbInitializedDebug = false;

    // Debug options
    mnDebugDataFlags        = 0;
    mnNextDebugDataFlags    = 0;
    mpNextAllocationName    = NULL;
    mpNextAllocationFile    = NULL;
    mnNextAllocationLine    = 0;
    mnCurrentGroupId        = 0;
    mnPtrValidationDisabled = 0;

    // Guard settings
    mfGuardSizeRatio = 0.25f;
    mnMinGuardSize   = 8;
    mnMaxGuardSize   = 10000;

    // Debug fill values
    mnFillFree        = kDefaultFillValueFree;
    mnFillDelayedFree = kDefaultFillValueDelayedFree;
    mnFillNew         = kDefaultFillValueNew;
    mnFillGuard       = kDefaultFillValueGuard;
    mnFillUnusedCore  = kDefaultFillValueUnusedCore;

    // Delayed free settings
    mDelayedFreePolicy      = kDelayedFreePolicyNone;
    mDelayedFreePolicyValue = 0;
    mDelayedFreeChunkListHead.mnPriorSize = 0;
    mDelayedFreeChunkListHead.mnSize      = sizeof(mDelayedFreeChunkListHead);
    mDelayedFreeChunkListHead.mpPrevChunk = &mDelayedFreeChunkListHead;
    mDelayedFreeChunkListHead.mpNextChunk = &mDelayedFreeChunkListHead;
    mDelayedFreeListSize = 0;
    mDelayedFreeVolume   = 0;

    // Metrics
    mbMetricsEnabled            = false;
    mnAllocationCountHistorical = 0;

    // Debug data map and valid pointer tracking.
    mpAllocator                = this;
    mnDebugDataLocationDefault = kDebugDataLocationBlock;
    mbHashTableEnabled         = false;
    mHashTable.SetAllocationFunction(HashAllocationFunction, HashFreeFunction, (GeneralAllocatorDebug*)this);

    // Constructors do not dispatch virtually, so our own Init is called explicitly; with no core,
    // so that it allocates none.
    GeneralAllocatorDebug::Init(NULL, 0, true, false, NULL, NULL);
}


/**
  \brief Shuts the allocator down (the table's memory is freed by its destructor).
*/
// 0x830E0330
GeneralAllocatorDebug::~GeneralAllocatorDebug()
{
    GeneralAllocatorDebug::Shutdown(); // Destructors do not dispatch virtually.
}


/**
  \brief Initializes the heap (GeneralAllocator::Init) and, the first time, clears the metrics.
  \param pInitialCore                     Initial core memory, or NULL.
  \param nInitialCoreSize                 Its size.
  \param bShouldFreeInitialCore           Whether the core is freed when no longer used.
  \param bShouldTrimInitialCore           Whether the core may be trimmed.
  \param pInitialCoreFreeFunction         Frees the core, or NULL.
  \param pInitialCoreFreeFunctionContext  Context passed to pInitialCoreFreeFunction.
  \return                                 GeneralAllocator::Init's result.
*/
// 0x830D4AA8
bool GeneralAllocatorDebug::Init(void* pInitialCore, size_t nInitialCoreSize, bool bShouldFreeInitialCore, bool bShouldTrimInitialCore,
                                 CoreFreeFunction pInitialCoreFreeFunction, void* pInitialCoreFreeFunctionContext)
{
    // No mutex lock: the caller of Init is assumed to be thread-safe.

    const bool bReturnValue = GeneralAllocator::Init(pInitialCore, nInitialCoreSize, bShouldFreeInitialCore, bShouldTrimInitialCore,
                                                     pInitialCoreFreeFunction, pInitialCoreFreeFunctionContext);
    if(!mbInitializedDebug)
    {
        mbInitializedDebug = true;
        memset(mAllocationMetrics, 0, sizeof(mAllocationMetrics));
    }

    return bReturnValue;
}


/**
  \brief Frees all delayed-free blocks, shuts the heap down, then drops the debug data table
         (just forgotten when its memory came from this heap, which is gone now).
  \return  GeneralAllocator::Shutdown's result.
*/
// 0x830DFC38
bool GeneralAllocatorDebug::Shutdown()
{
    ClearDelayedFreeList(kDelayedFreePolicyNone, 0);
    const bool bReturnValue = GeneralAllocator::Shutdown();

    mbInitializedDebug = false;  // Set before the table is cleared, so the memory functions know that we are dead.
    if(mpAllocator == this)      // If GeneralAllocator::Shutdown killed the hash table and its nodes...
        mHashTable.Nuke();
    else
        mHashTable.Clear(true, true); // After GeneralAllocator::Shutdown, which may still describe blocks with our data.

    return bReturnValue;
}


/**
  \brief Returns this object as the interface with the given type id.
  \param id  GeneralAllocatorDebug::kTypeId or GeneralAllocator::kTypeId.
  \return    this, or NULL for another id.
*/
// 0x830CA118
void* GeneralAllocatorDebug::AsInterface(int id)
{
    if(id == GeneralAllocatorDebug::kTypeId)
        return static_cast<GeneralAllocatorDebug*>(this);
    return GeneralAllocator::AsInterface(id);
}


/**
  \brief The hash table's allocation function.
  \param n         Bytes.
  \param pContext  The GeneralAllocatorDebug.
  \return          The memory, or NULL.
*/
// 0x830E03C0
void* GeneralAllocatorDebug::HashAllocationFunction(size_t n, void* pContext)
{
    return ((GeneralAllocatorDebug*)pContext)->AllocatorMalloc(n);
}


/**
  \brief The hash table's free function.
  \param p         The memory.
  \param pContext  The GeneralAllocatorDebug.
*/
// 0x830D4B08
void GeneralAllocatorDebug::HashFreeFunction(void* p, void* pContext)
{
    return ((GeneralAllocatorDebug*)pContext)->AllocatorFree(p);
}


/**
  \brief Allocates memory for the debug layer itself: an internal block of this heap (freeing the
         delayed-free blocks when it runs out), or from the allocator set with SetAllocator.
  \param n  Bytes.
  \return   The memory, or NULL.
*/
// 0x830DFCC0
void* GeneralAllocatorDebug::AllocatorMalloc(size_t n)
{
    if(mpAllocator == this) // If our internal allocator is set to be ourselves...
    {
        const HeapValidationLevel hvlSaved(mAutoHeapValidationLevel);
        mAutoHeapValidationLevel = kHeapValidationLevelNone; // No heap validation in the middle of an operation.

        TryAllocation:
        void* const pData = MallocInternal(n, kAllocationFlagInternal); // MallocInternal, as Malloc would recurse into here.
        if(pData)
            SetChunkIsInternal(GetChunkPtrFromDataPtr(pData));
        else
        {
            // The malloc failed. If there are delayed-free blocks, free them and try again.
            if(mDelayedFreeChunkListHead.mpNextChunk != &mDelayedFreeChunkListHead)
            {
                ClearDelayedFreeList(kDelayedFreePolicyNone, 0);
                goto TryAllocation;
            }
        }

        mAutoHeapValidationLevel = hvlSaved;

        return pData;
    }
    return mpAllocator->Malloc(n, 0); // No kAllocationFlagInternal: that allocator is external to us.
}


/**
  \brief Frees memory AllocatorMalloc returned.
  \param p  The memory.
*/
// 0x830CA140
void GeneralAllocatorDebug::AllocatorFree(void* p)
{
    if(mpAllocator == this) // If our internal allocator is set to be ourselves...
    {
        // The hash table is cleared after the heap's Shutdown (Shutdown still describes blocks
        // with our data), but its memory may have come from this heap and so be gone already:
        // once shut down, the block is left alone (Shutdown has reported it as an internal
        // block).
        if(mbInitializedDebug)
        {
            const HeapValidationLevel hvlSaved(mAutoHeapValidationLevel);
            mAutoHeapValidationLevel = kHeapValidationLevelNone; // No heap validation in the middle of an operation.

            FreeInternal(p); // FreeInternal, as Free would recurse into here.

            mAutoHeapValidationLevel = hvlSaved;
        }
    }
    else
        mpAllocator->Free(p);
}


/**
  \brief Sets the allocator the debug layer's own memory comes from.
  \param pAllocator  The allocator, or NULL for this heap.
*/
// 0x830CA1C0
void GeneralAllocatorDebug::SetAllocator(GeneralAllocator* pAllocator)
{
    if(pAllocator)
        mpAllocator = pAllocator;
    else
        mpAllocator = this;
}


/**
  \brief Frees every delayed-free block.
*/
// 0x830DFD88
void GeneralAllocatorDebug::ClearDelayedFreeList()
{
    ClearDelayedFreeList(kDelayedFreePolicyNone, 0);
}


/**
  \brief Frees delayed-free blocks (oldest first) as a policy says: all of them, those beyond a
         count or a volume, or those freed longer ago than a time.
  \param delayedFreePolicy        The policy (kDelayedFreePolicyNone frees all).
  \param nDelayedFreePolicyValue  Its count, volume or seconds.
*/
// 0x830DD988
void GeneralAllocatorDebug::ClearDelayedFreeList(DelayedFreePolicy delayedFreePolicy, int nDelayedFreePolicyValue)
{
    PPMAutoMutex autoMutex(mpMutex);

    // Delayed-free chunks are not in the valid pointer table (the user has freed them).
    mnPtrValidationDisabled++;

    if(delayedFreePolicy == kDelayedFreePolicyNone) // If we should unilaterally clear all chunks...
    {
        while(mDelayedFreeChunkListHead.mpNextChunk != &mDelayedFreeChunkListHead)
        {
            Chunk* const pChunk      = mDelayedFreeChunkListHead.mpNextChunk;
            const  void* pData       = GetDataPtrFromChunkPtr(pChunk);
            const size_t nUsableSize = GeneralAllocator::GetUsableSize(pData); // Intentionally the inherited version.
            PPM_ASSERT(this, nUsableSize < 0x40000000, kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pChunk, pChunk); // Sanity check: else the chunk is probably corrupted.

            UnlinkChunk(pChunk);
            mDelayedFreeListSize--;
            mDelayedFreeVolume -= nUsableSize;
            FreeDelayedFreeChunk(pChunk); // This also checks the delayed free chunk.
        }
        PPM_ASSERT(this, (mDelayedFreeListSize == 0) && (mDelayedFreeVolume == 0), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
    }
    else if(delayedFreePolicy == kDelayedFreePolicyCount)
    {
        while((mDelayedFreeChunkListHead.mpNextChunk != &mDelayedFreeChunkListHead) && (mDelayedFreeListSize > (size_t)nDelayedFreePolicyValue))
        {
            Chunk* const pChunk      = mDelayedFreeChunkListHead.mpNextChunk;
            const  void* pData       = GetDataPtrFromChunkPtr(pChunk);
            const size_t nUsableSize = GeneralAllocator::GetUsableSize(pData);
            PPM_ASSERT(this, nUsableSize < 0x40000000, kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pChunk, pChunk);

            UnlinkChunk(pChunk);
            mDelayedFreeListSize--;
            mDelayedFreeVolume -= nUsableSize;
            FreeDelayedFreeChunk(pChunk);
        }
        PPM_ASSERT(this, (mDelayedFreeListSize < 0x80000000) && (mDelayedFreeVolume < 0x80000000), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
    }
    else if(delayedFreePolicy == kDelayedFreePolicyVolume)
    {
        while((mDelayedFreeChunkListHead.mpNextChunk != &mDelayedFreeChunkListHead) && (mDelayedFreeVolume > (size_t)nDelayedFreePolicyValue))
        {
            Chunk* const pChunk      = mDelayedFreeChunkListHead.mpNextChunk;
            const  void* pData       = GetDataPtrFromChunkPtr(pChunk);
            const size_t nUsableSize = GeneralAllocator::GetUsableSize(pData);
            PPM_ASSERT(this, nUsableSize < 0x40000000, kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pChunk, pChunk);

            UnlinkChunk(pChunk);
            mDelayedFreeListSize--;
            mDelayedFreeVolume -= nUsableSize;
            FreeDelayedFreeChunk(pChunk);
        }
        PPM_ASSERT(this, (mDelayedFreeListSize < 0x80000000) && (mDelayedFreeVolume < 0x80000000), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
    }
    else if(delayedFreePolicy == kDelayedFreePolicyTime)
    {
        unsigned nCurrentTime = GetPPMallocDebugTime();
        unsigned nEndTime     = nCurrentTime + (unsigned)nDelayedFreePolicyValue;

        if(nEndTime < nCurrentTime) // If wraparound occurred...
            nEndTime = 0;           // Flag all blocks for freeing.

        while(mDelayedFreeChunkListHead.mpNextChunk != &mDelayedFreeChunkListHead)
        {
            Chunk* const pChunk      = mDelayedFreeChunkListHead.mpNextChunk;
            const  void* pData       = GetDataPtrFromChunkPtr(pChunk);
            const size_t nUsableSize = GeneralAllocator::GetUsableSize(pData);
            PPM_ASSERT(this, nUsableSize < 0x40000000, kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], pChunk, pChunk);

            // Free stored the time of the free in the first bytes of the user data.
            unsigned nMostRecentTime(0);
            memcpy(&nMostRecentTime, GetDataPtrFromChunkPtr(pChunk), sizeof(nMostRecentTime));

            if(nMostRecentTime > nEndTime)
            {
                UnlinkChunk(pChunk);
                mDelayedFreeListSize--;
                mDelayedFreeVolume -= nUsableSize;
                FreeDelayedFreeChunk(pChunk);
            }
            else
                break;
        }
        PPM_ASSERT(this, (mDelayedFreeListSize < 0x80000000) && (mDelayedFreeVolume < 0x80000000), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
    }

    mnPtrValidationDisabled--;
}


/**
  \brief Really frees a delayed-free block, after checking its guard and delayed-free fills.
  \param pChunk  The chunk (already unlinked from the delayed-free list).
*/
// 0x830DB1A0
void GeneralAllocatorDebug::FreeDelayedFreeChunk(const Chunk* pChunk)
{
    // No mutex lock here because this is an internal function.
    PPM_ASSERT(this, !mpMutex || PPMMutexGetLockCount(mpMutex) > 0, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL); // Verify that the mutex is in fact locked.

    VerifyGuardFill(pChunk, true, false);
    VerifyDelayedFreeFill(pChunk);

    CollectMetrics(pChunk, false);

    // FreeInternal, not Free: the hook was already called when the user freed the block.
    FreeInternal(GetDataPtrFromChunkPtr(pChunk));
}


/**
  \brief Counts an allocation or free in the metrics (the allocation count always, the rest when
         metrics are enabled).
  \param pChunk   The chunk, or NULL.
  \param bMalloc  true for an allocation, false for a free.
*/
// 0x830CA1D8
void GeneralAllocatorDebug::CollectMetrics(const Chunk* pChunk, bool bMalloc)
{
    // No mutex lock here because this is an internal function.
    PPM_ASSERT(this, !mpMutex || PPMMutexGetLockCount(mpMutex) > 0, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL); // Verify that the mutex is in fact locked.

    // The historical count is kept even with metrics disabled, for kDebugDataIdAllocationCount.
    if(bMalloc)
        mnAllocationCountHistorical++;

    if(mbMetricsEnabled && pChunk)
    {
        const size_t nMMapExtraSize   = (GetChunkIsMMapped(pChunk) ? pChunk->mnPriorSize : 0);
        const size_t nChunkSize       = GetChunkSize(pChunk) + nMMapExtraSize;
        const size_t nUsableChunkSize = GetUsableChunkSize(pChunk);
        const size_t nSystemSize      = kDataPtrOffset + nMMapExtraSize;
        const size_t nDebugSize       = GetDebugDataLength(GetDataPtrFromChunkPtr(pChunk), kDebugDataLocationBlock);
        const size_t nUserSize        = (nUsableChunkSize - nDebugSize) - kDataPtrOffset;

        PPM_ASSERT(this, (nSystemSize + nDebugSize + nUserSize) == (nUsableChunkSize + nMMapExtraSize), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
        PPM_ASSERT(this, (nChunkSize == (nUsableChunkSize + nMMapExtraSize)) ||                                      // Debug build chunks, which don't extend into the next chunk.
                         ((nChunkSize + kSizeTypeSize) == (nUsableChunkSize + nMMapExtraSize)), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL); // Release build chunks, which extend into the next chunk by kSizeTypeSize bytes.

        if(bMalloc) // If this is from allocating, and not freeing...
        {
            // kMetricTypeAll
            mAllocationMetrics[kMetricTypeAll].mnAllocationCount++;
            mAllocationMetrics[kMetricTypeAll].mnAllocationCountHistorical++;
            mAllocationMetrics[kMetricTypeAll].mnAllocationVolume += nChunkSize;
            mAllocationMetrics[kMetricTypeAll].mnAllocationVolumeHistorical += nChunkSize;
            if(mAllocationMetrics[kMetricTypeAll].mnAllocationCountMax  < mAllocationMetrics[kMetricTypeAll].mnAllocationCount)
               mAllocationMetrics[kMetricTypeAll].mnAllocationCountMax  = mAllocationMetrics[kMetricTypeAll].mnAllocationCount;
            if(mAllocationMetrics[kMetricTypeAll].mnAllocationVolumeMax < mAllocationMetrics[kMetricTypeAll].mnAllocationVolume)
               mAllocationMetrics[kMetricTypeAll].mnAllocationVolumeMax = mAllocationMetrics[kMetricTypeAll].mnAllocationVolume;

            // kMetricTypeSystem
            mAllocationMetrics[kMetricTypeSystem].mnAllocationVolume += nSystemSize;
            mAllocationMetrics[kMetricTypeSystem].mnAllocationVolumeHistorical += nSystemSize;

            // kMetricTypeDebug
            mAllocationMetrics[kMetricTypeDebug].mnAllocationVolume += nDebugSize;
            mAllocationMetrics[kMetricTypeDebug].mnAllocationVolumeHistorical += nDebugSize;

            // kMetricTypeUser
            mAllocationMetrics[kMetricTypeUser].mnAllocationVolume += nUserSize;
            mAllocationMetrics[kMetricTypeUser].mnAllocationVolumeHistorical += nUserSize;
        }
        else // Else this is from freeing.
        {
            // kMetricTypeAll
            mAllocationMetrics[kMetricTypeAll].mnAllocationCount--;
            mAllocationMetrics[kMetricTypeAll].mnAllocationVolume -= nChunkSize;
            mAllocationMetrics[kMetricTypeAll].mnFreeCountHistorical++;
            mAllocationMetrics[kMetricTypeAll].mnFreeVolumeHistorical += nChunkSize;

            // kMetricTypeSystem
            mAllocationMetrics[kMetricTypeSystem].mnAllocationVolume -= nSystemSize;
            mAllocationMetrics[kMetricTypeSystem].mnFreeVolumeHistorical += nSystemSize;

            // kMetricTypeDebug
            mAllocationMetrics[kMetricTypeDebug].mnAllocationVolume -= nDebugSize;
            mAllocationMetrics[kMetricTypeDebug].mnFreeVolumeHistorical += nDebugSize;

            // kMetricTypeUser
            mAllocationMetrics[kMetricTypeUser].mnAllocationVolume -= nUserSize;
            mAllocationMetrics[kMetricTypeUser].mnFreeVolumeHistorical += nUserSize;
        }
    }
}


/**
  \brief Returns the metrics of one kind of allocation.
  \param metricsType  The MetricType.
  \return             Its metrics (the counts are those of kMetricTypeAll).
*/
// 0x830D4B18
const GeneralAllocatorDebug::Metrics& GeneralAllocatorDebug::GetMetrics(MetricType metricsType)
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

    return mAllocationMetrics[metricsType];
}


/**
  \brief Returns how many allocations were ever made.
  \return  The historical allocation count.
*/
// 0x830CA4C8
unsigned __int64 GeneralAllocatorDebug::GetAllocationCount() const
{
    return mnAllocationCountHistorical;
}


/**
  \brief Sets an option: kOptionEnableMetrics, kOptionEnablePtrValidation (the debug data table;
         it stays on while debug data is stored separately), or GeneralAllocator's options.
  \param option  The option.
  \param nValue  Its value.
*/
// 0x830D4BB8
void GeneralAllocatorDebug::SetOption(int option, int nValue)
{
    if(option == kOptionEnableMetrics)
    {
        // Only meaningful before any allocation, else the metrics are inconsistent.
        mbMetricsEnabled = (nValue != 0);
    }
    else if(option == kOptionEnablePtrValidation)
    {
        // Only possible before any allocation, else asserts trigger (the table would have to be
        // rebuilt from a walk of the heap).
        const bool bHashTableEnabled = (nValue != 0);

        if(mbHashTableEnabled != bHashTableEnabled)
        {
            // Separately stored debug data lives in the pointer validation table.
            if(!bHashTableEnabled && (mnDebugDataLocationDefault == kDebugDataLocationSeparate))
                return; // Ignore the request to disable pointer validation.

            mbHashTableEnabled = bHashTableEnabled;
            if(!bHashTableEnabled) // If disabling pointer validation...
                mHashTable.Clear(true, true);
        }
    }
    else
        GeneralAllocator::SetOption(option, nValue);
}


/**
  \brief Works out the debug records an allocation gets (from the default and next-allocation
         flags, name and place) and how much space they take in the block and separately.
  \param debugDataInfo     Receives the records' sizes, locations and values.
  \param nSize             The user size.
  \param nAllocationFlags  The allocation flags.
  \param nAlignment        The requested alignment, or 0.
  \param nAlignmentOffset  The requested alignment offset.
*/
// 0x830DB288
void GeneralAllocatorDebug::GetDebugInfoForAllocation(DebugDataInfo& debugDataInfo, size_t nSize, int nAllocationFlags, size_t nAlignment, size_t nAlignmentOffset)
{
    // No mutex lock here because this is an internal function.
    PPM_ASSERT(this, !mpMutex || PPMMutexGetLockCount(mpMutex) > 0, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL); // Verify that the mutex is in fact locked.

    const unsigned nCurrentDebugDataFlags = (mnDebugDataFlags | mnNextDebugDataFlags);
    DebugDataInfoShared* pInfo;

    for(size_t i(0); i < kDebugDataIdInternalCount; i++)
    {
        debugDataInfo.mShared[i].mnRecordSize       = 0;
        debugDataInfo.mShared[i].mnRecordDataSize   = 0;
        debugDataInfo.mShared[i].mDebugDataLocation = kDebugDataLocationDefault;
    }
    debugDataInfo.mnUserSize = nSize; // The guard fill starts right after the user data.

    // The debug block's size field itself.
    debugDataInfo.mnDebugDataSize = kDebugBlockSizeSize;

    // Allocator field.
    if(nCurrentDebugDataFlags & (1 << kDebugDataIdAllocator))
    {
        pInfo = &debugDataInfo.mShared[kDebugDataIdAllocator];
        pInfo->mnRecordDataSize   = sizeof(GeneralAllocatorDebug*);
        pInfo->mnRecordSize       = GetDebugDataRecordLength(pInfo->mnRecordDataSize);
        pInfo->mDebugDataLocation = GetDefaultDebugDataLocation(kDebugDataIdAllocator);
    }

    // Size field.
    if(nCurrentDebugDataFlags & (1 << kDebugDataIdSize))
    {
        pInfo = &debugDataInfo.mShared[kDebugDataIdSize];
        pInfo->mnRecordDataSize   = sizeof(debugDataInfo.mnUserSize);
        pInfo->mnRecordSize       = GetDebugDataRecordLength(pInfo->mnRecordDataSize);
        pInfo->mDebugDataLocation = GetDefaultDebugDataLocation(kDebugDataIdSize);
    }

    // Allocation flags field (only for non-zero flags).
    if((nCurrentDebugDataFlags & (1 << kDebugDataIdFlags)) && nAllocationFlags)
    {
        pInfo = &debugDataInfo.mShared[kDebugDataIdFlags];
        pInfo->mnRecordDataSize   = sizeof(debugDataInfo.mnAllocationFlags);
        pInfo->mnRecordSize       = GetDebugDataRecordLength(pInfo->mnRecordDataSize);
        pInfo->mDebugDataLocation = GetDefaultDebugDataLocation(kDebugDataIdFlags);
        debugDataInfo.mnAllocationFlags = nAllocationFlags;
    }

    // Alignment field: the alignment, and the offset when there is one.
    if(nCurrentDebugDataFlags & (1 << kDebugDataIdAlignment))
    {
        pInfo = &debugDataInfo.mShared[kDebugDataIdAlignment];
        pInfo->mnRecordDataSize         = nAlignment ? (nAlignmentOffset ? 2 * sizeof(size_t) : sizeof(size_t)) : 0;
        pInfo->mnRecordSize             = GetDebugDataRecordLength(pInfo->mnRecordDataSize);
        pInfo->mDebugDataLocation       = GetDefaultDebugDataLocation(kDebugDataIdAlignment);
        debugDataInfo.mnAlignment       = nAlignment;
        debugDataInfo.mnAlignmentOffset = nAlignmentOffset;
    }

    // Allocation name (whenever one was given; the flag is not checked).
    if(mpNextAllocationName)
    {
        pInfo = &debugDataInfo.mShared[kDebugDataIdName];
        pInfo->mnRecordDataSize   = strlen(mpNextAllocationName) + 1; // '+ 1' for trailing 0.
        pInfo->mnRecordSize       = GetDebugDataRecordLength(pInfo->mnRecordDataSize);
        pInfo->mDebugDataLocation = GetDefaultDebugDataLocation(kDebugDataIdName);
    }

    // Allocation place (whenever one was given).
    if(mpNextAllocationFile)
    {
        pInfo = &debugDataInfo.mShared[kDebugDataIdPlace];
        pInfo->mnRecordDataSize   = sizeof(FileLineInfo);
        pInfo->mnRecordSize       = GetDebugDataRecordLength(pInfo->mnRecordDataSize);
        pInfo->mDebugDataLocation = GetDefaultDebugDataLocation(kDebugDataIdPlace);
        debugDataInfo.mFileLineInfo.mpFile = mpNextAllocationFile; // The pointer, not a copy: the file name is assumed constant.
        debugDataInfo.mFileLineInfo.mnLine = mnNextAllocationLine;
    }

    // Call stack field.
    if(nCurrentDebugDataFlags & (1 << kDebugDataIdCallStack))
    {
        pInfo = &debugDataInfo.mShared[kDebugDataIdCallStack];
        pInfo->mnRecordDataSize   = sizeof(void*) * GetCallStack(debugDataInfo.mpReturnAddressArray, 24);
        pInfo->mnRecordSize       = GetDebugDataRecordLength(pInfo->mnRecordDataSize);
        pInfo->mDebugDataLocation = GetDefaultDebugDataLocation(kDebugDataIdCallStack);
    }

    // Checksum field.
    if(nCurrentDebugDataFlags & (1 << kDebugDataIdChecksum))
    {
        pInfo = &debugDataInfo.mShared[kDebugDataIdChecksum];
        pInfo->mnRecordDataSize   = sizeof(size_t);
        pInfo->mnRecordSize       = GetDebugDataRecordLength(pInfo->mnRecordDataSize);
        pInfo->mDebugDataLocation = GetDefaultDebugDataLocation(kDebugDataIdChecksum);
    }

    // Historical count field.
    if(nCurrentDebugDataFlags & (1 << kDebugDataIdAllocationCount))
    {
        pInfo = &debugDataInfo.mShared[kDebugDataIdAllocationCount];
        pInfo->mnRecordDataSize   = sizeof(mnAllocationCountHistorical);
        pInfo->mnRecordSize       = GetDebugDataRecordLength(pInfo->mnRecordDataSize);
        pInfo->mDebugDataLocation = GetDefaultDebugDataLocation(kDebugDataIdAllocationCount);
    }

    // Time field.
    if(nCurrentDebugDataFlags & (1 << kDebugDataIdAllocationTime))
    {
        pInfo = &debugDataInfo.mShared[kDebugDataIdAllocationTime];
        pInfo->mnRecordDataSize   = sizeof(size_t);
        pInfo->mnRecordSize       = GetDebugDataRecordLength(pInfo->mnRecordDataSize);
        pInfo->mDebugDataLocation = GetDefaultDebugDataLocation(kDebugDataIdAllocationTime);
    }

    // Guard fill field.
    if(nCurrentDebugDataFlags & (1 << kDebugDataIdGuard))
    {
        pInfo = &debugDataInfo.mShared[kDebugDataIdGuard];
        pInfo->mnRecordDataSize   = GetGuardSizeForBlock(nSize);
        pInfo->mnRecordSize       = GetDebugDataRecordLength(pInfo->mnRecordDataSize);
        pInfo->mDebugDataLocation = kDebugDataLocationBlock; // Guard fills by design always go into the block.
    }

    // Overhead field.
    if(nCurrentDebugDataFlags & (1 << kDebugDataIdOverhead))
    {
        pInfo = &debugDataInfo.mShared[kDebugDataIdOverhead];
        pInfo->mnRecordDataSize   = sizeof(size_t);
        pInfo->mnRecordSize       = GetDebugDataRecordLength(pInfo->mnRecordDataSize);
        pInfo->mDebugDataLocation = GetDefaultDebugDataLocation(kDebugDataIdOverhead);
    }

    // Group id field.
    if(nCurrentDebugDataFlags & (1 << kDebugDataIdGroup))
    {
        pInfo = &debugDataInfo.mShared[kDebugDataIdGroup];
        pInfo->mnRecordDataSize   = sizeof(mnCurrentGroupId);
        pInfo->mnRecordSize       = GetDebugDataRecordLength(pInfo->mnRecordDataSize);
        pInfo->mDebugDataLocation = GetDefaultDebugDataLocation(kDebugDataIdGroup);
    }

    // Sum the memory usage in the block and separately.
    debugDataInfo.mnBlockUsage    = debugDataInfo.mnDebugDataSize;
    debugDataInfo.mnSeparateUsage = debugDataInfo.mnDebugDataSize;

    for(size_t j(0); j < kDebugDataIdInternalCount; j++)
    {
        if(debugDataInfo.mShared[j].mDebugDataLocation == kDebugDataLocationBlock)
            debugDataInfo.mnBlockUsage    += debugDataInfo.mShared[j].mnRecordSize;
        else
            debugDataInfo.mnSeparateUsage += debugDataInfo.mShared[j].mnRecordSize;
    }
}


/**
  \brief Writes a new allocation's 'new' fill and debug records (the guard record last, right
         after the user data, its fill extended back to the end of the user data) and enters
         the block in the debug data table.
  \param debugDataInfo    The records, from GetDebugInfoForAllocation.
  \param pData            The allocation.
  \param bAttemptNewFill  Whether to write the 'new' fill (not for Calloc, already zeroed).
  \return                 false if the block could not be entered in the table.
*/
// 0x830E03D0
bool GeneralAllocatorDebug::SetDebugInfoForAllocation(DebugDataInfo& debugDataInfo, void* pData, bool bAttemptNewFill)
{
    // No mutex lock here because this is an internal function.
    PPM_ASSERT(this, !mpMutex || PPMMutexGetLockCount(mpMutex) > 0, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL); // Verify that the mutex is in fact locked.

    const Chunk* const pChunk           = GetChunkPtrFromDataPtr(pData);
    const size_type    nUsableChunkSize = GetUsableChunkSize(pChunk);

    // Write the 'new' fill (over all usable bytes; the records below overwrite some of them).
    if(bAttemptNewFill && (mnFillNew != kDefaultFillValueDisabled))
    {
        const size_t nUsableSize = GeneralAllocator::GetUsableSize(pData); // Intentionally the inherited version.
        memset(pData, mnFillNew, nUsableSize);
    }

    // The debug data size, zero until records are added below.
    char* const pPosition = (char*)pChunk + nUsableChunkSize - sizeof(DebugDataLengthType);
    memset(pPosition, 0, sizeof(DebugDataLengthType));

    // After the size is set: AddToDebugDataMap can trigger internal allocations and block
    // validations, which read it.
    if(AddToDebugDataMap(pData, debugDataInfo.mnSeparateUsage, NULL, false))
    {
        if((debugDataInfo.mnBlockUsage    > kDebugBlockSizeSize) || // If there is any debug information...
           (debugDataInfo.mnSeparateUsage > kDebugBlockSizeSize))
        {
            DebugDataInfoShared* pInfo;

            // Allocator field.
            pInfo = &debugDataInfo.mShared[kDebugDataIdAllocator];
            if(pInfo->mnRecordSize)
            {
                PPM_ASSERT(this, pInfo->mnRecordDataSize == sizeof(GeneralAllocatorDebug*), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
                const GeneralAllocatorDebug* const pThis = this;
                SetDebugData(pData, kDebugDataIdAllocator, &pThis, pInfo->mnRecordDataSize, pInfo->mDebugDataLocation);
            }

            // Size field.
            pInfo = &debugDataInfo.mShared[kDebugDataIdSize];
            if(pInfo->mnRecordSize)
            {
                PPM_ASSERT(this, pInfo->mnRecordDataSize == sizeof(debugDataInfo.mnUserSize), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
                SetDebugData(pData, kDebugDataIdSize, &debugDataInfo.mnUserSize, pInfo->mnRecordDataSize, pInfo->mDebugDataLocation);
            }

            // Allocation flags field.
            pInfo = &debugDataInfo.mShared[kDebugDataIdFlags];
            if(pInfo->mnRecordSize)
            {
                PPM_ASSERT(this, pInfo->mnRecordDataSize == sizeof(debugDataInfo.mnAllocationFlags), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
                SetDebugData(pData, kDebugDataIdFlags, &debugDataInfo.mnAllocationFlags, pInfo->mnRecordDataSize, pInfo->mDebugDataLocation);
            }

            // Alignment field.
            pInfo = &debugDataInfo.mShared[kDebugDataIdAlignment];
            if(pInfo->mnRecordSize)
            {
                if(debugDataInfo.mnAlignmentOffset)
                {
                    const size_t pArray[2] = { debugDataInfo.mnAlignment, debugDataInfo.mnAlignmentOffset };
                    PPM_ASSERT(this, pInfo->mnRecordDataSize == sizeof(pArray), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
                    SetDebugData(pData, kDebugDataIdAlignment, pArray, pInfo->mnRecordDataSize, pInfo->mDebugDataLocation);
                }
                else
                {
                    PPM_ASSERT(this, pInfo->mnRecordDataSize == sizeof(debugDataInfo.mnAlignment), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
                    SetDebugData(pData, kDebugDataIdAlignment, &debugDataInfo.mnAlignment, pInfo->mnRecordDataSize, pInfo->mDebugDataLocation);
                }
            }

            // Name field.
            pInfo = &debugDataInfo.mShared[kDebugDataIdName];
            if(pInfo->mnRecordSize)
            {
                // Protect against an mpNextAllocationName that is NULL, though that shouldn't happen.
                if(mpNextAllocationName)
                {
                    PPM_ASSERT(this, pInfo->mnRecordDataSize == (strlen(mpNextAllocationName) + 1), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
                    SetDebugData(pData, kDebugDataIdName, mpNextAllocationName, pInfo->mnRecordDataSize, pInfo->mDebugDataLocation);
                }
                else
                {
                    const char emptyName = 0;
                    SetDebugData(pData, kDebugDataIdName, &emptyName, 1, pInfo->mDebugDataLocation);
                }
            }

            // Place field.
            pInfo = &debugDataInfo.mShared[kDebugDataIdPlace];
            if(pInfo->mnRecordSize)
            {
                PPM_ASSERT(this, pInfo->mnRecordDataSize == sizeof(debugDataInfo.mFileLineInfo), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
                SetDebugData(pData, kDebugDataIdPlace, &debugDataInfo.mFileLineInfo, pInfo->mnRecordDataSize, pInfo->mDebugDataLocation);
            }

            // Call stack field.
            pInfo = &debugDataInfo.mShared[kDebugDataIdCallStack];
            if(pInfo->mnRecordSize)
                SetDebugData(pData, kDebugDataIdCallStack, debugDataInfo.mpReturnAddressArray, pInfo->mnRecordDataSize, pInfo->mDebugDataLocation);

            // Checksum field.
            pInfo = &debugDataInfo.mShared[kDebugDataIdChecksum];
            if(pInfo->mnRecordSize)
            {
                size_t zero(0);
                PPM_ASSERT(this, pInfo->mnRecordDataSize == sizeof(zero), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
                SetDebugData(pData, kDebugDataIdChecksum, &zero, pInfo->mnRecordDataSize, pInfo->mDebugDataLocation);
            }

            // Count field.
            pInfo = &debugDataInfo.mShared[kDebugDataIdAllocationCount];
            if(pInfo->mnRecordSize)
            {
                PPM_ASSERT(this, pInfo->mnRecordDataSize == sizeof(mnAllocationCountHistorical), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
                SetDebugData(pData, kDebugDataIdAllocationCount, &mnAllocationCountHistorical, pInfo->mnRecordDataSize, pInfo->mDebugDataLocation);
            }

            // Time field.
            pInfo = &debugDataInfo.mShared[kDebugDataIdAllocationTime];
            if(pInfo->mnRecordSize)
            {
                const size_t nCurrentTime = (size_t)GetPPMallocDebugTime();
                PPM_ASSERT(this, pInfo->mnRecordDataSize == sizeof(nCurrentTime), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
                SetDebugData(pData, kDebugDataIdAllocationTime, &nCurrentTime, pInfo->mnRecordDataSize, pInfo->mDebugDataLocation);
            }

            // The guard record is written last (below), closest to the user data, so that
            // overruns are caught more easily.

            // Overhead field: the usable size beyond the user size, less the kSizeTypeSize bytes
            // an optimized build overlaps with the next chunk (closest to what users expect).
            pInfo = &debugDataInfo.mShared[kDebugDataIdOverhead];
            if(pInfo->mnRecordSize)
            {
                const size_t nOverhead = (nUsableChunkSize - debugDataInfo.mnUserSize) - kSizeTypeSize;
                PPM_ASSERT(this, pInfo->mnRecordDataSize == sizeof(nOverhead), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
                SetDebugData(pData, kDebugDataIdOverhead, &nOverhead, pInfo->mnRecordDataSize, pInfo->mDebugDataLocation);
            }

            // Group id field.
            pInfo = &debugDataInfo.mShared[kDebugDataIdGroup];
            if(pInfo->mnRecordSize)
            {
                PPM_ASSERT(this, pInfo->mnRecordDataSize == sizeof(mnCurrentGroupId), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
                SetDebugData(pData, kDebugDataIdGroup, &mnCurrentGroupId, pInfo->mnRecordDataSize, pInfo->mDebugDataLocation);
            }

            // Guard record (last, closest to the user data).
            pInfo = &debugDataInfo.mShared[kDebugDataIdGuard];
            if(pInfo->mnRecordSize)
            {
                void* pGuardField = SetDebugData(pData, kDebugDataIdGuard, NULL, pInfo->mnRecordDataSize, pInfo->mDebugDataLocation);
                PPM_ASSERT(this, pGuardField, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);

                if(pGuardField)
                {
                    memset(pGuardField, mnFillGuard, pInfo->mnRecordDataSize);

                    // The block can be bigger than asked for: the guard fill is extended back to
                    // right after the user data, so that any overrun is caught.
                    const DebugDataLengthType nDifference = (DebugDataLengthType)((const char*)pGuardField - ((const char*)pData + debugDataInfo.mnUserSize));
                    PPM_ASSERT(this, nDifference < 16384, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);

                    if((size_t)(nDifference - 1) < 16384) // If there is any space (0 < nDifference <= 16384)...
                    {
                        // Fill the difference area.
                        memset((char*)pData + debugDataInfo.mnUserSize, mnFillGuard, nDifference);

                        // The guard field's new size (size of just the guard fill area).
                        const DebugDataLengthType nFieldSize = (DebugDataLengthType)(pInfo->mnRecordDataSize + nDifference);
                        memcpy((char*)pGuardField + pInfo->mnRecordDataSize + kDebugRecordIdSize, &nFieldSize, sizeof(nFieldSize));

                        // The new debug data size (size of all debug data).
                        DebugDataLengthType nDebugDataSize;
                        memcpy(&nDebugDataSize, pPosition, sizeof(nDebugDataSize));
                        nDebugDataSize = (DebugDataLengthType)(nDebugDataSize + nDifference);
                        memcpy(pPosition, &nDebugDataSize, sizeof(nDebugDataSize));
                    }
                }
            }

            // Don't put any new record types here; they should be done before the guard record.
        }

        return true;
    }

    return false;
}


/**
  \brief Formats an allocation place as "file, line", "file, line, function" or "function" (the
         file without its directory).
  \param pBuffer        The output buffer.
  \param nBufferLength  Its capacity.
  \param pFile          The file, or NULL.
  \param nLine          The line.
  \param pFunction      The function, or NULL.
  \return               The string's length.
*/
// 0x830CA4D0
size_t GeneralAllocatorDebug::FormatPlace(char* pBuffer, size_t nBufferLength, const char* pFile, int nLine, const char* pFunction) const
{
    // No mutex lock here because this is an internal function.
    PPM_ASSERT(this, !mpMutex || PPMMutexGetLockCount(mpMutex) > 0, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL); // Verify that the mutex is in fact locked.

    char* pCurrent = pBuffer;
    char* pEnd     = pBuffer + nBufferLength - 1; // -1 to leave space for the terminating zero.

    *pCurrent = 0;

    if(pFile)
    {
        // Throw away the directory, leaving just the file name.
        const char* pFileUsed = pFile + strlen(pFile);
        while((pFileUsed >= pFile) && (*pFileUsed != '\\') && (*pFileUsed != '/'))
            --pFileUsed;
        ++pFileUsed;

        // Copy the file name
        while((pCurrent < pEnd) && *pFileUsed)
            *pCurrent++ = *pFileUsed++;

        // Add a comma
        if((pCurrent + 2) < pEnd)
            *pCurrent++ = ',', *pCurrent++ = ' ';

        // Append the line number
        char buffer[32];
        sprintf(buffer, "%d", nLine);
        const char* pLine = buffer;
        while((pCurrent < pEnd) && *pLine)
            *pCurrent++ = *pLine++;
    }

    if(pFunction)
    {
        if(pFile)
        {
            // Add a comma
            if((pCurrent + 2) < pEnd)
                *pCurrent++ = ',', *pCurrent++ = ' ';
        }

        // Copy the function name (to the end of the buffer: the length is not checked).
        while(pCurrent < pEnd)
            *pCurrent++ = *pFunction++;
    }

    *pCurrent = 0; // There is always space for it (see pEnd).

    return (size_t)(pCurrent - pBuffer);
}


/**
  \brief Allocates memory with the debug records the current settings ask for. The hook calls
         are made here rather than by GeneralAllocator::Malloc: the exit hook must come after the
         debug data is written.
  \param nUserSize         Bytes.
  \param nAllocationFlags  AllocationFlags.
  \return                  The memory, or NULL.
*/
// 0x830E0CB0
void* GeneralAllocatorDebug::Malloc(size_t nUserSize, int nAllocationFlags)
{
    void* pReturnValue;

    // Locked only for GetDebugInfoForAllocation (it reads mpNextAllocationName and so on): no
    // mutex may stay locked across the external hook function.
    if(mpMutex)
        PPMMutexLock(mpMutex);
    DebugDataInfo debugDataInfo;
    GetDebugInfoForAllocation(debugDataInfo, nUserSize, nAllocationFlags, kMinAlignment);
    const size_t nSize = nUserSize + debugDataInfo.mnBlockUsage;
    if(mpMutex)
        PPMMutexUnlock(mpMutex);

    if(nSize < nUserSize) // If there was integer wraparound due to an overly large request...
        return NULL;

    if(mpHookFunction)
    {
        const HookInfo hookInfo = { this, true, kHookTypeMalloc, kHookSubTypeMalloc, nSize, NULL, 0, nSize, NULL, 0, nAllocationFlags, NULL, NULL, 0 };
        mpHookFunction(&hookInfo, mpHookFunctionContext);
    }

    {
        PPMAutoMutex autoMutex(mpMutex);

        TryAllocation:
        pReturnValue = MallocInternal(nSize, nAllocationFlags);

        if(pReturnValue)
        {
            if(SetDebugInfoForAllocation(debugDataInfo, pReturnValue, true)) // This in turn calls AddToDebugDataMap.
                CollectMetrics(GetChunkPtrFromDataPtr(pReturnValue), true);
            else
            {
                FreeInternal(pReturnValue);
                pReturnValue = NULL;
            }
        }
        else
        {
            // The malloc failed. If there are delayed-free blocks, free them and try again.
            if(mDelayedFreeChunkListHead.mpNextChunk != &mDelayedFreeChunkListHead)
            {
                ClearDelayedFreeList(kDelayedFreePolicyNone, 0);
                goto TryAllocation;
            }
        }
    }

    if(mpHookFunction)
    {
        const HookInfo hookInfo = { this, false, kHookTypeMalloc, kHookSubTypeMalloc, nSize, NULL, 0, nSize, NULL, 0, nAllocationFlags, pReturnValue, NULL, 0 };
        mpHookFunction(&hookInfo, mpHookFunctionContext);
    }

    return pReturnValue;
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
// 0x830D4C30
void* GeneralAllocatorDebug::MallocDebug(size_t nSize, int nAllocationFlags, unsigned nDebugDataFlags, const char* pName, const char* pFile, int nLine)
{
    // Locked for the whole operation (hooks included): the next-allocation settings must hold
    // until Malloc has read them.
    PPMAutoMutex autoMutex(mpMutex);

    mnNextDebugDataFlags = nDebugDataFlags;
    mpNextAllocationName = pName;
    mpNextAllocationFile = pFile;
    mnNextAllocationLine = nLine;

    void* const pReturnValue = Malloc(nSize, nAllocationFlags);

    mnNextDebugDataFlags = 0;
    mpNextAllocationName = NULL;
    mpNextAllocationFile = NULL;
    mnNextAllocationLine = 0;

    return pReturnValue;
}


/**
  \brief Allocates aligned memory with the debug records the current settings ask for.
  \param nUserSize         Bytes.
  \param nAlignment        The alignment (a power of 2).
  \param nAlignmentOffset  The offset into the block that is to be aligned.
  \param nAllocationFlags  AllocationFlags.
  \return                  The memory, or NULL.
*/
// 0x830E0EF0
void* GeneralAllocatorDebug::MallocAligned(size_t nUserSize, size_t nAlignment, size_t nAlignmentOffset, int nAllocationFlags)
{
    void* pReturnValue;

    // See Malloc about this locking.
    if(mpMutex)
        PPMMutexLock(mpMutex);
    DebugDataInfo debugDataInfo;
    GetDebugInfoForAllocation(debugDataInfo, nUserSize, nAllocationFlags, nAlignment, nAlignmentOffset);
    const size_t nSize = nUserSize + debugDataInfo.mnBlockUsage;
    if(mpMutex)
        PPMMutexUnlock(mpMutex);

    // The hook gets the alignment offset in mnSizeOutput.
    if(mpHookFunction)
    {
        const HookInfo hookInfo = { this, true, kHookTypeMalloc, kHookSubTypeMallocAligned, nSize, NULL, 0, nSize, NULL, nAlignment, nAllocationFlags, NULL, NULL, nAlignmentOffset };
        mpHookFunction(&hookInfo, mpHookFunctionContext);
    }

    {
        PPMAutoMutex autoMutex(mpMutex);

        TryAllocation:
        pReturnValue = GeneralAllocator::MallocAlignedInternal(nSize, nAlignment, nAlignmentOffset, nAllocationFlags);
        PPM_ASSERT(this, (nAlignment == 0) || PPM_IsAligned((char*)pReturnValue + nAlignmentOffset, nAlignment), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, pReturnValue);

        if(pReturnValue)
        {
            if(SetDebugInfoForAllocation(debugDataInfo, pReturnValue, true)) // This in turn calls AddToDebugDataMap.
                CollectMetrics(GetChunkPtrFromDataPtr(pReturnValue), true);
            else
            {
                FreeInternal(pReturnValue);
                pReturnValue = NULL;
            }
        }
        else
        {
            // The malloc failed. If there are delayed-free blocks, free them and try again.
            if(mDelayedFreeChunkListHead.mpNextChunk != &mDelayedFreeChunkListHead)
            {
                ClearDelayedFreeList(kDelayedFreePolicyNone, 0);
                goto TryAllocation;
            }
        }
    }

    if(mpHookFunction)
    {
        const HookInfo hookInfo = { this, false, kHookTypeMalloc, kHookSubTypeMallocAligned, nSize, NULL, 0, nSize, NULL, nAlignment, nAllocationFlags, pReturnValue, NULL, nAlignmentOffset };
        mpHookFunction(&hookInfo, mpHookFunctionContext);
    }

    return pReturnValue;
}


/**
  \brief MallocAligned with a name, a place and extra debug records for this allocation.
  \param nSize             Bytes.
  \param nAlignment        The alignment (a power of 2).
  \param nAlignmentOffset  The offset into the block that is to be aligned.
  \param nAllocationFlags  AllocationFlags.
  \param nDebugDataFlags   Extra debug records (bits by DebugDataId).
  \param pName             The allocation's name, or NULL.
  \param pFile             The allocating file, or NULL.
  \param nLine             The allocating line.
  \return                  The memory, or NULL.
*/
// 0x830D4CE8
void* GeneralAllocatorDebug::MallocAlignedDebug(size_t nSize, size_t nAlignment, size_t nAlignmentOffset, int nAllocationFlags,
                                                unsigned nDebugDataFlags, const char* pName, const char* pFile, int nLine)
{
    // See MallocDebug about this locking.
    PPMAutoMutex autoMutex(mpMutex);

    mnNextDebugDataFlags = nDebugDataFlags;
    mpNextAllocationName = pName;
    mpNextAllocationFile = pFile;
    mnNextAllocationLine = nLine;

    void* const pReturnValue = MallocAligned(nSize, nAlignment, nAlignmentOffset, nAllocationFlags);
    PPM_ASSERT(this, (nAlignment == 0) || PPM_IsAligned((char*)pReturnValue + nAlignmentOffset, nAlignment), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, pReturnValue);

    mnNextDebugDataFlags = 0;
    mpNextAllocationName = NULL;
    mpNextAllocationFile = NULL;
    mnNextAllocationLine = 0;

    return pReturnValue;
}


/**
  \brief Allocates zeroed memory with the debug records the current settings ask for: one
         element of the total size, so the debug data can be added to it.
  \param nElementCount     Element count.
  \param nElementSize      Element size.
  \param nAllocationFlags  AllocationFlags.
  \return                  The memory, or NULL.
*/
// 0x830E1168
void* GeneralAllocatorDebug::Calloc(size_t nElementCount, size_t nElementSize, int nAllocationFlags)
{
    void* pReturnValue;

    const size_t nCallocSize = nElementCount * nElementSize;

    // See Malloc about this locking.
    if(mpMutex)
        PPMMutexLock(mpMutex);
    DebugDataInfo debugDataInfo;
    GetDebugInfoForAllocation(debugDataInfo, nCallocSize, nAllocationFlags, kMinAlignment);
    const size_t nSize = nCallocSize + debugDataInfo.mnBlockUsage;
    if(mpMutex)
        PPMMutexUnlock(mpMutex);

    if(mpHookFunction)
    {
        const HookInfo hookInfo = { this, true, kHookTypeMalloc, kHookSubTypeCalloc, nSize, NULL, 1, nSize, NULL, 0, nAllocationFlags, NULL, NULL, 0 };
        mpHookFunction(&hookInfo, mpHookFunctionContext);
    }

    {
        PPMAutoMutex autoMutex(mpMutex);

        TryAllocation:
        pReturnValue = GeneralAllocator::CallocInternal(1, nSize, nAllocationFlags);

        if(pReturnValue)
        {
            if(SetDebugInfoForAllocation(debugDataInfo, pReturnValue, false)) // No 'new' fill: Calloc's memory is zeroed.
                CollectMetrics(GetChunkPtrFromDataPtr(pReturnValue), true);
            else
            {
                FreeInternal(pReturnValue);
                pReturnValue = NULL;
            }
        }
        else
        {
            // The malloc failed. If there are delayed-free blocks, free them and try again.
            if(mDelayedFreeChunkListHead.mpNextChunk != &mDelayedFreeChunkListHead)
            {
                ClearDelayedFreeList(kDelayedFreePolicyNone, 0);
                goto TryAllocation;
            }
        }
    }

    if(mpHookFunction)
    {
        const HookInfo hookInfo = { this, false, kHookTypeMalloc, kHookSubTypeCalloc, nSize, NULL, 1, nSize, NULL, 0, nAllocationFlags, pReturnValue, NULL, 0 };
        mpHookFunction(&hookInfo, mpHookFunctionContext);
    }

    return pReturnValue;
}


/**
  \brief Calloc with a name, a place and extra debug records for this allocation.
  \param nElementCount     Element count.
  \param nElementSize      Element size.
  \param nAllocationFlags  AllocationFlags.
  \param nDebugDataFlags   Extra debug records (bits by DebugDataId).
  \param pName             The allocation's name, or NULL.
  \param pFile             The allocating file, or NULL.
  \param nLine             The allocating line.
  \return                  The memory, or NULL.
*/
// 0x830D4E18
void* GeneralAllocatorDebug::CallocDebug(size_t nElementCount, size_t nElementSize, int nAllocationFlags,
                                         unsigned nDebugDataFlags, const char* pName, const char* pFile, int nLine)
{
    // See MallocDebug about this locking.
    PPMAutoMutex autoMutex(mpMutex);

    mnNextDebugDataFlags = nDebugDataFlags;
    mpNextAllocationName = pName;
    mpNextAllocationFile = pFile;
    mnNextAllocationLine = nLine;

    void* const pReturnValue = Calloc(nElementCount, nElementSize, nAllocationFlags);

    mnNextDebugDataFlags = 0;
    mpNextAllocationName = NULL;
    mpNextAllocationFile = NULL;
    mnNextAllocationLine = 0;

    return pReturnValue;
}


/**
  \brief Reallocates memory, keeping the block's debug data: it is saved (on the stack, or in an
         internal block when large), the block reallocated with room for it, and copied to the
         new block's end. A NULL pointer is a Malloc with the current settings' debug records.
         Blocks freed here are not delayed.
  \param pData             The memory, or NULL.
  \param nNewUserSize      The new size.
  \param nAllocationFlags  AllocationFlags.
  \return                  The memory, or NULL.
*/
// 0x830E1388
void* GeneralAllocatorDebug::Realloc(void* pData, size_t nNewUserSize, int nAllocationFlags)
{
    void*         pReturnValue;
    size_t        nNewSize;
    const Chunk*  pChunk;
    size_t        nDebugDataSize;
    DebugDataInfo debugDataInfo;
    char          pDebugDataSavedStack[1024]; // Stack memory is fastest; heap memory only for debug data too large for it.
    void*         pDebugDataSaved;

    {
        PPMAutoMutex autoMutex(mpMutex);
        void*        pDebugDataSavedHeap = NULL;

        if(pData)
        {
            void* pDebugDataSource;

            pChunk         = GetChunkPtrFromDataPtr(pData);
            nDebugDataSize = GetDebugDataLength(pData, kDebugDataLocationBlock, &pDebugDataSource);

            if(nDebugDataSize > (sizeof(pDebugDataSavedStack) - 32)) // Give some leeway.
            {
                TryAllocation1:
                pDebugDataSaved = pDebugDataSavedHeap = MallocInternal(nDebugDataSize, kAllocationFlagInternal);
                if(pDebugDataSaved)
                    SetChunkIsInternal(GetChunkPtrFromDataPtr(pDebugDataSaved));
                else
                {
                    // The malloc failed. If there are delayed-free blocks, free them and try again.
                    if(mDelayedFreeChunkListHead.mpNextChunk != &mDelayedFreeChunkListHead)
                    {
                        ClearDelayedFreeList(kDelayedFreePolicyNone, 0);
                        goto TryAllocation1;
                    }

                    return NULL; // There isn't an elegant way out here.
                }
            }
            else
                pDebugDataSaved = pDebugDataSavedStack;

            if(pDebugDataSaved) // Always true here.
                memmove(pDebugDataSaved, pDebugDataSource, nDebugDataSize);

            nNewSize = nNewUserSize + nDebugDataSize;

            PPM_ASSERT(this, VerifyFromDebugDataMap(pData), kGAErrorBadUserPtr, kGAErrorText[kGAErrorBadUserPtr], NULL, NULL); // If this fails, it is probably the user's fault.
        }
        else
        {
            // Reallocating NULL is a Malloc (done here, so the tracking and the hooks stay right).
            pChunk          = NULL;
            nDebugDataSize  = 0;
            pDebugDataSaved = NULL;

            GetDebugInfoForAllocation(debugDataInfo, nNewUserSize, nAllocationFlags, kMinAlignment);
            nNewSize = nNewUserSize + debugDataInfo.mnBlockUsage;
        }

        if(mpHookFunction)
        {
            // Unlocked across the hook function, as the other allocation functions do.
            Lock(false);
            const HookInfo hookInfo = { this, true, kHookTypeMalloc, kHookSubTypeRealloc, nNewSize, pData, 0, nNewSize, NULL, 0, nAllocationFlags, NULL, NULL, 0 };
            mpHookFunction(&hookInfo, mpHookFunctionContext);
            Lock(true);
        }

        // Counted as a free and then an allocation; after the entry hook, as elsewhere.
        CollectMetrics(pChunk, false);

        TryAllocation2:
        pReturnValue = ReallocInternal(pData, nNewSize, nAllocationFlags);

        if(pReturnValue) // NULL may or may not signal failure; it depends on the input.
        {
            if(pData) // If the user passed in a valid pointer (reallocating NULL is a malloc)...
            {
                Chunk* const    pChunkNew           = GetChunkPtrFromDataPtr(pReturnValue);
                const size_type nUsableChunkSizeNew = GetUsableChunkSize(pChunkNew);

                if(pDebugDataSaved)
                    memcpy((char*)pChunkNew + nUsableChunkSizeNew - nDebugDataSize, pDebugDataSaved, nDebugDataSize);
                else // Else at least clear the debug information.
                    memset((char*)pChunkNew + nUsableChunkSizeNew - sizeof(DebugDataLengthType), 0, sizeof(DebugDataLengthType));

                // Update the valid pointer information.
                if(mbHashTableEnabled)
                {
                    char** ppDebugBlock = NULL;
                    const bool bResult = mHashTable.Find(pData, &ppDebugBlock);
                    PPM_ASSERT(this, bResult, kGAErrorBadUserPtr, kGAErrorText[kGAErrorBadUserPtr], NULL, NULL); // If this fails, it is probably the user's fault.

                    if(bResult)
                    {
                        // When the block did not move, the pointer is already in the map.
                        if(pReturnValue != pData)
                        {
                            char* const pDebugBlock = *ppDebugBlock;
                            RemoveFromDebugDataMap(pData, false); // Don't free the debug block: it moves to the new pointer.
                            if(!AddToDebugDataMap(pReturnValue, 0, pDebugBlock, false))
                            {
                                FreeInternal(pReturnValue);
                                pReturnValue = NULL;
                            }
                        }
                    }
                }

                // Update kDebugDataIdSize.
                if(pReturnValue)
                {
                    void* const pDebugData = GetDebugData(pReturnValue, kDebugDataIdSize, NULL, 0);
                    if(pDebugData)
                        memcpy(pDebugData, &nNewUserSize, sizeof(nNewUserSize));

                    CollectMetrics(pChunkNew, true);
                }
            }
            else // Else malloc-like behaviour: the same as Malloc.
            {
                if(SetDebugInfoForAllocation(debugDataInfo, pReturnValue, true)) // This in turn calls AddToDebugDataMap.
                    CollectMetrics(GetChunkPtrFromDataPtr(pReturnValue), true);
                else
                {
                    FreeInternal(pReturnValue);
                    pReturnValue = NULL;
                }
            }
        }
        else // Else the return value was NULL.
        {
            // If there are delayed-free blocks, free them and try again.
            if(mDelayedFreeChunkListHead.mpNextChunk != &mDelayedFreeChunkListHead)
            {
                ClearDelayedFreeList(kDelayedFreePolicyNone, 0);
                goto TryAllocation2;
            }

            if(pData)
                RemoveFromDebugDataMap(pData, true);
        }

        if(pDebugDataSavedHeap)
            FreeInternal(pDebugDataSavedHeap);
    }

    if(mpHookFunction)
    {
        const HookInfo hookInfo = { this, false, kHookTypeMalloc, kHookSubTypeRealloc, nNewSize, pData, 0, nNewSize, NULL, 0, nAllocationFlags, pReturnValue, NULL, 0 };
        mpHookFunction(&hookInfo, mpHookFunctionContext);
    }

    return pReturnValue;
}


/**
  \brief Frees memory: checks the pointer and the guard fill, then frees the block or, with a
         delayed-free policy, fills it with the delayed-free fill and holds it in the
         delayed-free list (blocks too small for the list pointers are freed at once).
  \param pData  The memory, or NULL.
*/
// 0x830DDEB8
void GeneralAllocatorDebug::Free(void* pData)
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

            const bool bPointerIsValid = VerifyFromDebugDataMap(pData);
            PPM_ASSERT(this, bPointerIsValid, kGAErrorBadUserPtr, kGAErrorText[kGAErrorBadUserPtr], NULL, NULL); // The user's fault: double-freed, or another heap's pointer.

            if(bPointerIsValid)
            {
                ClearDelayedFreeList(mDelayedFreePolicy, mDelayedFreePolicyValue);

                Chunk* const pChunk = GetChunkPtrFromDataPtr(pData);
                VerifyGuardFill(pChunk, false, false); // Verify that guard values are as expected.

                if(mDelayedFreePolicy == kDelayedFreePolicyNone)
                {
                    CollectMetrics(pChunk, false);
                    FreeInternal(pData);
                }
                else // else we do delayed freeing of the block.
                {
                    const size_t nUsableSize = GetUsableSize(pData); // User-level usable size (not including our debug data).

                    // The block holds the list pointers while delayed: too small for them, it is
                    // freed now.
                    if(nUsableSize < kChunkListPointersSize)
                    {
                        CollectMetrics(pChunk, false);
                        FreeInternal(pData);
                    }
                    else
                    {
                        // The delayed-free fill goes after the list pointers (mpPrevChunk/mpNextChunk).
                        memset((char*)pData + kChunkListPointersSize, mnFillDelayedFree, nUsableSize - kChunkListPointersSize);

                        // With a time policy, the time of the free goes in the first bytes.
                        if(mDelayedFreePolicy == kDelayedFreePolicyTime)
                        {
                            const unsigned nFreeTime = GetPPMallocDebugTime();
                            memcpy(pData, &nFreeTime, sizeof(nFreeTime));
                        }

                        LinkChunk(pChunk, &mDelayedFreeChunkListHead, mDelayedFreeChunkListHead.mpNextChunk);
                        mDelayedFreeListSize++;
                        mDelayedFreeVolume += GeneralAllocator::GetUsableSize(pData); // GeneralAllocator's usable size, not ours.
                    }
                }

                RemoveFromDebugDataMap(pData, true);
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
  \brief GeneralAllocator's MallocInternal with a zero debug data length at the block's end, so
         that every block has valid (empty) debug data; internal blocks get room for it.
  \param nSize             Bytes.
  \param nAllocationFlags  AllocationFlags.
  \return                  The memory, or NULL.
*/
// 0x830D4ED8
void* GeneralAllocatorDebug::MallocInternal(size_t nSize, int nAllocationFlags)
{
    const int bAttachDebugData = (nAllocationFlags & kAllocationFlagInternal); // True if called internally and not by the user.

    if(bAttachDebugData)
        nSize += sizeof(DebugDataLengthType);

    void* const pReturnValue = GeneralAllocator::MallocInternal(nSize, nAllocationFlags);

    if(pReturnValue) // Regardless of bAttachDebugData: every block must have a valid debug data size.
    {
        const Chunk* const pChunk           = GetChunkPtrFromDataPtr(pReturnValue);
        const size_type    nUsableChunkSize = GetUsableChunkSize(pChunk);
        char* const        pPosition        = (char*)pChunk + nUsableChunkSize - sizeof(DebugDataLengthType);
        memset(pPosition, 0, sizeof(DebugDataLengthType));
    }

    return pReturnValue;
}


/**
  \brief Returns the usable size of an allocation less its debug data (a fast-bin chunk, freed
         by the user, has no debug data: GeneralAllocator's size).
  \param pData  The allocation.
  \return       The size.
*/
// 0x830D4F38
size_t GeneralAllocatorDebug::GetUsableSize(const void* pData) const
{
    // No mutex lock: the data is owned by the calling thread and won't change.

    const Chunk* const pChunk = GetChunkPtrFromDataPtr(pData);

    if(!GetChunkIsFastBin(pChunk))
    {
        const size_type     nUsableChunkSize = GetUsableChunkSize(pChunk);
        const char* const   pPosition        = (const char*)pChunk + nUsableChunkSize - sizeof(DebugDataLengthType);
        DebugDataLengthType nDebugDataSize; // Size of all debug data, not including this size field.
        memcpy(&nDebugDataSize, pPosition, sizeof(DebugDataLengthType));

        const char* const pPositionEnd = pPosition - nDebugDataSize;
#line 1943
        PPM_ASSERT(this, pPositionEnd >= pData, kGAErrorCorruptedHeap, kGAErrorText[kGAErrorCorruptedHeap], pChunk, pData); // If this fails, the user probably corrupted the heap.

        if(pPositionEnd >= pData)
            return (size_t)(pPositionEnd - (const char*)pData);
    }

    return GeneralAllocator::GetUsableSize(pData);
}


/**
  \brief Validates the heap (GeneralAllocator::ValidateHeap), then the delayed-free blocks'
         fills, at higher levels the guard fills and table entries of all allocated blocks, and
         the chunks in the pointer table.
  \param heapValidationLevel  The level.
  \return                     true if the heap is valid.
*/
// 0x830DB610
bool GeneralAllocatorDebug::ValidateHeap(HeapValidationLevel heapValidationLevel)
{
    bool bReturnValue(true);

    if(!mbHeapValidationActive) // If not already checking the heap... (recursion prevention)
    {
        if(!GeneralAllocator::ValidateHeap(heapValidationLevel))
            bReturnValue = false;

        if(bReturnValue)
        {
            mbHeapValidationActive = true; // So that the calls below don't validate recursively.

            PPMAutoMutex autoMutex(mpMutex);

            // Validate the delayed free chunk list.
            for(const Chunk* pChunk = mDelayedFreeChunkListHead.mpNextChunk;
                 pChunk != &mDelayedFreeChunkListHead;
                 pChunk = pChunk->mpNextChunk)
            {
                CheckDelayedFreeChunk(pChunk);
            }

            // Check guard fills of allocated memory.
            if(heapValidationLevel > kHeapValidationLevelBasic)
            {
                SnapshotImage storage;

                const void* const pContext = ReportBegin(NULL, kBlockTypeAllocated, false, &storage, sizeof(storage));

                for(const BlockInfo* pBlockInfo = ReportNext(pContext, kBlockTypeAllocated); pBlockInfo; pBlockInfo = ReportNext(pContext, kBlockTypeAllocated))
                {
                    const Chunk* const pChunkTemp = GetChunkPtrFromDataPtr(pBlockInfo->mpData);

                    if(!VerifyFromDebugDataMap(pBlockInfo->mpData))
                        bReturnValue = false;

                    if(!VerifyGuardFill(pChunkTemp, false, true))
                        bReturnValue = false;
                }
                ReportEnd(pContext);
            }

            // Check the chunk of every pointer in the valid pointer table: a user could nuke a
            // chunk header and, with the previous chunk header, make the chunk 'disappear' from
            // the heap. (Each entry's value, its separate debug block, is what gets checked.)
            if(mbHashTableEnabled && (mpAllocator == this))
            {
                for(size_t b = 0; b < mHashTable.mnHashTableSize; b++) // For each bucket...
                {
                    for(HashTable::HashPair* pEntry = mHashTable.mppHashTable[b]; pEntry; pEntry = pEntry->mpNext)
                    {
                        Chunk* const pChunk = GetChunkPtrFromDataPtr(pEntry->mpValue);
                        CheckUsedChunk(pChunk);
                    }
                }
            }

            mbHeapValidationActive = false;
        }
    }

    return bReturnValue;
}


/**
  \brief Frees the delayed-free blocks, then traces the allocated memory.
  \param pTraceFunction         Receives each line, or NULL for the default.
  \param pTraceFunctionContext  Passed to it.
  \param pStorage               Snapshot storage, or NULL.
  \param nStorageSize           Its size.
  \param nBlockTypeFlags        The block types to trace.
*/
// 0x830DE160
void GeneralAllocatorDebug::TraceAllocatedMemory(TraceFunction pTraceFunction, void* pTraceFunctionContext,
                                                 void* pStorage, size_t nStorageSize, int nBlockTypeFlags)
{
    ClearDelayedFreeList(kDelayedFreePolicyNone, 0);
    GeneralAllocator::TraceAllocatedMemory(pTraceFunction, pTraceFunctionContext, pStorage, nStorageSize, nBlockTypeFlags);
}


/**
  \brief Frees the delayed-free blocks, then takes a heap snapshot.
  \param nBlockTypeFlags  The block types to include.
  \param bMakeCopy        Whether to copy the block information.
  \param pStorage         Storage for it, or NULL.
  \param nStorageSize     Its size.
  \return                 The snapshot, or NULL.
*/
// 0x830DE1B8
void* GeneralAllocatorDebug::TakeSnapshot(int nBlockTypeFlags, bool bMakeCopy, void* pStorage, size_t nStorageSize)
{
    ClearDelayedFreeList(kDelayedFreePolicyNone, 0);
    return GeneralAllocator::TakeSnapshot(nBlockTypeFlags, bMakeCopy, pStorage, nStorageSize);
}


/**
  \brief Frees a snapshot.
  \param pSnapshot  The snapshot.
*/
// 0x830CA6B0
void GeneralAllocatorDebug::FreeSnapshot(void* pSnapshot)
{
    return GeneralAllocator::FreeSnapshot(pSnapshot);
}


/**
  \brief Sets the delayed-free policy (freeing the blocks delayed so far when it changes).
  \param policy  The DelayedFreePolicy.
  \param value   Its count, volume or seconds.
*/
// 0x830DE208
void GeneralAllocatorDebug::SetDelayedFreePolicy(DelayedFreePolicy policy, int value)
{
    PPMAutoMutex autoMutex(mpMutex);

    if(mDelayedFreePolicy != policy)
    {
        ClearDelayedFreeList(kDelayedFreePolicyNone, 0);
        mDelayedFreePolicy      = policy;
        mDelayedFreePolicyValue = value;
    }
}


/**
  \brief Enters an allocation in the debug data table, with a new separate debug block of the
         given size (its first and last two bytes hold its size and its debug data size) or an
         existing one. Does nothing (and succeeds) while the table is disabled.
  \param pData            The allocation.
  \param nDebugBlockSize  Size of the separate debug block to create (when pDebugBlock is NULL).
  \param pDebugBlock      An existing separate debug block, or NULL.
  \param bAllowDuplicate  Whether pData may already be in the table (else asserts).
  \return                 true if pData is in the table (or the table is disabled).
*/
// 0x830DFD98
bool GeneralAllocatorDebug::AddToDebugDataMap(const void* pData, size_t nDebugBlockSize, char* pDebugBlock, bool bAllowDuplicate)
{
    // No mutex lock here because this is an internal function.
    PPM_ASSERT(this, !mpMutex || PPMMutexGetLockCount(mpMutex) > 0, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL); // Verify that the mutex is in fact locked.

    bool bReturnValue = true;

    if(mbHashTableEnabled)
    {
        const bool bResult = mHashTable.Find(pData, NULL);
        PPM_ASSERT(this, bAllowDuplicate || !bResult, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL); // Also happens when the user frees blocks with the wrong allocator.

        if(!bResult)
        {
            bReturnValue = false; // Until the code below succeeds.

            bool bDebugBlockAllocated = false;

            PPM_ASSERT(this, pDebugBlock || (nDebugBlockSize >= sizeof(DebugDataLengthType)), kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
            if(!pDebugBlock && nDebugBlockSize)
            {
                pDebugBlock = (char*)AllocatorMalloc(nDebugBlockSize);
                if(pDebugBlock)
                {
                    *((DebugDataLengthType*)pDebugBlock) = (DebugDataLengthType)nDebugBlockSize;
                    memset(pDebugBlock + nDebugBlockSize - sizeof(DebugDataLengthType), 0, sizeof(DebugDataLengthType)); // No debug data yet.
                    bDebugBlockAllocated = true;
                }
            }

            if(pDebugBlock)
            {
                if(mHashTable.Insert(pData, pDebugBlock))
                    bReturnValue = true;
                else if(bDebugBlockAllocated)
                    AllocatorFree(pDebugBlock);
            }
        }
    }

    return bReturnValue;
}


/**
  \brief Removes an allocation from the debug data table.
  \param pData           The allocation.
  \param bFreeDebugData  Also frees its separate debug block.
  \return                true if it was in the table.
*/
// 0x830CA6E8
bool GeneralAllocatorDebug::RemoveFromDebugDataMap(const void* pData, bool bFreeDebugData)
{
    // No mutex lock here because this is an internal function.
    PPM_ASSERT(this, !mpMutex || PPMMutexGetLockCount(mpMutex) > 0, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL); // Verify that the mutex is in fact locked.

    bool bReturnValue;

    if(mbHashTableEnabled)
    {
        bReturnValue = mHashTable.Find(pData, NULL);
        PPM_ASSERT(this, bReturnValue, kGAErrorChunkOutsideHeap, kGAErrorText[kGAErrorChunkOutsideHeap], NULL, pData); // The user probably corrupted the heap.

        if(bReturnValue)
            mHashTable.Remove(pData, bFreeDebugData);
    }
    else
        bReturnValue = false;

    return bReturnValue;
}


/**
  \brief Tells whether a pointer is a live allocation (always true while pointer validation is
         off or suspended).
  \param pData  The pointer.
  \return       true if it is valid.
*/
// 0x830CA850
bool GeneralAllocatorDebug::VerifyFromDebugDataMap(const void* pData) const
{
    // No mutex lock here because this is an internal function.
    PPM_ASSERT(this, !mpMutex || PPMMutexGetLockCount(mpMutex) > 0, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL); // Verify that the mutex is in fact locked.

    return !mbHashTableEnabled || mnPtrValidationDisabled || mHashTable.Find(pData, NULL);
}


/**
  \brief Validates an address: a specific allocation through the pointer table when it is on,
         else as GeneralAllocator does.
  \param pData        The address.
  \param addressType  kAddressTypeOwned, kAddressTypeAllocated or kAddressTypeSpecific.
  \return             The valid address, or NULL.
*/
// 0x830D5020
const void* GeneralAllocatorDebug::ValidateAddress(const void* pData, int addressType) const
{
    PPMAutoMutex autoMutex(mpMutex);

    const void* pReturnValue = NULL;

    if((addressType == kAddressTypeSpecific) && mbHashTableEnabled)
    {
        if(VerifyFromDebugDataMap(pData))
            pReturnValue = pData;
    }
    else
        pReturnValue = GeneralAllocator::ValidateAddress(pData, addressType);

    return pReturnValue;
}


/**
  \brief Sets the debug fill bytes, refilling the free blocks, delayed-free blocks and guard
         fills that have the old ones. Disabling the delayed-free fill turns delayed frees off,
         disabling the guard fill turns guard records off.
  \param cFree         Fill of free memory.
  \param cDelayedFree  Fill of delayed-free blocks.
  \param cNew          Fill of new allocations.
  \param cGuard        Guard fill.
  \param cUnusedCore   Fill of unused core.
*/
// 0x830D50D0
void GeneralAllocatorDebug::SetFillValues(unsigned char cFree, unsigned char cDelayedFree,
                                          unsigned char cNew,  unsigned char cGuard,
                                          unsigned char cUnusedCore)
{
    PPMAutoMutex autoMutex(mpMutex);

    // These need nothing done when they change.
    mnFillNew        = cNew;
    mnFillUnusedCore = cUnusedCore;

    // Free memory fills
    if(mnFillFree != cFree) // If there is a free fill change...
    {
        mnFillFree = cFree;

        // Refill all free chunks of every core block.
        CoreBlock* pCoreBlock = mHeadCoreBlock.mpNextCoreBlock;
        while(pCoreBlock != &mHeadCoreBlock) // For each core block...
        {
            const Chunk* pChunk      = (Chunk*)pCoreBlock->mpCore;
            const Chunk* pFenceChunk = GetFenceChunk(pCoreBlock);

            while(pChunk < pFenceChunk) // For each chunk in the core block...
            {
                if(!GetChunkIsInUse(pChunk)) // If this is a free chunk (and thus has a free fill).
                {
                    void* const pFill = GetPostHeaderPtrFromChunkPtr(pChunk);
                    const size_type nChunkSize = GetChunkSize(pChunk);
                    memset(pFill, mnFillFree, nChunkSize - sizeof(Chunk));
                }
                pChunk = GetNextChunk(pChunk);
            }

            pCoreBlock = pCoreBlock->mpNextCoreBlock;
        }
    }

    // Delayed free fills
    if(mnFillDelayedFree != cDelayedFree) // If there is a delayed free fill change...
    {
        mnFillDelayedFree = cDelayedFree;

        if(mnFillDelayedFree == kDefaultFillValueDisabled)
            mDelayedFreePolicy = kDelayedFreePolicyNone;

        // The fills are updated even when disabled, for consistent debug data.
        for(const Chunk* pChunk = mDelayedFreeChunkListHead.mpNextChunk;
             pChunk != &mDelayedFreeChunkListHead;
             pChunk = pChunk->mpNextChunk)
        {
            const unsigned char* pData = (const unsigned char*)GetDataPtrFromChunkPtr(pChunk);
            const size_t nUsableSize = GetUsableSize(pData); // User-level usable size (not including our debug data).

            // The delayed-free fill goes after the list pointers (mpPrevChunk/mpNextChunk).
            memset((char*)pData + kChunkListPointersSize, mnFillDelayedFree, nUsableSize - kChunkListPointersSize);
        }
    }

    // Guard fills
    if(mnFillGuard != cGuard) // If there is a guard fill change...
    {
        mnFillGuard = cGuard;

        if(mnFillGuard == kDefaultFillValueDisabled)
            mnDebugDataFlags &= ~(1 << kDebugDataIdGuard);

        // The fills are updated even when disabled, for consistent debug data.
        const void* const pContext = ReportBegin(NULL, kBlockTypeAllocated, false, NULL, 0);

        for(const BlockInfo* pBlockInfo = ReportNext(pContext, kBlockTypeAllocated); pBlockInfo; pBlockInfo = ReportNext(pContext, kBlockTypeAllocated))
        {
            size_t             nActualDataLength;
            const Chunk* const pChunkTemp = (const Chunk*)pBlockInfo->mpBlock;
            const char*  const pData      = (const char*)GetDataPtrFromChunkPtr(pChunkTemp);
            char*              pDebugData = (char*)GetDebugData(pData, kDebugDataIdGuard, NULL, 0, &nActualDataLength, kDebugDataLocationBlock);

            if(pDebugData) // If a guard fill field was found...
            {
                const char* const pDebugDataEnd = pDebugData + nActualDataLength;

                // Bytes under the list pointers are not refilled.
                if(pDebugData < (pData + kChunkListPointersSize))
                    pDebugData += (size_t)((pData + kChunkListPointersSize) - pDebugData);

                memset(pDebugData, (int)mnFillGuard, (size_t)(pDebugDataEnd - pDebugData));
            }
        }
        ReportEnd(pContext);
    }
}


/**
  \brief Sets the guard fill size: a ratio of the block size, within a minimum and a maximum
         (a ratio or maximum of 0 turns guard records off).
  \param fGuardSizeRatio  The ratio (0 to 8).
  \param nMinGuardSize    The minimum.
  \param nMaxGuardSize    The maximum.
*/
// 0x830D5350
void GeneralAllocatorDebug::SetGuardSize(float fGuardSizeRatio, size_t nMinGuardSize, size_t nMaxGuardSize)
{
    PPMAutoMutex autoMutex(mpMutex);

    mfGuardSizeRatio = fGuardSizeRatio;
    mnMinGuardSize   = nMinGuardSize;
    mnMaxGuardSize   = nMaxGuardSize;

    if(mfGuardSizeRatio < 0.f)          // Sanity check.
       mfGuardSizeRatio = 0.f;
    if(mfGuardSizeRatio > 8.f)          // Sanity check.
       mfGuardSizeRatio = 8.f;
    if(mnMinGuardSize > nMaxGuardSize)  // if min > max, chop it.
       mnMinGuardSize = nMaxGuardSize;

    if((mfGuardSizeRatio == 0) || (mnMaxGuardSize == 0))
        mnDebugDataFlags &= ~(1 << kDebugDataIdGuard);
}


/**
  \brief Returns the guard fill size for a block size (0 while guard records are off).
  \param nBlockSize  The user size.
  \return            The guard size.
*/
// 0x830D5420
size_t GeneralAllocatorDebug::GetGuardSizeForBlock(size_t nBlockSize)
{
    PPMAutoMutex autoMutex(mpMutex);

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
  \brief Checks a block's guard fill (its first 64 bytes; bytes under the list pointers of a
         block in a list are skipped).
  \param pChunk           The chunk.
  \param bChunkIsInAList  Whether the chunk is in a list (delayed free).
  \param bForceVerify     Check even while guard records are off.
  \return                 false (after a failure notification) if the fill was overwritten.
*/
// 0x830D54E0
bool GeneralAllocatorDebug::VerifyGuardFill(const Chunk* pChunk, bool bChunkIsInAList, bool bForceVerify) const
{
    // No mutex lock here because this is an internal function.
    PPM_ASSERT(this, !mpMutex || PPMMutexGetLockCount(mpMutex) > 0, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL); // Verify that the mutex is in fact locked.

    if(bForceVerify || (mnDebugDataFlags & (1 << kDebugDataIdGuard))) // Not while the guard fill system is disabled.
    {
        size_t nActualDataLength;
        const unsigned char* pData      = (const unsigned char*)GetDataPtrFromChunkPtr(pChunk);
        const unsigned char* pDebugData = (const unsigned char*)GetDebugData(pData, kDebugDataIdGuard, NULL, 0, &nActualDataLength, kDebugDataLocationBlock);

        if(pDebugData) // If a guard fill field was found...
        {
            // At most 64 bytes, else verification takes too long.
            const unsigned char* const pDebugDataEnd = pDebugData + PPM_MIN(nActualDataLength, 64);

            // A chunk in a list (delayed free) has its list pointers over the start of the
            // user data, which may overlap the guard fill: those bytes are ignored.
            if(bChunkIsInAList && (pDebugData < (pData + kChunkListPointersSize)))
                pDebugData += (size_t)((pData + kChunkListPointersSize) - pDebugData);

            if(!MemoryFillCheck(pDebugData, (size_t)(pDebugDataEnd - pDebugData), mnFillGuard))
            {
                DoFailureNotification(pChunk, "GeneralAllocatorDebug::VerifyGuardFill failure.");
                return false;
            }
        }

        // A missing guard record is no error: guards may have been enabled after the block was
        // allocated.
    }
    return true;
}


/**
  \brief Checks a delayed-free block's fill (at most its first 256 bytes, after the list
         pointers and, with a time policy, the time of the free): catches writes after free.
  \param pChunk  The chunk.
  \return        false (after a failure notification) if the fill was overwritten.
*/
// 0x830D5630
bool GeneralAllocatorDebug::VerifyDelayedFreeFill(const Chunk* pChunk) const
{
    // No mutex lock here because this is an internal function.
    PPM_ASSERT(this, !mpMutex || PPMMutexGetLockCount(mpMutex) > 0, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL); // Verify that the mutex is in fact locked.

    const unsigned char* pData = (const unsigned char*)GetDataPtrFromChunkPtr(pChunk);
    const size_t nUsableSize   = GetUsableSize(pData); // User-level usable size.

    if(nUsableSize > kChunkListPointersSize) // If there was enough room for any delayed free fill...
    {
        // At most 256 bytes, else verification takes too long.
        const unsigned char* const pDataEnd = pData + PPM_MIN(nUsableSize, 256);

        pData += kChunkListPointersSize;
        if(mDelayedFreePolicy == kDelayedFreePolicyTime) // The time of the free is in the first
            pData += sizeof(mDelayedFreePolicyValue);    // bytes after the list pointers.

        if(!MemoryFillCheck(pData, (size_t)(pDataEnd - pData), mnFillDelayedFree))
        {
            DoFailureNotification(pChunk, "GeneralAllocatorDebug::VerifyDelayedFreeFill failure.");
            return false;
        }
    }
    return true;
}


/**
  \brief Reports a fill error to the assertion failure function: the message followed by a
         description of the chunk.
  \param pChunk    The chunk.
  \param pMessage  The message.
*/
// 0x830CA968
void GeneralAllocatorDebug::DoFailureNotification(const Chunk* pChunk, const char* pMessage) const
{
    char         messageString[768];
    const size_t nStringLength  = (sizeof(messageString) / sizeof(messageString[0])) - 1;
    const size_t nMessageLength = strlen(pMessage);

#line 2498
    PPM_ASSERT(this, (nMessageLength + 1) < nStringLength, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
    if((nMessageLength + 1) < nStringLength) // '+1' for the '\n' we append to the end.
    {
        strcpy(messageString, pMessage);
        messageString[nMessageLength] = '\n';
        DescribeChunk(pChunk, messageString + (nMessageLength + 1), nStringLength - (nMessageLength + 1), true);
        AssertionFailure(messageString, kGAErrorChunkFillError, kGAErrorText[kGAErrorChunkFillError], pChunk, pChunk);
    }
}


/**
  \brief Checks a delayed-free chunk.
  \param pChunk  The chunk.
  \return        The error count.
*/
// 0x830D5738
int GeneralAllocatorDebug::CheckDelayedFreeChunk(const Chunk* pChunk)
{
    // No mutex lock here because this is an internal function.
    PPM_ASSERT(this, !mpMutex || PPMMutexGetLockCount(mpMutex) > 0, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL); // Verify that the mutex is in fact locked.

    int nErrorCount = 0;

    if(!VerifyDelayedFreeFill(pChunk))
        nErrorCount++;

    // CheckFreeChunk cannot be used: it expects another fill and the chunk marked free.

    return nErrorCount;
}


/**
  \brief Describes a chunk: GeneralAllocator's description plus the allocation flags, name,
         place and call stack records.
  \param pChunk          The chunk.
  \param pBuffer         The output buffer.
  \param nBufferLength   Its capacity.
  \param bAppendLineEnd  Whether to end with the record delimiter.
  \return                The length written.
*/
// 0x830D57E0
size_t GeneralAllocatorDebug::DescribeChunk(const Chunk* pChunk, char* pBuffer, size_t nBufferLength, bool bAppendLineEnd) const
{
    PPMAutoMutex autoMutex(mpMutex);

    const void* const pData          = GetDataPtrFromChunkPtr(pChunk);
    const char* const pBufferEnd     = pBuffer + nBufferLength;
    char*             pBufferCurrent = pBuffer;

    const size_t nGALength = GeneralAllocator::DescribeChunk(pChunk, pBufferCurrent, nBufferLength, false);
    pBufferCurrent += nGALength;

    // Remove the record delimiter GeneralAllocator::DescribeChunk may have appended.
    if((pBufferCurrent > pBuffer) && (pBufferCurrent[-1] == mcTraceRecordDelimiter))
        *--pBufferCurrent = 0;

    // Allocation flags.
    int nAllocationFlags;

    if(GetDebugData(pData, kDebugDataIdFlags, &nAllocationFlags, sizeof(nAllocationFlags)) && nAllocationFlags)
    {
        if((pBufferEnd - pBufferCurrent) >= 24) // If there is enough space for the worst case...
        {
            strcpy(pBufferCurrent, "flags:");
            pBufferCurrent += 6; // += strlen("flags:");

            if(nAllocationFlags & kAllocationFlagHigh)
            {
                strcpy(pBufferCurrent, " high");
                pBufferCurrent += 5; // += strlen(" high");
            }

            if(nAllocationFlags & kAllocationFlagEndFit)
            {
                strcpy(pBufferCurrent, " end-fit");
                pBufferCurrent += 8; // += strlen(" end-fit");
            }

            *pBufferCurrent++ = (char)mcTraceFieldDelimiter;
            *pBufferCurrent = 0;
        }
    }

    // Allocation name.
    char   messageString[512];
    size_t nFieldDataLength = sizeof(messageString) / sizeof(messageString[0]);

    if(GetDebugData(pData, kDebugDataIdName, messageString, nFieldDataLength, &nFieldDataLength) && nFieldDataLength)
    {
        if((size_t)(pBufferEnd - pBufferCurrent) >= (nFieldDataLength + 12)) // If there is enough space...
        {
            const size_t nLength = (size_t)PPM_Snprintf(pBufferCurrent, (size_t)(pBufferEnd - pBufferCurrent), "name: %s%c", messageString, mcTraceFieldDelimiter);
            PPM_ASSERT(this, nLength > 0, kGAErrorDebugMemoryExhaustion, kGAErrorText[kGAErrorDebugMemoryExhaustion], NULL, NULL);
            pBufferCurrent += nLength;
        }
    }

    // Allocation place.
    FileLineInfo fileLineInfo;

    if(GetDebugData(pData, kDebugDataIdPlace, &fileLineInfo, sizeof(fileLineInfo)))
    {
        const size_t nFileNameLength = strlen(fileLineInfo.mpFile);

        if((size_t)(pBufferEnd - pBufferCurrent) >= (nFileNameLength + 22)) // If there is enough space...
        {
            const size_t nLength = (size_t)PPM_Snprintf(pBufferCurrent, (size_t)(pBufferEnd - pBufferCurrent), "loc: %s, %d%c", fileLineInfo.mpFile, fileLineInfo.mnLine, mcTraceFieldDelimiter);
            PPM_ASSERT(this, nLength > 0, kGAErrorDebugMemoryExhaustion, kGAErrorText[kGAErrorDebugMemoryExhaustion], NULL, NULL);
            pBufferCurrent += nLength;
        }
    }

    // Allocation call stack.
    void* pReturnAddressArray[24];

    if(GetDebugData(pData, kDebugDataIdCallStack, pReturnAddressArray, sizeof(pReturnAddressArray), &nFieldDataLength) && nFieldDataLength)
    {
        if((pBufferEnd - pBufferCurrent) > 32) // If there's room for at least "stack: 0x12345678\t\0"
        {
            strcpy(pBufferCurrent, "stack: ");
            pBufferCurrent += 7; // += strlen("stack: ");

            const size_t nOutputCapacity = (size_t)(pBufferEnd - pBufferCurrent) - 4; // Room for the field and record delimiters.
            const size_t nCharsWritten   = DescribeCallStack((const void**)pReturnAddressArray, nFieldDataLength / sizeof(void*), pBufferCurrent, nOutputCapacity);
            pBufferCurrent += nCharsWritten;

            PPM_ASSERT(this, (pBufferEnd - pBufferCurrent) > 0, kGAErrorDebugMemoryExhaustion, kGAErrorText[kGAErrorDebugMemoryExhaustion], NULL, NULL);
            *pBufferCurrent++ = (char)mcTraceFieldDelimiter;
            *pBufferCurrent   = 0;
        }
    }

    if(bAppendLineEnd)
    {
        // The logic above always leaves at least one free byte at the end.
        PPM_ASSERT(this, (pBufferEnd - pBufferCurrent) > 0, kGAErrorDebugMemoryExhaustion, kGAErrorText[kGAErrorDebugMemoryExhaustion], NULL, NULL);
        *pBufferCurrent++ = (char)mcTraceRecordDelimiter;
        *pBufferCurrent   = 0;
    }

    return (size_t)(pBufferCurrent - pBuffer);
}


/**
  \brief Returns the size of an allocation's whole debug data (records and size field) in the
         block or in its separate debug block.
  \param pData              The allocation.
  \param debugDataLocation  Where to look (kDebugDataLocationDefault: the allocator's default).
  \param ppDebugData        Receives the start of the debug data, or NULL.
  \return                   The size, or 0 if there is none.
*/
// 0x830D5C50
size_t GeneralAllocatorDebug::GetDebugDataLength(const void* pData, DebugDataLocation debugDataLocation, void** ppDebugData)
{
    PPMAutoMutex autoMutex(mpMutex);

    size_t nReturnValue = 0;

    if(debugDataLocation == kDebugDataLocationDefault)
        debugDataLocation = mnDebugDataLocationDefault;

    if(debugDataLocation == kDebugDataLocationBlock)
    {
        const Chunk* const pChunk           = GetChunkPtrFromDataPtr(pData);
        const size_type    nUsableChunkSize = GetUsableChunkSize(pChunk);

        // The whole user block is passed, not just where the debug data happens to start.
        nReturnValue = GetDebugDataLengthInternal((const char*)pChunk + kDataPtrOffset, nUsableChunkSize - kDataPtrOffset, ppDebugData);
    }
    else // Else kDebugDataLocationSeparate
    {
        if(mbHashTableEnabled)
        {
            // Read the length from the map.
            char** ppDebugBlock = NULL;
            const bool bResult = mHashTable.Find(pData, &ppDebugBlock);
            PPM_ASSERT(this, bResult, kGAErrorBadUserPtr, kGAErrorText[kGAErrorBadUserPtr], NULL, NULL); // The pointer is invalid and may have already been freed.

            if(bResult && ppDebugBlock)
            {
                const DebugDataLengthType nDebugBlockSize = *((DebugDataLengthType*)(*ppDebugBlock)); // The whole block's size, this field included.
                if(nDebugBlockSize) // Zero when all debug information is in the block.
                    nReturnValue = GetDebugDataLengthInternal(*ppDebugBlock + sizeof(nDebugBlockSize), nDebugBlockSize - sizeof(nDebugBlockSize), ppDebugData);
            }
        }
    }

    return nReturnValue;
}


/**
  \brief Returns the size of the debug data at the end of a debug block (records and size field).
  \param pDebugBlock        The block (its end holds the debug data size).
  \param nDebugBlockLength  Its length.
  \param ppDebugData        Receives the start of the debug data, or NULL.
  \return                   The size.
*/
// 0x830CAAC8
size_t GeneralAllocatorDebug::GetDebugDataLengthInternal(const char* pDebugBlock, size_t nDebugBlockLength, void** ppDebugData) const
{
    // No mutex lock here because this is an internal function.
    PPM_ASSERT(this, !mpMutex || PPMMutexGetLockCount(mpMutex) > 0, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL); // Verify that the mutex is in fact locked.

    const char* const pPositionDebugSize = pDebugBlock + nDebugBlockLength - sizeof(DebugDataLengthType);
    DebugDataLengthType nDebugDataSize; // Size of all debug data, not including this size field.

    memcpy(&nDebugDataSize, pPositionDebugSize, sizeof(DebugDataLengthType));

    PPM_ASSERT(this, (int)(nDebugDataSize + sizeof(DebugDataLengthType)) <= (int)nDebugBlockLength, kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], NULL, pDebugBlock); // The user probably corrupted the heap.
    if(ppDebugData)
        *ppDebugData = const_cast<char*>(((pDebugBlock + nDebugBlockLength) - (nDebugDataSize + sizeof(DebugDataLengthType))));

    return (size_t)(nDebugDataSize + sizeof(DebugDataLengthType));
}


/**
  \brief Reads one debug record of an allocation, from the block or its separate debug block.
  \param pData              The allocation.
  \param id                 The DebugDataId.
  \param pDebugData         Receives the record's data, or NULL.
  \param dataLength         Its capacity.
  \param pActualDataLength  Receives the record's size, or NULL.
  \param debugDataLocation  Where to look (kDebugDataLocationDefault: the record's default).
  \return                   The record's data in the debug data, or NULL if there is none.
*/
// 0x830D5DA0
void* GeneralAllocatorDebug::GetDebugData(const void* pData, DebugDataIdType id, void* pDebugData, size_t dataLength, size_t* pActualDataLength,
                                          DebugDataLocation debugDataLocation) const
{
    PPMAutoMutex autoMutex(mpMutex);

    void* pReturnValue = NULL;

    const bool bValid = VerifyFromDebugDataMap(pData);
    PPM_ASSERT(this, bValid, kGAErrorBadUserPtr, kGAErrorText[kGAErrorBadUserPtr], NULL, pData); // The pointer is invalid and may have already been freed.

    if(bValid) // If we don't track for valid pointers or if the pointer is valid...
    {
        if(debugDataLocation == kDebugDataLocationDefault)
            debugDataLocation = GetDefaultDebugDataLocation(id);

        if(debugDataLocation == kDebugDataLocationBlock)
        {
            const Chunk* const pChunk           = GetChunkPtrFromDataPtr(pData);
            const size_type    nUsableChunkSize = GetUsableChunkSize(pChunk);

            // The whole user block is passed, not just where the debug data happens to start.
            pReturnValue = GetDebugDataStatic((const char*)pChunk + kDataPtrOffset, nUsableChunkSize - kDataPtrOffset, id, pDebugData, dataLength, pActualDataLength);
        }
        else
        {
            if(mbHashTableEnabled)
            {
                // Read the record from the map's debug block.
                char** ppDebugBlock = NULL;
                const bool bResult = mHashTable.Find(pData, &ppDebugBlock);
                PPM_ASSERT(this, bResult, kGAErrorBadUserPtr, kGAErrorText[kGAErrorBadUserPtr], NULL, pData); // The pointer is invalid and may have already been freed.

                if(bResult && ppDebugBlock)
                {
                    const DebugDataLengthType nDebugBlockSize = *((DebugDataLengthType*)(*ppDebugBlock)); // The whole block's size, this field included.
                    if(nDebugBlockSize) // Zero when all debug information is in the block.
                        pReturnValue = GetDebugDataStatic(*ppDebugBlock + sizeof(nDebugBlockSize), nDebugBlockSize - sizeof(nDebugBlockSize), id, pDebugData, dataLength, pActualDataLength);
                }
            }
        }
    }

    return pReturnValue;
}


/**
  \brief Reads one debug record from a debug block. The debug data sits at the block's end and
         is read backwards: the last two bytes hold its size, and each record, from the end,
         is its length, its id and its data:

             | data ... | records: data, id, length | ... | debug data size |
                                                          ^ block end

  \param pDebugBlock        The block.
  \param nDebugBlockLength  Its length.
  \param id                 The DebugDataId.
  \param pDebugData         Receives the record's data, or NULL.
  \param dataLength         Its capacity.
  \param pActualDataLength  Receives the record's size (0 if not found), or NULL.
  \return                   The record's data in the block, or NULL if there is none.
*/
// 0x830CABC8
void* GeneralAllocatorDebug::GetDebugDataStatic(const char* pDebugBlock, size_t nDebugBlockLength, DebugDataIdType id, void* pDebugData, size_t dataLength, size_t* pActualDataLength)
{
    const char*         pPosition;      // The current position we are reading from in the data.
    const char*         pPositionEnd;   // The first byte of debug data; reading goes right to left, so pPositionEnd <= pPosition.
    DebugDataLengthType nDebugDataSize; // Size of all debug data, not including this size field.
    DebugDataLengthType nFieldSize;     // Size of one record's data (not including its id and length).
    DebugDataIdType     nFieldId;

    pPosition = pDebugBlock + nDebugBlockLength - sizeof(DebugDataLengthType);
    memcpy(&nDebugDataSize, pPosition, sizeof(DebugDataLengthType));
    pPositionEnd = pPosition - nDebugDataSize;
#line 2787
    PPM_ASSERT_STATIC(pPositionEnd >= pDebugBlock, kGAErrorCorruptedChunk, kGAErrorText[kGAErrorCorruptedChunk], NULL, pDebugBlock); // If this fails, the user likely corrupted the heap.

    if(pPositionEnd >= pDebugBlock) // Just to be safe...
    {
        while(pPosition > pPositionEnd) // While there is more debug information...
        {
            pPosition -= sizeof(DebugDataLengthType);
            memcpy(&nFieldSize, pPosition, sizeof(DebugDataLengthType));
            pPosition -= sizeof(DebugDataIdType);
            memcpy(&nFieldId, pPosition, sizeof(DebugDataIdType));
            pPosition -= nFieldSize;

            if(nFieldId == id) // If this is the field the user was looking for...
            {
                if(pDebugData) // Else only its length is returned.
                {
                    dataLength = PPM_MIN(dataLength, nFieldSize);
                    memcpy(pDebugData, pPosition, dataLength);
                }

                if(pActualDataLength)
                    *pActualDataLength = nFieldSize;
                return (void*)pPosition;
            }
        }
    }

    if(pActualDataLength)
        *pActualDataLength = 0;
    return NULL;
}


/**
  \brief Writes one debug record of an allocation, to the block or to its separate debug block
         (created, or grown to make room for a new record).
  \param pData              The allocation.
  \param id                 The DebugDataId.
  \param pDebugData         The record's data, or NULL to only make room for it.
  \param dataLength         Its size.
  \param debugDataLocation  Where to write (kDebugDataLocationDefault: the record's default).
  \return                   The record's data in the debug data, or NULL on failure.
*/
// 0x830DFFD0
void* GeneralAllocatorDebug::SetDebugData(void* pData, DebugDataIdType id, const void* pDebugData, size_t dataLength, DebugDataLocation debugDataLocation)
{
    PPMAutoMutex autoMutex(mpMutex);

    void* pReturnValue = NULL;

    PPM_ASSERT(this, dataLength < UINT16_MAX, kGAErrorRequestedSizeTooLarge, kGAErrorText[kGAErrorRequestedSizeTooLarge], NULL, pData); // The user's fault: too much data.

    if(debugDataLocation == kDebugDataLocationDefault)
        debugDataLocation = GetDefaultDebugDataLocation(id);

    if(debugDataLocation == kDebugDataLocationBlock)
    {
        const Chunk* const pChunk           = GetChunkPtrFromDataPtr(pData);
        const size_type    nUsableChunkSize = GetUsableChunkSize(pChunk);

        // The whole user block is passed, not just where the debug data happens to start.
        pReturnValue = SetDebugDataStatic((char*)pChunk + kDataPtrOffset, nUsableChunkSize - kDataPtrOffset, id, pDebugData, dataLength);
    }
    else // kDebugDataLocationSeparate
    {
        if(mbHashTableEnabled)
        {
            // Get the map's debug block, possibly resize it, and write to it.
            char** ppDebugBlock = NULL;
            const bool bResult = mHashTable.Find(pData, &ppDebugBlock);

            PPM_ASSERT(this, bResult, kGAErrorBadUserPtr, kGAErrorText[kGAErrorBadUserPtr], NULL, pData); // The pointer is invalid and may have already been freed.
            if(bResult)
            {
                bool  bDebugBlockAllocated = false;
                char* pDebugBlock = *ppDebugBlock;
                DebugDataLengthType nDebugBlockSize;

                if(pDebugBlock)
                {
                    nDebugBlockSize = *((DebugDataLengthType*)pDebugBlock); // The whole block's size, this field included.

                    // Is the record there already?
                    size_t nActualDataLength = 0;
                    const void* const pDebugDataTest = GetDebugDataStatic(pDebugBlock + sizeof(nDebugBlockSize), nDebugBlockSize - sizeof(nDebugBlockSize), id, NULL, 0, &nActualDataLength);

                    if(!pDebugDataTest) // If the record doesn't exist yet, grow the block for it.
                    {
                        size_t nNewDebugBlockSize  = nDebugBlockSize + kDebugRecordOverheadSize + dataLength;
                        char* const pNewDebugBlock = (char*)AllocatorMalloc(nNewDebugBlockSize);

                        if(pNewDebugBlock)
                        {
                            // The old contents go to the new block's end (debug data is read from the end).
                            memcpy(pNewDebugBlock + (nNewDebugBlockSize - nDebugBlockSize), pDebugBlock, nDebugBlockSize);
                            AllocatorFree(pDebugBlock);

                            pDebugBlock     = pNewDebugBlock;
                            nDebugBlockSize = (DebugDataLengthType)nNewDebugBlockSize;

                            *((DebugDataLengthType*)pDebugBlock) = nDebugBlockSize;
                            *ppDebugBlock = pDebugBlock;

                            bDebugBlockAllocated = true;
                        }
                    }
                }
                else // Else create the block here.
                {
                    // The block's size field, its debug data size field and the record.
                    nDebugBlockSize = (DebugDataLengthType)(sizeof(nDebugBlockSize) + sizeof(DebugDataLengthType) + kDebugRecordOverheadSize + dataLength);
                    pDebugBlock     = (char*)AllocatorMalloc(nDebugBlockSize);

                    if(pDebugBlock)
                    {
                        memset(pDebugBlock + nDebugBlockSize - sizeof(DebugDataLengthType), 0, sizeof(DebugDataLengthType)); // No debug data yet.

                        *((DebugDataLengthType*)pDebugBlock) = nDebugBlockSize;
                        *ppDebugBlock = pDebugBlock;

                        bDebugBlockAllocated = true;
                    }
                }

                if(pDebugBlock)
                {
                    pReturnValue = SetDebugDataStatic(pDebugBlock + sizeof(nDebugBlockSize), nDebugBlockSize - sizeof(nDebugBlockSize), id, pDebugData, dataLength);
                    if(!pReturnValue && bDebugBlockAllocated)
                        AllocatorFree(pDebugBlock);
                }
            }
        }
    }

    return pReturnValue;
}


/**
  \brief Writes one debug record to a debug block: over the existing record of that id (which
         must be big enough; the rest is zeroed), or as a new record before the existing ones if
         there is room (see GetDebugDataStatic for the layout).
  \param pDebugBlock        The block.
  \param nDebugBlockLength  Its length.
  \param id                 The DebugDataId.
  \param pDebugData         The record's data, or NULL to only make room for it.
  \param dataLength         Its size.
  \return                   The record's data in the block, or NULL if there was no room.
*/
// 0x830CACA0
void* GeneralAllocatorDebug::SetDebugDataStatic(char* pDebugBlock, size_t nDebugBlockLength, DebugDataIdType id, const void* pDebugData, size_t dataLength)
{
    char*               pPosition;           // The current position we are reading from in the data.
    char*               pPositionEnd;        // The first byte of debug data; reading goes right to left, so pPositionEnd <= pPosition.
    char*               pPositionDebugSize;  // Position of the debug data size field.
    DebugDataLengthType nDebugDataSize;      // Size of all debug data, not including this size field (zero at first).
    DebugDataLengthType nFieldSize;          // Size of one record's data (not including its id and length).
    DebugDataIdType     nFieldId;            // Current field id.

    pPosition = pDebugBlock + nDebugBlockLength - sizeof(DebugDataLengthType);
    pPositionDebugSize = pPosition;
    memcpy(&nDebugDataSize, pPosition, sizeof(DebugDataLengthType));
#line 2949
    PPM_ASSERT_STATIC(nDebugDataSize <= nDebugBlockLength, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);
    pPositionEnd = pPosition - nDebugDataSize;

    while(pPosition > pPositionEnd)
    {
        pPosition -= sizeof(DebugDataLengthType);
        memcpy(&nFieldSize, pPosition, sizeof(DebugDataLengthType));
        pPosition -= sizeof(DebugDataIdType);
        memcpy(&nFieldId, pPosition, sizeof(DebugDataIdType));
        pPosition -= nFieldSize;

        if(nFieldId == id)
        {
            // Overwrite the existing record data.
#line 2963
            PPM_ASSERT_STATIC(dataLength <= nFieldSize, kGAErrorInternal, kGAErrorText[kGAErrorInternal], NULL, NULL);

            if(dataLength <= nFieldSize)
            {
                // The record keeps its size (it is not resized to dataLength).
                if(pDebugData)
                {
                    memcpy(pPosition, pDebugData, dataLength);
                    if(dataLength < nFieldSize)
                        memset(pPosition + dataLength, 0, nFieldSize - dataLength);
                }

                return pPosition;
            }

            memset(pPosition, 0, nFieldSize); // This is bad.
            return NULL;
        }
    }

    if(((pPosition - kDebugRecordOverheadSize) - dataLength) >= pDebugBlock) // If the record data wouldn't go out of bounds...
    {
        // Write the new record: length, id, data.
        pPosition -= sizeof(DebugDataLengthType);
        DebugDataLengthType dataLengthTemp = (DebugDataLengthType)dataLength; // The length is written at the field's size.
        memcpy(pPosition, &dataLengthTemp, sizeof(dataLengthTemp));
        pPosition -= sizeof(DebugDataIdType);
        memcpy(pPosition, &id, sizeof(DebugDataIdType));
        pPosition -= dataLength;
        if(pDebugData)
            memcpy(pPosition, pDebugData, dataLength);

        // Update the debug data size field.
        nDebugDataSize = (DebugDataLengthType)(nDebugDataSize + dataLength + kDebugRecordOverheadSize);
        memcpy(pPositionDebugSize, &nDebugDataSize, sizeof(DebugDataLengthType));

        return pPosition;
    }

    return NULL;
}


} // namespace Allocator
} // namespace EA
