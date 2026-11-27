// (c) Electronic Arts. All Rights Reserved.

/// \file
/// A minimal growable array of plain elements whose storage comes from a resource allocator.

#ifndef RW_CORE_ARENA_SIMPLEVECTOR_H
#define RW_CORE_ARENA_SIMPLEVECTOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/debug/debug.h"
#include "rw/core/resource/resourceallocator.h"

#include <string.h>

namespace rw {

/// A growable array of plain (memcpy-able) elements, allocated from an IResourceAllocator; used
/// for the subreference records and dictionary entries an arena collects while it is built.
template <typename ElementType>
class SimpleVector
{
    IResourceAllocator &m_allocator;
    Resource m_storage;
    ElementType *m_elements;
    unsigned int m_capacity;
    unsigned int m_size;
    static const unsigned int INITIAL_CAPACITY = 16;
    static const float GROWTH_FACTOR;

public:
    SimpleVector(unsigned int);

    SimpleVector(IResourceAllocator &allocator, unsigned int size_);

    ~SimpleVector();

    bool empty() const;

    unsigned int size() const;

    unsigned int capacity() const;

    void clear();

    void resize(unsigned int size_);

    void reserve(unsigned int capacity_);

    ElementType &operator[](unsigned int);

    const ElementType &operator[](unsigned int) const;

    ElementType *data();

    const ElementType *data() const;

    void push_back(const ElementType &value);

private:
    // not copyable (declared, never defined)
    SimpleVector(const SimpleVector &);

    SimpleVector &operator=(const SimpleVector &);
};

/// The factor the capacity grows by when the array is full.
// 0x823268C8: SimpleVector<ArenaSectionSubreferencesRecord>
template <typename ElementType>
const float SimpleVector<ElementType>::GROWTH_FACTOR = 2.0f;

/**
  \brief Constructs an array of size_ elements.
  \param allocator  The allocator of the storage.
  \param size_      The number of elements (left uninitialized).
*/
// 0x833E8E00: SimpleVector<ArenaSectionSubreferencesRecord>
// 0x833E8F08: SimpleVector<ArenaDictEntry>
template <typename ElementType>
SimpleVector<ElementType>::SimpleVector(IResourceAllocator &allocator, unsigned int size_)
  : m_allocator(allocator)
  , m_storage()
  , m_elements(NULL)
  , m_capacity(0)
  , m_size(0)
{
    reserve(INITIAL_CAPACITY);
    resize(size_);
}

/**
  \brief Destroys the array, freeing its storage.
*/
// 0x833E13E8: SimpleVector<ArenaSectionSubreferencesRecord>
// 0x833E1450: SimpleVector<ArenaDictEntry>
template <typename ElementType>
SimpleVector<ElementType>::~SimpleVector()
{
    if (m_storage)
    {
        m_allocator.Free(m_storage);
    }
}

/**
  \brief Gets the number of elements.
  \return  The number of elements.
*/
// 0x833E1440: SimpleVector<ArenaSectionSubreferencesRecord>
// 0x833E14A8: SimpleVector<ArenaDictEntry>
template <typename ElementType>
unsigned int SimpleVector<ElementType>::size() const
{
    return m_size;
}

/**
  \brief Removes all elements (the storage is kept).
*/
// 0x833E8E80: SimpleVector<ArenaSectionSubreferencesRecord>
// 0x833E8F88: SimpleVector<ArenaDictEntry>
template <typename ElementType>
void SimpleVector<ElementType>::clear()
{
    resize(0);
}

/**
  \brief Sets the number of elements; new elements are left uninitialized.
  \param size_  The new number of elements.
*/
// 0x833E7FA0: SimpleVector<ArenaSectionSubreferencesRecord>
// 0x833E7FE0: SimpleVector<ArenaDictEntry>
template <typename ElementType>
void SimpleVector<ElementType>::resize(unsigned int size_)
{
    reserve(size_);
    m_size = size_;
}

/**
  \brief Makes room for at least capacity_ elements.

  Once capacity_ reaches the capacity, the storage is reallocated, GROWTH_FACTOR times larger
  (or capacity_ elements when that is more), and the elements are copied over.

  \param capacity_  The number of elements to make room for.
*/
// 0x833E5F98: SimpleVector<ArenaSectionSubreferencesRecord>
// 0x833E6138: SimpleVector<ArenaDictEntry>
template <typename ElementType>
void SimpleVector<ElementType>::reserve(unsigned int capacity_)
{
    if (capacity_ >= m_capacity)
    {
        const float grownCapacity = m_capacity * GROWTH_FACTOR;
        if (capacity_ > grownCapacity)
        {
            m_capacity = capacity_;
        }
        else
        {
            m_capacity = static_cast<unsigned int>(grownCapacity);
        }

        Resource oldStorage = m_storage;
        ElementType *oldElements = m_elements;

        const ResourceDescriptor storageReq(m_capacity * sizeof(ElementType), __alignof(ElementType));
        m_storage = m_allocator.Allocate(storageReq);
        m_elements = static_cast<ElementType *>(m_storage.GetBaseResource(BASERESOURCE_MAINMEMORY));

        if (oldElements != NULL)
        {
            memcpy(m_elements, oldElements, m_size * sizeof(ElementType));
            // the original header has this assert on line 271
#line 271
            rwASSERT(oldStorage);
#line 182 // back to this file's own line numbers (keep in step when editing above)
            m_allocator.Free(oldStorage);
        }
    }
}

/**
  \brief Gets the elements.
  \return  A pointer to the first element.
*/
// 0x833E1448: SimpleVector<ArenaSectionSubreferencesRecord>
// 0x833E14B0: SimpleVector<ArenaDictEntry>
template <typename ElementType>
ElementType *SimpleVector<ElementType>::data()
{
    return m_elements;
}

/**
  \brief Appends an element, growing the storage when it is full.
  \param value  The element to copy in.
*/
// 0x833E8EB8: SimpleVector<ArenaSectionSubreferencesRecord>
// 0x833E8FC0: SimpleVector<ArenaDictEntry>
template <typename ElementType>
void SimpleVector<ElementType>::push_back(const ElementType &value)
{
    const unsigned int index = m_size;
    resize(index + 1);
    m_elements[index] = value;
}

} // namespace rw

#endif // RW_CORE_ARENA_SIMPLEVECTOR_H
