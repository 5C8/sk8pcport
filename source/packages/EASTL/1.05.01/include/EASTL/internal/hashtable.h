// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EASTL hashtable: the hash table behind hash_map, hash_set, hash_multimap and hash_multiset,
/// much like the C++ TR1 unordered containers. The primary differences from TR1 hash tables:
///    - it is savvy to an environment that doesn't have exception handling;
///    - it can contain objects with alignment requirements;
///    - it supports debug memory naming natively;
///    - it provides a find function (find_as) that lets you specify a type that is different
///      from the hash table key type, e.g. to find string keys by char pointers.
///
/// The generated file had one explicit specialization per instantiation (2340 functions in the
/// binary, 72 hashtables, all with bCacheHashCode false and unique keys); these are the generic
/// templates they came from, in the EASTL 1.05 form: as EASTL 1.x minus clear(bool),
/// erase(reverse_iterator) and key_eq (none of which the PDB lists), with buckets allocated
/// through allocate(n) with no flags and the alignment constants as static members.

#ifndef EASTL_INTERNAL_HASHTABLE_H
#define EASTL_INTERNAL_HASHTABLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/internal/config.h"
#include "EASTL/type_traits.h"
#include "EASTL/allocator.h"
#include "EASTL/iterator.h"
#include "EASTL/functional.h"
#include "EASTL/utility.h"
#include "EASTL/algorithm.h"

#include <string.h>
#include <stddef.h>
#include <new>

/// EASTL_HASHTABLE_DEFAULT_NAME: the name of a hashtable's allocator when it is given none.
#ifndef EASTL_HASHTABLE_DEFAULT_NAME
    #define EASTL_HASHTABLE_DEFAULT_NAME EASTL_DEFAULT_NAME_PREFIX " hashtable"    // "EASTL hashtable"
#endif

#ifndef EASTL_HASHTABLE_DEFAULT_ALLOCATOR
    #define EASTL_HASHTABLE_DEFAULT_ALLOCATOR allocator_type(EASTL_HASHTABLE_DEFAULT_NAME)
#endif

namespace eastl {

/// gpEmptyBucketArray
///
/// A shared representation of an empty hash table, so that a new empty hashtable allocates no
/// memory: one lone empty (NULL) bucket and the non-NULL trailing sentinel ({ NULL, ~0 }).
///
extern void *gpEmptyBucketArray[2];

///////////////////////////////////////////////////////////////////////
// hash_node
///////////////////////////////////////////////////////////////////////

/// hash_node
///
/// A hash_node stores an element in a hash table, much like a linked list node stores an element
/// in a linked list. A hash_node additionally can, via template parameter, store a hash code in
/// the node to speed up hash calculations and comparisons in some cases.
///
template <typename Value, bool bCacheHashCode>
struct hash_node;

template <typename Value>
struct hash_node<Value, true>
{
    Value         mValue;
    hash_node    *mpNext;
    unsigned int  mnHashCode;
};

template <typename Value>
struct hash_node<Value, false>
{
    Value      mValue;
    hash_node *mpNext;
};

///////////////////////////////////////////////////////////////////////
// node_iterator
///////////////////////////////////////////////////////////////////////

/// node_iterator_base
///
/// Node iterators iterate the nodes of one bucket. The base class is shared by the const and
/// non-const iterators.
///
template <typename Value, bool bCacheHashCode>
struct node_iterator_base
{
public:
    typedef hash_node<Value, bCacheHashCode> node_type;

    node_type *mpNode;

public:
    node_iterator_base(node_type *pNode)
        : mpNode(pNode) { }

    void increment()
        { mpNode = mpNode->mpNext; }
};

/// node_iterator
///
/// The bConst parameter defines if the iterator is a const_iterator or an iterator.
///
template <typename Value, bool bConst, bool bCacheHashCode>
struct node_iterator : public node_iterator_base<Value, bCacheHashCode>
{
public:
    typedef node_iterator_base<Value, bCacheHashCode>                base_type;
    typedef node_iterator<Value, bConst, bCacheHashCode>             this_type;
    typedef typename base_type::node_type                            node_type;
    typedef Value                                                    value_type;
    typedef typename type_select<bConst, const Value *, Value *>::type pointer;
    typedef typename type_select<bConst, const Value &, Value &>::type reference;
    typedef ptrdiff_t                                                difference_type;
    typedef std::forward_iterator_tag                       iterator_category;

public:
    explicit node_iterator(node_type *pNode = NULL)
        : base_type(pNode) { }

    node_iterator(const node_iterator<Value, true, bCacheHashCode> &x)
        : base_type(x.mpNode) { }

    reference operator*() const
        { return base_type::mpNode->mValue; }

    pointer operator->() const
        { return &(base_type::mpNode->mValue); }

    node_iterator &operator++()
        { base_type::increment(); return *this; }

    node_iterator operator++(int)
        { node_iterator temp(*this); base_type::increment(); return temp; }
};

///////////////////////////////////////////////////////////////////////
// hashtable_iterator
///////////////////////////////////////////////////////////////////////

/// hashtable_iterator_base
///
/// A hashtable_iterator iterates the entire hash table and not just the nodes of one bucket.
/// The base class is shared by the const and non-const iterators. Its members are public so
/// that the hashtable can use them directly.
///
template <typename Value, bool bCacheHashCode>
struct hashtable_iterator_base
{
public:
    typedef hash_node<Value, bCacheHashCode> node_type;

public:
    node_type  *mpNode;     ///< Current node within current bucket.
    node_type **mpBucket;   ///< Current bucket.

public:
    // 0x827FB9B8: hashtable_iterator_base<pair<Util::FastString<36> const ,float>,0> (and 67 more)
    hashtable_iterator_base(node_type *pNode, node_type **pBucket)
        : mpNode(pNode), mpBucket(pBucket) { }

    /// Moves to the first node of the next non-empty bucket. The bucket array ends in a non-NULL
    /// sentinel, so the end of the array needs no test.
    // 0x827FB9C8: hashtable_iterator_base<pair<Util::FastString<36> const ,float>,0> (and 31 more)
    void increment_bucket()
    {
        ++mpBucket;
        while (*mpBucket == NULL)
            ++mpBucket;
        mpNode = *mpBucket;
    }

    // 0x827FBA20: hashtable_iterator_base<pair<Util::FastString<36> const ,float>,0> (and 43 more)
    void increment()
    {
        mpNode = mpNode->mpNext;

        while (mpNode == NULL)
            mpNode = *++mpBucket;
    }
};

/// hashtable_iterator
///
/// The bConst parameter defines if the iterator is a const_iterator or an iterator.
///
template <typename Value, bool bConst, bool bCacheHashCode>
struct hashtable_iterator : public hashtable_iterator_base<Value, bCacheHashCode>
{
public:
    typedef hashtable_iterator_base<Value, bCacheHashCode>           base_type;
    typedef hashtable_iterator<Value, bConst, bCacheHashCode>        this_type;
    typedef hashtable_iterator<Value, false, bCacheHashCode>         this_type_non_const;
    typedef typename base_type::node_type                            node_type;
    typedef Value                                                    value_type;
    typedef typename type_select<bConst, const Value *, Value *>::type pointer;
    typedef typename type_select<bConst, const Value &, Value &>::type reference;
    typedef ptrdiff_t                                                difference_type;
    typedef std::forward_iterator_tag                       iterator_category;

public:
    // 0x827FCCC8: hashtable_iterator<pair<Util::FastString<36> const ,float>,1,0> (and 79 more)
    hashtable_iterator(node_type *pNode = NULL, node_type **pBucket = NULL)
        : base_type(pNode, pBucket) { }

    /// The first node of the bucket (which may be the sentinel's end position).
    // 0x827FBA68: hashtable_iterator<pair<Util::FastString<36> const ,float>,0,0> (and 80 more)
    hashtable_iterator(node_type **pBucket)
        : base_type(*pBucket, pBucket) { }

    // 0x827FBA80: hashtable_iterator<pair<Util::FastString<36> const ,float>,0,0> (and 77 more)
    hashtable_iterator(const this_type_non_const &x)
        : base_type(x.mpNode, x.mpBucket) { }

    // 0x827FB5D8: hashtable_iterator<pair<Util::FastString<36> const ,float>,1,0> (and 45 more)
    reference operator*() const
        { return base_type::mpNode->mValue; }

    // 0x827FB830: hashtable_iterator<pair<Sk8::AIPath::AIPathID const ,Sk8::AIPath::AIPathAlias *>,1,0> (and 63 more)
    pointer operator->() const
        { return &(base_type::mpNode->mValue); }

    // 0x82808F70: hashtable_iterator<pair<Util::FastString<36> const ,float>,1,0> (and 48 more)
    hashtable_iterator &operator++()
        { base_type::increment(); return *this; }

    // 0x82848B48: hashtable_iterator<pair<Util::FastString<36> const ,Anim::ChannelAnimatable::Channel *>,0,0> (and 3 more)
    hashtable_iterator operator++(int)
        { hashtable_iterator temp(*this); base_type::increment(); return temp; }

    const node_type *get_node() const
        { return base_type::mpNode; }
};

/// ht_distance
///
/// distance() for forward iterators, but zero for input iterators: they can only be read once,
/// and this is used only to size the table ahead of an insertion.
///
template <typename Iterator>
inline typename eastl::iterator_traits<Iterator>::difference_type
distance_fw_impl(Iterator /*first*/, Iterator /*last*/, std::input_iterator_tag)
    { return 0; }

// 0x82A49FD8: distance_fw_impl<hashtable_iterator<pair<Util::FastString<36> const ,float>,1,0> > (and 3 more)
template <typename Iterator>
inline typename eastl::iterator_traits<Iterator>::difference_type
distance_fw_impl(Iterator first, Iterator last, std::forward_iterator_tag)
    { return eastl::distance(first, last); }

// 0x82A4B270: ht_distance<hashtable_iterator<pair<Util::FastString<36> const ,float>,1,0> > (and 3 more)
template <typename Iterator>
inline typename eastl::iterator_traits<Iterator>::difference_type
ht_distance(Iterator first, Iterator last)
{
    typedef typename eastl::iterator_traits<Iterator>::iterator_category IC;
    return distance_fw_impl(first, last, IC());
}

///////////////////////////////////////////////////////////////////////
// Hashing policies
///////////////////////////////////////////////////////////////////////

/// mod_range_hashing
///
/// Implements the algorithm for conversion of a number in the range of [0, UINT32_MAX) to the
/// range of [0, BucketCount).
///
struct mod_range_hashing
{
    // 0x827F2130
    unsigned int operator()(unsigned int r, unsigned int n) const
        { return r % n; }
};

/// default_ranged_hash
///
/// Default ranged hash function H. In principle it should be a function object composed from
/// objects of type H1 and H2 such that h(k, n) = h2(h1(k), n), but that would mean making extra
/// copies of h1 and h2, so instead this tag tells the hashtable to do that composition.
///
struct default_ranged_hash { };

/// prime_rehash_policy
///
/// Default value for rehash policy. Bucket size is (usually) the smallest prime that keeps the
/// load factor small enough. The functions not defined here are in hashtable.cpp.
///
struct prime_rehash_policy
{
public:
    float                mfMaxLoadFactor;
    float                mfGrowthFactor;
    mutable unsigned int mnNextResize;

public:
    // 0x827F2150
    prime_rehash_policy(float fMaxLoadFactor = 1.f)
        : mfMaxLoadFactor(fMaxLoadFactor), mfGrowthFactor(2.f), mnNextResize(0) { }

    float GetMaxLoadFactor() const
        { return mfMaxLoadFactor; }

    /// Returns a bucket count no greater than nBucketCountHint, without updating anything.
    static unsigned int GetPrevBucketCountOnly(unsigned int nBucketCountHint);

    /// Returns a bucket count no greater than nBucketCountHint; updates mnNextResize.
    unsigned int GetPrevBucketCount(unsigned int nBucketCountHint) const;

    /// Returns a bucket count no smaller than nBucketCountHint; updates mnNextResize.
    unsigned int GetNextBucketCount(unsigned int nBucketCountHint) const;

    /// Returns a bucket count appropriate for nElementCount elements; updates mnNextResize.
    unsigned int GetBucketCount(unsigned int nElementCount) const;

    /// nBucketCount is the current bucket count, nElementCount the current element count and
    /// nElementAdd the number of elements about to be inserted. Returns (true, n) if the bucket
    /// count must grow to n, else (false, 0).
    eastl::pair<bool, unsigned int> GetRehashRequired(unsigned int nBucketCount, unsigned int nElementCount, unsigned int nElementAdd) const;
};

///////////////////////////////////////////////////////////////////////
// Base classes for hashtable. They do different things depending on the value of a policy
// class, and use the "curiously recurring template pattern" (the base class is templated on
// the type of the child class) where they need access to the hashtable.
///////////////////////////////////////////////////////////////////////

/// rehash_base
///
/// Gives the hashtable the get_max_load_factor functions if the rehash policy is
/// prime_rehash_policy.
///
template <typename RehashPolicy, typename Hashtable>
struct rehash_base { };

template <typename Hashtable>
struct rehash_base<prime_rehash_policy, Hashtable>
{
    /// The load factor beyond which the container is rebuilt with a new bucket count.
    float get_max_load_factor() const
    {
        const Hashtable *const pThis = static_cast<const Hashtable *>(this);
        return pThis->rehash_policy().GetMaxLoadFactor();
    }

    /// To make the hashtable never rehash (resize), set this to a very high number (e.g. 100000.f).
    // 0x828326F8: rehash_base<prime_rehash_policy,hashtable<Sk8::AIPath::AIPathID,...> > (and 38 more)
    void set_max_load_factor(float fMaxLoadFactor)
    {
        Hashtable *const pThis = static_cast<Hashtable *>(this);
        pThis->rehash_policy(prime_rehash_policy(fMaxLoadFactor));
    }
};

/// hash_code_base
///
/// Encapsulates two policy issues that aren't quite orthogonal.
///   (1) The difference between using a ranged hash function and using the combination of a
///       hash function and a range-hashing function. In the former case we don't have such
///       things as hash codes, so we have a dummy type as placeholder.
///   (2) Whether or not we cache hash codes. Caching hash codes is meaningless if we have a
///       ranged hash function, which converts an object directly to its bucket index.
/// The key extraction and equality comparison function objects are here too, for convenience.
///
template <typename Key, typename Value, typename ExtractKey, typename Equal,
          typename H1, typename H2, typename H, bool bCacheHashCode>
struct hash_code_base;

/// hash_code_base
///
/// Specialization: ranged hash function, no caching hash codes. H1 and H2 are provided but
/// ignored. We define a dummy hash code type.
///
template <typename Key, typename Value, typename ExtractKey, typename Equal, typename H1, typename H2, typename H>
struct hash_code_base<Key, Value, ExtractKey, Equal, H1, H2, H, false>
{
protected:
    ExtractKey mExtractKey;
    Equal      mEqual;
    H          mRangedHash;

public:
    H1 hash_function() const
        { return H1(); }

    Equal equal_function() const
        { return mEqual; }

protected:
    typedef void        *hash_code_t;
    typedef unsigned int bucket_index_t;

    hash_code_base(const ExtractKey &extractKey, const Equal &eq, const H1 &, const H2 &, const H &h)
        : mExtractKey(extractKey), mEqual(eq), mRangedHash(h) { }

    hash_code_t get_hash_code(const Key & /*key*/) const
        { return NULL; }

    bucket_index_t bucket_index(hash_code_t, unsigned int) const
        { return (bucket_index_t)0; }

    bucket_index_t bucket_index(const Key &key, hash_code_t, unsigned int nBucketCount) const
        { return (bucket_index_t)mRangedHash(key, nBucketCount); }

    bucket_index_t bucket_index(const hash_node<Value, false> *pNode, unsigned int nBucketCount) const
        { return (bucket_index_t)mRangedHash(mExtractKey(pNode->mValue), nBucketCount); }

    bool compare(const Key &key, hash_code_t, hash_node<Value, false> *pNode) const
        { return mEqual(key, mExtractKey(pNode->mValue)); }

    void copy_code(hash_node<Value, false> *, const hash_node<Value, false> *) const
        { }

    void set_code(hash_node<Value, false> * /*pDest*/, hash_code_t /*c*/) const
        { }

    void base_swap(hash_code_base &x)
    {
        eastl::swap(mExtractKey, x.mExtractKey);
        eastl::swap(mEqual,      x.mEqual);
        eastl::swap(mRangedHash, x.mRangedHash);
    }
};

/// hash_code_base
///
/// Specialization: ranged hash function, cache hash codes. This combination is meaningless, so
/// there is only a declaration and no definition.
///
template <typename Key, typename Value, typename ExtractKey, typename Equal, typename H1, typename H2, typename H>
struct hash_code_base<Key, Value, ExtractKey, Equal, H1, H2, H, true>;

/// hash_code_base
///
/// Specialization: hash function and range-hashing function, no caching of hash codes. H is
/// provided but ignored. This is the one every hashtable in the binary uses.
///
template <typename Key, typename Value, typename ExtractKey, typename Equal, typename H1, typename H2>
struct hash_code_base<Key, Value, ExtractKey, Equal, H1, H2, default_ranged_hash, false>
{
protected:
    ExtractKey mExtractKey;
    Equal      mEqual;
    H1         m_h1;
    H2         m_h2;

public:
    typedef H1 hasher;

    // 0x82B54340: hash_code_base<Util::PooledString,...,xcore::hash<Util::PooledString>,...> (and 1 more)
    H1 hash_function() const
        { return m_h1; }

    // 0x82B54348: hash_code_base<Util::PooledString,...,xcore::hash<Util::PooledString>,...> (and 1 more)
    Equal equal_function() const
        { return mEqual; }

protected:
    typedef unsigned int            hash_code_t;
    typedef unsigned int            bucket_index_t;
    typedef hash_node<Value, false> node_type;

    // 0x827FCCE8: hash_code_base<Sk8::AIPath::AIPathID,...> (and 66 more)
    hash_code_base(const ExtractKey &ex, const Equal &eq, const H1 &h1, const H2 &h2, const default_ranged_hash &)
        : mExtractKey(ex), mEqual(eq), m_h1(h1), m_h2(h2) { }

    // 0x8280A118: hash_code_base<Sk8::AIPath::AIPathID,...> (and 67 more)
    hash_code_t get_hash_code(const Key &key) const
        { return (hash_code_t)m_h1(key); }

    bucket_index_t bucket_index(hash_code_t c, unsigned int nBucketCount) const
        { return (bucket_index_t)m_h2(c, nBucketCount); }

    // 0x827FCCA8: hash_code_base<Util::FastString<36>,...> (and 67 more)
    bucket_index_t bucket_index(const Key &, hash_code_t c, unsigned int nBucketCount) const
        { return (bucket_index_t)m_h2(c, nBucketCount); }

    // 0x8280AB20: hash_code_base<Sk8::AIPath::AIPathID,...> (and 67 more)
    bucket_index_t bucket_index(const node_type *pNode, unsigned int nBucketCount) const
        { return (bucket_index_t)m_h2((hash_code_t)m_h1(mExtractKey(pNode->mValue)), nBucketCount); }

    // 0x8280A190: hash_code_base<Sk8::AIPath::AIPathID,...> (and 67 more)
    bool compare(const Key &key, hash_code_t, node_type *pNode) const
        { return mEqual(key, mExtractKey(pNode->mValue)); }

    void copy_code(node_type *, const node_type *) const
        { }

    // 0x827FD3E8: hash_code_base<Util::FastString<36>,...> (and 67 more)
    void set_code(node_type *, hash_code_t) const
        { }

    void base_swap(hash_code_base &x)
    {
        eastl::swap(mExtractKey, x.mExtractKey);
        eastl::swap(mEqual,      x.mEqual);
        eastl::swap(m_h1,        x.m_h1);
        eastl::swap(m_h2,        x.m_h2);
    }
};

/// hash_code_base
///
/// Specialization: hash function and range-hashing function, caching hash codes. H is provided
/// but ignored.
///
template <typename Key, typename Value, typename ExtractKey, typename Equal, typename H1, typename H2>
struct hash_code_base<Key, Value, ExtractKey, Equal, H1, H2, default_ranged_hash, true>
{
protected:
    ExtractKey mExtractKey;
    Equal      mEqual;
    H1         m_h1;
    H2         m_h2;

public:
    typedef H1 hasher;

    H1 hash_function() const
        { return m_h1; }

    Equal equal_function() const
        { return mEqual; }

protected:
    typedef unsigned int           hash_code_t;
    typedef unsigned int           bucket_index_t;
    typedef hash_node<Value, true> node_type;

    hash_code_base(const ExtractKey &ex, const Equal &eq, const H1 &h1, const H2 &h2, const default_ranged_hash &)
        : mExtractKey(ex), mEqual(eq), m_h1(h1), m_h2(h2) { }

    hash_code_t get_hash_code(const Key &key) const
        { return (hash_code_t)m_h1(key); }

    bucket_index_t bucket_index(hash_code_t c, unsigned int nBucketCount) const
        { return (bucket_index_t)m_h2(c, nBucketCount); }

    bucket_index_t bucket_index(const Key &, hash_code_t c, unsigned int nBucketCount) const
        { return (bucket_index_t)m_h2(c, nBucketCount); }

    bucket_index_t bucket_index(const node_type *pNode, unsigned int nBucketCount) const
        { return (bucket_index_t)m_h2((unsigned int)pNode->mnHashCode, nBucketCount); }

    bool compare(const Key &key, hash_code_t c, node_type *pNode) const
        { return (pNode->mnHashCode == c) && mEqual(key, mExtractKey(pNode->mValue)); }

    void copy_code(node_type *pDest, const node_type *pSource) const
        { pDest->mnHashCode = pSource->mnHashCode; }

    void set_code(node_type *pDest, hash_code_t c) const
        { pDest->mnHashCode = c; }

    void base_swap(hash_code_base &x)
    {
        eastl::swap(mExtractKey, x.mExtractKey);
        eastl::swap(mEqual,      x.mEqual);
        eastl::swap(m_h1,        x.m_h1);
        eastl::swap(m_h2,        x.m_h2);
    }
};

///////////////////////////////////////////////////////////////////////
// hashtable
///////////////////////////////////////////////////////////////////////

/// hashtable
///
/// Key and Value: arbitrary CopyConstructible types.
///
/// ExtractKey: function object that takes a object of type Value and returns a value of type Key.
///
/// Equal: function object that takes two objects of type Key and returns a bool-like value that
/// is true if the two objects are considered equal.
///
/// H1: a hash function. A unary function object with argument type Key and result type size_t.
/// Return values should be distributed over the entire range [0, UINT32_MAX].
///
/// H2: a range-hashing function, which takes the output of H1 and converts it to the range of
/// [0, n). Usually it merely takes the output of H1 and mods it to n.
///
/// H: a ranged hash function, which combines H1 and H2. If H is anything other than the
/// default, H1 and H2 are ignored.
///
/// RehashPolicy: Policy class with three members, all of which govern the bucket count.
/// GetNextBucketCount(n) returns a bucket count no smaller than n. GetBucketCount(n) returns a
/// bucket count appropriate for an element count of n. GetRehashRequired(nBucketCount,
/// nElementCount, nElementAdd) determines whether the bucket count must increase, and to what.
///
/// bCacheHashCode: true if we store the value of the hash function along with the value.
///
/// bMutableIterators: true if hashtable::iterator is a mutable iterator, false if iterator and
/// const_iterator are both const iterators. This is true for hash_map and hash_multimap, false
/// for hash_set and hash_multiset.
///
/// bUniqueKeys: true if the return value of hashtable::count(k) is always at most one, false if
/// it may be an arbitrary number. This is true for hash_set and hash_map and is false for
/// hash_multiset and hash_multimap.
///
/// Note: to make a hashtable never increase its bucket usage, call set_max_load_factor with a
/// very high value such as 100000.f.
///
template <typename Key, typename Value, typename Allocator, typename ExtractKey,
          typename Equal, typename H1, typename H2, typename H,
          typename RehashPolicy, bool bCacheHashCode, bool bMutableIterators, bool bUniqueKeys>
class hashtable
    : public rehash_base<RehashPolicy, hashtable<Key, Value, Allocator, ExtractKey, Equal, H1, H2, H, RehashPolicy, bCacheHashCode, bMutableIterators, bUniqueKeys> >,
      public hash_code_base<Key, Value, ExtractKey, Equal, H1, H2, H, bCacheHashCode>
{
public:
    typedef Key                                                                             key_type;
    typedef Value                                                                           value_type;
    typedef typename ExtractKey::result_type                                                mapped_type;
    typedef hash_code_base<Key, Value, ExtractKey, Equal, H1, H2, H, bCacheHashCode>        hash_code_base_type;
    typedef typename hash_code_base_type::hash_code_t                                       hash_code_t;
    typedef Allocator                                                                       allocator_type;
    typedef Equal                                                                           key_equal;
    typedef ptrdiff_t                                                                       difference_type;
    typedef size_t                                                                          size_type;
    typedef value_type &                                                                    reference;
    typedef const value_type &                                                              const_reference;
    typedef node_iterator<value_type, !bMutableIterators, bCacheHashCode>                   local_iterator;
    typedef node_iterator<value_type, true, bCacheHashCode>                                 const_local_iterator;
    typedef hashtable_iterator<value_type, !bMutableIterators, bCacheHashCode>              iterator;
    typedef hashtable_iterator<value_type, true, bCacheHashCode>                            const_iterator;
    typedef hash_node<value_type, bCacheHashCode>                                           node_type;
    typedef typename type_select<bUniqueKeys, eastl::pair<iterator, bool>, iterator>::type  insert_return_type;
    typedef hashtable<Key, Value, Allocator, ExtractKey, Equal, H1, H2, H,
                      RehashPolicy, bCacheHashCode, bMutableIterators, bUniqueKeys>         this_type;
    typedef RehashPolicy                                                                    rehash_policy_type;
    typedef ExtractKey                                                                      extract_key_type;
    typedef H1                                                                              h1_type;
    typedef H2                                                                              h2_type;
    typedef H                                                                               h_type;

    using hash_code_base_type::hash_function;
    using hash_code_base_type::mExtractKey;
    using hash_code_base_type::get_hash_code;
    using hash_code_base_type::bucket_index;
    using hash_code_base_type::compare;
    using hash_code_base_type::set_code;

    static const bool      kCacheHashCode        = bCacheHashCode;
    static const size_type kKeyAlignment         = EASTL_ALIGN_OF(key_type);
    static const size_type kKeyAlignmentOffset   = 0;
    static const size_type kValueAlignment       = EASTL_ALIGN_OF(value_type);
    static const size_type kValueAlignmentOffset = 0;

protected:
    node_type    **mpBucketArray;
    size_type      mnBucketCount;
    size_type      mnElementCount;
    RehashPolicy   mRehashPolicy;
    allocator_type mAllocator;

public:
    hashtable(size_type nBucketCount, const H1 &, const H2 &, const H &, const Equal &, const ExtractKey &,
              const allocator_type &allocator = EASTL_HASHTABLE_DEFAULT_ALLOCATOR);

    template <typename FowardIterator>
    hashtable(FowardIterator first, FowardIterator last, size_type nBucketCount,
              const H1 &, const H2 &, const H &, const Equal &, const ExtractKey &,
              const allocator_type &allocator = EASTL_HASHTABLE_DEFAULT_ALLOCATOR);

    hashtable(const hashtable &x);
   ~hashtable();

    allocator_type &get_allocator();
    void            set_allocator(const allocator_type &allocator);

    this_type &operator=(const this_type &x);

    void swap(this_type &x);

public:
    iterator       begin();
    const_iterator begin() const;
    iterator       end();
    const_iterator end() const;

    local_iterator       begin(size_type n);
    local_iterator       end(size_type);
    const_local_iterator begin(size_type n) const;
    const_local_iterator end(size_type) const;

    bool      empty() const;
    size_type size() const;
    size_type bucket_count() const;
    size_type bucket_size(size_type n) const;

public:
    float load_factor() const;

    // get_max_load_factor and set_max_load_factor come from rehash_base.

    /// Generalization of get_max_load_factor. This is an extension that's not present in TR1.
    const rehash_policy_type &rehash_policy() const;

    /// Generalization of set_max_load_factor. This is an extension that's not present in TR1.
    void rehash_policy(const rehash_policy_type &rehashPolicy);

public:
    insert_return_type insert(const value_type &value);
    iterator           insert(const_iterator, const value_type &value);

    template <typename InputIterator>
    void insert(InputIterator first, InputIterator last);

public:
    iterator  erase(iterator position);
    iterator  erase(iterator first, iterator last);
    size_type erase(const key_type &k);

    void clear();
    void reset();       ///< Back to the empty state without freeing anything (the memory must be someone else's).
    void rehash(size_type nBucketCount);

public:
    iterator       find(const key_type &key);
    const_iterator find(const key_type &key) const;

    /// Implements a find whereby the user supplies a comparison of a different type than the
    /// hashtable value_type, e.g. a container of string objects searched via char pointers,
    /// without converting the char pointer to a string.
    ///
    /// Example usage (namespaces omitted for brevity):
    ///     hash_set<string> hashSet;
    ///     hashSet.find_as("hello");    // Use default hash and compare.
    ///
    /// Example usage (note that the predicate uses string as first type and char* as second):
    ///     hash_set<string> hashSet;
    ///     hashSet.find_as("hello", hash<char*>(), equal_to_2<string, char*>());
    ///
    template <typename U, typename UHash, typename BinaryPredicate>
    iterator       find_as(const U &u, UHash uhash, BinaryPredicate predicate);

    template <typename U, typename UHash, typename BinaryPredicate>
    const_iterator find_as(const U &u, UHash uhash, BinaryPredicate predicate) const;

    template <typename U>
    iterator       find_as(const U &u);

    template <typename U>
    const_iterator find_as(const U &u) const;

    /// Implements a find whereby the user supplies the node's hash code (cached hash codes only).
    iterator       find_by_hash(hash_code_t c);
    const_iterator find_by_hash(hash_code_t c) const;

    size_type count(const key_type &k) const;

    eastl::pair<iterator, iterator>             equal_range(const key_type &k);
    eastl::pair<const_iterator, const_iterator> equal_range(const key_type &k) const;

public:
    bool validate() const;
    int  validate_iterator(const_iterator i) const;

protected:
    node_type *DoAllocateNode(const value_type &value);
    node_type *DoAllocateNodeFromKey(const key_type &key);
    void       DoFreeNode(node_type *pNode);
    void       DoFreeNodes(node_type **pBucketArray, size_type);

    node_type **DoAllocateBuckets(size_type n);
    void        DoFreeBuckets(node_type **pBucketArray, size_type n);

    eastl::pair<iterator, bool> DoInsertValue(const value_type &value, true_type);
    iterator                    DoInsertValue(const value_type &value, false_type);

    eastl::pair<iterator, bool> DoInsertKey(const key_type &key, true_type);
    iterator                    DoInsertKey(const key_type &key, false_type);

    void       DoRehash(size_type nBucketCount);
    node_type *DoFindNode(node_type *pNode, const key_type &k, hash_code_t c) const;

    template <typename U, typename BinaryPredicate>
    node_type *DoFindNode(node_type *pNode, const U &u, BinaryPredicate predicate) const;

    node_type *DoFindNode(node_type *pNode, hash_code_t c) const;
};

///////////////////////////////////////////////////////////////////////
// node_iterator_base, hashtable_iterator_base: comparisons
///////////////////////////////////////////////////////////////////////

template <typename Value, bool bCacheHashCode>
inline bool operator==(const node_iterator_base<Value, bCacheHashCode> &a, const node_iterator_base<Value, bCacheHashCode> &b)
    { return a.mpNode == b.mpNode; }

template <typename Value, bool bCacheHashCode>
inline bool operator!=(const node_iterator_base<Value, bCacheHashCode> &a, const node_iterator_base<Value, bCacheHashCode> &b)
    { return a.mpNode != b.mpNode; }

// 0x82841478: operator==<pair<Util::FastString<36> const ,Anim::ChannelAnimatable::Channel *>,0> (and 23 more)
template <typename Value, bool bCacheHashCode>
inline bool operator==(const hashtable_iterator_base<Value, bCacheHashCode> &a, const hashtable_iterator_base<Value, bCacheHashCode> &b)
    { return a.mpNode == b.mpNode; }

// 0x827FC260: operator!=<pair<Sk8::AIPath::AIPathID const ,Sk8::AIPath::AIPathAlias *>,0> (and 66 more)
template <typename Value, bool bCacheHashCode>
inline bool operator!=(const hashtable_iterator_base<Value, bCacheHashCode> &a, const hashtable_iterator_base<Value, bCacheHashCode> &b)
    { return a.mpNode != b.mpNode; }

///////////////////////////////////////////////////////////////////////
// hashtable: construction, destruction, assignment
///////////////////////////////////////////////////////////////////////

/// An empty table with at least nBucketCount buckets (none allocated below 2: the shared
/// gpEmptyBucketArray stands in).
// 0x82830C88: hashtable<Sk8::AIPath::AIPathID,...,fixed_hashtable_allocator<5,24,512,4,0,1,xcore::eastl_allocator<1,1> >,...> (and 70 more)
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::hashtable(size_type nBucketCount, const H1 &h1, const H2 &h2, const H &h,
                                                                 const Eq &eq, const EK &ek, const allocator_type &allocator)
    : rehash_base<RP, hashtable>(),
      hash_code_base<K, V, EK, Eq, H1, H2, H, bC>(ek, eq, h1, h2, h),
      mnBucketCount(0),
      mnElementCount(0),
      mRehashPolicy(),
      mAllocator(allocator)
{
    if (nBucketCount < 2)   // Start empty, with no memory allocated.
        reset();
    else
    {
        EASTL_ASSERT(nBucketCount < 10000000);
        mnBucketCount = (size_type)mRehashPolicy.GetNextBucketCount((unsigned int)nBucketCount);
        mpBucketArray = DoAllocateBuckets(mnBucketCount);   // mnBucketCount is at least 2.
    }
}

/// A table holding [first, last), sized for it when nBucketCount is less than 2.
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
template <typename FowardIterator>
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::hashtable(FowardIterator first, FowardIterator last, size_type nBucketCount,
                                                                 const H1 &h1, const H2 &h2, const H &h,
                                                                 const Eq &eq, const EK &ek, const allocator_type &allocator)
    : rehash_base<rehash_policy_type, hashtable>(),
      hash_code_base<key_type, value_type, extract_key_type, key_equal, h1_type, h2_type, h_type, kCacheHashCode>(ek, eq, h1, h2, h),
      mnElementCount(0),
      mRehashPolicy(),
      mAllocator(allocator)
{
    if (nBucketCount < 2)
    {
        const size_type nElementCount = (size_type)eastl::ht_distance(first, last);
        mnBucketCount = (size_type)mRehashPolicy.GetBucketCount((unsigned int)nElementCount);
    }
    else
    {
        EASTL_ASSERT(nBucketCount < 10000000);
        mnBucketCount = nBucketCount;
    }

    mpBucketArray = DoAllocateBuckets(mnBucketCount);

    for (; first != last; ++first)
        insert(*first);
}

/// Copies x's buckets node by node, so the copy keeps x's bucket layout.
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::hashtable(const this_type &x)
    : rehash_base<RP, hashtable>(x),
      hash_code_base<K, V, EK, Eq, H1, H2, H, bC>(x),
      mnBucketCount(x.mnBucketCount),
      mnElementCount(x.mnElementCount),
      mRehashPolicy(x.mRehashPolicy),
      mAllocator(x.mAllocator)
{
    if (mnElementCount)
    {
        mpBucketArray = DoAllocateBuckets(mnBucketCount);

        for (size_type i = 0; i < x.mnBucketCount; ++i)
        {
            node_type  *pNodeSource = x.mpBucketArray[i];
            node_type **ppNodeDest  = mpBucketArray + i;

            while (pNodeSource)
            {
                *ppNodeDest = DoAllocateNode(pNodeSource->mValue);
                this->copy_code(*ppNodeDest, pNodeSource);
                ppNodeDest  = &(*ppNodeDest)->mpNext;
                pNodeSource = pNodeSource->mpNext;
            }
        }
    }
    else
        reset();    // Nothing to copy: no allocation at all.
}

template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
inline typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::allocator_type &
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::get_allocator()
{
    return mAllocator;
}

template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
inline void hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::set_allocator(const allocator_type &allocator)
{
    mAllocator = allocator;
}

/// Clears this table, then inserts x's elements (the allocator stays this table's own).
// 0x82B068A0: hashtable<assman::cAssetID,pair<assman::cAssetID const ,pegasus::tRAINData *>,allocator,...>
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
inline typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::this_type &
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::operator=(const this_type &x)
{
    if (this != &x)
    {
        clear();
        insert(x.begin(), x.end());
    }
    return *this;
}

// 0x8282BC60: hashtable<assman::cAssetID,pair<assman::cAssetID const ,unsigned int>,fixed_hashtable_allocator<513,24,1024,8,0,1,allocator>,...> (and 70 more)
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
inline hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::~hashtable()
{
    clear();
    DoFreeBuckets(mpBucketArray, mnBucketCount);
}

///////////////////////////////////////////////////////////////////////
// hashtable: iteration, size
///////////////////////////////////////////////////////////////////////

// 0x82808EB8: hashtable<Util::FastString<36>,pair<Util::FastString<36> const ,float>,fixed_hashtable_allocator<66,32,64,4,0,0,allocator>,...> (and 30 more)
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
inline typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::iterator
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::begin()
{
    iterator i(mpBucketArray);
    if (!i.mpNode)
        i.increment_bucket();
    return i;
}

// 0x8281A1F0: hashtable<Sk8::AIPath::AIPathID,...> (and 7 more)
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
inline typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::const_iterator
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::begin() const
{
    const_iterator i(mpBucketArray);
    if (!i.mpNode)
        i.increment_bucket();
    return i;
}

/// The trailing sentinel bucket (an iterator whose node is the sentinel value, not NULL).
// 0x82808F28: hashtable<Util::FastString<36>,pair<Util::FastString<36> const ,float>,...> (and 69 more)
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
inline typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::iterator
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::end()
{
    return iterator(mpBucketArray + mnBucketCount);
}

// 0x8281A158: hashtable<Util::FastString<36>,pair<Util::FastString<36> const ,float>,...> (and 14 more)
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
inline typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::const_iterator
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::end() const
{
    return const_iterator(mpBucketArray + mnBucketCount);
}

template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
inline typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::local_iterator
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::begin(size_type n)
{
    return local_iterator(mpBucketArray[n]);
}

template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
inline typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::local_iterator
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::end(size_type)
{
    return local_iterator(NULL);
}

template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
inline typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::const_local_iterator
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::begin(size_type n) const
{
    return const_local_iterator(mpBucketArray[n]);
}

template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
inline typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::const_local_iterator
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::end(size_type) const
{
    return const_local_iterator(NULL);
}

// 0x827FBAB8: hashtable<assman::cAssetID,pair<assman::cAssetID const ,unsigned int>,...> (and 4 more)
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
inline bool hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::empty() const
{
    return mnElementCount == 0;
}

// 0x828409B8: hashtable<Util::FastString<36>,pair<Util::FastString<36> const ,Anim::ChannelAnimatable::Channel *>,allocator,...> (and 8 more)
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
inline typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::size_type
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::size() const
{
    return mnElementCount;
}

template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
inline typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::size_type
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::bucket_count() const
{
    return mnBucketCount;
}

template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
inline typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::size_type
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::bucket_size(size_type n) const
{
    return (size_type)eastl::distance(begin(n), end(n));
}

template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
inline float hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::load_factor() const
{
    return (float)mnElementCount / (float)mnBucketCount;
}

template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
inline const typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::rehash_policy_type &
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::rehash_policy() const
{
    return mRehashPolicy;
}

/// Takes the new policy and grows the bucket array if the policy now wants more buckets for the
/// current element count (it never shrinks).
// 0x82830EB0: hashtable<Sk8::AIPath::AIPathID,...> (and 38 more)
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
inline void hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::rehash_policy(const rehash_policy_type &rehashPolicy)
{
    mRehashPolicy = rehashPolicy;

    const size_type nBuckets = rehashPolicy.GetBucketCount((unsigned int)mnElementCount);

    if (nBuckets > mnBucketCount)
        DoRehash(nBuckets);
}

///////////////////////////////////////////////////////////////////////
// hashtable: node and bucket memory
///////////////////////////////////////////////////////////////////////

// 0x8282C3E8: hashtable<Sk8::AIPath::AIPathID,...> (and 71 more)
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::node_type *
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::DoAllocateNode(const value_type &value)
{
    node_type *const pNode = (node_type *)allocate_memory(mAllocator, sizeof(node_type), kValueAlignment, kValueAlignmentOffset);

    ::new(&pNode->mValue) value_type(value);
    pNode->mpNext = NULL;
    return pNode;
}

/// A node whose value is constructed from the key alone (hash_map::operator[]).
// 0x83901318: hashtable<Sk8::BE::PARTSLOT,pair<Sk8::BE::PARTSLOT const ,vector<Sk8::BE::_CACPartID,allocator> >,allocator,...>
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::node_type *
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::DoAllocateNodeFromKey(const key_type &key)
{
    node_type *const pNode = (node_type *)allocate_memory(mAllocator, sizeof(node_type), kValueAlignment, kValueAlignmentOffset);

    ::new(&pNode->mValue) value_type(key);
    pNode->mpNext = NULL;
    return pNode;
}

// 0x8280AE60: hashtable<assman::cAssetID,pair<assman::cAssetID const ,unsigned int>,...> (and 70 more)
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
inline void hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::DoFreeNode(node_type *pNode)
{
    pNode->~node_type();
    mAllocator.deallocate(pNode, sizeof(node_type));
}

/// Frees every node of the first n buckets and empties them (the buckets themselves stay).
// 0x8281B360: hashtable<assman::cAssetID,pair<assman::cAssetID const ,unsigned int>,...> (and 70 more)
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
void hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::DoFreeNodes(node_type **pNodeArray, size_type n)
{
    for (size_type i = 0; i < n; ++i)
    {
        node_type *pNode = pNodeArray[i];
        while (pNode)
        {
            node_type *const pTempNode = pNode;
            pNode = pNode->mpNext;
            DoFreeNode(pTempNode);
        }
        pNodeArray[i] = NULL;
    }
}

/// n empty buckets plus a trailing non-NULL sentinel, which iterator increment relies on.
// 0x8280A618: hashtable<Util::FastString<36>,pair<Util::FastString<36> const ,float>,...> (and 71 more)
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::node_type **
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::DoAllocateBuckets(size_type n)
{
    EASTL_ASSERT(n > 1);    // A bucket count of 1 is reserved for the shared gpEmptyBucketArray.

    node_type **const pBucketArray = (node_type **)mAllocator.allocate((n + 1) * sizeof(node_type *));
    memset(pBucketArray, 0, n * sizeof(node_type *));
    pBucketArray[n] = reinterpret_cast<node_type *>((size_t)~0);
    return pBucketArray;
}

/// Frees a bucket array from DoAllocateBuckets. A count of 1 or less means the shared
/// gpEmptyBucketArray, which is told apart by the count rather than by address (a hashtable may
/// come from a library with another gpEmptyBucketArray).
// 0x8280A6B0: hashtable<Util::FastString<36>,pair<Util::FastString<36> const ,float>,...> (and 71 more)
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
inline void hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::DoFreeBuckets(node_type **pBucketArray, size_type n)
{
    if (n > 1)
        mAllocator.deallocate(pBucketArray, (n + 1) * sizeof(node_type *));    // + 1 for the sentinel
}

/// Exchanges the contents; with allocators that are not interchangeable, the elements are
/// copied rather than the buckets swapped.
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
void hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::swap(this_type &x)
{
    if (mAllocator == x.mAllocator)     // the allocators stay where they are
    {
        hash_code_base<K, V, EK, Eq, H1, H2, H, bC>::base_swap(x);
        eastl::swap(mRehashPolicy,  x.mRehashPolicy);
        eastl::swap(mpBucketArray,  x.mpBucketArray);
        eastl::swap(mnBucketCount,  x.mnBucketCount);
        eastl::swap(mnElementCount, x.mnElementCount);
    }
    else
    {
        const this_type temp(*this);    // not eastl::swap, which would call this function again
        *this = x;
        x     = temp;
    }
}

///////////////////////////////////////////////////////////////////////
// hashtable: lookup
///////////////////////////////////////////////////////////////////////

// 0x8281A6B0: hashtable<Sk8::AIPath::AIPathID,...> (and 67 more)
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
inline typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::iterator
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::find(const key_type &k)
{
    const hash_code_t c = get_hash_code(k);
    const size_type   n = (size_type)bucket_index(k, c, (unsigned int)mnBucketCount);

    node_type *const pNode = DoFindNode(mpBucketArray[n], k, c);
    return pNode ? iterator(pNode, mpBucketArray + n) : iterator(mpBucketArray + mnBucketCount);   // the latter == end()
}

// 0x8281A5A0: hashtable<Sk8::AIPath::AIPathID,...> (and 7 more)
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
inline typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::const_iterator
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::find(const key_type &k) const
{
    const hash_code_t c = get_hash_code(k);
    const size_type   n = (size_type)bucket_index(k, c, (unsigned int)mnBucketCount);

    node_type *const pNode = DoFindNode(mpBucketArray[n], k, c);
    return pNode ? const_iterator(pNode, mpBucketArray + n) : const_iterator(mpBucketArray + mnBucketCount);
}

/// The bucket comes from uhash(u) % bucket count, which assumes mod_range_hashing.
// 0x83081D70: hashtable<basic_string<char,allocator>,pair<basic_string<char,allocator> const ,basic_string<char,allocator> >,...>::find_as<char const *,hash<char const *>,equal_to_2<basic_string<char,allocator> const ,char const *> > (and 1 more)
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
template <typename U, typename UHash, typename BinaryPredicate>
inline typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::iterator
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::find_as(const U &other, UHash uhash, BinaryPredicate predicate)
{
    const hash_code_t c = (hash_code_t)uhash(other);
    const size_type   n = (size_type)(c % mnBucketCount);

    node_type *const pNode = DoFindNode(mpBucketArray[n], other, predicate);
    return pNode ? iterator(pNode, mpBucketArray + n) : iterator(mpBucketArray + mnBucketCount);
}

template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
template <typename U, typename UHash, typename BinaryPredicate>
inline typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::const_iterator
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::find_as(const U &other, UHash uhash, BinaryPredicate predicate) const
{
    const hash_code_t c = (hash_code_t)uhash(other);
    const size_type   n = (size_type)(c % mnBucketCount);

    node_type *const pNode = DoFindNode(mpBucketArray[n], other, predicate);
    return pNode ? const_iterator(pNode, mpBucketArray + n) : const_iterator(mpBucketArray + mnBucketCount);
}

/// hashtable_find
///
/// find_as with the default hash<U> and equal_to_2<key_type, U>, so that they need not be
/// given. Note that the default hash functions may not be what you want, though.
///
/// Example usage. Instead of this:
///     hash_set<string> hashSet;
///     hashSet.find_as("hello", hash<char*>(), equal_to_2<string, char*>());
///
/// You can use this:
///     hash_set<string> hashSet;
///     hashtable_find(hashSet, "hello");
///
// 0x83081E60: hashtable_find<hashtable<basic_string<char,allocator>,...>,char const *> (and 1 more)
template <typename H, typename U>
inline typename H::iterator hashtable_find(H &hashTable, U u)
    { return hashTable.find_as(u, eastl::hash<U>(), eastl::equal_to_2<const typename H::key_type, U>()); }

template <typename H, typename U>
inline typename H::const_iterator hashtable_find(const H &hashTable, U u)
    { return hashTable.find_as(u, eastl::hash<U>(), eastl::equal_to_2<const typename H::key_type, U>()); }

// 0x83081EC0: hashtable<basic_string<char,allocator>,...>::find_as<char const *> (and 1 more)
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
template <typename U>
inline typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::iterator
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::find_as(const U &other)
{
    // (Written through hashtable_find because VC++ would not take the equivalent
    // find_as(other, eastl::hash<U>(), eastl::equal_to_2<const key_type, U>()).)
    return eastl::hashtable_find(*this, other);
}

template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
template <typename U>
inline typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::const_iterator
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::find_as(const U &other) const
{
    return eastl::hashtable_find(*this, other);
}

template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
inline typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::iterator
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::find_by_hash(hash_code_t c)
{
    const size_type n = (size_type)bucket_index(c, (unsigned int)mnBucketCount);

    node_type *const pNode = DoFindNode(mpBucketArray[n], c);
    return pNode ? iterator(pNode, mpBucketArray + n) : iterator(mpBucketArray + mnBucketCount);
}

template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
inline typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::const_iterator
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::find_by_hash(hash_code_t c) const
{
    const size_type n = (size_type)bucket_index(c, (unsigned int)mnBucketCount);

    node_type *const pNode = DoFindNode(mpBucketArray[n], c);
    return pNode ? const_iterator(pNode, mpBucketArray + n) : const_iterator(mpBucketArray + mnBucketCount);
}

template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::size_type
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::count(const key_type &k) const
{
    const hash_code_t c      = get_hash_code(k);
    const size_type   n      = (size_type)bucket_index(k, c, (unsigned int)mnBucketCount);
    size_type         result = 0;

    for (node_type *pNode = mpBucketArray[n]; pNode; pNode = pNode->mpNext)
    {
        if (compare(k, c, pNode))
            ++result;
    }
    return result;
}

/// Equal elements are inserted next to each other, so the range is the run of them in the
/// key's bucket.
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
eastl::pair<typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::iterator,
            typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::iterator>
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::equal_range(const key_type &k)
{
    const hash_code_t c = get_hash_code(k);
    const size_type   n = (size_type)bucket_index(k, c, (unsigned int)mnBucketCount);

    node_type **head  = mpBucketArray + n;
    node_type  *pNode = DoFindNode(*head, k, c);

    if (pNode)
    {
        node_type *p1 = pNode->mpNext;

        for (; p1; p1 = p1->mpNext)
        {
            if (!compare(k, c, p1))
                break;
        }

        iterator first(pNode, head);
        iterator last(p1, head);

        if (!p1)
            last.increment_bucket();

        return eastl::pair<iterator, iterator>(first, last);
    }

    return eastl::pair<iterator, iterator>(iterator(mpBucketArray + mnBucketCount),    // == end()
                                           iterator(mpBucketArray + mnBucketCount));
}

template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
eastl::pair<typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::const_iterator,
            typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::const_iterator>
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::equal_range(const key_type &k) const
{
    const hash_code_t c     = get_hash_code(k);
    const size_type   n     = (size_type)bucket_index(k, c, (unsigned int)mnBucketCount);
    node_type       **head  = mpBucketArray + n;
    node_type        *pNode = DoFindNode(*head, k, c);

    if (pNode)
    {
        node_type *p1 = pNode->mpNext;

        for (; p1; p1 = p1->mpNext)
        {
            if (!compare(k, c, p1))
                break;
        }

        const_iterator first(pNode, head);
        const_iterator last(p1, head);

        if (!p1)
            last.increment_bucket();

        return eastl::pair<const_iterator, const_iterator>(first, last);
    }

    return eastl::pair<const_iterator, const_iterator>(const_iterator(mpBucketArray + mnBucketCount),
                                                       const_iterator(mpBucketArray + mnBucketCount));
}

/// The first node of the list starting at pNode whose key equals k (c is k's hash code).
// 0x8280A200: hashtable<Sk8::AIPath::AIPathID,...> (and 71 more)
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
inline typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::node_type *
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::DoFindNode(node_type *pNode, const key_type &k, hash_code_t c) const
{
    for (; pNode; pNode = pNode->mpNext)
    {
        if (compare(k, c, pNode))
            return pNode;
    }
    return NULL;
}

/// As above with a key of another type; the predicate takes the node's key first.
// 0x83081C90: hashtable<basic_string<char,allocator>,...>::DoFindNode<char const *,equal_to_2<basic_string<char,allocator> const ,char const *> > (and 1 more)
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
template <typename U, typename BinaryPredicate>
inline typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::node_type *
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::DoFindNode(node_type *pNode, const U &other, BinaryPredicate predicate) const
{
    for (; pNode; pNode = pNode->mpNext)
    {
        if (predicate(mExtractKey(pNode->mValue), other))
            return pNode;
    }
    return NULL;
}

/// The first node of the list with hash code c (cached hash codes only).
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
inline typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::node_type *
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::DoFindNode(node_type *pNode, hash_code_t c) const
{
    for (; pNode; pNode = pNode->mpNext)
    {
        if (pNode->mnHashCode == c)
            return pNode;
    }
    return NULL;
}

///////////////////////////////////////////////////////////////////////
// hashtable: insertion
///////////////////////////////////////////////////////////////////////

/// Unique keys: inserts value unless its key is present. The node is allocated before any
/// rehash, which then recomputes the bucket for the new count.
// 0x82831378: hashtable<Sk8::AIPath::AIPathID,...> (and 71 more)
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
eastl::pair<typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::iterator, bool>
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::DoInsertValue(const value_type &value, true_type)
{
    const key_type   &k     = mExtractKey(value);
    const hash_code_t c     = get_hash_code(k);
    size_type         n     = (size_type)bucket_index(k, c, (unsigned int)mnBucketCount);
    node_type *const  pNode = DoFindNode(mpBucketArray[n], k, c);

    if (pNode == NULL)
    {
        const eastl::pair<bool, unsigned int> bRehash = mRehashPolicy.GetRehashRequired((unsigned int)mnBucketCount, (unsigned int)mnElementCount, (unsigned int)1);

        node_type *const pNodeNew = DoAllocateNode(value);
        set_code(pNodeNew, c);  // a no-op unless hash codes are cached

        if (bRehash.first)
        {
            n = (size_type)bucket_index(k, c, (unsigned int)bRehash.second);
            DoRehash(bRehash.second);
        }

        EASTL_ASSERT(mpBucketArray != (node_type**)gpEmptyBucketArray);
        pNodeNew->mpNext = mpBucketArray[n];
        mpBucketArray[n] = pNodeNew;
        ++mnElementCount;

        return eastl::pair<iterator, bool>(iterator(pNodeNew, mpBucketArray + n), true);
    }

    return eastl::pair<iterator, bool>(iterator(pNode, mpBucketArray + n), false);
}

/// Non-unique keys: always inserts, next to an equal element if there is one (so that
/// equal_range and erase(key) find equal elements together).
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::iterator
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::DoInsertValue(const value_type &value, false_type)
{
    const eastl::pair<bool, unsigned int> bRehash = mRehashPolicy.GetRehashRequired((unsigned int)mnBucketCount, (unsigned int)mnElementCount, (unsigned int)1);

    if (bRehash.first)
        DoRehash(bRehash.second);

    const key_type   &k = mExtractKey(value);
    const hash_code_t c = get_hash_code(k);
    const size_type   n = (size_type)bucket_index(k, c, (unsigned int)mnBucketCount);

    node_type *const pNodeNew = DoAllocateNode(value);
    set_code(pNodeNew, c);

    node_type *const pNodePrev = DoFindNode(mpBucketArray[n], k, c);

    if (pNodePrev == NULL)
    {
        EASTL_ASSERT(mpBucketArray != (node_type**)gpEmptyBucketArray);
        pNodeNew->mpNext = mpBucketArray[n];
        mpBucketArray[n] = pNodeNew;
    }
    else
    {
        pNodeNew->mpNext  = pNodePrev->mpNext;
        pNodePrev->mpNext = pNodeNew;
    }

    ++mnElementCount;

    return iterator(pNodeNew, mpBucketArray + n);
}

/// As DoInsertValue, with the value constructed from the key (hash_map::operator[]).
// 0x838F7B30: hashtable<Sk8::BE::PARTSLOT,pair<Sk8::BE::PARTSLOT const ,vector<Sk8::BE::_CACPartID,allocator> >,allocator,...>
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
eastl::pair<typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::iterator, bool>
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::DoInsertKey(const key_type &key, true_type)
{
    const hash_code_t c     = get_hash_code(key);
    size_type         n     = (size_type)bucket_index(key, c, (unsigned int)mnBucketCount);
    node_type *const  pNode = DoFindNode(mpBucketArray[n], key, c);

    if (pNode == NULL)
    {
        const eastl::pair<bool, unsigned int> bRehash = mRehashPolicy.GetRehashRequired((unsigned int)mnBucketCount, (unsigned int)mnElementCount, (unsigned int)1);

        node_type *const pNodeNew = DoAllocateNodeFromKey(key);
        set_code(pNodeNew, c);

        if (bRehash.first)
        {
            n = (size_type)bucket_index(key, c, (unsigned int)bRehash.second);
            DoRehash(bRehash.second);
        }

        EASTL_ASSERT(mpBucketArray != (node_type**)gpEmptyBucketArray);
        pNodeNew->mpNext = mpBucketArray[n];
        mpBucketArray[n] = pNodeNew;
        ++mnElementCount;

        return eastl::pair<iterator, bool>(iterator(pNodeNew, mpBucketArray + n), true);
    }

    return eastl::pair<iterator, bool>(iterator(pNode, mpBucketArray + n), false);
}

template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::iterator
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::DoInsertKey(const key_type &key, false_type)
{
    const eastl::pair<bool, unsigned int> bRehash = mRehashPolicy.GetRehashRequired((unsigned int)mnBucketCount, (unsigned int)mnElementCount, (unsigned int)1);

    if (bRehash.first)
        DoRehash(bRehash.second);

    const hash_code_t c = get_hash_code(key);
    const size_type   n = (size_type)bucket_index(key, c, (unsigned int)mnBucketCount);

    node_type *const pNodeNew = DoAllocateNodeFromKey(key);
    set_code(pNodeNew, c);

    node_type *const pNodePrev = DoFindNode(mpBucketArray[n], key, c);

    if (pNodePrev == NULL)
    {
        EASTL_ASSERT(mpBucketArray != (node_type**)gpEmptyBucketArray);
        pNodeNew->mpNext = mpBucketArray[n];
        mpBucketArray[n] = pNodeNew;
    }
    else
    {
        pNodeNew->mpNext  = pNodePrev->mpNext;
        pNodePrev->mpNext = pNodeNew;
    }

    ++mnElementCount;

    return iterator(pNodeNew, mpBucketArray + n);
}

// 0x828327E0: hashtable<Sk8::AIPath::AIPathID,...> (and 71 more)
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::insert_return_type
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::insert(const value_type &value)
{
    return DoInsertValue(value, integral_constant<bool, bU>());
}

/// The position hint is ignored (it is not likely to be useful for hashtable containers). Only
/// usable with unique keys.
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::iterator
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::insert(const_iterator, const value_type &value)
{
    insert_return_type result = DoInsertValue(value, integral_constant<bool, bU>());
    return result.first;
}

/// Grows the table once for the whole range (when its length is known), then inserts.
// 0x82A5A478: hashtable<Util::FastString<36>,...>::insert<hashtable_iterator<pair<Util::FastString<36> const ,float>,1,0> > (and 3 more)
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
template <typename InputIterator>
void hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::insert(InputIterator first, InputIterator last)
{
    const unsigned int nElementAdd = (unsigned int)eastl::ht_distance(first, last);
    const eastl::pair<bool, unsigned int> bRehash = mRehashPolicy.GetRehashRequired((unsigned int)mnBucketCount, (unsigned int)mnElementCount, nElementAdd);

    if (bRehash.first)
        DoRehash(bRehash.second);

    for (; first != last; ++first)
        DoInsertValue(*first, integral_constant<bool, bU>());
}

///////////////////////////////////////////////////////////////////////
// hashtable: erasure
///////////////////////////////////////////////////////////////////////

/// Unlinks the node at i (its bucket is a singly linked list, walked to find the predecessor)
/// and returns the position after it.
// 0x8284D210: hashtable<Util::FastString<36>,pair<Util::FastString<36> const ,Anim::ChannelAnimatable::Channel *>,allocator,...> (and 29 more)
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::iterator
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::erase(iterator i)
{
    iterator iNext(i);
    ++iNext;

    node_type *pNode        =  i.mpNode;
    node_type *pNodeCurrent = *i.mpBucket;

    if (pNodeCurrent == pNode)
        *i.mpBucket = pNodeCurrent->mpNext;
    else
    {
        node_type *pNodeNext = pNodeCurrent->mpNext;

        while (pNodeNext != pNode)
        {
            pNodeCurrent = pNodeNext;
            pNodeNext    = pNodeCurrent->mpNext;
        }

        pNodeCurrent->mpNext = pNodeNext->mpNext;
    }

    DoFreeNode(pNode);
    --mnElementCount;

    return iNext;
}

// 0x82F65570: hashtable<unsigned int,pair<unsigned int const ,Sk8::Scene::SceneBinProperties_t *>,allocator,...> (and 2 more)
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
inline typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::iterator
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::erase(iterator first, iterator last)
{
    while (first != last)
        first = erase(first);
    return first;
}

/// Erases every element with key k; returns how many there were.
// 0x8282B7A8: hashtable<Sk8::AIPath::AIPathID,...> (and 11 more)
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
typename hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::size_type
hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::erase(const key_type &k)
{
    const hash_code_t c = get_hash_code(k);
    const size_type   n = (size_type)bucket_index(k, c, (unsigned int)mnBucketCount);
    const size_type   nElementCountSaved = mnElementCount;

    node_type **pBucketArray = mpBucketArray + n;

    // Equal elements are contiguous (see DoInsertValue): skip to the first, erase the run.
    while (*pBucketArray && !compare(k, c, *pBucketArray))
        pBucketArray = &(*pBucketArray)->mpNext;

    while (*pBucketArray && compare(k, c, *pBucketArray))
    {
        node_type *const pNode = *pBucketArray;
        *pBucketArray = pNode->mpNext;
        DoFreeNode(pNode);
        --mnElementCount;
    }

    return nElementCountSaved - mnElementCount;
}

// 0x82824900: hashtable<assman::cAssetID,pair<assman::cAssetID const ,unsigned int>,...> (and 70 more)
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
inline void hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::clear()
{
    DoFreeNodes(mpBucketArray, mnBucketCount);
    mnElementCount = 0;
}

/// Unilaterally resets to the empty state without freeing the elements or the buckets: for
/// quickly tearing down a container built into scratch memory.
// 0x827FCEB0: hashtable<Sk8::AIPath::AIPathID,...> (and 70 more)
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
inline void hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::reset()
{
    mnBucketCount  = 1;
    mpBucketArray  = (node_type **)&gpEmptyBucketArray[0];
    mnElementCount = 0;
    mRehashPolicy.mnNextResize = 0;
}

/// Rehashes to exactly nBucketCount buckets (not moved up to a prime; that is the caller's call).
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
inline void hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::rehash(size_type nBucketCount)
{
    DoRehash(nBucketCount);
}

/// Moves every node into a new array of nNewBucketCount buckets, then frees the old array.
// 0x8282BEF0: hashtable<Sk8::AIPath::AIPathID,...> (and 71 more)
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
void hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::DoRehash(size_type nNewBucketCount)
{
    node_type **const pBucketArray = DoAllocateBuckets(nNewBucketCount);  // nNewBucketCount should always be >= 2.
    node_type        *pNode;

    for (size_type i = 0; i < mnBucketCount; ++i)
    {
        while ((pNode = mpBucketArray[i]) != NULL)
        {
            const size_type nNewBucketIndex = (size_type)bucket_index(pNode, (unsigned int)nNewBucketCount);

            mpBucketArray[i] = pNode->mpNext;
            pNode->mpNext    = pBucketArray[nNewBucketIndex];
            pBucketArray[nNewBucketIndex] = pNode;
        }
    }

    DoFreeBuckets(mpBucketArray, mnBucketCount);
    mnBucketCount = nNewBucketCount;
    mpBucketArray = pBucketArray;
}

///////////////////////////////////////////////////////////////////////
// hashtable: validation
///////////////////////////////////////////////////////////////////////

/// Checks the internal invariants (for debugging).
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
inline bool hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::validate() const
{
    // The shared empty bucket array must be unmodified.
    if (gpEmptyBucketArray[0] != NULL)
        return false;

    if (gpEmptyBucketArray[1] != (void *)(size_t)~0)
        return false;

    // At least one bucket, else the bucket calculations divide by zero.
    if (mnBucketCount == 0)
        return false;

    // gpEmptyBucketArray is used exactly for empty tables with a bucket count of 1.
    if ((void **)mpBucketArray == &gpEmptyBucketArray[0])
    {
        if (mnElementCount)
            return false;

        if (mnBucketCount != 1)
            return false;
    }
    else
    {
        if (mnBucketCount < 2)
            return false;
    }

    // The element count must match.
    size_type nElementCount = 0;

    for (const_iterator temp = begin(), tempEnd = end(); temp != tempEnd; ++temp)
        ++nElementCount;

    if (nElementCount != mnElementCount)
        return false;

    return true;
}

/// How an iterator relates to the table, for debugging (see iterator_status_flag).
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
int hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU>::validate_iterator(const_iterator i) const
{
    for (const_iterator temp = begin(), tempEnd = end(); temp != tempEnd; ++temp)
    {
        if (temp == i)
            return (isf_valid | isf_current | isf_can_dereference);
    }

    if (i == end())
        return (isf_valid | isf_current);

    return isf_none;
}

///////////////////////////////////////////////////////////////////////
// Global operators
///////////////////////////////////////////////////////////////////////

template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
inline bool operator==(const hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU> &a,
                       const hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU> &b)
{
    return (a.size() == b.size()) && eastl::equal(a.begin(), a.end(), b.begin());
}

/// Comparing hash tables for less-ness is an odd thing to do (it needs the elements' operator<,
/// which the table itself never uses); it is provided for completeness.
template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
inline bool operator<(const hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU> &a,
                      const hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU> &b)
{
    return eastl::lexicographical_compare(a.begin(), a.end(), b.begin(), b.end());
}

template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
inline bool operator!=(const hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU> &a,
                       const hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU> &b)
{
    return !(a == b);
}

template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
inline bool operator>(const hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU> &a,
                      const hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU> &b)
{
    return b < a;
}

template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
inline bool operator<=(const hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU> &a,
                       const hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU> &b)
{
    return !(b < a);
}

template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
inline bool operator>=(const hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU> &a,
                       const hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU> &b)
{
    return !(a < b);
}

template <typename K, typename V, typename A, typename EK, typename Eq,
          typename H1, typename H2, typename H, typename RP, bool bC, bool bM, bool bU>
inline void swap(hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU> &a,
                 hashtable<K, V, A, EK, Eq, H1, H2, H, RP, bC, bM, bU> &b)
{
    a.swap(b);
}

} // namespace eastl

#endif // EASTL_INTERNAL_HASHTABLE_H
