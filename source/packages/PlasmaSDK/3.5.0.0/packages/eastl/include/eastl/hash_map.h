// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PlasmaSDK's EASTL (namespace plasma_eastl): hash_map, a hashed associative container (see
/// internal/hashtable.h), based on the TR1 reference implementation of unordered_map.
///
/// The generated file had one explicit specialization per instantiation (2 classes, 3 functions of
/// 3 members in the binary); this is the generic template they came from. It is the game's EASTL
/// 1.05 hash_map (EASTL/hash_map.h; the PDB lines of the two constructors are 15 apart in both) in
/// this older EASTL's form: there is no insert(key) extension (operator[] follows the second
/// constructor 22 lines later, room for the range constructor only), so no insert_return_type and
/// iterator typedefs either (the PDB lists the other typedefs). PlasmaSDK has no hash_multimap.

#ifndef PLASMA_EASTL_HASH_MAP_H
#define PLASMA_EASTL_HASH_MAP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eastl/internal/config.h"
#include "eastl/internal/hashtable.h"
#include "eastl/functional.h"
#include "eastl/utility.h"

/// PLASMA_EASTL_HASH_MAP_DEFAULT_NAME: the name of a hash_map's allocator when it is given none.
#ifndef PLASMA_EASTL_HASH_MAP_DEFAULT_NAME
    #define PLASMA_EASTL_HASH_MAP_DEFAULT_NAME "EASTL hash_map"
#endif

#ifndef PLASMA_EASTL_HASH_MAP_DEFAULT_ALLOCATOR
    #define PLASMA_EASTL_HASH_MAP_DEFAULT_ALLOCATOR allocator_type(PLASMA_EASTL_HASH_MAP_DEFAULT_NAME)
#endif

namespace plasma_eastl {

/// hash_map
///
/// Implements a hash_map, which is a hashed associative container. Lookups are O(1) (that is,
/// they are fast) but the container is not sorted.
///
/// set_max_load_factor
/// If you want to make a hashtable never increase its bucket usage, call set_max_load_factor
/// with a very high value such as 100000.f.
///
/// bCacheHashCode
/// Stores the hash code of the key within the map, so that rehashing need not call the hash
/// function: useful when hashing the key is very expensive.
///
template <typename Key, typename T, typename Hash = plasma_eastl::hash<Key>, typename Predicate = plasma_eastl::equal_to<Key>,
          typename Allocator = plasma_eastl::allocator, bool bCacheHashCode = false>
class hash_map
    : public hashtable<Key, plasma_eastl::pair<const Key, T>, Allocator, plasma_eastl::use_first<plasma_eastl::pair<const Key, T> >, Predicate,
                       Hash, mod_range_hashing, default_ranged_hash, prime_rehash_policy, bCacheHashCode, true, true>
{
public:
    typedef hashtable<Key, plasma_eastl::pair<const Key, T>, Allocator,
                      plasma_eastl::use_first<plasma_eastl::pair<const Key, T> >,
                      Predicate, Hash, mod_range_hashing, default_ranged_hash,
                      prime_rehash_policy, bCacheHashCode, true, true>        base_type;
    typedef hash_map<Key, T, Hash, Predicate, Allocator, bCacheHashCode>      this_type;
    typedef typename base_type::size_type                                     size_type;
    typedef typename base_type::key_type                                      key_type;
    typedef T                                                                 mapped_type;
    typedef typename base_type::value_type                                    value_type;     // pair<const key_type, mapped_type>
    typedef typename base_type::allocator_type                                allocator_type;
    typedef typename base_type::node_type                                     node_type;

public:
    /// An empty map; allocates nothing until the first insertion.
    // 0x83278640: hash_map<int,Fesl::FSM::State *,hash<int>,equal_to<int>,allocator,0>
    explicit hash_map(const allocator_type &allocator = PLASMA_EASTL_HASH_MAP_DEFAULT_ALLOCATOR)
        : base_type(0, Hash(), mod_range_hashing(), default_ranged_hash(),
                    Predicate(), plasma_eastl::use_first<plasma_eastl::pair<const Key, T> >(), allocator)
    {
    }

    /// An empty map starting with (a prime no smaller than) nBucketCount buckets. Give an
    /// appropriate value to keep the buckets from being reallocated.
    // 0x832AC428: hash_map<int,fixed_string<char,64,1>,hash<int>,equal_to<int>,fixed_hashtable_allocator<66,92,64,4,0,1>,0>
    explicit hash_map(size_type nBucketCount, const Hash &hashFunction = Hash(),
                      const Predicate &predicate = Predicate(), const allocator_type &allocator = PLASMA_EASTL_HASH_MAP_DEFAULT_ALLOCATOR)
        : base_type(nBucketCount, hashFunction, mod_range_hashing(), default_ranged_hash(),
                    predicate, plasma_eastl::use_first<plasma_eastl::pair<const Key, T> >(), allocator)
    {
    }

    /// A map of [first, last). A bucket count less than 2 sizes the table for the range.
    template <typename ForwardIterator>
    hash_map(ForwardIterator first, ForwardIterator last, size_type nBucketCount = 0, const Hash &hashFunction = Hash(),
             const Predicate &predicate = Predicate(), const allocator_type &allocator = PLASMA_EASTL_HASH_MAP_DEFAULT_ALLOCATOR)
        : base_type(first, last, nBucketCount, hashFunction, mod_range_hashing(), default_ranged_hash(),
                    predicate, plasma_eastl::use_first<plasma_eastl::pair<const Key, T> >(), allocator)
    {
    }

    /// The value for key, inserted as mapped_type() if the key is not present.
    // 0x832ABEE8: hash_map<int,fixed_string<char,64,1>,hash<int>,equal_to<int>,fixed_hashtable_allocator<66,92,64,4,0,1>,0>
    mapped_type &operator[](const key_type &key)
    {
        const typename base_type::iterator it = base_type::find(key);
        if (it != base_type::end())
            return (*it).second;
        return (*base_type::insert(value_type(key, mapped_type())).first).second;
    }
};

} // namespace plasma_eastl

#endif // PLASMA_EASTL_HASH_MAP_H
