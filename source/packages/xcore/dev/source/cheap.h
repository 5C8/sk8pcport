// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore::IHeap, the heap interface of xcore's allocators, and cCHeap, a heap on an
/// EA::Allocator::GeneralAllocator over a memory block.

#ifndef SOURCE_CHEAP_H
#define SOURCE_CHEAP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/impl/memory.h"

namespace EA {
namespace Allocator {

class GeneralAllocator;

} // namespace Allocator
} // namespace EA

namespace xcore {

/// A heap: aligned allocations tagged with a memory category, sizes and statistics. Each block is
/// preceded by a tMemHeader (mHeaderSize bytes before the block) holding its category and flags.
class IHeap
{
    typedef bool (*MallocFailureFunction)(IHeap *, unsigned int, unsigned int, unsigned int, void *);
public:
    /// The header in front of every block: the category and flags it was allocated with.
    struct tMemHeader
    {
        unsigned int mCategoryID;
        unsigned int mFlags;
    };

protected:
    static unsigned int mHeaderSize;

public:
    IHeap()
    {
    }

    virtual ~IHeap()
    {
    }

    virtual void Activate()
    {
    }

    virtual void *MallocAligned(unsigned int, unsigned int, unsigned int, unsigned int, MemCategoryID) = 0;

    virtual void Free(void *) = 0;

    virtual unsigned int GetBlockSize(const void *, bool) = 0;

    virtual const char *GetName() const = 0;

    virtual void SetMallocFailureFunction(bool (*)(IHeap *, unsigned int, unsigned int, unsigned int, void *), void *) = 0;

    /**
      \brief The memory category a block was allocated with (from the header in front of it).
      \param ptr  A block of this heap.
    */
    // 0x83914958
    static MemCategoryID GetCategoryID(const void *ptr)
    {
        const tMemHeader *header = reinterpret_cast<const tMemHeader *>(static_cast<const char *>(ptr) - mHeaderSize);
        return MemCategoryID(header->mCategoryID);
    }

    static unsigned int GetFlags(const void *);

    virtual unsigned int GetHeapSize()
    {
        return 0;
    }

    virtual unsigned int GetSizeAlloced()
    {
        return 0;
    }

    virtual unsigned int GetHighWaterSize()
    {
        return 0;
    }

    virtual bool Validate(const void *ptr) const
    {
        return true;
    }

    virtual bool ValidateHeap()
    {
        return true;
    }

protected:
    static IHeap::tMemHeader *GetHeader(const void *mem);
};

/// An IHeap on an EA::Allocator::GeneralAllocator (built in place in mInPlaceNewBuffer) that manages a
/// memory block given at construction; counts allocations and tracks the high-water mark.
class cCHeap : public IHeap
{
protected:
    int mAllocCount;
    int mFreeCount;
    unsigned int mHeapSize;
    unsigned int mMemAlloced;
    unsigned int mMemHighWater;
private:
    EA::Allocator::GeneralAllocator *mGeneralAllocator;
    char mName[129];
    bool (*mpMallocFailureFunction)(IHeap *, unsigned int, unsigned int, unsigned int, void *);
    void *mMallocFailureContext;
    __declspec(align(16)) char mInPlaceNewBuffer[1320];    // at offset 176 (PDB), sizeof(cCHeap) 1504

public:
    cCHeap(const char *name, void *mem, unsigned int size);

    virtual ~cCHeap();

    virtual void *MallocAligned(unsigned int size, unsigned int align, unsigned int alignOffset, unsigned int flags, MemCategoryID catID);

    virtual void Free(void *mem);

    virtual unsigned int GetBlockSize(const void *ptr, bool net);

    virtual const char *GetName() const;

    virtual void SetMallocFailureFunction(bool (*pMallocFailureFunction)(IHeap *, unsigned int, unsigned int, unsigned int, void *), void *pContext);

    virtual bool Validate(const void *ptr) const;

    virtual bool ValidateHeap();

    virtual unsigned int GetHeapSize()
    {
        return mHeapSize;
    }

    virtual unsigned int GetSizeAlloced()
    {
        return mMemAlloced;
    }

    virtual unsigned int GetHighWaterSize()
    {
        return mMemHighWater;
    }

protected:
    const EA::Allocator::GeneralAllocator *GetGeneralAllocator() const
    {
        return mGeneralAllocator;
    }

    EA::Allocator::GeneralAllocator *GetGeneralAllocator()
    {
        return mGeneralAllocator;
    }

private:
    static bool _MallocFailed(EA::Allocator::GeneralAllocator *pGeneralAllocator, unsigned int nMallocRequestedSize, unsigned int nAllocatorRequestedSize, void *pContext);

    bool MallocFailed(unsigned int nMallocRequestedSize, unsigned int nAllocatorRequestedSize);

    static void _generalAllocatorAssertionFailureFunction(const char *pExpression, void *pContext);
};

cCHeap *CreateCHeap(const char *name, void *mem, unsigned int size);

void *DestroyCHeap(cCHeap *cheap);

} // namespace xcore

#endif // SOURCE_CHEAP_H
