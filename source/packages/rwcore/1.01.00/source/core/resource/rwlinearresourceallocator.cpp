// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Implementation of a linear resource allocator: allocations are taken one after the other from an
/// internal heap and released all at once (to a restore point, or completely).

// ***********************************************************************************************************
// Includes
#include <new>

#include "rw/core/base/targtype.h"
#include "rw/core/resource/linearresourceallocator.h"

namespace rw {

/**
  \brief Constructs a LinearResourceAllocator on the memory provided for its internal heap.
  \param heapResource  The memory of the internal heap.
  \param heapCapacity  The size and alignment of the internal heap.
*/
// 0x833CAC80
#line 20
LinearResourceAllocator::LinearResourceAllocator(const Resource &heapResource,
                                                 const ResourceDescriptor &heapCapacity)
  : m_heapResource(heapResource),
    m_heapCapacity(heapCapacity),
    m_currentUsage(),
    m_paddingUsed(),
    m_numAllocations(0)
{
    // The heap must have memory of at least one kind.
    rwASSERT(heapResource);
}

/**
  \brief Destructs the allocator. The heap memory belongs to the owner.
*/
// 0x833C2A88
#line 36
LinearResourceAllocator::~LinearResourceAllocator()
{
}

/**
  \brief Returns the resources needed by Initialize for an allocator with an internal heap of the
  given capacity: the allocator itself, its size rounded up to the heap's alignment, then the heap.
  \param heapCapacityRequired  The size and alignment of the internal heap.
  \return                      The resources to pass to Initialize.
*/
// 0x833CAE50
#line 42
ResourceDescriptor
LinearResourceAllocator::GetResourceDescriptor(const ResourceDescriptor &heapCapacityRequired)
{
    ResourceDescriptor resourcesRequired = heapCapacityRequired;
    unsigned int allocatorAlignment = heapCapacityRequired.GetAlignment();
    unsigned int allocatorSize = SizeAlign(sizeof(LinearResourceAllocator), allocatorAlignment);
    resourcesRequired += ResourceDescriptor(allocatorSize, allocatorAlignment);
    return resourcesRequired;
}

/**
  \brief Creates an allocator with an internal heap in the given resources (laid out as
  GetResourceDescriptor(heapCapacityRequired) describes).
  \param resource              The resources for the allocator and its heap.
  \param heapCapacityRequired  The size and alignment of the internal heap.
  \return                      The allocator, or NULL if resource has no memory.
*/
// 0x833CAED8
#line 53
LinearResourceAllocator *
LinearResourceAllocator::Initialize(const Resource &resource,
                                    const ResourceDescriptor &heapCapacityRequired)
{
    void *allocatorPtr = resource.GetMemoryResource();

    // Place the internal heap after the allocator in main memory, checking for alignment first.
    unsigned int allocatorAlignment = heapCapacityRequired.GetAlignment();
    unsigned int allocatorSize = SizeAlign(sizeof(LinearResourceAllocator), allocatorAlignment);
    Resource heapResource = resource + ResourceDescriptor(allocatorSize, allocatorAlignment);
    return new (allocatorPtr) LinearResourceAllocator(heapResource, heapCapacityRequired);
}

/**
  \brief Returns the resources needed by Initialize for an allocator on an external heap that the
  owner passes in: the allocator only.
  \return The resources to pass to Initialize.
*/
// 0x833CAF78
#line 68
rw::ResourceDescriptor
LinearResourceAllocator::GetResourceDescriptor(const Resource & /* heapResource */,
                                               const ResourceDescriptor & /* heapResourceDescriptor */)
{
    return ResourceDescriptor(sizeof(LinearResourceAllocator), rwTARGET_POINTERALIGNMENT);
}

/**
  \brief Creates an allocator on an external heap passed in by the owner.
  \param resource                The resources for the allocator (GetResourceDescriptor(heapResource,
                                 heapResourceDescriptor)).
  \param heapResource            The memory of the heap.
  \param heapResourceDescriptor  The size and alignment of the heap.
  \return                        The allocator, or NULL if resource has no memory.
*/
// 0x833CAFB0
#line 76
LinearResourceAllocator *
LinearResourceAllocator::Initialize(const rw::Resource &resource,
                                    const Resource &heapResource,
                                    const ResourceDescriptor &heapResourceDescriptor)
{
    void *allocatorPtr = resource.GetMemoryResource();
    return new (allocatorPtr) LinearResourceAllocator(heapResource, heapResourceDescriptor);
}

/**
  \brief Deprecated: GetResourceDescriptor(ResourceDescriptor(heapSize, heapAlignment)).
*/
// 0x833D02A8
#line 88
ResourceDescriptor
LinearResourceAllocator::GetResourceDescriptor(unsigned int heapSize, unsigned int heapAlignment)
{
    // Deprecated functionality: reported on the system channel.
    rwDEPRECATEDM("Use GetResourceDescriptor(ResourceDescriptor& heapRequirements)");
    return GetResourceDescriptor(ResourceDescriptor(heapSize, heapAlignment));
}

/**
  \brief Deprecated: Initialize(resource, ResourceDescriptor(heapSize, heapAlignment)).
*/
// 0x833D0310
#line 97
LinearResourceAllocator *
LinearResourceAllocator::Initialize(const Resource &resource,
                                    unsigned int heapSize, unsigned int heapAlignment)
{
    // Deprecated functionality: reported on the system channel.
    rwDEPRECATEDM("Use Initialize(const Resource& resource, ResourceDescriptor& heapRequirements)");
    return Initialize(resource, ResourceDescriptor(heapSize, heapAlignment));
}

/**
  \brief Releases the LinearResourceAllocator (destructs it; its memory belongs to the owner).
*/
// 0x833BC7D0
#line 109
void
LinearResourceAllocator::Release()
{
    this->~LinearResourceAllocator();
}

/**
  \brief Allocates a resource: the next memory of each kind on the heap, aligned as required.
  \param allocationRequired  The size and alignment of the resource.
  \return                    The resource, with no memory of the kinds whose size is 0; with no
                             memory at all when the heap's remaining capacity is too small.
*/
// 0x833CAFC8
#line 122
Resource
LinearResourceAllocator::DoAllocate(const ResourceDescriptor &allocationRequired, const char * /* name */)
{
    // The next allocation starts at the current usage of the heap, aligned.

    Resource preAlignedResource = m_heapResource + m_currentUsage;
    Resource alignedResource = preAlignedResource;
    alignedResource.Align(allocationRequired);

    ResourceDescriptor paddingRequired = alignedResource - preAlignedResource;
    rwENFORCE(m_currentUsage + paddingRequired + allocationRequired <= m_heapCapacity,
              ("Not enough capacity remaining in LinearResourceAllocator for allocation."));

    if (m_currentUsage + paddingRequired + allocationRequired <= m_heapCapacity)
    {
        // Zero out the base resources that weren't specified in the ResourceDescriptor.
        for (unsigned int i = 0; i < ResourceDescriptor::GetNumberOfBaseResourceTypes(); ++i)
        {
            if (0 == allocationRequired.GetBaseResourceDescriptor(i).GetSize())
            {
                alignedResource.GetBaseResource(i) = NULL;
            }
        }

        // Record the allocation.
        m_currentUsage += paddingRequired;
        m_currentUsage += allocationRequired;

        // Reset the alignments of m_currentUsage to 1.
        for (unsigned int i = 0; i < ResourceDescriptor::GetNumberOfBaseResourceTypes(); ++i)
        {
            m_currentUsage.GetBaseResourceDescriptor(i).SetAlignment(1);
        }
        m_paddingUsed += paddingRequired;
        ++m_numAllocations;
    }
    else
    {
        // Not enough capacity to fulfill the request: set all base resources to NULL.
        unsigned int i;
        for (i = 0; i < ResourceDescriptor::GetNumberOfBaseResourceTypes(); ++i)
        {
            alignedResource.GetBaseResource(i) = NULL;
        }

        // As shipped: i is the number of base resource types here, one past the last, so this
        // reads past the descriptors of allocationRequired and writes past alignedResource.
        if (allocationRequired.GetBaseResourceDescriptor(i).GetSize() == 0)
        {
            alignedResource.GetBaseResource(i) = NULL;
        }
    }

    return alignedResource;
}

/**
  \brief Frees a resource: nothing to do for a linear allocator (see Clear).
*/
// 0x833BC7E8
#line 179
void
LinearResourceAllocator::DoFree(const Resource & /* resource */)
{
}

/**
  \brief Returns the total memory available for allocation by the LinearResourceAllocator,
  including the memory already allocated.
*/
// 0x833C2A98
#line 191
ResourceDescriptor
LinearResourceAllocator::GetCapacity() const
{
    return m_heapCapacity;
}

/**
  \brief Returns the amount of memory currently allocated (padding included).
*/
// 0x833C2AC0
#line 201
ResourceDescriptor
LinearResourceAllocator::GetCurrentUsage() const
{
    return m_currentUsage;
}

/**
  \brief Returns the amount of memory still available for allocation.
*/
// 0x833CB288
#line 211
ResourceDescriptor
LinearResourceAllocator::GetAvailable() const
{
    return m_heapCapacity - m_currentUsage;
}

/**
  \brief Returns the number of allocations made by the LinearResourceAllocator.
*/
// 0x833BC7F0
#line 221
unsigned int
LinearResourceAllocator::GetNumAllocations() const
{
    return m_numAllocations;
}

/**
  \brief Returns the number of bytes wasted by alignment padding.
*/
// 0x833C2AE8
#line 231
ResourceDescriptor
LinearResourceAllocator::GetPaddingUsed() const
{
    return m_paddingUsed;
}

/**
  \brief Gets a restore point. The memory allocated after it can be released by passing the restore
  point to Clear.
  \param restorePoint  Receives the current state of the allocator.
  \see Clear
*/
// 0x833C2B10
#line 244
void
LinearResourceAllocator::GetRestorePoint(LinearResourceAllocator::RestorePoint &restorePoint) const
{
    // The state is the usage, the padding and the number of allocations.
    rwASSERT(m_heapResource);
    restorePoint.currentUsage   = m_currentUsage;
    restorePoint.paddingUsed    = m_paddingUsed;
    restorePoint.numAllocations = m_numAllocations;
}

/**
  \brief Clears the heap to a restore point: all the memory allocated since the restore point was
  taken is available for future allocations again.
  \param restorePoint  The state to restore the allocator to (from GetRestorePoint).
  \see GetRestorePoint
*/
// 0x833C2C30
#line 262
void
LinearResourceAllocator::Clear(const LinearResourceAllocator::RestorePoint &restorePoint)
{
    // The restore point must be at or before the current state.
    rwASSERT(m_heapResource);
    rwASSERT(restorePoint.currentUsage   <= m_currentUsage);
    rwASSERT(restorePoint.paddingUsed    <= m_paddingUsed);
    rwASSERT(restorePoint.numAllocations <= m_numAllocations);
    m_currentUsage   = restorePoint.currentUsage;
    m_numAllocations = restorePoint.numAllocations;
    m_paddingUsed    = restorePoint.paddingUsed;
}

/**
  \brief Clears the heap completely: all of its memory is available for future allocations again.
*/
// 0x833CB2C0
#line 281
void
LinearResourceAllocator::Clear()
{
    m_currentUsage   = ResourceDescriptor(0, m_heapCapacity.GetAlignment());
    m_paddingUsed    = ResourceDescriptor(0, 1);
    m_numAllocations = 0;
}

/**
  \brief Returns the memory of the internal heap.
*/
// 0x833BC7F8
#line 291
const Resource &
LinearResourceAllocator::GetLinearHeapBase() const
{
    return m_heapResource;
}

} // namespace rw
