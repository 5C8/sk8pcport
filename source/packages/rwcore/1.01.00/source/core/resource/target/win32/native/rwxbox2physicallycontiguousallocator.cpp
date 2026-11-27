// (c) Electronic Arts. All Rights Reserved.
// PC port: Windows twin of the xbox2 file of the same name (the tree shipped with the Xenon
// configuration only). Function address comments are those of the Xbox 360 binary.

/// \file
/// Implementation of Xbox2 physically contiguous allocator.

#include "rw/core/resource/baseresource.h"
#include "rw/core/resource/xbox2physicallycontiguousallocator.h"
#include <xtl.h>

/// XALLOC_PHYSICAL_ALIGNMENT_ flag for an alignment, indexed by its number of leading zero bits.
static const unsigned int rwg_Xbox2BitToFlag[32] =
{
    XALLOC_PHYSICAL_ALIGNMENT_32K,  // bit 31 is set
    XALLOC_PHYSICAL_ALIGNMENT_32K,  // bit 30 is set
    XALLOC_PHYSICAL_ALIGNMENT_32K,  // bit 29 is set
    XALLOC_PHYSICAL_ALIGNMENT_32K,  // bit 28 is set
    XALLOC_PHYSICAL_ALIGNMENT_32K,  // bit 27 is set
    XALLOC_PHYSICAL_ALIGNMENT_32K,  // bit 26 is set
    XALLOC_PHYSICAL_ALIGNMENT_32K,  // bit 25 is set
    XALLOC_PHYSICAL_ALIGNMENT_32K,  // bit 24 is set
    XALLOC_PHYSICAL_ALIGNMENT_32K,  // bit 23 is set
    XALLOC_PHYSICAL_ALIGNMENT_32K,  // bit 22 is set
    XALLOC_PHYSICAL_ALIGNMENT_32K,  // bit 21 is set
    XALLOC_PHYSICAL_ALIGNMENT_32K,  // bit 20 is set
    XALLOC_PHYSICAL_ALIGNMENT_32K,  // bit 19 is set
    XALLOC_PHYSICAL_ALIGNMENT_32K,  // bit 18 is set
    XALLOC_PHYSICAL_ALIGNMENT_32K,  // bit 17 is set
    XALLOC_PHYSICAL_ALIGNMENT_32K,  // bit 16 is set
    XALLOC_PHYSICAL_ALIGNMENT_32K,  // bit 15 is set
    XALLOC_PHYSICAL_ALIGNMENT_16K,  // bit 14 is set
    XALLOC_PHYSICAL_ALIGNMENT_8K,   // bit 13 is set
    XALLOC_PHYSICAL_ALIGNMENT_4K,   // bit 12 is set
    XALLOC_PHYSICAL_ALIGNMENT_2K,   // bit 11 is set
    XALLOC_PHYSICAL_ALIGNMENT_1K,   // bit 10 is set
    XALLOC_PHYSICAL_ALIGNMENT_512,  // bit 9 is set
    XALLOC_PHYSICAL_ALIGNMENT_256,  // bit 8 is set
    XALLOC_PHYSICAL_ALIGNMENT_128,  // bit 7 is set
    XALLOC_PHYSICAL_ALIGNMENT_64,   // bit 6 is set
    XALLOC_PHYSICAL_ALIGNMENT_32,   // bit 5 is set
    XALLOC_PHYSICAL_ALIGNMENT_16,   // bit 4 is set
    XALLOC_PHYSICAL_ALIGNMENT_8,    // bit 3 is set
    XALLOC_PHYSICAL_ALIGNMENT_4,    // bit 2 is set
    XALLOC_PHYSICAL_ALIGNMENT_4,    // bit 1 is set
    XALLOC_PHYSICAL_ALIGNMENT_4     // bit 0 is set
};

namespace rw {

/**
  \brief Allocates physically contiguous memory with XMemAlloc.
  \param resourceDescriptor  Size and alignment of the memory.
  \param pageSize            PAGESIZE_4K maps the memory with 4K pages, the others with large pages.
  \return                    The memory, or 0 if XMemAlloc failed.
*/
// 0x833C0280
#line 51
BaseResource
Xbox2PhysicallyContiguousAllocator::Allocate(const BaseResourceDescriptor &resourceDescriptor,
                                             PageSize pageSize)
{
    const unsigned int alignment = resourceDescriptor.GetAlignment();

    // The highest set bit of the alignment picks the flag (an alignment of 0 would read one entry
    // past the end of the table).
    const unsigned int physicalAllocFlag = rwg_Xbox2BitToFlag[_CountLeadingZeros((long)alignment)];

    unsigned int memprotectFlag = 0;

    if (pageSize == PAGESIZE_4K)
    {
        memprotectFlag = XALLOC_MEMPROTECT_WRITECOMBINE;
    }
    else
    {
        memprotectFlag = XALLOC_MEMPROTECT_WRITECOMBINE_LARGE_PAGES;
    }

    BaseResource resource = XMemAlloc(resourceDescriptor.GetSize(),
                                      MAKE_XALLOC_ATTRIBUTES(0, 0, 0, 0,
                                                             eXALLOCAllocatorId_MiddlewareReservedMin,
                                                             physicalAllocFlag,
                                                             memprotectFlag,
                                                             0,
                                                             XALLOC_MEMTYPE_PHYSICAL));
    return resource;
}

/**
  \brief Gives memory from Allocate back with XMemFree. A null resource is ignored.
  \param resource  The memory.
*/
// 0x833C02C0
#line 82
void
Xbox2PhysicallyContiguousAllocator::Free(const BaseResource &resource)
{
    if (resource)
    {
        // The binary passes 0x80C00002: the protection value of the 1.04.02 reference
        // (XALLOC_MEMPROTECT_READWRITE | XALLOC_MEMPROTECT_WRITECOMBINE_LARGE_PAGES, 2) sits in the
        // object type field here, and the memory-protect field is 0.
        XMemFree(resource,
                 MAKE_XALLOC_ATTRIBUTES(XALLOC_MEMPROTECT_READWRITE |
                                        XALLOC_MEMPROTECT_WRITECOMBINE_LARGE_PAGES,
                                        0, 0, 0,
                                        eXALLOCAllocatorId_MiddlewareReservedMin,
                                        0, 0, 0,
                                        XALLOC_MEMTYPE_PHYSICAL));
    }
}

} // namespace rw
