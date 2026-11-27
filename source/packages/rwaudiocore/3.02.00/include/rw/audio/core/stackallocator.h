// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::StackAllocator: the system's downward-growing scratch memory stack, and StackMemoryHandle.
/// The library shipped without debug info, so this file was rebuilt from the binary: the layouts and names come
/// from the Skate 2 PDB (rwaudiocore 4.04.00; its SetLowerLimit is left out, Skate 1 never emitted it), the file
/// name from Skate It (stackallocator.h; Init at line 64, Alloc at 138 there); parameter names are reconstructions.

#ifndef RW_AUDIO_CORE_STACKALLOCATOR_H
#define RW_AUDIO_CORE_STACKALLOCATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/audio/core/private/pbase.h"

namespace rw {
namespace audio {
namespace core {

class System;

/// One allocation from a StackAllocator: the memory, and the stack top before it (what Free restores).
struct StackMemoryHandle
{
    void *pMem;

    /// Clears the handle (so that a handle a path never allocates with is not read uninitialized).
    // 0x831414E8
    void AvertWarning()
    {
        pMem = 0;
        pLastTop = 0;
    }

private:
    friend class StackAllocator;

    unsigned int pLastTop;
};

/// Scratch memory stack of the audio system (System::mpStackAllocator, placement-constructed zeroed by the System
/// constructor): allocations of whole 128-byte units grow down from the upper limit, and each Free returns the top
/// to where it was before the matching Alloc, so allocations are released in reverse order.
class StackAllocator
{
public:
    static const int ALLOC_ALIGNMENT_SIZE = 128;

    /**
      \brief Sets the memory the stack works in and empties it.
      \param pLowerLimit  Start of the memory (rounded up to ALLOC_ALIGNMENT_SIZE).
      \param pUpperLimit  End of the memory (rounded down to ALLOC_ALIGNMENT_SIZE); the stack grows down from it.
      \param pSystem      The system the stack belongs to.
    */
    // 0x8316BF38
    void Init(void *pLowerLimit, void *pUpperLimit, System *pSystem)
    {
        mpSystem = pSystem;
        mpUpperLimit = AlignDown(reinterpret_cast<uintptr_t>(pUpperLimit), ALLOC_ALIGNMENT_SIZE);
        mpTop = mpUpperLimit;
        mpLowerLimit = AlignUp(reinterpret_cast<uintptr_t>(pLowerLimit), ALLOC_ALIGNMENT_SIZE);
    }

    /**
      \brief Takes memory from the top of the stack.
      \param pHandle  Receives the memory and the previous top, for Free.
      \param size     Bytes wanted (rounded up to ALLOC_ALIGNMENT_SIZE).
    */
    // 0x8316BF68
    void Alloc(StackMemoryHandle *pHandle, int size)
    {
        pHandle->pLastTop = mpTop;
        mpTop -= AlignUp(size, ALLOC_ALIGNMENT_SIZE);
        pHandle->pMem = reinterpret_cast<void *>(mpTop);
    }

    /**
      \brief Returns the stack top to where it was before the handle's allocation.
      \param pHandle  The handle Alloc filled.
    */
    // 0x831414F8
    void Free(StackMemoryHandle *pHandle)
    {
        mpTop = pHandle->pLastTop;
    }

private:
    System *mpSystem;
    unsigned int mpUpperLimit;
    unsigned int mpLowerLimit;
    unsigned int mpTop;
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_STACKALLOCATOR_H
