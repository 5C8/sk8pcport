// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PlasmaSDK's EASTL (namespace plasma_eastl): fixed_hash_map, a hash_map whose buckets and nodes
/// live in buffers inside the object.
///
/// The generated file had one explicit specialization per instantiation (1 class, 1 function in
/// the binary); this is the generic template it came from. It is the game's EASTL 1.05
/// fixed_hash_map (EASTL/fixed_hash_map.h) in this older EASTL's form: no overflow Allocator
/// parameter (fixed_hashtable_allocator overflows to plasma_eastl::allocator), and swap copies
/// through a temporary as fixed_vector's does (this EASTL has no fixed_swap). PlasmaSDK has no
/// fixed_hash_multimap.

#ifndef PLASMA_EASTL_FIXED_HASH_MAP_H
#define PLASMA_EASTL_FIXED_HASH_MAP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eastl/internal/config.h"
#include "eastl/hash_map.h"
#include "eastl/internal/fixed_pool.h"

#include <stddef.h>

namespace plasma_eastl {

/// fixed_hash_map
///
/// Implements a hash_map with a fixed block of memory identified by the nodeCount and
/// bucketCount template parameters. The table never rehashes (its max load factor is set to
/// 10000), so bucketCount buckets are used throughout.
///
/// Template parameters:
///     Key              The key type for the map. This is a map of Key to T (value).
///     T                The value type for the map.
///     nodeCount        The max number of objects to contain. This value must be >= 1.
///     bucketCount      The number of buckets to use. This value must be >= 2.
///     bEnableOverflow  Whether or not we should use the global heap if our object pool is exhausted.
///     Hash             hash_map hash function. See hash_map.
///     Predicate        hash_map equality testing function. See hash_map.
///
/// Buffer sizes: mBucketBuffer has the bucketCount buckets plus the hash table's trailing
/// sentinel; mNodeBuffer has fixed_hashtable_allocator::kBufferSize bytes, as the PDB shows (6244
/// for <66,92,64,4,0,1>): the nodes, room for a bucket array and one node of alignment slack.
///
template <typename Key, typename T, size_t nodeCount, size_t bucketCount = nodeCount + 1, bool bEnableOverflow = true,
          typename Hash = plasma_eastl::hash<Key>, typename Predicate = plasma_eastl::equal_to<Key>, bool bCacheHashCode = false>
class fixed_hash_map : public hash_map<Key,
                                       T,
                                       Hash,
                                       Predicate,
                                       fixed_hashtable_allocator<
                                            bucketCount + 1,
                                            sizeof(typename hash_map<Key, T, Hash, Predicate, allocator, bCacheHashCode>::node_type),
                                            nodeCount,
                                            hash_map<Key, T, Hash, Predicate, allocator, bCacheHashCode>::kValueAlignment,
                                            hash_map<Key, T, Hash, Predicate, allocator, bCacheHashCode>::kValueAlignmentOffset,
                                            bEnableOverflow>,
                                       bCacheHashCode>
{
public:
    typedef fixed_hash_map<Key, T, nodeCount, bucketCount, bEnableOverflow, Hash, Predicate, bCacheHashCode> this_type;
    typedef fixed_hashtable_allocator<bucketCount + 1, sizeof(typename hash_map<Key, T, Hash, Predicate,
                    allocator, bCacheHashCode>::node_type), nodeCount, hash_map<Key, T, Hash, Predicate,
                    allocator, bCacheHashCode>::kValueAlignment, hash_map<Key, T, Hash, Predicate,
                    allocator, bCacheHashCode>::kValueAlignmentOffset, bEnableOverflow>              fixed_allocator_type;
    typedef hash_map<Key, T, Hash, Predicate, fixed_allocator_type, bCacheHashCode>                    base_type;
    typedef typename base_type::node_type                                                              node_type;
    typedef typename base_type::size_type                                                              size_type;

    static const size_type kMaxSize = nodeCount;

protected:
    node_type **mBucketBuffer[bucketCount + 1];     // '+1' because the hash table needs a null terminating bucket.
    char        mNodeBuffer[fixed_allocator_type::kBufferSize];

public:
    /// An empty map on the internal buffers.
    // 0x832ABE50: fixed_hash_map<int,fixed_string<char,64,1>,64,65,1,hash<int>,equal_to<int>,0>
    explicit fixed_hash_map(const Hash &hashFunction = Hash(),
                            const Predicate &predicate = Predicate())
        : base_type(prime_rehash_policy::GetPrevBucketCountOnly(bucketCount), hashFunction,
                    predicate, fixed_allocator_type(mNodeBuffer, mBucketBuffer))
    {
        base_type::set_max_load_factor(10000.f);    // never resize
    }

    template <typename InputIterator>
    fixed_hash_map(InputIterator first, InputIterator last,
                   const Hash &hashFunction = Hash(),
                   const Predicate &predicate = Predicate())
        : base_type(prime_rehash_policy::GetPrevBucketCountOnly(bucketCount), hashFunction,
                    predicate, fixed_allocator_type(mNodeBuffer, mBucketBuffer))
    {
        base_type::set_max_load_factor(10000.f);
        base_type::insert(first, last);
    }

    /// A map on this object's own buffers holding x's elements.
    fixed_hash_map(const this_type &x)
        : base_type(prime_rehash_policy::GetPrevBucketCountOnly(bucketCount), x.hash_function(),
                    x.equal_function(), fixed_allocator_type(mNodeBuffer, mBucketBuffer))
    {
        base_type::set_max_load_factor(10000.f);
        base_type::insert(x.begin(), x.end());
    }

    this_type &operator=(const this_type &x)
    {
        if (this != &x)
        {
            base_type::clear();
            base_type::insert(x.begin(), x.end());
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

    /// Back to an empty map on the internal buffers, without freeing anything.
    void reset()
    {
        base_type::reset();
        base_type::get_allocator().reset(mNodeBuffer);
    }

    size_type max_size() const
    {
        return kMaxSize;
    }
};

} // namespace plasma_eastl

#endif // PLASMA_EASTL_FIXED_HASH_MAP_H
