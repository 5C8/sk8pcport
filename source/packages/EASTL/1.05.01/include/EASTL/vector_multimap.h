// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EASTL vector_multimap: a multimap (a key may occur more than once) kept as a sorted random
/// access container of key/value pairs (by default an eastl::vector) and searched by binary search.
///
/// The generated file had one explicit specialization per instantiation: the binary has one,
/// vector_multimap<assman::cAssetID, const pegasus::tMassiveData::tEntity *>
/// (Sk8::Net::Massive::mAssets, the Massive advertising entities by asset ID), with 11 functions
/// of 11 members; these are the EASTL 1.05 templates it came from. As in vector_map.h, that
/// version differs from the later EASTL reference: multimap_value_compare is a binary_function
/// that holds the key comparison as its member c, vector_multimap holds the multimap_value_compare
/// as the protected member mValueCompare (its only base is the container), key_comp and
/// value_comp return copies, count is not const, insert(value) returns pair<iterator, bool> and
/// inserts in front of the equal keys (lower_bound, not upper_bound), and there are no C++11,
/// reverse_iterator erase or predicate members (PDB member lists and line numbers, binary).

#ifndef EASTL_VECTOR_MULTIMAP_H
#define EASTL_VECTOR_MULTIMAP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/internal/config.h"
#include "EASTL/allocator.h"
#include "EASTL/functional.h"
#include "EASTL/vector.h"
#include "EASTL/utility.h"
#include "EASTL/algorithm.h"
#include "EASTL/iterator.h"

/// EASTL_VECTOR_MULTIMAP_DEFAULT_NAME: the name of a vector_multimap's allocator when it is given none.
#ifndef EASTL_VECTOR_MULTIMAP_DEFAULT_NAME
    #define EASTL_VECTOR_MULTIMAP_DEFAULT_NAME EASTL_DEFAULT_NAME_PREFIX " vector_multimap"  // "EASTL vector_multimap"
#endif

#ifndef EASTL_VECTOR_MULTIMAP_DEFAULT_ALLOCATOR
    #define EASTL_VECTOR_MULTIMAP_DEFAULT_ALLOCATOR allocator_type(EASTL_VECTOR_MULTIMAP_DEFAULT_NAME)
#endif

namespace eastl {

/// multimap_value_compare
///
/// Our adapter for the comparison function in the template parameters: vector_multimap stores
/// key/value pairs but is ordered by key, so its binary searches compare a key with a pair, a pair
/// with a key, or two pairs, by their keys.
///
template <typename Key, typename Value, typename Compare>
class multimap_value_compare : public binary_function<Value, Value, bool>
{
public:
    Compare c;

    // 0x82CCA130: multimap_value_compare<assman::cAssetID,pair<assman::cAssetID,pegasus::tMassiveData::tEntity const *>,less<assman::cAssetID> > (empty)
    explicit multimap_value_compare(const Compare &x)
        : c(x) {}

public:
    bool operator()(const Value &a, const Value &b) const
        { return c(a.first, b.first); }

    // 0x82CD41A0: multimap_value_compare<assman::cAssetID,pair<assman::cAssetID,pegasus::tMassiveData::tEntity const *>,less<assman::cAssetID> >
    bool operator()(const Value &a, const Key &b) const
        { return c(a.first, b); }

    // 0x82CD41C8: multimap_value_compare<assman::cAssetID,pair<assman::cAssetID,pegasus::tMassiveData::tEntity const *>,less<assman::cAssetID> >
    bool operator()(const Key &a, const Value &b) const
        { return c(a, b.first); }

    bool operator()(const Key &a, const Key &b) const
        { return c(a, b); }
};


/// vector_multimap
///
/// Implements a multimap via a random access container such as a vector. The elements are kept
/// sorted by key (equal keys next to each other), so a lookup is a binary search; an insert or
/// erase moves the elements after the position. In exchange the storage is one contiguous block
/// with no per-node overhead, which makes iteration and lookup fast and cache-friendly. Inserts
/// and erases invalidate iterators.
///
/// Note that with vector_multimap, value_type is pair<Key, T> and not pair<const Key, T> as with
/// multimap: the elements are moved around by assignment as the container changes.
///
template <typename Key, typename T, typename Compare = eastl::less<Key>, typename Allocator = EASTLAllocatorType,
          typename RandomAccessContainer = eastl::vector<eastl::pair<Key, T>, Allocator> >
class vector_multimap : public RandomAccessContainer
{
public:
    typedef RandomAccessContainer                                               base_type;
    typedef vector_multimap<Key, T, Compare, Allocator, RandomAccessContainer>  this_type;
    typedef Allocator                                                           allocator_type;
    typedef Key                                                                 key_type;
    typedef T                                                                   mapped_type;
    typedef eastl::pair<Key, T>                                                 value_type;
    typedef Compare                                                             key_compare;
    typedef multimap_value_compare<Key, value_type, Compare>                    value_compare;
    typedef value_type *                                                        pointer;
    typedef const value_type *                                                  const_pointer;
    typedef value_type &                                                        reference;
    typedef const value_type &                                                  const_reference;
    typedef typename base_type::size_type                                       size_type;
    typedef typename base_type::difference_type                                 difference_type;
    typedef typename base_type::iterator                                        iterator;
    typedef typename base_type::const_iterator                                  const_iterator;
    typedef typename base_type::reverse_iterator                                reverse_iterator;
    typedef typename base_type::const_reverse_iterator                          const_reverse_iterator;

protected:
    value_compare mValueCompare;

public:
    using base_type::begin;
    using base_type::end;
    using base_type::get_allocator;

    vector_multimap();
    explicit vector_multimap(const allocator_type &allocator);
    explicit vector_multimap(const key_compare &comp, const allocator_type &allocator = EASTL_VECTOR_MULTIMAP_DEFAULT_ALLOCATOR);
    vector_multimap(const this_type &x);

    template <typename InputIterator>
    vector_multimap(InputIterator first, InputIterator last);

    template <typename InputIterator>
    vector_multimap(InputIterator first, InputIterator last, const key_compare &compare);

    this_type &operator=(const this_type &x);

    void swap(this_type &x);

    key_compare   key_comp() const;
    value_compare value_comp() const;

    // Everything else (size, empty, clear, iterators, get_allocator, ...) is the container's.

    eastl::pair<iterator, bool> insert(const value_type &value);
    iterator                    insert(iterator position, const value_type &value);

    template <typename InputIterator>
    void insert(InputIterator first, InputIterator last);

    iterator  erase(iterator position);
    iterator  erase(iterator first, iterator last);
    size_type erase(const key_type &k);

    // (As in vector_map.h, the PDB's line numbers leave room between find() const and count() for
    // two more members, which later EASTL versions have there as find_as(u, predicate) and its
    // const version. Their 1.05 form is not known, so they are not restored.)
    iterator       find(const key_type &k);
    const_iterator find(const key_type &k) const;

    size_type count(const key_type &k);

    iterator       lower_bound(const key_type &k);
    const_iterator lower_bound(const key_type &k) const;

    iterator       upper_bound(const key_type &k);
    const_iterator upper_bound(const key_type &k) const;

    eastl::pair<iterator, iterator>             equal_range(const key_type &k);
    eastl::pair<const_iterator, const_iterator> equal_range(const key_type &k) const;

    /// equal_range_small
    /// This is a special version of equal_range which is optimized for the
    /// case of there being few or no duplicated keys in the tree.
    // (The PDB lists the const version as declared first. The other one is defined here, as in the
    // reference, which says VC7.1 fails to compile it defined outside the class; the constructors'
    // PDB lines, 14 more than vector_map's, leave room for this body.)
    eastl::pair<const_iterator, const_iterator> equal_range_small(const key_type &k) const;

    eastl::pair<iterator, iterator> equal_range_small(const key_type &k)
    {
        const iterator itLower(lower_bound(k));
        iterator       itUpper(itLower);

        while ((itUpper != end()) && !mValueCompare(k, *itUpper))
            ++itUpper;
        return eastl::pair<iterator, iterator>(itLower, itUpper);
    }

}; // vector_multimap


///////////////////////////////////////////////////////////////////////
// vector_multimap
///////////////////////////////////////////////////////////////////////

// 0x82CDD878: vector_multimap<assman::cAssetID,pegasus::tMassiveData::tEntity const *,...>
template <typename K, typename T, typename C, typename A, typename RAC>
inline vector_multimap<K, T, C, A, RAC>::vector_multimap()
    : base_type(), mValueCompare(C())
{
    // The container's constructor named the allocator after itself ("EASTL vector").
    get_allocator().set_name(EASTL_VECTOR_MULTIMAP_DEFAULT_NAME);
}

template <typename K, typename T, typename C, typename A, typename RAC>
inline vector_multimap<K, T, C, A, RAC>::vector_multimap(const allocator_type &allocator)
    : base_type(allocator), mValueCompare(C())
{
    // Empty
}

template <typename K, typename T, typename C, typename A, typename RAC>
inline vector_multimap<K, T, C, A, RAC>::vector_multimap(const key_compare &comp, const allocator_type &allocator)
    : base_type(allocator), mValueCompare(comp)
{
    // Empty
}

template <typename K, typename T, typename C, typename A, typename RAC>
inline vector_multimap<K, T, C, A, RAC>::vector_multimap(const this_type &x)
    : base_type(x), mValueCompare(x.mValueCompare)
{
    // Empty
}

template <typename K, typename T, typename C, typename A, typename RAC>
template <typename InputIterator>
inline vector_multimap<K, T, C, A, RAC>::vector_multimap(InputIterator first, InputIterator last)
    : base_type(EASTL_VECTOR_MULTIMAP_DEFAULT_ALLOCATOR), mValueCompare(key_compare())
{
    insert(first, last);
}

template <typename K, typename T, typename C, typename A, typename RAC>
template <typename InputIterator>
inline vector_multimap<K, T, C, A, RAC>::vector_multimap(InputIterator first, InputIterator last, const key_compare &compare)
    : base_type(EASTL_VECTOR_MULTIMAP_DEFAULT_ALLOCATOR), mValueCompare(compare)
{
    insert(first, last);
}

template <typename K, typename T, typename C, typename A, typename RAC>
inline typename vector_multimap<K, T, C, A, RAC>::this_type &
vector_multimap<K, T, C, A, RAC>::operator=(const this_type &x)
{
    base_type::operator=(x);
    mValueCompare = x.mValueCompare;
    return *this;
}

template <typename K, typename T, typename C, typename A, typename RAC>
inline void vector_multimap<K, T, C, A, RAC>::swap(this_type &x)
{
    base_type::swap(x);
    eastl::swap(mValueCompare, x.mValueCompare);
}

template <typename K, typename T, typename C, typename A, typename RAC>
inline typename vector_multimap<K, T, C, A, RAC>::key_compare
vector_multimap<K, T, C, A, RAC>::key_comp() const
{
    return mValueCompare.c;
}

template <typename K, typename T, typename C, typename A, typename RAC>
inline typename vector_multimap<K, T, C, A, RAC>::value_compare
vector_multimap<K, T, C, A, RAC>::value_comp() const
{
    return mValueCompare;
}

// 0x82CF22A8: vector_multimap<assman::cAssetID,pegasus::tMassiveData::tEntity const *,...>
template <typename K, typename T, typename C, typename A, typename RAC>
inline eastl::pair<typename vector_multimap<K, T, C, A, RAC>::iterator, bool>
vector_multimap<K, T, C, A, RAC>::insert(const value_type &value)
{
    // A multimap insert always succeeds; the new element goes in front of any equal keys.
    const iterator itLB(lower_bound(value.first));
    return eastl::pair<iterator, bool>(base_type::insert(itLB, value), true);
}

template <typename K, typename T, typename C, typename A, typename RAC>
typename vector_multimap<K, T, C, A, RAC>::iterator
vector_multimap<K, T, C, A, RAC>::insert(iterator position, const value_type &value)
{
    // We assume that the user knows what he is doing and has supplied us with
    // a position that is right where value should be inserted (put in front of).
    // We do a test to see if the position is correct. If so then we insert,
    // if not then we ignore the input position.

    if ((position == end()) || !mValueCompare(*position, value)) // If value is <= the element at position...
    {
        if ((position == begin()) || !mValueCompare(value, *(position - 1))) // If value is >= the element before position...
            return base_type::insert(position, value);
    }

    // In this case we have an incorrect position. We fall back to the regular insert function.
    const eastl::pair<iterator, bool> result = insert(value);

    return result.first;
}

template <typename K, typename T, typename C, typename A, typename RAC>
template <typename InputIterator>
inline void vector_multimap<K, T, C, A, RAC>::insert(InputIterator first, InputIterator last)
{
    // To consider: Improve the speed of this by getting the length of the
    //              input range and resizing our container to that size
    //              before doing the insertions. We can't use reserve
    //              because we don't know if we are using a vector or not.
    //              Alternatively, force the user to do the reservation.
    // To consider: When inserting values that come from a container
    //              like this container, use the property that they are
    //              known to be sorted and speed up the inserts here.
    for (; first != last; ++first)
        insert(*first);
}

// 0x82CEB040: vector_multimap<assman::cAssetID,pegasus::tMassiveData::tEntity const *,...>
template <typename K, typename T, typename C, typename A, typename RAC>
inline typename vector_multimap<K, T, C, A, RAC>::iterator
vector_multimap<K, T, C, A, RAC>::erase(iterator position)
{
    // Note that we return iterator and not void. This allows for more efficient use of
    // the container and is consistent with the C++ language defect report #130 (DR 130)
    return base_type::erase(position);
}

// 0x82CEB038: vector_multimap<assman::cAssetID,pegasus::tMassiveData::tEntity const *,...>
template <typename K, typename T, typename C, typename A, typename RAC>
inline typename vector_multimap<K, T, C, A, RAC>::iterator
vector_multimap<K, T, C, A, RAC>::erase(iterator first, iterator last)
{
    return base_type::erase(first, last);
}

template <typename K, typename T, typename C, typename A, typename RAC>
inline typename vector_multimap<K, T, C, A, RAC>::size_type
vector_multimap<K, T, C, A, RAC>::erase(const key_type &k)
{
    const eastl::pair<iterator, iterator> pairIts(equal_range(k));

    if (pairIts.first != pairIts.second)
        base_type::erase(pairIts.first, pairIts.second);
    return (size_type)eastl::distance(pairIts.first, pairIts.second); // This can result in any value >= 0.
}

// 0x82CE7D48: vector_multimap<assman::cAssetID,pegasus::tMassiveData::tEntity const *,...>
template <typename K, typename T, typename C, typename A, typename RAC>
inline typename vector_multimap<K, T, C, A, RAC>::iterator
vector_multimap<K, T, C, A, RAC>::find(const key_type &k)
{
    const eastl::pair<iterator, iterator> pairIts(equal_range(k));
    return (pairIts.first != pairIts.second) ? pairIts.first : end();
}

template <typename K, typename T, typename C, typename A, typename RAC>
inline typename vector_multimap<K, T, C, A, RAC>::const_iterator
vector_multimap<K, T, C, A, RAC>::find(const key_type &k) const
{
    const eastl::pair<const_iterator, const_iterator> pairIts(equal_range(k));
    return (pairIts.first != pairIts.second) ? pairIts.first : end();
}

template <typename K, typename T, typename C, typename A, typename RAC>
inline typename vector_multimap<K, T, C, A, RAC>::size_type
vector_multimap<K, T, C, A, RAC>::count(const key_type &k)
{
    const eastl::pair<iterator, iterator> pairIts(equal_range(k));
    return (size_type)eastl::distance(pairIts.first, pairIts.second);
}

// 0x82CE35A8: vector_multimap<assman::cAssetID,pegasus::tMassiveData::tEntity const *,...>
template <typename K, typename T, typename C, typename A, typename RAC>
inline typename vector_multimap<K, T, C, A, RAC>::iterator
vector_multimap<K, T, C, A, RAC>::lower_bound(const key_type &k)
{
    return eastl::lower_bound(begin(), end(), k, mValueCompare);
}

template <typename K, typename T, typename C, typename A, typename RAC>
inline typename vector_multimap<K, T, C, A, RAC>::const_iterator
vector_multimap<K, T, C, A, RAC>::lower_bound(const key_type &k) const
{
    return eastl::lower_bound(begin(), end(), k, mValueCompare);
}

// 0x82CE35C8: vector_multimap<assman::cAssetID,pegasus::tMassiveData::tEntity const *,...>
template <typename K, typename T, typename C, typename A, typename RAC>
inline typename vector_multimap<K, T, C, A, RAC>::iterator
vector_multimap<K, T, C, A, RAC>::upper_bound(const key_type &k)
{
    return eastl::upper_bound(begin(), end(), k, mValueCompare);
}

template <typename K, typename T, typename C, typename A, typename RAC>
inline typename vector_multimap<K, T, C, A, RAC>::const_iterator
vector_multimap<K, T, C, A, RAC>::upper_bound(const key_type &k) const
{
    return eastl::upper_bound(begin(), end(), k, mValueCompare);
}

// 0x82CE4168: vector_multimap<assman::cAssetID,pegasus::tMassiveData::tEntity const *,...>
template <typename K, typename T, typename C, typename A, typename RAC>
inline eastl::pair<typename vector_multimap<K, T, C, A, RAC>::iterator, typename vector_multimap<K, T, C, A, RAC>::iterator>
vector_multimap<K, T, C, A, RAC>::equal_range(const key_type &k)
{
    return eastl::equal_range(begin(), end(), k, mValueCompare);
}

template <typename K, typename T, typename C, typename A, typename RAC>
inline eastl::pair<typename vector_multimap<K, T, C, A, RAC>::const_iterator, typename vector_multimap<K, T, C, A, RAC>::const_iterator>
vector_multimap<K, T, C, A, RAC>::equal_range(const key_type &k) const
{
    return eastl::equal_range(begin(), end(), k, mValueCompare);
}

template <typename K, typename T, typename C, typename A, typename RAC>
inline eastl::pair<typename vector_multimap<K, T, C, A, RAC>::const_iterator, typename vector_multimap<K, T, C, A, RAC>::const_iterator>
vector_multimap<K, T, C, A, RAC>::equal_range_small(const key_type &k) const
{
    const const_iterator itLower(lower_bound(k));
    const_iterator       itUpper(itLower);

    while ((itUpper != end()) && !mValueCompare(k, *itUpper))
        ++itUpper;
    return eastl::pair<const_iterator, const_iterator>(itLower, itUpper);
}


///////////////////////////////////////////////////////////////////////
// global operators
///////////////////////////////////////////////////////////////////////

template <typename Key, typename T, typename Compare, typename Allocator, typename RandomAccessContainer>
inline bool operator==(const vector_multimap<Key, T, Compare, Allocator, RandomAccessContainer> &a,
                       const vector_multimap<Key, T, Compare, Allocator, RandomAccessContainer> &b)
{
    return (a.size() == b.size()) && eastl::equal(b.begin(), b.end(), a.begin());
}

template <typename Key, typename T, typename Compare, typename Allocator, typename RandomAccessContainer>
inline bool operator<(const vector_multimap<Key, T, Compare, Allocator, RandomAccessContainer> &a,
                      const vector_multimap<Key, T, Compare, Allocator, RandomAccessContainer> &b)
{
    return eastl::lexicographical_compare(a.begin(), a.end(), b.begin(), b.end(), a.value_comp());
}

template <typename Key, typename T, typename Compare, typename Allocator, typename RandomAccessContainer>
inline bool operator!=(const vector_multimap<Key, T, Compare, Allocator, RandomAccessContainer> &a,
                       const vector_multimap<Key, T, Compare, Allocator, RandomAccessContainer> &b)
{
    return !(a == b);
}

template <typename Key, typename T, typename Compare, typename Allocator, typename RandomAccessContainer>
inline bool operator>(const vector_multimap<Key, T, Compare, Allocator, RandomAccessContainer> &a,
                      const vector_multimap<Key, T, Compare, Allocator, RandomAccessContainer> &b)
{
    return b < a;
}

template <typename Key, typename T, typename Compare, typename Allocator, typename RandomAccessContainer>
inline bool operator<=(const vector_multimap<Key, T, Compare, Allocator, RandomAccessContainer> &a,
                       const vector_multimap<Key, T, Compare, Allocator, RandomAccessContainer> &b)
{
    return !(b < a);
}

template <typename Key, typename T, typename Compare, typename Allocator, typename RandomAccessContainer>
inline bool operator>=(const vector_multimap<Key, T, Compare, Allocator, RandomAccessContainer> &a,
                       const vector_multimap<Key, T, Compare, Allocator, RandomAccessContainer> &b)
{
    return !(a < b);
}

template <typename Key, typename T, typename Compare, typename Allocator, typename RandomAccessContainer>
inline void swap(vector_multimap<Key, T, Compare, Allocator, RandomAccessContainer> &a,
                 vector_multimap<Key, T, Compare, Allocator, RandomAccessContainer> &b)
{
    a.swap(b);
}

} // namespace eastl

#endif // EASTL_VECTOR_MULTIMAP_H
