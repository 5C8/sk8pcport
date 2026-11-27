// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICoreAllocator: EA's abstract memory allocator interface, with its allocation flags. Code that
/// derives from or calls an ICoreAllocator includes this header; coreallocator/icoreallocator.h adds
/// the operator new that allocates from the default allocator.
///
/// The PDB puts the inline ~ICoreAllocator here, and the units that use the class without that
/// operator new (scaffold_lib.obj and 70 others) list only this header, as EA code includes
/// <coreallocator/icoreallocator_interface.h> to derive from ICoreAllocator. Keeping the operator new
/// out of this header matters: where it is visible, new ("Name", flags) picks it over the
/// xcore::MemCategoryID overload (an exact const char * match beats the conversion).

#ifndef COREALLOCATOR_ICOREALLOCATOR_INTERFACE_H
#define COREALLOCATOR_ICOREALLOCATOR_INTERFACE_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EA {
namespace Allocator {

/// Allocation flags.
enum AllocFlags
{
    MEM_TEMP = 0,   ///< Low memory, not necessarily actually temporary.
    MEM_PERM = 1    ///< High memory, for things that won't be unloaded.
};

/// The abstract allocator: allocates and frees blocks by size, with a debug name and AllocFlags.
class ICoreAllocator
{
public:
    virtual ~ICoreAllocator();

    // Source order; the compiler puts the overloads together in the vtable, last declared first
    // (the order the PDB lists them in).
    virtual void *Alloc(unsigned int size, const char *name, unsigned int flags) = 0;

    virtual void *Alloc(unsigned int size, const char *name, unsigned int flags, unsigned int align, unsigned int alignOffset) = 0;

    virtual void Free(void *block, unsigned int size) = 0;

    static ICoreAllocator *GetDefaultAllocator();
};

// 0x828BD2B8
inline ICoreAllocator::~ICoreAllocator()
{
}

} // namespace Allocator
} // namespace EA

#endif // COREALLOCATOR_ICOREALLOCATOR_INTERFACE_H
