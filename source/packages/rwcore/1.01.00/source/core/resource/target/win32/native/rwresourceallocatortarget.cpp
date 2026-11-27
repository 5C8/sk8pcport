// (c) Electronic Arts. All Rights Reserved.
// PC port: Windows twin of the xbox2 file of the same name (the tree shipped with the Xenon
// configuration only). Function address comments are those of the Xbox 360 binary.

/// \file
/// Xbox2NativeSystemAllocator: main memory from RwMallocAligned, physical memory from XMemAlloc.
#include <new>
#include "rw/core/memory/memoryalignedfunctions.h"
#include "rw/core/resource/resourceallocatortarget.h"
#include "rw/core/resource/xbox2physicallycontiguousallocator.h"

using namespace rw;

/** \brief Constructor. */
// 0x833C96F8
Xbox2NativeSystemAllocator::Xbox2NativeSystemAllocator()
{
}

/** \brief Destructor. */
// 0x833C0268
Xbox2NativeSystemAllocator::~Xbox2NativeSystemAllocator()
{
}

/** \brief Gets the resource descriptor describing the requirements of Xbox2NativeSystemAllocator.
    \return One byte of main memory, alignment 1. */
// 0x833CF990
ResourceDescriptor
Xbox2NativeSystemAllocator::GetResourceDescriptor()
{
    // give it a non-zero size (the object Initialize constructs is 4 bytes, its vtable pointer)
    return ResourceDescriptor(1, 1);
}

/** \brief Constructs a Xbox2NativeSystemAllocator in resource's main memory. \return It, or NULL if there is none. */
// 0x833C9750
Xbox2NativeSystemAllocator *Xbox2NativeSystemAllocator::Initialize(const Resource &resource)
{
    MemoryResource memPtr = resource.GetMemoryResource();
    // In-place new rather than a reinterpret_cast, as it is a derived class (the vtable pointer
    // must be set); placement new checks memPtr for NULL.
    Xbox2NativeSystemAllocator *newObject = new (memPtr) Xbox2NativeSystemAllocator;
    return newObject;
}

/** \brief Gets the page size in bytes used to allocate physical memory. \return 64K. */
// 0x833C0278
unsigned int Xbox2NativeSystemAllocator::Xbox2GetPhysicalPageSize()
{
    return 64 * 1024;
}

/** \brief Allocates the memory of each base resource the descriptor asks for (non-zero size). */
// 0x833C9778
Resource Xbox2NativeSystemAllocator::DoAllocate(const ResourceDescriptor &resourceDescriptor, const char * /* name */)
{
    // Physical memory comes from the physically contiguous allocator (64K pages), every other kind
    // from RwMallocAligned; each allocation that fails asserts.
    Resource resource;
    for (unsigned int index = 0; index < Resource::GetNumberOfBaseResourceTypes(); ++index)
    {
        BaseResourceDescriptor resDesc = resourceDescriptor.GetBaseResourceDescriptor(index);
        if (resDesc.GetSize() > 0)
        {
            if (Resource::IsBaseResourceTypePhysical(index))
            {
                resource.GetBaseResource(index) = Xbox2PhysicallyContiguousAllocator().Allocate(resDesc,
                                                            Xbox2PhysicallyContiguousAllocator::PAGESIZE_64K);
            }
            else
            {
                resource.GetBaseResource(index) = RwMallocAligned(resDesc.GetSize(), resDesc.GetAlignment());
            }
            rwASSERTM(resource.GetBaseResource(index), ("Memory allocation failed."));
        }
    }
    return resource;
}

/** \brief Frees each base resource of resource the way DoAllocate allocated it. */
// 0x833C9890
void Xbox2NativeSystemAllocator::DoFree(const Resource &resource)
{
    for (unsigned int index = 0; index < Resource::GetNumberOfBaseResourceTypes(); ++index)
    {
        if (Resource::IsBaseResourceTypePhysical(index))
        {
            Xbox2PhysicallyContiguousAllocator().Free(resource.GetBaseResource(index));
        }
        else
        {
            // RwFreeAligned is called for null blocks too; only Free skips a null resource.
            RwFreeAligned(resource.GetBaseResource(index));
        }
    }
}
