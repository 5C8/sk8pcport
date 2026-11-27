// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EASTL array: a fixed-size array of N elements with the container interface (iterators,
/// size(), at(), ...) and no overhead over a C array.
///
/// The generated file had the members of one instantiation; this is the generic template the
/// binary's 19 instantiations (cGameStream, Flow::State *, xcore::ASyncLoadOp, ...) came from,
/// with the member set the PDB lists (no fill() in this version).

#ifndef EASTL_ARRAY_H
#define EASTL_ARRAY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/internal/config.h"
#include "EASTL/iterator.h"
#include "EASTL/algorithm.h"

#include <stddef.h>

namespace eastl {

/// array
///
/// Implements a templated array class as per the C++ standard TR1. The member data is
/// intentionally public, which allows aggregate initialization of the object
/// (e.g. array<int, 5> a = { 0, 3, 2, 4 };); there is no constructor, destructor or assignment
/// operator.
///
template <typename T, size_t N = 1>
struct array
{
public:
    typedef array<T, N>                             this_type;
    typedef T                                       value_type;
    typedef value_type &                            reference;
    typedef const value_type &                      const_reference;
    typedef value_type *                            iterator;
    typedef const value_type *                      const_iterator;
    typedef size_t                                  size_type;
    typedef ptrdiff_t                               difference_type;
    typedef eastl::reverse_iterator<iterator>       reverse_iterator;
    typedef eastl::reverse_iterator<const_iterator> const_reverse_iterator;

public:
    static const size_type count = N;

    T mValue[N];

public:
    // Unlike the swap function for other containers, array::swap takes linear time, may exit via
    // an exception, and does not cause iterators to become associated with the other container.
    void swap(this_type &x);

    iterator               begin();
    const_iterator         begin() const;

    iterator               end();
    const_iterator         end() const;

    reverse_iterator       rbegin();
    const_reverse_iterator rbegin() const;

    reverse_iterator       rend();
    const_reverse_iterator rend() const;

    size_type size() const;
    size_type max_size() const;
    bool      empty() const;

    reference       operator[](size_type i);
    const_reference operator[](size_type i) const;

    reference       front();
    const_reference front() const;

    reference       back();
    const_reference back() const;

    T       *data();
    const T *data() const;

    const_reference at(size_type i) const;
    reference       at(size_type i);

    bool validate() const;
    int  validate_iterator(const_iterator i) const;
};

///////////////////////////////////////////////////////////////////////
// array
///////////////////////////////////////////////////////////////////////

template <typename T, size_t N>
inline void array<T, N>::swap(this_type &x)
{
    for (size_type i = 0; i < N; ++i)
        eastl::swap(mValue[i], x.mValue[i]);
}

// 0x82A1B7A8: array<xcore::xhash_map<void const *,...>,18> (and the other 3)
template <typename T, size_t N>
inline typename array<T, N>::iterator array<T, N>::begin()
{
    return &mValue[0];
}

template <typename T, size_t N>
inline typename array<T, N>::const_iterator array<T, N>::begin() const
{
    return &mValue[0];
}

// 0x82A1B7B0: array<xcore::xhash_map<void const *,...>,18> (and the other 2)
template <typename T, size_t N>
inline typename array<T, N>::iterator array<T, N>::end()
{
    return &mValue[N];
}

template <typename T, size_t N>
inline typename array<T, N>::const_iterator array<T, N>::end() const
{
    return &mValue[N];
}

template <typename T, size_t N>
inline typename array<T, N>::reverse_iterator array<T, N>::rbegin()
{
    return reverse_iterator(&mValue[N]);
}

template <typename T, size_t N>
inline typename array<T, N>::const_reverse_iterator array<T, N>::rbegin() const
{
    return const_reverse_iterator(&mValue[N]);
}

template <typename T, size_t N>
inline typename array<T, N>::reverse_iterator array<T, N>::rend()
{
    return reverse_iterator(&mValue[0]);
}

template <typename T, size_t N>
inline typename array<T, N>::const_reverse_iterator array<T, N>::rend() const
{
    return const_reverse_iterator(&mValue[0]);
}

// 0x82CC9C48: array<char,4096> (and the other 1)
template <typename T, size_t N>
inline typename array<T, N>::size_type array<T, N>::size() const
{
    return (size_type)N;
}

template <typename T, size_t N>
inline typename array<T, N>::size_type array<T, N>::max_size() const
{
    return (size_type)N;
}

template <typename T, size_t N>
inline bool array<T, N>::empty() const
{
    return (N == 0);
}

// 0x82883780: array<cGameStream,3> (and the other 17)
template <typename T, size_t N>
inline typename array<T, N>::reference array<T, N>::operator[](size_type i)
{
    return mValue[i];
}

// 0x82A1B7C0: array<xcore::xhash_map<void const *,...>,18> (and the other 4)
template <typename T, size_t N>
inline typename array<T, N>::const_reference array<T, N>::operator[](size_type i) const
{
    return mValue[i];
}

template <typename T, size_t N>
inline typename array<T, N>::reference array<T, N>::front()
{
    return mValue[0];
}

template <typename T, size_t N>
inline typename array<T, N>::const_reference array<T, N>::front() const
{
    return mValue[0];
}

template <typename T, size_t N>
inline typename array<T, N>::reference array<T, N>::back()
{
    return mValue[N - 1];
}

template <typename T, size_t N>
inline typename array<T, N>::const_reference array<T, N>::back() const
{
    return mValue[N - 1];
}

// 0x82E8E208: array<unsigned int,300> (and the other 2)
template <typename T, size_t N>
inline T *array<T, N>::data()
{
    return mValue;
}

template <typename T, size_t N>
inline const T *array<T, N>::data() const
{
    return mValue;
}

template <typename T, size_t N>
inline typename array<T, N>::const_reference array<T, N>::at(size_type i) const
{
    #if EASTL_ASSERT_ENABLED
        if (i >= N)
            EASTL_ASSERT(!"array::at -- out of range");
    #endif

    return mValue[i];
}

template <typename T, size_t N>
inline typename array<T, N>::reference array<T, N>::at(size_type i)
{
    #if EASTL_ASSERT_ENABLED
        if (i >= N)
            EASTL_ASSERT(!"array::at -- out of range");
    #endif

    return mValue[i];
}

template <typename T, size_t N>
inline bool array<T, N>::validate() const
{
    return true; // There is nothing to do.
}

template <typename T, size_t N>
inline int array<T, N>::validate_iterator(const_iterator i) const
{
    if (i >= mValue)
    {
        if (i < (mValue + N))
            return (isf_valid | isf_current | isf_can_dereference);

        if (i <= (mValue + N))
            return (isf_valid | isf_current);
    }

    return isf_none;
}

} // namespace eastl

#endif // EASTL_ARRAY_H
