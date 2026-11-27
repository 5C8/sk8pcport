// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EASTL fixed_map and fixed_multimap: a map / multimap whose nodes live in a buffer inside the
/// object.
///
/// The generated file had one explicit specialization per instantiation (42 classes, 43
/// functions of 3 members in the binary); these are the generic templates they came from.

#ifndef EASTL_FIXED_MAP_H
#define EASTL_FIXED_MAP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/internal/config.h"
#include "EASTL/map.h"
#include "EASTL/internal/fixed_pool.h"

namespace eastl {

/// fixed_map
///
/// Implements a map with a fixed block of memory identified by the nodeCount template
/// parameter. EASTL 1.05 hands the buffer to the node pool when the map is constructed (later
/// versions construct the pool empty and reset it onto the buffer afterwards).
///
///     Key              The key object (key in the key/value pair).
///     T                The mapped object (value in the key/value pair).
///     nodeCount        The max number of objects to contain.
///     bEnableOverflow  Whether or not we should use the global heap if our object pool is exhausted.
///     Compare          Compare function/object for set ordering.
///     Allocator        Overflow allocator, which is only used if bEnableOverflow == true. Defaults to the global heap.
///
template <typename Key, typename T, size_t nodeCount, bool bEnableOverflow = true, typename Compare = eastl::less<Key>, typename Allocator = EASTLAllocatorType>
class fixed_map : public map<Key, T, Compare, fixed_node_pool<sizeof(typename map<Key, T>::node_type),
                             nodeCount, map<Key, T>::kValueAlignment, map<Key, T>::kValueAlignmentOffset, bEnableOverflow, Allocator> >
{
public:
    typedef fixed_map<Key, T, nodeCount, bEnableOverflow, Compare, Allocator>                                 this_type;
    typedef fixed_node_pool<sizeof(typename map<Key, T>::node_type), nodeCount,
                 map<Key, T>::kValueAlignment, map<Key, T>::kValueAlignmentOffset, bEnableOverflow, Allocator> fixed_allocator_type;
    typedef map<Key, T, Compare, fixed_allocator_type>                                                        base_type;
    typedef typename base_type::value_type                                                                    value_type;
    typedef typename base_type::node_type                                                                     node_type;
    typedef typename base_type::size_type                                                                     size_type;

    static const size_type kMaxSize = nodeCount;

protected:
    char mBuffer[fixed_allocator_type::kBufferSize];    // the nodes plus one node of room for alignment

public:
    /// An empty map on the internal buffer.
    // 0x828576D0: fixed_map<Util::FastString<30>,Util::FastString<30>,6,0,less<Util::FastString<30> >,xcore::eastl_allocator<2,0> > (and the other 40)
    fixed_map()
        : base_type(fixed_allocator_type(mBuffer))
    {
    }

    explicit fixed_map(const Compare &compare)
        : base_type(compare, fixed_allocator_type(mBuffer))
    {
    }

    /// A map on this object's own buffer holding x's elements.
    fixed_map(const this_type &x)
        : base_type(x.mCompare, fixed_allocator_type(mBuffer))
    {
        base_type::operator=(x);
    }

    template <typename InputIterator>
    fixed_map(InputIterator first, InputIterator last)
        : base_type(fixed_allocator_type(mBuffer))
    {
        base_type::insert(first, last);
    }

    // 0x82C82210: fixed_map<__int64,Schema::CharacterRecipeLoader *,14,1,less<__int64>,allocator>
    this_type &operator=(const this_type &x)
    {
        base_type::operator=(x);
        return *this;
    }

    /// Swaps by copying: the buffers are part of the objects (see fixed_swap).
    void swap(this_type &x)
    {
        eastl::fixed_swap(*this, x);
    }

    /// Back to an empty map on the internal buffer, without freeing anything.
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

template <typename Key, typename T, size_t nodeCount, bool bEnableOverflow, typename Compare, typename Allocator>
inline void swap(fixed_map<Key, T, nodeCount, bEnableOverflow, Compare, Allocator> &a,
                 fixed_map<Key, T, nodeCount, bEnableOverflow, Compare, Allocator> &b)
{
    eastl::fixed_swap(a, b);
}

/// fixed_multimap
///
/// Implements a multimap with a fixed block of memory identified by the nodeCount template
/// parameter. In EASTL 1.05 it has no Allocator parameter: overflow goes to EASTLAllocatorType.
///
///     Key              The key object (key in the key/value pair).
///     T                The mapped object (value in the key/value pair).
///     nodeCount        The max number of objects to contain.
///     bEnableOverflow  Whether or not we should use the global heap if our object pool is exhausted.
///     Compare          Compare function/object for set ordering.
///
template <typename Key, typename T, size_t nodeCount, bool bEnableOverflow = true, typename Compare = eastl::less<Key> >
class fixed_multimap : public multimap<Key, T, Compare, fixed_node_pool<sizeof(typename multimap<Key, T>::node_type),
                                       nodeCount, multimap<Key, T>::kValueAlignment, multimap<Key, T>::kValueAlignmentOffset, bEnableOverflow> >
{
public:
    typedef fixed_multimap<Key, T, nodeCount, bEnableOverflow, Compare>                                                  this_type;
    typedef fixed_node_pool<sizeof(typename multimap<Key, T>::node_type), nodeCount,
                 multimap<Key, T>::kValueAlignment, multimap<Key, T>::kValueAlignmentOffset, bEnableOverflow>            fixed_allocator_type;
    typedef multimap<Key, T, Compare, fixed_allocator_type>                                                              base_type;
    typedef typename base_type::value_type                                                                               value_type;
    typedef typename base_type::node_type                                                                                node_type;
    typedef typename base_type::size_type                                                                                size_type;

    static const size_type kMaxSize = nodeCount;

protected:
    char mBuffer[fixed_allocator_type::kBufferSize];    // the nodes plus one node of room for alignment

public:
    /// An empty multimap on the internal buffer.
    // 0x829D0278: fixed_multimap<assman::cAssetID,unsigned int,64,1,less<assman::cAssetID> >
    fixed_multimap()
        : base_type(fixed_allocator_type(mBuffer))
    {
    }

    explicit fixed_multimap(const Compare &compare)
        : base_type(compare, fixed_allocator_type(mBuffer))
    {
    }

    /// A multimap on this object's own buffer holding x's elements.
    fixed_multimap(const this_type &x)
        : base_type(x.mCompare, fixed_allocator_type(mBuffer))
    {
        base_type::operator=(x);
    }

    template <typename InputIterator>
    fixed_multimap(InputIterator first, InputIterator last)
        : base_type(fixed_allocator_type(mBuffer))
    {
        base_type::insert(first, last);
    }

    this_type &operator=(const this_type &x)
    {
        base_type::operator=(x);
        return *this;
    }

    /// Swaps by copying: the buffers are part of the objects (see fixed_swap).
    void swap(this_type &x)
    {
        eastl::fixed_swap(*this, x);
    }

    /// Back to an empty multimap on the internal buffer, without freeing anything.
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

template <typename Key, typename T, size_t nodeCount, bool bEnableOverflow, typename Compare>
inline void swap(fixed_multimap<Key, T, nodeCount, bEnableOverflow, Compare> &a,
                 fixed_multimap<Key, T, nodeCount, bEnableOverflow, Compare> &b)
{
    eastl::fixed_swap(a, b);
}

} // namespace eastl

#endif // EASTL_FIXED_MAP_H
