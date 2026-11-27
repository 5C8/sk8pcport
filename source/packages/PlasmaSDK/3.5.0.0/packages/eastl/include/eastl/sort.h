// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PlasmaSDK's copy of the EASTL sorting algorithms (namespace plasma_eastl): sort, which maps to the
/// introspective quick_sort, with partial_sort and the insertion sorts it uses.
///
/// The generated file had one explicit specialization per instantiation; these are the generic
/// templates they came from. The binary only instantiates the versions taking a compare function
/// (for Fesl::Owner *, Fesl::GameManagerQueuedPlayerImpl ** and, insertion_sort only, the
/// achievement manager's list iterators), so only those are here. Their code is that of the game's
/// EASTL 1.05 sort.h; the PDB line numbers (143..752) show a longer file than the game's.

#ifndef PLASMA_EASTL_SORT_H
#define PLASMA_EASTL_SORT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "iterator.h"
#include "algorithm.h"
#include "heap.h"

namespace plasma_eastl {

/// insertion_sort
///
/// Implements the InsertionSort algorithm.
///
// 0x83299410: insertion_sort<Fesl::Owner *,bool (*)(Fesl::Owner const &,Fesl::Owner const &)> (and 6 more)
template <typename BidirectionalIterator, typename StrictWeakOrdering>
void insertion_sort(BidirectionalIterator first, BidirectionalIterator last, StrictWeakOrdering compare)
{
    typedef typename plasma_eastl::iterator_traits<BidirectionalIterator>::value_type value_type;

    if (first != last)
    {
        BidirectionalIterator iCurrent, iNext, iSorted = first;

        for (++iSorted; iSorted != last; ++iSorted)
        {
            const value_type temp(*iSorted);

            iNext = iCurrent = iSorted;

            for (--iCurrent; (iNext != first) && compare(temp, *iCurrent); --iNext, --iCurrent)
                *iNext = *iCurrent;

            *iNext = temp;
        }
    }
}

// We do the "introspection sort" variant of quick sort: a median-of-three quick sort whereby
// the recursion depth is limited to some value (after which it gives up on quick sort and
// switches to a heap sort) and whereby after a certain amount of sorting the algorithm stops
// doing quick-sort and finishes the sorting via a simple insertion sort.

static const int kQuickSortLimit = 28;  // For sorts of random arrays over 100 items, 28 - 32 have been found to be good numbers on VC++/Win32.

/// Log2
///
/// The integer base-2 logarithm of n (-1 for 0): the recursion limit of quick_sort is twice that.
///
// 0x83299298: Log2<int>
template <typename Size>
inline Size Log2(Size n)
{
    int i;
    for (i = 0; n; ++i)
        n >>= 1;
    return i - 1;
}

/// get_partition
///
/// Partitions [first, last) around pivotValue: returns the position from which on no element is
/// less than the pivot, before which none is greater. The pivot is a copy (passed by value),
/// because the sequence is changed.
///
// 0x8329A0B0: get_partition<Fesl::Owner *,Fesl::Owner,bool (*)(Fesl::Owner const &,Fesl::Owner const &)> (and 1 more)
template <typename RandomAccessIterator, typename T, typename Compare>
inline RandomAccessIterator get_partition(RandomAccessIterator first, RandomAccessIterator last, T pivotValue, Compare compare)
{
    for (; ; ++first)
    {
        while (compare(*first, pivotValue))
            ++first;
        --last;

        while (compare(pivotValue, *last))
            --last;

        if (first >= last)  // Random access iterators allow operator >=
            return first;

        plasma_eastl::iter_swap(first, last);
    }
}

/// insertion_sort_simple
///
/// The insertion sort that finishes quick_sort, not intended to be used by itself: it does not
/// check for the start of the range, because quick_sort only calls it where an element no
/// greater than any to its right lies before the range. There is a standalone insertion_sort
/// function.
///
// 0x832995A8: insertion_sort_simple<Fesl::Owner *,bool (*)(Fesl::Owner const &,Fesl::Owner const &)> (and 1 more)
template <typename RandomAccessIterator, typename Compare>
inline void insertion_sort_simple(RandomAccessIterator first, RandomAccessIterator last, Compare compare)
{
    for (RandomAccessIterator current = first; current != last; ++current)
    {
        typedef typename plasma_eastl::iterator_traits<RandomAccessIterator>::value_type value_type;

        RandomAccessIterator end(current), prev(current);
        const value_type     value(*current);

        for (--prev; compare(value, *prev); --end, --prev)  // No check for (prev >= first): see above.
            *end = *prev;

        *end = value;
    }
}

/// partial_sort
///
/// Puts the smallest (middle - first) elements of [first, last) into [first, middle) in sorted
/// order; the order of the rest is unspecified. A heap of [first, middle) keeps the largest of
/// the smallest at its top, to be replaced by any smaller element found after middle.
///
// 0x8329A190: partial_sort<Fesl::Owner *,bool (*)(Fesl::Owner const &,Fesl::Owner const &)> (and 1 more)
template <typename RandomAccessIterator, typename Compare>
inline void partial_sort(RandomAccessIterator first, RandomAccessIterator middle, RandomAccessIterator last, Compare compare)
{
    typedef typename plasma_eastl::iterator_traits<RandomAccessIterator>::difference_type difference_type;
    typedef typename plasma_eastl::iterator_traits<RandomAccessIterator>::value_type      value_type;

    plasma_eastl::make_heap<RandomAccessIterator, Compare>(first, middle, compare);

    for (RandomAccessIterator i = middle; i < last; ++i)
    {
        if (compare(*i, *first))
        {
            const value_type temp(*i);
            *i = *first;
            plasma_eastl::adjust_heap<RandomAccessIterator, difference_type, value_type, Compare>
                                     (first, difference_type(0), difference_type(middle - first), difference_type(0), temp, compare);
        }
    }

    plasma_eastl::sort_heap<RandomAccessIterator, Compare>(first, middle, compare);
}

/// quick_sort_impl
///
/// Partitions around the median of the first, middle and last elements, recursing into the
/// upper part and looping on the lower one, until the parts are no longer than kQuickSortLimit
/// (left for quick_sort's final insertion sort) or the recursion budget kRecursionCount is used
/// up, in which case the part is heap-sorted.
///
// 0x83299308: quick_sort_impl<Fesl::Owner *,int,bool (*)(Fesl::Owner const &,Fesl::Owner const &)> (and 1 more)
template <typename RandomAccessIterator, typename Size, typename Compare>
inline void quick_sort_impl(RandomAccessIterator first, RandomAccessIterator last, Size kRecursionCount, Compare compare)
{
    typedef typename iterator_traits<RandomAccessIterator>::value_type value_type;

    while (((last - first) > kQuickSortLimit) && (kRecursionCount > 0))
    {
        const RandomAccessIterator position(plasma_eastl::get_partition<RandomAccessIterator, value_type, Compare>(first, last, plasma_eastl::median<value_type, Compare>(*first, *(first + (last - first) / 2), *(last - 1), compare), compare));

        plasma_eastl::quick_sort_impl<RandomAccessIterator, Size, Compare>(position, last, --kRecursionCount, compare);
        last = position;
    }

    if (kRecursionCount == 0)
        plasma_eastl::partial_sort<RandomAccessIterator, Compare>(first, last, last, compare);
}

/// quick_sort
///
/// quick_sort sorts the elements in [first, last) into ascending order, meaning that if i and j
/// are any two valid iterators in [first, last) such that i precedes j, then *j is not less than
/// *i. quick_sort is not guaranteed to be stable: the relative order of equivalent elements is
/// not necessarily preserved.
///
/// We implement the "introspective" variation of quick-sort. This is considered to be the best
/// general-purpose variant, as it avoids worst-case behaviour and optimizes the final sorting
/// stage by switching to an insertion sort.
///
// 0x83298488: quick_sort<Fesl::Owner *,bool (*)(Fesl::Owner const &,Fesl::Owner const &)> (and 1 more)
template <typename RandomAccessIterator, typename Compare>
void quick_sort(RandomAccessIterator first, RandomAccessIterator last, Compare compare)
{
    typedef typename plasma_eastl::iterator_traits<RandomAccessIterator>::difference_type difference_type;

    if (first != last)
    {
        plasma_eastl::quick_sort_impl<RandomAccessIterator, difference_type, Compare>(first, last, 2 * plasma_eastl::Log2(last - first), compare);

        if ((last - first) > (difference_type)kQuickSortLimit)
        {
            plasma_eastl::insertion_sort<RandomAccessIterator, Compare>(first, first + kQuickSortLimit, compare);
            plasma_eastl::insertion_sort_simple<RandomAccessIterator, Compare>(first + kQuickSortLimit, last, compare);
        }
        else
            plasma_eastl::insertion_sort<RandomAccessIterator, Compare>(first, last, compare);
    }
}

/// sort
///
/// We simply use quick_sort. See quick_sort for details.
///
// 0x83295CB8: sort<Fesl::Owner *,bool (*)(Fesl::Owner const &,Fesl::Owner const &)> (and 1 more)
template <typename RandomAccessIterator, typename Compare>
inline void sort(RandomAccessIterator first, RandomAccessIterator last, Compare compare)
{
    plasma_eastl::quick_sort<RandomAccessIterator, Compare>(first, last, compare);
}

} // namespace plasma_eastl

#endif // PLASMA_EASTL_SORT_H
