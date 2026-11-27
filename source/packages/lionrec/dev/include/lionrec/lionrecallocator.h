// (c) Electronic Arts. All Rights Reserved.

/// \file
/// LionRECAllocator: the allocator the Lion particle renderer (LionRECRender) allocates through.

#ifndef LIONREC_LIONRECALLOCATOR_H
#define LIONREC_LIONRECALLOCATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ext-include/coreallocator/itaggedallocator.h"

/// Tagged allocator of the Lion particle renderer: every Alloc overload allocates with operator new[]
/// in the particles memory category (kMemCategory_Particles), Free releases with operator delete[].
class LionRECAllocator : public EA::Allocator::ITaggedAllocator
{
public:
    LionRECAllocator();

    virtual ~LionRECAllocator();

    // Source order (the PDB lists overloads last declared first). All three override base
    // virtuals, so their order does not change the vtables.
    virtual void *Alloc(unsigned int size, const char *name, unsigned int flags);

    virtual void *Alloc(unsigned int size, const char *name, unsigned int flags, unsigned int align, unsigned int alignOffset);

    virtual void *Alloc(unsigned int size, const EA::TagValuePair &flags);

    virtual void Free(void *block, unsigned int size);

    virtual void Validate();

    virtual int AddRef();

    virtual int Release();
};

#endif // LIONREC_LIONRECALLOCATOR_H
