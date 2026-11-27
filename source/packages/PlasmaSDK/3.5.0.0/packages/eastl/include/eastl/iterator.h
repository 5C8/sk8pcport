// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PlasmaSDK's copy of the EASTL iterators (namespace plasma_eastl): the iterator base class and
/// iterator_traits, reverse_iterator, and distance() / advance(). The iterator categories are the
/// standard library's (std::random_access_iterator_tag and so on), as in the game's EASTL.
///
/// The generated file had one explicit specialization per instantiation; these are the generic
/// templates they came from, with the code of the game's EASTL 1.05 iterator.h (EASTL/iterator.h).
/// The binary instantiates reverse_iterator for Fesl::TransactionState * and
/// Fesl::GameManagerQueuedPlayerImpl **, and distance() / advance() only for random access
/// iterators (pointers and DequeIterator); the PDB lines (158..548) show a longer file than the
/// game's.

#ifndef PLASMA_EASTL_ITERATOR_H
#define PLASMA_EASTL_ITERATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>
#include <iterator>

namespace plasma_eastl {

/// iterator_status_flag
///
/// What a container's validate_iterator() says about an iterator.
///
enum iterator_status_flag
{
    isf_none            = 0x00, ///< Not within the container at all.
    isf_valid           = 0x01, ///< Within the container (possibly at end()).
    isf_current         = 0x02, ///< Refers to the container's current contents (not a stale position).
    isf_can_dereference = 0x04  ///< Can be dereferenced (not end()).
};

///////////////////////////////////////////////////////////////////////
// iterator, iterator_traits
///////////////////////////////////////////////////////////////////////

/// iterator
///
/// Base class of iterators: provides the five types iterator_traits reads.
///
template <typename Category, typename T, typename Distance = ptrdiff_t, typename Pointer = T *, typename Reference = T &>
struct iterator
{
    typedef Category  iterator_category;
    typedef T         value_type;
    typedef Distance  difference_type;
    typedef Pointer   pointer;
    typedef Reference reference;
};

/// iterator_traits
///
/// The types of an iterator: the ones it defines itself or, for a pointer, those of a random
/// access iterator.
///
template <typename Iterator>
struct iterator_traits
{
    typedef typename Iterator::iterator_category iterator_category;
    typedef typename Iterator::value_type        value_type;
    typedef typename Iterator::difference_type   difference_type;
    typedef typename Iterator::pointer           pointer;
    typedef typename Iterator::reference         reference;
};

template <typename T>
struct iterator_traits<T *>
{
    typedef std::random_access_iterator_tag iterator_category;
    typedef T                               value_type;
    typedef ptrdiff_t                       difference_type;
    typedef T *                             pointer;
    typedef T &                             reference;
};

template <typename T>
struct iterator_traits<const T *>
{
    typedef std::random_access_iterator_tag iterator_category;
    typedef T                               value_type;
    typedef ptrdiff_t                       difference_type;
    typedef const T *                       pointer;
    typedef const T &                       reference;
};

///////////////////////////////////////////////////////////////////////
// reverse_iterator
///////////////////////////////////////////////////////////////////////

/// reverse_iterator
///
/// Walks a bidirectional or random access sequence backwards. A reverse_iterator made from
/// iterator i refers to the element before i: &*(reverse_iterator(i)) == &*(i - 1), because there
/// is always a position past the end of a sequence but not necessarily one before its beginning.
///
template <typename Iterator>
class reverse_iterator : public iterator<typename plasma_eastl::iterator_traits<Iterator>::iterator_category,
                                         typename plasma_eastl::iterator_traits<Iterator>::value_type,
                                         typename plasma_eastl::iterator_traits<Iterator>::difference_type,
                                         typename plasma_eastl::iterator_traits<Iterator>::pointer,
                                         typename plasma_eastl::iterator_traits<Iterator>::reference>
{
public:
    typedef Iterator                                                          iterator_type;
    typedef typename plasma_eastl::iterator_traits<Iterator>::pointer         pointer;
    typedef typename plasma_eastl::iterator_traits<Iterator>::reference       reference;
    typedef typename plasma_eastl::iterator_traits<Iterator>::difference_type difference_type;

protected:
    Iterator mIterator;

public:
    reverse_iterator()      // mIterator is value-initialized, which matters when Iterator is a pointer.
        : mIterator() { }

    // 0x832804D8: reverse_iterator<Fesl::TransactionState *>
    // 0x83340DF8: reverse_iterator<Fesl::GameManagerQueuedPlayerImpl * *>
    explicit reverse_iterator(iterator_type i)
        : mIterator(i) { }

    /// Converts from a reverse_iterator over another iterator type (iterator to const_iterator).
    template <typename U>
    reverse_iterator(const reverse_iterator<U> &ri)
        : mIterator(ri.base()) { }

    // 0x8334C458: reverse_iterator<Fesl::GameManagerQueuedPlayerImpl * *>
    iterator_type base() const
        { return mIterator; }

    // 0x8327A710: reverse_iterator<Fesl::TransactionState *>
    // 0x8333DB28: reverse_iterator<Fesl::GameManagerQueuedPlayerImpl * *>
    reference operator*() const
    {
        iterator_type i(mIterator);
        return *--i;
    }

    pointer operator->() const
        { return &(operator*()); }

    // 0x8333DB78: reverse_iterator<Fesl::GameManagerQueuedPlayerImpl * *>
    reverse_iterator &operator++()
        { --mIterator; return *this; }

    reverse_iterator operator++(int)
    {
        reverse_iterator ri(*this);
        --mIterator;
        return ri;
    }

    reverse_iterator &operator--()
        { ++mIterator; return *this; }

    reverse_iterator operator--(int)
    {
        reverse_iterator ri(*this);
        ++mIterator;
        return ri;
    }

    // 0x8333DBB8: reverse_iterator<Fesl::GameManagerQueuedPlayerImpl * *>
    reverse_iterator operator+(difference_type n) const
        { return reverse_iterator(mIterator - n); }

    reverse_iterator &operator+=(difference_type n)
        { mIterator -= n; return *this; }

    reverse_iterator operator-(difference_type n) const
        { return reverse_iterator(mIterator + n); }

    reverse_iterator &operator-=(difference_type n)
        { mIterator += n; return *this; }

    reference operator[](difference_type n) const
        { return mIterator[-n - 1]; }
};

// The comparisons take two iterator types so that a reverse_iterator and a const reverse_iterator
// of the same container compare (as container iterators and const_iterators do).

template <typename Iterator1, typename Iterator2>
inline bool operator==(const reverse_iterator<Iterator1> &a, const reverse_iterator<Iterator2> &b)
    { return a.base() == b.base(); }

template <typename Iterator1, typename Iterator2>
inline bool operator<(const reverse_iterator<Iterator1> &a, const reverse_iterator<Iterator2> &b)
    { return a.base() > b.base(); }

// 0x83349410: two reverse_iterator<Fesl::GameManagerQueuedPlayerImpl * *>
template <typename Iterator1, typename Iterator2>
inline bool operator!=(const reverse_iterator<Iterator1> &a, const reverse_iterator<Iterator2> &b)
    { return a.base() != b.base(); }

template <typename Iterator1, typename Iterator2>
inline bool operator>(const reverse_iterator<Iterator1> &a, const reverse_iterator<Iterator2> &b)
    { return a.base() < b.base(); }

template <typename Iterator1, typename Iterator2>
inline bool operator<=(const reverse_iterator<Iterator1> &a, const reverse_iterator<Iterator2> &b)
    { return a.base() >= b.base(); }

template <typename Iterator1, typename Iterator2>
inline bool operator>=(const reverse_iterator<Iterator1> &a, const reverse_iterator<Iterator2> &b)
    { return a.base() <= b.base(); }

template <typename Iterator1, typename Iterator2>
inline typename reverse_iterator<Iterator1>::difference_type
operator-(const reverse_iterator<Iterator1> &a, const reverse_iterator<Iterator2> &b)
    { return b.base() - a.base(); }

template <typename Iterator>
inline reverse_iterator<Iterator>
operator+(typename reverse_iterator<Iterator>::difference_type n, const reverse_iterator<Iterator> &a)
    { return reverse_iterator<Iterator>(a.base() - n); }

///////////////////////////////////////////////////////////////////////
// distance
///////////////////////////////////////////////////////////////////////

/// distance
///
/// The number of increments from \a first to \a last. Random access iterators subtract; any
/// other iterator is stepped through the range.
///
template <typename InputIterator>
inline typename plasma_eastl::iterator_traits<InputIterator>::difference_type
distance_impl(InputIterator first, InputIterator last, std::input_iterator_tag)
{
    typename plasma_eastl::iterator_traits<InputIterator>::difference_type n = 0;

    while (first != last)
    {
        ++first;
        ++n;
    }
    return n;
}

// 0x83289268: distance_impl<unsigned int const *> (and 42 more: pointers, DequeIterator)
template <typename RandomAccessIterator>
inline typename plasma_eastl::iterator_traits<RandomAccessIterator>::difference_type
distance_impl(RandomAccessIterator first, RandomAccessIterator last, std::random_access_iterator_tag)
{
    return last - first;
}

// 0x83284CA8: distance<unsigned int const *> (and 42 more)
template <typename InputIterator>
inline typename plasma_eastl::iterator_traits<InputIterator>::difference_type
distance(InputIterator first, InputIterator last)
{
    typedef typename plasma_eastl::iterator_traits<InputIterator>::iterator_category IC;

    return plasma_eastl::distance_impl(first, last, IC());
}

///////////////////////////////////////////////////////////////////////
// advance
///////////////////////////////////////////////////////////////////////

/// advance
///
/// Moves \a i by \a n positions: forward only for input iterators, either way for bidirectional
/// ones, in one step for random access ones.
///
template <typename InputIterator, typename Distance>
inline void advance_impl(InputIterator &i, Distance n, std::input_iterator_tag)
{
    while (n--)
        ++i;
}

template <typename BidirectionalIterator, typename Distance>
inline void advance_impl(BidirectionalIterator &i, Distance n, std::bidirectional_iterator_tag)
{
    if (n > 0)
    {
        while (n--)
            ++i;
    }
    else
    {
        while (n++)
            --i;
    }
}

// 0x832892A8: advance_impl<unsigned int const *,int> (and 42 more: pointers, DequeIterator)
template <typename RandomAccessIterator, typename Distance>
inline void advance_impl(RandomAccessIterator &i, Distance n, std::random_access_iterator_tag)
{
    i += n;
}

// 0x83284CF0: advance<unsigned int const *,int> (and 42 more)
template <typename InputIterator, typename Distance>
inline void advance(InputIterator &i, Distance n)
{
    typedef typename plasma_eastl::iterator_traits<InputIterator>::iterator_category IC;

    plasma_eastl::advance_impl(i, n, IC());
}

} // namespace plasma_eastl

#endif // PLASMA_EASTL_ITERATOR_H
