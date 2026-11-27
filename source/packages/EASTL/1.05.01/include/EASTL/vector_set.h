// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EASTL vector_set: a set (unique keys) kept as a sorted random access container (by default an
/// eastl::vector) and searched by binary search.
///
/// The generated file had one explicit specialization per instantiation (one class, the Pathogen
/// mesh cell set vector_set<Pathogen::tMeshCell, less, allocator, fixed_vector<..., 512, false> >;
/// 3 functions in the binary); this is the EASTL 1.05 template it came from. That version differs
/// from the later EASTL reference as vector_map.h does: the comparison is the protected member
/// mCompare (the container is the only base), key_comp and value_comp return copies, count is not
/// const, and there are no C++11 or reverse_iterator erase members (PDB member list).

#ifndef EASTL_VECTOR_SET_H
#define EASTL_VECTOR_SET_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/internal/config.h"
#include "EASTL/allocator.h"
#include "EASTL/functional.h"
#include "EASTL/vector.h"
#include "EASTL/utility.h"
#include "EASTL/algorithm.h"

/// EASTL_VECTOR_SET_DEFAULT_NAME: the name of a vector_set's allocator when it is given none.
#ifndef EASTL_VECTOR_SET_DEFAULT_NAME
    #define EASTL_VECTOR_SET_DEFAULT_NAME EASTL_DEFAULT_NAME_PREFIX " vector_set"  // "EASTL vector_set"
#endif

#ifndef EASTL_VECTOR_SET_DEFAULT_ALLOCATOR
    #define EASTL_VECTOR_SET_DEFAULT_ALLOCATOR allocator_type(EASTL_VECTOR_SET_DEFAULT_NAME)
#endif

namespace eastl {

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
template <typename Key, typename Compare = eastl::less<Key>, typename Allocator = EASTLAllocatorType,
          typename RandomAccessContainer = eastl::vector<Key, Allocator> >
class vector_set : public RandomAccessContainer
{
public:
    typedef RandomAccessContainer                                 base_type;
    typedef vector_set<Key, Compare, Allocator, RandomAccessContainer> this_type;
    typedef Allocator                                             allocator_type;
    typedef Key                                                   key_type;
    typedef Key                                                   value_type;
    typedef Compare                                               key_compare;
    typedef Compare                                               value_compare;
    typedef value_type *                                          pointer;
    typedef const value_type *                                    const_pointer;
    typedef value_type &                                          reference;
    typedef const value_type &                                    const_reference;
    typedef typename base_type::size_type                         size_type;
    typedef typename base_type::difference_type                   difference_type;
    typedef typename base_type::iterator                          iterator;
    typedef typename base_type::const_iterator                    const_iterator;
    typedef typename base_type::reverse_iterator                  reverse_iterator;
    typedef typename base_type::const_reverse_iterator            const_reverse_iterator;

protected:
    value_compare mCompare;

public:
    using base_type::begin;
    using base_type::end;
    using base_type::get_allocator;

    vector_set();
    explicit vector_set(const allocator_type &allocator);
    explicit vector_set(const key_compare &comp, const allocator_type &allocator = EASTL_VECTOR_SET_DEFAULT_ALLOCATOR);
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

    eastl::pair<iterator, bool> insert(const value_type &value);
    iterator                    insert(iterator position, const value_type &value);

    template <typename InputIterator>
    void insert(InputIterator first, InputIterator last);

    iterator  erase(iterator position);
    iterator  erase(iterator first, iterator last);
    size_type erase(const key_type &k);

    // (As in vector_map.h, the PDB's line numbers leave room before lower_bound for members this
    // file does not have, presumably find_as(u, predicate) and its const version as in later
    // EASTL versions; their 1.05 form is not known, so they are not restored.)
    iterator       find(const key_type &k);
    const_iterator find(const key_type &k) const;

    size_type count(const key_type &k);

    iterator       lower_bound(const key_type &k);
    const_iterator lower_bound(const key_type &k) const;

    iterator       upper_bound(const key_type &k);
    const_iterator upper_bound(const key_type &k) const;

    eastl::pair<iterator, iterator>             equal_range(const key_type &k);
    eastl::pair<const_iterator, const_iterator> equal_range(const key_type &k) const;

}; // vector_set


///////////////////////////////////////////////////////////////////////
// vector_set
///////////////////////////////////////////////////////////////////////

// 0x82BC0178: vector_set<Pathogen::tMeshCell,less<Pathogen::tMeshCell>,allocator,fixed_vector<Pathogen::tMeshCell,512,0,allocator> >
template <typename K, typename C, typename A, typename RAC>
inline vector_set<K, C, A, RAC>::vector_set()
    : base_type(), mCompare(C())
{
    // The container's constructor named the allocator after itself ("EASTL vector"); a fixed_vector
    // without overflow has no name to set.
    get_allocator().set_name(EASTL_VECTOR_SET_DEFAULT_NAME);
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
    : base_type(EASTL_VECTOR_SET_DEFAULT_ALLOCATOR), mCompare(key_compare())
{
    insert(first, last);
}

template <typename K, typename C, typename A, typename RAC>
template <typename InputIterator>
inline vector_set<K, C, A, RAC>::vector_set(InputIterator first, InputIterator last, const key_compare &compare)
    : base_type(EASTL_VECTOR_SET_DEFAULT_ALLOCATOR), mCompare(compare)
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
    eastl::swap(mCompare, x.mCompare);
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

// 0x82BDBBD0: vector_set<Pathogen::tMeshCell,less<Pathogen::tMeshCell>,allocator,fixed_vector<Pathogen::tMeshCell,512,0,allocator> >
template <typename K, typename C, typename A, typename RAC>
inline eastl::pair<typename vector_set<K, C, A, RAC>::iterator, bool>
vector_set<K, C, A, RAC>::insert(const value_type &value)
{
    const iterator itLB(lower_bound(value));

    if ((itLB != end()) && !mCompare(value, *itLB)) // If the value is already present...
        return eastl::pair<iterator, bool>(itLB, false);
    return eastl::pair<iterator, bool>(base_type::insert(itLB, value), true);
}

template <typename K, typename C, typename A, typename RAC>
typename vector_set<K, C, A, RAC>::iterator
vector_set<K, C, A, RAC>::insert(iterator position, const value_type &value)
{
    // We assume that the user knows what he is doing and has supplied us with
    // a position that is right where value should be inserted (put in front of).
    // We do a test to see if the position is correct. If so then we insert,
    // if not then we ignore the input position.

    if ((position == end()) || mCompare(value, *position)) // If the element at position is greater than value...
    {
        if ((position == begin()) || mCompare(*(position - 1), value)) // If the element before position is less than value...
            return base_type::insert(position, value);
    }

    // In this case we either have an incorrect position or value is already present.
    // We fall back to the regular insert function. An optimization would be to detect
    // that the element is already present, but that's only useful if the user supplied
    // a good position but a present element.
    const eastl::pair<iterator, bool> result = insert(value);

    return result.first;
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

template <typename K, typename C, typename A, typename RAC>
inline typename vector_set<K, C, A, RAC>::iterator
vector_set<K, C, A, RAC>::find(const key_type &k)
{
    const eastl::pair<iterator, iterator> pairIts(equal_range(k));
    return (pairIts.first != pairIts.second) ? pairIts.first : end();
}

template <typename K, typename C, typename A, typename RAC>
inline typename vector_set<K, C, A, RAC>::const_iterator
vector_set<K, C, A, RAC>::find(const key_type &k) const
{
    const eastl::pair<const_iterator, const_iterator> pairIts(equal_range(k));
    return (pairIts.first != pairIts.second) ? pairIts.first : end();
}

template <typename K, typename C, typename A, typename RAC>
inline typename vector_set<K, C, A, RAC>::size_type
vector_set<K, C, A, RAC>::count(const key_type &k)
{
    const const_iterator it(find(k));
    return (it != end()) ? (size_type)1 : (size_type)0;
}

// 0x82BBB3D8: vector_set<Pathogen::tMeshCell,less<Pathogen::tMeshCell>,allocator,fixed_vector<Pathogen::tMeshCell,512,0,allocator> >
template <typename K, typename C, typename A, typename RAC>
inline typename vector_set<K, C, A, RAC>::iterator
vector_set<K, C, A, RAC>::lower_bound(const key_type &k)
{
    return eastl::lower_bound(begin(), end(), k, mCompare);
}

template <typename K, typename C, typename A, typename RAC>
inline typename vector_set<K, C, A, RAC>::const_iterator
vector_set<K, C, A, RAC>::lower_bound(const key_type &k) const
{
    return eastl::lower_bound(begin(), end(), k, mCompare);
}

template <typename K, typename C, typename A, typename RAC>
inline typename vector_set<K, C, A, RAC>::iterator
vector_set<K, C, A, RAC>::upper_bound(const key_type &k)
{
    return eastl::upper_bound(begin(), end(), k, mCompare);
}

template <typename K, typename C, typename A, typename RAC>
inline typename vector_set<K, C, A, RAC>::const_iterator
vector_set<K, C, A, RAC>::upper_bound(const key_type &k) const
{
    return eastl::upper_bound(begin(), end(), k, mCompare);
}

template <typename K, typename C, typename A, typename RAC>
inline eastl::pair<typename vector_set<K, C, A, RAC>::iterator, typename vector_set<K, C, A, RAC>::iterator>
vector_set<K, C, A, RAC>::equal_range(const key_type &k)
{
    // The resulting range will either be empty or have one element,
    // so instead of doing two searches (one for lower_bound and
    // one for upper_bound), we do just lower_bound and see if the
    // result is a range of size zero or one.
    const iterator itLower(lower_bound(k));

    if ((itLower == end()) || mCompare(k, *itLower)) // If at the end or if (k is < itLower)...
        return eastl::pair<iterator, iterator>(itLower, itLower);

    iterator itUpper(itLower);
    return eastl::pair<iterator, iterator>(itLower, ++itUpper);
}

template <typename K, typename C, typename A, typename RAC>
inline eastl::pair<typename vector_set<K, C, A, RAC>::const_iterator, typename vector_set<K, C, A, RAC>::const_iterator>
vector_set<K, C, A, RAC>::equal_range(const key_type &k) const
{
    // The resulting range will either be empty or have one element,
    // so instead of doing two searches (one for lower_bound and
    // one for upper_bound), we do just lower_bound and see if the
    // result is a range of size zero or one.
    const const_iterator itLower(lower_bound(k));

    if ((itLower == end()) || mCompare(k, *itLower)) // If at the end or if (k is < itLower)...
        return eastl::pair<const_iterator, const_iterator>(itLower, itLower);

    const_iterator itUpper(itLower);
    return eastl::pair<const_iterator, const_iterator>(itLower, ++itUpper);
}


///////////////////////////////////////////////////////////////////////
// global operators
///////////////////////////////////////////////////////////////////////

template <typename Key, typename Compare, typename Allocator, typename RandomAccessContainer>
inline bool operator==(const vector_set<Key, Compare, Allocator, RandomAccessContainer> &a,
                       const vector_set<Key, Compare, Allocator, RandomAccessContainer> &b)
{
    return (a.size() == b.size()) && eastl::equal(b.begin(), b.end(), a.begin());
}

template <typename Key, typename Compare, typename Allocator, typename RandomAccessContainer>
inline bool operator<(const vector_set<Key, Compare, Allocator, RandomAccessContainer> &a,
                      const vector_set<Key, Compare, Allocator, RandomAccessContainer> &b)
{
    return eastl::lexicographical_compare(a.begin(), a.end(), b.begin(), b.end(), a.value_comp());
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

} // namespace eastl

#endif // EASTL_VECTOR_SET_H
