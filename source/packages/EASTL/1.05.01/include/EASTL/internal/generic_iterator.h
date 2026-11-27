// (c) Electronic Arts. All Rights Reserved.

/// \file
/// generic_iterator: turns something that can be iterated, such as a pointer, into a formal
/// iterator class (vector uses it for its iterators when configured to).

#ifndef EASTL_INTERNAL_GENERIC_ITERATOR_H
#define EASTL_INTERNAL_GENERIC_ITERATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/iterator.h"
#include "EASTL/type_traits.h"

namespace eastl {

/// generic_iterator
///
/// Converts something which can be iterated into a formal iterator. While its main purpose is
/// to make an iterator of a pointer, anything with an iterator_traits specialization works.
/// Container only makes generic_iterators of the same pointer type but different containers
/// distinct types.
///
/// Example usage:
///     typedef generic_iterator<int *>       IntArrayIterator;
///     typedef generic_iterator<int *, char> IntArrayIteratorOther;
///
template <typename Iterator, typename Container = void>
class generic_iterator
{
protected:
    Iterator mIterator;

public:
    typedef typename eastl::iterator_traits<Iterator>::iterator_category iterator_category;
    typedef typename eastl::iterator_traits<Iterator>::value_type        value_type;
    typedef typename eastl::iterator_traits<Iterator>::difference_type   difference_type;
    typedef typename eastl::iterator_traits<Iterator>::reference         reference;
    typedef typename eastl::iterator_traits<Iterator>::pointer           pointer;
    typedef Iterator                                                     iterator_type;
    typedef Container                                                    container_type;
    typedef generic_iterator<Iterator, Container>                        this_type;

    generic_iterator()
        : mIterator(iterator_type()) { }

    // 0x827CEA88: generic_iterator<Hermes::_h_HHANDLER__ **, void>
    // 0x830E5050: generic_iterator<Attrib::TypeDesc const * *,void> (stripped libraries)
    explicit generic_iterator(const iterator_type &x)
        : mIterator(x) { }

    // 0x827FDA38: generic_iterator<Sk8::AIPath::AIPathID *, void>
    reference operator*() const
        { return *mIterator; }

    pointer operator->() const
        { return mIterator; }

    // 0x827FDA48: generic_iterator<Sk8::AIPath::AIPathID *, void>
    this_type &operator++()
        { ++mIterator; return *this; }

    this_type operator++(int)
        { return this_type(mIterator++); }

    this_type &operator--()
        { --mIterator; return *this; }

    this_type operator--(int)
        { return this_type(mIterator--); }

    reference operator[](const difference_type &n) const
        { return mIterator[n]; }

    this_type &operator+=(const difference_type &n)
        { mIterator += n; return *this; }

    this_type operator+(const difference_type &n) const
        { return this_type(mIterator + n); }

    this_type &operator-=(const difference_type &n)
        { mIterator -= n; return *this; }

    this_type operator-(const difference_type &n) const
        { return this_type(mIterator - n); }

    // 0x827CEA98: generic_iterator<Hermes::_h_HHANDLER__ **, void>
    // 0x830E5060: generic_iterator<Attrib::TypeDesc const * *,void> (stripped libraries)
    const iterator_type &base() const
        { return mIterator; }
};

template <typename Iterator, typename Container>
inline bool operator==(const generic_iterator<Iterator, Container> &lhs, const generic_iterator<Iterator, Container> &rhs)
    { return lhs.base() == rhs.base(); }

// 0x827FDAC0: generic_iterator<Sk8::AIPath::AIPathID *, void>
template <typename Iterator, typename Container>
inline bool operator!=(const generic_iterator<Iterator, Container> &lhs, const generic_iterator<Iterator, Container> &rhs)
    { return lhs.base() != rhs.base(); }

template <typename Iterator, typename Container>
inline bool operator<(const generic_iterator<Iterator, Container> &lhs, const generic_iterator<Iterator, Container> &rhs)
    { return lhs.base() < rhs.base(); }

template <typename Iterator, typename Container>
inline bool operator>(const generic_iterator<Iterator, Container> &lhs, const generic_iterator<Iterator, Container> &rhs)
    { return lhs.base() > rhs.base(); }

template <typename Iterator, typename Container>
inline bool operator<=(const generic_iterator<Iterator, Container> &lhs, const generic_iterator<Iterator, Container> &rhs)
    { return lhs.base() <= rhs.base(); }

template <typename Iterator, typename Container>
inline bool operator>=(const generic_iterator<Iterator, Container> &lhs, const generic_iterator<Iterator, Container> &rhs)
    { return lhs.base() >= rhs.base(); }

template <typename Iterator, typename Container>
inline typename generic_iterator<Iterator, Container>::difference_type
operator-(const generic_iterator<Iterator, Container> &lhs, const generic_iterator<Iterator, Container> &rhs)
    { return lhs.base() - rhs.base(); }

template <typename Iterator, typename Container>
inline generic_iterator<Iterator, Container>
operator+(typename generic_iterator<Iterator, Container>::difference_type n, const generic_iterator<Iterator, Container> &x)
    { return generic_iterator<Iterator, Container>(x.base() + n); }

/// is_generic_iterator
///
/// Tells whether an iterator is a generic_iterator, so that code such as copy() can get at the
/// pointer inside it and use the pointer's faster path.
///
template <typename Iterator>
struct is_generic_iterator : public false_type { };

template <typename Iterator, typename Container>
struct is_generic_iterator<generic_iterator<Iterator, Container> > : public true_type { };

} // namespace eastl

#endif // EASTL_INTERNAL_GENERIC_ITERATOR_H
