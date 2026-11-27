// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore::NonLocalAllocator: an IHeap on an EA::Allocator::NonLocalAllocator, whose node records
/// come from a local allocator, with allocation statistics and a MemInfo header in front of
/// each block.

#include "nonlocalallocator.h"

#include "coreallocator/icoreallocator_interface.h"   // EA::Allocator::MEM_PERM
#include "rw/core/stdc/string.h"                       // rw::core::stdc::Snprintf, MemClear
#include "xcore/impl/assert.h"
#include "xcore/impl/print.h"
#include "xcore/impl/util.h"                           // IsAligned
#include "xcore/impl/xallocator.h"                     // xcore::Allocator

#include <new>

namespace xcore {

// The asserts and the print sit on the lines they have in the original nonlocalallocator.cpp
// (#line), so that they pass the binary's __LINE__ values.

/**
  \brief Assertion failure handler of the EA NonLocalAllocator: prints the expression and breaks.
  \param pAssertionFailureInfo  The failure.
  \param pContext               Unused (the heap).
*/
// 0x839135B0
static void _nonLocalAllocatorAssertionFailureInfoFunction(EA::Allocator::NonLocalAllocator::AssertionFailureInfo *pAssertionFailureInfo, void *pContext)
{
#line 9
    XCORE_SPAM("Assertion of %s failed in nonlocal allocator!\n", pAssertionFailureInfo->mpExpression);
    DebugBreak();
}

/**
  \brief Creates the heap over a block of memory; Activate builds the EA allocator once a local
         allocator is set.
  \param name  Name of the heap (the heap's name is "<name> xcore::NonLocalAllocator").
  \param mem   The memory the heap manages.
  \param size  Its size in bytes.
*/
// 0x83913600
NonLocalAllocator::NonLocalAllocator(const char *name, void *mem, unsigned int size)
    : mLocalAllocator(NULL)
    , mNonLocalAllocator(NULL)
    , mpMallocFailureFunction(NULL)
    , mMallocFailureContext(NULL)
{
#line 24
    XCORE_ASSERT_MSG(name != NULL, "Name must be provided for the heap!");
    rw::core::stdc::Snprintf(mName, sizeof(mName) - 1, "%s xcore::NonLocalAllocator", name);
    mName[sizeof(mName) - 1] = 0;

    mHeapBase = mem;
    mHeapSize = size;
    mAllocCount = 0;
    mFreeCount = 0;
    mMemAlloced = 0;
    mMemHighWater = 0;
}

/**
  \brief Destroys the EA allocator (the heap must have been activated).
*/
// 0x839136C0
NonLocalAllocator::~NonLocalAllocator()
{
#line 39
    XCORE_ASSERT(mNonLocalAllocator!=NULL);
    XCORE_ASSERT(mLocalAllocator!=NULL);
    mNonLocalAllocator->~NonLocalAllocator();
}

/**
  \brief Sets the allocator the node records come from (once, before Activate).
  \param pLocalAllocator  The allocator.
*/
// 0x83913768
void NonLocalAllocator::SetLocalAllocator(Allocator *pLocalAllocator)
{
#line 46
    XCORE_ASSERT(mLocalAllocator==NULL);
    mLocalAllocator = pLocalAllocator;
}

/**
  \brief Builds the EA NonLocalAllocator in mInPlaceNewBuffer over the heap's memory (high
         allocation and thread safety enabled) and hooks up the failure handlers.
*/
// 0x8391AC68
void NonLocalAllocator::Activate()
{
#line 52
    XCORE_ASSERT(mNonLocalAllocator==NULL);
    XCORE_ASSERT(mLocalAllocator!=NULL);

    rw::core::stdc::MemClear(mInPlaceNewBuffer, sizeof(mInPlaceNewBuffer));
    mNonLocalAllocator = new (mInPlaceNewBuffer) EA::Allocator::NonLocalAllocator(_localAllocationFunction, _localFreeFunction, this, mHeapBase, mHeapSize, NULL, NULL);
    mNonLocalAllocator->SetOption(EA::Allocator::NonLocalAllocator::kOptionEnableHighAllocation, 1);
    mNonLocalAllocator->SetOption(EA::Allocator::NonLocalAllocator::kOptionEnableThreadSafety, 1);
    mNonLocalAllocator->SetAssertionFailureFunction(_nonLocalAllocatorAssertionFailureInfoFunction, this);
    mNonLocalAllocator->SetMallocFailureFunction(_MallocFailed, this);
}

/**
  \brief Allocates a block with a MemInfo header in front of it.
  \param size         Bytes wanted.
  \param align        Alignment of the block (a power of 2).
  \param alignOffset  Offset in the block that gets the alignment (a multiple of 16).
  \param flags        MEM_PERM allocates from the top of the heap; kept in the header.
  \param catID        Memory category, kept in the header.
  \return             The block.
*/
// 0x83918000
void *NonLocalAllocator::MallocAligned(unsigned int size, unsigned int align, unsigned int alignOffset, unsigned int flags, MemCategoryID catID)
{
    // Best fit in any case; permanent allocations from the top of the heap.
    int allocationFlags = EA::Allocator::NonLocalAllocator::kAllocationFlagBestFit;
    if (flags & EA::Allocator::MEM_PERM)
        allocationFlags |= EA::Allocator::NonLocalAllocator::kAllocationFlagHigh;

#line 78
    XCORE_ASSERT_MSG((alignOffset % sizeof(MemInfo)) == 0, "Align offset must be a multiple of %d", sizeof(MemInfo));

    // The header goes in front of the block, so the alignment offset moves by its size.
    const unsigned int nonLocalSize = size + sizeof(MemInfo);
    void *nonLocalMem = mNonLocalAllocator->MallocAligned(nonLocalSize, align, alignOffset + sizeof(MemInfo), allocationFlags);
#line 85
    XCORE_ASSERT(nonLocalMem != 0);
    XCORE_ASSERT(mNonLocalAllocator->GetUsableSize( nonLocalMem ) >= nonLocalSize);

    void *mem = static_cast<MemInfo *>(nonLocalMem) + 1;
#line 89
    XCORE_ASSERT(IsAligned( (uint8_t*)mem + alignOffset, align ));

    MemInfo *memInfo = static_cast<MemInfo *>(mem) - 1;
    memInfo->size_reserve = mNonLocalAllocator->GetUsableSize(nonLocalMem);
    memInfo->base = nonLocalMem;
    memInfo->iheap_header.mCategoryID = catID.GetID();
    memInfo->iheap_header.mFlags = flags;

    ++mAllocCount;
    mMemAlloced += mNonLocalAllocator->GetUsableSize(nonLocalMem);
    if (mMemAlloced > mMemHighWater)
        mMemHighWater = mMemAlloced;

    return mem;
}

/**
  \brief Frees a block of this heap.
  \param mem  The block.
*/
// 0x839137C8
void NonLocalAllocator::Free(void *mem)
{
    MemInfo *memInfo = static_cast<MemInfo *>(mem) - 1;
    const unsigned int blockSize = memInfo->size_reserve;

#line 135
    XCORE_ASSERT_MSG(mMemAlloced >= blockSize, "Too Many Non Local Frees!\n");
    mMemAlloced -= blockSize;
    ++mFreeCount;
    mNonLocalAllocator->Free(memInfo->base);
}

/**
  \brief The size of a block of this heap.
  \param ptr  The block.
  \param net  true: the usable size less the header; false: the usable size of the EA block.
  \return     The size in bytes.
*/
// 0x83913848
unsigned int NonLocalAllocator::GetBlockSize(const void *ptr, bool net)
{
    const MemInfo *memInfo = static_cast<const MemInfo *>(ptr) - 1;

    if (!net)
        return memInfo->size_reserve;
    else
        return memInfo->size_reserve - sizeof(MemInfo);
}

/**
  \brief The heap's name.
*/
// 0x83913868
const char *NonLocalAllocator::GetName() const
{
    return mName;
}

/**
  \brief Whether ptr is a block of this heap.
  \param ptr  The block.
  \return     false for NULL or a block the EA allocator did not allocate.
*/
// 0x83913870
bool NonLocalAllocator::Validate(const void *ptr) const
{
    if (ptr == NULL)
        return false;

    const MemInfo *memInfo = static_cast<const MemInfo *>(ptr) - 1;
    return mNonLocalAllocator->ValidateAddress(memInfo->base, EA::Allocator::NonLocalAllocator::kAddressTypeSpecific) != NULL;
}

/**
  \brief Validates the whole EA heap (kHeapValidationLevelFull).
*/
// 0x839138D0
bool NonLocalAllocator::ValidateHeap()
{
    return mNonLocalAllocator->ValidateHeap(EA::Allocator::NonLocalAllocator::kHeapValidationLevelFull);
}

/**
  \brief Malloc failure handler of the EA allocator: forwards to the heap's MallocFailed.
  \param pGeneralAllocator        The allocator (unused).
  \param nMallocRequestedSize     Bytes the caller asked for.
  \param nAllocatorRequestedSize  Bytes the allocator needed.
  \param pContext                 The heap.
  \return                         Whether to retry the allocation.
*/
// 0x839181B0
bool NonLocalAllocator::_MallocFailed(EA::Allocator::NonLocalAllocator *pGeneralAllocator, unsigned int nMallocRequestedSize, unsigned int nAllocatorRequestedSize, void *pContext)
{
    return static_cast<NonLocalAllocator *>(pContext)->MallocFailed(nMallocRequestedSize, nAllocatorRequestedSize);
}

/**
  \brief Calls the heap's malloc failure function with the free size of the heap.
  \param nMallocRequestedSize     Bytes the caller asked for.
  \param nAllocatorRequestedSize  Bytes the allocator needed.
  \return                         What the failure function returns (whether to retry).
*/
// 0x839138E8
bool NonLocalAllocator::MallocFailed(unsigned int nMallocRequestedSize, unsigned int nAllocatorRequestedSize)
{
    return mpMallocFailureFunction(this, nMallocRequestedSize, nAllocatorRequestedSize, mHeapSize - mMemAlloced, mMallocFailureContext);
}

/**
  \brief Sets the function called when an allocation fails (Activate has the EA allocator call
         _MallocFailed, which forwards to it).
  \param pMallocFailureFunction  The function.
  \param pContext                Passed to it.
*/
// 0x83913908
void NonLocalAllocator::SetMallocFailureFunction(bool (*pMallocFailureFunction)(IHeap *, unsigned int, unsigned int, unsigned int, void *), void *pContext)
{
    mpMallocFailureFunction = pMallocFailureFunction;
    mMallocFailureContext = pContext;
}

/**
  \brief Node allocation function of the EA allocator: forwards to the heap's
         LocalAllocationFunction.
  \param pAllocator  The allocator.
  \param nSize       Bytes wanted.
  \param pContext    The heap.
  \return            The memory.
*/
// 0x839181D0
void *NonLocalAllocator::_localAllocationFunction(EA::Allocator::NonLocalAllocator *pAllocator, unsigned int nSize, void *pContext)
{
    return static_cast<NonLocalAllocator *>(pContext)->LocalAllocationFunction(pAllocator, nSize);
}

/**
  \brief Allocates node memory from the local allocator.
  \param pAllocator  The EA allocator (unused).
  \param nSize       Bytes wanted (not 0).
  \return            The memory.
*/
// 0x83913918
void *NonLocalAllocator::LocalAllocationFunction(EA::Allocator::NonLocalAllocator *pAllocator, unsigned int nSize)
{
#line 224
    XCORE_ASSERT_MSG(nSize != 0, "EA::Allocator::NonLocalAllocator trying to allocate size 0");
    return mLocalAllocator->Alloc(nSize, "NonLocalAllocator::LocalAlloc", EA::Allocator::MEM_PERM);
}

/**
  \brief Node free function of the EA allocator: forwards to the heap's LocalFreeFunction.
  \param pAllocator  The allocator.
  \param pNode       The memory.
  \param nSize       Its size.
  \param pContext    The heap.
  \return            nSize.
*/
// 0x83918238
unsigned int NonLocalAllocator::_localFreeFunction(EA::Allocator::NonLocalAllocator *pAllocator, void *pNode, unsigned int nSize, void *pContext)
{
    return static_cast<NonLocalAllocator *>(pContext)->LocalFreeFunction(pAllocator, pNode, nSize);
}

/**
  \brief Frees node memory to the local allocator.
  \param pAllocator  The EA allocator (unused).
  \param pNode       The memory.
  \param nSize       Its size.
  \return            nSize.
*/
// 0x83913980
unsigned int NonLocalAllocator::LocalFreeFunction(EA::Allocator::NonLocalAllocator *pAllocator, void *pNode, unsigned int nSize)
{
    mLocalAllocator->Free(pNode, nSize);
    return nSize;
}

} // namespace xcore
