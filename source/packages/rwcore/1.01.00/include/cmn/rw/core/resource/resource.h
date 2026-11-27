// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Platform independent resource classes for the resource descriptors and resources: one
/// BaseResourceDescriptor or BaseResource per kind of memory of the target.
///
/// The functions below sit on the lines they had in the original file (the PDB records them),
/// so the asserts pass the line numbers the binary has (445 and 466).

#ifndef RW_CORE_RESOURCE_RESOURCE_H
#define RW_CORE_RESOURCE_RESOURCE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/base/ostypes.h"
#include "rw/core/debug/debug.h"
#include "rw/core/resource/baseresource.h"

namespace rw
{

// ***********************************************************************************************************
// BaseResourceDescriptors and BaseResources
//
// NumberOfBaseResourceTypes is the number of kinds of memory of the target: 5 on the Xbox 360
// (resourcetarget.h: main memory, disposable, physical, uninitialized, disposable uninitialized).
// (A kind of memory that an object does not use stays empty: size 0, and a NULL block.)
// The target's ResourceDescriptor and Resource derive from these with that number, and give the
// kinds names (GetMemoryResourceDescriptor() is GetBaseResourceDescriptor(0), ...).
//
// The operations apply to each kind separately: adding two descriptors adds the descriptors of
// each kind, a resource advanced by a descriptor moves each of its blocks by the size of that
// kind, and so on.
//
// ***********************************************************************************************************


/**
 The base class for the platform dependent resource descriptors.
 */
template <unsigned int NumberOfBaseResourceTypes>
class BaseResourceDescriptors
{
public:
    typedef BaseResourceDescriptor *const_iterator;
    typedef BaseResourceDescriptor *iterator;

    /**
     Constructor: every descriptor empty (size 0, alignment 1).
     */
    // 0x828811F8: BaseResourceDescriptors<5>
    BaseResourceDescriptors()
    {
        // (m_baseResourceDescriptors are default constructed.)
    }


    // default copy constructor, assignment operator and destructors are okay
    // BaseResourceDescriptors(const BaseResourceDescriptors& other);
    // BaseResourceDescriptors operator=(const BaseResourceDescriptors& other);
    // ~BaseResourceDescriptors(const BaseResourceDescriptors& other);


    /**
     \return a reference to the ith memory resource descriptor.
     */
    // 0x82881230: BaseResourceDescriptors<5>
    const BaseResourceDescriptor &GetBaseResourceDescriptor(unsigned int i) const
    {
        return m_baseResourceDescriptors[i];
    }

    /**
     \return a reference to the ith memory resource descriptor.
     */
    // 0x82881240: BaseResourceDescriptors<5>
    BaseResourceDescriptor &GetBaseResourceDescriptor(unsigned int i)
    {
        return m_baseResourceDescriptors[i];
    }


    /**
     \return the number of base resource types.
     */
    // 0x82881250: BaseResourceDescriptors<5>
    static unsigned int GetNumberOfBaseResourceTypes()
    {
        return NumberOfBaseResourceTypes;
    }


    /**
     \return an iterator to the first memory resource descriptor
     (iterators are pointers to the descriptors, in the order of the kinds)
     */
    const_iterator begin() const
    {
        return const_cast<const_iterator>(m_baseResourceDescriptors);   // const_iterator is not a pointer to const
    }

    /**
     \return an iterator to the first memory resource descriptor
     (iterators are pointers to the descriptors, in the order of the kinds)
     */
    iterator begin()
    {
        return m_baseResourceDescriptors;
    }


    /**
     \return an iterator to just passed the last memory resource descriptor
     (NumberOfBaseResourceTypes descriptors after begin())
     */
    const_iterator end() const
    {
        return const_cast<const_iterator>(m_baseResourceDescriptors) + NumberOfBaseResourceTypes;
    }

    /**
     \return an iterator to just passed the last memory resource descriptor
     (NumberOfBaseResourceTypes descriptors after begin())
     */
    iterator end()
    {
        return m_baseResourceDescriptors + NumberOfBaseResourceTypes;
    }


    /**
     Endian swap the components of the BaseResourceDescriptors if required for the target.
     (Nothing to do in this native build: see BaseResourceDescriptor::EndianSwap.)
     */
    // 0x82882108: BaseResourceDescriptors<5>
    void EndianSwap()
    {
        for (unsigned int i = 0; i < NumberOfBaseResourceTypes; ++i)
        {
            m_baseResourceDescriptors[i].EndianSwap();
        }
    }

    /**
     Align the ResourceDescriptor to the alignment requirements of the passed in ResourceDescriptor.
     Each memory resource is aligned to the requirements of its respective memory resource descriptor.
     \param alignmentDescriptor The ResourceDescriptor dictating the alignment requirements.
     The sizes of alignmentDescriptor are not used: only the alignments.
     (No out-of-line copy in the binary.)
     */
    void Align(const BaseResourceDescriptors &alignmentDescriptor)
    {
        for (unsigned int i = 0; i < NumberOfBaseResourceTypes; ++i)
        {
            m_baseResourceDescriptors[i].Align(alignmentDescriptor.m_baseResourceDescriptors[i]);
        }
    }

    /**
     Flatten the ResourceDescriptor so that all of the memory requirements can be allocated in main memory.
     The main memory base resource descriptor will be the sum
     of the memory requirements (allowing for padding for alignment), with an alignment equal to the maximum
     base resource descriptor alignment.
     The other kinds are left empty.
     (No out-of-line copy in the binary.)
     */
    void Flatten()
    {
        BaseResourceDescriptor totalMemoryResDesc;
        for (unsigned int i = 0; i < NumberOfBaseResourceTypes; ++i)
        {
            totalMemoryResDesc += GetBaseResourceDescriptor(i);
            GetBaseResourceDescriptor(i) = BaseResourceDescriptor();
        }
        GetBaseResourceDescriptor(0) = totalMemoryResDesc;
    }

    /**
    Add a BaseResourceDescriptors to this one.
    Each internal BaseResourceDescriptor is added with the respective memory resource descriptor from rhs.
    \param rhs the BaseResourceDescriptors to add to this one.
    (Calls BaseResourceDescriptor::operator+=, which the binary has inlined.)
    */
    // 0x833C02E0: BaseResourceDescriptors<5> (unrolled)
    void operator+=(const BaseResourceDescriptors &rhs)
    {
        for (unsigned int i = 0; i < NumberOfBaseResourceTypes; ++i)
        {
            m_baseResourceDescriptors[i] += rhs.m_baseResourceDescriptors[i];
        }
    }

    /**
    Subtract a BaseResourceDescriptors from this one.
    Each internal BaseResourceDescriptor is subtracted from the respective one of this (asserted not to be larger).
    \param rhs the BaseResourceDescriptors to subtract from this one.
    */
    // 0x833C98F8: BaseResourceDescriptors<5>
    void operator-=(const BaseResourceDescriptors &rhs)
    {
        for (unsigned int i = 0; i < NumberOfBaseResourceTypes; ++i)
        {
            m_baseResourceDescriptors[i] -= rhs.m_baseResourceDescriptors[i];
        }
    }

private:
    BaseResourceDescriptor m_baseResourceDescriptors[NumberOfBaseResourceTypes];
};

/**
Check if a BaseResourceDescriptors is equal to this BaseResourceDescriptors.
\param lhs the BaseResourceDescriptors to compare
\param rhs the BaseResourceDescriptors to compare
\return true (1) if every memory resource descriptor of lhs is == to the respective one of rhs.
(RwBool: an unsigned int.) The binary compares the sizes and then the alignments, kind by
kind, stopping at the first difference.
*/
// 0x828812A8: operator==<5>
template <unsigned int NumberOfBaseResourceTypes>
unsigned int
operator==(const BaseResourceDescriptors<NumberOfBaseResourceTypes> &lhs,
           const BaseResourceDescriptors<NumberOfBaseResourceTypes> &rhs)
{
    for (unsigned int i = 0; i < NumberOfBaseResourceTypes; ++i)
    {
        if (lhs.GetBaseResourceDescriptor(i) != rhs.GetBaseResourceDescriptor(i))
        {
            return false;
        }
    }
    return true;
}

/**
Do a less than comparison between two BaseResourceDescriptors
\param lhs the BaseResourceDescriptors to compare
\param rhs the BaseResourceDescriptors to compare
\return true (1) if the size of every descriptor in lhs is < than that of the respective one in rhs
(No out-of-line copy in the binary.)
*/
template <unsigned int NumberOfBaseResourceTypes>
unsigned int
operator<(const BaseResourceDescriptors<NumberOfBaseResourceTypes> &lhs,
          const BaseResourceDescriptors<NumberOfBaseResourceTypes> &rhs)
{
    for (unsigned int i = 0; i < NumberOfBaseResourceTypes; ++i)
    {
        if (rhs.GetBaseResourceDescriptor(i) <= lhs.GetBaseResourceDescriptor(i))
        {
            return false;
        }
    }
    return true;
}

/**
Do a less than or equal to comparison between two BaseResourceDescriptors
\param lhs the BaseResourceDescriptors to compare
\param rhs the BaseResourceDescriptors to compare
\return true (1) if the size of every descriptor in lhs is <= that of the respective one in rhs
*/
// 0x833C04F8: operator<=<5>
template <unsigned int NumberOfBaseResourceTypes>
unsigned int
operator<=(const BaseResourceDescriptors<NumberOfBaseResourceTypes> &lhs,
           const BaseResourceDescriptors<NumberOfBaseResourceTypes> &rhs)
{
    for (unsigned int i = 0; i < NumberOfBaseResourceTypes; ++i)
    {
        if (rhs.GetBaseResourceDescriptor(i) < lhs.GetBaseResourceDescriptor(i))
        {
            return false;
        }
    }
    return true;
}



/**
 The base class for the platform dependent resources.
 */
template <unsigned int NumberOfBaseResourceTypes>
class BaseResources
{
public:
    typedef BaseResource *const_iterator;
    typedef BaseResource *iterator;

    /**
     Constructor: every resource NULL.
     */
    // 0x827F45D0: BaseResources<5>
    BaseResources()
    {
        for (unsigned int i = 0; i < NumberOfBaseResourceTypes; ++i)
        {
            m_baseResources[i] = BaseResource((void *)0);
        }
    }

    // default copy constructor, assignment operator and destructors are okay
    // BaseResources(const BaseResources& other);
    // BaseResources operator=(const BaseResources& other);
    // ~BaseResources();


    /**
     \return true if the Resource was correctly allocated (any of its resources is not NULL).
     A Resource made by the default constructor is false.
     */
    // 0x82EECDB8: BaseResources<5>
    operator bool() const
    {
        for (unsigned int i = 0; i < NumberOfBaseResourceTypes; ++i)
        {
            if (m_baseResources[i])
            {
                return true;
            }
        }
        return false;
    }


    /**
     \return a reference to the ith memory resource.
     */
    // 0x82881288: BaseResources<5>
    const BaseResource &GetBaseResource(unsigned int i) const
    {
        return m_baseResources[i];
    }

    /**
     \return a reference to the ith memory resource.
     */
    // 0x827F45F8: BaseResources<5>
    BaseResource &GetBaseResource(unsigned int i)
    {
        return m_baseResources[i];
    }


    /**
     \return the number of base resource types.
     */
    // 0x82882110: BaseResources<5>
    static unsigned int GetNumberOfBaseResourceTypes()
    {
        return NumberOfBaseResourceTypes;
    }


    /**
     \return an iterator to the first memory resource
     (iterators are pointers to the resources, in the order of the kinds)
     */
    const_iterator begin() const
    {
        return const_cast<const_iterator>(m_baseResources);   // const_iterator is not a pointer to const
    }

    /**
     \return an iterator to the first memory resource
     (iterators are pointers to the resources, in the order of the kinds)
     */
    iterator begin()
    {
        return m_baseResources;
    }


    /**
     \return an iterator to just passed the last memory resource
     (NumberOfBaseResourceTypes resources after begin())
     */
    const_iterator end() const
    {
        return const_cast<const_iterator>(m_baseResources) + NumberOfBaseResourceTypes;
    }

    /**
     \return an iterator to just passed the last memory resource
     (NumberOfBaseResourceTypes resources after begin())
     */
    iterator end()
    {
        return m_baseResources + NumberOfBaseResourceTypes;
    }


    /**
     Is the Resource aligned to the alignment requirements of the passed in ResourceDescriptor.
     \param alignmentDescriptor The Resource dictating the alignment requirements.
     \return true if the alignment of the base resources matches the respective memory resource descriptor.
     (No out-of-line copy in the binary.)
     */
    unsigned int IsAligned(const BaseResourceDescriptors<NumberOfBaseResourceTypes> &alignmentDescriptor)
    {
        for (unsigned int i = 0; i < NumberOfBaseResourceTypes; ++i)
        {
            if (!IsMemAligned(m_baseResources[i],
                              alignmentDescriptor.GetBaseResourceDescriptor(i).GetAlignment()))
            {
                return false;
            }
        }
        return true;
    }


    /**
     Align the Resource to the alignment requirements of the passed in ResourceDescriptor.
     Each memory resource is aligned to the requirements of its respective memory resource descriptor.
     \param alignmentDescriptor The Resource dictating the alignment requirements.
     */
    // 0x833C9938: BaseResources<5> (unrolled)
    void Align(const BaseResourceDescriptors<NumberOfBaseResourceTypes> &alignmentDescriptor)
    {
        for (unsigned int i = 0; i < NumberOfBaseResourceTypes; ++i)
        {
            m_baseResources[i] = MemAlign(m_baseResources[i],
                                          alignmentDescriptor.GetBaseResourceDescriptor(i).GetAlignment());
        }
    }


    /**
     Add a BaseResourceDescriptors to this one: each internal BaseResource is advanced by the size of the
     respective memory resource descriptor (and asserted to be aligned to its alignment).
     \param descriptor the BaseResourceDescriptors to add to this Resource.
     The blocks are then just past the memory the descriptor describes.
     */
    // 0x833C9A08: BaseResources<5>
    void operator+=(const BaseResourceDescriptors<NumberOfBaseResourceTypes> &descriptor)
    {
        for (unsigned int i = 0; i < NumberOfBaseResourceTypes; ++i)
        {
            // RenderWare's rwENFORCE (exception.h), which is rwASSERTM in a build without exceptions:
            // the message names the kind of memory that is misaligned.
            rwASSERTM(IsMemAligned(m_baseResources[i], descriptor.GetBaseResourceDescriptor(i).GetAlignment()), ("Resource Descriptor %d is not aligned to the correct alignment.", i));
            m_baseResources[i] = MemAddOffset(m_baseResources[i],
                                              descriptor.GetBaseResourceDescriptor(i).GetSize());
        }
    }


    /**
     Construct a Resource from a pointer to a memory block and a ResourceDescriptor.
     \param ptr the start of the main memory base resource. This block of memory must be large enough
     to store all of the base resources as outlined in the resource descriptor.
     \param descriptor the size and alignment requirements of each base resource type.
     */
    // 0x833E36C8: BaseResources<5>
    void FromMemoryBlock(void *ptr, const BaseResourceDescriptors<NumberOfBaseResourceTypes> &descriptor)
    {
        // The blocks follow one another in the order of the kinds; empty kinds get NULL.
        for (unsigned int i = 0; i < NumberOfBaseResourceTypes; ++i)
        {
            if (descriptor.GetBaseResourceDescriptor(i).GetSize() > 0)
            {
                rwASSERT(IsMemAligned(ptr, descriptor.GetBaseResourceDescriptor(i).GetAlignment()));
                m_baseResources[i] = ptr;
                ptr = MemAddOffset(ptr, descriptor.GetBaseResourceDescriptor(i).GetSize());
            }
            else
            {
                m_baseResources[i] = (void *)0;
            }
        }
    }

private:
    BaseResource m_baseResources[NumberOfBaseResourceTypes];
};


/**
Check if a BaseResources is equal to this BaseResources.
\param lhs the BaseResources to compare
\param rhs the BaseResources to compare
\return true (1) if every resource of lhs is == to the respective one of rhs.
(RwBool: an unsigned int.)
(No out-of-line copy in the binary.)
*/
template <unsigned int NumberOfBaseResourceTypes>
unsigned int
operator==(const BaseResources<NumberOfBaseResourceTypes> &lhs,
           const BaseResources<NumberOfBaseResourceTypes> &rhs)
{
    for (unsigned int i = 0; i < NumberOfBaseResourceTypes; ++i)
    {
        if (lhs.GetBaseResource(i) != rhs.GetBaseResource(i))
        {
            return false;
        }
    }
    return true;
}

} // namespace rw

#endif // RW_CORE_RESOURCE_RESOURCE_H
