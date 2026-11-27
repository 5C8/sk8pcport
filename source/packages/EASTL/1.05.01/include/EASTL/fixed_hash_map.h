// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EASTL fixed_hash_map and fixed_hash_multimap: a hash_map / hash_multimap whose buckets and
/// nodes live in buffers inside the object.
///
/// The generated file had one explicit specialization per instantiation (39 classes, 43
/// functions of 3 members in the binary); these are the generic templates they came from.

#ifndef EASTL_FIXED_HASH_MAP_H
#define EASTL_FIXED_HASH_MAP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/internal/config.h"
#include "EASTL/hash_map.h"
#include "EASTL/internal/fixed_pool.h"

namespace eastl {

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
/// sentinel; mNodeBuffer has the size EASTL 1.05's fixed_hashtable_allocator::kBufferSize gave
/// it, as the PDB shows for every instance: the nodes, room for a bucket array and one node of
/// alignment slack. (Later EASTL versions dropped the bucket room.)
///
template <typename Key, typename T, size_t nodeCount, size_t bucketCount = nodeCount + 1, bool bEnableOverflow = true,
          typename Hash = eastl::hash<Key>, typename Predicate = eastl::equal_to<Key>, bool bCacheHashCode = false, typename Allocator = EASTLAllocatorType>
class fixed_hash_map : public hash_map<Key,
                                       T,
                                       Hash,
                                       Predicate,
                                       fixed_hashtable_allocator<
                                            bucketCount + 1,
                                            sizeof(typename hash_map<Key, T, Hash, Predicate, Allocator, bCacheHashCode>::node_type),
                                            nodeCount,
                                            hash_map<Key, T, Hash, Predicate, Allocator, bCacheHashCode>::kValueAlignment,
                                            hash_map<Key, T, Hash, Predicate, Allocator, bCacheHashCode>::kValueAlignmentOffset,
                                            bEnableOverflow,
                                            Allocator>,
                                       bCacheHashCode>
{
public:
    typedef fixed_hash_map<Key, T, nodeCount, bucketCount, bEnableOverflow, Hash, Predicate, bCacheHashCode, Allocator> this_type;
    typedef fixed_hashtable_allocator<bucketCount + 1, sizeof(typename hash_map<Key, T, Hash, Predicate,
                    Allocator, bCacheHashCode>::node_type), nodeCount, hash_map<Key, T, Hash, Predicate,
                    Allocator, bCacheHashCode>::kValueAlignment, hash_map<Key, T, Hash, Predicate,
                    Allocator, bCacheHashCode>::kValueAlignmentOffset, bEnableOverflow, Allocator>                  fixed_allocator_type;
    typedef hash_map<Key, T, Hash, Predicate, fixed_allocator_type, bCacheHashCode>                                 base_type;
    typedef typename base_type::node_type                                                                           node_type;
    typedef typename base_type::size_type                                                                           size_type;

    static const size_type kMaxSize = nodeCount;

    using base_type::mAllocator;

protected:
    node_type **mBucketBuffer[bucketCount + 1];     // '+1' because the hash table needs a null terminating bucket.
    char        mNodeBuffer[fixed_allocator_type::kBufferSize];

public:
    /// An empty map on the internal buffers.
    // 0x828344F8: fixed_hash_map<Sk8::AIPath::AIPathID,Sk8::AIPath::AIPathAlias *,512,4,1,Sk8::AIPath::AIPathID_hash,equal_to<Sk8::AIPath::AIPathID>,0,xcore::eastl_allocator<1,1> > (and 38 more)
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
    // 0x82B57E48: fixed_hash_map<Util::PooledString,Schema::tShaderParam,4,2,1,xcore::hash<Util::PooledString>,equal_to<Util::PooledString>,0,xcore::eastl_allocator<38,0> > (and 1 more)
    fixed_hash_map(const this_type &x)
        : base_type(prime_rehash_policy::GetPrevBucketCountOnly(bucketCount), x.hash_function(),
                    x.equal_function(), fixed_allocator_type(mNodeBuffer, mBucketBuffer))
    {
        base_type::set_max_load_factor(10000.f);
        base_type::insert(x.begin(), x.end());
    }

    // 0x82A5B3D0: fixed_hash_map<Util::FastString<36>,float,64,65,0,Util::FastString<36>::Hash,equal_to<Util::FastString<36> >,0,allocator> (and 1 more)
    this_type &operator=(const this_type &x)
    {
        if (this != &x)
        {
            base_type::clear();
            base_type::insert(x.begin(), x.end());
        }
        return *this;
    }

    /// Swaps by copying: the buffers are part of the objects (see fixed_swap).
    void swap(this_type &x)
    {
        eastl::fixed_swap(*this, x);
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

template <typename Key, typename T, size_t nodeCount, size_t bucketCount, bool bEnableOverflow, typename Hash, typename Predicate, bool bCacheHashCode, typename Allocator>
inline void swap(fixed_hash_map<Key, T, nodeCount, bucketCount, bEnableOverflow, Hash, Predicate, bCacheHashCode, Allocator> &a,
                 fixed_hash_map<Key, T, nodeCount, bucketCount, bEnableOverflow, Hash, Predicate, bCacheHashCode, Allocator> &b)
{
    eastl::fixed_swap(a, b);
}

/// fixed_hash_multimap
///
/// Implements a hash_multimap with a fixed block of memory identified by the nodeCount and
/// bucketCount template parameters. Not instantiated in the binary.
///
template <typename Key, typename T, size_t nodeCount, size_t bucketCount = nodeCount + 1, bool bEnableOverflow = true,
          typename Hash = eastl::hash<Key>, typename Predicate = eastl::equal_to<Key>, bool bCacheHashCode = false, typename Allocator = EASTLAllocatorType>
class fixed_hash_multimap : public hash_multimap<Key,
                                                 T,
                                                 Hash,
                                                 Predicate,
                                                 fixed_hashtable_allocator<
                                                    bucketCount + 1,
                                                    sizeof(typename hash_multimap<Key, T, Hash, Predicate, Allocator, bCacheHashCode>::node_type),
                                                    nodeCount,
                                                    hash_multimap<Key, T, Hash, Predicate, Allocator, bCacheHashCode>::kValueAlignment,
                                                    hash_multimap<Key, T, Hash, Predicate, Allocator, bCacheHashCode>::kValueAlignmentOffset,
                                                    bEnableOverflow,
                                                    Allocator>,
                                                 bCacheHashCode>
{
public:
    typedef fixed_hash_multimap<Key, T, nodeCount, bucketCount, bEnableOverflow, Hash, Predicate, bCacheHashCode, Allocator> this_type;
    typedef fixed_hashtable_allocator<bucketCount + 1, sizeof(typename hash_multimap<Key, T, Hash, Predicate,
                    Allocator, bCacheHashCode>::node_type), nodeCount, hash_multimap<Key, T, Hash, Predicate,
                    Allocator, bCacheHashCode>::kValueAlignment, hash_multimap<Key, T, Hash, Predicate,
                    Allocator, bCacheHashCode>::kValueAlignmentOffset, bEnableOverflow, Allocator>                          fixed_allocator_type;
    typedef hash_multimap<Key, T, Hash, Predicate, fixed_allocator_type, bCacheHashCode>                                    base_type;
    typedef typename base_type::node_type                                                                                   node_type;
    typedef typename base_type::size_type                                                                                   size_type;

    static const size_type kMaxSize = nodeCount;

    using base_type::mAllocator;

protected:
    node_type **mBucketBuffer[bucketCount + 1];
    char        mNodeBuffer[fixed_allocator_type::kBufferSize];

public:
    explicit fixed_hash_multimap(const Hash &hashFunction = Hash(),
                                 const Predicate &predicate = Predicate())
        : base_type(prime_rehash_policy::GetPrevBucketCountOnly(bucketCount), hashFunction,
                    predicate, fixed_allocator_type(mNodeBuffer, mBucketBuffer))
    {
        base_type::set_max_load_factor(10000.f);
    }

    template <typename InputIterator>
    fixed_hash_multimap(InputIterator first, InputIterator last,
                        const Hash &hashFunction = Hash(),
                        const Predicate &predicate = Predicate())
        : base_type(prime_rehash_policy::GetPrevBucketCountOnly(bucketCount), hashFunction,
                    predicate, fixed_allocator_type(mNodeBuffer, mBucketBuffer))
    {
        base_type::set_max_load_factor(10000.f);
        base_type::insert(first, last);
    }

    fixed_hash_multimap(const this_type &x)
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

    void swap(this_type &x)
    {
        eastl::fixed_swap(*this, x);
    }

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

template <typename Key, typename T, size_t nodeCount, size_t bucketCount, bool bEnableOverflow, typename Hash, typename Predicate, bool bCacheHashCode, typename Allocator>
inline void swap(fixed_hash_multimap<Key, T, nodeCount, bucketCount, bEnableOverflow, Hash, Predicate, bCacheHashCode, Allocator> &a,
                 fixed_hash_multimap<Key, T, nodeCount, bucketCount, bEnableOverflow, Hash, Predicate, bCacheHashCode, Allocator> &b)
{
    eastl::fixed_swap(a, b);
}

} // namespace eastl

#endif // EASTL_FIXED_HASH_MAP_H
