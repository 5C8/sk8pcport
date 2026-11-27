// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore::XAllocator: the game's memory manager (heaps, memory categories, container allocators).

#ifndef XCORE_IMPL_XALLOCATOR_H
#define XCORE_IMPL_XALLOCATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "memory.h"
#include "xvectorallocator.h"
#include "EASTL/allocator.h"
#include "EASTL/fixed_vector.h"
#include "coreallocator/icoreallocator_interface.h"
#include "rw/core/resource/resourceallocator.h"

namespace rw { namespace core { namespace stdc { void MemClear(void *destPtr, unsigned int byteCount); } } }

namespace xcore {

class IMemLog;

enum eEastlOverflowPolicy
{
    kEastlOverflowPolicy_DoNotAllowOverflow = 0,
    kEastlOverflowPolicy_AllowOverflow = 1,
};

enum eHeapType
{
    kHeapType_Default = 0,
    kHeapType_StompDetectLite = 1,
    kHeapType_StompOverDetect = 2,
    kHeapType_StompUnderDetect = 3,
    kHeapType_Physical = 4,
    kHeapType_PhysicalStompDetect = 5,
    kHeapType_Num = 6,
};

enum eMemType
{
    kMemType_Heap = 0,
    kMemType_Physical = 1,
    kMemType_Num = 2,
};

struct tCategoryInfo
{
    struct tMemStats
    {
        unsigned int mAllocSize;
        unsigned int mHighWaterSize;
        unsigned int mNumAllocs;
        unsigned int mNumFrees;
    };

    const char *mName;
    MemCategoryID mMemCategoryID;
    unsigned int mLimit;
    unsigned int mMemFlagsMask;
    unsigned int mMemFlagsOR;
    tCategoryInfo::tMemStats mMemStats[2];
    tCategoryInfo::tMemStats mMemStatsSmallBlock;

    void ClearStats()
    {
        rw::core::stdc::MemClear(mMemStats, sizeof(mMemStats));
        rw::core::stdc::MemClear(&mMemStatsSmallBlock, sizeof(mMemStatsSmallBlock));
    }

    void MemStatAlloc(unsigned int size, eMemType memtype)
    {
        tCategoryInfo::tMemStats &stats = mMemStats[memtype];
        stats.mAllocSize += size;
        ++stats.mNumAllocs;
        if (stats.mAllocSize > stats.mHighWaterSize)
            stats.mHighWaterSize = stats.mAllocSize;
    }

    void MemStatFree(unsigned int size, eMemType memtype)
    {
        tCategoryInfo::tMemStats &stats = mMemStats[memtype];
        stats.mAllocSize -= size;
        ++stats.mNumFrees;
    }

    void MemStatSmallBlockAlloc(unsigned int size)
    {
        mMemStatsSmallBlock.mAllocSize += size;
        ++mMemStatsSmallBlock.mNumAllocs;
        if (mMemStatsSmallBlock.mAllocSize > mMemStatsSmallBlock.mHighWaterSize)
            mMemStatsSmallBlock.mHighWaterSize = mMemStatsSmallBlock.mAllocSize;
    }

    void MemStatSmallBlockFree(unsigned int size)
    {
        ++mMemStatsSmallBlock.mNumFrees;
        mMemStatsSmallBlock.mAllocSize -= size;
    }
};

struct tCategorySetup
{
    const char *mName;
    unsigned int mLimit;
    unsigned int mHeapID[2];
    unsigned int mMemFlagsMask;
    unsigned int mMemFlagsOR;
};

struct tHeapInfo
{
    const char *mName;
    unsigned int mID;
    eHeapType mHeapType;
    eMemType mMemType;
    void *mHeapBase;
    unsigned int mHeapSize;
    unsigned int mAllocSize;
    unsigned int mNumAllocs;
    unsigned int mNumFrees;

    void ClearStats()
    {
        mAllocSize = 0;
        mNumAllocs = 0;
        mNumFrees = 0;
    }

    void MemStatAlloc(unsigned int size)
    {
        mAllocSize += size;
        ++mNumAllocs;
    }

    void MemStatFree(unsigned int size)
    {
        mAllocSize -= size;
        ++mNumFrees;
    }
};

struct tHeapSetup
{
    const char *mName;
    unsigned int mID;
    eHeapType mType;
    unsigned int mHeapSize;
};

/// The allocator interface of xcore's allocators: ICoreAllocator plus block sizes and container IDs.
class Allocator : public EA::Allocator::ICoreAllocator
{
public:
    virtual void *Alloc(unsigned int size, const char *debug_name, unsigned int flags) = 0;

    virtual void *Alloc(unsigned int size, const char *debug_name, unsigned int flags, unsigned int align, unsigned int alignOffset) = 0;

    virtual void Free(void *block, unsigned int size) = 0;

    virtual unsigned int GetBlockSize(void *ptr) = 0;

    virtual void *GetContainerId() const = 0;
};

class XAllocator
{
    typedef void (*AllocFailureFunction)(const char *, unsigned int, unsigned int, unsigned int, void *);
    typedef bool (*MemLogFilterFunction)(MemCategoryID, unsigned int, void *);
public:
    /// The allocator's state (heaps, categories, container and small block allocators); defined in
    /// xallocator.cpp, so that this header does not need the small block allocator's header.
    class Internal;

private:
    XAllocator::Internal *mImpl;

public:
    XAllocator();

    virtual ~XAllocator();

    MemCategoryID AddCategory(tCategorySetup *category_setup);

    MemCategoryID GetCategoryID(const char *name);

    unsigned int GetNumCategories() const;

    const tCategoryInfo *GetCategoryInfo(MemCategoryID catID) const;

    unsigned int GetNumHeaps() const;

    const tHeapInfo *GetHeapInfo(unsigned int heapID) const;

    const char *GetHeapName(unsigned int heapID) const;

    unsigned int GetHeapSize(unsigned int heapID) const;

    unsigned int GetHeapSizeAlloced(unsigned int heapID) const;

    void SetMemLog(IMemLog *memLog);

    const IMemLog *GetMemLog();

    rw::IResourceAllocator &GetDefaultResourceAllocator();

    rw::IResourceAllocator &GetResourceAllocator(MemCategoryID catID);

    Allocator &GetDefaultCoreAllocator();

    Allocator &GetCoreAllocator(MemCategoryID catID);

    void SetAsDefaultAllocator();

    void UnsetAsDefaultAllocator();

    Allocator *AcquireContainerAllocator();

    void ReleaseContainerAllocator();

    Allocator *AcquireSmallContainerAllocator();

    void ReleaseSmallContainerAllocator();

    Allocator *AcquireLargeContainerAllocator();

    void ReleaseLargeContainerAllocator();

    unsigned int GetContainerSize() const;

    XVectorAllocator &GetVectorAllocator(MemCategoryID catID);

    unsigned int GetTotalAllocs() const;

    unsigned int GetTotalBytesAllocated() const;

    unsigned int GetSmallBlockAllocs() const;

    unsigned int GetSmallBlockHighWater() const;

    unsigned int GetSmallBlockTotalSizeReserved() const;

    float GetSmallBlockFragmentation() const;

    unsigned int GetBinCount(const int bin) const;

    unsigned int GetSpillCount(const int bin) const;

    unsigned int GetMaxBinCount(const int bin) const;

    void SetAllocFailureFunction(void (*pAllocFailureFunction)(const char *, unsigned int, unsigned int, unsigned int, void *), void *pAllocFailureUser);

    void PrintHeapStats(bool bVerbose);

    void PrintCategoryStats(bool bVerbose);

    bool Validate(const void *ptr) const;

    bool ValidateHeap(eMemType memType);

    bool ValidateHeaps();

    MemCategoryID GetCategory(const void *ptr) const;

    void SetMemLogFilterFunction(bool (*pMemLogFilter)(MemCategoryID, unsigned int, void *), void *pContent);
};

} // namespace xcore

unsigned int &GetThreadAllocsRef();

unsigned int &GetThreadBytesAllocatedRef();

#endif // XCORE_IMPL_XALLOCATOR_H
