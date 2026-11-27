// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PPMalloc's debug layer on GeneralAllocator, EA::Allocator::GeneralAllocatorDebug: tagged debug
/// records per block (size, name, place, call stack, guard fill ...), delayed frees, metrics and a
/// hash table of valid pointers and separately stored debug data.
///
/// The library shipped without debug info, so this file was rebuilt from the binary. The class is
/// laid out as in the Skate 2 PDB (PPMalloc 1.13.01), which matches every member offset the Skate 1
/// code uses (1712 bytes, mHashTable at 0x68C), less the two virtuals 1.13.01 added
/// (ValidateChunk, AllocationIsDelayedFree): the Skate 1 vtable (0x822684E8, 72 slots) has neither.
/// Parameter names and default arguments follow the PPMalloc 1.23.04 reference.

#ifndef PPMALLOC_EAGENERALALLOCATORDEBUG_H
#define PPMALLOC_EAGENERALALLOCATORDEBUG_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>

#include "ppmalloc/EAGeneralAllocator.h"

namespace EA {
namespace Allocator {

/// GeneralAllocator with a user debug layer: each block can carry tagged debug records, stored at
/// the end of the block or in a separate hash table; freed blocks can be held back (delayed free)
/// and checked for writes after free; guard fill after each block catches overruns.
class GeneralAllocatorDebug : public GeneralAllocator
{
public:
    /// When delayed-free blocks are really freed: never delayed, after a count of blocks, a volume
    /// of bytes, or a time.
    enum DelayedFreePolicy
    {
        kDelayedFreePolicyNone = 0,
        kDelayedFreePolicyCount = 1,
        kDelayedFreePolicyVolume = 2,
        kDelayedFreePolicyTime = 3,
    };

    /// Where a block's debug data is kept: at the end of the block, in the separate hash table, or
    /// wherever the allocator's default says.
    enum DebugDataLocation
    {
        kDebugDataLocationBlock = 0,
        kDebugDataLocationSeparate = 1,
        kDebugDataLocationDefault = 2,
    };

    /// Ids of the debug records (and bits of the debug data flags); ids from kDebugDataIdUser on
    /// are the user's.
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

    /// The kDebugDataIdPlace record: the allocating file and line.
    struct FileLineInfo
    {
        const char *mpFile;
        int mnLine;
    };

    /// The kDebugDataIdAlignment record: the requested alignment and alignment offset.
    struct AlignmentInfo
    {
        unsigned int mnAlignment;
        unsigned int mnAlignmentOffset;
    };

    typedef unsigned short DebugDataIdType;
    typedef unsigned short DebugDataLengthType;

    /// Sizes of the fields of a debug record (its data comes first, then id and length; the block's
    /// debug area ends with the total length).
    enum DebugRecordConstants
    {
        kDebugBlockSizeSize = 2,
        kDebugRecordSizeSize = 2,
        kDebugRecordIdSize = 2,
        kDebugRecordOverheadSize = 4,
    };

    /// Allocation counts and volumes of one MetricType.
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

    /// Which allocations a Metrics counts: all, the system's (user data), the debug layer's, the
    /// user's.
    enum MetricType
    {
        kMetricTypeAll = 0,
        kMetricTypeSystem = 1,
        kMetricTypeDebug = 2,
        kMetricTypeUser = 3,
        kMetricTypeCount = 4,
    };

    /// SetOption options this class adds to GeneralAllocator::Option.
    enum OptionDebug
    {
        kOptionEnableMetrics = 1000,
        kOptionEnablePtrValidation = 1001,
    };

    /// Size and location of one debug record of an allocation being set up.
    struct DebugDataInfoShared
    {
        unsigned int mnRecordSize;
        unsigned int mnRecordDataSize;
        EA::Allocator::GeneralAllocatorDebug::DebugDataLocation mDebugDataLocation;
    };

    /// The debug records an allocation will get (GetDebugInfoForAllocation) and their values
    /// (SetDebugInfoForAllocation writes them).
    struct DebugDataInfo
    {
        unsigned int mnDebugDataSize;
        EA::Allocator::GeneralAllocatorDebug::DebugDataInfoShared mShared[14];
        unsigned int mnBlockUsage;
        unsigned int mnSeparateUsage;
        unsigned int mnUserSize;
        int mnAllocationFlags;
        unsigned int mnAlignment;
        unsigned int mnAlignmentOffset;
        EA::Allocator::GeneralAllocatorDebug::FileLineInfo mFileLineInfo;
        void *mpReturnAddressArray[24];
    };

    /// Chained hash table from a block's address to its separately stored debug data (or to
    /// nothing, for pointer validation); its memory comes from the allocation functions it is
    /// given (by default the allocator itself).
    class HashTable
    {
        typedef void *(*AllocationFunction)(unsigned int, void *);
        typedef void (*FreeFunction)(void *, void *);
    public:
        /// One key/value entry of a hash chain.
        struct HashPair
        {
            const void *mpKey;
            char *mpValue;
            EA::Allocator::GeneralAllocatorDebug::HashTable::HashPair *mpNext;

            /**
              \brief Makes an entry.
              \param pKey    The key (a block address).
              \param pValue  The value (its debug data, or NULL).
              \param pNext   The next entry of the chain.
            */
            // 0x830C7DE0
            HashPair(const void *pKey, char *pValue, EA::Allocator::GeneralAllocatorDebug::HashTable::HashPair *pNext)
                : mpKey(pKey), mpValue(pValue), mpNext(pNext)
            {
            }
        };

        EA::Allocator::GeneralAllocatorDebug::HashTable::HashPair **mppHashTable;
        bool mbReHashing;
        unsigned int mnHashTableSize;
        unsigned int mnHashTableSizeMin;
        unsigned int mnHashElementCount;
        void *(*mpAllocationFunction)(unsigned int, void *);
        void (*mpFreeFunction)(void *, void *);
        void *mpFunctionContext;

        /**
          \brief Makes an empty table (the bucket array is allocated on first insert, at least
                 4096 buckets) without allocation functions.
        */
        // 0x830C7D80
        HashTable()
            : mppHashTable(NULL), mbReHashing(false), mnHashTableSize(0), mnHashTableSizeMin(4096), mnHashElementCount(0),
              mpAllocationFunction(NULL), mpFreeFunction(NULL), mpFunctionContext(NULL)
        {
        }

        /**
          \brief Frees the table's memory (not the values).
        */
        // 0x830CDBA8
        ~HashTable()
        {
            Clear(true, false);
        }

        bool Insert(const void *pKey, char *pValue);

        bool Find(const void *pKey, char ***pppValue) const;

        bool Remove(const void *pKey, bool bFreeValue);

        void Clear(bool bDestroyTable, bool bFreeValues);

        void Nuke();

        /**
          \brief Sets the functions the table allocates its buckets and entries with.
          \param pAllocationFunction  Allocates memory.
          \param pFreeFunction        Frees it.
          \param pFunctionContext     Passed to both.
        */
        // 0x830C7DB0
        void SetAllocationFunction(void *(*pAllocationFunction)(unsigned int, void *), void (*pFreeFunction)(void *, void *), void *pFunctionContext)
        {
            mpAllocationFunction = pAllocationFunction;
            mpFreeFunction = pFreeFunction;
            mpFunctionContext = pFunctionContext;
        }

        bool ReHash(unsigned int nNewTableSize);

        /**
          \brief Returns the bucket of a key: the address in 8-byte units, modulo the table size.
          \param pKey  The key.
          \return      The bucket index.
        */
        // 0x830C7DC0
        unsigned int Hash(const void *pKey) const
        {
            return (unsigned int)(((size_t)pKey / 8) % mnHashTableSize);
        }
    };

    /// Identifies the class to AsInterface (initialized in the class: AsInterface and
    /// SetGeneralAllocator compare with the immediate value; EAGeneralAllocatorDebug.cpp defines
    /// the storage, .rdata 0x82268148).
    static const int kTypeId = 0x8843221A;
protected:
    bool mbInitializedDebug;
    unsigned int mnDebugDataFlags;
    unsigned int mnNextDebugDataFlags;
    const char *mpNextAllocationName;
    const char *mpNextAllocationFile;
    int mnNextAllocationLine;
    int mnCurrentGroupId;
    int mnPtrValidationDisabled;
    float mfGuardSizeRatio;
    unsigned int mnMinGuardSize;
    unsigned int mnMaxGuardSize;
    EA::Allocator::GeneralAllocatorDebug::DelayedFreePolicy mDelayedFreePolicy;
    int mDelayedFreePolicyValue;
    EA::Allocator::GeneralAllocator::Chunk mDelayedFreeChunkListHead;
    unsigned int mDelayedFreeListSize;
    unsigned int mDelayedFreeVolume;
    bool mbMetricsEnabled;
    unsigned __int64 mnAllocationCountHistorical;
    EA::Allocator::GeneralAllocatorDebug::Metrics mAllocationMetrics[4];
    EA::Allocator::GeneralAllocator *mpAllocator;
    EA::Allocator::GeneralAllocatorDebug::DebugDataLocation mnDebugDataLocationDefault;
    bool mbHashTableEnabled;
    EA::Allocator::GeneralAllocatorDebug::HashTable mHashTable;

public:
    GeneralAllocatorDebug(void *pInitialCore, unsigned int nInitialCoreSize, bool bShouldFreeInitialCore, bool bShouldTrimInitialCore, unsigned int (*pInitialCoreFreeFunction)(EA::Allocator::GeneralAllocator *, void *, unsigned int, void *), void *pInitialCoreFreeFunctionContext);

    virtual ~GeneralAllocatorDebug();

    virtual bool Init(void *pInitialCore, unsigned int nInitialCoreSize, bool bShouldFreeInitialCore, bool bShouldTrimInitialCore, unsigned int (*pInitialCoreFreeFunction)(EA::Allocator::GeneralAllocator *, void *, unsigned int, void *), void *pInitialCoreFreeFunctionContext);

    virtual bool Shutdown();

    virtual void *Malloc(unsigned int nSize, int nAllocationFlags = 0);

    virtual void *MallocAligned(unsigned int nSize, unsigned int nAlignment, unsigned int nAlignmentOffset = 0, int nAllocationFlags = 0);

    virtual void *Calloc(unsigned int nElementCount, unsigned int nElementSize, int nAllocationFlags = 0);

    virtual void *Realloc(void *p, unsigned int nNewSize, int nAllocationFlags = 0);

    virtual void Free(void *p);

    virtual unsigned int GetUsableSize(const void *pData) const;

    virtual bool ValidateHeap(EA::Allocator::GeneralAllocator::HeapValidationLevel heapValidationLevel = kHeapValidationLevelBasic);

    virtual void TraceAllocatedMemory(void (*pTraceFunction)(const char *, void *) = NULL, void *pTraceFunctionContext = NULL, void *pStorage = NULL, unsigned int nStorageSize = 0, int nBlockTypeFlags = kBlockTypeAllocated);

    virtual void *TakeSnapshot(int nBlockTypeFlags = kBlockTypeAll, bool bMakeCopy = false, void *pStorage = NULL, unsigned int nStorageSize = 0);

    virtual void FreeSnapshot(void *pSnapshot);

    virtual void *AsInterface(int id);

    void SetAllocator(EA::Allocator::GeneralAllocator *pAllocator);

    unsigned int GetDefaultDebugDataFlags() const;

    bool GetDefaultDebugDataFlag(unsigned int debugDataFlag) const;

    void SetDefaultDebugDataFlags(unsigned int flags);

    void SetDefaultDebugDataFlag(unsigned int debugDataFlag);

    virtual void *MallocDebug(unsigned int nSize, int nAllocationFlags = 0, unsigned int nDebugDataFlags = 0, const char *pName = NULL, const char *pFile = NULL, int nLine = 0);

    virtual void *MallocAlignedDebug(unsigned int nSize, unsigned int nAlignment, unsigned int nAlignmentOffset, int nAllocationFlags = 0, unsigned int nDebugDataFlags = 0, const char *pName = NULL, const char *pFile = NULL, int nLine = 0);

    virtual void *CallocDebug(unsigned int nElementCount, unsigned int nElementSize, int nAllocationFlags = 0, unsigned int nDebugDataFlags = 0, const char *pName = NULL, const char *pFile = NULL, int nLine = 0);

    virtual void SetDelayedFreePolicy(EA::Allocator::GeneralAllocatorDebug::DelayedFreePolicy policy, int value);

    virtual void ClearDelayedFreeList();

    virtual const void *ValidateAddress(const void *pData, int addressType = kAddressTypeAllocated) const;

    virtual void SetFillValues(unsigned char cFree = kDefaultFillValueFree, unsigned char cDelayedFree = kDefaultFillValueDelayedFree, unsigned char cNew = kDefaultFillValueNew, unsigned char cGuard = kDefaultFillValueGuard, unsigned char cUnusedCore = kDefaultFillValueUnusedCore);

    virtual void SetGuardSize(float fGuardSizeRatio, unsigned int nMinGuardSize, unsigned int nMaxGuardSize);

    int GetCurrentGroupId() const;

    int SetCurrentGroupId(int nGroupId);

    virtual void SetDefaultDebugDataLocation(EA::Allocator::GeneralAllocatorDebug::DebugDataLocation debugDataLocation);

    virtual unsigned int GetDebugDataLength(const void *pData, EA::Allocator::GeneralAllocatorDebug::DebugDataLocation debugDataLocation = kDebugDataLocationDefault, void **ppDebugData = NULL);

    static unsigned int GetDebugDataRecordLength(unsigned int nDebugDataLength);

    virtual void *GetDebugData(const void *pData, unsigned short id, void *pDebugData, unsigned int nDataLength, unsigned int *pActualDataLength = NULL, EA::Allocator::GeneralAllocatorDebug::DebugDataLocation debugDataLocation = kDebugDataLocationDefault) const;

    static void *GetDebugDataStatic(const char *pData, unsigned int nDebugBlockLength, unsigned short id, void *pDebugData, unsigned int nDataLength, unsigned int *pActualDataLength = NULL);

    virtual void *SetDebugData(void *pData, unsigned short id, const void *pDebugData, unsigned int nDataLength, EA::Allocator::GeneralAllocatorDebug::DebugDataLocation debugDataLocation = kDebugDataLocationDefault);

    static void *SetDebugDataStatic(char *pDebugBlock, unsigned int nDebugBlockLength, unsigned short id, const void *pDebugData, unsigned int nDataLength);

    virtual const EA::Allocator::GeneralAllocatorDebug::Metrics &GetMetrics(EA::Allocator::GeneralAllocatorDebug::MetricType metricType);

    virtual unsigned __int64 GetAllocationCount() const;

    virtual void SetOption(int option, int nValue);

protected:
    virtual void *MallocInternal(unsigned int nSize, int nAllocationFlags = 0);

    EA::Allocator::GeneralAllocatorDebug::DebugDataLocation GetDefaultDebugDataLocation(unsigned short id) const;

    unsigned int GetDebugDataLengthInternal(const char *pDebugBlock, unsigned int nDebugBlockLength, void **ppDebugData) const;

    unsigned int FormatPlace(char *pBuffer, unsigned int nBufferLength, const char *pFile, int nLine, const char *pFunction) const;

    void GetDebugInfoForAllocation(EA::Allocator::GeneralAllocatorDebug::DebugDataInfo &debugDataInfo, unsigned int nSize, int nAllocationFlags, unsigned int nAlignment = 0, unsigned int nAlignmentOffset = 0);

    bool SetDebugInfoForAllocation(EA::Allocator::GeneralAllocatorDebug::DebugDataInfo &debugDataInfo, void *pData, bool bAttemptNewFill);

    void ClearDelayedFreeList(EA::Allocator::GeneralAllocatorDebug::DelayedFreePolicy delayedFreePolicy, int nDelayedFreePolicyValue);

    unsigned int GetGuardSizeForBlock(unsigned int nBlockSize);

    bool VerifyGuardFill(const EA::Allocator::GeneralAllocator::Chunk *pChunk, bool bChunkIsInAList, bool bForceVerify) const;

    bool VerifyDelayedFreeFill(const EA::Allocator::GeneralAllocator::Chunk *pChunk) const;

    void FreeDelayedFreeChunk(const EA::Allocator::GeneralAllocator::Chunk *pChunk);

    void DoFailureNotification(const EA::Allocator::GeneralAllocator::Chunk *pChunk, const char *pMessage) const;

    int CheckDelayedFreeChunk(const EA::Allocator::GeneralAllocator::Chunk *pChunk);

    virtual unsigned int DescribeChunk(const EA::Allocator::GeneralAllocator::Chunk *pChunk, char *pBuffer, unsigned int nBufferLength, bool bAppendLineEnd) const;

    void CollectMetrics(const EA::Allocator::GeneralAllocator::Chunk *pChunk, bool bMalloc);

    bool AddToDebugDataMap(const void *pData, unsigned int nDebugDataLength, char *pDebugBlock, bool bAllowDuplicate);

    bool RemoveFromDebugDataMap(const void *pData, bool bFreeDebugData);

    bool VerifyFromDebugDataMap(const void *pData) const;

    static void *HashAllocationFunction(unsigned int n, void *pContext);

    static void HashFreeFunction(void *p, void *pContext);

    void *AllocatorMalloc(unsigned int n);

    void AllocatorFree(void *p);
};

///////////////////////////////////////////////////////////////////////////////
// Inlines
///////////////////////////////////////////////////////////////////////////////

/**
  \brief Returns the size a debug record takes for some data: the data plus id and length, or
         nothing for no data.
  \param nDebugDataLength  The data size.
  \return                  The record size, or 0.
*/
// 0x830C7DF0
inline unsigned int GeneralAllocatorDebug::GetDebugDataRecordLength(unsigned int nDebugDataLength)
{
    return (nDebugDataLength > 0) ? (nDebugDataLength + kDebugRecordOverheadSize) : 0;
}

/**
  \brief Returns the debug data flags new allocations get.
  \return  The flags (bits by DebugDataId).
*/
// not in the binary
inline unsigned int GeneralAllocatorDebug::GetDefaultDebugDataFlags() const
{
    return mnDebugDataFlags;
}

/**
  \brief Tells whether new allocations get one debug record.
  \param debugDataFlag  The DebugDataId.
  \return               true if its flag is set.
*/
// not in the binary
inline bool GeneralAllocatorDebug::GetDefaultDebugDataFlag(unsigned int debugDataFlag) const
{
    return (mnDebugDataFlags & (1 << debugDataFlag)) != 0;
}

/**
  \brief Sets the debug data flags new allocations get.
  \param flags  The flags (bits by DebugDataId).
*/
// not in the binary
inline void GeneralAllocatorDebug::SetDefaultDebugDataFlags(unsigned int flags)
{
    mnDebugDataFlags = flags;
}

/**
  \brief Adds one debug record to those new allocations get.
  \param debugDataFlag  The DebugDataId.
*/
// not in the binary
inline void GeneralAllocatorDebug::SetDefaultDebugDataFlag(unsigned int debugDataFlag)
{
    mnDebugDataFlags = mnDebugDataFlags | (1 << debugDataFlag);
}

/**
  \brief Returns the group id new allocations are tagged with (kDebugDataIdGroup).
  \return  The group id.
*/
// not in the binary
inline int GeneralAllocatorDebug::GetCurrentGroupId() const
{
    return mnCurrentGroupId;
}

/**
  \brief Sets the group id new allocations are tagged with.
  \param nGroupId  The new group id.
  \return          The previous group id.
*/
// not in the binary
inline int GeneralAllocatorDebug::SetCurrentGroupId(int nGroupId)
{
    const int nPreviousGroupId = mnCurrentGroupId;
    mnCurrentGroupId = nGroupId;
    return nPreviousGroupId;
}

/**
  \brief Returns where a debug record goes by default: guard fill always in the block, the rest
         where the allocator's default says.
  \param id  The DebugDataId.
  \return    The location.
*/
// 0x830C7E08
inline GeneralAllocatorDebug::DebugDataLocation GeneralAllocatorDebug::GetDefaultDebugDataLocation(unsigned short id) const
{
    if (id == kDebugDataIdGuard)
        return kDebugDataLocationBlock;
    return mnDebugDataLocationDefault;
}

/**
  \brief Sets where debug data goes by default; separate storage needs the pointer table, so it
         turns on pointer validation (call it before any allocation).
  \param debugDataLocation  The location (kDebugDataLocationDefault changes nothing).
*/
// 0x830E0390
inline void GeneralAllocatorDebug::SetDefaultDebugDataLocation(DebugDataLocation debugDataLocation)
{
    if (debugDataLocation != kDebugDataLocationDefault)
    {
        mnDebugDataLocationDefault = debugDataLocation;
        if (debugDataLocation == kDebugDataLocationSeparate)
            SetOption(kOptionEnablePtrValidation, true);
    }
}

} // namespace Allocator
} // namespace EA

#endif // PPMALLOC_EAGENERALALLOCATORDEBUG_H
