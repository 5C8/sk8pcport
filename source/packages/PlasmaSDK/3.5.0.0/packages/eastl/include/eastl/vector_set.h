// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PlasmaSDK's EASTL (namespace plasma_eastl): vector_set, a set (unique keys) kept as a sorted random
/// access container (by default a plasma_eastl::vector) and searched by binary search.
///
/// The generated file had one explicit specialization per instantiation (one class, the value sets of
/// the game browser's PlayNow filters: vector_set<char const *, Fesl::CaseSensitiveString_less,
/// allocator, vector<char const *, allocator> >; 9 functions in the binary); this is the template it
/// came from. It is the game's EASTL 1.05 vector_set (EASTL/vector_set.h) in the form of this EASTL's
/// vector_map.h, whose PDB line layout it shares (constructor -> insert -> erase -> find -> lower_bound
/// 84, 51, 33 and 33 lines apart in both): find returns through if/return, insert(position, value)
/// searches from the hint with the lower_bound algorithm, and there is no find_as.

#ifndef PLASMA_EASTL_VECTOR_SET_H
#define PLASMA_EASTL_VECTOR_SET_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eastl/internal/config.h"
#include "eastl/allocator.h"
#include "eastl/functional.h"
#include "eastl/vector.h"
#include "eastl/utility.h"
#include "eastl/algorithm.h"

/// PLASMA_EASTL_VECTOR_SET_DEFAULT_NAME: the name of a vector_set's allocator when it is given none.
#ifndef PLASMA_EASTL_VECTOR_SET_DEFAULT_NAME
    #define PLASMA_EASTL_VECTOR_SET_DEFAULT_NAME "EASTL vector_set"
#endif

#ifndef PLASMA_EASTL_VECTOR_SET_DEFAULT_ALLOCATOR
    #define PLASMA_EASTL_VECTOR_SET_DEFAULT_ALLOCATOR allocator_type(PLASMA_EASTL_VECTOR_SET_DEFAULT_NAME)
#endif

namespace plasma_eastl {

/// vector_set
///
/// Implements a set via a random access container such as a vector. This container is also known
/// as a sorted_vector. The elements are kept sorted, so a lookup is a binary search; an insert or
/// erase moves the elements after the position. In exchange the storage is one contiguous block
/// with no per-node overhead, which makes iteration and lookup fast and cache-friendly.
///
/// Note that with vector_set, vector_multiset, vector_map, vector_multimap the modification of
/// the container potentially invalidates all existing iterators into the container, unlike what
/// happens with conventional sets and maps.
///
template <typename Key, typename Compare = plasma_eastl::less<Key>, typename Allocator = plasma_eastl::allocator,
          typename RandomAccessContainer = plasma_eastl::vector<Key, Allocator> >
class vector_set : public RandomAccessContainer
{
public:
    typedef RandomAccessContainer                                      base_type;
    typedef vector_set<Key, Compare, Allocator, RandomAccessContainer> this_type;
    typedef Allocator                                                  allocator_type;
    typedef Key                                                        key_type;
    typedef Key                                                        value_type;
    typedef Compare                                                    key_compare;
    typedef Compare                                                    value_compare;
    typedef value_type *                                               pointer;
    typedef const value_type *                                         const_pointer;
    typedef value_type &                                               reference;
    typedef const value_type &                                         const_reference;
    typedef typename base_type::size_type                              size_type;
    typedef typename base_type::difference_type                        difference_type;
    typedef typename base_type::iterator                               iterator;
    typedef typename base_type::const_iterator                         const_iterator;
    typedef typename base_type::reverse_iterator                       reverse_iterator;
    typedef typename base_type::const_reverse_iterator                 const_reverse_iterator;

protected:
    value_compare mCompare;

public:
    using base_type::begin;
    using base_type::end;
    using base_type::get_allocator;

    vector_set();
    explicit vector_set(const allocator_type &allocator);
    explicit vector_set(const key_compare &comp, const allocator_type &allocator = PLASMA_EASTL_VECTOR_SET_DEFAULT_ALLOCATOR);
    vector_set(const this_type &x);

    template <typename InputIterator>
    vector_set(InputIterator first, InputIterator last);

    template <typename InputIterator>
    vector_set(InputIterator first, InputIterator last, const key_compare &compare);

    this_type &operator=(const this_type &x);

    void swap(this_type &x);

    key_compare   key_comp() const;
    value_compare value_comp() const;

    // Everything else (size, empty, clear, iterators, get_allocator, ...) is the container's.

    plasma_eastl::pair<iterator, bool> insert(const value_type &value);
    iterator                           insert(iterator position, const value_type &value);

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

}; // vector_set


///////////////////////////////////////////////////////////////////////
// vector_set
///////////////////////////////////////////////////////////////////////

// 0x832D24C8: vector_set<char const *,Fesl::CaseSensitiveString_less,allocator,vector<char const *,allocator> >
template <typename K, typename C, typename A, typename RAC>
inline vector_set<K, C, A, RAC>::vector_set()
    : base_type(), mCompare(C())
{
    // The container's constructor named the allocator after itself ("EASTL vector").
    get_allocator().set_name(PLASMA_EASTL_VECTOR_SET_DEFAULT_NAME);
}

template <typename K, typename C, typename A, typename RAC>
inline vector_set<K, C, A, RAC>::vector_set(const allocator_type &allocator)
    : base_type(allocator), mCompare(C())
{
    // Empty
}

template <typename K, typename C, typename A, typename RAC>
inline vector_set<K, C, A, RAC>::vector_set(const key_compare &comp, const allocator_type &allocator)
    : base_type(allocator), mCompare(comp)
{
    // Empty
}

template <typename K, typename C, typename A, typename RAC>
inline vector_set<K, C, A, RAC>::vector_set(const this_type &x)
    : base_type(x), mCompare(x.mCompare)
{
    // Empty
}

template <typename K, typename C, typename A, typename RAC>
template <typename InputIterator>
inline vector_set<K, C, A, RAC>::vector_set(InputIterator first, InputIterator last)
    : base_type(PLASMA_EASTL_VECTOR_SET_DEFAULT_ALLOCATOR), mCompare(key_compare())
{
    insert(first, last);
}

template <typename K, typename C, typename A, typename RAC>
template <typename InputIterator>
inline vector_set<K, C, A, RAC>::vector_set(InputIterator first, InputIterator last, const key_compare &compare)
    : base_type(PLASMA_EASTL_VECTOR_SET_DEFAULT_ALLOCATOR), mCompare(compare)
{
    insert(first, last);
}

template <typename K, typename C, typename A, typename RAC>
inline typename vector_set<K, C, A, RAC>::this_type &
vector_set<K, C, A, RAC>::operator=(const this_type &x)
{
    base_type::operator=(x);
    mCompare = x.mCompare;
    return *this;
}

template <typename K, typename C, typename A, typename RAC>
inline void vector_set<K, C, A, RAC>::swap(this_type &x)
{
    base_type::swap(x);
    plasma_eastl::swap(mCompare, x.mCompare);
}

template <typename K, typename C, typename A, typename RAC>
inline typename vector_set<K, C, A, RAC>::key_compare
vector_set<K, C, A, RAC>::key_comp() const
{
    return mCompare;
}

template <typename K, typename C, typename A, typename RAC>
inline typename vector_set<K, C, A, RAC>::value_compare
vector_set<K, C, A, RAC>::value_comp() const
{
    return mCompare;
}

// 0x832D2558: vector_set<char const *,Fesl::CaseSensitiveString_less,allocator,vector<char const *,allocator> >
template <typename K, typename C, typename A, typename RAC>
inline plasma_eastl::pair<typename vector_set<K, C, A, RAC>::iterator, bool>
vector_set<K, C, A, RAC>::insert(const value_type &value)
{
    const iterator itLB(lower_bound(value));

    if ((itLB != end()) && !mCompare(value, *itLB)) // If the value is already present...
        return plasma_eastl::pair<iterator, bool>(itLB, false);
    return plasma_eastl::pair<iterator, bool>(base_type::insert(itLB, value), true);
}

// Not in the binary: the form of vector_map's insert(position, value), which the binary has and whose
// PDB lines match this file's.
template <typename K, typename C, typename A, typename RAC>
typename vector_set<K, C, A, RAC>::iterator
vector_set<K, C, A, RAC>::insert(iterator position, const value_type &value)
{
    // The position is only a hint: the lower bound of value is searched for in the part of the
    // container on value's side of it, so a good hint shortens the search.
    iterator itLB;

    if ((position != end()) && mCompare(value, *position)) // If value belongs before position...
        itLB = plasma_eastl::lower_bound(begin(), position, value, mCompare);
    else
        itLB = plasma_eastl::lower_bound(position, end(), value, mCompare);

    if ((itLB == end()) || mCompare(value, *itLB)) // If the value is not present yet...
        itLB = base_type::insert(itLB, value);

    return itLB;
}

template <typename K, typename C, typename A, typename RAC>
template <typename InputIterator>
inline void vector_set<K, C, A, RAC>::insert(InputIterator first, InputIterator last)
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

// 0x832D26A8: vector_set<char const *,Fesl::CaseSensitiveString_less,allocator,vector<char const *,allocator> >
template <typename K, typename C, typename A, typename RAC>
inline typename vector_set<K, C, A, RAC>::iterator
vector_set<K, C, A, RAC>::erase(iterator position)
{
    // Note that we return iterator and not void. This allows for more efficient use of
    // the container and is consistent with the C++ language defect report #130 (DR 130)
    return base_type::erase(position);
}

template <typename K, typename C, typename A, typename RAC>
inline typename vector_set<K, C, A, RAC>::iterator
vector_set<K, C, A, RAC>::erase(iterator first, iterator last)
{
    return base_type::erase(first, last);
}

template <typename K, typename C, typename A, typename RAC>
inline typename vector_set<K, C, A, RAC>::size_type
vector_set<K, C, A, RAC>::erase(const key_type &k)
{
    const iterator it(find(k));

    if (it != end()) // If it exists...
    {
        erase(it);
        return 1;
    }
    return 0;
}

// 0x832D2770: vector_set<char const *,Fesl::CaseSensitiveString_less,allocator,vector<char const *,allocator> >
template <typename K, typename C, typename A, typename RAC>
inline typename vector_set<K, C, A, RAC>::iterator
vector_set<K, C, A, RAC>::find(const key_type &k)
{
    const plasma_eastl::pair<iterator, iterator> pairIts(equal_range(k));
    if (pairIts.first != pairIts.second)
        return pairIts.first;
    return end();
}

// 0x832D26E0: vector_set<char const *,Fesl::CaseSensitiveString_less,allocator,vector<char const *,allocator> >
template <typename K, typename C, typename A, typename RAC>
inline typename vector_set<K, C, A, RAC>::const_iterator
vector_set<K, C, A, RAC>::find(const key_type &k) const
{
    const plasma_eastl::pair<const_iterator, const_iterator> pairIts(equal_range(k));
    if (pairIts.first != pairIts.second)
        return pairIts.first;
    return end();
}

template <typename K, typename C, typename A, typename RAC>
inline typename vector_set<K, C, A, RAC>::size_type
vector_set<K, C, A, RAC>::count(const key_type &k)
{
    const const_iterator it(find(k));
    return (it != end()) ? (size_type)1 : (size_type)0;
}

// 0x832D6FB8: vector_set<char const *,Fesl::CaseSensitiveString_less,allocator,vector<char const *,allocator> >
template <typename K, typename C, typename A, typename RAC>
inline typename vector_set<K, C, A, RAC>::iterator
vector_set<K, C, A, RAC>::lower_bound(const key_type &k)
{
    return plasma_eastl::lower_bound(begin(), end(), k, mCompare);
}

// 0x832DB4B8: vector_set<char const *,Fesl::CaseSensitiveString_less,allocator,vector<char const *,allocator> >
template <typename K, typename C, typename A, typename RAC>
inline typename vector_set<K, C, A, RAC>::const_iterator
vector_set<K, C, A, RAC>::lower_bound(const key_type &k) const
{
    return plasma_eastl::lower_bound(begin(), end(), k, mCompare);
}

template <typename K, typename C, typename A, typename RAC>
inline typename vector_set<K, C, A, RAC>::iterator
vector_set<K, C, A, RAC>::upper_bound(const key_type &k)
{
    return plasma_eastl::upper_bound(begin(), end(), k, mCompare);
}

template <typename K, typename C, typename A, typename RAC>
inline typename vector_set<K, C, A, RAC>::const_iterator
vector_set<K, C, A, RAC>::upper_bound(const key_type &k) const
{
    return plasma_eastl::upper_bound(begin(), end(), k, mCompare);
}

// 0x832D7100: vector_set<char const *,Fesl::CaseSensitiveString_less,allocator,vector<char const *,allocator> >
template <typename K, typename C, typename A, typename RAC>
inline plasma_eastl::pair<typename vector_set<K, C, A, RAC>::iterator, typename vector_set<K, C, A, RAC>::iterator>
vector_set<K, C, A, RAC>::equal_range(const key_type &k)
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

// 0x832D7008: vector_set<char const *,Fesl::CaseSensitiveString_less,allocator,vector<char const *,allocator> >
template <typename K, typename C, typename A, typename RAC>
inline plasma_eastl::pair<typename vector_set<K, C, A, RAC>::const_iterator, typename vector_set<K, C, A, RAC>::const_iterator>
vector_set<K, C, A, RAC>::equal_range(const key_type &k) const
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


///////////////////////////////////////////////////////////////////////
// global operators
///////////////////////////////////////////////////////////////////////

template <typename Key, typename Compare, typename Allocator, typename RandomAccessContainer>
inline bool operator==(const vector_set<Key, Compare, Allocator, RandomAccessContainer> &a,
                       const vector_set<Key, Compare, Allocator, RandomAccessContainer> &b)
{
    return (a.size() == b.size()) && plasma_eastl::equal(b.begin(), b.end(), a.begin());
}

template <typename Key, typename Compare, typename Allocator, typename RandomAccessContainer>
inline bool operator<(const vector_set<Key, Compare, Allocator, RandomAccessContainer> &a,
                      const vector_set<Key, Compare, Allocator, RandomAccessContainer> &b)
{
    return plasma_eastl::lexicographical_compare(a.begin(), a.end(), b.begin(), b.end(), a.value_comp());
}

template <typename Key, typename Compare, typename Allocator, typename RandomAccessContainer>
inline bool operator!=(const vector_set<Key, Compare, Allocator, RandomAccessContainer> &a,
                       const vector_set<Key, Compare, Allocator, RandomAccessContainer> &b)
{
    return !(a == b);
}

template <typename Key, typename Compare, typename Allocator, typename RandomAccessContainer>
inline bool operator>(const vector_set<Key, Compare, Allocator, RandomAccessContainer> &a,
                      const vector_set<Key, Compare, Allocator, RandomAccessContainer> &b)
{
    return b < a;
}

template <typename Key, typename Compare, typename Allocator, typename RandomAccessContainer>
inline bool operator<=(const vector_set<Key, Compare, Allocator, RandomAccessContainer> &a,
                       const vector_set<Key, Compare, Allocator, RandomAccessContainer> &b)
{
    return !(b < a);
}

template <typename Key, typename Compare, typename Allocator, typename RandomAccessContainer>
inline bool operator>=(const vector_set<Key, Compare, Allocator, RandomAccessContainer> &a,
                       const vector_set<Key, Compare, Allocator, RandomAccessContainer> &b)
{
    return !(a < b);
}

template <typename Key, typename Compare, typename Allocator, typename RandomAccessContainer>
inline void swap(vector_set<Key, Compare, Allocator, RandomAccessContainer> &a,
                 vector_set<Key, Compare, Allocator, RandomAccessContainer> &b)
{
    a.swap(b);
}

} // namespace plasma_eastl

#endif // PLASMA_EASTL_VECTOR_SET_H
