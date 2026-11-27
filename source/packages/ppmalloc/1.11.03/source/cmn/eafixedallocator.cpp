// (c) Electronic Arts. All Rights Reserved.

/// \file
/// FixedAllocatorBase, the allocator for objects of one size: core blocks cut into chunks that are
/// linked into a free list, plus the default and NULL core allocation functions.
///
/// The library shipped without debug info, so this file was rebuilt from the binary (names follow
/// the PPMalloc 1.23.04 reference).

#include "ppmalloc/eafixedallocator.h"
#include <stddef.h>

#include "ppmalloc/EAGeneralAllocator.h"
#include "ppmalloc/EAGeneralAllocatorDebug.h"

namespace EA {
namespace Allocator {

// Defined in setallocator.cpp.
extern GeneralAllocator *gpEAGeneralAllocator;
extern GeneralAllocatorDebug *gpEAGeneralAllocatorDebug;

/**
  \brief Constructs the allocator with the default core functions, then calls Init.
  \param nObjectSize              Size of the objects to allocate.
  \param nObjectAlignment         Their alignment (0 keeps the default of 8).
  \param nCountPerCoreBlock       Objects per core block allocated later (0 keeps the default).
  \param pInitialCore             Initial core memory, or NULL to allocate it.
  \param nInitialCoreSize         Size of the initial core (0 for the default, ~0 for no initial core).
  \param pCoreAllocationFunction  Allocates core (NULL keeps DefaultFixedAllocationFunction).
  \param pCoreFreeFunction        Frees core (NULL keeps DefaultFixedFreeFunction).
  \param pCoreFunctionContext     Context passed to the core functions.
*/
// 0x830DD858
FixedAllocatorBase::FixedAllocatorBase(unsigned int nObjectSize, unsigned int nObjectAlignment,
                                       unsigned int nCountPerCoreBlock, void *pInitialCore,
                                       unsigned int nInitialCoreSize,
                                       void *(*pCoreAllocationFunction)(unsigned int, void *),
                                       void (*pCoreFreeFunction)(void *, void *), void *pCoreFunctionContext)
  : mnObjectSize(nObjectSize),
    mnObjectAlignment(8),                           // Set to 8 for now, but the Init call below may modify it.
    mnCountPerCoreBlock(kDefaultCountPerCoreBlock), // Will check and set mnCountPerCoreBlock in Init().
    mpHeadCoreBlock(NULL),
    mpHeadChunk(NULL),
    mpCoreAllocationFunction(DefaultFixedAllocationFunction),
    mpCoreFreeFunction(DefaultFixedFreeFunction),
    mpCoreFunctionContext(NULL)
{
    Init(nObjectSize, nObjectAlignment, nCountPerCoreBlock, pInitialCore, nInitialCoreSize,
         pCoreAllocationFunction, pCoreFreeFunction, pCoreFunctionContext);
}

/**
  \brief Frees all core blocks.
*/
// 0x830CDC98
FixedAllocatorBase::~FixedAllocatorBase()
{
    Shutdown();
}

/**
  \brief Sets the allocator's parameters and, when it has no core yet, adds the first core block.
  \param nObjectSize              Size of the objects (0 keeps the current one); at least one Chunk,
                                  rounded up to the alignment.
  \param nObjectAlignment         Their alignment (0 keeps the current one).
  \param nCountPerCoreBlock       Objects per core block (0 keeps the current count).
  \param pCore                    Core memory to use, or NULL to allocate it.
  \param nCoreSize                Size of the core (0 for the default, ~0 for no core).
  \param pCoreAllocationFunction  Allocates core (NULL keeps the current function).
  \param pCoreFreeFunction        Frees core (NULL keeps the current function).
  \param pCoreFunctionContext     Context passed to the core functions.
  \return  What AddCore returns; false when the allocator already had core.
*/
// 0x830DAF50
bool FixedAllocatorBase::Init(unsigned int nObjectSize, unsigned int nObjectAlignment,
                              unsigned int nCountPerCoreBlock, void *pCore, unsigned int nCoreSize,
                              void *(*pCoreAllocationFunction)(unsigned int, void *),
                              void (*pCoreFreeFunction)(void *, void *), void *pCoreFunctionContext)
{
    mnObjectAlignment = (nObjectAlignment <= 0) ? mnObjectAlignment : nObjectAlignment;

    if (nObjectSize)
    {
        mnObjectSize = (nObjectSize >= sizeof(Chunk) ? nObjectSize : sizeof(Chunk));
        mnObjectSize = ((mnObjectSize + (mnObjectAlignment - 1)) & ~(mnObjectAlignment - 1));
    }

    if (nCountPerCoreBlock)
        mnCountPerCoreBlock = nCountPerCoreBlock;

    if (pCoreAllocationFunction)
        mpCoreAllocationFunction = pCoreAllocationFunction;

    if (pCoreFreeFunction)
        mpCoreFreeFunction = pCoreFreeFunction;

    mpCoreFunctionContext = pCoreFunctionContext;

    if (!mpHeadCoreBlock) // If not already initialized...
        return AddCore(pCore, nCoreSize);

    return false;
}

/**
  \brief Frees every core block through the core free function and empties the free list.
  \return  true.
*/
// 0x830C84E0
bool FixedAllocatorBase::Shutdown()
{
    while (mpHeadCoreBlock)
    {
        CoreBlock *const pCoreBlock = mpHeadCoreBlock;
        mpHeadCoreBlock = mpHeadCoreBlock->mpNext;
        mpCoreFreeFunction(pCoreBlock, mpCoreFunctionContext);
    }

    mpHeadChunk = NULL;

    // The object size, alignment, count per core block and core functions stay as they are.
    return true;
}

/**
  \brief Frees all objects at once: relinks every core block's chunks into the free list.
*/
// 0x830CDCA0
void FixedAllocatorBase::Reset()
{
    for (CoreBlock *pCoreBlock = mpHeadCoreBlock; pCoreBlock; pCoreBlock = pCoreBlock->mpNext)
        LinkChunks(pCoreBlock);
}

/**
  \brief Adds a core block: the given memory, or memory from the core allocation function.
  \param pCore      Core memory to add, or NULL to allocate it.
  \param nCoreSize  Its size; 0 allocates room for mnCountPerCoreBlock objects, ~0 adds nothing.
  \return           true if the block was added and had room for at least one chunk.
*/
// 0x830CDD10
bool FixedAllocatorBase::AddCore(void *pCore, unsigned int nCoreSize)
{
    if (pCore)
    {
        // Add to the linked list of core blocks.
        CoreBlock *const pCoreBlock = (CoreBlock *)pCore;
        pCoreBlock->mpNext = mpHeadCoreBlock;
        pCoreBlock->mnSize = nCoreSize;
        mpHeadCoreBlock = pCoreBlock;

        // Create the initial links between this block's free chunks.
        return LinkChunks(pCoreBlock);
    }

    if (nCoreSize)
    {
        if (nCoreSize == (unsigned int)-1)
            return false;

        pCore = mpCoreAllocationFunction(nCoreSize, mpCoreFunctionContext);
        if (!pCore)
            return false;
    }
    else
    {
        // +2 objects: one for the end of the chunk run, one for aligning the first chunk.
        nCoreSize = sizeof(CoreBlock) + (mnObjectSize * (mnCountPerCoreBlock + 2));
    }

    return AddCore(pCore, nCoreSize);
}

/**
  \brief Cuts a core block into chunks and makes them the free list.
  \param pCoreBlock  The block.
  \return            true if the block had room for at least one chunk.
*/
// 0x830C8548
bool FixedAllocatorBase::LinkChunks(FixedAllocatorBase::CoreBlock *pCoreBlock)
{
    Chunk *pStart = (Chunk *)(((intptr_t)(pCoreBlock->mData + (mnObjectAlignment - 1))) & ~(mnObjectAlignment - 1));
    Chunk *pEnd = (Chunk *)((char *)pCoreBlock + pCoreBlock->mnSize - (2 * mnObjectSize));

    if (pStart <= pEnd) // Usually there is room unless the user gives a very small core size.
    {
        mpHeadChunk = pStart;

        while (pStart <= pEnd)
        {
            Chunk *const pNext = (Chunk *)((char *)pStart + mnObjectSize);
            pStart->mpNext = pNext;
            pStart = pNext;
        }

        pStart->mpNext = NULL;
        return true;
    }

    return false;
}

/**
  \brief The default core allocation function: allocates from the default general allocator.
  \param nSize     Bytes to allocate.
  \param pContext  Unused.
  \return          The memory, or NULL.
*/
// 0x830C85B0
void *DefaultFixedAllocationFunction(unsigned int nSize, void * /*pContext*/)
{
    return EA::Allocator::gpEAGeneralAllocator->Malloc(nSize, 0);
}

/**
  \brief The default core free function: frees to the default general allocator.
  \param pData     The memory.
  \param pContext  Unused.
*/
// 0x830C85D8
void DefaultFixedFreeFunction(void *pData, void * /*pContext*/)
{
    EA::Allocator::gpEAGeneralAllocator->Free(pData);
}

/**
  \brief A core allocation function that never allocates, so the allocator gets no new core.
  \return  NULL.
*/
// 0x830C85F8
void *NULLFixedAllocationFunction(unsigned int /*nSize*/, void * /*pContext*/)
{
    return NULL;
}

/**
  \brief A core free function that does nothing.
*/
// 0x830C8600
void NULLFixedFreeFunction(void * /*pData*/, void * /*pContext*/)
{
    // Empty
}

} // namespace Allocator
} // namespace EA
