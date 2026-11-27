// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EASTL iterators: the iterator base class and iterator_traits, reverse_iterator,
/// back_insert_iterator, and distance() / advance(). The iterator categories are the standard
/// library's (EASTL_ITC_NS is std in this configuration).

#ifndef EASTL_ITERATOR_H
#define EASTL_ITERATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>
#include <iterator>

namespace eastl {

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
class reverse_iterator : public iterator<typename eastl::iterator_traits<Iterator>::iterator_category,
                                         typename eastl::iterator_traits<Iterator>::value_type,
                                         typename eastl::iterator_traits<Iterator>::difference_type,
                                         typename eastl::iterator_traits<Iterator>::pointer,
                                         typename eastl::iterator_traits<Iterator>::reference>
{
public:
    typedef Iterator                                                   iterator_type;
    typedef typename eastl::iterator_traits<Iterator>::pointer         pointer;
    typedef typename eastl::iterator_traits<Iterator>::reference       reference;
    typedef typename eastl::iterator_traits<Iterator>::difference_type difference_type;

protected:
    Iterator mIterator;

public:
    reverse_iterator()      // mIterator is value-initialized, which matters when Iterator is a pointer.
        : mIterator() { }

    // 0x82A3DD78: reverse_iterator<ring_buffer_iterator<BreadCrumbManager::tBreadCrumb, const tBreadCrumb *, const tBreadCrumb &, xvector<tBreadCrumb, 42, 1> > >
    explicit reverse_iterator(iterator_type i)
        : mIterator(i) { }

    /// Converts from a reverse_iterator over another iterator type (iterator to const_iterator).
    // 0x82A46C68: const ring_buffer_iterator of tBreadCrumb from the non-const one
    template <typename U>
    reverse_iterator(const reverse_iterator<U> &ri)
        : mIterator(ri.base()) { }

    // 0x82A3DD88: reverse_iterator<const ring_buffer_iterator of tBreadCrumb>
    iterator_type base() const
        { return mIterator; }

    // 0x82A46A20: reverse_iterator<const ring_buffer_iterator of tBreadCrumb>
    reference operator*() const
    {
        iterator_type i(mIterator);
        return *--i;
    }

    pointer operator->() const
        { return &(operator*()); }

    // 0x82A46A60: reverse_iterator<const ring_buffer_iterator of tBreadCrumb>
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

// 0x82A425A8: two reverse_iterator<const ring_buffer_iterator of tBreadCrumb>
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
// back_insert_iterator
///////////////////////////////////////////////////////////////////////

/// back_insert_iterator
///
/// An output iterator that appends: assigning a value to it calls push_back on the container.
///
template <typename Container>
class back_insert_iterator : public iterator<std::output_iterator_tag, void, void, void, void>
{
public:
    typedef Container                           container_type;
    typedef typename Container::const_reference const_reference;

protected:
    Container &container;

public:
    // 0x82A8A448: back_insert_iterator<fixed_vector<EA::Jobs::JobMetrics,1000,1,allocator> >
    explicit back_insert_iterator(Container &x)
        : container(x) { }

    // 0x82A8D270: back_insert_iterator<fixed_vector<EA::Jobs::JobMetrics,1000,1,allocator> >
    back_insert_iterator &operator=(const_reference value)
        { container.push_back(value); return *this; }

    // 0x82A8A6F8: back_insert_iterator<fixed_vector<EA::Jobs::JobMetrics,1000,1,allocator> >
    back_insert_iterator &operator*()
        { return *this; }

    // 0x82A8A700: back_insert_iterator<fixed_vector<EA::Jobs::JobMetrics,1000,1,allocator> >
    back_insert_iterator &operator++()
        { return *this; } // This is by design: the position is always the container's end.

    back_insert_iterator operator++(int)
        { return *this; } // This is by design.
};

/// back_inserter
///
/// Creates a back_insert_iterator for \a x.
///
// 0x82A8AC38: back_inserter<fixed_vector<EA::Jobs::JobMetrics,1000,1,allocator> >
template <typename Container>
inline back_insert_iterator<Container> back_inserter(Container &x)
    { return back_insert_iterator<Container>(x); }

///////////////////////////////////////////////////////////////////////
// distance
///////////////////////////////////////////////////////////////////////

/// distance
///
/// The number of increments from \a first to \a last. Random access iterators subtract; any
/// other iterator is stepped through the range.
///
// 0x82A43318: hashtable_iterator<pair<Util::FastString<36> const ,float>,1,0>
template <typename InputIterator>
inline typename eastl::iterator_traits<InputIterator>::difference_type
distance_impl(InputIterator first, InputIterator last, std::input_iterator_tag)
{
    typename eastl::iterator_traits<InputIterator>::difference_type n = 0;

    while (first != last)
    {
        ++first;
        ++n;
    }
    return n;
}

// 0x828417C0: Anim::AnimTree::PhaseBlend::ValuePointer *
// 0x830EAED8: distance_impl<Attrib::Definition const *>, 0x830F1580: distance_impl<Attrib::ExportManager::ExportPolicyPair *> (stripped libraries)
template <typename RandomAccessIterator>
inline typename eastl::iterator_traits<RandomAccessIterator>::difference_type
distance_impl(RandomAccessIterator first, RandomAccessIterator last, std::random_access_iterator_tag)
{
    return last - first;
}

// 0x82849778: Anim::AnimTree::PhaseBlend::ValuePointer *
// 0x830EB3F8: distance<Attrib::Definition const *>, 0x830F17D8: distance<Attrib::ExportManager::ExportPolicyPair *> (stripped libraries)
template <typename InputIterator>
inline typename eastl::iterator_traits<InputIterator>::difference_type
distance(InputIterator first, InputIterator last)
{
    typedef typename eastl::iterator_traits<InputIterator>::iterator_category IC;

    return eastl::distance_impl(first, last, IC());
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

// 0x82B93650: rbtree_iterator<Sk8::util::tListProxy<Pathogen::PathCellProxy>, const ... *, const ... &>, int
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

// 0x828417D0: Anim::AnimTree::PhaseBlend::ValuePointer *, int
// 0x830EAEF8: advance_impl<Attrib::Definition const *,int>, 0x830F1590: advance_impl<Attrib::ExportManager::ExportPolicyPair *,int> (stripped libraries)
template <typename RandomAccessIterator, typename Distance>
inline void advance_impl(RandomAccessIterator &i, Distance n, std::random_access_iterator_tag)
{
    i += n;
}

// 0x82849788: Anim::AnimTree::PhaseBlend::ValuePointer *, int
// 0x830EB418: advance<Attrib::Definition const *,int>, 0x830F17E8: advance<Attrib::ExportManager::ExportPolicyPair *,int> (stripped libraries)
template <typename InputIterator, typename Distance>
inline void advance(InputIterator &i, Distance n)
{
    typedef typename eastl::iterator_traits<InputIterator>::iterator_category IC;

    eastl::advance_impl(i, n, IC());
}

} // namespace eastl

#endif // EASTL_ITERATOR_H
