// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DOGMA (Dynamically Organized General-purpose Memory Allocator): Apt's pool allocator, which
/// keeps a free list per allocation size in a main pool plus overflow pools.
/// Apt.lib shipped without debug info: this header was rebuilt from the binary, the Skate 1 PDB
/// types (moved here from the former global PDB type header), the Skate 2 PDB (Apt 2.07.01 dogmaallocator.h) and the
/// Apt 3.02.02 DogmaAllocator.h.
///
/// Every deallocation must pass the block's size (the allocator does not store it), which suits
/// C++ operator delete. Blocks too big for the pools go to the game's allocator and are tracked
/// as outside allocations.

#ifndef APT_DOGMAALLOCATOR_H
#define APT_DOGMAALLOCATOR_H

#if defined _MSC_VER
    #pragma once
#endif

/// Allocation statistics of one size class (12 bytes).
struct _AllocationDataPerSize
{
    unsigned int nAllocationCount;
    unsigned int nCurrentlyAllocated;
    unsigned int nMaxAllocatedAtAnyOneTime;
};

typedef struct _AllocationDataPerSize AllocationDataPerSize;

/// Header of a memory pool (16 bytes), placed at the start of the pool's own memory: the
/// allocatable bytes start at mPoolStart and are handed out from the front.
struct _DOGMA_MemPool
{
protected:
    _DOGMA_MemPool *mpNextPool;
    unsigned int mnPoolSize;
    unsigned int mnPoolFree;
    unsigned char mPoolStart;

public:
    /**
      \brief Makes a block of memory a pool (the pool has no constructor).
      \param pNextPool  The pool to chain this one to.
      \param nSize      Size of the whole block in bytes, header included.
    */
    // 0x839E2068
    void SetupPool(_DOGMA_MemPool *pNextPool, unsigned int nSize)
    {
        mnPoolFree = mnPoolSize = (nSize - sizeof(_DOGMA_MemPool) + 1);
        mpNextPool = pNextPool;
    }

    _DOGMA_MemPool *GetNextPool() const;

    /// \return  true if \a nBytes fit in the unused end of the pool.
    // 0x839E2080
    bool CanFitBytes(unsigned int nBytes) const
    {
        return (mnPoolFree >= nBytes);
    }

    /**
      \brief Takes bytes from the unused end of the pool.
      \param nBytes  Number of bytes.
      \return        The first of them.
    */
    // 0x839E2098
    void *ConsumeBytes(unsigned int nBytes)
    {
        unsigned int nOldFree = mnPoolFree;
        mnPoolFree -= nBytes;
        return &(&mPoolStart)[mnPoolSize - nOldFree];
    }

    /// \return  The first allocatable byte of the pool (allocated or not).
    // 0x839E20B8
    void *GetFirstItem()
    {
        return &mPoolStart;
    }

    /// \return  true if \a ptr lies in the part of this pool handed out so far.
    // 0x839E20C0
    bool PtrIsInThisPool(const void *ptr) const
    {
        if (ptr >= &mPoolStart && ptr < &((&mPoolStart)[mnPoolSize - mnPoolFree]))
            return true;
        else
            return false;
    }

    /// \return  The bytes handed out from this pool (without the header).
    // 0x839E20F8
    unsigned int GetBytesUsed()
    {
        return mnPoolSize - mnPoolFree;
    }
};

typedef struct _DOGMA_MemPool DOGMA_MemPool;

/// The pool manager (60 bytes): the free list heads per size (multiples of the minimum size up to
/// mnMaxSizeAllocation), the chain of pools, the outside allocations and the counters.
class DOGMA_PoolManager
{
public:
    /// Header in front of an allocation made outside the pools (8 bytes): the doubly linked list
    /// of outside allocations, so they can be reported and walked.
    struct _OutsideAllocationT
    {
        DOGMA_PoolManager::_OutsideAllocationT *pNext;
        DOGMA_PoolManager::_OutsideAllocationT *pPrev;
    private:
        unsigned char returnedMemory[1];

    public:
        /// \return  The memory handed to the caller (after the header).
        // 0x839E2108
        void *GetReturnedPointer()
        {
            return &returnedMemory[0];
        }

        /// \return  Size of the header in front of the returned memory.
        // 0x839E2110
        static unsigned int GetStructOverHead()
        {
            return 2 * sizeof(_OutsideAllocationT *);
        }

        /// \return  The header of the outside allocation whose returned memory is \a pReturned.
        // 0x839E2118
        static DOGMA_PoolManager::_OutsideAllocationT *GetStructPointerFromReturnedPointer(const void *pReturned)
        {
            return (_OutsideAllocationT *)(((unsigned char *)pReturned) - GetStructOverHead());
        }
    };

    typedef DOGMA_PoolManager::_OutsideAllocationT OutsideAllocationT;
protected:
    unsigned int **mpaFirstFreeBySize;
    _DOGMA_MemPool *mpFirstPool;
    const unsigned int mnOverflowPoolSize;
    const unsigned int mnMaxSizeAllocation;
    unsigned int mnOffsetToStoreNext;
    unsigned int mnOffsetToStoreSize;
    unsigned int mnMinimumAllocationSize;
    unsigned int mbStoreFreeBlockSize;
    unsigned int mbTrackOutsideAllocations;
    DOGMA_PoolManager::_OutsideAllocationT *mpFirstOutSideAllocation;
public:
    unsigned int mnItemsAllocated;
    unsigned int mnItemsFreed;
    unsigned int mnBytesAllocated;
    unsigned int mnBytesInFreeLists;
    _AllocationDataPerSize *mpaAllocDataPerSize;

    static void *operator new(unsigned int);

    static void operator delete(void *, unsigned int);

    static void *operator new[](unsigned int);

    static void operator delete[](void *);

    DOGMA_PoolManager(unsigned int, unsigned int, unsigned int, unsigned int, unsigned char, bool, unsigned char, bool);

    ~DOGMA_PoolManager();

    void *Allocate(unsigned int);

    bool Deallocate(void *, unsigned int);

    unsigned int GetTotalBytesUsed();

    void *GetFirstOutsideAllocation();

    void *GetNextOutsideAllocation(const void *);

protected:
    void *ConsumeFreeBlockBySize(unsigned int);

    void AddFreeBlockBySize(void *, unsigned int);

    unsigned int ToNextValidSize(unsigned int);

public:
    void *SizeVerifyAllocate(unsigned int);

    bool SizeVerifyDeallocate(void *, unsigned int);
};

#endif // APT_DOGMAALLOCATOR_H
