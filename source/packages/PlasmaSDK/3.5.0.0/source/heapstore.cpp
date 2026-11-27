// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::HeapStore: the allocation operators of the Plasma objects (through the FESL allocator, or the C heap
/// when none is installed).

#include "fesl/internal/allocimpl.h"
#include "fesl/internal/heapstore.h"

#include <stdlib.h>
#include <string.h>

namespace Fesl {


/**
  \brief Allocates an object through the FESL allocator under an allocation name.
  \param size       Bytes to allocate.
  \param allocName  The allocation name to push for it, if not NULL and not already the current one.
  \return           The memory (from malloc when there is no FESL allocator).
*/
// 0x83230528
void *HeapStore::newObject(unsigned int size, const char *allocName)
{
    if (AllocatorImpl::InternalInstance() != NULL)
    {
        const char *tipMemoryName = AllocatorImpl::InternalInstance()->GetCurrentMemName();
        if (allocName != NULL && stricmp(allocName, tipMemoryName) != 0)
        {
            // The name is pushed while the object is allocated and popped again on the way out.
            AllocNamePusher tempMemPusher(allocName);
            return AllocatorImpl::InternalInstance()->Alloc(size, ALLOCATION_TYPE_DEFAULT);

        }
        else
        {
            return AllocatorImpl::InternalInstance()->Alloc(size, ALLOCATION_TYPE_DEFAULT);
        }
    }
    return malloc(size);
}

// 0x83230658
void *HeapStore::newArray(unsigned int size, const char *allocName)
{
    if (AllocatorImpl::InternalInstance() != NULL)
    {
        const char *tipMemoryName = AllocatorImpl::InternalInstance()->GetCurrentMemName();
        if (allocName != NULL && stricmp(allocName, tipMemoryName) != 0)
        {
            // The name is pushed while the array is allocated and popped again on the way out.
            AllocNamePusher tempMemPusher(allocName);
            return AllocatorImpl::InternalInstance()->Alloc(size, ALLOCATION_TYPE_DEFAULT);

        }
        else
        {
            return AllocatorImpl::InternalInstance()->Alloc(size, ALLOCATION_TYPE_DEFAULT);
        }
    }
    return malloc(size);
}



// 0x83230788
void *HeapStore::operator new(unsigned int size)
{
    if (AllocatorImpl::InternalInstance() != NULL)
        return AllocatorImpl::InternalInstance()->Alloc(size, ALLOCATION_TYPE_DEFAULT);
    return malloc(size);
}
// 0x83230800
void *HeapStore::operator new[](unsigned int size)
{
    if (AllocatorImpl::InternalInstance() != NULL)
        return AllocatorImpl::InternalInstance()->Alloc(size, ALLOCATION_TYPE_DEFAULT);
    return malloc(size);
}
// 0x83230878
void HeapStore::operator delete(void *p, unsigned int size)
{
    if (AllocatorImpl::InternalInstance() != NULL)
        return AllocatorImpl::InternalInstance()->Free(p, ALLOCATION_TYPE_DEFAULT);
    else
        free(p);
}
// 0x832308F0
void HeapStore::operator delete[](void *p, unsigned int size)
{
    if (AllocatorImpl::InternalInstance() != NULL)
        return AllocatorImpl::InternalInstance()->Free(p, ALLOCATION_TYPE_DEFAULT);
    else
        free(p);
}

} // namespace Fesl
