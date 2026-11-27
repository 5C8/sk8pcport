// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PlasmaSDK's EASTL (namespace plasma_eastl): map, an ordered associative container of unique keys
/// mapped to values, a shell over rbtree (internal/red_black_tree.h) with use_first as the key
/// extraction policy.
///
/// The generated file had one class written out for the binary's 3 instances (with the mapped type
/// fixed to int; 5 functions of 2 members in the binary); this is the generic template they came
/// from. It is the game's EASTL 1.05 map (EASTL/map.h) in this older EASTL's form: no insert(key)
/// extension (operator[] inserts value_type(key, T()) through insert(position, value)), no
/// node_type, insert_return_type or extract_key typedefs and no using-declarations (the PDB lists
/// none), and erase(iterator) and erase(iterator, iterator) are map's own members. The members
/// without code in the binary are declared only. PlasmaSDK has no multimap.

#ifndef PLASMA_EASTL_MAP_H
#define PLASMA_EASTL_MAP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eastl/internal/config.h"
#include "eastl/internal/red_black_tree.h"
#include "eastl/functional.h"
#include "eastl/utility.h"

/// PLASMA_EASTL_MAP_DEFAULT_NAME: the name of a map's allocator when it is given none (the binary
/// constructs plasma_eastl::allocator("EASTL map") for the default argument).
#ifndef PLASMA_EASTL_MAP_DEFAULT_NAME
    #define PLASMA_EASTL_MAP_DEFAULT_NAME "EASTL map"
#endif

#ifndef PLASMA_EASTL_MAP_DEFAULT_ALLOCATOR
    #define PLASMA_EASTL_MAP_DEFAULT_ALLOCATOR allocator_type(PLASMA_EASTL_MAP_DEFAULT_NAME)
#endif

namespace plasma_eastl {

/// map
///
/// Implements a canonical map: unique keys, each mapped to one value.
///
/// The large majority of the implementation of this class is found in the rbtree base class. We
/// control the behaviour of rbtree via template parameters.
///
template <typename Key, typename T, typename Compare = plasma_eastl::less<Key>, typename Allocator = plasma_eastl::allocator>
class map
    : public rbtree<Key, plasma_eastl::pair<const Key, T>, Compare, Allocator, plasma_eastl::use_first<plasma_eastl::pair<const Key, T> >, true, true>
{
public:
    typedef rbtree<Key, plasma_eastl::pair<const Key, T>, Compare, Allocator,
                   plasma_eastl::use_first<plasma_eastl::pair<const Key, T> >, true, true>  base_type;
    typedef map<Key, T, Compare, Allocator>                                                 this_type;
    typedef typename base_type::size_type                                                   size_type;
    typedef typename base_type::key_type                                                    key_type;
    typedef T                                                                               mapped_type;
    typedef typename base_type::value_type                                                  value_type;
    typedef typename base_type::iterator                                                    iterator;
    typedef typename base_type::const_iterator                                              const_iterator;
    typedef typename base_type::allocator_type                                              allocator_type;
    // Other types are inherited from the base class.

public:
    // 0x83296538: map<Fesl::Owner,Fesl::AssociationListOutcomeCollectionImpl *,less<Fesl::Owner>,allocator> (and 2 others)
    map(const allocator_type &allocator = PLASMA_EASTL_MAP_DEFAULT_ALLOCATOR)
        : base_type(allocator)
    {
    }

    map(const Compare &compare, const allocator_type &allocator = PLASMA_EASTL_MAP_DEFAULT_ALLOCATOR);

    map(const this_type &x);

public:
    size_type erase(const Key &key);

    iterator erase(iterator position);

    iterator erase(iterator first, iterator last);

    size_type count(const Key &key) const;

    plasma_eastl::pair<iterator, iterator> equal_range(const Key &key);

    plasma_eastl::pair<const_iterator, const_iterator> equal_range(const Key &key) const;

    /// The value mapped to k, inserted as T() first if k is not present. Of map, multimap, set and
    /// multiset, only map has operator[].
    // 0x83296578: map<Fesl::Owner,Fesl::AssociationListOutcomeCollectionImpl *,less<Fesl::Owner>,allocator> (and 1 other)
    T &operator[](const Key &k)
    {
        iterator itLower(base_type::lower_bound(k)); // itLower->first is >= k.

        if ((itLower == base_type::end()) || this->mCompare(k, (*itLower).first))
            itLower = base_type::insert(itLower, value_type(k, T()));

        return (*itLower).second;
    }
};

} // namespace plasma_eastl

#endif // PLASMA_EASTL_MAP_H
