// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore::cCHeap: an IHeap on an EA::Allocator::GeneralAllocator that lives inside the heap
/// object, with allocation statistics and an IHeap header (category, flags) in front of each block.

#include "cheap.h"

#include "coreallocator/icoreallocator.h"   // EA::Allocator::MEM_PERM
#include "xcore/impl/dynamicsoa.h"          // EA::Allocator::GeneralAllocator
#include "xcore/impl/print.h"
#include "xcore/impl/util.h"                // IsAligned
#include "rw/core/stdc/string.h"            // rw::core::stdc::StringnCopy, MemClear

#include <new>
#include <stdio.h>

namespace xcore {

/**
  \brief The IHeap header in front of a block.
  \param mem  A block of a heap.
  \return     Its header.
*/
// 0x83912DF0
IHeap::tMemHeader *IHeap::GetHeader(const void *mem)
{
    return reinterpret_cast<IHeap::tMemHeader *>(static_cast<char *>(const_cast<void *>(mem)) - IHeap::mHeaderSize);
}

/**
  \brief Creates a C heap in a block of memory: the cCHeap object at its start, the heap's
         memory in the rest.
  \param name  Name of the heap.
  \param mem   The memory (4-byte aligned), or NULL.
  \param size  Size of the memory in bytes, cCHeap object included.
  \return      The heap, or NULL when mem is NULL.
*/
// 0x839176C8
cCHeap *CreateCHeap(const char *name, void *mem, unsigned int size)
{
#line 15
    XCORE_ASSERT(( (size_t)mem & 3 ) == 0);
    if (mem != NULL)
        return new (mem) cCHeap(name, static_cast<char *>(mem) + sizeof(cCHeap), size - sizeof(cCHeap));
    return NULL;
}

/**
  \brief Destroys a heap made by CreateCHeap.
  \param cheap  The heap.
  \return       The memory the heap was created in.
*/
// 0x83912E00
void *DestroyCHeap(cCHeap *cheap)
{
    cheap->~cCHeap();
    return cheap;
}

/**
  \brief Assertion failure handler of the GeneralAllocator: prints the expression and breaks.
  \param pExpression  The failed expression.
  \param pContext     Unused.
*/
// 0x83912E40
void cCHeap::_generalAllocatorAssertionFailureFunction(const char *pExpression, void *pContext)
{
#line 30
    XCORE_SPAM("Assertion of %s failed in general allocator!\n", pExpression);
    DebugBreak();
}

/**
  \brief Creates the heap: a GeneralAllocator built in mInPlaceNewBuffer that manages the given
         memory (no system allocation, high allocation and thread safety enabled).
  \param name  Name of the heap (copied, at most 128 characters).
  \param mem   The memory the heap manages.
  \param size  Its size in bytes.
*/
// 0x83912E90
cCHeap::cCHeap(const char *name, void *mem, unsigned int size)
    : mpMallocFailureFunction(NULL)
    , mMallocFailureContext(NULL)
{
#line 38
    XCORE_ASSERT_MSG(name != NULL, "Name must be provided for the heap!");
    rw::core::stdc::StringnCopy(mName, name, sizeof(mName) - 1);
    mName[sizeof(mName) - 1] = 0;

    rw::core::stdc::MemClear(mInPlaceNewBuffer, sizeof(mInPlaceNewBuffer));
    mGeneralAllocator = new (mInPlaceNewBuffer) EA::Allocator::GeneralAllocator(mem, size, false, false, NULL, NULL);
    mGeneralAllocator->SetOption(EA::Allocator::GeneralAllocator::kOptionEnableSystemAlloc, 0);
    mGeneralAllocator->SetOption(EA::Allocator::GeneralAllocator::kOptionEnableHighAllocation, 1);
    mGeneralAllocator->SetOption(EA::Allocator::GeneralAllocator::kOptionEnableThreadSafety, 1);
    mGeneralAllocator->SetAssertionFailureFunction(_generalAllocatorAssertionFailureFunction, NULL);

    mAllocCount = 0;
    mFreeCount = 0;
    mHeapSize = size;
    mMemAlloced = 0;
    mMemHighWater = 0;
}

/**
  \brief Destroys the heap's GeneralAllocator (its memory is not freed).
*/
// 0x83912FE0
cCHeap::~cCHeap()
{
    mGeneralAllocator->~GeneralAllocator();
}

/**
  \brief Allocates a block with an IHeap header in front of it.
  \param size         Bytes wanted.
  \param align        Alignment of the block (a power of 2).
  \param alignOffset  Offset in the block that gets the alignment.
  \param flags        MEM_PERM allocates from the top of the heap; kept in the header.
  \param catID        Memory category, kept in the header.
  \return             The block.
*/
// 0x839177C8
void *cCHeap::MallocAligned(unsigned int size, unsigned int align, unsigned int alignOffset, unsigned int flags, MemCategoryID catID)
{
    // Best fit in any case; permanent allocations from the top of the heap.
    int allocationFlags = EA::Allocator::GeneralAllocator::kAllocationFlagBestFit;
    if (flags & EA::Allocator::MEM_PERM)
        allocationFlags |= EA::Allocator::GeneralAllocator::kAllocationFlagHigh;

    // The header goes in front of the block, so the alignment offset moves by its size.
    const unsigned int cheapSize = IHeap::mHeaderSize + size;
    void *cheapMem = mGeneralAllocator->MallocAligned(cheapSize, align, IHeap::mHeaderSize + alignOffset, allocationFlags);
#line 83
    XCORE_ASSERT(cheapMem != 0);
    XCORE_ASSERT(mGeneralAllocator->GetBlockSize( cheapMem, true ) >= cheapSize);

    void *mem = static_cast<char *>(cheapMem) + IHeap::mHeaderSize;
#line 87
    XCORE_ASSERT(IsAligned( (uint8_t*)mem + alignOffset, align ));

    IHeap::tMemHeader *header = GetHeader(mem);
    header->mCategoryID = catID.GetID();
    header->mFlags = flags;

    ++mAllocCount;
    mMemAlloced += mGeneralAllocator->GetBlockSize(cheapMem, false);
    if (mMemAlloced > mMemHighWater)
        mMemHighWater = mMemAlloced;

    return mem;
}

/**
  \brief Frees a block of this heap.
  \param mem  The block.
*/
// 0x83913038
void cCHeap::Free(void *mem)
{
    IHeap::tMemHeader *header = GetHeader(mem);

    mMemAlloced -= mGeneralAllocator->GetBlockSize(header, false);
    ++mFreeCount;
    mGeneralAllocator->Free(header);
}

/**
  \brief The size of a block of this heap.
  \param ptr  The block.
  \param net  true: the GeneralAllocator's net size less the header; false: the gross size of
              the GeneralAllocator block.
  \return     The size in bytes.
*/
// 0x839130C8
unsigned int cCHeap::GetBlockSize(const void *ptr, bool net)
{
    const IHeap::tMemHeader *header = GetHeader(ptr);

    if (!net)
        return mGeneralAllocator->GetBlockSize(header, false);
    else
        return mGeneralAllocator->GetBlockSize(header, true) - IHeap::mHeaderSize;
}

/**
  \brief The heap's name.
*/
// 0x83913148
const char *cCHeap::GetName() const
{
    return mName;
}

/**
  \brief Whether ptr is a block of this heap.
  \param ptr  The block.
  \return     false for NULL or an address the GeneralAllocator did not allocate.
*/
// 0x83913150
bool cCHeap::Validate(const void *ptr) const
{
    if (ptr == NULL)
        return false;
    return mGeneralAllocator->ValidateAddress(GetHeader(ptr), EA::Allocator::GeneralAllocator::kAddressTypeSpecific) != NULL;
}

/**
  \brief Validates the whole GeneralAllocator heap (kHeapValidationLevelFull).
*/
// 0x839131B8
bool cCHeap::ValidateHeap()
{
    return mGeneralAllocator->ValidateHeap(EA::Allocator::GeneralAllocator::kHeapValidationLevelFull);
}

/**
  \brief Malloc failure handler of the GeneralAllocator: forwards to the heap's MallocFailed.
  \param pGeneralAllocator        The allocator (unused).
  \param nMallocRequestedSize     Bytes the caller asked for.
  \param nAllocatorRequestedSize  Bytes the allocator needed.
  \param pContext                 The heap.
  \return                         Whether to retry the allocation.
*/
// 0x83917940
bool cCHeap::_MallocFailed(EA::Allocator::GeneralAllocator *pGeneralAllocator, unsigned int nMallocRequestedSize, unsigned int nAllocatorRequestedSize, void *pContext)
{
    return static_cast<cCHeap *>(pContext)->MallocFailed(nMallocRequestedSize, nAllocatorRequestedSize);
}

/**
  \brief Prints the largest free block and calls the heap's malloc failure function.
  \param nMallocRequestedSize     Bytes the caller asked for.
  \param nAllocatorRequestedSize  Bytes the allocator needed.
  \return                         What the failure function returns (whether to retry).
*/
// 0x839131D0
bool cCHeap::MallocFailed(unsigned int nMallocRequestedSize, unsigned int nAllocatorRequestedSize)
{
    printf("GetLargestFreeBlock = %d\n", mGeneralAllocator->GetLargestFreeBlock(false));
    return mpMallocFailureFunction(this, nMallocRequestedSize, nAllocatorRequestedSize, mHeapSize - mMemAlloced, mMallocFailureContext);
}

/**
  \brief Sets the function called when an allocation fails; the GeneralAllocator calls
         _MallocFailed, which forwards to it.
  \param pMallocFailureFunction  The function.
  \param pContext                Passed to it.
*/
// 0x839179B8
void cCHeap::SetMallocFailureFunction(bool (*pMallocFailureFunction)(IHeap *, unsigned int, unsigned int, unsigned int, void *), void *pContext)
{
    mpMallocFailureFunction = pMallocFailureFunction;
    mMallocFailureContext = pContext;
    mGeneralAllocator->SetMallocFailureFunction(_MallocFailed, this);
}

} // namespace xcore

// No PDB source line; formerly in the generator's copy of the unit file (xcore_lib.cpp).
namespace xcore {

/// The size of the tMemHeader in front of every heap block, in bytes (0x844A7148, 8: the
/// category and flags words). IHeap, cCHeap and XAllocator::Internal step from a block back to its
/// header with it.
unsigned int IHeap::mHeaderSize = 8;

} // namespace xcore
