// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PlasmaSDK's EASTL (namespace plasma_eastl): fixed_vector, a vector whose elements live in a
/// buffer inside the object. This EASTL is older than the game's: fixed_vector_allocator has no
/// Allocator parameter (overflow always goes to plasma_eastl::allocator) and fixed_vector declares
/// no destructor (the PDB marks it compiler-generated).

#ifndef PLASMA_EASTL_FIXED_VECTOR_H
#define PLASMA_EASTL_FIXED_VECTOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eastl/internal/config.h"
#include "eastl/vector.h"
#include "eastl/internal/fixed_pool.h"

#include <stddef.h>

namespace plasma_eastl {

/// fixed_vector
///
/// With bEnableOverflow a fixed_vector that outgrows its nodeCount elements moves to the overflow
/// allocator; without, its capacity never grows beyond nodeCount.
///
template <typename T, size_t nodeCount, bool bEnableOverflow = true>
class fixed_vector : public vector<T, fixed_vector_allocator<sizeof(T), nodeCount, EASTL_ALIGN_OF(T), 0, bEnableOverflow> >
{
public:
    typedef fixed_vector_allocator<sizeof(T), nodeCount, EASTL_ALIGN_OF(T), 0, bEnableOverflow> fixed_allocator_type;
    typedef vector<T, fixed_allocator_type>                                                    base_type;
    typedef fixed_vector<T, nodeCount, bEnableOverflow>                                        this_type;
    typedef typename base_type::size_type                                                      size_type;
    typedef typename base_type::value_type                                                     value_type;
    typedef aligned_buffer<nodeCount * sizeof(T), EASTL_ALIGN_OF(T)>                           aligned_buffer_type;

    static const size_type kMaxSize = nodeCount;

    using base_type::mpBegin;
    using base_type::mpEnd;
    using base_type::mpCapacity;
    using base_type::resize;
    using base_type::clear;
    using base_type::size;
    using base_type::assign;

protected:
    aligned_buffer_type mBuffer;

public:
    fixed_vector();
    explicit fixed_vector(size_type n);
    fixed_vector(size_type n, const value_type &value);
    fixed_vector(const this_type &x);

    this_type &operator=(const this_type &x);

    void swap(this_type &x);

    void      set_capacity(size_type n);
    void      reset();
    size_type max_size() const;
};

// Every constructor starts the same way: the base vector gets an allocator on the internal
// buffer, then is pointed at that buffer as an empty vector with room for nodeCount elements.

// 0x832785B0: fixed_vector<Fesl::DelayedFunctor,8,1> (and 24 more; 0x83278828 fixed_vector<fixed_string<char,65,0>,32,0> without overflow)
template <typename T, size_t nodeCount, bool bEnableOverflow>
inline fixed_vector<T, nodeCount, bEnableOverflow>::fixed_vector()
    : base_type(fixed_allocator_type(mBuffer.buffer))
{
    mpBegin = mpEnd = (value_type *)&mBuffer.buffer[0];
    mpCapacity = mpBegin + nodeCount;
}

template <typename T, size_t nodeCount, bool bEnableOverflow>
inline fixed_vector<T, nodeCount, bEnableOverflow>::fixed_vector(size_type n)
    : base_type(fixed_allocator_type(mBuffer.buffer))
{
    mpBegin = mpEnd = (value_type *)&mBuffer.buffer[0];
    mpCapacity = mpBegin + nodeCount;
    resize(n);
}

template <typename T, size_t nodeCount, bool bEnableOverflow>
inline fixed_vector<T, nodeCount, bEnableOverflow>::fixed_vector(size_type n, const value_type &value)
    : base_type(fixed_allocator_type(mBuffer.buffer))
{
    mpBegin = mpEnd = (value_type *)&mBuffer.buffer[0];
    mpCapacity = mpBegin + nodeCount;
    resize(n, value);
}

/// Copies x's elements into this vector's own buffer (the buffers are never shared).
template <typename T, size_t nodeCount, bool bEnableOverflow>
inline fixed_vector<T, nodeCount, bEnableOverflow>::fixed_vector(const this_type &x)
    : base_type(fixed_allocator_type(mBuffer.buffer))
{
    mpBegin = mpEnd = (value_type *)&mBuffer.buffer[0];
    mpCapacity = mpBegin + nodeCount;
    assign(x.begin(), x.end());
}

template <typename T, size_t nodeCount, bool bEnableOverflow>
inline typename fixed_vector<T, nodeCount, bEnableOverflow>::this_type &
fixed_vector<T, nodeCount, bEnableOverflow>::operator=(const this_type &x)
{
    if (this != &x)
    {
        clear();
        assign(x.begin(), x.end());
    }
    return *this;
}

/// Swaps by copying: each buffer is part of its object.
template <typename T, size_t nodeCount, bool bEnableOverflow>
inline void fixed_vector<T, nodeCount, bEnableOverflow>::swap(this_type &x)
{
    const this_type temp(*this);
    *this = x;
    x = temp;
}

/// Only reduces the size if n is smaller; the buffer itself cannot change.
template <typename T, size_t nodeCount, bool bEnableOverflow>
inline void fixed_vector<T, nodeCount, bEnableOverflow>::set_capacity(size_type n)
{
    if (n < size())
        resize(n);
}

/// Back to an empty vector in the buffer, without destroying or freeing anything.
template <typename T, size_t nodeCount, bool bEnableOverflow>
inline void fixed_vector<T, nodeCount, bEnableOverflow>::reset()
{
    mpBegin = mpEnd = (value_type *)&mBuffer.buffer[0];
    mpCapacity = mpBegin + nodeCount;
}

template <typename T, size_t nodeCount, bool bEnableOverflow>
inline typename fixed_vector<T, nodeCount, bEnableOverflow>::size_type
fixed_vector<T, nodeCount, bEnableOverflow>::max_size() const
{
    return kMaxSize;
}

} // namespace plasma_eastl

#endif // PLASMA_EASTL_FIXED_VECTOR_H
