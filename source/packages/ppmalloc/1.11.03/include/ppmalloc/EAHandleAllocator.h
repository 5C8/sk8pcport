// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PPMalloc's HandleAllocator: relocatable, handle-based allocations on top of a GeneralAllocator.
///
/// The library shipped without debug info, so this file was rebuilt from the binary. The class is
/// the Skate 2 PDB's (PPMalloc 1.13.01; 88 bytes, the layout the Skate 1 code uses); names, comments
/// and default arguments follow the PPMalloc 1.23.04 reference as far as this version matches
/// (HandleInfo's bit-fields are 15/8/8/1 bits wide as in the Skate 2 PDB and the code, not the
/// reference's 15/7/8/2; no private copy constructor or assignment, no CharHandleInfo union).

#ifndef PPMALLOC_EAHANDLEALLOCATOR_H
#define PPMALLOC_EAHANDLEALLOCATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ppmalloc/internal/dllinfo.h"
#include "ppmalloc/EAGeneralAllocator.h"
#include "ppmalloc/eafixedallocator.h"
#include <stddef.h>

namespace EA {
namespace Allocator {

/// Implements a handle-based layer on top of GeneralAllocator: a Handle points to a HandleInfo
/// that holds the current address of the data, which may move while the handle is unlocked.
class PPM_API HandleAllocator
{
public:
    typedef void *Handle; /// Identifies allocated memory. A handle with a value of zero is invalid.

    enum CompactionLevel
    {
        kCompactionLevelNone,  /// No compaction.
        kCompactionLevelMinor, /// Small but quick compaction.
        kCompactionLevelMajor  /// Large but slower compaction.
    };

    enum CompactionStrategy
    {
        kCompactionStrategyNone,
        kCompactionStrategyLow,    /// Attempt to compact memory downward in address space.
        kCompactionStrategyHigh,   /// Attempt to compact memory upward in address space.
        kCompactionStrategyDefault /// Use the default strategy.
    };

    /// Constructs the HandleAllocator with the given GeneralAllocator, which may be NULL to
    /// postpone initialization until Init.
    HandleAllocator(EA::Allocator::GeneralAllocator *pGeneralAllocator = NULL, size_t nInitialHandleCount = 256);

    /// Shuts the HandleAllocator down (does not shut down the GeneralAllocator).
    virtual ~HandleAllocator();

    /// Initializes the HandleAllocator with a GeneralAllocator (which may serve other uses too).
    virtual bool Init(EA::Allocator::GeneralAllocator *pGeneralAllocator, size_t nInitialHandleCount = 256);

    /// Returns the HandleAllocator to its newly constructed state.
    virtual bool Shutdown();

    /// Allocates a block of the given size. Returns a valid handle or zero.
    virtual Handle Malloc(size_t nSize);

    /// Allocates a block of the given size, alignment and alignment offset. Returns a valid handle or zero.
    virtual Handle MallocAligned(size_t nSize, size_t nAlignment, size_t nAlignmentOffset = 0);

    /// Allocates a block as the standard calloc function does. Returns a valid handle or zero.
    virtual Handle Calloc(size_t nElementCount, size_t nElementSize);

    /// Reallocates the block of a handle (whose lock count is not changed). On failure the handle
    /// keeps referring to the previous memory.
    virtual bool Realloc(Handle h, size_t nNewSize);

    /// Releases the memory of the handle and the handle itself. The handle should be unlocked.
    virtual void Free(Handle h);

    /// Returns the handle's data and locks it in place until Unlock. Locks are cumulative, up to
    /// kMaxLockCount.
    virtual void *Lock(Handle h);

    /// Unlocks a handle to match a Lock call. More Unlocks than Locks are ignored.
    virtual void Unlock(Handle h);

    /// Attempts to relocate the block of an unlocked handle to a more desirable location. Returns
    /// true if the handle could be relocated.
    virtual bool CompactHandle(Handle h, CompactionStrategy strategy = kCompactionStrategyDefault);

    /// Attempts to compact all handles.
    virtual void Compact(CompactionLevel level = kCompactionLevelMajor, CompactionStrategy strategy = kCompactionStrategyDefault);

    /// Returns true if the given handle is currently valid.
    virtual bool ValidateHandle(Handle h);

    /// Returns the handle whose data is pData (as Lock returned it), or NULL. Slow; for debugging.
    virtual Handle GetHandleFromAddress(const void *pData);

    /// Returns the current lock count of a handle.
    virtual unsigned GetLockCount(Handle h);

    /// Runtime Options
    enum Option
    {
        kOptionNone,              /// Placeholder for no options.
        kOptionEnableThreadSafety /// If non-zero, enables thread safety (the GeneralAllocator must have it too), else disables it.
    };

    /// Sets a runtime option.
    virtual void SetOption(Option option, int nValue);

protected:
    static void *CoreAllocationFunction(size_t nSize, void *pContext);
    static void CoreFreeFunction(void *pCore, void *pContext);

    enum { kMaxLockCount = ((1 << 15) - 1) };

    /// What a Handle points to: the current address of the data and its lock count.
    struct HandleInfo
    {
        void *mpData; /// Current pointer to the allocation.
        struct
        {
            int mnLockCount : 15;       /// Lock count. When zero, the data is relocatable.
            int mnAlignment : 8;        /// Alignment, for MallocAligned.
            int mnAlignmentOffset : 8;  /// Alignment offset, for MallocAligned.
            int mbHigh : 1;             /// If true, the handle's CompactionStrategy is kCompactionStrategyHigh.
        } mBitfield;
    };

    /// The fixed allocator of the HandleInfos, which can iterate over them.
    class PPM_API FixedAllocatorEx : public FixedAllocator<HandleInfo, 0>
    {
    public:
        // 0x830E0268
        FixedAllocatorEx() : FixedAllocator<HandleInfo, 0>(512) {} // 512 handles per core block.
        // (0x830D5F70: the implicit ~FixedAllocatorEx, compiler-generated.)

        HandleInfo *FindHandleInfo(const void *pData);
        bool ValidateAddress(const Handle h);

        void *BeginGetNext();
        HandleInfo *GetNext(void *pContext);
        void EndGetNext(void *pContext);

    protected:
        /// Where an iteration (BeginGetNext, GetNext) is.
        struct IterationContext
        {
            CoreBlock *mpCurrentCoreBlock;
            HandleInfo *mpCurrentHandleInfo;
        };

        IterationContext mIterationContext;
    };

protected:
    int mnHandleCount;
    FixedAllocatorEx mHandleInfoAllocator;
    GeneralAllocator *mpGeneralAllocator;
    void *mpMutex;
    char mpMutexData[32]; /// Memory the mutex is made in (so it needs no heap).
};

} // namespace Allocator
} // namespace EA

#endif // PPMALLOC_EAHANDLEALLOCATOR_H
