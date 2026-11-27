// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PlasmaSDK's EASTL (namespace plasma_eastl): fixed_map, a map whose nodes live in a buffer inside
/// the object.
///
/// The generated file had one explicit specialization per instantiation (2 classes, 3 functions of
/// 2 members in the binary); this is the generic template they came from. It is the game's EASTL
/// 1.05 fixed_map (EASTL/fixed_map.h, the same class body: the PDB lines from the default
/// constructor to operator= are 34 apart in both) in this older EASTL's form: no overflow Allocator
/// parameter, and swap copies through a temporary as fixed_vector's does (this EASTL has no
/// fixed_swap). PlasmaSDK has no fixed_multimap.

#ifndef PLASMA_EASTL_FIXED_MAP_H
#define PLASMA_EASTL_FIXED_MAP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eastl/internal/config.h"
#include "eastl/map.h"
#include "eastl/internal/fixed_pool.h"

#include <stddef.h>

namespace plasma_eastl {

/// fixed_map
///
/// Implements a map with a fixed block of memory identified by the nodeCount template
/// parameter. The buffer is handed to the node pool when the map is constructed.
///
///     Key              The key object (key in the key/value pair).
///     T                The mapped object (value in the key/value pair).
///     nodeCount        The max number of objects to contain.
///     bEnableOverflow  Whether or not we should use the global heap if our object pool is exhausted.
///     Compare          Compare function/object for set ordering.
///
template <typename Key, typename T, size_t nodeCount, bool bEnableOverflow = true, typename Compare = plasma_eastl::less<Key> >
class fixed_map : public map<Key, T, Compare, fixed_node_pool<sizeof(typename map<Key, T>::node_type),
                             nodeCount, map<Key, T>::kValueAlignment, map<Key, T>::kValueAlignmentOffset, bEnableOverflow> >
{
public:
    typedef fixed_map<Key, T, nodeCount, bEnableOverflow, Compare>                                     this_type;
    typedef fixed_node_pool<sizeof(typename map<Key, T>::node_type), nodeCount,
                 map<Key, T>::kValueAlignment, map<Key, T>::kValueAlignmentOffset, bEnableOverflow> fixed_allocator_type;
    typedef map<Key, T, Compare, fixed_allocator_type>                                                 base_type;
    typedef typename base_type::value_type                                                             value_type;
    typedef typename base_type::node_type                                                              node_type;
    typedef typename base_type::size_type                                                              size_type;

    static const size_type kMaxSize = nodeCount;

protected:
    char mBuffer[fixed_allocator_type::kBufferSize];    // the nodes plus room for alignment

public:
    /// An empty map on the internal buffer.
    // 0x832F45E8: fixed_map<Fesl::AchievementAwardImpl *,int,50,1,less<Fesl::AchievementAwardImpl *> > (and 1 more)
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

    // 0x832F4658: fixed_map<Fesl::AchievementAwardImpl *,int,50,1,less<Fesl::AchievementAwardImpl *> >
    this_type &operator=(const this_type &x)
    {
        base_type::operator=(x);
        return *this;
    }

    /// Swaps by copying: the buffers are part of the objects.
    void swap(this_type &x)
    {
        const this_type temp(*this);
        *this = x;
        x = temp;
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

} // namespace plasma_eastl

#endif // PLASMA_EASTL_FIXED_MAP_H
