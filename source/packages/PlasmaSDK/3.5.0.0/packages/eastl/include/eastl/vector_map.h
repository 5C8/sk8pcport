// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PlasmaSDK's EASTL (namespace plasma_eastl): vector_map, a map (unique keys, each mapped to one
/// value) kept as a sorted random access container of key/value pairs (by default a
/// plasma_eastl::vector) and searched by binary search.
///
/// The generated file had one explicit specialization per instantiation (24 vector_map and 24
/// map_value_compare classes: the attribute and attachment maps of transactions, the game browser's
/// PlayNow filters and preferences, game manager players and connection states, LAN theater and
/// broadcast bookkeeping, achievements, ...; 319 functions of 19 members in the binary); these are
/// the templates they came from. They are the game's EASTL 1.05 vector_map (EASTL/vector_map.h) with
/// this EASTL's differences, from the PDB: the map_value_compare member is called mCompare,
/// insert(position, value) searches from the hint with the lower_bound algorithm instead of testing
/// the hint's neighbours, and there is no room for find_as between find() const and count() (PDB
/// lines 406 -> 427).

#ifndef PLASMA_EASTL_VECTOR_MAP_H
#define PLASMA_EASTL_VECTOR_MAP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eastl/internal/config.h"
#include "eastl/allocator.h"
#include "eastl/functional.h"
#include "eastl/vector.h"
#include "eastl/utility.h"
#include "eastl/algorithm.h"

/// PLASMA_EASTL_VECTOR_MAP_DEFAULT_NAME: the name of a vector_map's allocator when it is given none.
#ifndef PLASMA_EASTL_VECTOR_MAP_DEFAULT_NAME
    #define PLASMA_EASTL_VECTOR_MAP_DEFAULT_NAME "EASTL vector_map"
#endif

#ifndef PLASMA_EASTL_VECTOR_MAP_DEFAULT_ALLOCATOR
    #define PLASMA_EASTL_VECTOR_MAP_DEFAULT_ALLOCATOR allocator_type(PLASMA_EASTL_VECTOR_MAP_DEFAULT_NAME)
#endif

namespace plasma_eastl {

/// map_value_compare
///
/// Our adapter for the comparison function in the template parameters: vector_map stores
/// key/value pairs but is ordered by key, so its binary searches compare a key with a pair, a pair
/// with a key, or two pairs, by their keys.
///
template <typename Key, typename Value, typename Compare>
class map_value_compare : public binary_function<Value, Value, bool>
{
public:
    Compare c;

    // 0x83280218: map_value_compare<fixed_string<char,64,1>,pair<fixed_string<char,64,1>,Fesl::Attachment>,...> (and the other 23; empty)
    explicit map_value_compare(const Compare &x)
        : c(x) {}

public:
    // 0x83280248: map_value_compare<fixed_string<char,64,1>,pair<fixed_string<char,64,1>,Fesl::Attachment>,...> (and the other 23)
    bool operator()(const Value &a, const Value &b) const
        { return c(a.first, b.first); }

    // 0x832895E0: map_value_compare<fixed_string<char,64,1>,pair<fixed_string<char,64,1>,Fesl::Attachment>,...> (and the other 23)
    bool operator()(const Value &a, const Key &b) const
        { return c(a.first, b); }

    // 0x83285480: map_value_compare<fixed_string<char,64,1>,pair<fixed_string<char,64,1>,Fesl::Attachment>,...> (and the other 23)
    bool operator()(const Key &a, const Value &b) const
        { return c(a, b.first); }

    bool operator()(const Key &a, const Key &b) const
        { return c(a, b); }
};


/// vector_map
///
/// Implements a map via a random access container such as a vector. The elements are kept sorted
/// by key, so a lookup is a binary search; an insert or erase moves the elements after the
/// position. In exchange the storage is one contiguous block with no per-node overhead, which
/// makes iteration and lookup fast and cache-friendly. Inserts and erases invalidate iterators.
///
/// Note that with vector_map, value_type is pair<Key, T> and not pair<const Key, T> as with map:
/// the elements are moved around by assignment as the container changes.
///
template <typename Key, typename T, typename Compare = plasma_eastl::less<Key>, typename Allocator = plasma_eastl::allocator,
          typename RandomAccessContainer = plasma_eastl::vector<plasma_eastl::pair<Key, T>, Allocator> >
class vector_map : public RandomAccessContainer
{
public:
    typedef RandomAccessContainer                                          base_type;
    typedef vector_map<Key, T, Compare, Allocator, RandomAccessContainer>  this_type;
    typedef Allocator                                                      allocator_type;
    typedef Key                                                            key_type;
    typedef T                                                              mapped_type;
    typedef plasma_eastl::pair<Key, T>                                            value_type;
    typedef Compare                                                        key_compare;
    typedef map_value_compare<Key, value_type, Compare>                    value_compare;
    typedef value_type *                                                   pointer;
    typedef const value_type *                                             const_pointer;
    typedef value_type &                                                   reference;
    typedef const value_type &                                             const_reference;
    typedef typename base_type::size_type                                  size_type;
    typedef typename base_type::difference_type                            difference_type;
    typedef typename base_type::iterator                                   iterator;
    typedef typename base_type::const_iterator                             const_iterator;
    typedef typename base_type::reverse_iterator                           reverse_iterator;
    typedef typename base_type::const_reverse_iterator                     const_reverse_iterator;

protected:
    value_compare mCompare;

public:
    using base_type::begin;
    using base_type::end;
    using base_type::get_allocator;

    vector_map();
    explicit vector_map(const allocator_type &allocator);
    explicit vector_map(const key_compare &comp, const allocator_type &allocator = PLASMA_EASTL_VECTOR_MAP_DEFAULT_ALLOCATOR);
    vector_map(const this_type &x);

    template <typename InputIterator>
    vector_map(InputIterator first, InputIterator last);

    template <typename InputIterator>
    vector_map(InputIterator first, InputIterator last, const key_compare &compare);

    this_type &operator=(const this_type &x);

    void swap(this_type &x);

    key_compare   key_comp() const;
    value_compare value_comp() const;

    // Everything else (size, empty, clear, iterators, get_allocator, ...) is the container's.

    plasma_eastl::pair<iterator, bool> insert(const value_type &value);
    iterator                    insert(iterator position, const value_type &value);

    template <typename InputIterator>
    void insert(InputIterator first, InputIterator last);

    iterator  erase(iterator position);
    iterator  erase(iterator first, iterator last);
    size_type erase(const key_type &k);

    iterator       find(const key_type &k);
    const_iterator find(const key_type &k) const;

    size_type count(const key_type &k);

    iterator       lower_bound(const key_type &k);
    const_iterator lower_bound(const key_type &k) const;

    iterator       upper_bound(const key_type &k);
    const_iterator upper_bound(const key_type &k) const;

    plasma_eastl::pair<iterator, iterator>             equal_range(const key_type &k);
    plasma_eastl::pair<const_iterator, const_iterator> equal_range(const key_type &k) const;

    mapped_type &operator[](const key_type &k);

}; // vector_map


///////////////////////////////////////////////////////////////////////
// vector_map
///////////////////////////////////////////////////////////////////////

// 0x8327CE38: vector_map<fixed_string<char,64,1>,Fesl::Attachment,...> (and the other 23)
template <typename K, typename T, typename C, typename A, typename RAC>
inline vector_map<K, T, C, A, RAC>::vector_map()
    : base_type(), mCompare(C())
{
    // The container's constructor named the allocator after itself ("EASTL vector").
    get_allocator().set_name(PLASMA_EASTL_VECTOR_MAP_DEFAULT_NAME);
}

template <typename K, typename T, typename C, typename A, typename RAC>
inline vector_map<K, T, C, A, RAC>::vector_map(const allocator_type &allocator)
    : base_type(allocator), mCompare(C())
{
    // Empty
}

template <typename K, typename T, typename C, typename A, typename RAC>
inline vector_map<K, T, C, A, RAC>::vector_map(const key_compare &comp, const allocator_type &allocator)
    : base_type(allocator), mCompare(comp)
{
    // Empty
}

// 0x833590E8: vector_map<unsigned int,unsigned int,...>
template <typename K, typename T, typename C, typename A, typename RAC>
inline vector_map<K, T, C, A, RAC>::vector_map(const this_type &x)
    : base_type(x), mCompare(x.mCompare)
{
    // Empty
}

template <typename K, typename T, typename C, typename A, typename RAC>
template <typename InputIterator>
inline vector_map<K, T, C, A, RAC>::vector_map(InputIterator first, InputIterator last)
    : base_type(PLASMA_EASTL_VECTOR_MAP_DEFAULT_ALLOCATOR), mCompare(key_compare())
{
    insert(first, last);
}

template <typename K, typename T, typename C, typename A, typename RAC>
template <typename InputIterator>
inline vector_map<K, T, C, A, RAC>::vector_map(InputIterator first, InputIterator last, const key_compare &compare)
    : base_type(PLASMA_EASTL_VECTOR_MAP_DEFAULT_ALLOCATOR), mCompare(compare)
{
    insert(first, last);
}

// 0x832D0088: vector_map<char const *,char const *,less<basic_string<char,allocator> >,...> (and the other 3)
template <typename K, typename T, typename C, typename A, typename RAC>
inline typename vector_map<K, T, C, A, RAC>::this_type &
vector_map<K, T, C, A, RAC>::operator=(const this_type &x)
{
    base_type::operator=(x);
    mCompare = value_compare(x.mCompare); // (through a temporary copy, as the binary does)
    return *this;
}

template <typename K, typename T, typename C, typename A, typename RAC>
inline void vector_map<K, T, C, A, RAC>::swap(this_type &x)
{
    base_type::swap(x);
    plasma_eastl::swap(mCompare, x.mCompare);
}

// 0x83282480: vector_map<fixed_string<char,64,1>,pair<fixed_string<char,64,1>,bool>,...> (and the other 18)
template <typename K, typename T, typename C, typename A, typename RAC>
inline typename vector_map<K, T, C, A, RAC>::key_compare
vector_map<K, T, C, A, RAC>::key_comp() const
{
    return mCompare.c;
}

template <typename K, typename T, typename C, typename A, typename RAC>
inline typename vector_map<K, T, C, A, RAC>::value_compare
vector_map<K, T, C, A, RAC>::value_comp() const
{
    return mCompare;
}

// 0x8327CEC0: vector_map<fixed_string<char,64,1>,Fesl::Attachment,...> (and the other 6)
template <typename K, typename T, typename C, typename A, typename RAC>
inline plasma_eastl::pair<typename vector_map<K, T, C, A, RAC>::iterator, bool>
vector_map<K, T, C, A, RAC>::insert(const value_type &value)
{
    const iterator itLB(lower_bound(value.first));

    if ((itLB != end()) && !mCompare(value, *itLB)) // If the key is already present...
        return plasma_eastl::pair<iterator, bool>(itLB, false);
    return plasma_eastl::pair<iterator, bool>(base_type::insert(itLB, value), true);
}

// 0x832824B0: vector_map<fixed_string<char,64,1>,pair<fixed_string<char,64,1>,bool>,...> (and the other 18)
template <typename K, typename T, typename C, typename A, typename RAC>
typename vector_map<K, T, C, A, RAC>::iterator
vector_map<K, T, C, A, RAC>::insert(iterator position, const value_type &value)
{
    // The position is only a hint: the lower bound of value is searched for in the part of the
    // container on value's side of it, so a good hint shortens the search.
    iterator itLB;

    if ((position != end()) && mCompare(value.first, *position)) // If value belongs before position...
        itLB = plasma_eastl::lower_bound(begin(), position, value, mCompare);
    else
        itLB = plasma_eastl::lower_bound(position, end(), value, mCompare);

    if ((itLB == end()) || mCompare(value, *itLB)) // If the key is not present yet...
        itLB = base_type::insert(itLB, value);

    return itLB;
}

template <typename K, typename T, typename C, typename A, typename RAC>
template <typename InputIterator>
inline void vector_map<K, T, C, A, RAC>::insert(InputIterator first, InputIterator last)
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

// 0x8327CFB8: vector_map<fixed_string<char,64,1>,Fesl::Attachment,...> (and the other 14)
template <typename K, typename T, typename C, typename A, typename RAC>
inline typename vector_map<K, T, C, A, RAC>::iterator
vector_map<K, T, C, A, RAC>::erase(iterator position)
{
    // Note that we return iterator and not void. This allows for more efficient use of
    // the container and is consistent with the C++ language defect report #130 (DR 130)
    return base_type::erase(position);
}

template <typename K, typename T, typename C, typename A, typename RAC>
inline typename vector_map<K, T, C, A, RAC>::iterator
vector_map<K, T, C, A, RAC>::erase(iterator first, iterator last)
{
    return base_type::erase(first, last);
}

// 0x83345288: vector_map<int,Fesl::GameManagerQueuedPlayerImpl *,...> (and the other 3)
template <typename K, typename T, typename C, typename A, typename RAC>
inline typename vector_map<K, T, C, A, RAC>::size_type
vector_map<K, T, C, A, RAC>::erase(const key_type &k)
{
    const iterator it(find(k));

    if (it != end()) // If it exists...
    {
        erase(it);
        return 1;
    }
    return 0;
}

// 0x8327D080: vector_map<fixed_string<char,64,1>,Fesl::Attachment,...> (and the other 20)
template <typename K, typename T, typename C, typename A, typename RAC>
inline typename vector_map<K, T, C, A, RAC>::iterator
vector_map<K, T, C, A, RAC>::find(const key_type &k)
{
    const plasma_eastl::pair<iterator, iterator> pairIts(equal_range(k));
    if (pairIts.first != pairIts.second)
        return pairIts.first;
    return end();
}

// 0x8327CFF0: vector_map<fixed_string<char,64,1>,Fesl::Attachment,...> (and the other 14)
template <typename K, typename T, typename C, typename A, typename RAC>
inline typename vector_map<K, T, C, A, RAC>::const_iterator
vector_map<K, T, C, A, RAC>::find(const key_type &k) const
{
    const plasma_eastl::pair<const_iterator, const_iterator> pairIts(equal_range(k));
    if (pairIts.first != pairIts.second)
        return pairIts.first;
    return end();
}

template <typename K, typename T, typename C, typename A, typename RAC>
inline typename vector_map<K, T, C, A, RAC>::size_type
vector_map<K, T, C, A, RAC>::count(const key_type &k)
{
    const const_iterator it(find(k));
    return (it != end()) ? (size_type)1 : (size_type)0;
}

// 0x83281CD8: vector_map<fixed_string<char,64,1>,Fesl::Attachment,...> (and the other 23)
template <typename K, typename T, typename C, typename A, typename RAC>
inline typename vector_map<K, T, C, A, RAC>::iterator
vector_map<K, T, C, A, RAC>::lower_bound(const key_type &k)
{
    return plasma_eastl::lower_bound(begin(), end(), k, mCompare);
}

// 0x832864D0: vector_map<fixed_string<char,64,1>,Fesl::Attachment,...> (and the other 14)
template <typename K, typename T, typename C, typename A, typename RAC>
inline typename vector_map<K, T, C, A, RAC>::const_iterator
vector_map<K, T, C, A, RAC>::lower_bound(const key_type &k) const
{
    return plasma_eastl::lower_bound(begin(), end(), k, mCompare);
}

template <typename K, typename T, typename C, typename A, typename RAC>
inline typename vector_map<K, T, C, A, RAC>::iterator
vector_map<K, T, C, A, RAC>::upper_bound(const key_type &k)
{
    return plasma_eastl::upper_bound(begin(), end(), k, mCompare);
}

template <typename K, typename T, typename C, typename A, typename RAC>
inline typename vector_map<K, T, C, A, RAC>::const_iterator
vector_map<K, T, C, A, RAC>::upper_bound(const key_type &k) const
{
    return plasma_eastl::upper_bound(begin(), end(), k, mCompare);
}

// 0x83281E18: vector_map<fixed_string<char,64,1>,Fesl::Attachment,...> (and the other 20)
template <typename K, typename T, typename C, typename A, typename RAC>
inline plasma_eastl::pair<typename vector_map<K, T, C, A, RAC>::iterator, typename vector_map<K, T, C, A, RAC>::iterator>
vector_map<K, T, C, A, RAC>::equal_range(const key_type &k)
{
    // The resulting range will either be empty or have one element,
    // so instead of doing two searches (one for lower_bound and
    // one for upper_bound), we do just lower_bound and see if the
    // result is a range of size zero or one.
    const iterator itLower(lower_bound(k));

    if ((itLower == end()) || mCompare(k, *itLower)) // If at the end or if (k is < itLower)...
        return plasma_eastl::pair<iterator, iterator>(itLower, itLower);

    iterator itUpper(itLower);
    return plasma_eastl::pair<iterator, iterator>(itLower, ++itUpper);
}

// 0x83281D28: vector_map<fixed_string<char,64,1>,Fesl::Attachment,...> (and the other 14)
template <typename K, typename T, typename C, typename A, typename RAC>
inline plasma_eastl::pair<typename vector_map<K, T, C, A, RAC>::const_iterator, typename vector_map<K, T, C, A, RAC>::const_iterator>
vector_map<K, T, C, A, RAC>::equal_range(const key_type &k) const
{
    // The resulting range will either be empty or have one element,
    // so instead of doing two searches (one for lower_bound and
    // one for upper_bound), we do just lower_bound and see if the
    // result is a range of size zero or one.
    const const_iterator itLower(lower_bound(k));

    if ((itLower == end()) || mCompare(k, *itLower)) // If at the end or if (k is < itLower)...
        return plasma_eastl::pair<const_iterator, const_iterator>(itLower, itLower);

    const_iterator itUpper(itLower);
    return plasma_eastl::pair<const_iterator, const_iterator>(itLower, ++itUpper);
}

// 0x8327D710: vector_map<fixed_string<char,64,1>,pair<fixed_string<char,64,1>,bool>,...> (and the other 18)
template <typename K, typename T, typename C, typename A, typename RAC>
inline typename vector_map<K, T, C, A, RAC>::mapped_type &
vector_map<K, T, C, A, RAC>::operator[](const key_type &k)
{
    iterator itLB(lower_bound(k));

    // Here the comparison is a copy of the key comparison (key_comp), not mCompare.
    if ((itLB == end()) || key_comp()(k, (*itLB).first))
        itLB = insert(itLB, value_type(k, mapped_type()));
    return (*itLB).second;
}


///////////////////////////////////////////////////////////////////////
// global operators
///////////////////////////////////////////////////////////////////////

template <typename Key, typename T, typename Compare, typename Allocator, typename RandomAccessContainer>
inline bool operator==(const vector_map<Key, T, Compare, Allocator, RandomAccessContainer> &a,
                       const vector_map<Key, T, Compare, Allocator, RandomAccessContainer> &b)
{
    return (a.size() == b.size()) && plasma_eastl::equal(b.begin(), b.end(), a.begin());
}

template <typename Key, typename T, typename Compare, typename Allocator, typename RandomAccessContainer>
inline bool operator<(const vector_map<Key, T, Compare, Allocator, RandomAccessContainer> &a,
                      const vector_map<Key, T, Compare, Allocator, RandomAccessContainer> &b)
{
    return plasma_eastl::lexicographical_compare(a.begin(), a.end(), b.begin(), b.end(), a.value_comp());
}

template <typename Key, typename T, typename Compare, typename Allocator, typename RandomAccessContainer>
inline bool operator!=(const vector_map<Key, T, Compare, Allocator, RandomAccessContainer> &a,
                       const vector_map<Key, T, Compare, Allocator, RandomAccessContainer> &b)
{
    return !(a == b);
}

template <typename Key, typename T, typename Compare, typename Allocator, typename RandomAccessContainer>
inline bool operator>(const vector_map<Key, T, Compare, Allocator, RandomAccessContainer> &a,
                      const vector_map<Key, T, Compare, Allocator, RandomAccessContainer> &b)
{
    return b < a;
}

template <typename Key, typename T, typename Compare, typename Allocator, typename RandomAccessContainer>
inline bool operator<=(const vector_map<Key, T, Compare, Allocator, RandomAccessContainer> &a,
                       const vector_map<Key, T, Compare, Allocator, RandomAccessContainer> &b)
{
    return !(b < a);
}

template <typename Key, typename T, typename Compare, typename Allocator, typename RandomAccessContainer>
inline bool operator>=(const vector_map<Key, T, Compare, Allocator, RandomAccessContainer> &a,
                       const vector_map<Key, T, Compare, Allocator, RandomAccessContainer> &b)
{
    return !(a < b);
}

template <typename Key, typename T, typename Compare, typename Allocator, typename RandomAccessContainer>
inline void swap(vector_map<Key, T, Compare, Allocator, RandomAccessContainer> &a,
                 vector_map<Key, T, Compare, Allocator, RandomAccessContainer> &b)
{
    a.swap(b);
}

} // namespace plasma_eastl

#endif // PLASMA_EASTL_VECTOR_MAP_H
