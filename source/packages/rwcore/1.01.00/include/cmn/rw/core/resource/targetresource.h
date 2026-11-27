// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Framework classes for a resource which matches the size, alignment and
/// layout of a resource on the target platform.

#ifndef RW_CORE_RESOURCE_TARGETRESOURCE_H
#define RW_CORE_RESOURCE_TARGETRESOURCE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/base/endianswap.h"
#include "rw/core/base/rwptr/ptrnative.h"
#include "rw/core/resource/resourcetarget.h"

namespace rw {

/// A base resource pointer as the target stores it (the native pointer here).
typedef void *TargetBaseResource;

/// A Resource in the target's layout: one pointer per base resource type (main memory,
/// disposable, physical, ...), as stored in arenas.
class TargetResource
{
public:
    /**
      \brief Constructs a TargetResource with all base resources null.
    */
    // 0x8288A408
    TargetResource()
    {
        for (unsigned int i = 0; i < ResourceDescriptor::GetNumberOfBaseResourceTypes(); ++i)
        {
            m_baseResources[i] = TargetBaseResource((void *)0);
        }
    }

    /**
      \brief Constructs a TargetResource from a Resource.
      \param resource  The resource whose base resources are taken.
    */
    TargetResource(const Resource &resource)
    {
        for (unsigned int i = 0; i < ResourceDescriptor::GetNumberOfBaseResourceTypes(); ++i)
        {
            m_baseResources[i] = resource.GetBaseResource(i);
        }
    }

    /**
      \brief Destroys the TargetResource (nothing to release: it does not own the memory).
    */
    // 0x827EEBB0
    ~TargetResource()
    {
    }

    // default copy constructor and assignment operators are sufficient

    /**
      \brief Gets the i-th TargetBaseResource.
      \param i  The base resource type.
      \return   A reference to its pointer.
    */
    TargetBaseResource &GetTargetBaseResource(unsigned int i)
    {
        return m_baseResources[i];
    }

    /**
      \brief Converts this TargetResource to a Resource.
      \return  A Resource holding the same base resources.
    */
    // 0x8288A430
    Resource ToResource() const
    {
        Resource resource;
        for (unsigned int i = 0; i < ResourceDescriptor::GetNumberOfBaseResourceTypes(); ++i)
        {
            resource.GetBaseResource(i) = RwPtrToHostPtr(m_baseResources[i]);
        }
        return resource;
    }

    /**
      \brief Sets this TargetResource from a Resource.
      \param resource  The resource whose base resources are taken.
    */
    // 0x833E18E8
    void FromResource(const Resource &resource)
    {
        for (unsigned int i = 0; i < ResourceDescriptor::GetNumberOfBaseResourceTypes(); ++i)
        {
            m_baseResources[i] = resource.GetBaseResource(i);
        }
    }

    /**
      \brief Swaps the byte order of every base resource pointer.
    */
    void EndianSwap()
    {
        for (unsigned int i = 0; i < ResourceDescriptor::GetNumberOfBaseResourceTypes(); ++i)
        {
            rw::EndianSwap(m_baseResources[i]);
        }
    }

private:
    TargetBaseResource m_baseResources[BASERESOURCE_NUMBEROFBASERESOURCETYPES];
};

} // namespace rw

#endif // RW_CORE_RESOURCE_TARGETRESOURCE_H
