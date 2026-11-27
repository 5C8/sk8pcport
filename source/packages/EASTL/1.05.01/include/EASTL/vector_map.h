// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EASTL vector_map: a map (unique keys, each mapped to one value) kept as a sorted random access
/// container of key/value pairs (by default an eastl::vector) and searched by binary search.
///
/// The generated file had one explicit specialization per instantiation (4 vector_map and 4
/// map_value_compare classes; 56 functions of 17 members in the binary: the animation database
/// (Util::FastString<36> -> Anim::DataHeaderSt *), the anim command system manager and the
/// playback data tables (keyed by (FastString<36>, int) pairs), and the ROPA effect table
/// (unsigned __int64 -> ROPA::Effect *)); these are the EASTL 1.05 templates they came from. That
/// version differs from the later EASTL reference: map_value_compare is a binary_function that
/// holds the key comparison as its member c, vector_map holds the map_value_compare as the
/// protected member mValueCompare (its only base is the container), key_comp and value_comp return
/// copies, count is not const, and there are no C++11, reverse_iterator erase, predicate
/// equal_range or at_key members (PDB member lists and line numbers).

#ifndef EASTL_VECTOR_MAP_H
#define EASTL_VECTOR_MAP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/internal/config.h"
#include "EASTL/allocator.h"
#include "EASTL/functional.h"
#include "EASTL/vector.h"
#include "EASTL/utility.h"
#include "EASTL/algorithm.h"

/// EASTL_VECTOR_MAP_DEFAULT_NAME: the name of a vector_map's allocator when it is given none.
#ifndef EASTL_VECTOR_MAP_DEFAULT_NAME
    #define EASTL_VECTOR_MAP_DEFAULT_NAME EASTL_DEFAULT_NAME_PREFIX " vector_map"  // "EASTL vector_map"
#endif

#ifndef EASTL_VECTOR_MAP_DEFAULT_ALLOCATOR
    #define EASTL_VECTOR_MAP_DEFAULT_ALLOCATOR allocator_type(EASTL_VECTOR_MAP_DEFAULT_NAME)
#endif

namespace eastl {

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

    // 0x82841498: map_value_compare<Util::FastString<36>,pair<Util::FastString<36>,Anim::DataHeaderSt *>,...> (and the other 3; empty)
    explicit map_value_compare(const Compare &x)
        : c(x) {}

public:
    // 0x82858460: map_value_compare<pair<Util::FastString<36>,int>,pair<pair<Util::FastString<36>,int>,pair<pair<AnimCmdSys::AnimCommandSystem *,Anim::AnimCmd::FetchSys *>,Anim::HierarchyData const *> >,...> (and the other 3)
    bool operator()(const Value &a, const Value &b) const
        { return c(a.first, b.first); }

    // 0x828588A0: map_value_compare<pair<Util::FastString<36>,int>,pair<pair<Util::FastString<36>,int>,pair<pair<AnimCmdSys::AnimCommandSystem *,Anim::AnimCmd::FetchSys *>,Anim::HierarchyData const *> >,...> (and the other 3)
    bool operator()(const Value &a, const Key &b) const
        { return c(a.first, b); }

    // 0x82858470: map_value_compare<pair<Util::FastString<36>,int>,pair<pair<Util::FastString<36>,int>,pair<pair<AnimCmdSys::AnimCommandSystem *,Anim::AnimCmd::FetchSys *>,Anim::HierarchyData const *> >,...> (and the other 3)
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
template <typename Key, typename T, typename Compare = eastl::less<Key>, typename Allocator = EASTLAllocatorType,
          typename RandomAccessContainer = eastl::vector<eastl::pair<Key, T>, Allocator> >
class vector_map : public RandomAccessContainer
{
public:
    typedef RandomAccessContainer                                          base_type;
    typedef vector_map<Key, T, Compare, Allocator, RandomAccessContainer>  this_type;
    typedef Allocator                                                      allocator_type;
    typedef Key                                                            key_type;
    typedef T                                                              mapped_type;
    typedef eastl::pair<Key, T>                                            value_type;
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
    value_compare mValueCompare;

public:
    using base_type::begin;
    using base_type::end;
    using base_type::get_allocator;

    vector_map();
    explicit vector_map(const allocator_type &allocator);
    explicit vector_map(const key_compare &comp, const allocator_type &allocator = EASTL_VECTOR_MAP_DEFAULT_ALLOCATOR);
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

    eastl::pair<iterator, bool> insert(const value_type &value);
    iterator                    insert(iterator position, const value_type &value);

    template <typename InputIterator>
    void insert(InputIterator first, InputIterator last);

    iterator  erase(iterator position);
    iterator  erase(iterator first, iterator last);
    size_type erase(const key_type &k);

    // (The PDB's line numbers leave room between find() const and count() for two more members,
    // which later EASTL versions have there as find_as(u, predicate) and its const version. Their
    // 1.05 form is not known (the predicate equal_range the later ones call did not exist), so
    // they are not restored.)
    iterator       find(const key_type &k);
    const_iterator find(const key_type &k) const;

    size_type count(const key_type &k);

    iterator       lower_bound(const key_type &k);
    const_iterator lower_bound(const key_type &k) const;

    iterator       upper_bound(const key_type &k);
    const_iterator upper_bound(const key_type &k) const;

    eastl::pair<iterator, iterator>             equal_range(const key_type &k);
    eastl::pair<const_iterator, const_iterator> equal_range(const key_type &k) const;

    mapped_type &operator[](const key_type &k);

}; // vector_map


///////////////////////////////////////////////////////////////////////
// vector_map
///////////////////////////////////////////////////////////////////////

// 0x8284E830: vector_map<Util::FastString<36>,Anim::DataHeaderSt *,...> (and the other 3)
template <typename K, typename T, typename C, typename A, typename RAC>
inline vector_map<K, T, C, A, RAC>::vector_map()
    : base_type(), mValueCompare(C())
{
    // The container's constructor named the allocator after itself ("EASTL vector").
    get_allocator().set_name(EASTL_VECTOR_MAP_DEFAULT_NAME);
}

template <typename K, typename T, typename C, typename A, typename RAC>
inline vector_map<K, T, C, A, RAC>::vector_map(const allocator_type &allocator)
    : base_type(allocator), mValueCompare(C())
{
    // Empty
}

template <typename K, typename T, typename C, typename A, typename RAC>
inline vector_map<K, T, C, A, RAC>::vector_map(const key_compare &comp, const allocator_type &allocator)
    : base_type(allocator), mValueCompare(comp)
{
    // Empty
}

template <typename K, typename T, typename C, typename A, typename RAC>
inline vector_map<K, T, C, A, RAC>::vector_map(const this_type &x)
    : base_type(x), mValueCompare(x.mValueCompare)
{
    // Empty
}

template <typename K, typename T, typename C, typename A, typename RAC>
template <typename InputIterator>
inline vector_map<K, T, C, A, RAC>::vector_map(InputIterator first, InputIterator last)
    : base_type(EASTL_VECTOR_MAP_DEFAULT_ALLOCATOR), mValueCompare(key_compare())
{
    insert(first, last);
}

template <typename K, typename T, typename C, typename A, typename RAC>
template <typename InputIterator>
inline vector_map<K, T, C, A, RAC>::vector_map(InputIterator first, InputIterator last, const key_compare &compare)
    : base_type(EASTL_VECTOR_MAP_DEFAULT_ALLOCATOR), mValueCompare(compare)
{
    insert(first, last);
}

template <typename K, typename T, typename C, typename A, typename RAC>
inline typename vector_map<K, T, C, A, RAC>::this_type &
vector_map<K, T, C, A, RAC>::operator=(const this_type &x)
{
    base_type::operator=(x);
    mValueCompare = x.mValueCompare;
    return *this;
}

template <typename K, typename T, typename C, typename A, typename RAC>
inline void vector_map<K, T, C, A, RAC>::swap(this_type &x)
{
    base_type::swap(x);
    eastl::swap(mValueCompare, x.mValueCompare);
}

// 0x82841548: vector_map<pair<Util::FastString<36>,int>,pair<pair<AnimCmdSys::AnimCommandSystem *,Anim::AnimCmd::FetchSys *>,Anim::HierarchyData const *>,...> (and the other 3; empty)
template <typename K, typename T, typename C, typename A, typename RAC>
inline typename vector_map<K, T, C, A, RAC>::key_compare
vector_map<K, T, C, A, RAC>::key_comp() const
{
    return mValueCompare.c;
}

template <typename K, typename T, typename C, typename A, typename RAC>
inline typename vector_map<K, T, C, A, RAC>::value_compare
vector_map<K, T, C, A, RAC>::value_comp() const
{
    return mValueCompare;
}

// 0x828726E0: vector_map<Util::FastString<36>,Anim::DataHeaderSt *,...> (and the other 3)
template <typename K, typename T, typename C, typename A, typename RAC>
inline eastl::pair<typename vector_map<K, T, C, A, RAC>::iterator, bool>
vector_map<K, T, C, A, RAC>::insert(const value_type &value)
{
    const iterator itLB(lower_bound(value.first));

    if ((itLB != end()) && !mValueCompare(value, *itLB)) // If the key is already present...
        return eastl::pair<iterator, bool>(itLB, false);
    return eastl::pair<iterator, bool>(base_type::insert(itLB, value), true);
}

// 0x82878160: vector_map<Util::FastString<36>,Anim::DataHeaderSt *,...> (and the other 3)
template <typename K, typename T, typename C, typename A, typename RAC>
typename vector_map<K, T, C, A, RAC>::iterator
vector_map<K, T, C, A, RAC>::insert(iterator position, const value_type &value)
{
    // We assume that the user knows what he is doing and has supplied us with
    // a position that is right where value should be inserted (put in front of).
    // We do a test to see if the position is correct. If so then we insert,
    // if not then we ignore the input position.

    if ((position == end()) || mValueCompare(value, *position)) // If the element at position is greater than value...
    {
        if ((position == begin()) || mValueCompare(*(position - 1), value)) // If the element before position is less than value...
            return base_type::insert(position, value);
    }

    // In this case we either have an incorrect position or value is already present.
    // We fall back to the regular insert function. An optimization would be to detect
    // that the element is already present, but that's only useful if the user supplied
    // a good position but a present element.
    const eastl::pair<iterator, bool> result = insert(value);

    return result.first;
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

// 0x828780C8: vector_map<pair<Util::FastString<36>,int>,pair<pair<AnimCmdSys::AnimCommandSystem *,Anim::AnimCmd::FetchSys *>,Anim::HierarchyData const *>,...> (and the other 1)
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

// 0x8287DF00: vector_map<pair<Util::FastString<36>,int>,pair<pair<AnimCmdSys::AnimCommandSystem *,Anim::AnimCmd::FetchSys *>,Anim::HierarchyData const *>,...> (and the other 1)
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

// 0x8286A480: vector_map<pair<Util::FastString<36>,int>,pair<pair<AnimCmdSys::AnimCommandSystem *,Anim::AnimCmd::FetchSys *>,Anim::HierarchyData const *>,...> (and the other 2)
template <typename K, typename T, typename C, typename A, typename RAC>
inline typename vector_map<K, T, C, A, RAC>::iterator
vector_map<K, T, C, A, RAC>::find(const key_type &k)
{
    const eastl::pair<iterator, iterator> pairIts(equal_range(k));
    return (pairIts.first != pairIts.second) ? pairIts.first : end();
}

// 0x8286A4E0: vector_map<Util::FastString<36>,Anim::DataHeaderSt *,...> (and the other 1)
template <typename K, typename T, typename C, typename A, typename RAC>
inline typename vector_map<K, T, C, A, RAC>::const_iterator
vector_map<K, T, C, A, RAC>::find(const key_type &k) const
{
    const eastl::pair<const_iterator, const_iterator> pairIts(equal_range(k));
    return (pairIts.first != pairIts.second) ? pairIts.first : end();
}

template <typename K, typename T, typename C, typename A, typename RAC>
inline typename vector_map<K, T, C, A, RAC>::size_type
vector_map<K, T, C, A, RAC>::count(const key_type &k)
{
    const const_iterator it(find(k));
    return (it != end()) ? (size_type)1 : (size_type)0;
}

// 0x82866F48: vector_map<pair<Util::FastString<36>,int>,pair<pair<AnimCmdSys::AnimCommandSystem *,Anim::AnimCmd::FetchSys *>,Anim::HierarchyData const *>,...> (and the other 3)
template <typename K, typename T, typename C, typename A, typename RAC>
inline typename vector_map<K, T, C, A, RAC>::iterator
vector_map<K, T, C, A, RAC>::lower_bound(const key_type &k)
{
    return eastl::lower_bound(begin(), end(), k, mValueCompare);
}

// 0x82863370: vector_map<Util::FastString<36>,Anim::DataHeaderSt *,...> (and the other 1)
template <typename K, typename T, typename C, typename A, typename RAC>
inline typename vector_map<K, T, C, A, RAC>::const_iterator
vector_map<K, T, C, A, RAC>::lower_bound(const key_type &k) const
{
    return eastl::lower_bound(begin(), end(), k, mValueCompare);
}

template <typename K, typename T, typename C, typename A, typename RAC>
inline typename vector_map<K, T, C, A, RAC>::iterator
vector_map<K, T, C, A, RAC>::upper_bound(const key_type &k)
{
    return eastl::upper_bound(begin(), end(), k, mValueCompare);
}

template <typename K, typename T, typename C, typename A, typename RAC>
inline typename vector_map<K, T, C, A, RAC>::const_iterator
vector_map<K, T, C, A, RAC>::upper_bound(const key_type &k) const
{
    return eastl::upper_bound(begin(), end(), k, mValueCompare);
}

// 0x82866F68: vector_map<pair<Util::FastString<36>,int>,pair<pair<AnimCmdSys::AnimCommandSystem *,Anim::AnimCmd::FetchSys *>,Anim::HierarchyData const *>,...> (and the other 2)
template <typename K, typename T, typename C, typename A, typename RAC>
inline eastl::pair<typename vector_map<K, T, C, A, RAC>::iterator, typename vector_map<K, T, C, A, RAC>::iterator>
vector_map<K, T, C, A, RAC>::equal_range(const key_type &k)
{
    // The resulting range will either be empty or have one element,
    // so instead of doing two searches (one for lower_bound and
    // one for upper_bound), we do just lower_bound and see if the
    // result is a range of size zero or one.
    const iterator itLower(lower_bound(k));

    if ((itLower == end()) || mValueCompare(k, *itLower)) // If at the end or if (k is < itLower)...
        return eastl::pair<iterator, iterator>(itLower, itLower);

    iterator itUpper(itLower);
    return eastl::pair<iterator, iterator>(itLower, ++itUpper);
}

// 0x82867020: vector_map<Util::FastString<36>,Anim::DataHeaderSt *,...> (and the other 1)
template <typename K, typename T, typename C, typename A, typename RAC>
inline eastl::pair<typename vector_map<K, T, C, A, RAC>::const_iterator, typename vector_map<K, T, C, A, RAC>::const_iterator>
vector_map<K, T, C, A, RAC>::equal_range(const key_type &k) const
{
    // The resulting range will either be empty or have one element,
    // so instead of doing two searches (one for lower_bound and
    // one for upper_bound), we do just lower_bound and see if the
    // result is a range of size zero or one.
    const const_iterator itLower(lower_bound(k));

    if ((itLower == end()) || mValueCompare(k, *itLower)) // If at the end or if (k is < itLower)...
        return eastl::pair<const_iterator, const_iterator>(itLower, itLower);

    const_iterator itUpper(itLower);
    return eastl::pair<const_iterator, const_iterator>(itLower, ++itUpper);
}

// 0x8287DFA0: vector_map<Util::FastString<36>,Anim::DataHeaderSt *,...> (and the other 3)
template <typename K, typename T, typename C, typename A, typename RAC>
inline typename vector_map<K, T, C, A, RAC>::mapped_type &
vector_map<K, T, C, A, RAC>::operator[](const key_type &k)
{
    iterator itLB(lower_bound(k));

    // Here the comparison is a copy of the key comparison (key_comp), not mValueCompare.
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
    return (a.size() == b.size()) && eastl::equal(b.begin(), b.end(), a.begin());
}

template <typename Key, typename T, typename Compare, typename Allocator, typename RandomAccessContainer>
inline bool operator<(const vector_map<Key, T, Compare, Allocator, RandomAccessContainer> &a,
                      const vector_map<Key, T, Compare, Allocator, RandomAccessContainer> &b)
{
    return eastl::lexicographical_compare(a.begin(), a.end(), b.begin(), b.end(), a.value_comp());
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

} // namespace eastl

#endif // EASTL_VECTOR_MAP_H
