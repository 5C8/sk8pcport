// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EASTL set and multiset: ordered containers of unique / repeatable keys, shells over rbtree
/// (internal/red_black_tree.h) with use_self as the key extraction policy.
///
/// The generated file had one explicit specialization per instantiation (6 set classes, 7
/// functions of 2 members in the binary); these are the generic templates they came from. The
/// EASTL 1.05 member set (PDB) is the later EASTL one without the reverse_iterator erase overloads;
/// no multiset is instantiated in the game.

#ifndef EASTL_SET_H
#define EASTL_SET_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/internal/config.h"
#include "EASTL/internal/red_black_tree.h"
#include "EASTL/functional.h"
#include "EASTL/utility.h"

/// EASTL_SET_DEFAULT_NAME: the name of a set's allocator when it is given none.
#ifndef EASTL_SET_DEFAULT_NAME
    #define EASTL_SET_DEFAULT_NAME EASTL_DEFAULT_NAME_PREFIX " set"  // "EASTL set"
#endif

/// EASTL_MULTISET_DEFAULT_NAME: the name of a multiset's allocator when it is given none.
#ifndef EASTL_MULTISET_DEFAULT_NAME
    #define EASTL_MULTISET_DEFAULT_NAME EASTL_DEFAULT_NAME_PREFIX " multiset"  // "EASTL multiset"
#endif

#ifndef EASTL_SET_DEFAULT_ALLOCATOR
    #define EASTL_SET_DEFAULT_ALLOCATOR allocator_type(EASTL_SET_DEFAULT_NAME)
#endif

#ifndef EASTL_MULTISET_DEFAULT_ALLOCATOR
    #define EASTL_MULTISET_DEFAULT_ALLOCATOR allocator_type(EASTL_MULTISET_DEFAULT_NAME)
#endif

namespace eastl {

/// set
///
/// Implements a canonical set: each key at most once.
///
/// The large majority of the implementation of this class is found in the rbtree base class. We
/// control the behaviour of rbtree via template parameters.
///
/// Note that the 'bMutableIterators' template parameter to rbtree is set to false. This means that
/// set::iterator is const and the same as set::const_iterator. This is by design and it follows
/// the C++ standard defect report recommendation. If the user wants to modify a container element,
/// the user needs to either use mutable data members or use const_cast on the iterator's data
/// member.
///
/// Pool allocation: a pool for a set must hold items of type set::node_type.
/// Stripped libraries: 0x830E7B10: set<Attrib::TypeDesc,less<Attrib::TypeDesc>,allocator> implicit destructor.
template <typename Key, typename Compare = eastl::less<Key>, typename Allocator = EASTLAllocatorType>
class set
    : public rbtree<Key, Key, Compare, Allocator, eastl::use_self<Key>, false, true>
{
public:
    typedef rbtree<Key, Key, Compare, Allocator, eastl::use_self<Key>, false, true> base_type;
    typedef set<Key, Compare, Allocator>                                            this_type;
    typedef typename base_type::size_type                                           size_type;
    typedef typename base_type::value_type                                          value_type;
    typedef typename base_type::iterator                                            iterator;
    typedef typename base_type::const_iterator                                      const_iterator;
    typedef typename base_type::allocator_type                                      allocator_type;
    // Other types are inherited from the base class.

    using base_type::begin;
    using base_type::end;
    using base_type::find;
    using base_type::lower_bound;
    using base_type::upper_bound;
    using base_type::mCompare;

public:
    set(const allocator_type &allocator = EASTL_SET_DEFAULT_ALLOCATOR);
    set(const Compare &compare, const allocator_type &allocator = EASTL_SET_DEFAULT_ALLOCATOR);
    set(const this_type &x);

    template <typename Iterator>
    set(Iterator itBegin, Iterator itEnd); // allocator arg removed because VC7.1 fails on the default arg.

public:
    size_type erase(const Key &k);
    iterator  erase(iterator position);
    iterator  erase(iterator first, iterator last);

    size_type count(const Key &k) const;

    eastl::pair<iterator, iterator>             equal_range(const Key &k);
    eastl::pair<const_iterator, const_iterator> equal_range(const Key &k) const;
};

/// multiset
///
/// Implements a canonical multiset: keys may repeat.
///
/// The large majority of the implementation of this class is found in the rbtree base class. We
/// control the behaviour of rbtree via template parameters. See the notes in set regarding
/// mutable iterators.
///
/// Pool allocation: a pool for a multiset must hold items of type multiset::node_type.
///
template <typename Key, typename Compare = eastl::less<Key>, typename Allocator = EASTLAllocatorType>
class multiset
    : public rbtree<Key, Key, Compare, Allocator, eastl::use_self<Key>, false, false>
{
public:
    typedef rbtree<Key, Key, Compare, Allocator, eastl::use_self<Key>, false, false> base_type;
    typedef multiset<Key, Compare, Allocator>                                        this_type;
    typedef typename base_type::size_type                                            size_type;
    typedef typename base_type::value_type                                           value_type;
    typedef typename base_type::iterator                                             iterator;
    typedef typename base_type::const_iterator                                       const_iterator;
    typedef typename base_type::allocator_type                                       allocator_type;
    // Other types are inherited from the base class.

    using base_type::begin;
    using base_type::end;
    using base_type::find;
    using base_type::lower_bound;
    using base_type::upper_bound;
    using base_type::mCompare;

public:
    multiset(const allocator_type &allocator = EASTL_MULTISET_DEFAULT_ALLOCATOR);
    multiset(const Compare &compare, const allocator_type &allocator = EASTL_MULTISET_DEFAULT_ALLOCATOR);
    multiset(const this_type &x);

    template <typename Iterator>
    multiset(Iterator itBegin, Iterator itEnd); // allocator arg removed because VC7.1 fails on the default arg.

public:
    size_type erase(const Key &k);
    iterator  erase(iterator position);
    iterator  erase(iterator first, iterator last);

    size_type count(const Key &k) const;

    eastl::pair<iterator, iterator>             equal_range(const Key &k);
    eastl::pair<const_iterator, const_iterator> equal_range(const Key &k) const;

    /// equal_range_small
    /// This is a special version of equal_range which is optimized for the case of there being
    /// few or no duplicated keys in the tree.
    eastl::pair<iterator, iterator>             equal_range_small(const Key &k);
    eastl::pair<const_iterator, const_iterator> equal_range_small(const Key &k) const;
};

///////////////////////////////////////////////////////////////////////
// set
///////////////////////////////////////////////////////////////////////

// 0x82AFC090: set<KDObjDist<Sk8::util::tListProxy<Sk8::LivingWorld::tRAINItemData> >,...,fixed_node_pool<24,256,4,0,1,allocator> >
// 0x82AFC200: set<KDObjDist<Sk8::util::tListProxy<Sk8::ILivingEntity> >,...,fixed_node_pool<24,256,4,0,1,allocator> >
// 0x82BC0198: set<Pathogen::tMeshEdge,...,fixed_node_pool<24,256,4,0,0,allocator> >
// 0x82BC01D8: set<Sk8::util::tListProxy<Pathogen::PathCellProxy>,...,fixed_node_pool<20,512,4,0,0,allocator> >
// 0x82D2D100: set<rw::collision::Volume *,less<rw::collision::Volume *>,allocator>
// 0x82E42B18: set<KDObjDist<Sk8::util::tListProxy<pegasus::tWayPoint> >,...,fixed_node_pool<24,256,4,0,1,allocator> >; stripped libraries: 0x830E7F28: set<Attrib::TypeDesc,less<Attrib::TypeDesc>,allocator>
template <typename Key, typename Compare, typename Allocator>
inline set<Key, Compare, Allocator>::set(const allocator_type &allocator)
    : base_type(allocator) { }

template <typename Key, typename Compare, typename Allocator>
inline set<Key, Compare, Allocator>::set(const Compare &compare, const allocator_type &allocator)
    : base_type(compare, allocator) { }

template <typename Key, typename Compare, typename Allocator>
inline set<Key, Compare, Allocator>::set(const this_type &x)
    : base_type(x) { }

template <typename Key, typename Compare, typename Allocator>
template <typename Iterator>
inline set<Key, Compare, Allocator>::set(Iterator itBegin, Iterator itEnd)
    : base_type(itBegin, itEnd, Compare(), EASTL_SET_DEFAULT_ALLOCATOR) { }

template <typename Key, typename Compare, typename Allocator>
inline typename set<Key, Compare, Allocator>::size_type
set<Key, Compare, Allocator>::erase(const Key &k)
{
    const iterator it(find(k));

    if (it != end()) // If it exists...
    {
        base_type::erase(it);
        return 1;
    }
    return 0;
}

// 0x82BBADA8: set<Sk8::util::tListProxy<Pathogen::PathCellProxy>,...,fixed_node_pool<20,512,4,0,0,allocator> >
template <typename Key, typename Compare, typename Allocator>
inline typename set<Key, Compare, Allocator>::iterator
set<Key, Compare, Allocator>::erase(iterator position)
{
    // We need to provide this version because we override another version
    // and C++ hiding rules would make the base version of this hidden.
    return base_type::erase(position);
}

template <typename Key, typename Compare, typename Allocator>
inline typename set<Key, Compare, Allocator>::iterator
set<Key, Compare, Allocator>::erase(iterator first, iterator last)
{
    // We need to provide this version because we override another version
    // and C++ hiding rules would make the base version of this hidden.
    return base_type::erase(first, last);
}

template <typename Key, typename Compare, typename Allocator>
inline typename set<Key, Compare, Allocator>::size_type
set<Key, Compare, Allocator>::count(const Key &k) const
{
    const const_iterator it(find(k));
    return (it != end()) ? (size_type)1 : (size_type)0;
}

template <typename Key, typename Compare, typename Allocator>
inline eastl::pair<typename set<Key, Compare, Allocator>::iterator,
                   typename set<Key, Compare, Allocator>::iterator>
set<Key, Compare, Allocator>::equal_range(const Key &k)
{
    // The resulting range will either be empty or have one element,
    // so instead of doing two tree searches (one for lower_bound and
    // one for upper_bound), we do just lower_bound and see if the
    // result is a range of size zero or one.
    const iterator itLower(lower_bound(k));

    if ((itLower == end()) || mCompare(k, *itLower)) // If at the end or if (k is < itLower)...
        return eastl::pair<iterator, iterator>(itLower, itLower);

    iterator itUpper(itLower);
    return eastl::pair<iterator, iterator>(itLower, ++itUpper);
}

template <typename Key, typename Compare, typename Allocator>
inline eastl::pair<typename set<Key, Compare, Allocator>::const_iterator,
                   typename set<Key, Compare, Allocator>::const_iterator>
set<Key, Compare, Allocator>::equal_range(const Key &k) const
{
    // See equal_range above for comments.
    const const_iterator itLower(lower_bound(k));

    if ((itLower == end()) || mCompare(k, *itLower)) // If at the end or if (k is < itLower)...
        return eastl::pair<const_iterator, const_iterator>(itLower, itLower);

    const_iterator itUpper(itLower);
    return eastl::pair<const_iterator, const_iterator>(itLower, ++itUpper);
}

///////////////////////////////////////////////////////////////////////
// multiset
///////////////////////////////////////////////////////////////////////

template <typename Key, typename Compare, typename Allocator>
inline multiset<Key, Compare, Allocator>::multiset(const allocator_type &allocator)
    : base_type(allocator) { }

template <typename Key, typename Compare, typename Allocator>
inline multiset<Key, Compare, Allocator>::multiset(const Compare &compare, const allocator_type &allocator)
    : base_type(compare, allocator) { }

template <typename Key, typename Compare, typename Allocator>
inline multiset<Key, Compare, Allocator>::multiset(const this_type &x)
    : base_type(x) { }

template <typename Key, typename Compare, typename Allocator>
template <typename Iterator>
inline multiset<Key, Compare, Allocator>::multiset(Iterator itBegin, Iterator itEnd)
    : base_type(itBegin, itEnd, Compare(), EASTL_MULTISET_DEFAULT_ALLOCATOR) { }

template <typename Key, typename Compare, typename Allocator>
inline typename multiset<Key, Compare, Allocator>::size_type
multiset<Key, Compare, Allocator>::erase(const Key &k)
{
    const eastl::pair<iterator, iterator> range(equal_range(k));
    const size_type n = (size_type)eastl::distance(range.first, range.second);
    base_type::erase(range.first, range.second);
    return n;
}

template <typename Key, typename Compare, typename Allocator>
inline typename multiset<Key, Compare, Allocator>::iterator
multiset<Key, Compare, Allocator>::erase(iterator position)
{
    // We need to provide this version because we override another version
    // and C++ hiding rules would make the base version of this hidden.
    return base_type::erase(position);
}

template <typename Key, typename Compare, typename Allocator>
inline typename multiset<Key, Compare, Allocator>::iterator
multiset<Key, Compare, Allocator>::erase(iterator first, iterator last)
{
    // We need to provide this version because we override another version
    // and C++ hiding rules would make the base version of this hidden.
    return base_type::erase(first, last);
}

template <typename Key, typename Compare, typename Allocator>
inline typename multiset<Key, Compare, Allocator>::size_type
multiset<Key, Compare, Allocator>::count(const Key &k) const
{
    const eastl::pair<const_iterator, const_iterator> range(equal_range(k));
    return (size_type)eastl::distance(range.first, range.second);
}

template <typename Key, typename Compare, typename Allocator>
inline eastl::pair<typename multiset<Key, Compare, Allocator>::iterator,
                   typename multiset<Key, Compare, Allocator>::iterator>
multiset<Key, Compare, Allocator>::equal_range(const Key &k)
{
    // This does two tree searches -- one for the lower bound and one for the upper bound. This
    // works well for the case whereby you have a large container and there are lots of
    // duplicated values. equal_range_small is the alternative for cases where the user is
    // confident that the number of duplicated items is only a few.
    return eastl::pair<iterator, iterator>(lower_bound(k), upper_bound(k));
}

template <typename Key, typename Compare, typename Allocator>
inline eastl::pair<typename multiset<Key, Compare, Allocator>::const_iterator,
                   typename multiset<Key, Compare, Allocator>::const_iterator>
multiset<Key, Compare, Allocator>::equal_range(const Key &k) const
{
    // See comments above in the non-const version of equal_range.
    return eastl::pair<const_iterator, const_iterator>(lower_bound(k), upper_bound(k));
}

template <typename Key, typename Compare, typename Allocator>
inline eastl::pair<typename multiset<Key, Compare, Allocator>::iterator,
                   typename multiset<Key, Compare, Allocator>::iterator>
multiset<Key, Compare, Allocator>::equal_range_small(const Key &k)
{
    // We provide alternative version of equal_range here which works faster
    // for the case where there are at most small number of potential duplicated keys.
    const iterator itLower(lower_bound(k));
    iterator       itUpper(itLower);

    while ((itUpper != end()) && !mCompare(k, itUpper.mpNode->mValue))
        ++itUpper;

    return eastl::pair<iterator, iterator>(itLower, itUpper);
}

template <typename Key, typename Compare, typename Allocator>
inline eastl::pair<typename multiset<Key, Compare, Allocator>::const_iterator,
                   typename multiset<Key, Compare, Allocator>::const_iterator>
multiset<Key, Compare, Allocator>::equal_range_small(const Key &k) const
{
    // We provide alternative version of equal_range here which works faster
    // for the case where there are at most small number of potential duplicated keys.
    const const_iterator itLower(lower_bound(k));
    const_iterator       itUpper(itLower);

    while ((itUpper != end()) && !mCompare(k, *itUpper))
        ++itUpper;

    return eastl::pair<const_iterator, const_iterator>(itLower, itUpper);
}

} // namespace eastl

#endif // EASTL_SET_H
