// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EASTL fixed_set and fixed_multiset: a set / multiset whose nodes live in a buffer inside the
/// object.
///
/// The generated file had one explicit specialization per instantiation (5 fixed_set classes, 5
/// functions of 1 member in the binary); these are the generic templates they came from.

#ifndef EASTL_FIXED_SET_H
#define EASTL_FIXED_SET_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/internal/config.h"
#include "EASTL/set.h"
#include "EASTL/internal/fixed_pool.h"

namespace eastl {

/// fixed_set
///
/// Implements a set with a fixed block of memory identified by the nodeCount template parameter.
/// In EASTL 1.05 it has no Allocator parameter, as its PDB names show: overflow goes to
/// EASTLAllocatorType. The buffer is handed to the node pool when the set is constructed (later
/// versions construct the pool empty and reset it onto the buffer afterwards).
///
///     Key              The type of object the set holds (a.k.a. value).
///     nodeCount        The max number of objects to contain.
///     bEnableOverflow  Whether or not we should use the global heap if our object pool is exhausted.
///     Compare          Compare function/object for set ordering.
///
template <typename Key, size_t nodeCount, bool bEnableOverflow = true, typename Compare = eastl::less<Key> >
class fixed_set : public set<Key, Compare, fixed_node_pool<sizeof(typename set<Key>::node_type),
                             nodeCount, set<Key>::kValueAlignment, set<Key>::kValueAlignmentOffset, bEnableOverflow> >
{
public:
    typedef fixed_set<Key, nodeCount, bEnableOverflow, Compare>                                  this_type;
    typedef fixed_node_pool<sizeof(typename set<Key>::node_type), nodeCount,
                 set<Key>::kValueAlignment, set<Key>::kValueAlignmentOffset, bEnableOverflow>     fixed_allocator_type;
    typedef set<Key, Compare, fixed_allocator_type>                                               base_type;
    typedef typename base_type::node_type                                                         node_type;
    typedef typename base_type::size_type                                                         size_type;

    static const size_type kMaxSize = nodeCount;

protected:
    char mBuffer[fixed_allocator_type::kBufferSize];    // the nodes plus one node of room for alignment

public:
    /// An empty set on the internal buffer.
    // 0x82B06730: fixed_set<KDObjDist<Sk8::util::tListProxy<Sk8::LivingWorld::tRAINItemData> >,256,1,...>
    // 0x82B067B0: fixed_set<KDObjDist<Sk8::util::tListProxy<Sk8::ILivingEntity> >,256,1,...>
    // 0x82BD6518: fixed_set<Pathogen::tMeshEdge,256,0,...>
    // 0x82BD6598: fixed_set<Sk8::util::tListProxy<Pathogen::PathCellProxy>,512,0,...>
    // 0x82E438D0: fixed_set<KDObjDist<Sk8::util::tListProxy<pegasus::tWayPoint> >,256,1,...>
    fixed_set()
        : base_type(fixed_allocator_type(mBuffer))
    {
    }

    explicit fixed_set(const Compare &compare)
        : base_type(compare, fixed_allocator_type(mBuffer))
    {
    }

    /// A set on this object's own buffer holding x's elements.
    fixed_set(const this_type &x)
        : base_type(x.mCompare, fixed_allocator_type(mBuffer))
    {
        base_type::operator=(x);
    }

    template <typename InputIterator>
    fixed_set(InputIterator first, InputIterator last)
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

    /// Back to an empty set on the internal buffer, without freeing anything.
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

template <typename Key, size_t nodeCount, bool bEnableOverflow, typename Compare>
inline void swap(fixed_set<Key, nodeCount, bEnableOverflow, Compare> &a,
                 fixed_set<Key, nodeCount, bEnableOverflow, Compare> &b)
{
    eastl::fixed_swap(a, b);
}

/// fixed_multiset
///
/// Implements a multiset with a fixed block of memory identified by the nodeCount template
/// parameter; not instantiated in the game, written in the fixed_set form.
///
///     Key              The type of object the set holds (a.k.a. value).
///     nodeCount        The max number of objects to contain.
///     bEnableOverflow  Whether or not we should use the global heap if our object pool is exhausted.
///     Compare          Compare function/object for set ordering.
///
template <typename Key, size_t nodeCount, bool bEnableOverflow = true, typename Compare = eastl::less<Key> >
class fixed_multiset : public multiset<Key, Compare, fixed_node_pool<sizeof(typename multiset<Key>::node_type),
                                       nodeCount, multiset<Key>::kValueAlignment, multiset<Key>::kValueAlignmentOffset, bEnableOverflow> >
{
public:
    typedef fixed_multiset<Key, nodeCount, bEnableOverflow, Compare>                                       this_type;
    typedef fixed_node_pool<sizeof(typename multiset<Key>::node_type), nodeCount,
                 multiset<Key>::kValueAlignment, multiset<Key>::kValueAlignmentOffset, bEnableOverflow>     fixed_allocator_type;
    typedef multiset<Key, Compare, fixed_allocator_type>                                                    base_type;
    typedef typename base_type::node_type                                                                   node_type;
    typedef typename base_type::size_type                                                                   size_type;

    static const size_type kMaxSize = nodeCount;

protected:
    char mBuffer[fixed_allocator_type::kBufferSize];    // the nodes plus one node of room for alignment

public:
    /// An empty multiset on the internal buffer.
    fixed_multiset()
        : base_type(fixed_allocator_type(mBuffer))
    {
    }

    explicit fixed_multiset(const Compare &compare)
        : base_type(compare, fixed_allocator_type(mBuffer))
    {
    }

    /// A multiset on this object's own buffer holding x's elements.
    fixed_multiset(const this_type &x)
        : base_type(x.mCompare, fixed_allocator_type(mBuffer))
    {
        base_type::operator=(x);
    }

    template <typename InputIterator>
    fixed_multiset(InputIterator first, InputIterator last)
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

    /// Back to an empty multiset on the internal buffer, without freeing anything.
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

template <typename Key, size_t nodeCount, bool bEnableOverflow, typename Compare>
inline void swap(fixed_multiset<Key, nodeCount, bEnableOverflow, Compare> &a,
                 fixed_multiset<Key, nodeCount, bEnableOverflow, Compare> &b)
{
    eastl::fixed_swap(a, b);
}

} // namespace eastl

#endif // EASTL_FIXED_SET_H
