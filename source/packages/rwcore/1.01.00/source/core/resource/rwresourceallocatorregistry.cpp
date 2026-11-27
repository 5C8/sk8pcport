// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Implementation of the Resource Allocator Registry

#include "rw/core/memory/memoryalignedfunctions.h"
#include "rw/core/resource/resourceallocatortarget.h"
#include "rw/core/resource/resourceallocatorregistry.h"

namespace rw
{

IResourceAllocator *ResourceAllocatorRegistry::s_defaultAllocator = 0;

/// Makes the system allocator the default allocator: GetDefaultAllocator constructs one, as a
/// function-local static, on its first call (a friend of ResourceAllocatorRegistry).
struct DefaultSystemAllocatorInitializer
{
public:
    DefaultSystemAllocatorInitializer();
};

/** \brief Makes the system allocator (a function-local static) the default allocator, unless one is set. */
// 0x833CB358
DefaultSystemAllocatorInitializer::DefaultSystemAllocatorInitializer()
{
    static SystemAllocator defaultSystemAllocator;
    if (!ResourceAllocatorRegistry::s_defaultAllocator)
    {
        ResourceAllocatorRegistry::SetDefaultAllocator(&defaultSystemAllocator);
    }
}

/**
  \brief Returns the default allocator.

  The first call constructs the function-local static initializer, which installs the system
  allocator as the default allocator unless SetDefaultAllocator has set one before. This
  happens only once: later calls return s_defaultAllocator without any test (the reason for
  the friend DefaultSystemAllocatorInitializer instead of a null check here). Calling
  SetDefaultAllocator before the first call keeps the system allocator out entirely; calling
  it afterwards replaces it from then on.
  \return The default allocator.
*/
// 0x833CB3E0
IResourceAllocator &ResourceAllocatorRegistry::GetDefaultAllocator()
{
    static DefaultSystemAllocatorInitializer initializer;

    return *s_defaultAllocator;
}

/** \brief Sets the default allocator.
    \param allocator  The allocator GetDefaultAllocator returns from now on. */
// 0x833BC800
void ResourceAllocatorRegistry::SetDefaultAllocator(IResourceAllocator *allocator)
{
    s_defaultAllocator = allocator;
}

} // namespace rw
