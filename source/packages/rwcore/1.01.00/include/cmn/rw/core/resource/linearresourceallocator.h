// (c) Electronic Arts. All Rights Reserved.

/// \file
/// An allocator which allocates sequentially from one heap and frees by clearing to restore points.

#ifndef RW_CORE_RESOURCE_LINEARRESOURCEALLOCATOR_H
#define RW_CORE_RESOURCE_LINEARRESOURCEALLOCATOR_H

#if defined _MSC_VER
    #pragma once
#endif

// ***********************************************************************************************************
// Includes

#include "rw/core/base/ostypes.h"
#include "rw/core/debug/debug.h"
#include "rw/core/debug/exception.h"
#include "rw/core/resource/baseresource.h"
#include "rw/core/resource/resource.h"
#include "rw/core/resource/resourcetarget.h"
#include "rw/core/resource/resourceallocator.h"

namespace rw {

// ***********************************************************************************************************
//                                                LinearResourceAllocator Class Definition
// ***********************************************************************************************************

/**
 A Linear memory allocator.
 Memory blocks are allocated sequentially on an internal heap until the heap is exhausted.
 Memory release is handled by getting and setting restore points. All memory allocated after getting a
 restore point can be deallocated by clearing to that restore point. Freeing individual blocks is a no-op.
 */
class LinearResourceAllocator : public IResourceAllocator
{
public:
    /// The usage state of the heap (current usage, padding used, allocation count) that Clear returns to.
    struct RestorePoint
    {
        ResourceDescriptor currentUsage;
        ResourceDescriptor paddingUsed;
        unsigned int numAllocations;
    };

    /**
    Create an internal heap
    */
    static ResourceDescriptor GetResourceDescriptor(const ResourceDescriptor &heapCapacityRequired);

    static LinearResourceAllocator *Initialize(const Resource &resource, const ResourceDescriptor &heapCapacityRequired);

    /**
    This is for allocating from an external heap passed in by the owner.
    */
    static ResourceDescriptor GetResourceDescriptor(const Resource &heapResource, const ResourceDescriptor &heapResourceDescriptor);

    static LinearResourceAllocator *Initialize(const Resource &resource, const Resource &heapResource, const ResourceDescriptor &heapResourceDescriptor);

    static ResourceDescriptor GetResourceDescriptor(unsigned int heapSize, unsigned int heapAlignment);

    static LinearResourceAllocator *Initialize(const Resource &resource, unsigned int heapSize, unsigned int heapAlignment);

    void Release();

    ResourceDescriptor GetCapacity() const;

    ResourceDescriptor GetCurrentUsage() const;

    ResourceDescriptor GetAvailable() const;

    unsigned int GetNumAllocations() const;

    ResourceDescriptor GetPaddingUsed() const;

    void GetRestorePoint(LinearResourceAllocator::RestorePoint &restorePoint) const;

    void Clear(const LinearResourceAllocator::RestorePoint &restorePoint);

    void Clear();

    const Resource &GetLinearHeapBase() const;

protected:
    // Implementation routines used by the IResourceAllocator Allocate and Free methods
    virtual Resource DoAllocate(const ResourceDescriptor &resourceDescriptor, const char *name);

    virtual void DoFree(const Resource &resource);

private:
    LinearResourceAllocator(const Resource &heapResource, const ResourceDescriptor &heapCapacity);

    virtual ~LinearResourceAllocator();

    // not implemented
    LinearResourceAllocator(const LinearResourceAllocator &other);
    LinearResourceAllocator operator=(const LinearResourceAllocator &other);

    Resource m_heapResource;
    ResourceDescriptor m_heapCapacity;
    ResourceDescriptor m_currentUsage;
    ResourceDescriptor m_paddingUsed;
    unsigned int m_numAllocations;
};

} // namespace rw

#endif // RW_CORE_RESOURCE_LINEARRESOURCEALLOCATOR_H
