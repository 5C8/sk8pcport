// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EASTL map and multimap: ordered associative containers of key/value pairs, shells over
/// rbtree (internal/red_black_tree.h) with use_first as the key extraction policy.
///
/// The generated file had one explicit specialization per instantiation (71 map and 3 multimap
/// classes, 154 functions of 7 members in the binary); these are the generic templates they came
/// from.

#ifndef EASTL_MAP_H
#define EASTL_MAP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/internal/config.h"
#include "EASTL/internal/red_black_tree.h"
#include "EASTL/functional.h"
#include "EASTL/utility.h"

/// EASTL_MAP_DEFAULT_NAME: the name of a map's allocator when it is given none.
#ifndef EASTL_MAP_DEFAULT_NAME
    #define EASTL_MAP_DEFAULT_NAME EASTL_DEFAULT_NAME_PREFIX " map"  // "EASTL map"
#endif

/// EASTL_MULTIMAP_DEFAULT_NAME: the name of a multimap's allocator when it is given none.
#ifndef EASTL_MULTIMAP_DEFAULT_NAME
    #define EASTL_MULTIMAP_DEFAULT_NAME EASTL_DEFAULT_NAME_PREFIX " multimap"  // "EASTL multimap"
#endif

#ifndef EASTL_MAP_DEFAULT_ALLOCATOR
    #define EASTL_MAP_DEFAULT_ALLOCATOR allocator_type(EASTL_MAP_DEFAULT_NAME)
#endif

#ifndef EASTL_MULTIMAP_DEFAULT_ALLOCATOR
    #define EASTL_MULTIMAP_DEFAULT_ALLOCATOR allocator_type(EASTL_MULTIMAP_DEFAULT_NAME)
#endif

namespace eastl {

/// map
///
/// Implements a canonical map: unique keys, each mapped to one value.
///
/// The large majority of the implementation of this class is found in the rbtree base class. We
/// control the behaviour of rbtree via template parameters.
///
/// Pool allocation: a pool for a map must hold items of type map::node_type.
///
template <typename Key, typename T, typename Compare = eastl::less<Key>, typename Allocator = EASTLAllocatorType>
class map
    : public rbtree<Key, eastl::pair<const Key, T>, Compare, Allocator, eastl::use_first<eastl::pair<const Key, T> >, true, true>
{
public:
    typedef rbtree<Key, eastl::pair<const Key, T>, Compare, Allocator,
                   eastl::use_first<eastl::pair<const Key, T> >, true, true>    base_type;
    typedef map<Key, T, Compare, Allocator>                                     this_type;
    typedef typename base_type::size_type                                       size_type;
    typedef typename base_type::key_type                                        key_type;
    typedef T                                                                   mapped_type;
    typedef typename base_type::value_type                                      value_type;
    typedef typename base_type::node_type                                       node_type;
    typedef typename base_type::iterator                                        iterator;
    typedef typename base_type::const_iterator                                  const_iterator;
    typedef typename base_type::allocator_type                                  allocator_type;
    typedef typename base_type::insert_return_type                              insert_return_type;
    typedef typename base_type::extract_key                                     extract_key;
    // Other types are inherited from the base class.

    using base_type::begin;
    using base_type::end;
    using base_type::find;
    using base_type::lower_bound;
    using base_type::upper_bound;
    using base_type::mCompare;
    using base_type::insert;
    using base_type::erase;

public:
    map(const allocator_type &allocator = EASTL_MAP_DEFAULT_ALLOCATOR);
    map(const Compare &compare, const allocator_type &allocator = EASTL_MAP_DEFAULT_ALLOCATOR);
    map(const this_type &x);

    template <typename Iterator>
    map(Iterator itBegin, Iterator itEnd);

public:
    /// This is an extension to the C++ standard. We insert a default-constructed element with the
    /// given key. The reason for this is that we can avoid the potentially expensive operation of
    /// creating and/or copying a mapped_type object on the stack.
    insert_return_type insert(const Key &key);

    size_type erase(const Key &key);
    size_type count(const Key &key) const;

    eastl::pair<iterator, iterator>             equal_range(const Key &key);
    eastl::pair<const_iterator, const_iterator> equal_range(const Key &key) const;

    T &operator[](const Key &key); // Of map, multimap, set, and multimap, only map has operator[].
};

/// multimap
///
/// Implements a canonical multimap: keys may repeat.
///
/// The large majority of the implementation of this class is found in the rbtree base class. We
/// control the behaviour of rbtree via template parameters.
///
/// Pool allocation: a pool for a multimap must hold items of type multimap::node_type.
///
template <typename Key, typename T, typename Compare = eastl::less<Key>, typename Allocator = EASTLAllocatorType>
class multimap
    : public rbtree<Key, eastl::pair<const Key, T>, Compare, Allocator, eastl::use_first<eastl::pair<const Key, T> >, true, false>
{
public:
    typedef rbtree<Key, eastl::pair<const Key, T>, Compare, Allocator,
                   eastl::use_first<eastl::pair<const Key, T> >, true, false>   base_type;
    typedef multimap<Key, T, Compare, Allocator>                                this_type;
    typedef typename base_type::size_type                                       size_type;
    typedef typename base_type::key_type                                        key_type;
    typedef T                                                                   mapped_type;
    typedef typename base_type::value_type                                      value_type;
    typedef typename base_type::node_type                                       node_type;
    typedef typename base_type::iterator                                        iterator;
    typedef typename base_type::const_iterator                                  const_iterator;
    typedef typename base_type::allocator_type                                  allocator_type;
    typedef typename base_type::insert_return_type                              insert_return_type;
    typedef typename base_type::extract_key                                     extract_key;
    // Other types are inherited from the base class.

    using base_type::begin;
    using base_type::end;
    using base_type::find;
    using base_type::lower_bound;
    using base_type::upper_bound;
    using base_type::mCompare;
    using base_type::insert;
    using base_type::erase;

public:
    multimap(const allocator_type &allocator = EASTL_MULTIMAP_DEFAULT_ALLOCATOR);
    multimap(const Compare &compare, const allocator_type &allocator = EASTL_MULTIMAP_DEFAULT_ALLOCATOR);
    multimap(const this_type &x);

    template <typename Iterator>
    multimap(Iterator itBegin, Iterator itEnd);

public:
    /// This is an extension to the C++ standard. We insert a default-constructed element with the
    /// given key. The reason for this is that we can avoid the potentially expensive operation of
    /// creating and/or copying a mapped_type object on the stack.
    insert_return_type insert(const Key &key);

    size_type erase(const Key &key);
    size_type count(const Key &key) const;

    eastl::pair<iterator, iterator>             equal_range(const Key &key);
    eastl::pair<const_iterator, const_iterator> equal_range(const Key &key) const;

    /// equal_range_small
    /// This is a special version of equal_range which is optimized for the case of there being
    /// few or no duplicated keys in the tree.
    eastl::pair<iterator, iterator>             equal_range_small(const Key &key);
    eastl::pair<const_iterator, const_iterator> equal_range_small(const Key &key) const;
};

///////////////////////////////////////////////////////////////////////
// map
///////////////////////////////////////////////////////////////////////

// 0x8284FB58: map<Util::FastString<30>,Util::FastString<30>,...> (and the other 70)
template <typename Key, typename T, typename Compare, typename Allocator>
inline map<Key, T, Compare, Allocator>::map(const allocator_type &allocator)
    : base_type(allocator) { }

template <typename Key, typename T, typename Compare, typename Allocator>
inline map<Key, T, Compare, Allocator>::map(const Compare &compare, const allocator_type &allocator)
    : base_type(compare, allocator) { }

// 0x82B58940: map<assman::cAssetID,Schema::tMaterial,...> (and the other 3)
template <typename Key, typename T, typename Compare, typename Allocator>
inline map<Key, T, Compare, Allocator>::map(const this_type &x)
    : base_type(x) { }

template <typename Key, typename T, typename Compare, typename Allocator>
template <typename Iterator>
inline map<Key, T, Compare, Allocator>::map(Iterator itBegin, Iterator itEnd)
    : base_type(itBegin, itEnd, Compare(), EASTL_MAP_DEFAULT_ALLOCATOR) { }

// 0x838F72C0: map<unsigned int,Sk8::BE::eCACPartAttribute,...> (and the other 1)
template <typename Key, typename T, typename Compare, typename Allocator>
inline typename map<Key, T, Compare, Allocator>::insert_return_type
map<Key, T, Compare, Allocator>::insert(const Key &key)
{
    return base_type::DoInsertKey(key, true_type());
}

// 0x829C8218: map<unsigned int,Sk8::Challenge::cVisualIndicatorManager::cLocationItem,...> (and the other 10)
template <typename Key, typename T, typename Compare, typename Allocator>
inline typename map<Key, T, Compare, Allocator>::size_type
map<Key, T, Compare, Allocator>::erase(const Key &key)
{
    const iterator it(find(key));

    if (it != end()) // If it exists...
    {
        base_type::erase(it);
        return 1;
    }
    return 0;
}

template <typename Key, typename T, typename Compare, typename Allocator>
inline typename map<Key, T, Compare, Allocator>::size_type
map<Key, T, Compare, Allocator>::count(const Key &key) const
{
    const const_iterator it(find(key));
    return (it != end()) ? 1 : 0;
}

template <typename Key, typename T, typename Compare, typename Allocator>
inline eastl::pair<typename map<Key, T, Compare, Allocator>::iterator,
                   typename map<Key, T, Compare, Allocator>::iterator>
map<Key, T, Compare, Allocator>::equal_range(const Key &key)
{
    // The resulting range will either be empty or have one element,
    // so instead of doing two tree searches (one for lower_bound and
    // one for upper_bound), we do just lower_bound and see if the
    // result is a range of size zero or one.
    const iterator itLower(lower_bound(key));

    if ((itLower == end()) || mCompare(key, itLower.mpNode->mValue.first)) // If at the end or if (key is < itLower)...
        return eastl::pair<iterator, iterator>(itLower, itLower);

    iterator itUpper(itLower);
    return eastl::pair<iterator, iterator>(itLower, ++itUpper);
}

template <typename Key, typename T, typename Compare, typename Allocator>
inline eastl::pair<typename map<Key, T, Compare, Allocator>::const_iterator,
                   typename map<Key, T, Compare, Allocator>::const_iterator>
map<Key, T, Compare, Allocator>::equal_range(const Key &key) const
{
    // See equal_range above for comments.
    const const_iterator itLower(lower_bound(key));

    if ((itLower == end()) || mCompare(key, itLower.mpNode->mValue.first)) // If at the end or if (key is < itLower)...
        return eastl::pair<const_iterator, const_iterator>(itLower, itLower);

    const_iterator itUpper(itLower);
    return eastl::pair<const_iterator, const_iterator>(itLower, ++itUpper);
}

// 0x82872058: map<Util::FastString<30>,Util::FastString<30>,...> (and the other 59)
template <typename Key, typename T, typename Compare, typename Allocator>
inline T &map<Key, T, Compare, Allocator>::operator[](const Key &key)
{
    iterator itLower(lower_bound(key)); // itLower->first is >= key.

    if ((itLower == end()) || mCompare(key, (*itLower).first))
        itLower = base_type::insert(itLower, value_type(key, T()));

    return (*itLower).second;
}

///////////////////////////////////////////////////////////////////////
// multimap
///////////////////////////////////////////////////////////////////////

// 0x829CCFF8: multimap<assman::cAssetID,unsigned int,...> (and the other 2)
template <typename Key, typename T, typename Compare, typename Allocator>
inline multimap<Key, T, Compare, Allocator>::multimap(const allocator_type &allocator)
    : base_type(allocator)
{
}

template <typename Key, typename T, typename Compare, typename Allocator>
inline multimap<Key, T, Compare, Allocator>::multimap(const Compare &compare, const allocator_type &allocator)
    : base_type(compare, allocator)
{
}

template <typename Key, typename T, typename Compare, typename Allocator>
inline multimap<Key, T, Compare, Allocator>::multimap(const this_type &x)
    : base_type(x)
{
}

template <typename Key, typename T, typename Compare, typename Allocator>
template <typename Iterator>
inline multimap<Key, T, Compare, Allocator>::multimap(Iterator itBegin, Iterator itEnd)
    : base_type(itBegin, itEnd, Compare(), EASTL_MULTIMAP_DEFAULT_ALLOCATOR)
{
}

template <typename Key, typename T, typename Compare, typename Allocator>
inline typename multimap<Key, T, Compare, Allocator>::insert_return_type
multimap<Key, T, Compare, Allocator>::insert(const Key &key)
{
    return base_type::DoInsertKey(key, false_type());
}

template <typename Key, typename T, typename Compare, typename Allocator>
inline typename multimap<Key, T, Compare, Allocator>::size_type
multimap<Key, T, Compare, Allocator>::erase(const Key &key)
{
    const eastl::pair<iterator, iterator> range(equal_range(key));
    const size_type n = (size_type)eastl::distance(range.first, range.second);
    base_type::erase(range.first, range.second);
    return n;
}

template <typename Key, typename T, typename Compare, typename Allocator>
inline typename multimap<Key, T, Compare, Allocator>::size_type
multimap<Key, T, Compare, Allocator>::count(const Key &key) const
{
    const eastl::pair<const_iterator, const_iterator> range(equal_range(key));
    return (size_type)eastl::distance(range.first, range.second);
}

// 0x829C3B18: multimap<assman::cAssetID,unsigned int,...> (and the other 2)
template <typename Key, typename T, typename Compare, typename Allocator>
inline eastl::pair<typename multimap<Key, T, Compare, Allocator>::iterator,
                   typename multimap<Key, T, Compare, Allocator>::iterator>
multimap<Key, T, Compare, Allocator>::equal_range(const Key &key)
{
    // This does two tree searches -- one for the lower bound and one for the upper bound. This
    // works well for the case whereby you have a large container and there are lots of
    // duplicated values. equal_range_small is the alternative for cases where the user is
    // confident that the number of duplicated items is only a few.
    return eastl::pair<iterator, iterator>(lower_bound(key), upper_bound(key));
}

template <typename Key, typename T, typename Compare, typename Allocator>
inline eastl::pair<typename multimap<Key, T, Compare, Allocator>::const_iterator,
                   typename multimap<Key, T, Compare, Allocator>::const_iterator>
multimap<Key, T, Compare, Allocator>::equal_range(const Key &key) const
{
    // See comments above in the non-const version of equal_range.
    return eastl::pair<const_iterator, const_iterator>(lower_bound(key), upper_bound(key));
}

template <typename Key, typename T, typename Compare, typename Allocator>
inline eastl::pair<typename multimap<Key, T, Compare, Allocator>::iterator,
                   typename multimap<Key, T, Compare, Allocator>::iterator>
multimap<Key, T, Compare, Allocator>::equal_range_small(const Key &key)
{
    // We provide alternative version of equal_range here which works faster
    // for the case where there are at most small number of potential duplicated keys.
    const iterator itLower(lower_bound(key));
    iterator       itUpper(itLower);

    while ((itUpper != end()) && !mCompare(key, itUpper.mpNode->mValue.first))
        ++itUpper;

    return eastl::pair<iterator, iterator>(itLower, itUpper);
}

template <typename Key, typename T, typename Compare, typename Allocator>
inline eastl::pair<typename multimap<Key, T, Compare, Allocator>::const_iterator,
                   typename multimap<Key, T, Compare, Allocator>::const_iterator>
multimap<Key, T, Compare, Allocator>::equal_range_small(const Key &key) const
{
    // We provide alternative version of equal_range here which works faster
    // for the case where there are at most small number of potential duplicated keys.
    const const_iterator itLower(lower_bound(key));
    const_iterator       itUpper(itLower);

    while ((itUpper != end()) && !mCompare(key, itUpper.mpNode->mValue.first))
        ++itUpper;

    return eastl::pair<const_iterator, const_iterator>(itLower, itUpper);
}

} // namespace eastl

#endif // EASTL_MAP_H
