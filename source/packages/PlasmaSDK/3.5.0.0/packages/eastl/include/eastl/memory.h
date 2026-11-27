// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PlasmaSDK's EASTL (namespace plasma_eastl): the uninitialized memory algorithms, which construct
/// copies into raw memory as the containers do when they grow. Each picks, from the type traits,
/// between the plain copy()/fill_n() (for types with trivial assignment, which then become memmove
/// and the like) and placement new per element.
///
/// PlasmaSDK bundles its own copy of EASTL, built into its own namespace; this file is the same
/// code as the game's EASTL 1.05 memory.h (the PDB lines of the two differ by a constant 6).

#ifndef PLASMA_EASTL_MEMORY_H
#define PLASMA_EASTL_MEMORY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eastl/algorithm.h"
#include "eastl/iterator.h"
#include "eastl/type_traits.h"
#include "eastl/internal/generic_iterator.h"

#include <stddef.h>
#include <new>

namespace plasma_eastl {

// Exceptions are disabled in this build, so the element-wise versions below have no clean-up of
// partially constructed ranges.

///////////////////////////////////////////////////////////////////////
// uninitialized_copy
///////////////////////////////////////////////////////////////////////

// 0x83299B68: uninitialized_copy_impl<generic_iterator<Fesl::AssociationManagerListener * *,void>,generic_iterator<Fesl::AssociationManagerListener * *,void> > (and 25 more)
template <typename InputIterator, typename ForwardIterator>
inline ForwardIterator uninitialized_copy_impl(InputIterator first, InputIterator last, ForwardIterator dest, true_type)
{
    return plasma_eastl::copy(first, last, dest);  // copy() in turn uses memmove for POD types
}

// 0x8328B070: uninitialized_copy_impl<generic_iterator<Fesl::DelayedFunctor *,void>,generic_iterator<Fesl::DelayedFunctor *,void> > (and 36 more)
template <typename InputIterator, typename ForwardIterator>
inline ForwardIterator uninitialized_copy_impl(InputIterator first, InputIterator last, ForwardIterator dest, false_type)
{
    typedef typename plasma_eastl::iterator_traits<ForwardIterator>::value_type value_type;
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
// 0x83364E88: uninitialized_copy<DequeIterator<Fesl::TypedParameters *,Fesl::TypedParameters * *,Fesl::TypedParameters * &,64>,DequeIterator<...> >
template <typename InputIterator, typename ForwardIterator>
inline ForwardIterator uninitialized_copy(InputIterator first, InputIterator last, ForwardIterator result)
{
    typedef typename plasma_eastl::iterator_traits<ForwardIterator>::value_type value_type;

    // has_trivial_assign is not quite the property wanted (this constructs, it does not assign),
    // but a type with trivial assignment is taken to have a trivial copy constructor as well.
    return plasma_eastl::uninitialized_copy_impl(first, last, result, has_trivial_assign<value_type>());
}

/// uninitialized_copy_ptr
///
/// uninitialized_copy for pointers: wrapped in generic_iterators, which copy() then unwraps
/// again to take the memmove path. The vectors use it to move their elements to new memory.
///
// 0x83288138: uninitialized_copy_ptr<Fesl::DelayedFunctor *,Fesl::DelayedFunctor *,Fesl::DelayedFunctor *> (and 61 more)
template <typename First, typename Last, typename Result>
inline Result uninitialized_copy_ptr(First first, Last last, Result result)
{
    typedef typename plasma_eastl::iterator_traits<generic_iterator<Result, void> >::value_type value_type;

    const generic_iterator<Result, void> i(plasma_eastl::uninitialized_copy_impl(generic_iterator<First, void>(first),
                                                                                 generic_iterator<Last, void>(last),
                                                                                 generic_iterator<Result, void>(result),
                                                                                 has_trivial_assign<value_type>()));
    return i.base();
}

///////////////////////////////////////////////////////////////////////
// uninitialized_fill
///////////////////////////////////////////////////////////////////////

template <typename ForwardIterator, typename T>
inline void uninitialized_fill_impl(ForwardIterator first, ForwardIterator last, const T &value, true_type)
{
    plasma_eastl::fill(first, last, value);
}

template <typename ForwardIterator, typename T>
void uninitialized_fill_impl(ForwardIterator first, ForwardIterator last, const T &value, false_type)
{
    typedef typename plasma_eastl::iterator_traits<ForwardIterator>::value_type value_type;
    ForwardIterator currentDest(first);

    for (; currentDest != last; ++currentDest)
        ::new(&*currentDest) value_type(value);
}

/// uninitialized_fill
///
/// Copy-constructs value into every element of the raw memory [first, last).
///
template <typename ForwardIterator, typename T>
inline void uninitialized_fill(ForwardIterator first, ForwardIterator last, const T &value)
{
    typedef typename plasma_eastl::iterator_traits<ForwardIterator>::value_type value_type;

    plasma_eastl::uninitialized_fill_impl(first, last, value, has_trivial_assign<value_type>());
}

/// uninitialized_fill_ptr
///
/// uninitialized_fill for pointers, through generic_iterator (see uninitialized_copy_ptr).
///
template <typename T>
inline void uninitialized_fill_ptr(T *first, T *last, const T &value)
{
    typedef typename plasma_eastl::iterator_traits<generic_iterator<T *, void> >::value_type value_type;

    plasma_eastl::uninitialized_fill_impl(generic_iterator<T *, void>(first), generic_iterator<T *, void>(last), value, has_trivial_assign<value_type>());
}

///////////////////////////////////////////////////////////////////////
// uninitialized_fill_n
///////////////////////////////////////////////////////////////////////

// 0x83363968: uninitialized_fill_n_impl<generic_iterator<Fesl::GameManagerPlayerImpl * *,void>,unsigned int,Fesl::GameManagerPlayerImpl *>
template <typename ForwardIterator, typename Count, typename T>
inline void uninitialized_fill_n_impl(ForwardIterator first, Count n, const T &value, true_type)
{
    plasma_eastl::fill_n(first, n, value);
}

template <typename ForwardIterator, typename Count, typename T>
void uninitialized_fill_n_impl(ForwardIterator first, Count n, const T &value, false_type)
{
    typedef typename plasma_eastl::iterator_traits<ForwardIterator>::value_type value_type;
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
    typedef typename plasma_eastl::iterator_traits<ForwardIterator>::value_type value_type;

    plasma_eastl::uninitialized_fill_n_impl(first, n, value, has_trivial_assign<value_type>());
}

/// uninitialized_fill_n_ptr
///
/// uninitialized_fill_n for pointers, through generic_iterator (see uninitialized_copy_ptr).
///
// 0x8335F120: uninitialized_fill_n_ptr<Fesl::GameManagerPlayerImpl *,unsigned int>
template <typename T, typename Count>
inline void uninitialized_fill_n_ptr(T *first, Count n, const T &value)
{
    typedef typename plasma_eastl::iterator_traits<generic_iterator<T *, void> >::value_type value_type;

    plasma_eastl::uninitialized_fill_n_impl(generic_iterator<T *, void>(first), n, value, has_trivial_assign<value_type>());
}

///////////////////////////////////////////////////////////////////////
// Combinations, for containers that insert into the middle
///////////////////////////////////////////////////////////////////////

/// uninitialized_copy_fill
///
/// Copies [first1, last1) into the raw memory at first2, then fills the rest of [first2, last2)
/// with value.
///
template <typename InputIterator, typename ForwardIterator, typename T>
inline void uninitialized_copy_fill(InputIterator first1, InputIterator last1, ForwardIterator first2, ForwardIterator last2, const T &value)
{
    const ForwardIterator mid(plasma_eastl::uninitialized_copy(first1, last1, first2));

    plasma_eastl::uninitialized_fill(mid, last2, value);
}

/// uninitialized_fill_copy
///
/// Fills the raw memory [result, mid) with value, then copies [first, last) after it; returns the
/// end of the copied range.
///
template <typename ForwardIterator, typename T, typename InputIterator>
inline ForwardIterator uninitialized_fill_copy(ForwardIterator result, ForwardIterator mid, const T &value, InputIterator first, InputIterator last)
{
    plasma_eastl::uninitialized_fill(result, mid, value);

    return plasma_eastl::uninitialized_copy(first, last, mid);
}

/// uninitialized_copy_copy
///
/// Copies [first1, last1) and then [first2, last2) into the raw memory at result; returns the end
/// of the constructed range. (deque uses it when it inserts a range.)
///
// 0x83364F70: uninitialized_copy_copy<DequeIterator<Fesl::TypedParameters *,Fesl::TypedParameters * *,Fesl::TypedParameters * &,64>,DequeIterator<...>,DequeIterator<...> >
template <typename InputIterator1, typename InputIterator2, typename ForwardIterator>
inline ForwardIterator uninitialized_copy_copy(InputIterator1 first1, InputIterator1 last1, InputIterator2 first2, InputIterator2 last2, ForwardIterator result)
{
    const ForwardIterator mid(plasma_eastl::uninitialized_copy(first1, last1, result));

    return plasma_eastl::uninitialized_copy(first2, last2, mid);
}

} // namespace plasma_eastl

#endif // PLASMA_EASTL_MEMORY_H
