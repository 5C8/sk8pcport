// (c) Electronic Arts. All Rights Reserved.

/// \file
/// MixerMemBase: base of the Nicotine mixer's classes, whose memory comes from the mixer's resource allocator.
/// The library shipped without debug info, so this header was rebuilt from the binary (names from the
/// Skate 2 PDB, Nicotine 1.02.00).

#ifndef NICOTINE_MIXERMEMBASE_HPP
#define NICOTINE_MIXERMEMBASE_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/resource/resourceallocator.h"

/// Base of the mixer's classes: new and delete go through the allocator IDynamicMixer::CreateInstance
/// sets (MAP_CREATE_PARAMS::MixerAllocator), with 16-byte alignment and the caller's block name.
class MixerMemBase
{
public:
    static rw::IResourceAllocator *pAllocator;

    // 0x831C0168
    static void SetAllocator(rw::IResourceAllocator *pResourceAllocator)
    {
        pAllocator = pResourceAllocator;
    }

    // 0x831C3578
    static rw::IResourceAllocator *GetAllocator()
    {
        return pAllocator;
    }

    /**
      \brief Allocates a 16-byte aligned block from the mixer's allocator.
      \param size        Size of the block in bytes.
      \param debug_name  Name of the block for allocation tracking.
      \param bfromtop    Allocate from the top of the heap (ignored: the allocator decides).
      \return            The block.
    */
    // 0x831C3010
    static void *Alloc(unsigned int size, const char *debug_name, bool bfromtop)
    {
        return pAllocator->AllocateMemoryResource(size, 16, debug_name);
    }

    // 0x831C0538
    static void *operator new(unsigned int size, const char *debug_name)
    {
        return pAllocator->AllocateMemoryResource(size, 16, debug_name);
    }

    // 0x831C21B8
    static void *operator new[](unsigned int size, const char *debug_name)
    {
        return pAllocator->AllocateMemoryResource(size, 16, debug_name);
    }

    // 0x831C0380
    static void operator delete(void *pMem)
    {
        pAllocator->Free(pMem);
    }

    // 0x831C1CE0
    static void operator delete[](void *pMem)
    {
        pAllocator->Free(pMem);
    }
};

#endif // NICOTINE_MIXERMEMBASE_HPP
