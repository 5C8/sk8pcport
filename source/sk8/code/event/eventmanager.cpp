// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cEventManager: the event system's allocator, on the system memory category's core allocator.

#include "eventmanager.h"

#include "coreallocator/icoreallocator_interface.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/xallocator.h"

namespace Sk8 {
namespace Events {

/// Takes the core allocator of the system memory category.
// 0x82A5EEC0
cEventManager::cEventManager()
{
    mCoreAllocator = &SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get().GetCoreAllocator(kMemCategory_System);
}

// 0x82A5EE60
cEventManager::~cEventManager()
{
    mCoreAllocator = NULL;
}

/**
  \brief Allocates event system memory (a permanent allocation).
  \param bytes  Size in bytes.
  \param name   Debug name of the allocation.
  \return       The memory.
*/
// 0x82A5EE80
void *cEventManager::Alloc(unsigned int bytes, const char *name)
{
    return mCoreAllocator->Alloc(bytes, name, EA::Allocator::MEM_PERM);
}

/**
  \brief Frees event system memory.
  \param p      The memory.
  \param bytes  Its size in bytes.
  \param name   Debug name of the allocation (not used).
*/
// 0x82A5EEA0
void cEventManager::Free(void *p, unsigned int bytes, const char *name)
{
    mCoreAllocator->Free(p, bytes);
}

} // namespace Events
} // namespace Sk8
