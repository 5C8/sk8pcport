// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StackAllocator, the LIFO allocator that hands out memory from the end of a chain of core
/// blocks, and its default core allocation functions.
///
/// The library shipped without debug info, so this file was rebuilt from the binary (names follow
/// the PPMalloc 1.23.04 reference). The asserts pass the original lines (Skate It's PPMalloc
/// 1.11.03 line table agrees), so the #line directives put each function where it was.

#include "ppmalloc/eastackallocator.h"
#include <assert.h>
#include <string.h>

#include "ppmalloc/EAGeneralAllocator.h"

namespace EA {
namespace Allocator {

// Defined in setallocator.cpp.
extern GeneralAllocator *gpEAGeneralAllocator;

void *DefaultStackAllocationFunction(unsigned int nSize, unsigned int *pSizeResult, void *pContext);
void DefaultStackFreeFunction(void *pData, void *pContext);

#line 75
/**
  \brief The default core allocation function: allocates from the default general allocator.
  \param nSize        Bytes to allocate.
  \param pSizeResult  If not NULL, receives the size allocated (0 on failure).
  \return             The memory, or NULL.
*/
// 0x830CCFF8
void *DefaultStackAllocationFunction(unsigned int nSize, unsigned int *pSizeResult, void * /*pContext*/)
{
    void *const pReturnValue = EA::Allocator::gpEAGeneralAllocator->Malloc(nSize, 0);

    if (pSizeResult)
    {
        if (pReturnValue)
            *pSizeResult = nSize;
        else
            *pSizeResult = 0;
    }

    return pReturnValue;
}

/**
  \brief The default core free function: frees to the default general allocator.
  \param pData  The memory.
*/
// 0x830CD070
void DefaultStackFreeFunction(void *pData, void * /*pContext*/)
{
    EA::Allocator::gpEAGeneralAllocator->Free(pData);
}

/**
  \brief The tracked core allocation function (the same as the default one in this build: the
         debug allocator naming is not compiled in).
  \param nSize        Bytes to allocate.
  \param pSizeResult  If not NULL, receives the size allocated (0 on failure).
  \return             The memory, or NULL.
*/
// 0x830CD090
void *TrackedStackAllocationFunction(unsigned int nSize, unsigned int *pSizeResult, void * /*pContext*/)
{
    void *const pReturnValue = EA::Allocator::gpEAGeneralAllocator->Malloc(nSize, 0);

    if (pSizeResult)
    {
        if (pReturnValue)
            *pSizeResult = nSize;
        else
            *pSizeResult = 0;
    }

    return pReturnValue;
}

/**
  \brief The tracked core free function: frees to the default general allocator.
  \param pData  The memory.
*/
// 0x830CD108
void TrackedStackFreeFunction(void *pData, void * /*pContext*/)
{
    EA::Allocator::gpEAGeneralAllocator->Free(pData);
}

#line 147
/**
  \brief Constructs the allocator; unless nInitialSize is ~0 it also calls Init.
  \param pData                    Initial core memory, or NULL to allocate it.
  \param nInitialSize             Its size (0 for the default block size, ~0 for no initial core).
  \param pCoreAllocationFunction  Allocates core (NULL for DefaultStackAllocationFunction).
  \param pCoreFreeFunction        Frees core (NULL for DefaultStackFreeFunction).
  \param pCoreFunctionContext     Context passed to the core functions.
*/
// 0x830DAC60
StackAllocator::StackAllocator(void *pData, unsigned int nInitialSize,
                               void *(*pCoreAllocationFunction)(unsigned int, unsigned int *, void *),
                               void (*pCoreFreeFunction)(void *, void *), void *pCoreFunctionContext)
  : mnDefaultBlockSize(kDefaultBlockSize),
    mpCurrentBlock(NULL),
    mpCurrentBlockEnd(NULL),
    mpCurrentObjectBegin(NULL),
    mpCurrentObjectEnd(NULL),
    mpCoreAllocationFunction(pCoreAllocationFunction ? pCoreAllocationFunction : DefaultStackAllocationFunction),
    mpCoreFreeFunction(pCoreFreeFunction ? pCoreFreeFunction : DefaultStackFreeFunction),
    mpCoreFunctionContext(NULL),
    mpTopBookmark(NULL)
{
    if (nInitialSize != (unsigned int)-1)
        Init(pData, nInitialSize, pCoreAllocationFunction, pCoreFreeFunction, pCoreFunctionContext);
}

/**
  \brief Frees all core blocks.
*/
// 0x830DD7F0
StackAllocator::~StackAllocator()
{
    Shutdown();
}

/**
  \brief Sets the core functions and adds the first core block, unless the allocator has one.
  \param pData                    Core memory to use, or NULL to allocate it.
  \param nInitialSize             Its size (0 for the default block size; at least one Block).
  \param pCoreAllocationFunction  Allocates core (NULL keeps the current function).
  \param pCoreFreeFunction        Frees core (NULL keeps the current function).
  \param pCoreFunctionContext     Context passed to the core functions.
*/
// 0x830CD128
void StackAllocator::Init(void *pData, unsigned int nInitialSize,
                          void *(*pCoreAllocationFunction)(unsigned int, unsigned int *, void *),
                          void (*pCoreFreeFunction)(void *, void *), void *pCoreFunctionContext)
{
    assert(nInitialSize || !pData); // It is bad to pass in a non-null pointer but say its size is zero.
    assert((nInitialSize == 0) || (nInitialSize >= sizeof(Block)));

    if (!mpCurrentBlock)
    {
        if (pCoreAllocationFunction)
            mpCoreAllocationFunction = pCoreAllocationFunction;

        if (pCoreFreeFunction)
            mpCoreFreeFunction = pCoreFreeFunction;

        mpCoreFunctionContext = pCoreFunctionContext;

        if (nInitialSize == 0)
            nInitialSize = mnDefaultBlockSize;
        else if (nInitialSize < sizeof(Block))
            nInitialSize = sizeof(Block);

        if (pData == NULL)
            pData = (Block *)mpCoreAllocationFunction(nInitialSize, &nInitialSize, mpCoreFunctionContext);

        if (pData)
        {
            mpCurrentBlock = (Block *)pData;
            mpCurrentBlockEnd = (char *)mpCurrentBlock + nInitialSize;
            mpCurrentBlock->mpEnd = mpCurrentBlockEnd;
            mpCurrentBlock->mpPrevBlock = NULL; // This is so because this is the Init function.
            mpCurrentObjectBegin = mpCurrentBlock->mData;
            mpCurrentObjectEnd = mpCurrentObjectBegin;

            if ((unsigned int)mpCurrentObjectBegin & kMinAlignmentMask)
            {
                mpCurrentObjectBegin = (char *)(((unsigned int)mpCurrentObjectBegin + (unsigned int)kMinAlignmentMask) & (unsigned int)kMinAlignmentMaskInverse);
                mpCurrentObjectEnd = mpCurrentObjectBegin;
            }
        }
    }
}

#line 238
/**
  \brief Frees all core blocks.
*/
// 0x830DACF8
void StackAllocator::Shutdown()
{
    FreeObjectsEx(NULL);
}

#line 242
/**
  \brief Reallocates: allocates nNewSize bytes and copies the old object's data (as much of it as
         fits before the end of its block).
  \param pData         The old memory, or NULL for a plain Malloc.
  \param nNewSize      The new size (0 frees nothing and returns NULL).
  \param bBoundsCheck  false when the caller knows the current block has room.
  \return              The new memory, or NULL.
*/
// 0x830DAD00
void *StackAllocator::Realloc(void *pData, unsigned int nNewSize, bool bBoundsCheck)
{
    void *pReturnValue;

    assert(mpCurrentObjectEnd == mpCurrentObjectBegin);

    if (pData)
    {
        if (nNewSize) // It's important that this check be on its own line.
        {
            Block *const pBlock = StackAllocator::GetBlockForAddress(pData);
            void *const pBlockEnd = pBlock->mpEnd;
            pReturnValue = Malloc(nNewSize, bBoundsCheck);

            if (nNewSize > (unsigned int)((char *)pBlockEnd - (char *)pData))
                nNewSize = (unsigned int)((char *)pBlockEnd - (char *)pData);

            if (pReturnValue)
                memcpy(pReturnValue, pData, nNewSize);
        }
        else
            pReturnValue = NULL;
    }
    else
        pReturnValue = Malloc(nNewSize, bBoundsCheck);

    return pReturnValue;
}

#line 280
/**
  \brief Allocates nSize bytes at an address that is nAlignmentOffset bytes before a multiple of
         nAlignment (at least kMinAlignment).
  \param nSize             The size.
  \param nAlignment        The alignment (a power of two).
  \param nAlignmentOffset  The offset from the aligned address (a power of two or 0).
  \param bBoundsCheck      false when the caller knows the current block has room.
  \return                  The memory, or NULL when no new block could be had.
*/
// 0x830DADF0
void *StackAllocator::MallocAligned(unsigned int nSize, unsigned int nAlignment, unsigned int nAlignmentOffset, bool bBoundsCheck)
{
    assert((nAlignment & (nAlignment - 1)) == 0);
    assert((nAlignmentOffset & (nAlignmentOffset - 1)) == 0);

    assert(mpCurrentObjectEnd == mpCurrentObjectBegin);

    nAlignment = ((nAlignment - 1) | kMinAlignmentMask) + 1;
    nSize = (nSize + kMinAlignmentMask) & kMinAlignmentMaskInverse;

    // The first position at or after the current one that is nAlignmentOffset before a boundary.
    char *pAlignedObjectBegin = (char *)(((unsigned int)((mpCurrentObjectBegin + nAlignmentOffset) + (nAlignment - 1)) & ~(nAlignment - 1)) - nAlignmentOffset);

    // Wraparound would be bad.
    assert(pAlignedObjectBegin >= mpCurrentObjectBegin);

    if (bBoundsCheck && ((pAlignedObjectBegin + nSize) > mpCurrentBlockEnd))
    {
        // The new block starts with an aligned position; align in it again.
        if (AllocateNewBlock(nSize + nAlignment + nAlignmentOffset)) // Add extra space so that we know we can align in the new block.
        {
            pAlignedObjectBegin = (char *)(((unsigned int)((mpCurrentObjectBegin + nAlignmentOffset) + (nAlignment - 1)) & ~(nAlignment - 1)) - nAlignmentOffset);
            assert((pAlignedObjectBegin + nSize) <= mpCurrentBlockEnd);
        }
        else
            return NULL;
    }

    mpCurrentObjectBegin = pAlignedObjectBegin + nSize;
    mpCurrentObjectEnd = mpCurrentObjectBegin;
    return pAlignedObjectBegin;
}

/**
  \brief Memory in use: the space after the current object in the current block, plus the data
         space of every earlier block. (This version counts the current block's unused end, not
         its used start; kept as the binary has it.)
  \return  The byte count.
*/
// 0x830CD268
unsigned int StackAllocator::GetMemoryUsage()
{
    unsigned int nUsage = 0;
    Block *pBlock = mpCurrentBlock;

    if (pBlock)
    {
        nUsage += (unsigned int)(pBlock->mpEnd - mpCurrentObjectEnd);
        pBlock = pBlock->mpPrevBlock;

        while (pBlock)
        {
            nUsage += (unsigned int)(pBlock->mpEnd - pBlock->mData);
            pBlock = pBlock->mpPrevBlock;
        }
    }

    return nUsage;
}

#line 354
/**
  \brief Finds the core block holding an address.
  \param pAddress  The address.
  \return          The block, or NULL.
*/
// 0x830CD2B8
StackAllocator::Block *StackAllocator::GetBlockForAddress(const void *pAddress)
{
    Block *pBlock = mpCurrentBlock;

    while (pBlock && ((pAddress < (void *)pBlock->mData) || (pAddress > (void *)pBlock->mpEnd)))
        pBlock = pBlock->mpPrevBlock;

    return pBlock;
}

/**
  \brief Adds a core block big enough for the object under construction plus nExtraSize bytes and
         moves that object into it.
  \param nExtraSize  The room needed besides the current object.
  \return            true if a block was added.
*/
// 0x830CD2F0
bool StackAllocator::AllocateNewBlock(unsigned int nExtraSize)
{
    const unsigned int nCurrentObjectSize = (unsigned int)(mpCurrentObjectEnd - mpCurrentObjectBegin);

    // Calculate a new block size, which should be at least kDefaultBlockSize.
    unsigned int nNewBlockSize = (nCurrentObjectSize + nExtraSize + kMinAlignment) + (nCurrentObjectSize / 4) + (kDefaultBlockSize / 2);

    if (nNewBlockSize < kDefaultBlockSize)
        nNewBlockSize = kDefaultBlockSize;

    // Allocate the new block.
    assert(mpCoreAllocationFunction);
    Block *const pNewBlock = (Block *)mpCoreAllocationFunction(nNewBlockSize, &nNewBlockSize, mpCoreFunctionContext);

    if (pNewBlock)
    {
        pNewBlock->mpPrevBlock = mpCurrentBlock;
        mpCurrentBlock = pNewBlock;
        pNewBlock->mpEnd = (char *)pNewBlock + nNewBlockSize;
        mpCurrentBlockEnd = pNewBlock->mpEnd;

        // Make sure the new data is aligned as needed.
        char *pNewObjectBegin = pNewBlock->mData;

        if ((unsigned int)pNewObjectBegin & kMinAlignmentMask)
            pNewObjectBegin = (char *)(((unsigned int)pNewObjectBegin + (unsigned int)kMinAlignmentMask) & (unsigned int)kMinAlignmentMaskInverse);

        // Copy the old object data to its new location.
        if (nCurrentObjectSize && pNewObjectBegin && mpCurrentObjectBegin)
            memcpy(pNewObjectBegin, mpCurrentObjectBegin, nCurrentObjectSize);

        // Set the new block position.
        mpCurrentObjectBegin = pNewObjectBegin;
        mpCurrentObjectEnd = pNewObjectBegin + nCurrentObjectSize;
        return true;
    }

    return false;
}

#line 421
/**
  \brief Frees all data allocated more recently than the data at pAddress (all data for NULL):
         frees the core blocks after the one holding pAddress, with the bookmarks in them.
  \param pAddress  The address to free back to, or NULL.
*/
// 0x830CD3F0
void StackAllocator::FreeObjectsEx(const void *pAddress)
{
    assert(!pAddress || GetBlockForAddress(pAddress));

    Block *pBlock = mpCurrentBlock;

    // Starting from the top of the core block stack, free core blocks that don't have pAddress in
    // them.
    while (pBlock && ((pAddress < (void *)pBlock->mData) || (pAddress > (void *)pBlock->mpEnd)))
    {
        // Starting from the top of the bookmark stack, free any bookmarks that refer to the
        // current core block or come from the current core block.
        while ((mpTopBookmark != NULL) &&
               (mpTopBookmark->mpCurrentObjectBegin >= (void *)pBlock->mData) &&
               (mpTopBookmark->mpCurrentObjectBegin < (void *)pBlock->mpEnd) &&
               ((void *)mpTopBookmark >= (void *)pBlock->mData) &&
               ((void *)mpTopBookmark < (void *)pBlock->mpEnd))
        {
            mpTopBookmark = mpTopBookmark->mpPrevBookmark;
        }

        Block *const pBlockPrev = pBlock->mpPrevBlock;

        if (mpCoreFreeFunction)
            mpCoreFreeFunction(pBlock, mpCoreFunctionContext);

        pBlock = pBlockPrev;
    }

    // To consider: Verify that bookmarks are in order, that every succeeding bookmark refers to
    // a place that is after the previous bookmark.
    //
    // Note: only bookmarks whose position and whose own memory both lie in a freed block are
    // dropped; a bookmark pushed for an address in an earlier block (PushBookmark with an
    // address) but stored in a freed block is not detected here, so its memory is freed while
    // the bookmark is still on the stack (a later PopBookmark then reads freed memory). Later
    // PPMalloc versions test the bookmark's own address separately.

    if (pBlock) // If the user specified an address somewhere in the middle...
    {
        mpCurrentBlock = pBlock;
        mpCurrentBlockEnd = pBlock->mpEnd;
        mpCurrentObjectBegin = (char *)pAddress;
        mpCurrentObjectEnd = mpCurrentObjectBegin;
    }
    else
    {
        // Assert that in fact the user meant to free all memory.
        assert(pAddress == NULL);

        // A Malloc after this simply allocates a new block.
        mpCurrentBlock = NULL;
        mpCurrentBlockEnd = NULL;
        mpCurrentObjectBegin = NULL;
        mpCurrentObjectEnd = NULL;
    }
}

} // namespace Allocator
} // namespace EA
