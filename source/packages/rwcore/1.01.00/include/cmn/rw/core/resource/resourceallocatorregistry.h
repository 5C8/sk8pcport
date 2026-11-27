// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Registry for accessing an instance of the default resource allocator.

#ifndef RW_CORE_RESOURCE_RESOURCEALLOCATORREGISTRY_H
#define RW_CORE_RESOURCE_RESOURCEALLOCATORREGISTRY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/base/ostypes.h"
#include "rw/core/debug/debug.h"
#include "rw/core/resource/baseresource.h"
#include "rw/core/resource/resource.h"
#include "rw/core/resource/resourcetarget.h"
#include "rw/core/resource/resourceallocator.h"

namespace rw {

// ***********************************************************************************************************
// Forward Declarations

// The Xbox 360 system allocator, the registry's default allocator. (RenderWare declares it in
// rw/core/resource/resourceallocatortarget.h, the xbox2 target header, with the typedef
// SystemAllocator.)
class Xbox2NativeSystemAllocator;

// Sets the system allocator as the default allocator the first time it is asked for
// (rwresourceallocatorregistry.cpp).
struct DefaultSystemAllocatorInitializer;

// ***********************************************************************************************************
//                                                ResourceAllocatorRegistry Class Definition
// ***********************************************************************************************************

/**
 class ResourceAllocatorRegistry

 Holds the default resource allocator: the one SetDefaultAllocator installed or, if none was
 set before the first GetDefaultAllocator call, the system allocator. The registry is never
 instantiated (private constructor, static members only).

 GetDefaultAllocator constructs a function-local static DefaultSystemAllocatorInitializer on its
 first call, which in turn constructs the system allocator (a function-local static too) and
 makes it the default unless an allocator has been set already; the friend declaration gives it
 access to s_defaultAllocator. DefaultSystemAllocator itself is declared only: the binary has
 no definition of it.
*/
class ResourceAllocatorRegistry
{
public:
    static IResourceAllocator &GetDefaultAllocator();
    static void SetDefaultAllocator(IResourceAllocator *allocator);

private:
    ResourceAllocatorRegistry();

    static Xbox2NativeSystemAllocator DefaultSystemAllocator;
    static IResourceAllocator *s_defaultAllocator;

    // DefaultSystemAllocatorInitializer has given access to check if s_defaultAllocator
    // has been initialized or not.  This is to avoid branching in
    // ResourceAllocatorRegistry::GetDefaultAllocator implementation and achieving better performance.
    friend struct DefaultSystemAllocatorInitializer;
};

/**
 \return the default allocator
*/
// 0x82880D08
inline IResourceAllocator &GetDefaultAllocator()
{
    return ResourceAllocatorRegistry::GetDefaultAllocator();
}

} // namespace rw

#endif // RW_CORE_RESOURCE_RESOURCEALLOCATORREGISTRY_H
