// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore::PhysicalAllocator: an IHeap of Xbox 360 physical memory (declared only; no code in the binary).

#ifndef SOURCE_PHYSICALALLOCATOR_H
#define SOURCE_PHYSICALALLOCATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "cheap.h"

namespace xcore {

/// An IHeap over physical memory at a fixed base address, choosing the page size of each
/// allocation (ChooseBestPageSize). Nothing of it is in the binary: XAllocator builds its
/// kHeapType_Physical heaps as NonLocalAllocator instead.
class PhysicalAllocator : public IHeap
{
public:
    /// Per-block bookkeeping: size, reserved size, base address and the IHeap block header.
    struct MemInfo
    {
        unsigned int size;
        unsigned int size_reserve;
        void *base;
        IHeap::tMemHeader iheap_header;
    };

private:
    unsigned int mHeapSize;
    unsigned long mBaseAddress;
    unsigned int mMemAlloced;
    unsigned int mMemHighWater;
    char mName[129];
    int mAllocCount;
    int mFreeCount;
    bool (*mpMallocFailureFunction)(IHeap *, unsigned int, unsigned int, unsigned int, void *);
    void *mMallocFailureContext;

public:
    PhysicalAllocator(const char *, unsigned int, unsigned long);

    unsigned int ChooseBestPageSize(unsigned int, unsigned int);

    virtual void *MallocAligned(unsigned int, unsigned int, unsigned int, unsigned int, MemCategoryID);

    virtual void Free(void *);

    virtual unsigned int GetBlockSize(const void *, bool);

    virtual const char *GetName() const;

    virtual unsigned int GetHeapSize();

    virtual unsigned int GetSizeAlloced();

    virtual unsigned int GetHighWaterSize();

    virtual void SetMallocFailureFunction(bool (*)(IHeap *, unsigned int, unsigned int, unsigned int, void *), void *);

private:
    void MallocFailed(unsigned int, unsigned int, unsigned int);

public:
    virtual ~PhysicalAllocator();
};

} // namespace xcore

#endif // SOURCE_PHYSICALALLOCATOR_H
