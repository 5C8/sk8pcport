// (c) Electronic Arts. All Rights Reserved.
// PC port: Windows twin of the xbox2 file of the same name (the tree shipped with the Xenon
// configuration only). Function address comments are those of the Xbox 360 binary.

/// \file
/// Xbox2 allocator of physically contiguous memory (XMemAlloc physical memory, write-combined).

#ifndef RW_CORE_RESOURCE_XBOX2PHYSICALLYCONTIGUOUSALLOCATOR_H
#define RW_CORE_RESOURCE_XBOX2PHYSICALLYCONTIGUOUSALLOCATOR_H

#if defined _MSC_VER
    #pragma once
#endif

// ***********************************************************************************************************
// Includes

#include "rw/core/base/ostypes.h"
#include "rw/core/resource/baseresource.h"
#include "rw/core/resource/resource.h"

namespace rw {

// ***********************************************************************************************************
//                                                Xbox2PhysicallyContiguousAllocator Class Definition
// ***********************************************************************************************************

/**
 Allocator of physically contiguous memory on Xbox 2 (Xbox 360): the memory the GPU reads, such as
 textures and vertex and index buffers.

 Allocate gets the memory from XMemAlloc with the attributes
 - XALLOC_MEMTYPE_PHYSICAL,
 - allocator id eXALLOCAllocatorId_MiddlewareReservedMin,
 - the XALLOC_PHYSICAL_ALIGNMENT_ flag of the descriptor's alignment (4 bytes up to 32K, looked up
   from the highest set bit of the alignment),
 - XALLOC_MEMPROTECT_WRITECOMBINE for PAGESIZE_4K, else XALLOC_MEMPROTECT_WRITECOMBINE_LARGE_PAGES.
 Free gives the memory back with XMemFree (same allocator id and memory type) and ignores a null
 resource.

 The allocator has no state: it keeps no record of what it allocated, and an allocation can be
 given back through any instance.
*/
class Xbox2PhysicallyContiguousAllocator
{
public:

    /// Page size of an allocation: Allocate maps PAGESIZE_4K memory with 4K pages and the other
    /// sizes with large (64K) pages (PAGESIZE_16M gets no 16M pages: only PAGESIZE_4K is told
    /// apart).
    enum PageSize
    {
        PAGESIZE_4K = 0,
        PAGESIZE_64K,
        PAGESIZE_16M
    };

    /**
    Constructor.
    */
    // 0x833C0258
    Xbox2PhysicallyContiguousAllocator() {}

    /**
    Destructor. Memory not yet given back with Free stays allocated:
    the allocator does not track its allocations, so it cannot release
    them here.
    */
    // 0x833C0260
    ~Xbox2PhysicallyContiguousAllocator() {}

    /**
    Allocate a resource based on the resource descriptor.
    */
    BaseResource Allocate(const BaseResourceDescriptor &resourceDescriptor, PageSize pageSize);

    /**
    Free a resource.
    */
    void Free(const BaseResource &resource);

private:
    // not implemented
    Xbox2PhysicallyContiguousAllocator(const Xbox2PhysicallyContiguousAllocator &other);
    Xbox2PhysicallyContiguousAllocator operator=(const Xbox2PhysicallyContiguousAllocator &other);
};

typedef Xbox2PhysicallyContiguousAllocator PhysicallyContiguousAllocator;

} // namespace rw

#endif // RW_CORE_RESOURCE_XBOX2PHYSICALLYCONTIGUOUSALLOCATOR_H
