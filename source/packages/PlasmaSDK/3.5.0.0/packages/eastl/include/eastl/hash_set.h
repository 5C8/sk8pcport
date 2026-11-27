// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PlasmaSDK's EASTL (namespace plasma_eastl): hash_set, a hashed unique-item container (see
/// internal/hashtable.h), based on the TR1 reference implementation of unordered_set.
///
/// The generated file had the one instantiation in the binary (hash_set<int>, its allocator
/// constructor) as a broken explicit specialization; this is the generic template, in the form of
/// this EASTL's hash_map.h: the two constructors the PDB lists, the allocator one taking the default
/// allocator (the binary has the "EASTL hash_set" name strings). PlasmaSDK has no hash_multiset.

#ifndef PLASMA_EASTL_HASH_SET_H
#define PLASMA_EASTL_HASH_SET_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eastl/internal/config.h"
#include "eastl/internal/hashtable.h"
#include "eastl/functional.h"
#include "eastl/utility.h"

/// PLASMA_EASTL_HASH_SET_DEFAULT_NAME: the name of a hash_set's allocator when it is given none.
#ifndef PLASMA_EASTL_HASH_SET_DEFAULT_NAME
    #define PLASMA_EASTL_HASH_SET_DEFAULT_NAME "EASTL hash_set"
#endif

#ifndef PLASMA_EASTL_HASH_SET_DEFAULT_ALLOCATOR
    #define PLASMA_EASTL_HASH_SET_DEFAULT_ALLOCATOR allocator_type(PLASMA_EASTL_HASH_SET_DEFAULT_NAME)
#endif

namespace plasma_eastl {

/// hash_set
///
/// Implements a hash_set, which is a hashed unique-item container. Lookups are O(1) (that is,
/// they are fast) but the container is not sorted. Note that lookups are only O(1) if the hash
/// table is well-distributed (non-colliding).
///
/// set_max_load_factor
/// If you want to make a hashtable never increase its bucket usage, call set_max_load_factor
/// with a very high value such as 100000.f.
///
/// bCacheHashCode
/// Stores the hash code of the value within the set, so that rehashing need not call the hash
/// function: useful when hashing the value is very expensive.
///
template <typename Value, typename Hash = plasma_eastl::hash<Value>, typename Predicate = plasma_eastl::equal_to<Value>,
          typename Allocator = plasma_eastl::allocator, bool bCacheHashCode = false>
class hash_set
    : public hashtable<Value, Value, Allocator, plasma_eastl::use_self<Value>, Predicate,
                       Hash, mod_range_hashing, default_ranged_hash, prime_rehash_policy, bCacheHashCode, false, true>
{
public:
    typedef hashtable<Value, Value, Allocator, plasma_eastl::use_self<Value>, Predicate,
                      Hash, mod_range_hashing, default_ranged_hash,
                      prime_rehash_policy, bCacheHashCode, false, true>       base_type;
    typedef hash_set<Value, Hash, Predicate, Allocator, bCacheHashCode>       this_type;
    typedef typename base_type::size_type                                     size_type;
    typedef typename base_type::value_type                                    value_type;
    typedef typename base_type::allocator_type                                allocator_type;
    typedef typename base_type::node_type                                     node_type;

public:
    /// An empty set; allocates nothing until the first insertion.
    // 0x8333D548: hash_set<int,hash<int>,equal_to<int>,allocator,0>
    explicit hash_set(const allocator_type &allocator = PLASMA_EASTL_HASH_SET_DEFAULT_ALLOCATOR)
        : base_type(0, Hash(), mod_range_hashing(), default_ranged_hash(), Predicate(), plasma_eastl::use_self<Value>(), allocator)
    {
        // Empty
    }

    /// An empty set starting with (a prime no smaller than) nBucketCount buckets. Give an
    /// appropriate value to keep the buckets from being reallocated.
    explicit hash_set(size_type nBucketCount, const Hash &hashFunction = Hash(), const Predicate &predicate = Predicate(),
                      const allocator_type &allocator = PLASMA_EASTL_HASH_SET_DEFAULT_ALLOCATOR)
        : base_type(nBucketCount, hashFunction, mod_range_hashing(), default_ranged_hash(), predicate, plasma_eastl::use_self<Value>(), allocator)
    {
        // Empty
    }
};

} // namespace plasma_eastl

#endif // PLASMA_EASTL_HASH_SET_H
