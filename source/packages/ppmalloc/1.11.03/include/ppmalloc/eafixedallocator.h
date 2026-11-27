// (c) Electronic Arts. All Rights Reserved.
/// \file
/// PPMalloc's fixed-size allocator: FixedAllocatorBase hands out chunks of one size and alignment
/// from core blocks it links into a free list; FixedAllocator<T, alignment> sizes it for a type.

#ifndef PPMALLOC_EAFIXEDALLOCATOR_H
#define PPMALLOC_EAFIXEDALLOCATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>

namespace EA {
namespace Allocator {

/// A generic fixed-size allocator: allocates objects of one size and alignment (set by Init) from
/// core blocks, each split into chunks kept in a free list. Allocation and freeing are a list pop
/// and push; core is added on demand through the core allocation function.
class FixedAllocatorBase
{
    typedef void *(*CoreAllocationFunction)(unsigned int, void *);
    typedef void (*CoreFreeFunction)(void *, void *);
public:
    /// A free chunk: the free list is threaded through the chunks themselves.
    struct Chunk
    {
        FixedAllocatorBase::Chunk *mpNext;
    };

    /// A block of core memory; its chunks follow the header (mData is their start).
    struct CoreBlock
    {
        FixedAllocatorBase::CoreBlock *mpNext;
        unsigned int mnSize;
        char mData[4];
    };

    static const unsigned int kDefaultCountPerCoreBlock = 128;
protected:
    unsigned int mnObjectSize;
    unsigned int mnObjectAlignment;
    unsigned int mnCountPerCoreBlock;
    FixedAllocatorBase::CoreBlock *mpHeadCoreBlock;
    FixedAllocatorBase::Chunk *mpHeadChunk;
    void *(*mpCoreAllocationFunction)(unsigned int, void *);
    void (*mpCoreFreeFunction)(void *, void *);
    void *mpCoreFunctionContext;

public:
    /// Calls Init with the parameters; an nInitialCoreSize of ~0 allocates no initial core.
    FixedAllocatorBase(unsigned int nObjectSize, unsigned int nObjectAlignment = 0,
                       unsigned int nCountPerCoreBlock = kDefaultCountPerCoreBlock, void *pInitialCore = NULL,
                       unsigned int nInitialCoreSize = (unsigned int)~0,
                       void *(*pCoreAllocationFunction)(unsigned int, void *) = NULL,
                       void (*pCoreFreeFunction)(void *, void *) = NULL, void *pCoreFunctionContext = NULL);

    ~FixedAllocatorBase();

    bool Init(unsigned int nObjectSize = 0, unsigned int nObjectAlignment = 0,
              unsigned int nCountPerCoreBlock = kDefaultCountPerCoreBlock, void *pCore = NULL, unsigned int nCoreSize = 0,
              void *(*pCoreAllocationFunction)(unsigned int, void *) = NULL,
              void (*pCoreFreeFunction)(void *, void *) = NULL, void *pCoreFunctionContext = NULL);

    bool Shutdown();

    /**
      \brief Allocates an object: takes the first free chunk, adding core first if there is none.
      \return  The memory, or NULL if no more core could be added.
    */
    // 0x82A192D8
    void *Malloc()
    {
        Top:
        if (mpHeadChunk)
        {
            Chunk *const pChunk = mpHeadChunk;
            mpHeadChunk = pChunk->mpNext;
            return pChunk;
        }

        if (AddCore())
            goto Top; // A goto rather than a recursive call, so that Malloc can be inlined.

        return NULL;
    }

    /**
      \brief Frees an object that Malloc returned: puts its chunk at the head of the free list.
      \param pData  The object's memory.
    */
    // 0x82A194B0
    void Free(void *pData)
    {
        Chunk *const pChunk = static_cast<Chunk *>(pData);
        pChunk->mpNext = mpHeadChunk;
        mpHeadChunk = pChunk;
    }

    void Reset();

    bool AddCore(void *pCore = NULL, unsigned int nCoreSize = 0);

protected:
    bool LinkChunks(FixedAllocatorBase::CoreBlock *pCoreBlock);
};

/// A FixedAllocatorBase for objects of type T with the given alignment (0 for the default).
/// (0x830D5F68: the implicit ~FixedAllocator<HandleAllocator::HandleInfo,0>, compiler-generated.)
template <typename T, int alignment>
class FixedAllocator : public FixedAllocatorBase
{
    typedef T value_type;

public:
    FixedAllocator(unsigned int nCountPerCoreBlock = kDefaultCountPerCoreBlock, void *pInitialCore = NULL,
                   unsigned int nInitialCoreSize = (unsigned int)~0,
                   void *(*pCoreAllocationFunction)(unsigned int, void *) = NULL,
                   void (*pCoreFreeFunction)(void *, void *) = NULL, void *pCoreFunctionContext = NULL);

    bool Init(unsigned int nCountPerCoreBlock = kDefaultCountPerCoreBlock, void *pCore = NULL, unsigned int nCoreSize = 0,
              void *(*pCoreAllocationFunction)(unsigned int, void *) = NULL,
              void (*pCoreFreeFunction)(void *, void *) = NULL, void *pCoreFunctionContext = NULL);
};

/**
  \brief Constructs the allocator for sizeof(T)-byte objects (see FixedAllocatorBase).
*/
// 0x82A1A990: FixedAllocator<Sk8::Debug::Line3D,16>
// 0x830DFBA0: FixedAllocator<HandleAllocator::HandleInfo,0>
template <typename T, int alignment>
inline FixedAllocator<T, alignment>::FixedAllocator(unsigned int nCountPerCoreBlock, void *pInitialCore,
                                                    unsigned int nInitialCoreSize,
                                                    void *(*pCoreAllocationFunction)(unsigned int, void *),
                                                    void (*pCoreFreeFunction)(void *, void *), void *pCoreFunctionContext)
: FixedAllocatorBase(sizeof(T), alignment, nCountPerCoreBlock, pInitialCore, nInitialCoreSize, pCoreAllocationFunction,
                     pCoreFreeFunction, pCoreFunctionContext)
{
}

/**
  \brief Initializes the allocator for sizeof(T)-byte objects (see FixedAllocatorBase::Init).
  \return  What FixedAllocatorBase::Init returns.
*/
// 0x82A1A9F8: FixedAllocator<Sk8::Debug::Line3D,16>
// 0x830DD7F8: FixedAllocator<HandleAllocator::HandleInfo,0>
template <typename T, int alignment>
inline bool FixedAllocator<T, alignment>::Init(unsigned int nCountPerCoreBlock, void *pCore, unsigned int nCoreSize,
                                               void *(*pCoreAllocationFunction)(unsigned int, void *),
                                               void (*pCoreFreeFunction)(void *, void *), void *pCoreFunctionContext)
{
    return FixedAllocatorBase::Init(sizeof(T), alignment, nCountPerCoreBlock, pCore, nCoreSize, pCoreAllocationFunction,
                                    pCoreFreeFunction, pCoreFunctionContext);
}

// Default allocation and free functions.
void *DefaultFixedAllocationFunction(unsigned int nSize, void *pContext);
void DefaultFixedFreeFunction(void *pBlock, void *pContext);
void *NULLFixedAllocationFunction(unsigned int nSize, void *pContext);  ///< This function unilaterally returns NULL. Useful for forcing the FixedAllocator to never allocate new core.
void NULLFixedFreeFunction(void *pData, void *pContext);                ///< This function unilaterally does nothing. Useful for forcing the FixedAllocator to never allocate new core.

} // namespace Allocator
} // namespace EA

#endif // PPMALLOC_EAFIXEDALLOCATOR_H
