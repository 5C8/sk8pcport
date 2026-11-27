// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The allocator render engine resources come from: the one the application sets before first use,
/// otherwise the default allocator of rw::ResourceAllocatorRegistry.
///
/// The assert carries the line number it had in the original source (the binary's __LINE__ value);
/// a #line directive in front of it sets it.

#include "rw/core/resource/resourceallocator.h"
#include "rw/core/resource/resourceallocatorregistry.h"

namespace renderengine {

namespace internal {

// Defined in rwgdevice.cpp (where the generator put them; the binary's render engine is one
// translation unit, so the original file is unknown).
extern rw::IResourceAllocator *g_renderEngineAllocator;
extern bool g_renderEngineAllocatorLocked;

} // namespace internal

/**
  \brief Set the allocator for render engine resources. Only allowed before the first
  GetRenderEngineAllocator call, which locks the choice.
  \param allocator  The allocator.
*/
// 0x833F9F58
void SetRenderEngineAllocator(rw::IResourceAllocator *allocator)
{
#line 16
    rwASSERTM(!internal::g_renderEngineAllocatorLocked, ("SetRenderEngineAllocator must be called before GetRenderEngineAllocator."));
    internal::g_renderEngineAllocator = allocator;
}

/**
  \brief The allocator for render engine resources: the one SetRenderEngineAllocator set, otherwise
  the registry's default allocator. Locks the allocator against later changes.
  \return The allocator.
*/
// 0x833F9FE8
rw::IResourceAllocator *GetRenderEngineAllocator()
{
    // Resources may already come from the allocator returned here, so it can no longer change.
    internal::g_renderEngineAllocatorLocked = true;

    if (internal::g_renderEngineAllocator == NULL)
    {
        return &rw::ResourceAllocatorRegistry::GetDefaultAllocator();
    }

    return internal::g_renderEngineAllocator;
}

} // namespace renderengine
