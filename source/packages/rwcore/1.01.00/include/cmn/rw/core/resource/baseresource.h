// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Framework classes for the resource descriptors and resources: the size and alignment of a
/// single memory block (BaseResourceDescriptor), and its typed variants.
///
/// The functions below sit on the lines they had in the original file (the PDB records them),
/// so the asserts pass the line numbers the binary has (71 and 205).

#ifndef RW_CORE_RESOURCE_BASERESOURCE_H
#define RW_CORE_RESOURCE_BASERESOURCE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/base/ostypes.h"
#include "rw/core/debug/debug.h"

namespace rw
{

// ***********************************************************************************************************
// Resources and resource descriptors
//
// An object that keeps its data in memory it does not allocate itself (an arena object, a
// collision volume, a render buffer) tells its creator how much memory it needs in a resource
// descriptor, and is given that memory as a resource:
//
//   BaseResourceDescriptor  the size and alignment of one block of memory;
//   BaseResource            the address of one block.
//
// A target has several kinds of memory (main memory, physical memory, memory that is thrown away
// after loading ...), one block of each: ResourceDescriptor and Resource (resourcetarget.h) hold
// one BaseResourceDescriptor or BaseResource per kind (resource.h). BaseResourceDescriptorType
// tells the kinds apart by type. Descriptors add up (+=: aligned, then appended), so an object
// made of parts describes its memory as the sum of the parts' descriptors.
//
// ***********************************************************************************************************

/**
An object describing size and alignment requirements of a single memory block.
*/
class BaseResourceDescriptor
{
public:
    /**
    Construct a default BaseResourceDescriptor: size 0, alignment 1.
    */
    // 0x82880B50
    BaseResourceDescriptor()
      : m_size(0),
        m_alignment(1)
    {
        rwASSERT(m_alignment > 0);
    }

    /**
    Construct a BaseResourceDescriptor from a size and alignment.

    The alignment must not be 0 (asserted).
    \param size       the size in bytes.
    \param alignment  the alignment in bytes (a power of 2).
    */
    // 0x829E6CB0
    BaseResourceDescriptor(unsigned int size, unsigned int alignment)
      : m_size(size),
        m_alignment(alignment)
    {
        // An alignment of 0 would break SizeAlign and MemAlign.
        rwASSERT(m_alignment > 0);
    }

    /**
    Destruct a BaseResourceDescriptor.
    */
    // 0x827EEBA8
    ~BaseResourceDescriptor()
    {
    }

    // default copy constructor and assignment operators are sufficient
    // BaseResourceDescriptor(const BaseResourceDescriptor& other);
    // BaseResourceDescriptor operator=(const BaseResourceDescriptor& other);

    /**
    Endian swap the elements of the BaseResourceDescriptor.

    For data built for another target: nothing to do in this native build (see endianswap.h).
    */
    // 0x82880B70
    void EndianSwap()
    {
        rw::EndianSwap(m_size);
        rw::EndianSwap(m_alignment);
    }

    /**
    Get the size of memory required.

    \return the size in bytes.
    */
    // 0x82880B78
    unsigned int GetSize() const
    {
        return m_size;
    }

    /**
    Set the size of memory required.
    \param size  the size in bytes.
    */
    // 0x82EE2DF8
    void SetSize(unsigned int size)
    {
        m_size = size;
    }

    /**
    Get the memory alignment required.

    \return the alignment in bytes.
    */
    // 0x82880B88
    unsigned int GetAlignment() const
    {
        return m_alignment;
    }

    /**
    Set the memory alignment required.
    \param alignment  the alignment in bytes.
    */
    // 0x82EE2E08
    void SetAlignment(unsigned int alignment)
    {
        m_alignment = alignment;
    }

    /**
    Align the size component of a BaseResourceDescriptor to the alignment requirements of the passed in
    BaseResourceDescriptor.

    The alignment is updated to the maximum alignment value of this BaseResourceDescriptor and rhs.
    The size of rhs is not used.
    \param rhs the BaseResourceDescriptor used to align this BaseResourceDescriptor.
    */
    // 0x833BAEC8
    void Align(const BaseResourceDescriptor &rhs)
    {
        m_size = SizeAlign(m_size, rhs.m_alignment);
        m_alignment = (m_alignment > rhs.m_alignment ? m_alignment : rhs.m_alignment);
    }


    /**
    Add a BaseResourceDescriptor to this one.

    The BaseResourceDescriptor is first aligned to the alignment requirements of rhs.
    Then the resulting size is added to the size of the passed in BaseResourceDescriptor.
    The resulting BaseResourceDescriptor has an alignment equal to the maximum of the original alignment
    and the alignment of rhs, so that rhs starts aligned when both blocks are allocated as one.

    \param rhs the BaseResourceDescriptor to add to this one.
    */
    // 0x833BAF10
    void operator+=(const BaseResourceDescriptor &rhs)
    {
        Align(rhs);
        m_size += rhs.m_size;
    }

    /**
    Add two BaseResourceDescriptors.

    The resulting BaseResourceDescriptor has a size equal to the sum of the lhs size rounded up to
    a multiple of the alignment of rhs and the size of rhs.
    The resulting BaseResourceDescriptor has an alignment equal to the maximum of the lhs alignment
    and the alignment of rhs.
    \param rhs the BaseResourceDescriptor to add to this one.
    \return the sum.
    */
    // (No out-of-line copy in the binary; the resource descriptor sums in resource.h and
    // resourcetarget.h use += directly.)
    BaseResourceDescriptor operator+(const BaseResourceDescriptor &rhs) const
    {
        BaseResourceDescriptor sum = *this;
        sum += rhs;
        return sum;
    }

    /**
    Subtract a BaseResourceDescriptor from this one.

    The size of the subtracted BaseResourceDescriptor must be less than or equal to the original size
    (Enforced).
    The resulting BaseResourceDescriptor has a size equal to the difference between the original size and
    the new size, and an alignment equal to the original alignment.
    \param rhs the BaseResourceDescriptor to subtract from this one.
    */
    // 0x833C0678
    void operator-=(const BaseResourceDescriptor &rhs)
    {
        // The sizes are unsigned: a larger rhs would wrap around.
        rwASSERT(rhs.m_size <= m_size);
        m_size -= rhs.m_size;
    }

    /**
    Subtract a BaseResourceDescriptor from another.

    The size of the rhs BaseResourceDescriptor must be less than or equal to the lhs size
    (Enforced).
    The resulting BaseResourceDescriptor has a size equal to the difference between the lhs size and
    the new size, and an alignment equal to the lhs alignment.
    The alignment of the result is the alignment of the lhs.
    \param rhs the BaseResourceDescriptor to subtract from this one.
    \return the difference.
    */
    BaseResourceDescriptor operator-(const BaseResourceDescriptor &rhs) const
    {
        BaseResourceDescriptor diff = *this;
        diff -= rhs;
        return diff;
    }

private:

    unsigned int m_size;        ///< Size in bytes.
    unsigned int m_alignment;   ///< Alignment in bytes (a power of 2).
};


// Inline Functions

/**
Check two BaseResourceDescriptor objects for equality.
\return true if the two objects have the same size and alignment.
*/
// 0x82880B98
inline bool operator==(const BaseResourceDescriptor &lhs, const BaseResourceDescriptor &rhs)
{
    return (lhs.GetSize() == rhs.GetSize()) && (lhs.GetAlignment() == rhs.GetAlignment());
}

/**
Check two BaseResourceDescriptor objects for inequality.
\return true if the two objects have different size or alignment.
*/
// 0x82880BD8
inline bool operator!=(const BaseResourceDescriptor &lhs, const BaseResourceDescriptor &rhs)
{
    return !(lhs == rhs);
}

/**
Do a less than comparison between two BaseResourceDescriptors

 Only the size component of the BaseResourceDescriptor is compared. The alignment is ignored.
\param lhs the BaseResourceDescriptor that the rhs is getting compared to.
\param rhs the BaseResourceDescriptor to compare to this one.
\return true if the size is < to that provided by the rhs.
*/
// 0x833BAF58
inline bool operator<(const BaseResourceDescriptor &lhs, const BaseResourceDescriptor &rhs)
{
    return lhs.GetSize() < rhs.GetSize();
}

/**
Do a less than or equal to comparison between two BaseResourceDescriptors

 Only the size component of the BaseResourceDescriptor is compared. The alignment is ignored.
\param lhs the BaseResourceDescriptor that the rhs is getting compared to.
\param rhs the BaseResourceDescriptor to compare to this one.
\return true if the size is <= to that provided by the rhs.
(No out-of-line copy in the binary.)
*/
inline bool operator<=(const BaseResourceDescriptor &lhs, const BaseResourceDescriptor &rhs)
{
    return lhs.GetSize() <= rhs.GetSize();
}



/**
A BaseResourceDescriptorType is a templated class to allow unique types to be used for specifying
BaseResourceDescriptors for different base resource types.
It is important that objects of type BaseResourceDescriptorType have the same size as BaseResourceDescriptor
so that we can freely reinterpret cast between the two without slicing. For this reason
BaseResourceDescriptorType may not add any new members or virtual functions to BaseResourceDescriptor.
*/
template <unsigned int typeId>
class BaseResourceDescriptorType : public BaseResourceDescriptor
{
public:
    /**
    Construct a default BaseResourceDescriptorType.
    */
    // 0x82881260: BaseResourceDescriptorType<0>
    BaseResourceDescriptorType()
      : BaseResourceDescriptor()
    {
    }

    /**
    Construct a BaseResourceDescriptorType from a size and alignment.
    \param size the size in bytes.
    \param alignment the alignment in bytes.
    */
    // 0x829E74F0: BaseResourceDescriptorType<0>
    // 0x82EB6D68: BaseResourceDescriptorType<2>
    BaseResourceDescriptorType(unsigned int size, unsigned int alignment)
      : BaseResourceDescriptor(size, alignment)
    {
    }

    /**
    Destruct a BaseResourceDescriptorType.
    */
    // 0x82881280: BaseResourceDescriptorType<0>
    // 0x82EB6DA8: BaseResourceDescriptorType<2>
    ~BaseResourceDescriptorType()
    {
    }

    // default copy constructor and assignment operators are sufficient
    // BaseResourceDescriptorType(const BaseResourceDescriptorType& other);
    // BaseResourceDescriptorType operator=(const BaseResourceDescriptorType& other);
};


/**
The address of a single memory block, which a BaseResourceDescriptor describes.
*/
typedef void *BaseResource;

} // namespace rw

#endif // RW_CORE_RESOURCE_BASERESOURCE_H
