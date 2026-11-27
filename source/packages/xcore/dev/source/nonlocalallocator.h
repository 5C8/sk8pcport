// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore::NonLocalAllocator, an IHeap whose bookkeeping is kept apart from the memory it manages,
/// on PPMalloc's EA::Allocator::NonLocalAllocator (ppmalloc/eanonlocalallocator.h; the generator
/// had declared a copy of that class here).

#ifndef SOURCE_NONLOCALALLOCATOR_H
#define SOURCE_NONLOCALALLOCATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "cheap.h"
#include "ppmalloc/eanonlocalallocator.h"

namespace xcore {

class Allocator;

/// An IHeap on an EA::Allocator::NonLocalAllocator (built in place in mInPlaceNewBuffer) over a
/// memory block given at construction; the node records come from a local Allocator
/// (SetLocalAllocator). Each block is preceded by a MemInfo.
class NonLocalAllocator : public IHeap
{
public:
    /// The header in front of each block: its usable size, its base and the IHeap header.
    struct MemInfo
    {
        unsigned int size_reserve;
        void *base;
        IHeap::tMemHeader iheap_header;
    };

protected:
    int mAllocCount;
    int mFreeCount;
    unsigned int mMemAlloced;
    unsigned int mMemHighWater;
    unsigned int mHeapSize;
private:
    void *mHeapBase;
    Allocator *mLocalAllocator;
    EA::Allocator::NonLocalAllocator *mNonLocalAllocator;
    char mName[129];
    bool (*mpMallocFailureFunction)(IHeap *, unsigned int, unsigned int, unsigned int, void *);
    void *mMallocFailureContext;
    char mInPlaceNewBuffer[1064];

public:
    NonLocalAllocator(const char *name, void *mem, unsigned int size);

    virtual ~NonLocalAllocator();

    void SetLocalAllocator(Allocator *pLocalAllocator);

    virtual void Activate();

    virtual void *MallocAligned(unsigned int size, unsigned int align, unsigned int alignOffset, unsigned int flags, MemCategoryID catID);

    virtual void Free(void *mem);

    virtual unsigned int GetBlockSize(const void *ptr, bool net);

    virtual const char *GetName() const;

    virtual void SetMallocFailureFunction(bool (*pMallocFailureFunction)(IHeap *, unsigned int, unsigned int, unsigned int, void *), void *pContext);

    virtual bool Validate(const void *ptr) const;

    virtual bool ValidateHeap();

    // 0x839136A8
    virtual unsigned int GetHeapSize()
    {
        return mHeapSize;
    }

    // 0x839136B0
    virtual unsigned int GetSizeAlloced()
    {
        return mMemAlloced;
    }

    // 0x839136B8
    virtual unsigned int GetHighWaterSize()
    {
        return mMemHighWater;
    }

protected:
    const EA::Allocator::NonLocalAllocator *GetNonLocalAllocator() const;

    EA::Allocator::NonLocalAllocator *GetNonLocalAllocator();

private:
    static bool _MallocFailed(EA::Allocator::NonLocalAllocator *pGeneralAllocator, unsigned int nMallocRequestedSize, unsigned int nAllocatorRequestedSize, void *pContext);

    bool MallocFailed(unsigned int nMallocRequestedSize, unsigned int nAllocatorRequestedSize);

    static void *_localAllocationFunction(EA::Allocator::NonLocalAllocator *pAllocator, unsigned int nSize, void *pContext);

    void *LocalAllocationFunction(EA::Allocator::NonLocalAllocator *pAllocator, unsigned int nSize);

    static unsigned int _localFreeFunction(EA::Allocator::NonLocalAllocator *pAllocator, void *pNode, unsigned int nSize, void *pContext);

    unsigned int LocalFreeFunction(EA::Allocator::NonLocalAllocator *pAllocator, void *pNode, unsigned int nSize);
};

} // namespace xcore

#endif // SOURCE_NONLOCALALLOCATOR_H
