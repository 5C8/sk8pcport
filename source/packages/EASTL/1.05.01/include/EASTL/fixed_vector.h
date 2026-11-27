// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EASTL fixed_vector: a vector whose elements live in a buffer inside the object. With
/// overflow enabled a vector that outgrows the buffer moves to the overflow allocator; without,
/// outgrowing it is an error.
///
/// The generated file had one explicit specialization per instantiation (147 classes, 168
/// functions of 5 members in the binary); this is the one generic definition they came from.

#ifndef EASTL_FIXED_VECTOR_H
#define EASTL_FIXED_VECTOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/internal/config.h"
#include "EASTL/vector.h"
#include "EASTL/internal/fixed_pool.h"

#include <stddef.h>

namespace eastl {

/// fixed_vector
///
/// A fixed_vector with bEnableOverflow == true behaves as a regular vector. With
/// bEnableOverflow == false its capacity can never grow beyond nodeCount: an operation that
/// would need more room fails (fixed_vector_allocator asserts).
///
/// Template parameters:
///     T                The type of object the vector holds.
///     nodeCount        The number of objects the internal buffer holds (at least 1).
///     bEnableOverflow  Whether to fall back to Allocator once the buffer is used up.
///     Allocator        The overflow allocator, used only if bEnableOverflow is true.
///
/// Example usage:
///    fixed_vector<Widget, 128, true> fixedVector;
///
///    fixedVector.push_back(Widget());
///    fixedVector.resize(200);
///    fixedVector.clear();
///
template <typename T, size_t nodeCount, bool bEnableOverflow = true, typename Allocator = EASTLAllocatorType>
class fixed_vector : public vector<T, fixed_vector_allocator<sizeof(T), nodeCount, vector<T>::kAlignment, vector<T>::kAlignmentOffset, bEnableOverflow, Allocator> >
{
public:
    typedef fixed_vector_allocator<sizeof(T), nodeCount, vector<T>::kAlignment,
                                   vector<T>::kAlignmentOffset, bEnableOverflow, Allocator> fixed_allocator_type;
    typedef vector<T, fixed_allocator_type>                                             base_type;
    typedef fixed_vector<T, nodeCount, bEnableOverflow, Allocator>                      this_type;
    typedef typename base_type::size_type                                               size_type;
    typedef typename base_type::value_type                                              value_type;
    typedef aligned_buffer<nodeCount * sizeof(T), vector<T>::kAlignment>                aligned_buffer_type;

    static const size_type kMaxSize = nodeCount;

    using base_type::mAllocator;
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

    template <typename InputIterator>
    fixed_vector(InputIterator first, InputIterator last);

    // No user-declared destructor (compiler-generated in all 147 PDB instances): the implicit one
    // runs vector's destructor, which destroys the elements; the allocator frees only memory that
    // is not the buffer.

    this_type &operator=(const this_type &x);

    void swap(this_type &x);

    void      set_capacity(size_type n);
    void      reset();
    size_type max_size() const;     ///< The fixed size: nodeCount.
};

///////////////////////////////////////////////////////////////////////
// fixed_vector
///////////////////////////////////////////////////////////////////////

// Every constructor starts the same way: the base vector is made with an allocator on the
// internal buffer (the overflow allocator keeps its default name, "EASTL"), then pointed at that
// buffer as an empty vector with room for nodeCount elements.

// 0x82824358: fixed_vector<Sk8::AI::Move *,5,0,allocator> (and 144 more; 0x829F92D0 shows the overflow allocator for Vector3,32,1)
template <typename T, size_t nodeCount, bool bEnableOverflow, typename Allocator>
inline fixed_vector<T, nodeCount, bEnableOverflow, Allocator>::fixed_vector()
    : base_type(fixed_allocator_type(mBuffer.buffer))
{
    mpBegin = mpEnd = (value_type *)&mBuffer.buffer[0];
    mpCapacity = mpBegin + nodeCount;
}

/// n value-initialized elements.
template <typename T, size_t nodeCount, bool bEnableOverflow, typename Allocator>
inline fixed_vector<T, nodeCount, bEnableOverflow, Allocator>::fixed_vector(size_type n)
    : base_type(fixed_allocator_type(mBuffer.buffer))
{
    mpBegin = mpEnd = (value_type *)&mBuffer.buffer[0];
    mpCapacity = mpBegin + nodeCount;
    resize(n);
}

/// n copies of value.
template <typename T, size_t nodeCount, bool bEnableOverflow, typename Allocator>
inline fixed_vector<T, nodeCount, bEnableOverflow, Allocator>::fixed_vector(size_type n, const value_type &value)
    : base_type(fixed_allocator_type(mBuffer.buffer))
{
    mpBegin = mpEnd = (value_type *)&mBuffer.buffer[0];
    mpCapacity = mpBegin + nodeCount;
    resize(n, value);
}

/// Copies x's elements into this vector's own buffer (the buffers are never shared).
// 0x829DEE98: fixed_vector<ChallengeRuntime::cActivity *,128,1,allocator> (and 14 more)
template <typename T, size_t nodeCount, bool bEnableOverflow, typename Allocator>
inline fixed_vector<T, nodeCount, bEnableOverflow, Allocator>::fixed_vector(const this_type &x)
    : base_type(fixed_allocator_type(mBuffer.buffer))
{
    mpBegin = mpEnd = (value_type *)&mBuffer.buffer[0];
    mpCapacity = mpBegin + nodeCount;
    assign(x.begin(), x.end());
}

/// The elements of [first, last); two integers are taken as (count, value), as in vector::assign.
/// (Not in the binary; the PDB line numbers of the members around it show EASTL 1.05 had it.)
template <typename T, size_t nodeCount, bool bEnableOverflow, typename Allocator>
template <typename InputIterator>
fixed_vector<T, nodeCount, bEnableOverflow, Allocator>::fixed_vector(InputIterator first, InputIterator last)
    : base_type(fixed_allocator_type(mBuffer.buffer))
{
    mpBegin = mpEnd = (value_type *)&mBuffer.buffer[0];
    mpCapacity = mpBegin + nodeCount;
    base_type::DoAssign(first, last, is_integral<InputIterator>());
}

/// Destroys the current elements, then copies x's.
// 0x829DEF10: fixed_vector<ChallengeRuntime::cActivity *,128,1,allocator> (and 5 more; 0x82CFBF10 shows clear() destroying MessageData)
template <typename T, size_t nodeCount, bool bEnableOverflow, typename Allocator>
inline typename fixed_vector<T, nodeCount, bEnableOverflow, Allocator>::this_type &
fixed_vector<T, nodeCount, bEnableOverflow, Allocator>::operator=(const this_type &x)
{
    if (this != &x)
    {
        clear();
        assign(x.begin(), x.end());
    }
    return *this;
}

/// Swaps by copying: the buffers are part of the objects (see fixed_swap).
// 0x82D00B88: fixed_vector<Sk8::Net::InboundMessageQueue::MessageData,32,1,allocator>
template <typename T, size_t nodeCount, bool bEnableOverflow, typename Allocator>
inline void fixed_vector<T, nodeCount, bEnableOverflow, Allocator>::swap(this_type &x)
{
    eastl::fixed_swap(*this, x);
}

/// Only reduces the size if n is smaller, as vector::set_capacity does; the buffer itself
/// cannot change.
template <typename T, size_t nodeCount, bool bEnableOverflow, typename Allocator>
inline void fixed_vector<T, nodeCount, bEnableOverflow, Allocator>::set_capacity(size_type n)
{
    if (n < size())
        resize(n);
}

/// Back to an empty vector in the buffer, without destroying or freeing anything.
// 0x82D6F568: fixed_vector<Sk8::Physics::Skateboard::AppliedSkateboardForce,19,1,allocator>
template <typename T, size_t nodeCount, bool bEnableOverflow, typename Allocator>
inline void fixed_vector<T, nodeCount, bEnableOverflow, Allocator>::reset()
{
    mpBegin = mpEnd = (value_type *)&mBuffer.buffer[0];
    mpCapacity = mpBegin + nodeCount;
}

template <typename T, size_t nodeCount, bool bEnableOverflow, typename Allocator>
inline typename fixed_vector<T, nodeCount, bEnableOverflow, Allocator>::size_type
fixed_vector<T, nodeCount, bEnableOverflow, Allocator>::max_size() const
{
    return kMaxSize;
}

///////////////////////////////////////////////////////////////////////
// Global operators
///////////////////////////////////////////////////////////////////////

// operator ==, !=, <, >, <=, >= come from vector.

template <typename T, size_t nodeCount, bool bEnableOverflow, typename Allocator>
inline void swap(fixed_vector<T, nodeCount, bEnableOverflow, Allocator> &a,
                 fixed_vector<T, nodeCount, bEnableOverflow, Allocator> &b)
{
    eastl::fixed_swap(a, b);
}

} // namespace eastl

#endif // EASTL_FIXED_VECTOR_H
