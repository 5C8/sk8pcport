// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PPMalloc's general purpose heap, EA::Allocator::GeneralAllocator, and its small inline helpers
/// (chunk headers, bins, bin bitmap).
///
/// The library shipped without debug info, so the inline bodies were rebuilt from the binary
/// (names follow the PPMalloc 1.23.04 reference where this version matches). The class itself is
/// laid out as the Skate 1 PDB has it (the generator had put it in xcore/impl/dynamicsoa.h).
/// This build keeps each chunk's prior-size field intact (the reference's
/// PPM_DEBUG_PRESERVE_PRIOR): a chunk's size covers its whole data, and its usable size is its
/// chunk size.

#ifndef PPMALLOC_EAGENERALALLOCATOR_H
#define PPMALLOC_EAGENERALALLOCATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>

#include "ppmalloc/internal/shared.h"
#include "ppmalloc/internal/mutex.h"
#include <assert.h>

/// PPM_ASSERT(pAllocator, expression, id, pDescription, pData, pExtra): on failure, calls the
/// allocator's AssertionFailure (its assertion failure function), or the CRT assert when
/// pAllocator is NULL. The library's build has the asserts on (the binary calls _wassert with
/// "!\"expression\"").
#ifndef PPM_ASSERT
    #define PPM_ASSERT(pAllocator, expression, id, pDescription, pData, pExtra) \
        do { \
            (void)((expression) || (pAllocator ? pAllocator->AssertionFailure(#expression, id, pDescription, pData, pExtra) : assert(!#expression), 0)); \
        } while (0)
#endif

namespace EA {
namespace Allocator {

/// PPMalloc's general purpose heap (a dlmalloc-style allocator: fast bins, sorted bins, a top
/// chunk, core blocks it gets from the system or the user); xcore's IHeaps (cCHeap) are built
/// on it.
class GeneralAllocator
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
        kAllocationFlagMMap = 8,
        kAllocationFlagReserved = -16777216,
        kAllocationFlagRetry = 1073741824,
        kAllocationFlagInternal = -2147483648,
    };

    enum Alignment
    {
        kAlignmentMin = 8,
        kAlignmentMax = 65536,
        kAlignmentOffsetMin = 8,
        kAlignmentOffsetMax = 65536,
    };

    typedef unsigned int (*CoreFreeFunction)(GeneralAllocator *, void *, unsigned int, void *);
    typedef bool (*MallocFailureFunction)(GeneralAllocator *, unsigned int, unsigned int, void *);
    struct AssertionFailureInfo
    {
        const GeneralAllocator *mpGeneralAllocator;
        const char *mpExpression;
        int mnErrorId;
        const char *mpDescription;
        const void *mpData;
        const void *mpExtra;
    };

    typedef void (*AssertionFailureInfoFunction)(GeneralAllocator::AssertionFailureInfo *, void *);
    typedef void (*AssertionFailureFunction)(const char *, void *);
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

    struct HookInfo
    {
        GeneralAllocator *mpGeneralAllocator;
        bool mbEntry;
        GeneralAllocator::HookType mHookType;
        GeneralAllocator::HookSubType mHookSubType;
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

    typedef void (*HookFunction)(const GeneralAllocator::HookInfo *, void *);
    enum Option
    {
        kOptionNone = 0,
        kOptionEnableThreadSafety = 1,
        kOptionEnableHighAllocation = 2,
        kOptionEnableSystemAlloc = 3,
        kOptionNewCoreSize = 4,
        kOptionCoreIncrementSize = 5,
        kOptionMaxFastBinRequestSize = 6,
        kOptionTrimThreshold = 7,
        kOptionTopPad = 8,
        kOptionMMapThreshold = 9,
        kOptionMMapMaxAllowed = 10,
        kOptionMMapTopDown = 11,
        kOptionTraceInternalMemory = 12,
        kOptionMaxMallocFailureCount = 13,
    };

    typedef void (*InitCallbackFunction)(GeneralAllocator *, bool, void *);
    struct InitCallbackNode
    {
        void (*mpInitCallbackFunction)(GeneralAllocator *, bool, void *);
        void *mpContext;
        GeneralAllocator::InitCallbackNode *mpNext;
    };

    typedef void (*TraceFunction)(const char *, void *);
    enum HeapValidationLevel
    {
        kHeapValidationLevelNone = 0,
        kHeapValidationLevelBasic = 1,
        kHeapValidationLevelDetail = 2,
        kHeapValidationLevelFull = 3,
    };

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

    struct BlockInfo
    {
        const void *mpCore;
        const void *mpBlock;
        unsigned int mnBlockSize;
        void *mpData;
        unsigned int mnDataSize;
        char mBlockType;
        bool mbMemoryMapped;
    };

    struct SnapshotImage
    {
        unsigned __int64 mData[32];
    };

    typedef bool (*HeapReportFunction)(const GeneralAllocator::BlockInfo *, void *);
    typedef unsigned int size_type;
    struct Chunk
    {
        unsigned int mnPriorSize;
        unsigned int mnSize;
        GeneralAllocator::Chunk *mpPrevChunk;
        GeneralAllocator::Chunk *mpNextChunk;
    };

    struct CoreBlock
    {
        char *mpCore;
        unsigned int mnSize;
        unsigned int mnReservedSize;
        bool mbMMappedMemory;
        bool mbShouldFree;
        bool mbShouldFreeOnShutdown;
        bool mbShouldTrim;
        unsigned int (*mpCoreFreeFunction)(GeneralAllocator *, void *, unsigned int, void *);
        void *mpCoreFreeFunctionContext;
        GeneralAllocator::CoreBlock *mpPrevCoreBlock;
        GeneralAllocator::CoreBlock *mpNextCoreBlock;
    };

    struct Snapshot
    {
        enum
        {
            kSnapshotMagicNumber = 1397637456,
        };

        int mnMagicNumber;
        unsigned int mnSizeOfThis;
        int mnBlockTypeFlags;
        bool mbUserAllocated;
        bool mbReport;
        bool mbDynamic;
        GeneralAllocator::CoreBlock *mpCurrentCoreBlock;
        GeneralAllocator::Chunk *mpCurrentChunk;
        GeneralAllocator::Chunk *mpCurrentMChunk;
        unsigned int mnBlockInfoCount;
        unsigned int mnBlockInfoIndex;
        GeneralAllocator::BlockInfo mBlockInfo[1];

        Snapshot(unsigned int, int);
    };

    enum Constants
    {
        kSizeTypeSize = 4,
        kChunkInternalHeaderSize = 8,
        kFenceChunkSize = 8,
        kDoubleFenceChunkSize = 16,
        kDataPtrOffset = 8,
        kMinAlignment = 8,
        kMinAlignmentMask = 7,
        kMinChunkSize = 16,
        kMinAllocSize = 16,
        kMaxAllocSize = -17,
        kChunkListPointersSize = 8,
        kFastBinConsolidationThreshold = 65536,
        kFastBinDefaultMaxDataSize = 64,
        kFastBinMaxDataSize = 80,
        kFastBinChunkSizeMax = 88,
        kFastBinChunkSizeMin = 16,
        kFastBinChunkSizeIncrement = 8,
        kFastBinChunkSizeShift = 3,
        kFastBinIndexMin = 2,
        kFastBinCount = 10,
        kFlagFastBinChunksExist = 1,
        kBinCount = 128,
        kSmallBinCount = 64,
        kSmallBinSizeIncrement = 8,
        kLargeBinMinChunkSize = 512,
        kMinSortedBinChunkSize = 512,
        kBinBitmapShift = 5,
        kBitsPerBinBitmapWord = 32,
        kBinBitmapWordCount = 4,
        kDefaultTrimThreshold = 262144,
        kDefaultTopPad = 65536,
        kDefaultMMapThreshold = 131072,
        kDefaultMMapMaxCount = 65536,
        kDefaultMMapAsCoreSize = 1048576,
        kChunkFlagPrevInUse = 1,
        kChunkFlagMMapped = 2,
        kChunkFlagInternal = 4,
        kChunkFlagFastBin = -2147483648,
        kChunkFlagAll = -2147483641,
        kChunkSizeMask = 2147483640,
    };

    enum BinType
    {
        kBinTypeNone = 0,
        kBinTypeFast = 1,
        kBinTypeNormal = 2,
        kBinTypeTop = 3,
    };

    enum NotifyInitState
    {
        kNotifyInitStateInit = 0,
        kNotifyInitStateShutdown = 1,
    };

    /// Identifies the class to AsInterface (initialized in the class: AsInterface compares with
    /// the immediate value; EAGeneralAllocator.cpp defines the storage, .rdata 0x82268144).
    static const int kTypeId = 0x34AB224B;
protected:
    bool mbInitialized;
    unsigned int mnMaxFastBinChunkSize;
    GeneralAllocator::Chunk *mpFastBinArray[10];
    GeneralAllocator::Chunk *mpBinArray[256];
    unsigned int mBinBitmap[4];
    GeneralAllocator::Chunk *mpTopChunk;
    GeneralAllocator::Chunk *mpLastRemainderChunk;
    GeneralAllocator::CoreBlock mHeadCoreBlock;
    void *mpHighFence;
    bool mbHighFenceInternallyDisabled;
    bool mbSystemAllocEnabled;
    int mnCheckChunkReentrancyCount;
    unsigned char mcTraceFieldDelimiter;
    unsigned char mcTraceRecordDelimiter;
    GeneralAllocator::HeapValidationLevel mAutoHeapValidationLevel;
    unsigned int mnAutoHeapValidationFrequency;
    unsigned int mnAutoHeapValidationEventCount;
    bool mbHeapValidationActive;
    int mnMMapCount;
    unsigned int mnMMapMallocTotal;
    int mnMMapMaxAllowed;
    unsigned int mnMMapThreshold;
    bool mbMMapTopDown;
    GeneralAllocator::Chunk mHeadMMapChunk;
    void (*mpHookFunction)(const GeneralAllocator::HookInfo *, void *);
    void *mpHookFunctionContext;
    bool (*mpMallocFailureFunction)(GeneralAllocator *, unsigned int, unsigned int, void *);
    void *mpMallocFailureFunctionContext;
    unsigned int mnMaxMallocFailureCount;
    void (*mpAssertionFailureFunction)(GeneralAllocator::AssertionFailureInfo *, void *);
    void *mpAssertionFailureFunctionContext;
    void (*mpTraceFunction)(const char *, void *);
    void *mpTraceFunctionContext;
    unsigned int mnTrimThreshold;
    unsigned int mnTopPad;
    char *mpInitialTopChunk;
    unsigned int mnPageSize;
    unsigned int mnNewCoreSize;
    unsigned int mnCoreIncrementSize;
    bool mbTraceInternalMemory;
    void *mpMutex;
    unsigned __int64 mpMutexData[4];
    unsigned char mnFillFree;
    unsigned char mnFillDelayedFree;
    unsigned char mnFillNew;
    unsigned char mnFillGuard;
    unsigned char mnFillUnusedCore;
    const char *mpName;
    signed char mNotifyInitState;
    static volatile GeneralAllocator::InitCallbackNode *mpInitCallbackNode;

public:
    GeneralAllocator(void *, unsigned int, bool, bool, unsigned int (*)(GeneralAllocator *, void *, unsigned int, void *), void *);

    virtual ~GeneralAllocator();

    virtual bool Init(void *, unsigned int, bool, bool, unsigned int (*)(GeneralAllocator *, void *, unsigned int, void *), void *);

    virtual bool Shutdown();

    virtual void *AsInterface(int);

    virtual void *Malloc(unsigned int, int);

    virtual void *Calloc(unsigned int, unsigned int, int);

    virtual void *Realloc(void *, unsigned int, int);

    virtual void Free(void *);

    virtual void *MallocAligned(unsigned int, unsigned int, unsigned int, int);

    // Source order (vtable: the compiler puts the overloads together, last declared first);
    // the arrays are array parameters (the mangled names have them).
    virtual void **MallocMultiple(unsigned int, unsigned int, void *[], int);

    virtual void **MallocMultiple(unsigned int, const unsigned int[], void *[], int);

    virtual bool AddCore(void *, unsigned int, bool, bool, unsigned int (*)(GeneralAllocator *, void *, unsigned int, void *), void *);

    virtual unsigned int TrimCore(unsigned int);

    virtual void ClearCache();

    virtual void SetMallocFailureFunction(bool (*)(GeneralAllocator *, unsigned int, unsigned int, void *), void *);

    void SetAssertionFailureFunction(void (*)(const char *, void *), void *);

    void SetAssertionFailureFunction(void (*)(GeneralAllocator::AssertionFailureInfo *, void *), void *);

    void AssertionFailure(const char *, int, const char *, const void *, const void *) const;

    virtual void SetHookFunction(void (*)(const GeneralAllocator::HookInfo *, void *), void *);

    void Lock(bool);

    const char *GetName() const;

    void SetName(const char *);

    virtual void SetOption(int, int);

    static void SetInitCallback(GeneralAllocator::InitCallbackNode *, bool);

    virtual unsigned int GetUsableSize(const void *) const;

    virtual unsigned int GetBlockSize(const void *, bool) const;

    virtual unsigned int GetLargestFreeBlock(bool);

    virtual void SetTraceFunction(void (*)(const char *, void *), void *);

    virtual void SetTraceFieldDelimiters(unsigned char, unsigned char);

    virtual bool ValidateHeap(GeneralAllocator::HeapValidationLevel);

    virtual void SetAutoHeapValidation(GeneralAllocator::HeapValidationLevel, unsigned int);

    virtual void TraceAllocatedMemory(void (*)(const char *, void *), void *, void *, unsigned int, int);

    virtual unsigned int DescribeData(const void *, char *, unsigned int);

    virtual const void *ValidateAddress(const void *, int) const;

    virtual bool IsAddressHigh(const void *);

    virtual void *TakeSnapshot(int, bool, void *, unsigned int);

    virtual void FreeSnapshot(void *);

    virtual bool ReportHeap(bool (*)(const GeneralAllocator::BlockInfo *, void *), void *, int, bool, void *, unsigned int);

    virtual const void *ReportBegin(void *, int, bool, void *, unsigned int);

    virtual const GeneralAllocator::BlockInfo *ReportNext(const void *, int);

    virtual void ReportEnd(const void *);

protected:
    virtual void *MallocInternal(unsigned int, int);

    virtual void *CallocInternal(unsigned int, unsigned int, int);

    virtual void *ReallocInternal(void *, unsigned int, int);

    virtual void FreeInternal(void *);

    virtual void *MallocAlignedInternal(unsigned int, unsigned int, unsigned int, int);

    virtual void **MallocMultipleInternal(unsigned int, unsigned int, const unsigned int[], void *[], int);

    virtual GeneralAllocator::Chunk *ExtendCoreInternal(unsigned int);

    virtual GeneralAllocator::Chunk *AddCoreInternal(unsigned int);

    virtual bool FreeCore(GeneralAllocator::CoreBlock *, bool);

    virtual void *MMapMalloc(unsigned int);

    virtual void *MMapAllocInternal(unsigned int, unsigned int *);

    virtual void MMapFreeInternal(void *, unsigned int);

    virtual void ClearFastBins();

    static bool GetIsMinAligned(void *);

    static bool RequestIsWithinRange(unsigned int);

    bool GetCoreIsContiguous() const;

    void AdjustHighFence();

    void SetNewTopChunk(GeneralAllocator::Chunk *, bool);

    void AdjustTopChunk(GeneralAllocator::Chunk *, unsigned int);

    bool ChunkMatchesLowHigh(int, const GeneralAllocator::Chunk *, const unsigned int) const;

    static int ChunkMatchesBlockType(const GeneralAllocator::Chunk *, int);

    static void SetFencepostAfterChunk(const GeneralAllocator::Chunk *, unsigned int);

    static void AddDoubleFencepost(GeneralAllocator::Chunk *, int);

    static GeneralAllocator::Chunk *MakeChunkFromCore(void *, unsigned int, int);

    void GetBlockInfoForCoreBlock(const GeneralAllocator::CoreBlock *, GeneralAllocator::BlockInfo *) const;

    void GetBlockInfoForChunk(const GeneralAllocator::Chunk *, GeneralAllocator::BlockInfo *, const void *) const;

    static void *GetPostHeaderPtrFromChunkPtr(const GeneralAllocator::Chunk *);

    static void *GetDataPtrFromChunkPtr(const GeneralAllocator::Chunk *);

    static GeneralAllocator::Chunk *GetChunkPtrFromDataPtr(const void *);

    static unsigned int GetChunkSizeFromDataSize(unsigned int);

    static unsigned int GetChunkSizeFromDataSizeChecked(unsigned int);

    unsigned int GetMMapChunkSizeFromDataSize(unsigned int);

    static GeneralAllocator::Chunk *GetMMapChunkFromMMapListChunk(const GeneralAllocator::Chunk *);

    static int GetChunkIsInternal(const GeneralAllocator::Chunk *);

    static void SetChunkIsInternal(GeneralAllocator::Chunk *);

    static void ClearChunkIsInternal(GeneralAllocator::Chunk *);

    static int GetChunkIsFastBin(const GeneralAllocator::Chunk *);

    static void SetChunkIsFastBin(GeneralAllocator::Chunk *);

    static void ClearChunkIsFastBin(GeneralAllocator::Chunk *);

    static int GetChunkIsMMapped(const GeneralAllocator::Chunk *);

    static int GetPrevChunkIsInUse(const GeneralAllocator::Chunk *);

    static unsigned int GetChunkSize(const GeneralAllocator::Chunk *);

    static unsigned int GetUsableChunkSize(const GeneralAllocator::Chunk *);

    static GeneralAllocator::Chunk *GetNextChunk(const GeneralAllocator::Chunk *);

    static GeneralAllocator::Chunk *GetPrevChunk(const GeneralAllocator::Chunk *);

    static GeneralAllocator::Chunk *GetChunkAtOffset(const GeneralAllocator::Chunk *, int);

    static int GetChunkIsInUse(const GeneralAllocator::Chunk *);

    static void SetChunkIsInUse(GeneralAllocator::Chunk *);

    static void ClearChunkInUse(GeneralAllocator::Chunk *);

    static int GetChunkInUseOffset(const GeneralAllocator::Chunk *, int);

    static void SetChunkInUseOffset(GeneralAllocator::Chunk *, int);

    static void ClearChunkInUseOffset(GeneralAllocator::Chunk *, int);

    static void SetChunkSize(GeneralAllocator::Chunk *, unsigned int);

    static void SetChunkSizePreserveFlags(GeneralAllocator::Chunk *, unsigned int);

    static unsigned int GetNextChunkPrevSize(const GeneralAllocator::Chunk *, unsigned int);

    static void SetNextChunkPrevSize(GeneralAllocator::Chunk *, unsigned int);

    static void LinkChunk(GeneralAllocator::Chunk *, GeneralAllocator::Chunk *, GeneralAllocator::Chunk *);

    static void UnlinkChunk(const GeneralAllocator::Chunk *);

    GeneralAllocator::Chunk *FindPriorChunk(const GeneralAllocator::Chunk *) const;

    GeneralAllocator::Chunk *GetInitialTopChunk() const;

    GeneralAllocator::Chunk *FindAndSetNewTopChunk();

    bool GetChunkIsListHead(const GeneralAllocator::Chunk *) const;

    bool GetChunkIsFenceChunk(const GeneralAllocator::Chunk *) const;

    static GeneralAllocator::Chunk *GetFenceChunk(const GeneralAllocator::CoreBlock *);

    GeneralAllocator::BinType FindChunkBin(const GeneralAllocator::Chunk *) const;

    GeneralAllocator::Chunk *GetBin(int) const;

    GeneralAllocator::Chunk *GetUnsortedBin() const;

    static GeneralAllocator::Chunk *GetFirstChunkInBin(const GeneralAllocator::Chunk *);

    static GeneralAllocator::Chunk *GetLastChunkInBin(const GeneralAllocator::Chunk *);

    static GeneralAllocator::Chunk *GetNextBin(GeneralAllocator::Chunk *);

    static bool SizeIsWithinSmallBinRange(unsigned int);

    static int GetSmallBinIndexFromChunkSize(unsigned int);

    static int GetLargeBinIndexFromChunkSize(unsigned int);

    static int GetBinIndexFromChunkSize(unsigned int);

    static int GetBinBitmapWordFromBinIndex(int);

    static int GetBinBitmapBitFromBinIndex(int);

    void MarkBinBitmapBit(int);

    void UnmarkBinBitmapBit(int);

    int GetBinBitmapBit(int) const;

    static unsigned int GetFastBinIndexFromChunkSize(unsigned int);

    int GetFastBinChunksExist() const;

    void SetFastBinChunksExist(bool);

    unsigned int GetMaxFastBinChunkSize() const;

    void SetMaxFastBinDataSize(unsigned int);

    virtual void LinkCoreBlock(GeneralAllocator::CoreBlock *, GeneralAllocator::CoreBlock *);

    virtual void UnlinkCoreBlock(GeneralAllocator::CoreBlock *);

    virtual GeneralAllocator::CoreBlock *FindCoreBlockForAddress(const void *) const;

    virtual int CheckChunk(const GeneralAllocator::Chunk *);

    virtual int CheckFreeChunk(const GeneralAllocator::Chunk *);

    virtual int CheckUsedChunk(const GeneralAllocator::Chunk *);

    virtual int CheckRemallocedChunk(const GeneralAllocator::Chunk *, unsigned int);

    virtual int CheckMallocedChunk(const GeneralAllocator::Chunk *, unsigned int, bool, bool);

    virtual int CheckMMappedChunk(const GeneralAllocator::Chunk *);

    virtual int CheckState(GeneralAllocator::HeapValidationLevel);

    virtual unsigned int DescribeChunk(const GeneralAllocator::Chunk *, char *, unsigned int, bool) const;

    virtual DataPreviewType GetDataPreview(const void *, unsigned int, char *, wchar_t *, unsigned int) const;

    static void AssertionFailureFunctionDefault(GeneralAllocator::AssertionFailureInfo *, void *);
};

/// Makes pAllocator the library's default general allocator (gpEAGeneralAllocator) and, when it is
/// a GeneralAllocatorDebug, the default debug allocator (gpEAGeneralAllocatorDebug).
void SetGeneralAllocator(GeneralAllocator *pAllocator);

///////////////////////////////////////////////////////////////////////////////
// Inlines
//
// The bodies the binary has are in the order its bulk build emitted them; those it has no copy
// of (never used, or folded into an identical function) are marked "not in the binary" and
// follow the reference.
///////////////////////////////////////////////////////////////////////////////

/**
  \brief Returns the allocator's name (SetName).
  \return  The name, or NULL.
*/
// not in the binary
inline const char *GeneralAllocator::GetName() const
{
    return mpName;
}

/**
  \brief Names the allocator (for traces and reports); the string is not copied.
  \param pName  The name.
*/
// not in the binary
inline void GeneralAllocator::SetName(const char *pName)
{
    mpName = pName;
}

/**
  \brief Tells whether an address has the minimum chunk alignment.
  \param pAddress  The address.
  \return          true if pAddress is a multiple of kMinAlignment.
*/
// 0x830C7A08
inline bool GeneralAllocator::GetIsMinAligned(void *pAddress)
{
    return ((size_t)pAddress & kMinAlignmentMask) == 0;
}

/**
  \brief Tells whether a request size can be turned into a chunk size without overflow.
  \param nSize  The requested data size.
  \return       true if nSize is below -2 * kMinChunkSize (dlmalloc's REQUEST_OUT_OF_RANGE).
*/
// 0x830C7A18
inline bool GeneralAllocator::RequestIsWithinRange(unsigned int nSize)
{
    return nSize < (size_type)(-2 * kMinChunkSize);
}

/**
  \brief Returns the address just past a chunk's header (all four Chunk fields).
  \param pChunk  The chunk.
  \return        pChunk + sizeof(Chunk).
*/
// 0x830C7A30
inline void *GeneralAllocator::GetPostHeaderPtrFromChunkPtr(const Chunk *pChunk)
{
    return (char *)pChunk + sizeof(Chunk);
}

/**
  \brief Returns the user data of a chunk.
  \param pChunk  The chunk.
  \return        The data pointer (kDataPtrOffset past the chunk).
*/
// 0x830C7A38
inline void *GeneralAllocator::GetDataPtrFromChunkPtr(const Chunk *pChunk)
{
    return (char *)pChunk + kDataPtrOffset;
}

/**
  \brief Returns the chunk that holds some user data.
  \param pData  The data pointer.
  \return       The chunk (kDataPtrOffset before the data).
*/
// 0x830C7A40
inline GeneralAllocator::Chunk *GeneralAllocator::GetChunkPtrFromDataPtr(const void *pData)
{
    return (Chunk *)((size_t)pData - kDataPtrOffset);
}

/**
  \brief Returns the chunk size that holds a data size: header plus data rounded up to
         kMinAlignment, at least kMinChunkSize.
  \param nDataSize  The data size.
  \return           The chunk size.
*/
// 0x830C7A48
inline unsigned int GeneralAllocator::GetChunkSizeFromDataSize(unsigned int nDataSize)
{
    // The whole header counts: this build keeps the next chunk's mnPriorSize field for itself
    // instead of letting the data run into it.
    const size_type sum = (size_type)(nDataSize + kDataPtrOffset + kMinAlignmentMask);

    if (sum > kMinChunkSize)
        return sum & ~kMinAlignmentMask;
    return kMinChunkSize;
}

/**
  \brief Returns the memory-mapped size that holds a data size: header, data, the phony chunk
         that links the mapping into the mmap list, alignment slack, rounded up to whole pages.
  \param nDataSize  The data size.
  \return           The mapping size.
*/
// 0x830C7A60
inline unsigned int GeneralAllocator::GetMMapChunkSizeFromDataSize(unsigned int nDataSize)
{
    const size_t kPageMask = mnPageSize - 1;
    return (size_type)((kChunkInternalHeaderSize + nDataSize + kMinChunkSize + kMinAlignmentMask + kPageMask) & ~kPageMask);
}

/**
  \brief Returns the chunk size for a data size, or 0 when the request is out of range.
  \param nDataSize  The data size.
  \return           The chunk size, or 0.
*/
// not in the binary
inline unsigned int GeneralAllocator::GetChunkSizeFromDataSizeChecked(unsigned int nDataSize)
{
    if (RequestIsWithinRange(nDataSize))
        return GetChunkSizeFromDataSize(nDataSize);
    return 0;
}

/**
  \brief Returns the fast bin of a chunk size.
  \param nChunkSize  The chunk size (at most the fast bin maximum).
  \return            The index in mpFastBinArray.
*/
// 0x830C7A78
inline unsigned int GeneralAllocator::GetFastBinIndexFromChunkSize(unsigned int nChunkSize)
{
    return (nChunkSize >> kFastBinChunkSizeShift) - kFastBinIndexMin;
}

/**
  \brief Tells whether the chunk before this one in memory is in use.
  \param pChunk  The chunk.
  \return        Non-zero if the previous chunk is in use.
*/
// 0x830C7A88
inline int GeneralAllocator::GetPrevChunkIsInUse(const Chunk *pChunk)
{
    return pChunk->mnSize & kChunkFlagPrevInUse;
}

/**
  \brief Returns the memory-mapped chunk an mmap list entry stands for: the list links the phony
         chunk at the end of each mapping, whose mnPriorSize is the distance back to its start.
  \param pChunk  The phony chunk in the mmap list.
  \return        The mapped chunk.
*/
// 0x830C7A98
inline GeneralAllocator::Chunk *GeneralAllocator::GetMMapChunkFromMMapListChunk(const Chunk *pChunk)
{
    return (Chunk *)((size_t)pChunk - pChunk->mnPriorSize);
}

/**
  \brief Tells whether a chunk is memory-mapped.
  \param pChunk  The chunk.
  \return        Non-zero if it is.
*/
// 0x830C7AA8
inline int GeneralAllocator::GetChunkIsMMapped(const Chunk *pChunk)
{
    return pChunk->mnSize & kChunkFlagMMapped;
}

/**
  \brief Tells whether a chunk is the allocator's own (internal) memory.
  \param pChunk  The chunk.
  \return        Non-zero if it is.
*/
// 0x830C7AB8
inline int GeneralAllocator::GetChunkIsInternal(const Chunk *pChunk)
{
    return pChunk->mnSize & kChunkFlagInternal;
}

/**
  \brief Marks a chunk as the allocator's own memory.
  \param pChunk  The chunk.
*/
// 0x830C7AC8
inline void GeneralAllocator::SetChunkIsInternal(Chunk *pChunk)
{
    pChunk->mnSize |= kChunkFlagInternal;
}

/**
  \brief Clears a chunk's internal mark.
  \param pChunk  The chunk.
*/
// not in the binary
inline void GeneralAllocator::ClearChunkIsInternal(Chunk *pChunk)
{
    pChunk->mnSize &= ~kChunkFlagInternal;
}

/**
  \brief Tells whether a chunk is in a fast bin.
  \param pChunk  The chunk.
  \return        Non-zero if it is.
*/
// 0x830C7AD8
inline int GeneralAllocator::GetChunkIsFastBin(const Chunk *pChunk)
{
    return pChunk->mnSize & kChunkFlagFastBin;
}

/**
  \brief Marks a chunk as being in a fast bin.
  \param pChunk  The chunk.
*/
// not in the binary
inline void GeneralAllocator::SetChunkIsFastBin(Chunk *pChunk)
{
    pChunk->mnSize |= kChunkFlagFastBin;
}

/**
  \brief Clears a chunk's fast bin mark.
  \param pChunk  The chunk.
*/
// not in the binary
inline void GeneralAllocator::ClearChunkIsFastBin(Chunk *pChunk)
{
    pChunk->mnSize &= ~kChunkFlagFastBin;
}

/**
  \brief Returns a chunk's size without its flags.
  \param pChunk  The chunk.
  \return        The size in bytes, header included.
*/
// 0x830C7AE8
inline unsigned int GeneralAllocator::GetChunkSize(const Chunk *pChunk)
{
    return pChunk->mnSize & kChunkSizeMask;
}

/**
  \brief Returns how much of an allocated chunk is usable; in this build (prior sizes kept) the
         whole chunk size.
  \param pChunk  The chunk.
  \return        The usable size.
*/
// 0x830C7AF8
inline unsigned int GeneralAllocator::GetUsableChunkSize(const Chunk *pChunk)
{
    return GetChunkSize(pChunk);
}

/**
  \brief Returns the chunk after this one in memory.
  \param pChunk  The chunk.
  \return        The next chunk.
*/
// 0x830C7B08
inline GeneralAllocator::Chunk *GeneralAllocator::GetNextChunk(const Chunk *pChunk)
{
    return (Chunk *)((size_t)pChunk + (pChunk->mnSize & kChunkSizeMask));
}

/**
  \brief Returns the chunk before this one in memory (its mnPriorSize is kept in this build).
  \param pChunk  The chunk.
  \return        The previous chunk.
*/
// 0x830C7B18
inline GeneralAllocator::Chunk *GeneralAllocator::GetPrevChunk(const Chunk *pChunk)
{
    return (Chunk *)((size_t)pChunk - pChunk->mnPriorSize);
}

/**
  \brief Returns the chunk at a byte offset from another.
  \param pChunk   The chunk.
  \param nOffset  The offset in bytes.
  \return         The chunk there.
*/
// 0x830C7B28
inline GeneralAllocator::Chunk *GeneralAllocator::GetChunkAtOffset(const Chunk *pChunk, int nOffset)
{
    return (Chunk *)((size_t)pChunk + nOffset);
}

/**
  \brief Tells whether a chunk is in use, which the next chunk's prev-in-use flag records.
  \param pChunk  The chunk.
  \return        Non-zero if it is in use.
*/
// 0x830C7B30
inline int GeneralAllocator::GetChunkIsInUse(const Chunk *pChunk)
{
    const Chunk *const pNextChunk = (Chunk *)((size_t)pChunk + (pChunk->mnSize & kChunkSizeMask));
    return pNextChunk->mnSize & kChunkFlagPrevInUse;
}

/**
  \brief Marks a chunk in use (in the next chunk's prev-in-use flag).
  \param pChunk  The chunk.
*/
// 0x830C7B48
inline void GeneralAllocator::SetChunkIsInUse(Chunk *pChunk)
{
    ((Chunk *)((size_t)pChunk + (pChunk->mnSize & kChunkSizeMask)))->mnSize |= kChunkFlagPrevInUse;
}

/**
  \brief Marks a chunk free (in the next chunk's prev-in-use flag).
  \param pChunk  The chunk.
*/
// not in the binary
inline void GeneralAllocator::ClearChunkInUse(Chunk *pChunk)
{
    ((Chunk *)((size_t)pChunk + (pChunk->mnSize & kChunkSizeMask)))->mnSize &= ~kChunkFlagPrevInUse;
}

/**
  \brief Tells whether the chunk before the one at an offset is in use.
  \param pChunk   The chunk.
  \param nOffset  The offset in bytes of the chunk whose flag is read.
  \return         Non-zero if it is in use.
*/
// 0x830C7B68
inline int GeneralAllocator::GetChunkInUseOffset(const Chunk *pChunk, int nOffset)
{
    return ((Chunk *)((size_t)pChunk + nOffset))->mnSize & kChunkFlagPrevInUse;
}

/**
  \brief Sets the prev-in-use flag of the chunk at an offset.
  \param pChunk   The chunk.
  \param nOffset  The offset in bytes.
*/
// 0x830C7B78
inline void GeneralAllocator::SetChunkInUseOffset(Chunk *pChunk, int nOffset)
{
    ((Chunk *)((size_t)pChunk + nOffset))->mnSize |= kChunkFlagPrevInUse;
}

/**
  \brief Clears the prev-in-use flag of the chunk at an offset.
  \param pChunk   The chunk.
  \param nOffset  The offset in bytes.
*/
// 0x830C7B90
inline void GeneralAllocator::ClearChunkInUseOffset(Chunk *pChunk, int nOffset)
{
    ((Chunk *)((size_t)pChunk + nOffset))->mnSize &= ~kChunkFlagPrevInUse;
}

/**
  \brief Sets a chunk's size field, flags included.
  \param pChunk  The chunk.
  \param nSize   The size and flags.
*/
// 0x830C7BA8
inline void GeneralAllocator::SetChunkSize(Chunk *pChunk, unsigned int nSize)
{
    pChunk->mnSize = nSize;
}

/**
  \brief Sets a chunk's size and keeps its flags (nSize is not masked).
  \param pChunk  The chunk.
  \param nSize   The size.
*/
// 0x830C7BB0
inline void GeneralAllocator::SetChunkSizePreserveFlags(Chunk *pChunk, unsigned int nSize)
{
    pChunk->mnSize = (pChunk->mnSize & kChunkFlagAll) | nSize;
}

/**
  \brief Reads the mnPriorSize field of the chunk nSize bytes on.
  \param pChunk  The chunk.
  \param nSize   The chunk's size.
  \return        The next chunk's prior size.
*/
// 0x830C7BC8
inline unsigned int GeneralAllocator::GetNextChunkPrevSize(const Chunk *pChunk, unsigned int nSize)
{
    return ((Chunk *)((size_t)pChunk + nSize))->mnPriorSize;
}

/**
  \brief Stores a chunk's size in the mnPriorSize field of the chunk nSize bytes on.
  \param pChunk  The chunk.
  \param nSize   The chunk's size.
*/
// 0x830C7BD0
inline void GeneralAllocator::SetNextChunkPrevSize(Chunk *pChunk, unsigned int nSize)
{
    ((Chunk *)((size_t)pChunk + nSize))->mnPriorSize = nSize;
}

/**
  \brief Inserts a chunk into a list between two neighbours.
  \param pChunk  The chunk.
  \param pPrev   The chunk before it.
  \param pNext   The chunk after it.
*/
// 0x830C7BD8
inline void GeneralAllocator::LinkChunk(Chunk *pChunk, Chunk *pPrev, Chunk *pNext)
{
    pChunk->mpPrevChunk = pPrev;
    pChunk->mpNextChunk = pNext;
    pPrev->mpNextChunk = pChunk;
    pNext->mpPrevChunk = pChunk;
}

/**
  \brief Removes a chunk from its list.
  \param pChunk  The chunk.
*/
// 0x830C7BF0
inline void GeneralAllocator::UnlinkChunk(const Chunk *pChunk)
{
    pChunk->mpPrevChunk->mpNextChunk = pChunk->mpNextChunk;
    pChunk->mpNextChunk->mpPrevChunk = pChunk->mpPrevChunk;
}

/**
  \brief Returns the first chunk in a bin.
  \param pBin  The bin.
  \return      The first chunk (the bin itself when it is empty).
*/
// not in the binary
inline GeneralAllocator::Chunk *GeneralAllocator::GetFirstChunkInBin(const Chunk *pBin)
{
    return pBin->mpNextChunk;
}

/**
  \brief Returns the last chunk in a bin.
  \param pBin  The bin.
  \return      The last chunk (the bin itself when it is empty).
*/
// 0x830C7C10
inline GeneralAllocator::Chunk *GeneralAllocator::GetLastChunkInBin(const Chunk *pBin)
{
    return pBin->mpPrevChunk;
}

/**
  \brief Returns the bin after this one (each bin is a pair of list pointers in mpBinArray).
  \param pBin  The bin.
  \return      The next bin.
*/
// 0x830C7C18
inline GeneralAllocator::Chunk *GeneralAllocator::GetNextBin(Chunk *pBin)
{
    return (Chunk *)((size_t)pBin + (sizeof(Chunk *) * 2));
}

/**
  \brief Returns a bin as a chunk list head: a bin is two pointers in mpBinArray, placed so they
         are the mpPrevChunk/mpNextChunk fields of a phony chunk (dlmalloc's bin_at).
  \param nIndex  The bin index (1 is the unsorted bin, then the small bins, then the large bins).
  \return        The bin.
*/
// 0x830C7C20
inline GeneralAllocator::Chunk *GeneralAllocator::GetBin(int nIndex) const
{
    return (Chunk *)((size_t)(mpBinArray + (nIndex * 2)) - offsetof(Chunk, mpPrevChunk));
}

/**
  \brief Tells whether a chunk size goes into a small bin.
  \param nSize  The chunk size.
  \return       true if it is below kLargeBinMinChunkSize.
*/
// 0x830C7C30
inline bool GeneralAllocator::SizeIsWithinSmallBinRange(unsigned int nSize)
{
    return nSize < (size_type)kLargeBinMinChunkSize;
}

/**
  \brief Returns the small bin of a chunk size.
  \param nSize  The chunk size (below kLargeBinMinChunkSize).
  \return       The bin index.
*/
// 0x830C7C48
inline int GeneralAllocator::GetSmallBinIndexFromChunkSize(unsigned int nSize)
{
    return (int)(nSize / kSmallBinSizeIncrement);
}

/**
  \brief Returns the unsorted bin (bin 1), where freed chunks wait before being sorted.
  \return  The bin.
*/
// 0x830C7C50
inline GeneralAllocator::Chunk *GeneralAllocator::GetUnsortedBin() const
{
    return GetBin(1);
}

/**
  \brief Returns the top chunk an empty heap starts with (the unsorted bin's phony chunk, size 0).
  \return  The initial top chunk.
*/
// 0x830C7C58
inline GeneralAllocator::Chunk *GeneralAllocator::GetInitialTopChunk() const
{
    return GetUnsortedBin();
}

/**
  \brief Tells whether a chunk is one of the bin list heads in mpBinArray.
  \param pChunk  The chunk.
  \return        true if it is a bin.
*/
// not in the binary
inline bool GeneralAllocator::GetChunkIsListHead(const Chunk *pChunk) const
{
    return ((size_t)pChunk >= (size_t)mpBinArray) && ((size_t)pChunk < ((size_t)mpBinArray + sizeof(mpBinArray)));
}

/**
  \brief Returns the double fencepost chunk at the end of a core block.
  \param pCoreBlock  The core block.
  \return            The fence chunk.
*/
// 0x830C7C60
inline GeneralAllocator::Chunk *GeneralAllocator::GetFenceChunk(const CoreBlock *pCoreBlock)
{
    return (Chunk *)(((size_t)pCoreBlock + pCoreBlock->mnSize) - kDoubleFenceChunkSize);
}

/**
  \brief Returns the mBinBitmap word of a bin.
  \param nBinIndex  The bin index.
  \return           The word index.
*/
// 0x830C7C70
inline int GeneralAllocator::GetBinBitmapWordFromBinIndex(int nBinIndex)
{
    return nBinIndex >> kBinBitmapShift;
}

/**
  \brief Returns the mBinBitmap bit of a bin within its word.
  \param nBinIndex  The bin index.
  \return           The bit mask.
*/
// 0x830C7C78
inline int GeneralAllocator::GetBinBitmapBitFromBinIndex(int nBinIndex)
{
    return 1 << (nBinIndex & ((1 << kBinBitmapShift) - 1));
}

/**
  \brief Marks a bin as possibly non-empty.
  \param nBinIndex  The bin index.
*/
// 0x830C7C88
inline void GeneralAllocator::MarkBinBitmapBit(int nBinIndex)
{
    const int nWord = GetBinBitmapWordFromBinIndex(nBinIndex);
    const int nBit = GetBinBitmapBitFromBinIndex(nBinIndex);
    mBinBitmap[nWord] |= (unsigned int)nBit;
}

/**
  \brief Marks a bin as empty.
  \param nBinIndex  The bin index.
*/
// not in the binary
inline void GeneralAllocator::UnmarkBinBitmapBit(int nBinIndex)
{
    const int nWord = GetBinBitmapWordFromBinIndex(nBinIndex);
    const int nBit = GetBinBitmapBitFromBinIndex(nBinIndex);
    mBinBitmap[nWord] &= (unsigned int)~nBit;
}

/**
  \brief Reads a bin's bit in mBinBitmap.
  \param nBinIndex  The bin index.
  \return           Non-zero if the bin may hold chunks.
*/
// 0x830C7CB0
inline int GeneralAllocator::GetBinBitmapBit(int nBinIndex) const
{
    const int nWord = GetBinBitmapWordFromBinIndex(nBinIndex);
    const int nBit = GetBinBitmapBitFromBinIndex(nBinIndex);
    return (int)(mBinBitmap[nWord] & (unsigned int)nBit);
}

/**
  \brief Tells whether any fast bin may hold chunks (a flag in mnMaxFastBinChunkSize's low bit).
  \return  Non-zero if fast bin chunks may exist.
*/
// 0x830C7CD8
inline int GeneralAllocator::GetFastBinChunksExist() const
{
    return mnMaxFastBinChunkSize & kFlagFastBinChunksExist;
}

/**
  \brief Sets or clears the fast-bin-chunks-exist flag.
  \param bExist  The new state.
*/
// 0x830C7CE8
inline void GeneralAllocator::SetFastBinChunksExist(bool bExist)
{
    if (bExist)
        mnMaxFastBinChunkSize |= (size_type)kFlagFastBinChunksExist;
    else
        mnMaxFastBinChunkSize &= (size_type)~kFlagFastBinChunksExist;
}

/**
  \brief Tells whether the heap has at most one core block (the list's next and prev agree).
  \return  true if the core is contiguous.
*/
// 0x830C7D10
inline bool GeneralAllocator::GetCoreIsContiguous() const
{
    return mHeadCoreBlock.mpNextCoreBlock == mHeadCoreBlock.mpPrevCoreBlock;
}

/**
  \brief Returns the largest chunk size the fast bins take.
  \return  The size (without the flag bit).
*/
// 0x830C7D28
inline unsigned int GeneralAllocator::GetMaxFastBinChunkSize() const
{
    return (unsigned int)mnMaxFastBinChunkSize & ~kFlagFastBinChunksExist;
}

/**
  \brief Sets the largest data size the fast bins take (0 disables them), at most
         kFastBinMaxDataSize; keeps the fast-bin-chunks-exist flag.
  \param nSize  The data size.
*/
// 0x830C7D38
inline void GeneralAllocator::SetMaxFastBinDataSize(unsigned int nSize)
{
    const unsigned int nExistingFlags = mnMaxFastBinChunkSize & kFlagFastBinChunksExist;

    if (nSize)
    {
        if (nSize > kFastBinMaxDataSize)
            nSize = kFastBinMaxDataSize;
        mnMaxFastBinChunkSize = GetChunkSizeFromDataSize(nSize) | nExistingFlags;
    }
    else
        mnMaxFastBinChunkSize = nExistingFlags;
}

/**
  \brief Locks or unlocks the allocator's mutex, if it is thread safe.
  \param bEnable  true to lock, false to unlock.
*/
// 0x830CDB18
inline void GeneralAllocator::Lock(bool bEnable)
{
    if (mpMutex)
    {
        if (bEnable)
            PPMMutexLock(mpMutex);
        else
            PPMMutexUnlock(mpMutex);
    }
}

/**
  \brief Returns the bin of a chunk size: a small bin below kLargeBinMinChunkSize, else a large
         bin.
  \param nSize  The chunk size.
  \return       The bin index.
*/
// 0x830CDB90
inline int GeneralAllocator::GetBinIndexFromChunkSize(unsigned int nSize)
{
    if (SizeIsWithinSmallBinRange(nSize))
        return GetSmallBinIndexFromChunkSize(nSize);
    return GetLargeBinIndexFromChunkSize(nSize);
}

} // namespace Allocator
} // namespace EA

#endif // PPMALLOC_EAGENERALALLOCATOR_H
