// (c) Electronic Arts. All Rights Reserved.

/// \file
/// HandleAllocator, PPMalloc's handle-based allocator: allocations from a GeneralAllocator
/// reached through HandleInfo records kept in a fixed allocator, lockable and (in principle)
/// relocatable while unlocked.
///
/// The library shipped without debug info, so this file was rebuilt from the binary (names of
/// statics and locals are reconstructions; names and structure follow the PPMalloc 1.23.04
/// reference, which this version matches closely). Function order follows the reference, which
/// agrees with the binary's emission runs; the #line directives put the asserts that reach the
/// CRT assert on the lines the binary passes (264, 265, 288, 289, 317, 335, 509: the reference's
/// lines plus two).

#include "ppmalloc/EAHandleAllocator.h"
#include "ppmalloc/internal/mutex.inl"

#include <assert.h>


namespace EA {
namespace Allocator {


/**
  \brief Constructs the allocator and initializes it with pGeneralAllocator (if not NULL).
  \param pGeneralAllocator    The allocator of the handles' data, or NULL (then Init it later).
  \param nInitialHandleCount  Handles per core block of HandleInfos (0 for the default 512).
*/
// 0x830E02A8
HandleAllocator::HandleAllocator(GeneralAllocator *pGeneralAllocator, size_t nInitialHandleCount)
  : mnHandleCount(0),
    mHandleInfoAllocator(),
    mpGeneralAllocator(NULL),
    mpMutex(NULL)
{
    HandleAllocator::Init(pGeneralAllocator, nInitialHandleCount); // Not virtually: virtual calls don't work from a ctor.
}

/**
  \brief Shuts the allocator down.
*/
// 0x830DB810
HandleAllocator::~HandleAllocator()
{
    HandleAllocator::Shutdown(); // Not virtually: virtual calls don't work from a dtor.
}

/**
  \brief Initializes the allocator (once): sets the general allocator, makes the mutex and sets up
         the HandleInfo allocator to get its core from the general allocator.
  \param pGeneralAllocator    The allocator of the handles' data.
  \param nInitialHandleCount  Handles per core block of HandleInfos, or 0 for the default.
  \return                     true.
*/
// 0x830DE2F0
bool HandleAllocator::Init(GeneralAllocator *pGeneralAllocator, size_t nInitialHandleCount)
{
    if (!mpGeneralAllocator) // If we haven't already been initialized...
    {
        if (pGeneralAllocator)
            mpGeneralAllocator = pGeneralAllocator;

        // Thread safety is on by default.
        if (!mpMutex)
            mpMutex = PPMMutexCreate(mpMutexData);

        mHandleInfoAllocator.Init(nInitialHandleCount, NULL, 0, CoreAllocationFunction, CoreFreeFunction, this);
    }

    return true;
}

/**
  \brief Returns the allocator to its newly constructed state. Memory of handles still allocated
         is not freed (the GeneralAllocator reports it as leaked); the mutex is let go, not
         destroyed.
  \return  true.
*/
// 0x830D5F78
bool HandleAllocator::Shutdown()
{
    if (mpGeneralAllocator) // If we've been initialized...
    {
        if (mpMutex)
            PPMMutexLock(mpMutex);

        if (mnHandleCount)
        {
            mHandleInfoAllocator.Shutdown();
            mnHandleCount = 0;
        }

        if (mpMutex)
        {
            void *const pMutex = mpMutex;
            mpMutex = NULL;
            PPMMutexUnlock(pMutex);
        }
    }

    return true;
}

/**
  \brief The HandleInfo allocator's core allocation function: allocates from the general
         allocator (assumed invariant over the allocator's life, so no lock).
  \param pContext  The HandleAllocator.
*/
// 0x830CADF0
void *HandleAllocator::CoreAllocationFunction(size_t nSize, void *pContext)
{
    HandleAllocator *const pHandleAllocator = (HandleAllocator *)pContext;
    return pHandleAllocator->mpGeneralAllocator->Malloc(nSize, GeneralAllocator::kAllocationFlagNone);
}

/**
  \brief The HandleInfo allocator's core free function.
  \param pContext  The HandleAllocator.
*/
// 0x830CAE10
void HandleAllocator::CoreFreeFunction(void *pCore, void *pContext)
{
    HandleAllocator *const pHandleAllocator = (HandleAllocator *)pContext;
    return pHandleAllocator->mpGeneralAllocator->Free(pCore);
}

/**
  \brief Allocates a block and a handle for it.
  \return  The handle, or NULL.
*/
// 0x830DB850
HandleAllocator::Handle HandleAllocator::Malloc(size_t nSize)
{
    if (mpGeneralAllocator)
    {
        // By design and for deadlock protection, the mutex is not held around the general allocator call.
        void *const pData = mpGeneralAllocator->Malloc(nSize, GeneralAllocator::kAllocationFlagNone);

        if (pData)
        {
            if (mpMutex)
                PPMMutexLock(mpMutex);

            HandleInfo *const pHandleInfo = (HandleInfo *)mHandleInfoAllocator.Malloc();

            if (pHandleInfo)
            {
                pHandleInfo->mpData = pData;
                pHandleInfo->mBitfield.mnLockCount = 0;
                pHandleInfo->mBitfield.mnAlignment = 0;
                pHandleInfo->mBitfield.mnAlignmentOffset = 0;
                pHandleInfo->mBitfield.mbHigh = 0;
            }
            else
                mpGeneralAllocator->Free(pData);

            if (mpMutex)
                PPMMutexUnlock(mpMutex);

            return pHandleInfo;
        }
    }

    return NULL;
}

/**
  \brief Allocates an aligned block and a handle for it.
  \return  The handle, or NULL.
*/
// 0x830DB920
HandleAllocator::Handle HandleAllocator::MallocAligned(size_t nSize, size_t nAlignment, size_t nAlignmentOffset)
{
    if (mpGeneralAllocator)
    {
        void *const pData = mpGeneralAllocator->MallocAligned(nSize, nAlignment, nAlignmentOffset, GeneralAllocator::kAllocationFlagNone);

        if (pData)
        {
            if (mpMutex)
                PPMMutexLock(mpMutex);

            HandleInfo *const pHandleInfo = (HandleInfo *)mHandleInfoAllocator.Malloc();

            if (pHandleInfo)
            {
                pHandleInfo->mpData = pData;
                pHandleInfo->mBitfield.mnLockCount = 0;
                pHandleInfo->mBitfield.mnAlignment = (int)nAlignment;
                pHandleInfo->mBitfield.mnAlignmentOffset = (int)nAlignmentOffset;
                pHandleInfo->mBitfield.mbHigh = 0;
            }
            else
                mpGeneralAllocator->Free(pData);

            if (mpMutex)
                PPMMutexUnlock(mpMutex);

            return pHandleInfo;
        }
    }

    return NULL;
}

/**
  \brief Allocates a zeroed array and a handle for it.
  \return  The handle, or NULL.
*/
// 0x830DBA00
HandleAllocator::Handle HandleAllocator::Calloc(size_t nElementCount, size_t nElementSize)
{
    if (mpGeneralAllocator)
    {
        void *const pData = mpGeneralAllocator->Calloc(nElementCount, nElementSize, GeneralAllocator::kAllocationFlagNone);

        if (pData)
        {
            if (mpMutex)
                PPMMutexLock(mpMutex);

            HandleInfo *const pHandleInfo = (HandleInfo *)mHandleInfoAllocator.Malloc();

            if (pHandleInfo)
            {
                pHandleInfo->mpData = pData;
                pHandleInfo->mBitfield.mnLockCount = 0;
                pHandleInfo->mBitfield.mnAlignment = 0;
                pHandleInfo->mBitfield.mnAlignmentOffset = 0;
                pHandleInfo->mBitfield.mbHigh = 0;
            }
            else
                mpGeneralAllocator->Free(pData);

            if (mpMutex)
                PPMMutexUnlock(mpMutex);

            return pHandleInfo;
        }
    }

    return NULL;
}

#line 251
/**
  \brief Reallocates the block of a handle. The mutex is not taken: no member data changes, and
         the handle is assumed to belong to the calling thread.
  \return  true if the handle now refers to the new block.
*/
// 0x830CAE30
bool HandleAllocator::Realloc(Handle h, size_t nNewSize)
{
    if (mpGeneralAllocator)
    {
        HandleInfo *const pHandleInfo = reinterpret_cast<HandleInfo *>(h);

        PPM_ASSERT(mpGeneralAllocator, pHandleInfo->mBitfield.mnLockCount == 0, kGAErrorInternal, "Internal error.", NULL, NULL);
        PPM_ASSERT(mpGeneralAllocator, pHandleInfo->mpData, kGAErrorInternal, "Internal error.", NULL, NULL);
        PPM_ASSERT(mpGeneralAllocator, mpGeneralAllocator, kGAErrorInternal, "Internal error.", NULL, NULL);

        void *const pData = mpGeneralAllocator->Realloc(pHandleInfo->mpData, nNewSize, GeneralAllocator::kAllocationFlagNone);
        if (pData)
        {
            pHandleInfo->mpData = pData;
            return true;
        }
    }

    return false;
}

#line 277
/**
  \brief Frees the block of a handle and the handle. The handle should be unlocked.
*/
// 0x830CAF80
void HandleAllocator::Free(Handle h)
{
    if (mpGeneralAllocator)
    {
        HandleInfo *const pHandleInfo = reinterpret_cast<HandleInfo *>(h);

        PPM_ASSERT(mpGeneralAllocator, pHandleInfo->mBitfield.mnLockCount == 0, kGAErrorInternal, "Internal error.", NULL, NULL);
        PPM_ASSERT(mpGeneralAllocator, pHandleInfo->mpData, kGAErrorInternal, "Internal error.", NULL, NULL);
        PPM_ASSERT(mpGeneralAllocator, mpGeneralAllocator, kGAErrorInternal, "Internal error.", NULL, NULL);

        // By design and for deadlock protection, the mutex is not held around the general allocator call.
        mpGeneralAllocator->Free(pHandleInfo->mpData);

        if (mpMutex)
            PPMMutexLock(mpMutex);

        mHandleInfoAllocator.Free(h);

        if (mpMutex)
            PPMMutexUnlock(mpMutex);
    }
}

#line 307
/**
  \brief Locks a handle: its data stays in place until the matching Unlock. Compacts the handle
         first if it was unlocked.
  \return  The handle's data.
*/
// 0x830CB0F0
void *HandleAllocator::Lock(Handle h)
{
    HandleInfo *const pHandleInfo = reinterpret_cast<HandleInfo *>(h);

    PPM_ASSERT(mpGeneralAllocator, (unsigned)pHandleInfo->mBitfield.mnLockCount < (unsigned)kMaxLockCount, kGAErrorInternal, "Internal error.", NULL, NULL);

    if (pHandleInfo->mBitfield.mnLockCount == 0)
        CompactHandle(h, kCompactionStrategyDefault);

    pHandleInfo->mBitfield.mnLockCount++;
    return pHandleInfo->mpData;
}

#line 327
/**
  \brief Unlocks a handle; compacts it when its lock count drops to zero.
*/
// 0x830CB1E8
void HandleAllocator::Unlock(Handle h)
{
    HandleInfo *const pHandleInfo = reinterpret_cast<HandleInfo *>(h);

    PPM_ASSERT(mpGeneralAllocator, pHandleInfo->mBitfield.mnLockCount > 0, kGAErrorInternal, "Internal error.", NULL, NULL);

    if (pHandleInfo->mBitfield.mnLockCount)
    {
        if (--pHandleInfo->mBitfield.mnLockCount == 0)
            CompactHandle(h, kCompactionStrategyDefault);
    }
}

/**
  \brief Would relocate an unlocked handle's block; relocation is not implemented in this version.
  \return  true if the handle is unlocked (could be relocated).
*/
// 0x830CB2E8
bool HandleAllocator::CompactHandle(Handle h, CompactionStrategy /*strategy*/)
{
    HandleInfo *const pHandleInfo = reinterpret_cast<HandleInfo *>(h);

    if (pHandleInfo->mBitfield.mnLockCount == 0) // If the handle can be compacted...
        return true;

    return false;
}

/**
  \brief Compacts every handle (one by one).
*/
// 0x830D6018
void HandleAllocator::Compact(CompactionLevel /*level*/, CompactionStrategy /*strategy*/)
{
    void *pIterator = mHandleInfoAllocator.BeginGetNext();
    for (HandleInfo *pHI = mHandleInfoAllocator.GetNext(pIterator); pHI; pHI = mHandleInfoAllocator.GetNext(pIterator))
        CompactHandle(pHI);
    mHandleInfoAllocator.EndGetNext(pIterator);
}

/**
  \brief Tells whether a handle is within the HandleInfo allocator's core blocks.
*/
// 0x830D6110
bool HandleAllocator::ValidateHandle(Handle h)
{
    if (mpMutex)
        PPMMutexLock(mpMutex);

    const bool bReturnValue = mHandleInfoAllocator.ValidateAddress(h);

    if (mpMutex)
        PPMMutexUnlock(mpMutex);

    return bReturnValue;
}

/**
  \brief Returns the handle whose data is pData, or NULL.
*/
// 0x830DBAD0
HandleAllocator::Handle HandleAllocator::GetHandleFromAddress(const void *pData)
{
    if (mpMutex)
        PPMMutexLock(mpMutex);

    HandleInfo *const pHandleInfo = mHandleInfoAllocator.FindHandleInfo(pData);

    if (mpMutex)
        PPMMutexUnlock(mpMutex);

    return pHandleInfo;
}

/**
  \brief Returns the lock count of a handle.
*/
// 0x830CB300
unsigned HandleAllocator::GetLockCount(Handle h)
{
    HandleInfo *const pHandleInfo = reinterpret_cast<HandleInfo *>(h);
    return (unsigned)pHandleInfo->mBitfield.mnLockCount;
}

#line 493
/**
  \brief Sets a runtime option: kOptionEnableThreadSafety makes the mutex, or lets it go (not
         destroyed in this version).
*/
// 0x830D61B0
void HandleAllocator::SetOption(Option option, int nValue)
{
    switch (option)
    {
        case kOptionEnableThreadSafety:
        {
            if (nValue)
            {
                if (!mpMutex)
                {
                    mpMutex = PPMMutexCreate(mpMutexData);
                    PPM_ASSERT(mpGeneralAllocator, mpMutex != NULL, kGAErrorInternal, "Internal error.", NULL, NULL);
                }
            }
            else
            {
                if (mpMutex)
                {
                    PPMMutexLock(mpMutex);
                    void *const pMutex = mpMutex;
                    mpMutex = NULL;
                    PPMMutexUnlock(pMutex);
                }
            }

            break;
        }

        case kOptionNone:
        default:
            break;
    }
}

/**
  \brief Finds the HandleInfo whose data is pData.
  \return  It, or NULL.
*/
// 0x830D62C0
HandleAllocator::HandleInfo *HandleAllocator::FixedAllocatorEx::FindHandleInfo(const void *pData)
{
    HandleInfo *pHI = NULL;
    void *pIterator = BeginGetNext();

    for (HandleInfo *pHITemp = GetNext(pIterator); pHITemp; pHITemp = GetNext(pIterator))
    {
        if (pHITemp->mpData == pData)
        {
            pHI = pHITemp;
            break;
        }
    }

    EndGetNext(pIterator);
    return pHI;
}

/**
  \brief Tells whether a handle points into one of the core blocks.
*/
// 0x830CB310
bool HandleAllocator::FixedAllocatorEx::ValidateAddress(const Handle h)
{
    for (CoreBlock *pCoreBlock = mpHeadCoreBlock; pCoreBlock; pCoreBlock = pCoreBlock->mpNext)
    {
        if ((h >= pCoreBlock->mData) && (h < ((char *)pCoreBlock->mData + pCoreBlock->mnSize)))
            return true;
    }

    return false;
}

/**
  \brief Starts an iteration over the HandleInfos (of free ones too).
  \return  The iteration context, to pass to GetNext and EndGetNext.
*/
// 0x830CB358
void *HandleAllocator::FixedAllocatorEx::BeginGetNext()
{
    HandleInfo *const pFirst = (HandleInfo *)&mpHeadCoreBlock->mData[0];

    mIterationContext.mpCurrentCoreBlock = mpHeadCoreBlock;
    mIterationContext.mpCurrentHandleInfo = pFirst - 1; // Back by one, so that GetNext returns the first one.

    return &mIterationContext;
}

/**
  \brief Returns the next HandleInfo of an iteration, or NULL at the end.
*/
// 0x830CB370
HandleAllocator::HandleInfo *HandleAllocator::FixedAllocatorEx::GetNext(void * /*pContext*/)
{
    if (mIterationContext.mpCurrentHandleInfo)
    {
        mIterationContext.mpCurrentHandleInfo++;

        if ((char *)mIterationContext.mpCurrentHandleInfo >= ((char *)mIterationContext.mpCurrentCoreBlock + mIterationContext.mpCurrentCoreBlock->mnSize))
        {
            mIterationContext.mpCurrentCoreBlock = mIterationContext.mpCurrentCoreBlock->mpNext;

            if (mIterationContext.mpCurrentCoreBlock)
                mIterationContext.mpCurrentHandleInfo = (HandleInfo *)&mIterationContext.mpCurrentCoreBlock->mData[0];
            else
                mIterationContext.mpCurrentHandleInfo = NULL;
        }
    }

    return mIterationContext.mpCurrentHandleInfo;
}

/**
  \brief Ends an iteration.
*/
// 0x830CB3C0
void HandleAllocator::FixedAllocatorEx::EndGetNext(void * /*pContext*/)
{
    mIterationContext.mpCurrentCoreBlock = NULL;
    mIterationContext.mpCurrentHandleInfo = NULL;
}

} // namespace Allocator
} // namespace EA
