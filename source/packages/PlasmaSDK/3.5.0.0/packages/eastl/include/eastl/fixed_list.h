// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PlasmaSDK's EASTL (namespace plasma_eastl): fixed_list, a list whose nodes live in a buffer
/// inside the object.
///
/// The generated file had one explicit specialization per instantiation (6 classes, 10 functions
/// of 3 members in the binary); this is the generic template they came from. It is the game's
/// EASTL 1.05 fixed_list (EASTL/fixed_list.h) in this older EASTL's form, as plasma fixed_map:
/// no overflow Allocator parameter, and swap copies through a temporary (this EASTL has no
/// fixed_swap).

#ifndef PLASMA_EASTL_FIXED_LIST_H
#define PLASMA_EASTL_FIXED_LIST_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eastl/internal/config.h"
#include "eastl/list.h"
#include "eastl/internal/fixed_pool.h"

#include <stddef.h>

namespace plasma_eastl {

/// fixed_list
///
/// Implements a list with a fixed block of memory identified by the nodeCount template
/// parameter. The buffer is handed to the node pool when the list is constructed.
///
///     T                The type of object the list holds.
///     nodeCount        The max number of objects to contain.
///     bEnableOverflow  Whether or not we should use the global heap if our object pool is exhausted.
///
template <typename T, size_t nodeCount, bool bEnableOverflow = true>
class fixed_list : public list<T, fixed_node_pool<sizeof(typename list<T>::node_type),
                               nodeCount, list<T>::kAlignment, list<T>::kAlignmentOffset, bEnableOverflow> >
{
public:
    typedef fixed_list<T, nodeCount, bEnableOverflow>                                       this_type;
    typedef fixed_node_pool<sizeof(typename list<T>::node_type), nodeCount,
                 list<T>::kAlignment, list<T>::kAlignmentOffset, bEnableOverflow>            fixed_allocator_type;
    typedef list<T, fixed_allocator_type>                                                   base_type;
    typedef typename base_type::size_type                                                   size_type;
    typedef typename base_type::value_type                                                  value_type;
    typedef typename base_type::node_type                                                   node_type;

    static const size_type kMaxSize = nodeCount;

protected:
    char mBuffer[fixed_allocator_type::kBufferSize];    // the nodes plus one node of room for alignment

public:
    /// An empty list on the internal buffer.
    // 0x8334C488: fixed_list<unsigned int,32,0> (and 4 more)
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
    // 0x83355668: fixed_list<unsigned int,32,0>
    // 0x833558E8: fixed_list<Fesl::Transaction,16,1>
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

    // 0x833441A8: fixed_list<Fesl::GameManagerGameImpl::BackupMessageT,32,1> (and 2 more)
    this_type &operator=(const this_type &x)
    {
        if (this != &x)
        {
            base_type::clear();
            base_type::assign(x.begin(), x.end()); // It would probably be better to implement this like list::operator=.
        }
        return *this;
    }

    /// Swaps by copying: the buffers are part of the objects.
    void swap(this_type &x)
    {
        const this_type temp(*this);
        *this = x;
        x = temp;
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

} // namespace plasma_eastl

#endif // PLASMA_EASTL_FIXED_LIST_H
