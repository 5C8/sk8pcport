// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PPMalloc's SmallObjectAllocator: a heap for small objects made of fixed-size pools.
///
/// The library shipped without debug info, so this file was rebuilt from the binary. The class is
/// the Skate 2 PDB's (PPMalloc 1.13.01), whose layout the Skate 1 code uses (124 bytes; the pool
/// index table is a 64-byte array inside the object, not the 1.23.04 reference's allocated table);
/// names, comments and default arguments follow the 1.23.04 reference as far as this version
/// matches. The static constants carry their values in the class (the code uses them as
/// immediates; their storage is in EASmallObjectAllocator.cpp, .rdata 0x82268164-0x82268174).

#ifndef PPMALLOC_EASMALLOBJECTALLOCATOR_H
#define PPMALLOC_EASMALLOBJECTALLOCATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ppmalloc/internal/dllinfo.h"
#include "ppmalloc/internal/shared.h"
#include <stddef.h>

namespace EA {
namespace Allocator {

/// SmallObjectAllocator
///
/// Implements a memory heap tailored for small objects: an array of Pools, each handing out Chunks
/// of one size from CoreBlocks it gets through a user-supplied core allocation function.
///
/// This class has no internally provided thread safety. It does not forward allocations it cannot
/// serve (sizes above the largest pool) to another allocator; the user wraps it to do that.
///
/// Example usage:
///     SmallObjectAllocator soa;
///     soa.Init(SmallObjectAllocator::Parameters(), pSomeAllocationFunction, pSomeFreeFunction, pSomeContext);
///     void* p = soa.Malloc(17);
///     soa.Free(p);
///     soa.Shutdown();
class PPM_API SmallObjectAllocator
{
public:
    enum Const
    {
        kMinAlignment     =     8, /// Min alignment the user can be guaranteed. Larger pools can and will guarantee larger alignments.
        kMinPoolSize      =     8, /// The min size of Chunks that are returned to users.
        kMaxPoolSize      = 65535, /// The max size of Chunks that are returned to users (and thus the largest possible allocation size).
        kMinPoolIncrement = kMinPoolSize, /// Successive pools must be of at least this increment larger in allocation size.
        kMaxPoolCount     =    32  /// The maximum number of pools possible.
    };

    enum Default
    {
        kDefaultPoolCount         = 16,
        kDefaultPoolIncrement     =  8,
        kDefaultCoreBlockCapacity = 32, /// CoreBlock defaults are specified in terms of capacity instead of size.
        kDefaultMinAlignment      =  8,
        kDefaultMaxAlignment      = 64,
        kDefaultMaxMallocWaste    = 12,
        kDefaultMaxPoolSize       = kDefaultPoolCount * kDefaultPoolIncrement
    };

    /// Parameters
    /// Configures SmallObjectAllocator. The default constructor sets the values of enum Default.
    struct PPM_API Parameters
    {
        unsigned int mnPoolCount;                     /// The number of Pools, each of increasing allocation capacity. Must be <= kMaxPoolCount.
        unsigned int mnPoolSize[kMaxPoolCount];       /// The size of each pool. mnPoolSize[n] must be >= mnPoolSize[n-1].
        unsigned int mnCoreBlockSize[kMaxPoolCount];  /// The CoreBlock size in bytes used by each Pool.
        unsigned int mnMinAlignment;                  /// Min alignment for all user allocated chunks. Must be a power of two.
        unsigned int mnMaxMallocWaste;                /// Max space the user is willing to waste within a user allocated chunk.
        unsigned int mnMaxMallocSize;                 /// Max size for an allocation; a calculated value returned by GetParameters.
        void *mpPoolMemory;                           /// Memory for the mnPoolCount pools (kPoolSize * mnPoolCount bytes, kPoolAlignment aligned), or NULL to allocate it through the CoreAllocationFunction.

        Parameters();
    };

    /// GetCoreBlockSizeFromCapacity
    /// Returns the CoreBlock size that holds nCoreBlockCapacity chunks of nPoolSize bytes; useful
    /// for the Parameters::mnCoreBlockSize fields.
    static unsigned int GetCoreBlockSizeFromCapacity(unsigned int nCoreBlockCapacity, unsigned int nPoolSize);

    /// GetCoreBlockCapacityFromSize
    /// Returns how many chunks of nPoolSize bytes a CoreBlock of nCoreBlockSize bytes holds.
    static unsigned int GetCoreBlockCapacityFromSize(unsigned int nCoreBlockSize, unsigned int nPoolSize);

    /// CoreAllocationFunction
    /// Allocates the CoreBlocks that fund the pools (and the pool array if the user supplies none).
    /// The alignment requested is the pool's chunk alignment; the alignment offset is the size of
    /// the CoreBlock header, so that the chunk data that follows it is aligned.
    typedef void *(*CoreAllocationFunction)(SmallObjectAllocator *pAllocator, size_t nSize, size_t nAlignment, size_t nAlignmentOffset, void *pContext);

    /// CoreFreeFunction
    /// Frees memory allocated by CoreAllocationFunction.
    typedef void (*CoreFreeFunction)(SmallObjectAllocator *pAllocator, void *pCoreBlock, void *pContext);

public:
    /// Default constructs SmallObjectAllocator; Init must follow.
    SmallObjectAllocator();

    /// Constructs and Inits the allocator with the given parameters and callback functions.
    SmallObjectAllocator(const Parameters &parameters, CoreAllocationFunction pAllocationFunction = NULL,
                         CoreFreeFunction pFreeFunction = NULL, void *pContext = NULL);

    /// Shuts down the allocator if not already shut down.
    ~SmallObjectAllocator();

    /// Init
    /// Sets up the allocator with the given parameters. If parameters.mpPoolMemory is NULL, the
    /// pool array is allocated through the CoreAllocationFunction (which must then be set).
    bool Init(const Parameters &parameters, CoreAllocationFunction pAllocationFunction = NULL,
              CoreFreeFunction pFreeFunction = NULL, void *pContext = NULL);

    /// Shutdown
    /// Frees all CoreBlocks and the pool array if it was allocated, returning the allocator to its
    /// state prior to Init.
    bool Shutdown();

    /// SetCoreAllocationFunction
    /// Sets the callbacks that allocate and free CoreBlocks (and pool memory).
    void SetCoreAllocationFunction(CoreAllocationFunction pCoreAllocationFunction,
                                   CoreFreeFunction pCoreFreeFunction, void *pCoreBlockAllocationContext);

    /// GetParameters
    /// Returns the parameters set during initialization; returns false if not initialized.
    bool GetParameters(Parameters &parameters);

    /// Malloc
    /// Returns a block of the given size and of kMinAlignment, or NULL if memory is exhausted or
    /// the size is beyond the largest pool.
    void *Malloc(size_t nSize);

    /// MallocAligned
    /// Returns a block of the given size and alignment, or NULL. Slower than Malloc: it searches
    /// the free chunks for an appropriately aligned one.
    void *MallocAligned(size_t nSize, size_t nAlignment);

    /// Realloc
    /// Reallocates p to nNewSize. Returns the new memory (p itself if its chunk already fits), or
    /// NULL if allocation failed (p is then not freed). nOldSize must be given for a p this
    /// allocator does not recognize.
    void *Realloc(void *p, size_t nNewSize, size_t nOldSize = 0);

    /// Free
    /// Frees p. A non-zero nSize (the allocated size) makes the lookup of its pool faster.
    void Free(void *p, size_t nSize = 0);

    /// GetUsableSize
    /// Returns the number of usable bytes of the block p (its chunk size), or (size_t)-1 if p is
    /// not recognized.
    size_t GetUsableSize(const void *p, size_t nSize = 0) const;

    /// Runtime Options
    enum Option
    {
        kOptionNone                = 0,
        kOptionMaxChunkWaste       = 1,  /// The maximum allowable wasted space within memory returned to the user. Can be set at any time.
        kOptionGuardFill           = 2,  /// Guard fill bytes appended to allocated memory. Not implemented.
        kOptionPagedCoreBlockSize  = 3,  /// If non-zero, all CoreBlocks are within one page of this (power of two) alignment, so a pointer's CoreBlock is found by masking. Set before any Malloc.
        kOptionAutoShrinkAll       = 4,  /// If non-zero, pools free their CoreBlocks that become unused. Can be set at any time.
        kOptionAutoShrinkPoolBegin = 100 /// Same as kOptionAutoShrinkAll for one pool: kOptionAutoShrinkPoolBegin + 3 refers to pool[3].
    };

    /// SetOption
    /// Sets one of enum Option (an int, so that subclasses can extend the set).
    void SetOption(int option, int nValue);

    /// AssertionFailureInfo
    /// Struct passed to the user upon assertion failure.
    struct AssertionFailureInfo
    {
        const SmallObjectAllocator *mpAllocator; /// The allocator the assertion is associated with.
        const char *mpExpression;                /// The assertion expression that failed.
        int mnErrorId;                           /// One of enum GAError or a user-defined id.
        const char *mpDescription;               /// A description of the assertion failure.
        const void *mpData;                      /// The user allocation the assertion is associated with, or NULL.
        const void *mpExtra;                     /// Other information related to the failure.
    };

    /// SetAssertionFailureFunction
    /// Sets the callback that traps assertion failures. It must not modify the allocator.
    typedef void (*AssertionFailureInfoFunction)(AssertionFailureInfo *pAssertionFailureInfo, void *pContext);
    void SetAssertionFailureFunction(AssertionFailureInfoFunction pAssertionFailureFunction, void *pContext);

    /// AssertionFailure
    /// Triggers an assertion failure (calls the assertion failure function, if any).
    void AssertionFailure(const char *pExpression, int nErrorId = kGAErrorUnknown, const char *pDescription = NULL,
                          const void *pData = NULL, const void *pExtra = NULL) const;

    /// AddressType
    /// Categorizes pointers for ValidateAddress.
    enum AddressType
    {
        kAddressTypeOwned     = -1, /// The memory is owned by the allocator; it may be allocated or free.
        kAddressTypeAllocated =  0, /// The memory is within an allocated block.
        kAddressTypeSpecific  =  1  /// The pointer is an allocated block itself.
    };

    /// ValidateAddress
    /// Returns pAddress (kAddressTypeOwned) or its chunk if the address is valid, else NULL.
    const void *ValidateAddress(const void *pAddress, int addressType = kAddressTypeAllocated) const;

    /// HeapValidationLevel
    /// Levels of extensiveness for ValidateHeap.
    enum HeapValidationLevel
    {
        kHeapValidationLevelNone,
        kHeapValidationLevelBasic,
        kHeapValidationLevelDetail,
        kHeapValidationLevelFull
    };

    /// ValidateHeap
    /// Checks the heap for errors; returns true if there are none.
    bool ValidateHeap(HeapValidationLevel heapValidationLevel = kHeapValidationLevelBasic);

    /// BlockType
    /// Used in memory reports.
    enum BlockType
    {
        kBlockTypeNone      =  0,
        kBlockTypeInvalid   =  1, /// The block information is invalid.
        kBlockTypeAllocated =  2, /// The block is allocated.
        kBlockTypeFree      =  4, /// The block is not allocated.
        kBlockTypeCore      =  8, /// The block is a core area.
        kBlockTypeInternal  = 16, /// The block is internal, allocated by the allocator itself.
        kBlockTypeAll       = 31  /// All of the above.
    };

    /// SetTraceFunction
    /// Sets where traces go (by default TraceFunctionDefault, the debugger output).
    typedef void (*TraceFunction)(const char *pTraceText, void *pContext);
    void SetTraceFunction(TraceFunction pTraceFunction, void *pContext);

    /// TraceAllocatedMemory
    /// Writes a line per block of the given types to pTraceFunction (or the member trace function).
    void TraceAllocatedMemory(TraceFunction pTraceFunction = NULL, void *pTraceFunctionContext = NULL,
                              int nBlockTypeFlags = kBlockTypeAllocated);

    /// One block of a report.
    struct BlockInfo
    {
        const char *mpCore;  /// CoreBlock which mpData belongs to.
        size_t mnCoreSize;   /// The size of the CoreBlock (including its user data).
        void *mpData;        /// The user data within this block.
        size_t mnDataSize;   /// The size of the block (>= user requested size).
        char mBlockType;     /// One of enum BlockType.
    };

    /// The iteration state of a report (ReportBegin, ReportNext, ReportEnd).
    struct ReportContext
    {
        int mnBlockTypeFlags;    /// Block type flags filter to apply. See enum BlockType.
        const void *mpPool;      /// Current Pool.
        const void *mpCoreBlock; /// Current CoreBlock.
        const void *mpChunk;     /// Current Chunk.
        BlockInfo mBlockInfo;    /// Information about the currently iterated block.
    };

    ReportContext *ReportBegin(ReportContext *pReportContext, int nBlockTypeFlags = kBlockTypeAll);
    const BlockInfo *ReportNext(ReportContext *pReportContext, int nBlockTypeFlags = kBlockTypeAll);
    void ReportEnd(ReportContext *pReportContext);

protected:
    static const unsigned int kPoolIndexInvalid = 0xffffffff;
    static const int kPoolIndexTableIncrement = kMinPoolIncrement; // Must be <= kMinPoolSize and signed.
    static const unsigned int kPoolIndexCountMax = 64;             // Entries of mPoolIndexTable.

    struct Chunk;
    struct CoreBlock;
    struct CoreBlockList;
    struct Pool;

    /// Chunk
    /// What is returned to the user (who sees it as void* of some size >= sizeof(Chunk)). Free
    /// Chunks are linked through their first word.
    struct Chunk
    {
        Chunk *mpNext;
    };

    /// CoreBlock
    /// A contiguous slab of memory divided into Chunks of one size, owned by one Pool.
    struct PPM_API CoreBlock
    {
        CoreBlock *mpPrev;             /// Previous CoreBlock in the doubly-linked list.
        CoreBlock *mpNext;             /// Next CoreBlock; the list is not circular (the last one has NULL).
        Chunk *mpChunkData;            /// Where the Chunk data is within mData[].
        Chunk *mpChunkList;            /// Singly-linked list of free Chunks.
        Pool *mpPool;                  /// The Pool this CoreBlock is owned by.
        unsigned int mnSize;           /// Size of this CoreBlock, including the mData[] memory at the end.
        unsigned int mnFreeChunkCount; /// Count of free Chunks in this CoreBlock.
        unsigned short mnChunkSize;    /// Size of the Chunks.
        unsigned short mnChunkCount;   /// Total count (free + allocated) of Chunks in this CoreBlock.
        unsigned char mData[4];        /// Actual data size will be >= this size.

        bool Contains(const void *p) const;
        Chunk *GetChunk(const void *p);
        bool IsChunkFree(const Chunk *pChunk) const;
        void RemoveChunk(const Chunk *pChunk, Chunk *pPrev);
    };

    /// CoreBlockList
    /// A list of CoreBlocks ordered so that the front ones have the most free Chunks.
    struct PPM_API CoreBlockList
    {
        CoreBlockList();

        bool Contains(const CoreBlock *pCoreBlock) const;
        void PushFront(CoreBlock *pCoreBlock);
        void InsertBefore(CoreBlock *pCoreBlock, CoreBlock *pCoreBlockNext);
        void InsertAfter(CoreBlock *pCoreBlock, CoreBlock *pCoreBlockPrev);
        void Remove(CoreBlock *pCoreBlock);
        void AdjustCoreBlockPositionMalloc(CoreBlock *pCoreBlock);
        void AdjustCoreBlockPositionFree(CoreBlock *pCoreBlock);

        CoreBlock *mpCoreBlockFirst; /// First CoreBlock in a doubly-linked (not circular) list.
    };

    /// Pool
    /// Supplies Chunks of one size from one or more CoreBlocks.
    struct PPM_API Pool
    {
        Pool();

        CoreBlockList mCoreBlockList;   /// The CoreBlocks of this Pool, from most to least free space.
        CoreBlock *mpCoreBlockCurrent;  /// The CoreBlock allocations come from: the one with the least free space that still has some.
        unsigned int mnChunkSize;       /// Size of each Chunk.
        unsigned int mnChunkAlignment;  /// Alignment of Chunks in this Pool.
        unsigned int mnCoreBlockSize;   /// Size of a CoreBlock in bytes.
        bool mbAutoShrink;              /// If enabled, CoreBlocks that become unused are freed.
    };

public:
    // Down here because they depend on Pool.
    static const unsigned int kPoolSize = sizeof(Pool);
    static const unsigned int kPoolAlignment = __alignof(Pool);

protected:
    void Construct();
    void *AllocatePoolMemory(unsigned int poolCount);
    void FreePoolMemory(void *pPoolMemory);
    CoreBlock *AllocateCoreBlock(unsigned int nSize, unsigned int nMinChunkAlignment);
    void FreeCoreBlock(CoreBlock *pCoreBlock);
    CoreBlock *GrowPool(Pool *pPool);
    bool ChunkMatchesBlockType(const CoreBlock *pCoreBlock, const Chunk *pChunk, int nBlockTypeFlags, bool &bChunkIsAllocated);
    const Chunk *GetAllocationInfo(const void *p, size_t nSize, Pool *&pPool, CoreBlock *&pCoreBlock) const;
    static void AssertionFailureFunctionDefault(AssertionFailureInfo *pAssertionFailureInfo, void *pContext);

protected:
    Pool *mPoolArray;                                  /// Array of Pool[mnPoolCount].
    unsigned int mnPoolCount;                          /// In the range [1, kMaxPoolCount].
    bool mbPoolAllocated;                              /// True if mPoolArray was allocated by us instead of provided by the user.
    unsigned int mnCoreBlockAlignmentMask;             /// Non-zero if all CoreBlocks are within one page of this alignment (kOptionPagedCoreBlockSize).
    unsigned int mnMaxMallocSize;                      /// The largest pool's chunk size.
    unsigned char mPoolIndexTable[kPoolIndexCountMax]; /// mPoolIndexTable[(size - 1) / kPoolIndexTableIncrement] == pool index.
    unsigned int mnMinAlignment;                       /// The minimum alignment for any user allocated memory.
    unsigned int mnMaxMallocWaste;                     /// The most memory within a Chunk the user is willing to waste.

    CoreAllocationFunction mpCoreAllocationFunction;
    CoreFreeFunction mpCoreFreeFunction;
    void *mpCoreAllocationContext;

    AssertionFailureInfoFunction mpAssertionFailureFunction;
    void *mpAssertionFailureFunctionContext;

    TraceFunction mpTraceFunction;
    void *mpTraceFunctionContext;
    unsigned char mcTraceFieldDelimiter;  /// Delimits fields in an allocation trace ('\t').
    unsigned char mcTraceRecordDelimiter; /// Delimits records in an allocation trace ('\n').
};


/**
  \brief Tells whether p is within this CoreBlock's chunk data.
*/
// 0x830CCA10
inline bool SmallObjectAllocator::CoreBlock::Contains(const void *p) const
{
    return (((size_t)p >= (size_t)mpChunkData) && ((size_t)p < ((size_t)this + (size_t)mnSize)));
}

/**
  \brief Returns the Chunk that p points into.
*/
// 0x830CCA40
inline SmallObjectAllocator::Chunk *SmallObjectAllocator::CoreBlock::GetChunk(const void *p)
{
    return (Chunk *)((size_t)mpChunkData + ((((size_t)p - (size_t)mpChunkData) / mnChunkSize) * mnChunkSize));
}

/**
  \brief Unlinks pChunk from the free list.
  \param pPrev  The free Chunk before it, or NULL if it is the first.
*/
// 0x830CCA60
inline void SmallObjectAllocator::CoreBlock::RemoveChunk(const Chunk *pChunk, Chunk *pPrev)
{
    if (pPrev)
        pPrev->mpNext = pChunk->mpNext;
    else
        mpChunkList = pChunk->mpNext;
}

/**
  \brief Frees the pool array through the core free function.
*/
// 0x830CCA80
inline void SmallObjectAllocator::FreePoolMemory(void *pPoolArray)
{
    mpCoreFreeFunction(this, pPoolArray, mpCoreAllocationContext);
}

/**
  \brief Frees a CoreBlock through the core free function.
*/
// 0x830CCA90
inline void SmallObjectAllocator::FreeCoreBlock(CoreBlock *pCoreBlock)
{
    mpCoreFreeFunction(this, pCoreBlock, mpCoreAllocationContext);
}

} // namespace Allocator
} // namespace EA

#endif // PPMALLOC_EASMALLOBJECTALLOCATOR_H
