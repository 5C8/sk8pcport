// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EASTL hash_map and hash_multimap: hashed associative containers (see internal/hashtable.h),
/// based on the TR1 reference implementation of unordered_map.
///
/// The generated file had one explicit specialization per instantiation (72 classes, 103
/// functions of 4 members in the binary, all hash_map); these are the generic templates they
/// came from.

#ifndef EASTL_HASH_MAP_H
#define EASTL_HASH_MAP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/internal/config.h"
#include "EASTL/internal/hashtable.h"
#include "EASTL/functional.h"
#include "EASTL/utility.h"

/// EASTL_HASH_MAP_DEFAULT_NAME: the name of a hash_map's allocator when it is given none.
#ifndef EASTL_HASH_MAP_DEFAULT_NAME
    #define EASTL_HASH_MAP_DEFAULT_NAME EASTL_DEFAULT_NAME_PREFIX " hash_map"  // "EASTL hash_map"
#endif

/// EASTL_HASH_MULTIMAP_DEFAULT_NAME: the name of a hash_multimap's allocator when it is given none.
#ifndef EASTL_HASH_MULTIMAP_DEFAULT_NAME
    #define EASTL_HASH_MULTIMAP_DEFAULT_NAME EASTL_DEFAULT_NAME_PREFIX " hash_multimap"    // "EASTL hash_multimap"
#endif

#ifndef EASTL_HASH_MAP_DEFAULT_ALLOCATOR
    #define EASTL_HASH_MAP_DEFAULT_ALLOCATOR allocator_type(EASTL_HASH_MAP_DEFAULT_NAME)
#endif

#ifndef EASTL_HASH_MULTIMAP_DEFAULT_ALLOCATOR
    #define EASTL_HASH_MULTIMAP_DEFAULT_ALLOCATOR allocator_type(EASTL_HASH_MULTIMAP_DEFAULT_NAME)
#endif

namespace eastl {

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
/// find_as
/// Finds with a key of a type other than the key type, e.g. a hash_map of strings searched by
/// char pointers without converting them to strings.
///
/// Example find_as usage:
///     hash_map<string, int> hashMap;
///     i = hashMap.find_as("hello");    // Use default hash and compare.
///
/// Example find_as usage (namespaces omitted for brevity):
///     hash_map<string, int> hashMap;
///     i = hashMap.find_as("hello", hash<char*>(), equal_to_2<string, char*>());
///
template <typename Key, typename T, typename Hash = eastl::hash<Key>, typename Predicate = eastl::equal_to<Key>,
          typename Allocator = EASTLAllocatorType, bool bCacheHashCode = false>
class hash_map
    : public hashtable<Key, eastl::pair<const Key, T>, Allocator, eastl::use_first<eastl::pair<const Key, T> >, Predicate,
                       Hash, mod_range_hashing, default_ranged_hash, prime_rehash_policy, bCacheHashCode, true, true>
{
public:
    typedef hashtable<Key, eastl::pair<const Key, T>, Allocator,
                      eastl::use_first<eastl::pair<const Key, T> >,
                      Predicate, Hash, mod_range_hashing, default_ranged_hash,
                      prime_rehash_policy, bCacheHashCode, true, true>        base_type;
    typedef hash_map<Key, T, Hash, Predicate, Allocator, bCacheHashCode>      this_type;
    typedef typename base_type::size_type                                     size_type;
    typedef typename base_type::key_type                                      key_type;
    typedef T                                                                 mapped_type;
    typedef typename base_type::value_type                                    value_type;     // pair<const key_type, mapped_type>
    typedef typename base_type::allocator_type                                allocator_type;
    typedef typename base_type::node_type                                     node_type;
    typedef typename base_type::insert_return_type                            insert_return_type;
    typedef typename base_type::iterator                                      iterator;

    using base_type::insert;

public:
    /// An empty map; allocates nothing until the first insertion.
    // 0x8284F958: hash_map<Util::FastString<36>,Anim::ChannelAnimatable::Channel *,Util::FastString<36>::Hash,equal_to<Util::FastString<36> >,allocator,0> (and 31 more)
    explicit hash_map(const allocator_type &allocator = EASTL_HASH_MAP_DEFAULT_ALLOCATOR)
        : base_type(0, Hash(), mod_range_hashing(), default_ranged_hash(),
                    Predicate(), eastl::use_first<eastl::pair<const Key, T> >(), allocator)
    {
    }

    /// An empty map starting with (a prime no smaller than) nBucketCount buckets. Give an
    /// appropriate value to keep the buckets from being reallocated.
    // 0x828326A0: hash_map<Sk8::AIPath::AIPathID,Sk8::AIPath::AIPathAlias *,Sk8::AIPath::AIPathID_hash,equal_to<Sk8::AIPath::AIPathID>,fixed_hashtable_allocator<5,24,512,4,0,1,xcore::eastl_allocator<1,1> >,0> (and 38 more)
    explicit hash_map(size_type nBucketCount, const Hash &hashFunction = Hash(),
                      const Predicate &predicate = Predicate(), const allocator_type &allocator = EASTL_HASH_MAP_DEFAULT_ALLOCATOR)
        : base_type(nBucketCount, hashFunction, mod_range_hashing(), default_ranged_hash(),
                    predicate, eastl::use_first<eastl::pair<const Key, T> >(), allocator)
    {
    }

    /// A map of [first, last). A bucket count less than 2 sizes the table for the range.
    template <typename ForwardIterator>
    hash_map(ForwardIterator first, ForwardIterator last, size_type nBucketCount = 0, const Hash &hashFunction = Hash(),
             const Predicate &predicate = Predicate(), const allocator_type &allocator = EASTL_HASH_MAP_DEFAULT_ALLOCATOR)
        : base_type(first, last, nBucketCount, hashFunction, mod_range_hashing(), default_ranged_hash(),
                    predicate, eastl::use_first<eastl::pair<const Key, T> >(), allocator)
    {
    }

    /// Inserts an element with the given key and a default-constructed value, unless the key is
    /// present: an extension that avoids making a mapped_type on the stack and copying it.
    // 0x838F2510: hash_map<Sk8::BE::PARTSLOT,vector<Sk8::BE::_CACPartID,allocator>,Sk8::BE::PARTSLOT_Hash,equal_to<Sk8::BE::PARTSLOT>,allocator,0>
    insert_return_type insert(const key_type &key)
    {
        return base_type::DoInsertKey(key, true_type());
    }

    /// The value for key, inserted as mapped_type() if the key is not present.
    // 0x828345D0: hash_map<Sk8::AIPath::AIPathID,Sk8::AIPath::AIPathAlias *,Sk8::AIPath::AIPathID_hash,...> (and 30 more)
    mapped_type &operator[](const key_type &key)
    {
        const typename base_type::iterator it = base_type::find(key);
        if (it != base_type::end())
            return (*it).second;
        return (*base_type::insert(value_type(key, mapped_type())).first).second;
    }
};

/// hash_multimap
///
/// The same as hash_map except that keys need not be unique. Not instantiated in the binary.
///
template <typename Key, typename T, typename Hash = eastl::hash<Key>, typename Predicate = eastl::equal_to<Key>,
          typename Allocator = EASTLAllocatorType, bool bCacheHashCode = false>
class hash_multimap
    : public hashtable<Key, eastl::pair<const Key, T>, Allocator, eastl::use_first<eastl::pair<const Key, T> >, Predicate,
                       Hash, mod_range_hashing, default_ranged_hash, prime_rehash_policy, bCacheHashCode, true, false>
{
public:
    typedef hashtable<Key, eastl::pair<const Key, T>, Allocator,
                      eastl::use_first<eastl::pair<const Key, T> >,
                      Predicate, Hash, mod_range_hashing, default_ranged_hash,
                      prime_rehash_policy, bCacheHashCode, true, false>           base_type;
    typedef hash_multimap<Key, T, Hash, Predicate, Allocator, bCacheHashCode>     this_type;
    typedef typename base_type::size_type                                         size_type;
    typedef typename base_type::key_type                                          key_type;
    typedef T                                                                     mapped_type;
    typedef typename base_type::value_type                                        value_type;     // pair<const key_type, mapped_type>
    typedef typename base_type::allocator_type                                    allocator_type;
    typedef typename base_type::node_type                                         node_type;
    typedef typename base_type::insert_return_type                                insert_return_type;
    typedef typename base_type::iterator                                          iterator;

    using base_type::insert;

public:
    explicit hash_multimap(const allocator_type &allocator = EASTL_HASH_MULTIMAP_DEFAULT_ALLOCATOR)
        : base_type(0, Hash(), mod_range_hashing(), default_ranged_hash(),
                    Predicate(), eastl::use_first<eastl::pair<const Key, T> >(), allocator)
    {
    }

    explicit hash_multimap(size_type nBucketCount, const Hash &hashFunction = Hash(),
                           const Predicate &predicate = Predicate(), const allocator_type &allocator = EASTL_HASH_MULTIMAP_DEFAULT_ALLOCATOR)
        : base_type(nBucketCount, hashFunction, mod_range_hashing(), default_ranged_hash(),
                    predicate, eastl::use_first<eastl::pair<const Key, T> >(), allocator)
    {
    }

    template <typename ForwardIterator>
    hash_multimap(ForwardIterator first, ForwardIterator last, size_type nBucketCount = 0, const Hash &hashFunction = Hash(),
                  const Predicate &predicate = Predicate(), const allocator_type &allocator = EASTL_HASH_MULTIMAP_DEFAULT_ALLOCATOR)
        : base_type(first, last, nBucketCount, hashFunction, mod_range_hashing(), default_ranged_hash(),
                    predicate, eastl::use_first<eastl::pair<const Key, T> >(), allocator)
    {
    }

    /// Inserts an element with the given key and a default-constructed value.
    insert_return_type insert(const key_type &key)
    {
        return base_type::DoInsertKey(key, false_type());
    }
};

} // namespace eastl

#endif // EASTL_HASH_MAP_H
