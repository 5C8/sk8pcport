// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EASTL fixed_list: a list whose nodes live in a buffer inside the object.
///
/// The generated file had one explicit specialization per instantiation (14 classes, 16
/// functions of 3 members in the binary); this is the generic template they came from.

#ifndef EASTL_FIXED_LIST_H
#define EASTL_FIXED_LIST_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/internal/config.h"
#include "EASTL/list.h"
#include "EASTL/internal/fixed_pool.h"

namespace eastl {

/// fixed_list
///
/// Implements a list with a fixed block of memory identified by the nodeCount template
/// parameter. EASTL 1.05 hands the buffer to the node pool when the list is constructed (later
/// versions construct the pool empty and reset it onto the buffer afterwards).
///
///     T                The type of object the list holds.
///     nodeCount        The max number of objects to contain.
///     bEnableOverflow  Whether or not we should use the global heap if our object pool is exhausted.
///     Allocator        Overflow allocator, which is only used if bEnableOverflow == true. Defaults to the global heap.
///
template <typename T, size_t nodeCount, bool bEnableOverflow = true, typename Allocator = EASTLAllocatorType>
class fixed_list : public list<T, fixed_node_pool<sizeof(typename list<T>::node_type),
                               nodeCount, list<T>::kAlignment, list<T>::kAlignmentOffset, bEnableOverflow, Allocator> >
{
public:
    typedef fixed_list<T, nodeCount, bEnableOverflow, Allocator>                            this_type;
    typedef fixed_node_pool<sizeof(typename list<T>::node_type), nodeCount,
                 list<T>::kAlignment, list<T>::kAlignmentOffset, bEnableOverflow, Allocator> fixed_allocator_type;
    typedef list<T, fixed_allocator_type>                                                   base_type;
    typedef typename base_type::size_type                                                   size_type;
    typedef typename base_type::value_type                                                  value_type;
    typedef typename base_type::node_type                                                   node_type;

    static const size_type kMaxSize = nodeCount;

protected:
    char mBuffer[fixed_allocator_type::kBufferSize];    // the nodes plus one node of room for alignment

public:
    /// An empty list on the internal buffer.
    // 0x82857540: fixed_list<PoolStack<Anim::AnimTree::Animation> *,4,0,allocator> (and the other 13)
    fixed_list()
        : base_type(fixed_allocator_type(mBuffer))
    {
    }

    explicit fixed_list(size_type n)
        : base_type(fixed_allocator_type(mBuffer))
    {
        base_type::resize(n);
    }

    fixed_list(size_type n, const value_type &value)
        : base_type(fixed_allocator_type(mBuffer))
    {
        base_type::resize(n, value);
    }

    /// A list on this object's own buffer holding copies of x's elements.
    // 0x82B71DB8: fixed_list<unsigned int,16,0,allocator>
    fixed_list(const this_type &x)
        : base_type(fixed_allocator_type(mBuffer))
    {
        base_type::assign(x.begin(), x.end());
    }

    template <typename InputIterator>
    fixed_list(InputIterator first, InputIterator last)
        : base_type(fixed_allocator_type(mBuffer))
    {
        base_type::assign(first, last);
    }

    // 0x82B70BB0: fixed_list<unsigned int,16,0,allocator>
    this_type &operator=(const this_type &x)
    {
        if (this != &x)
        {
            base_type::clear();
            base_type::assign(x.begin(), x.end()); // It would probably be better to implement this like list::operator=.
        }
        return *this;
    }

    /// Swaps by copying: the buffers are part of the objects (see fixed_swap).
    void swap(this_type &x)
    {
        eastl::fixed_swap(*this, x);
    }

    /// Back to an empty list on the internal buffer, without freeing anything.
    void reset()
    {
        base_type::reset();
        base_type::get_allocator().reset(mBuffer);
    }

    size_type max_size() const
    {
        return kMaxSize;
    }
};

template <typename T, size_t nodeCount, bool bEnableOverflow, typename Allocator>
inline void swap(fixed_list<T, nodeCount, bEnableOverflow, Allocator> &a,
                 fixed_list<T, nodeCount, bEnableOverflow, Allocator> &b)
{
    eastl::fixed_swap(a, b);
}

} // namespace eastl

#endif // EASTL_FIXED_LIST_H
