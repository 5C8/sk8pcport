// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ITaggedAllocator: allocator interface that is both an ICoreAllocator and a tagged IAllocator.

#ifndef EXT_INCLUDE_COREALLOCATOR_ITAGGEDALLOCATOR_H
#define EXT_INCLUDE_COREALLOCATOR_ITAGGEDALLOCATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "coreallocator/icoreallocator_interface.h"
#include "ext-include/allocator/iallocator.h"

namespace EA {

struct TagValuePair;

namespace Allocator {

/// Allocator interface implementing both ICoreAllocator (name/flags/alignment Alloc) and IAllocator
/// (tag list Alloc, reference counting); Lion's particle allocators (LionRECAllocator,
/// cParticleStatsAllocator) derive from it.
class ITaggedAllocator : public ICoreAllocator, public IAllocator
{
public:
    // Source order (the PDB lists overloads last declared first). All three override base
    // virtuals, so their order does not change the vtables.
    virtual void *Alloc(unsigned int size, const char *name, unsigned int flags) = 0;

    virtual void *Alloc(unsigned int size, const char *name, unsigned int flags, unsigned int align, unsigned int alignOffset) = 0;

    virtual void *Alloc(unsigned int size, const EA::TagValuePair &tags) = 0;

    virtual void Free(void *block, unsigned int size) = 0;

    virtual void Validate() = 0;

    // 0x831D41E8: inline (LionRECAllocator's constructor inlines it).
    ITaggedAllocator()
    {
    }

    // 0x831D3868: inline (LionRECAllocator's destructor inlines it).
    virtual ~ITaggedAllocator()
    {
    }
};

} // namespace Allocator
} // namespace EA

#endif // EXT_INCLUDE_COREALLOCATOR_ITAGGEDALLOCATOR_H
