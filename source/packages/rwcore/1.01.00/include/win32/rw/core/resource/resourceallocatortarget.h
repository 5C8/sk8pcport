// (c) Electronic Arts. All Rights Reserved.
// PC port: Windows twin of the xbox2 file of the same name (the tree shipped with the Xenon
// configuration only). Function address comments are those of the Xbox 360 binary.

/// \file
/// Xbox2 host/target-specific resource allocator (the system allocator of the native Xbox 360 build).
///
/// Holds what the generator put in source\core\resource\target\xbox2\native\rwresourceallocatortarget.h (hp3,
/// pre-final header placement): the rwcore bulk unit lists include\xbox2\rw\core\resource\resourceallocatortarget.h
/// (also in 63 game and library file lists) and no source header of that name, and rwcore 1.04.02 declares the target
/// system allocator in include\xbox2\rw\core\resource\resourceallocatortarget.h.

#ifndef RWCORE_RESOURCE_RESOURCEALLOCATORTARGET_H
#define RWCORE_RESOURCE_RESOURCEALLOCATORTARGET_H

#if defined _MSC_VER
    #pragma once
#endif

// ***********************************************************************************************************
// Includes

#include "rw/core/base/ostypes.h"
#include "rw/core/resource/resourceallocator.h"

namespace rw {

// ***********************************************************************************************************
//                                                Xbox2NativeSystemAllocator Class Definition
// ***********************************************************************************************************

/**
 The system allocator of the native Xbox 360 build, the default allocator of the
 ResourceAllocatorRegistry. DoAllocate allocates each base resource of a descriptor separately:
 the physical one from Xbox2PhysicallyContiguousAllocator (64K pages), the others with
 RwMallocAligned; DoFree frees them the same way. (RenderWare 1.04.02 declares the class in
 rw/core/resource/resourceallocatortarget.h.)
*/
class Xbox2NativeSystemAllocator : public IResourceAllocator
{
public:
    /**
    Constructor.
    */
    Xbox2NativeSystemAllocator();
    /**
    Destructor.
    */
    virtual ~Xbox2NativeSystemAllocator();

    /**
    Get the resource descriptor describing the requirements of Xbox2NativeSystemAllocator.
    */
    static ResourceDescriptor GetResourceDescriptor();

    /**
    Initialise a XboxNativeSystemAllocator into a resource.
    */
    Xbox2NativeSystemAllocator *Initialize(const Resource &resource);


    /**
    Gets the page size in bytes used to allocate physical memory.
    */
    static unsigned int Xbox2GetPhysicalPageSize();

protected:
    // Implementation routines used by the IResourceAllocator Allocate and Free methods
    virtual Resource DoAllocate(const ResourceDescriptor &resourceDescriptor, const char *name);
    virtual void DoFree(const Resource &resource);

private:
    // not implemented
    Xbox2NativeSystemAllocator(const Xbox2NativeSystemAllocator &other);
    Xbox2NativeSystemAllocator operator=(const Xbox2NativeSystemAllocator &other);
};

typedef Xbox2NativeSystemAllocator SystemAllocator;

} // namespace rw

#endif // RWCORE_RESOURCE_RESOURCEALLOCATORTARGET_H
