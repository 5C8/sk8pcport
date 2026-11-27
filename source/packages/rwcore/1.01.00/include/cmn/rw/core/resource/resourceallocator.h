// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Abstract base class for ResourceAllocators.

#ifndef RW_CORE_RESOURCE_RESOURCEALLOCATOR_H
#define RW_CORE_RESOURCE_RESOURCEALLOCATOR_H

#if defined _MSC_VER
    #pragma once
#endif

// ***********************************************************************************************************
// Includes

#include "rw/core/debug/debug.h"
#include "rw/core/resource/resourcetarget.h"
#include "coreallocator/icoreallocator_interface.h"

namespace rw {

// ***********************************************************************************************************
// Defines

/**
 This macro should be used around any text descriptions
 passed to the IResourceAllocator so the descriptions
 are compiled out in the release configuration.
 (This is a debug build: the descriptions are kept.)
*/
#define RW_RESOURCE_ALLOCATION_DESC(x) (x)
#define RW_DEFAULT_NAMESTR RW_RESOURCE_ALLOCATION_DESC(RW_CURRENT_FUNCTION)

// ***********************************************************************************************************
//                                                IResourceAllocator Class Definition
// ***********************************************************************************************************

/**
 An abstract base class for resource allocators.
 Derived classes must override DoAllocate and DoFree (and may override DoFreeDisposable).

 The public interface is non-virtual: Allocate and the Free overloads check their arguments and
 forward to the protected virtual Do* functions. A Resource holds one block per base resource
 kind (main memory, disposable, physical, uninitialized, disposable uninitialized; see
 resourcetarget.h), which a single allocation can provide together.

 Example:
     Resource resource = allocator.Allocate(ResourceDescriptor(size, alignment), RW_DEFAULT_NAMESTR);
     allocator.Free(resource);

 IResourceAllocator is also an EA::Allocator::ICoreAllocator, so it can be handed to code that
 allocates through that interface: the ICoreAllocator functions allocate and free main memory.

 The vtable follows ICoreAllocator's (destructor, Alloc(size, name, flags),
 Alloc(size, name, flags, align, alignOffset), Free(block, size)) with DoAllocate, DoFree and
 DoFreeDisposable after it.

 The functions sit on the lines of the original header, so that the assert and message macros
 pass the same __LINE__ as the binary (89, 98, 99 in Allocate; 117 in Alloc).

 (The default and copy constructors and the copy assignment at the end of the class are the
 compiler-generated ones; the binary has them out of line.)
*/
class IResourceAllocator : public EA::Allocator::ICoreAllocator
{
public:
    /**
     \brief Virtual destructor.
    */
    // 0x833BAF80
    virtual ~IResourceAllocator()
    {
    }

    /**
     \brief Allocate a resource based on the resource descriptor.
     This function calls the virtual member function DoAllocate, and checks that it returned no
     block for a base resource of zero size.
     \param resourceDescriptor  A ResourceDescriptor specifying at least one non-zero-sized base resource.
     \param name                Name for allocation block tracking.
     \return the newly allocated Resource, returns a default constructed Resource on failure.
    */
    // 0x82891680
    Resource Allocate(const ResourceDescriptor &resourceDescriptor, const char *name = NULL)
    {
        // A descriptor of zero sizes only asks for nothing; DoAllocate implementations may rely
        // on at least one non-zero base resource.
        rwASSERTM(!(resourceDescriptor==ResourceDescriptor()),
                  ("ResourceDescriptor must specify at least one non-zero base-resource"));
        Resource checkedResource(DoAllocate(resourceDescriptor, name));
        // Make sure that each null size resulted in a null base resource ptr
        for (unsigned int i = 0; i < ResourceDescriptor::GetNumberOfBaseResourceTypes(); ++i)
        {
            if ((0 == resourceDescriptor.GetBaseResourceDescriptor(i).GetSize())
                && checkedResource.GetBaseResource(i))
            {
                rwMESSAGE(("0 size specified for %s base resource, and non-zero ptr returned by allocator",
                          Resource::GetBaseResourceTypeName(i)));
                rwMESSAGE(("*** this message will be replaced with an rwASSERT in a future release ***"));
            }
        }
        return checkedResource;
    }

    /**
     \brief ICoreAllocator implementation: allocates a byte-aligned block of main memory.
    */
    // 0x833CF9C8
    virtual void *Alloc(unsigned int size, const char *name, unsigned int flags)
    {
        return AllocateMemoryResource(size, 1, name);
    }
    // ICoreAllocator implementation: allocates an aligned block of main memory (alignOffset must be 0).
    // 0x833CFA18
    virtual void *Alloc(unsigned int size, const char *name, unsigned int flags, unsigned int align, unsigned int alignOffset = 0)
    {
        rwASSERTM(alignOffset == 0, ("IResourceAllocator alignment offset not supported, while trying to allocate: '%s'", name));
        return AllocateMemoryResource(size, align, name);
    }
    // ICoreAllocator implementation: frees a block of main memory (the size is not needed).
    // 0x833C9E80
    virtual void Free(void *block, unsigned int size)
    {
        return Free(block);
    }

    /**
     \brief Free a Resource.
     This function calls the virtual member function DoFree; it will not fail if passed a default constructed Resource.
    */
    // 0x82880CF0
    void Free(const Resource &resource)
    {
        DoFree(resource);
    }

    /**
     \brief Free a bare ptr (a block of main memory).
     This function calls the virtual member function DoFree.
     This function will not fail if passed a default allocated Resource.
     \param ptr  The block, as returned by Alloc or AllocateMemoryResource.
    */
    // 0x8288A480
    void Free(void *ptr)
    {
        DoFree(Resource(ptr));
    }

    /**
     \brief Free the disposable memory resources of a Resource.
     This function calls the virtual member function DoFreeDisposable.
     This function will not fail if passed a default allocated Resource.
     \param resource  The resource. This is modified so that the disposable members are set to 0
                      after they have been freed.
    */
    void FreeDisposable(Resource &resource)
    {
        DoFreeDisposable(resource);
    }

    /**
     \brief Allocate a block of memory based on main memory size and alignment passed in.
     This function calls the virtual member function DoAllocate.
     \param size       Size of the block in bytes.
     \param alignment  Alignment of the block.
     \param name       Name for allocation block tracking.
     \return the newly allocated MemoryResource
    */
    // 0x831C04F0
    MemoryResource AllocateMemoryResource(unsigned int size, unsigned int alignment, const char *name = NULL)
    {
        return DoAllocate(ResourceDescriptor(size, alignment), name).GetMemoryResource();
    }

    /**
     \brief Free a block of main memory.
     This function calls the virtual member function DoFree with a Resource holding only the
     block; it will not fail if passed a null MemoryResource.
     \param memoryResource  The block, as returned by AllocateMemoryResource.
    */
    // 0x833FFFF8
    void FreeMemoryResource(MemoryResource memoryResource)
    {
        Resource resource;
        resource.GetMemoryResource() = memoryResource;
        DoFree(resource);
    }

    /**
     \brief Allocate a block of disposable memory based on the size and alignment passed in.
     This function calls the virtual member function DoAllocate.
     \param size       Size of the block in bytes.
     \param alignment  Alignment of the block.
     \param name       Name for allocation block tracking.
     \return the newly allocated DisposableResource
    */
    DisposableResource AllocateDisposable(unsigned int size, unsigned int alignment, const char *name = NULL)
    {
        ResourceDescriptor descriptor;
        descriptor.GetDisposableResourceDescriptor() = DisposableResourceDescriptor(size, alignment);
        return DoAllocate(descriptor, name).GetDisposableResource();
    }

    /**
     \brief Free a block of disposable memory.
     This function calls the virtual member function DoFree.
     This function will not fail if passed a null DisposableResource.
     \param disposableResource  The block, as returned by AllocateDisposable.
    */
    void FreeDisposableResource(DisposableResource disposableResource)
    {
        Resource resource;
        resource.GetDisposableResource() = disposableResource;
        DoFree(resource);
    }

    /**
     \brief Allocate a block of physically contiguous memory based on the size and alignment
     passed in (only available on the Xbox 360, or when building a conditioning pipeline
     targetting the Xbox 360).
     This function calls the virtual member function DoAllocate.
     \param size       Size of the block in bytes.
     \param alignment  Alignment of the block.
     \param name       Name for allocation block tracking.
     \return the newly allocated Xbox2PhysicalResource
    */
    Xbox2PhysicalResource Xbox2AllocatePhysicalResource(unsigned int size, unsigned int alignment,
                                                        const char *name = NULL)
    {
        ResourceDescriptor descriptor;
        descriptor.Xbox2GetPhysicalResourceDescriptor() = Xbox2PhysicalResourceDescriptor(size, alignment);
        return DoAllocate(descriptor, name).Xbox2GetPhysicalResource();
    }

    /**
     \brief Free a block of physically contiguous memory.
     This function calls the virtual member function DoFree.
     This function will not fail if passed a null Xbox2PhysicalResource.
     \param physicalResource  The block, as returned by Xbox2AllocatePhysicalResource.
    */
    void Xbox2FreePhysicalResource(Xbox2PhysicalResource physicalResource)
    {
        Resource resource;
        resource.Xbox2GetPhysicalResource() = physicalResource;
        DoFree(resource);
    }

protected:
    /**
     Child interface, concrete implementations of IResourceAllocator should implement these
     functions rather than the public non virtual members.
     Implementations of DoAllocate will always be provided with a resource descriptor specifying
     at least one non-zero base resource.
     Implementations of DoAllocate must not return a non-zero pointer for a base resource with
     a zero size.
     \param resourceDescriptor  The size and alignment of each base resource to allocate.
     \param name                Name for allocation block tracking.
     \return the newly allocated Resource, returns a default allocated Resource on failure.
    */
    virtual Resource DoAllocate(const ResourceDescriptor &resourceDescriptor,
                                const char *name = NULL) = 0;

    /**
     Child interface, concrete implementations of IResourceAllocator should implement these
     functions rather than the public non virtual members.
     Free a Resource.
     This function will not fail if passed a default allocated Resource.
     \param resource  The resource to free (each of its non-null base resources).
    */
    virtual void DoFree(const Resource &resource) = 0;

    /**
     Child interface, concrete implementations of IResourceAllocator should implement these
     functions rather than the public non virtual members.
     Free the disposable base resources of a Resource (BASERESOURCE_DISPOSABLE and
     BASERESOURCE_DISPOSABLE_UNINITIALIZED, see Resource::IsBaseResourceTypeDisposable).
     This function will not fail if passed a default allocated Resource.
     This function should set the disposable memory resource members to 0 after they have been freed.
     \param resource  The resource; its other base resources are left as they are.
    */
    // 0x833C29E8
    virtual void DoFreeDisposable(Resource &resource)
    {
        // Move the disposable base resources into a resource of their own and free that; the
        // caller's resource keeps only the non-disposable ones.
        Resource newResource;
        for (unsigned int i = 0; i < ResourceDescriptor::GetNumberOfBaseResourceTypes(); ++i)
        {
            if (Resource::IsBaseResourceTypeDisposable(i))
            {
                newResource.GetBaseResource(i) = resource.GetBaseResource(i);
                resource.GetBaseResource(i) = (void *)0;
            }
        }
        DoFree(newResource);
    }
};

} // namespace rw

#endif // RW_CORE_RESOURCE_RESOURCEALLOCATOR_H
