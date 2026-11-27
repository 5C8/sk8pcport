// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EASTL uninitialized memory algorithms: construct copies into raw memory, as the containers do
/// when they grow. Each picks, from the type traits, between the plain copy()/fill() (for types
/// with trivial assignment, which then become memmove and the like) and placement new per element.

#ifndef EASTL_MEMORY_H
#define EASTL_MEMORY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/algorithm.h"
#include "EASTL/iterator.h"
#include "EASTL/type_traits.h"
#include "EASTL/internal/generic_iterator.h"

#include <stddef.h>
#include <new>

namespace eastl {

// Exceptions are disabled in this build, so the element-wise versions below have no clean-up of
// partially constructed ranges.

///////////////////////////////////////////////////////////////////////
// uninitialized_copy
///////////////////////////////////////////////////////////////////////

// 0x827E6110: uninitialized_copy_impl<generic_iterator<Hermes::_h_HHANDLER__ * *,void>,generic_iterator<Hermes::_h_HHANDLER__ * *,void> >
// 0x830E84E0: uninitialized_copy_impl<generic_iterator<Attrib::TypeDesc const * *,void>,generic_iterator<Attrib::TypeDesc const * *,void> > (stripped libraries)
template <typename InputIterator, typename ForwardIterator>
inline ForwardIterator uninitialized_copy_impl(InputIterator first, InputIterator last, ForwardIterator dest, true_type)
{
    return eastl::copy(first, last, dest);  // copy() in turn uses memmove for POD types
}

// 0x8280AD88: uninitialized_copy_impl<generic_iterator<Sk8::AIPath::AIPathID *,void>,generic_iterator<Sk8::AIPath::AIPathID *,void> >
template <typename InputIterator, typename ForwardIterator>
inline ForwardIterator uninitialized_copy_impl(InputIterator first, InputIterator last, ForwardIterator dest, false_type)
{
    typedef typename eastl::iterator_traits<ForwardIterator>::value_type value_type;
    ForwardIterator currentDest(dest);

    for (; first != last; ++first, ++currentDest)
        ::new(&*currentDest) value_type(*first);

    return currentDest;
}

/// uninitialized_copy
///
/// Copy-constructs the elements of [first, last) into the raw memory at result; returns the end
/// of the constructed range.
///
// 0x82CEB5B8: uninitialized_copy<DequeIterator<unsigned int,unsigned int *,unsigned int &,64>,DequeIterator<unsigned int,unsigned int *,unsigned int &,64> >
template <typename InputIterator, typename ForwardIterator>
inline ForwardIterator uninitialized_copy(InputIterator first, InputIterator last, ForwardIterator result)
{
    typedef typename eastl::iterator_traits<ForwardIterator>::value_type value_type;

    // has_trivial_assign is not quite the property wanted (this constructs, it does not assign),
    // but a type with trivial assignment is taken to have a trivial copy constructor as well.
    return eastl::uninitialized_copy_impl(first, last, result, has_trivial_assign<value_type>());
}

/// uninitialized_copy_ptr
///
/// uninitialized_copy for pointers: wrapped in generic_iterators, which copy() then unwraps
/// again to take the memmove path.
///
// 0x827E6E98: uninitialized_copy_ptr<Hermes::_h_HHANDLER__ * *,Hermes::_h_HHANDLER__ * *,Hermes::_h_HHANDLER__ * *>
// 0x830E88B8: uninitialized_copy_ptr<Attrib::TypeDesc const * *,Attrib::TypeDesc const * *,Attrib::TypeDesc const * *> (stripped libraries)
template <typename First, typename Last, typename Result>
inline Result uninitialized_copy_ptr(First first, Last last, Result result)
{
    typedef typename eastl::iterator_traits<generic_iterator<Result, void> >::value_type value_type;

    const generic_iterator<Result, void> i(eastl::uninitialized_copy_impl(generic_iterator<First, void>(first),
                                                                          generic_iterator<Last, void>(last),
                                                                          generic_iterator<Result, void>(result),
                                                                          has_trivial_assign<value_type>()));
    return i.base();
}

///////////////////////////////////////////////////////////////////////
// uninitialized_fill
///////////////////////////////////////////////////////////////////////

// 0x82CD5098: uninitialized_fill_impl<DequeIterator<unsigned int,unsigned int *,unsigned int &,64>,unsigned int>
template <typename ForwardIterator, typename T>
inline void uninitialized_fill_impl(ForwardIterator first, ForwardIterator last, const T &value, true_type)
{
    eastl::fill(first, last, value);
}

// 0x82A1C958: uninitialized_fill_impl<pair<float,float> *,pair<float,float> >
template <typename ForwardIterator, typename T>
void uninitialized_fill_impl(ForwardIterator first, ForwardIterator last, const T &value, false_type)
{
    typedef typename eastl::iterator_traits<ForwardIterator>::value_type value_type;
    ForwardIterator currentDest(first);

    for (; currentDest != last; ++currentDest)
        ::new(&*currentDest) value_type(value);
}

/// uninitialized_fill
///
/// Copy-constructs value into every element of the raw memory [first, last).
///
// 0x82A23C40: uninitialized_fill<pair<float,float> *,pair<float,float> >
template <typename ForwardIterator, typename T>
inline void uninitialized_fill(ForwardIterator first, ForwardIterator last, const T &value)
{
    typedef typename eastl::iterator_traits<ForwardIterator>::value_type value_type;

    eastl::uninitialized_fill_impl(first, last, value, has_trivial_assign<value_type>());
}

/// uninitialized_fill_ptr
///
/// uninitialized_fill for pointers, through generic_iterator (see uninitialized_copy_ptr).
///
template <typename T>
inline void uninitialized_fill_ptr(T *first, T *last, const T &value)
{
    typedef typename eastl::iterator_traits<generic_iterator<T *, void> >::value_type value_type;

    eastl::uninitialized_fill_impl(generic_iterator<T *, void>(first), generic_iterator<T *, void>(last), value, has_trivial_assign<value_type>());
}

///////////////////////////////////////////////////////////////////////
// uninitialized_fill_n
///////////////////////////////////////////////////////////////////////

// 0x8289FC08: uninitialized_fill_n_impl<generic_iterator<cGameStream * *,void>,unsigned int,cGameStream *>
template <typename ForwardIterator, typename Count, typename T>
inline void uninitialized_fill_n_impl(ForwardIterator first, Count n, const T &value, true_type)
{
    eastl::fill_n(first, n, value);
}

// 0x8284A3F0: uninitialized_fill_n_impl<generic_iterator<PoolStack<Anim::AnimTree::Animation> *,void>,unsigned int,PoolStack<Anim::AnimTree::Animation> >
template <typename ForwardIterator, typename Count, typename T>
void uninitialized_fill_n_impl(ForwardIterator first, Count n, const T &value, false_type)
{
    typedef typename eastl::iterator_traits<ForwardIterator>::value_type value_type;
    ForwardIterator currentDest(first);

    for (; n > 0; --n, ++currentDest)
        ::new(&*currentDest) value_type(value);
}

/// uninitialized_fill_n
///
/// Copy-constructs value into the n elements of raw memory starting at first.
///
template <typename ForwardIterator, typename Count, typename T>
inline void uninitialized_fill_n(ForwardIterator first, Count n, const T &value)
{
    typedef typename eastl::iterator_traits<ForwardIterator>::value_type value_type;

    eastl::uninitialized_fill_n_impl(first, n, value, has_trivial_assign<value_type>());
}

/// uninitialized_fill_n_ptr
///
/// uninitialized_fill_n for pointers, through generic_iterator (see uninitialized_copy_ptr).
///
// 0x8284DEF0: uninitialized_fill_n_ptr<PoolStack<Anim::AnimTree::Animation>,unsigned int>
template <typename T, typename Count>
inline void uninitialized_fill_n_ptr(T *first, Count n, const T &value)
{
    typedef typename eastl::iterator_traits<generic_iterator<T *, void> >::value_type value_type;

    eastl::uninitialized_fill_n_impl(generic_iterator<T *, void>(first), n, value, has_trivial_assign<value_type>());
}

///////////////////////////////////////////////////////////////////////
// Combinations, for containers that insert into the middle
///////////////////////////////////////////////////////////////////////

/// uninitialized_copy_fill
///
/// Copies [first1, last1) into the raw memory at first2, then fills the rest of [first2, last2)
/// with value.
///
// 0x82CEC348: uninitialized_copy_fill<DequeIterator<unsigned int,unsigned int *,unsigned int &,64>,DequeIterator<...>,unsigned int>
template <typename InputIterator, typename ForwardIterator, typename T>
inline void uninitialized_copy_fill(InputIterator first1, InputIterator last1, ForwardIterator first2, ForwardIterator last2, const T &value)
{
    const ForwardIterator mid(eastl::uninitialized_copy(first1, last1, first2));

    eastl::uninitialized_fill(mid, last2, value);
}

/// uninitialized_fill_copy
///
/// Fills the raw memory [result, mid) with value, then copies [first, last) after it; returns the
/// end of the copied range.
///
// 0x82CEC490: uninitialized_fill_copy<DequeIterator<unsigned int,unsigned int *,unsigned int &,64>,unsigned int,DequeIterator<...> >
template <typename ForwardIterator, typename T, typename InputIterator>
inline ForwardIterator uninitialized_fill_copy(ForwardIterator result, ForwardIterator mid, const T &value, InputIterator first, InputIterator last)
{
    eastl::uninitialized_fill(result, mid, value);

    return eastl::uninitialized_copy(first, last, mid);
}

/// uninitialized_copy_copy
///
/// Copies [first1, last1) and then [first2, last2) into the raw memory at result; returns the end
/// of the constructed range.
///
template <typename InputIterator1, typename InputIterator2, typename ForwardIterator>
inline ForwardIterator uninitialized_copy_copy(InputIterator1 first1, InputIterator1 last1, InputIterator2 first2, InputIterator2 last2, ForwardIterator result)
{
    const ForwardIterator mid(eastl::uninitialized_copy(first1, last1, result));

    return eastl::uninitialized_copy(first2, last2, mid);
}

} // namespace eastl

#endif // EASTL_MEMORY_H
