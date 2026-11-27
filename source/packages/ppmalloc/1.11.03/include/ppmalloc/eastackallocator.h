// (c) Electronic Arts. All Rights Reserved.
/// \file
/// PPMalloc's stack allocator: allocates objects one after another from blocks of core memory and
/// frees them only in bulk (everything after an address, or back to a bookmark).

#ifndef PPMALLOC_EASTACKALLOCATOR_H
#define PPMALLOC_EASTACKALLOCATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include <assert.h>
#include <stddef.h>

namespace EA {
namespace Allocator {

/// A stack (LIFO) allocator: Malloc takes memory from the end of the current block (a new block
/// is added when it is full); memory is given back with FreeObjects (everything allocated after an
/// address) or PopBookmark. It can also grow one object at a time (ExtendCurrentObject).
class StackAllocator
{
    typedef void *(*CoreAllocationFunction)(unsigned int, unsigned int *, void *);
    typedef void (*CoreFreeFunction)(void *, void *);
public:
    /// Alignment of every allocation and the default size of new blocks.
    enum Constants
    {
        kMinAlignment = 8,
        kMinAlignmentMask = 7,
        kMinAlignmentMaskInverse = -8,
        kDefaultBlockSize = 8192,
    };

    /// A block of core memory; allocations follow the header (mData) up to mpEnd.
    struct Block
    {
        StackAllocator::Block *mpPrevBlock;
        char *mpEnd;
        char mData[4];
    };

    /// A position saved by PushBookmark, for PopBookmark to free back to.
    struct Bookmark
    {
        StackAllocator::Bookmark *mpPrevBookmark;
        void *mpCurrentObjectBegin;
        void *mpCurrentObjectEnd;
    };

protected:
    unsigned int mnDefaultBlockSize;
    StackAllocator::Block *mpCurrentBlock;
    char *mpCurrentBlockEnd;
    char *mpCurrentObjectBegin;
    char *mpCurrentObjectEnd;
    void *(*mpCoreAllocationFunction)(unsigned int, unsigned int *, void *);
    void (*mpCoreFreeFunction)(void *, void *);
    void *mpCoreFunctionContext;
    StackAllocator::Bookmark *mpTopBookmark;

public:
    StackAllocator(void *pData = NULL, unsigned int nInitialSize = (unsigned int)~0,
                   void *(*pCoreAllocationFunction)(unsigned int, unsigned int *, void *) = NULL,
                   void (*pCoreFreeFunction)(void *, void *) = NULL, void *pCoreFunctionContext = NULL);

    StackAllocator(const StackAllocator &stackAllocator);

    ~StackAllocator();

    StackAllocator &operator=(const StackAllocator &stackAllocator);

    void Init(void *pData = NULL, unsigned int nInitialSize = 0,
              void *(*pCoreAllocationFunction)(unsigned int, unsigned int *, void *) = NULL,
              void (*pCoreFreeFunction)(void *, void *) = NULL, void *pCoreFunctionContext = NULL);

    void Shutdown();

    void *Malloc(unsigned int nSize, bool bBoundsCheck = true);

    void *Calloc(unsigned int nElementCount, unsigned int nElementSize, bool bBoundsCheck = true);

    void *Realloc(void *pData, unsigned int nNewSize, bool bBoundsCheck = true);

    void *MallocAligned(unsigned int nSize, unsigned int nAlignment, unsigned int nAlignmentOffset = 0,
                        bool bBoundsCheck = true);

    void Free(void *pData);

    /**
      \brief Frees everything allocated after pAddress (and the rest of its object): within the current
             block by moving the current position back, otherwise through FreeObjectsEx, which also
             frees later blocks.
      \param pAddress  The address to free back to.
    */
    // 0x839240D0
    void FreeObjects(const void *pAddress)
    {
        if ((pAddress > mpCurrentBlock) && (pAddress < (void *)mpCurrentBlockEnd))
        {
            mpCurrentObjectBegin = (char *)pAddress;
            mpCurrentObjectEnd = mpCurrentObjectBegin;
        }
        else
            FreeObjectsEx(pAddress);
    }

    void Reset();

    unsigned int GetDefaultBlockSize();

    void SetDefaultBlockSize(unsigned int nDefaultBlockSize);

    void PushBookmark(const void *pAddress = NULL);

    void PopBookmark();

    unsigned int GetMemoryUsage();

    void *GetCurrentObjectBegin();

    void *GetCurrentObjectEnd();

    unsigned int GetCurrentObjectSize();

    unsigned int GetCurrentFreeSpace();

    bool ExtendCurrentObject(unsigned int nSize, bool bBoundsCheck = true);

    bool AppendToCurrentObject(const void *pData, unsigned int nSize, bool bBoundsCheck = true);

    void *FinishCurrentObject();

protected:
    StackAllocator::Block *GetBlockForAddress(const void *pAddress);

    bool AllocateNewBlock(unsigned int nBlockSize);

    void FreeObjectsEx(const void *pAddress);
};

// The binary's asserts in Malloc pass the original header's lines 384 and 406.
#line 374
/**
  \brief Allocates nSize bytes (rounded up to kMinAlignment) at the current position; with
         bBoundsCheck a new block is added when the current one is too small.
  \param nSize         The size.
  \param bBoundsCheck  false when the caller knows the current block has room.
  \return              The memory, or NULL when no new block could be had.
*/
// 0x830DAB90
inline void *StackAllocator::Malloc(unsigned int nSize, bool bBoundsCheck)
{
    assert(mpCurrentObjectEnd == mpCurrentObjectBegin); // No object may be under construction.

    nSize = (nSize + kMinAlignmentMask) & kMinAlignmentMaskInverse;

    if (bBoundsCheck && ((mpCurrentBlockEnd - mpCurrentObjectBegin) - (ptrdiff_t)nSize) < 0)
    {
        if (!AllocateNewBlock(nSize))
            return NULL;
    }

    void *const pReturnValue = mpCurrentObjectBegin;
    mpCurrentObjectBegin += nSize;
    mpCurrentObjectEnd = mpCurrentObjectBegin;
#line 406
    assert(((size_t)mpCurrentObjectBegin & kMinAlignmentMask) == 0);
    return pReturnValue;
}

} // namespace Allocator
} // namespace EA

#endif // PPMALLOC_EASTACKALLOCATOR_H
