// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PPMalloc's EA::Allocator::NonLocalAllocator: a heap for memory the CPU should not touch (its
/// bookkeeping, a Node per block, lives in local memory from callbacks).
///
/// The library shipped without debug info, so this file was rebuilt from the binary. The class is
/// the Skate 1 PDB's (the generator had put it in xcore/dev/source/nonlocalallocator.h); the static
/// constants carry their values in the class (the code uses them as immediates; their storage is
/// in EANonLocalAllocator.cpp, .rdata 0x8226814C-0x82268160). Inline bodies follow the PPMalloc
/// 1.23.04 reference as far as the binary's copies (emitted at the start of EANonLocalAllocator.cpp,
/// the virtual ones after its destructor) match.

#ifndef PPMALLOC_EANONLOCALALLOCATOR_H
#define PPMALLOC_EANONLOCALALLOCATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>

#include "ppmalloc/internal/mutex.h"

namespace EA {
namespace Allocator {

/// PPMalloc's non-local allocator: a general heap whose bookkeeping (a Node per block, found
/// through a hash table) lives in local memory from callbacks, apart from the memory it manages,
/// which may be memory the CPU cannot easily access.
class NonLocalAllocator
{
public:
    enum AllocationFlags
    {
        kAllocationFlagNone = 0,
        kAllocationFlagLow = 0,
        kAllocationFlagHigh = 1,
        kAllocationFlagPerm = 1,
        kAllocationFlagEndFit = 2,
        kAllocationFlagBestFit = 4,
        kAllocationFlagContig = 8,
    };

    typedef unsigned int size_type;
    typedef int ssize_type;
    /// The record of one block of managed memory: its place in address order (mem list) and,
    /// when free, in a free list.
    struct Node
    {
        char *mpBlock;
        unsigned int mnBlockSize;
        char *mpData;
        NonLocalAllocator::Node *mpMemPrev;
        NonLocalAllocator::Node *mpMemNext;
        NonLocalAllocator::Node *mpListPrev;
        NonLocalAllocator::Node *mpListNext;
        char *mpDebugData;

        unsigned int IsInUse() const;

        void SetIsInUse(bool);

        unsigned int GetSize() const;

        void SetSize(unsigned int);

        unsigned int GetUserSize() const;

        NonLocalAllocator::Node *CoalesceWithNext(NonLocalAllocator::Node *);

        void InsertIntoMemList(NonLocalAllocator::Node *);

        void SplitNext(unsigned int, NonLocalAllocator::Node *);

        void SplitPrev(unsigned int, NonLocalAllocator::Node *);

        void RemoveFromFreeList();

        void InsertIntoFreeList(NonLocalAllocator::Node *);
    };

    /// A block of core (managed) memory added to the heap, with the function that frees it.
    struct CoreBlock : public NonLocalAllocator::Node
    {
        unsigned int (*mpCoreFreeFunction)(NonLocalAllocator *, void *, unsigned int, void *);
        void *mpCoreFreeFunctionContext;
    };

    typedef unsigned int (*CoreFreeFunction)(NonLocalAllocator *, void *, unsigned int, void *);
    typedef void *(*LocalAllocationFunction)(NonLocalAllocator *, unsigned int, void *);
    typedef unsigned int (*LocalFreeFunction)(NonLocalAllocator *, void *, unsigned int, void *);
    typedef bool (*MallocFailureFunction)(NonLocalAllocator *, unsigned int, unsigned int, void *);
    typedef void *(*MemcpyFunction)(void *, const void *, unsigned int);
    typedef void *(*MemsetFunction)(void *, int, unsigned int);
    typedef bool (*MemoryFillCheckFunction)(const unsigned char *, unsigned int, unsigned char);
    /// What an assertion failure callback gets.
    struct AssertionFailureInfo
    {
        const NonLocalAllocator *mpAllocator;
        const char *mpExpression;
        int mnErrorId;
        const char *mpDescription;
        const void *mpData;
        const void *mpExtra;
    };

    typedef void (*AssertionFailureInfoFunction)(NonLocalAllocator::AssertionFailureInfo *, void *);
    enum Option
    {
        kOptionNone = 0,
        kOptionEnableThreadSafety = 1,
        kOptionEnableHighAllocation = 2,
        kOptionMaxMallocFailureCount = 3,
        kOptionEnableDebugReads = 4,
        kOptionEnableDebugWrites = 5,
        kOptionEnableMetrics = 6,
        kOptionMinSplitSize = 7,
    };

    enum HeapValidationLevel
    {
        kHeapValidationLevelNone = 0,
        kHeapValidationLevelBasic = 1,
        kHeapValidationLevelDetail = 2,
        kHeapValidationLevelFull = 3,
    };

    typedef void (*TraceFunction)(const char *, void *);
    enum AddressType
    {
        kAddressTypeOwned = -1,
        kAddressTypeAllocated = 0,
        kAddressTypeSpecific = 1,
    };

    enum BlockType
    {
        kBlockTypeNone = 0,
        kBlockTypeInvalid = 1,
        kBlockTypeAllocated = 2,
        kBlockTypeFree = 4,
        kBlockTypeCore = 8,
        kBlockTypeInternal = 16,
        kBlockTypeAll = 31,
    };

    /// Heap reports (ReportHeap/ReportBegin/ReportNext): one BlockInfo per block, and the
    /// iteration state.
    struct BlockInfo
    {
        const char *mpCore;
        const char *mpNode;
        unsigned int mnSize;
        void *mpData;
        unsigned int mnDataSize;
        char mBlockType;
    };

    struct ReportContext
    {
        int mnBlockTypeFlags;
        NonLocalAllocator::CoreBlock *mpCurrentCoreBlock;
        NonLocalAllocator::Node *mpCurrentNode;
        NonLocalAllocator::BlockInfo mBlockInfo;
    };

    typedef bool (*HeapReportFunction)(const NonLocalAllocator::BlockInfo *, void *);
    enum DebugDataId
    {
        kDebugDataIdNone = 0,
        kDebugDataIdAllocator = 1,
        kDebugDataIdSize = 2,
        kDebugDataIdFlags = 3,
        kDebugDataIdAlignment = 4,
        kDebugDataIdName = 5,
        kDebugDataIdPlace = 6,
        kDebugDataIdCallStack = 7,
        kDebugDataIdChecksum = 8,
        kDebugDataIdAllocationCount = 9,
        kDebugDataIdAllocationTime = 10,
        kDebugDataIdGuard = 11,
        kDebugDataIdOverhead = 12,
        kDebugDataIdGroup = 13,
        kDebugDataIdInternalCount = 14,
        kDebugDataIdUser = 1000,
    };

    /// Debug data records attached to blocks (DebugDataId) and their parts.
    struct FileLineInfo
    {
        const char *mpFile;
        int mnLine;
    };

    struct AlignmentInfo
    {
        unsigned int mnAlignment;
        unsigned int mnAlignmentOffset;
    };

    typedef unsigned short DebugDataIdType;
    typedef unsigned short DebugDataLengthType;
    enum DebugRecordConstants
    {
        kDebugBlockSizeSize = 2,
        kDebugRecordSizeSize = 2,
        kDebugRecordIdSize = 2,
        kDebugRecordOverheadSize = 4,
    };

    enum HookType
    {
        kHookTypeMalloc = 0,
        kHookTypeFree = 1,
        kHookTypeCoreAlloc = 2,
        kHookTypeCoreFree = 3,
    };

    enum HookSubType
    {
        kHookSubTypeNone = 0,
        kHookSubTypeMalloc = 1,
        kHookSubTypeCalloc = 2,
        kHookSubTypeRealloc = 3,
        kHookSubTypeMallocAligned = 4,
        kHookSubTypeMallocMultiple1 = 5,
        kHookSubTypeMallocMultiple2 = 6,
    };

    /// What the allocation hook function gets, on entry and exit of each operation.
    struct HookInfo
    {
        NonLocalAllocator *mpAllocator;
        bool mbEntry;
        NonLocalAllocator::HookType mHookType;
        NonLocalAllocator::HookSubType mHookSubType;
        unsigned int mnSizeInputTotal;
        const void *mpDataInput;
        unsigned int mnCountInput;
        unsigned int mnSizeInput;
        const unsigned int *mpSizeInputArray;
        unsigned int mnAlignmentInput;
        int mnAllocationFlags;
        void *mpDataOutput;
        void **mpArrayOutput;
        unsigned int mnSizeOutput;
    };

    typedef void (*HookFunction)(const NonLocalAllocator::HookInfo *, void *);
    /// Allocation counts and volumes, per MetricType.
    struct Metrics
    {
        unsigned __int64 mnAllocationCount;
        unsigned __int64 mnAllocationCountHistorical;
        unsigned __int64 mnAllocationCountMax;
        unsigned __int64 mnAllocationVolume;
        unsigned __int64 mnAllocationVolumeHistorical;
        unsigned __int64 mnAllocationVolumeMax;
        unsigned __int64 mnFreeCountHistorical;
        unsigned __int64 mnFreeVolumeHistorical;
    };

    enum MetricType
    {
        kMetricTypeAll = 0,
        kMetricTypeSystem = 1,
        kMetricTypeDebug = 2,
        kMetricTypeUser = 3,
        kMetricTypeCount = 4,
    };

    /// The hash table from block addresses to their Nodes, in local memory.
    class HashTable
    {
    public:
        NonLocalAllocator::Node **mpBucketArray;
        unsigned int mnBucketCount;
        unsigned int mnBucketCountMin;
        unsigned int mnElementCount;
        NonLocalAllocator *mpNonLocalAllocator;
        void *(*mpAllocationFunction)(NonLocalAllocator *, unsigned int, void *);
        unsigned int (*mpFreeFunction)(NonLocalAllocator *, void *, unsigned int, void *);
        void *mpFunctionContext;
        bool mbReHashing;

        HashTable();

        ~HashTable();

        unsigned int Hash(const void *) const;

        void Insert(NonLocalAllocator::Node *);

        NonLocalAllocator::Node *Find(const void *) const;

        bool Remove(NonLocalAllocator::Node *);

        NonLocalAllocator::Node *Remove(const void *);

        void Clear(bool);

        bool ReHash(unsigned int);

        void SetAllocationFunction(NonLocalAllocator *, void *(*)(NonLocalAllocator *, unsigned int, void *), unsigned int (*)(NonLocalAllocator *, void *, unsigned int, void *), void *);
    };

    /// The debug data to attach to the next allocation.
    struct DebugDataInfoShared
    {
        unsigned int mnRecordSize;
        unsigned int mnRecordDataSize;
    };

    struct DebugDataInfo
    {
        NonLocalAllocator::DebugDataInfoShared mShared[14];
        unsigned int mnSeparateUsage;
        unsigned int mnUserSize;
        int mnAllocationFlags;
        unsigned int mnAlignment;
        unsigned int mnAlignmentOffset;
        NonLocalAllocator::FileLineInfo mFileLineInfo;
        unsigned int mnGuardFillSize;
        void *mpReturnAddressArray[24];
        unsigned int mnNextDebugDataFlags;
        const char *mpNextAllocationName;
        const char *mpNextAllocationFile;
        int mnNextAllocationLine;
    };

    static const unsigned int kMinAllocSize = 16;
    static const unsigned int kMaxAllocSize = 0xFFFFFFEF;
    static const unsigned int kMinAlignment = 16;
protected:
    static const unsigned int kSizeTypeSize = 4;
    static const unsigned int kMinAlignmentMask = 15;
    static const unsigned int kBinCount = 8;
    bool mbInitialized;
    bool mbEnableDebugReads;
    bool mbEnableDebugWrites;
    NonLocalAllocator::CoreBlock mHeadCoreBlock;
    NonLocalAllocator::CoreBlock mCoreBlockFirst;
    NonLocalAllocator::HashTable mHashTable;
    NonLocalAllocator::Node mFreeListArray[8];
    unsigned int mMinSplitSize;
    void *(*mpMemcpyFunction)(void *, const void *, unsigned int);
    void *(*mpMemsetFunction)(void *, int, unsigned int);
    bool (*mpMemoryFillCheckFunction)(const unsigned char *, unsigned int, unsigned char);
    void *(*mpLocalAllocationFunction)(NonLocalAllocator *, unsigned int, void *);
    unsigned int (*mpLocalFreeFunction)(NonLocalAllocator *, void *, unsigned int, void *);
    void *mpLocalAllocationContext;
    void *(*mpLocalDebugAllocationFunction)(NonLocalAllocator *, unsigned int, void *);
    unsigned int (*mpLocalDebugFreeFunction)(NonLocalAllocator *, void *, unsigned int, void *);
    void *mpLocalDebugAllocationContext;
    bool (*mpMallocFailureFunction)(NonLocalAllocator *, unsigned int, unsigned int, void *);
    void *mpMallocFailureFunctionContext;
    unsigned int mnMaxMallocFailureCount;
    void (*mpAssertionFailureFunction)(NonLocalAllocator::AssertionFailureInfo *, void *);
    void *mpAssertionFailureFunctionContext;
    void (*mpTraceFunction)(const char *, void *);
    void *mpTraceFunctionContext;
    unsigned char mcTraceFieldDelimiter;
    unsigned char mcTraceRecordDelimiter;
    bool mbHeapValidationActive;
    NonLocalAllocator::HeapValidationLevel mAutoHeapValidationLevel;
    unsigned int mnAutoHeapValidationFrequency;
    unsigned int mnAutoHeapValidationEventCount;
    void *mpMutex;
    unsigned __int64 mpMutexData[4];
    NonLocalAllocator::DebugDataInfo mDebugDataInfo;
    unsigned int mnDebugDataFlags;
    int mnCurrentGroupId;
    float mfGuardSizeRatio;
    unsigned int mnMinGuardSize;
    unsigned int mnMaxGuardSize;
    unsigned char mnFillFree;
    unsigned char mnFillDelayedFree;
    unsigned char mnFillNew;
    unsigned char mnFillGuard;
    unsigned char mnFillUnusedCore;
    void (*mpHookFunction)(const NonLocalAllocator::HookInfo *, void *);
    void *mpHookFunctionContext;
    bool mbMetricsEnabled;
    unsigned __int64 mnAllocationCountHistorical;
    NonLocalAllocator::Metrics mAllocationMetrics[4];

public:
    NonLocalAllocator(void *(*)(NonLocalAllocator *, unsigned int, void *), unsigned int (*)(NonLocalAllocator *, void *, unsigned int, void *), void *, void *, unsigned int, unsigned int (*)(NonLocalAllocator *, void *, unsigned int, void *), void *);

    NonLocalAllocator();

    virtual ~NonLocalAllocator();

    virtual bool Init(void *(*)(NonLocalAllocator *, unsigned int, void *), unsigned int (*)(NonLocalAllocator *, void *, unsigned int, void *), void *, void *, unsigned int, unsigned int (*)(NonLocalAllocator *, void *, unsigned int, void *), void *);

    virtual bool Shutdown();

    virtual void SetLocalAllocationFunction(void *(*)(NonLocalAllocator *, unsigned int, void *), unsigned int (*)(NonLocalAllocator *, void *, unsigned int, void *), void *);

    virtual void SetLocalDebugAllocationFunction(void *(*)(NonLocalAllocator *, unsigned int, void *), unsigned int (*)(NonLocalAllocator *, void *, unsigned int, void *), void *);

    virtual bool AddCore(void *, unsigned int, unsigned int (*)(NonLocalAllocator *, void *, unsigned int, void *), void *);

    virtual bool ExtendCore(void *, unsigned int);

    virtual void *Malloc(unsigned int, int);

    virtual void *MallocDebug(unsigned int, int, unsigned int, const char *, const char *, int);

    virtual void *MallocAligned(unsigned int, unsigned int, unsigned int, int);

    virtual void *MallocAlignedDebug(unsigned int, unsigned int, unsigned int, int, unsigned int, const char *, const char *, int);

    // The result is an array parameter (the mangled names have it).
    virtual void **MallocMultiple(unsigned int, const unsigned int *, const unsigned int *, const unsigned int *, void *[], int);

    virtual void **MallocMultipleDebug(unsigned int, const unsigned int *, const unsigned int *, const unsigned int *, void *[], int, unsigned int, const char *, const char *, int);

    virtual void *Realloc(void *, unsigned int, int);

    virtual void *ReallocDebug(void *, unsigned int, int, unsigned int, const char *, const char *, int);

    virtual void *ReallocAligned(void *, unsigned int, unsigned int, unsigned int, int);

    virtual void *ReallocAlignedDebug(void *, unsigned int, unsigned int, unsigned int, int, unsigned int, const char *, const char *, int);

    virtual void Free(void *);

    virtual void SetMallocFailureFunction(bool (*)(NonLocalAllocator *, unsigned int, unsigned int, void *), void *);

    virtual void SetMemcpyFunction(void *(*)(void *, const void *, unsigned int));

    virtual void SetMemsetFunction(void *(*)(void *, int, unsigned int));

    virtual void SetMemoryFillCheckFunction(bool (*)(const unsigned char *, unsigned int, unsigned char));

    virtual void SetAssertionFailureFunction(void (*)(NonLocalAllocator::AssertionFailureInfo *, void *), void *);

    virtual void AssertionFailure(const char *, int, const char *, const void *, const void *) const;

    virtual void Lock(bool);

    virtual void SetOption(int, int);

    virtual int GetOption(int) const;

    virtual unsigned int GetUsableSize(const void *) const;

    virtual unsigned int GetLargestFreeBlock();

    virtual bool ValidateHeap(NonLocalAllocator::HeapValidationLevel);

    virtual void SetAutoHeapValidation(NonLocalAllocator::HeapValidationLevel, unsigned int);

    virtual void SetTraceFunction(void (*)(const char *, void *), void *);

    virtual void TraceAllocatedMemory(void (*)(const char *, void *), void *, int);

    virtual unsigned int DescribeData(const void *, char *, unsigned int);

    virtual const void *ValidateAddress(const void *, int) const;

    virtual bool ReportHeap(bool (*)(const NonLocalAllocator::BlockInfo *, void *), void *, int);

    virtual NonLocalAllocator::ReportContext *ReportBegin(NonLocalAllocator::ReportContext *, int);

    virtual const NonLocalAllocator::BlockInfo *ReportNext(NonLocalAllocator::ReportContext *, int);

    virtual void ReportEnd(NonLocalAllocator::ReportContext *);

    virtual unsigned int GetDefaultDebugDataFlags() const;

    virtual void SetDefaultDebugDataFlags(unsigned int);

    virtual void SetDefaultDebugDataFlag(unsigned int);

protected:
    bool SetGuardSize(const NonLocalAllocator::Node *, unsigned int, void *, bool);

public:
    virtual void SetGuardSize(float, unsigned int, unsigned int);

    virtual int GetCurrentGroupId() const;

    virtual int SetCurrentGroupId(int);

protected:
    unsigned int GetDebugDataLength(const NonLocalAllocator::Node *, void **) const;

public:
    virtual unsigned int GetDebugDataLength(const void *, void **) const;

protected:
    static void *GetDebugData(const NonLocalAllocator::Node *, unsigned short, void *, unsigned int, unsigned int *);

public:
    virtual void *GetDebugData(const void *, unsigned short, void *, unsigned int, unsigned int * = NULL) const;

protected:
    static void *SetDebugData(NonLocalAllocator::Node *, unsigned short, const void *, unsigned int);

public:
    virtual void *SetDebugData(void *, unsigned short, const void *, unsigned int);

    virtual bool GetMallocDebugInfo(const char *&, const char *&, int &);

    virtual void SetHookFunction(void (*)(const NonLocalAllocator::HookInfo *, void *), void *);

    virtual const NonLocalAllocator::Metrics *GetMetrics(NonLocalAllocator::MetricType);

protected:
    void Construct();

    NonLocalAllocator::Node *AllocateNode();

    void DeallocateNode(NonLocalAllocator::Node *);

    NonLocalAllocator::CoreBlock *AllocateCoreBlock();

    void DeallocateCoreBlock(NonLocalAllocator::CoreBlock *);

    NonLocalAllocator::Node *MallocNode(unsigned int, int);

    NonLocalAllocator::Node *MallocNodeAligned(unsigned int, unsigned int, unsigned int, int);

    void AddNodeToFreeList(NonLocalAllocator::Node *);

    NonLocalAllocator::Node *FindNodeInFreeList(const NonLocalAllocator::Node *);

    static unsigned int GetBinIndex(unsigned int);

    static void AssertionFailureFunctionDefault(NonLocalAllocator::AssertionFailureInfo *, void *);

    void DoFailureNotification(const NonLocalAllocator::Node *, const char *, int) const;

    NonLocalAllocator::CoreBlock *FindCoreBlockForAddress(const void *) const;

    unsigned int DescribeNode(const NonLocalAllocator::Node *, char *, unsigned int, bool) const;

    void GetBlockInfoForCoreBlock(const NonLocalAllocator::CoreBlock *, NonLocalAllocator::BlockInfo *) const;

    void GetBlockInfoForNode(const NonLocalAllocator::Node *, NonLocalAllocator::BlockInfo *, const void *) const;

    static unsigned int NodeMatchesBlockType(const NonLocalAllocator::Node *, int);

    void GetDebugInfoForAllocation(NonLocalAllocator::DebugDataInfo &, unsigned int, int, unsigned int, unsigned int);

    bool SetDebugInfoForAllocation(const NonLocalAllocator::DebugDataInfo &, NonLocalAllocator::Node *);

    void AttachDebugDataToNode(const NonLocalAllocator::DebugDataInfo &, NonLocalAllocator::Node *);

    unsigned int GetGuardSizeForBlock(unsigned int);

    static unsigned int GetGuardSize(const NonLocalAllocator::Node *);

    void WriteGuardFill(const NonLocalAllocator::Node *, unsigned int);

    bool VerifyGuardFill(const NonLocalAllocator::Node *) const;

    bool VerifyFreeFill(const NonLocalAllocator::Node *) const;

    static unsigned int GetDebugDataRecordLength(unsigned int);

    void CollectMetrics(const NonLocalAllocator::Node *, bool);
};

/// Node::mnBlockSize: block sizes are multiples of kMinAlignment, so bit 0 flags a block in use.
enum { kNodeInUseBit = 1 };

///////////////////////////////////////////////////////////////////////////////
// Inlines
///////////////////////////////////////////////////////////////////////////////

/**
  \brief Returns the debug data flags new allocations get.
  \return  The flags (bits by DebugDataId).
*/
// 0x830DBDA0
inline unsigned int NonLocalAllocator::GetDefaultDebugDataFlags() const
{
    return mnDebugDataFlags;
}

/**
  \brief Sets the debug data flags new allocations get.
  \param flags  The flags (bits by DebugDataId).
*/
// 0x830DBDA8
inline void NonLocalAllocator::SetDefaultDebugDataFlags(unsigned int flags)
{
    mnDebugDataFlags = flags;
}

/**
  \brief Adds one debug record to those new allocations get.
  \param debugDataFlag  The DebugDataId.
*/
// 0x830DBDB0
inline void NonLocalAllocator::SetDefaultDebugDataFlag(unsigned int debugDataFlag)
{
    mnDebugDataFlags = mnDebugDataFlags | (1 << debugDataFlag);
}

/**
  \brief Returns the size a debug record takes for some data: the data plus id and length, or
         nothing for no data.
  \param nDebugDataLength  The data size.
  \return                  The record size, or 0.
*/
// 0x830CB3D0
inline unsigned int NonLocalAllocator::GetDebugDataRecordLength(unsigned int nDebugDataLength)
{
    return (nDebugDataLength > 0) ? (nDebugDataLength + kDebugRecordOverheadSize) : 0;
}

/**
  \brief Returns the group id new allocations are tagged with (kDebugDataIdGroup).
  \return  The group id.
*/
// 0x830DBDC8
inline int NonLocalAllocator::GetCurrentGroupId() const
{
    return mnCurrentGroupId;
}

/**
  \brief Sets the group id new allocations are tagged with.
  \param nGroupId  The new group id.
  \return          The previous group id.
*/
// 0x830DBDD0
inline int NonLocalAllocator::SetCurrentGroupId(int nGroupId)
{
    const int nPreviousGroupId = mnCurrentGroupId;
    mnCurrentGroupId = nGroupId;
    return nPreviousGroupId;
}

/**
  \brief Locks or unlocks the allocator's mutex, if thread safety is on.
  \param bEnable  true to lock, false to unlock.
*/
// 0x830DBDE0
inline void NonLocalAllocator::Lock(bool bEnable)
{
    if(mpMutex)
    {
        if(bEnable)
            PPMMutexLock(mpMutex);
        else
            PPMMutexUnlock(mpMutex);
    }
}

/**
  \brief Tells whether the block is in use.
  \return  Non-zero if it is.
*/
// 0x830CB3E8
inline unsigned int NonLocalAllocator::Node::IsInUse() const
{
    return (mnBlockSize & kNodeInUseBit);
}

/**
  \brief Flags the block in use or free.
  \param bInUse  true for in use.
*/
// 0x830CB3F8
inline void NonLocalAllocator::Node::SetIsInUse(bool bInUse)
{
    if(bInUse)
        mnBlockSize |= kNodeInUseBit;
    else
        mnBlockSize &= ~kNodeInUseBit;
}

/**
  \brief Returns the block size.
  \return  The size.
*/
// 0x830CB420
inline unsigned int NonLocalAllocator::Node::GetSize() const
{
    return (mnBlockSize & ~kNodeInUseBit);
}

/**
  \brief Sets the block size, keeping the in-use flag.
  \param size  The size.
*/
// 0x830CB430
inline void NonLocalAllocator::Node::SetSize(unsigned int size)
{
    mnBlockSize = ((size & ~kNodeInUseBit) | (mnBlockSize & kNodeInUseBit));
}

/**
  \brief Returns the size from the user data to the block's end.
  \return  The size.
*/
// 0x830CB440
inline unsigned int NonLocalAllocator::Node::GetUserSize() const
{
    return (mnBlockSize & ~kNodeInUseBit) - (unsigned int)(mpData - mpBlock);
}

/**
  \brief Links the node into the address-ordered list after another.
  \param pMemPrev  The node before it.
*/
// 0x830CB460
inline void NonLocalAllocator::Node::InsertIntoMemList(Node *pMemPrev)
{
    mpMemPrev = pMemPrev;
    mpMemNext = pMemPrev->mpMemNext;
    pMemPrev->mpMemNext = this;
    mpMemNext->mpMemPrev = this;
}

/**
  \brief Unlinks the node from its free list (or the core block list).
*/
// 0x830CB480
inline void NonLocalAllocator::Node::RemoveFromFreeList()
{
    mpListPrev->mpListNext = mpListNext;
    mpListNext->mpListPrev = mpListPrev;
    mpListPrev = NULL;
    mpListNext = NULL;
}

/**
  \brief Links the node into a free list (or the core block list) after another.
  \param pListPrev  The node before it.
*/
// 0x830CB4A8
inline void NonLocalAllocator::Node::InsertIntoFreeList(Node *pListPrev)
{
    mpListPrev = pListPrev;
    mpListNext = pListPrev->mpListNext;
    pListPrev->mpListNext = this;
    mpListNext->mpListPrev = this;
}

/**
  \brief Returns the bucket of a user address: the address in kMinAlignment units, modulo the
         bucket count.
  \param pData  The address.
  \return       The bucket index.
*/
// 0x830CB4C8
inline unsigned int NonLocalAllocator::HashTable::Hash(const void *pData) const
{
    return (unsigned int)(((size_t)pData / kMinAlignment) % mnBucketCount);
}

/**
  \brief Allocates a Node from local memory (not checked for NULL: it must succeed).
  \return  The node.
*/
// 0x830CB4E8
inline NonLocalAllocator::Node *NonLocalAllocator::AllocateNode()
{
    Node *const pNode = (Node *)mpLocalAllocationFunction(this, sizeof(Node), mpLocalAllocationContext);
    return pNode;
}

/**
  \brief Frees a Node to local memory.
  \param pNode  The node.
*/
// 0x830CB500
inline void NonLocalAllocator::DeallocateNode(Node *pNode)
{
    mpLocalFreeFunction(this, pNode, sizeof(Node), mpLocalAllocationContext);
}

/**
  \brief Allocates a CoreBlock from local memory (not checked for NULL: it must succeed).
  \return  The core block.
*/
// 0x830CB518
inline NonLocalAllocator::CoreBlock *NonLocalAllocator::AllocateCoreBlock()
{
    CoreBlock *const pCoreBlock = (CoreBlock *)mpLocalAllocationFunction(this, sizeof(CoreBlock), mpLocalAllocationContext);
    return pCoreBlock;
}

/**
  \brief Frees a CoreBlock to local memory.
  \param pCoreBlock  The core block.
*/
// 0x830CB530
inline void NonLocalAllocator::DeallocateCoreBlock(CoreBlock *pCoreBlock)
{
    mpLocalFreeFunction(this, pCoreBlock, sizeof(CoreBlock), mpLocalAllocationContext);
}

} // namespace Allocator
} // namespace EA

#endif // PPMALLOC_EANONLOCALALLOCATOR_H
