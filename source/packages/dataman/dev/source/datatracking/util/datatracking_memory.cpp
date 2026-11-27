// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The data tracking system's memory: the core allocator its buffers come from and the resource allocator it hands on.

#include "dataman/datatracking/databuffer.h"
#include "rw/core/resource/resourceallocator.h"
#include "rw/core/resource/resourceallocatorregistry.h"

namespace DataSystem {

#line 12
static EA::Allocator::ICoreAllocator *sCoreAllocator = EA::Allocator::ICoreAllocator::GetDefaultAllocator();

static rw::IResourceAllocator *sIResourceAllocator = &rw::ResourceAllocatorRegistry::GetDefaultAllocator();

// 0x8391FB08
void DataSys_SetCoreAllocator(EA::Allocator::ICoreAllocator *core_allocator)
{
#line 20
    XCORE_ASSERT(core_allocator);
    sCoreAllocator = core_allocator;
}

// 0x8391FB58
void DataSys_SetIResourceAllocator(rw::IResourceAllocator *resource_allocator)
{
#line 27
    XCORE_ASSERT(resource_allocator);
    sIResourceAllocator = resource_allocator;
}

// 0x8391FBA8
rw::IResourceAllocator *DataSys_GetIResourceAllocator()
{
#line 33
    XCORE_ASSERT(sIResourceAllocator);
    return sIResourceAllocator;
}

// 0x8391FBF8
void *DataSys_Alloc(unsigned int size, const char *name, eMemoryAllocationType allocationType)
{
    switch (allocationType)
    {
        case kMemoryAllocation_Temp:
            return sCoreAllocator->Alloc(size, name, EA::Allocator::MEM_TEMP);

        case kMemoryAllocation_Perm:
        default:
            return sCoreAllocator->Alloc(size, name, EA::Allocator::MEM_PERM);
    }
}

// 0x8391FC38
void DataSys_Free(void *block)
{
    sCoreAllocator->Free(block, 0);
}

} // namespace DataSystem
