// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EASTL sorting algorithms. Some of these are equivalent to std C++ sorting algorithms, while
/// others don't have equivalents in the C++ standard:
///    is_sorted
///    sort                  The implementation of this is simply mapped to quick_sort.
///    quick_sort            Introspective: median-of-three quick sort, heap sort past a
///                          recursion limit, insertion sort to finish.
///    partial_sort
///    insertion_sort
///    shell_sort
///    heap_sort
///    merge
///    merge_sort_buffer     Merge sort into a buffer the caller provides.
///    nth_element
///
/// The generated file had one explicit specialization per instantiation (194 functions of 18
/// templates in the binary); these are the generic templates they came from. This EASTL
/// version keeps Log2 and insertion_sort_simple in namespace eastl (later versions moved them to
/// eastl::Internal) and passes get_partition's pivot by value, as the binary symbols show.
/// is_sorted, merge without a compare, shell_sort, heap_sort and nth_element are not instantiated
/// in the binary; the PDB line numbers of the functions around them match the EASTL 1.x layout,
/// so they are kept from it. merge_sort and stable_sort (EASTL 1.x allocates their buffer with
/// helpers this version does not have) are left out: nothing in the binary uses them.

#ifndef EASTL_SORT_H
#define EASTL_SORT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/internal/config.h"
#include "EASTL/iterator.h"
#include "EASTL/algorithm.h"
#include "EASTL/functional.h"
#include "EASTL/heap.h"

namespace eastl {

///////////////////////////////////////////////////////////////////////
// is_sorted
///////////////////////////////////////////////////////////////////////

/// is_sorted
///
/// Returns true if the range [first, last) is sorted. An empty range is considered to be
/// sorted. To test if a range is reverse-sorted, use 'greater' as the comparison instead of
/// 'less'.
///
/// Example usage:
///    vector<int> intArray;
///    bool bIsSorted        = is_sorted(intArray.begin(), intArray.end());
///    bool bIsReverseSorted = is_sorted(intArray.begin(), intArray.end(), greater<int>());
///
template <typename ForwardIterator, typename StrictWeakOrdering>
bool is_sorted(ForwardIterator first, ForwardIterator last, StrictWeakOrdering compare)
{
    if (first != last)
    {
        ForwardIterator current = first;

        for (++current; current != last; first = current, ++current)
        {
            if (compare(*current, *first))
                return false;
        }
    }
    return true;
}

template <typename ForwardIterator>
inline bool is_sorted(ForwardIterator first, ForwardIterator last)
{
    typedef eastl::less<typename eastl::iterator_traits<ForwardIterator>::value_type> Less;

    return eastl::is_sorted<ForwardIterator, Less>(first, last, Less());
}

///////////////////////////////////////////////////////////////////////
// merge
///////////////////////////////////////////////////////////////////////

/// merge
///
/// Merges two sorted input ranges into a result sorted range. The merge is stable: no element
/// from the first range will be changed in order relative to other elements from the first
/// range, and on ties the element of the first range comes first.
///
// 0x8289F350: merge<tFocusLOD *,tFocusLOD *,tFocusLOD *,less<tFocusLOD> > (and 1 more)
template <typename InputIterator1, typename InputIterator2, typename OutputIterator, typename Compare>
OutputIterator merge(InputIterator1 first1, InputIterator1 last1, InputIterator2 first2, InputIterator2 last2, OutputIterator result, Compare compare)
{
    while ((first1 != last1) && (first2 != last2))
    {
        if (compare(*first2, *first1))
        {
            *result = *first2;
            ++first2;
        }
        else
        {
            *result = *first1;
            ++first1;
        }
        ++result;
    }

    return eastl::copy(first2, last2, eastl::copy(first1, last1, result));
}

template <typename InputIterator1, typename InputIterator2, typename OutputIterator>
inline OutputIterator merge(InputIterator1 first1, InputIterator1 last1, InputIterator2 first2, InputIterator2 last2, OutputIterator result)
{
    typedef eastl::less<typename eastl::iterator_traits<InputIterator1>::value_type> Less;

    return eastl::merge<InputIterator1, InputIterator2, OutputIterator, Less>
                       (first1, last1, first2, last2, result, Less());
}

///////////////////////////////////////////////////////////////////////
// insertion_sort
///////////////////////////////////////////////////////////////////////

/// insertion_sort
///
/// Implements the InsertionSort algorithm.
///
// 0x829B7230: insertion_sort<ChallengeRuntime::cActivity * *,Sk8::Challenge::ActivityUtils::SortByChallengeName> (and 18 more)
template <typename BidirectionalIterator, typename StrictWeakOrdering>
void insertion_sort(BidirectionalIterator first, BidirectionalIterator last, StrictWeakOrdering compare)
{
    typedef typename eastl::iterator_traits<BidirectionalIterator>::value_type value_type;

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

// 0x828CA990: insertion_sort<unsigned int *> (and 7 more); stripped libraries: 0x830F13D8: insertion_sort<Attrib::ExportManager::ExportPolicyPair *>
template <typename BidirectionalIterator>
void insertion_sort(BidirectionalIterator first, BidirectionalIterator last)
{
    typedef typename eastl::iterator_traits<BidirectionalIterator>::value_type value_type;

    if (first != last)
    {
        BidirectionalIterator iCurrent, iNext, iSorted = first;

        for (++iSorted; iSorted != last; ++iSorted)
        {
            const value_type temp(*iSorted);

            iNext = iCurrent = iSorted;

            for (--iCurrent; (iNext != first) && (temp < *iCurrent); --iNext, --iCurrent)
                *iNext = *iCurrent;

            *iNext = temp;
        }
    }
}

///////////////////////////////////////////////////////////////////////
// shell_sort
///////////////////////////////////////////////////////////////////////

/// shell_sort
///
/// Implements the ShellSort algorithm. This algorithm is a serious algorithm for larger data
/// sets, as reported by Sedgewick in his discussions on QuickSort. Note that shell_sort requires
/// a random access iterator, which usually means an array (eg. vector, deque). ShellSort has
/// good performance with presorted sequences. The term "shell" derives from the name of the
/// inventor, David Shell.
///
template <typename RandomAccessIterator, typename StrictWeakOrdering>
void shell_sort(RandomAccessIterator first, RandomAccessIterator last, StrictWeakOrdering compare)
{
    typedef typename eastl::iterator_traits<RandomAccessIterator>::difference_type difference_type;

    // We use the Knuth 'h' sequence below, as it is easy to calculate at runtime.

    if (first != last)
    {
        RandomAccessIterator iCurrent, iBack, iSorted, iInsertFirst;
        difference_type      nSize  = last - first;
        difference_type      nSpace = 1;    // nSpace is the 'h' value of the ShellSort algorithm.

        while (nSpace < nSize)
            nSpace = (nSpace * 3) + 1;      // The Knuth 'h' sequence: 1, 4, 13, 40, 121, 364, 1093, ...

        for (nSpace = (nSpace - 1) / 3; nSpace >= 1; nSpace = (nSpace - 1) / 3)
        {
            for (difference_type i = 0; i < nSpace; i++)
            {
                iInsertFirst = first + i;

                for (iSorted = iInsertFirst + nSpace; iSorted < last; iSorted += nSpace)
                {
                    iBack = iCurrent = iSorted;

                    for (iBack -= nSpace; (iCurrent != iInsertFirst) && compare(*iCurrent, *iBack); iCurrent = iBack, iBack -= nSpace)
                        eastl::iter_swap(iCurrent, iBack);
                }
            }
        }
    }
}

template <typename RandomAccessIterator>
inline void shell_sort(RandomAccessIterator first, RandomAccessIterator last)
{
    typedef eastl::less<typename eastl::iterator_traits<RandomAccessIterator>::value_type> Less;

    eastl::shell_sort<RandomAccessIterator, Less>(first, last, Less());
}

///////////////////////////////////////////////////////////////////////
// heap_sort
///////////////////////////////////////////////////////////////////////

/// heap_sort
///
/// Implements the HeapSort algorithm. Note that heap_sort requires a random access iterator,
/// which usually means an array (eg. vector, deque).
///
template <typename RandomAccessIterator, typename StrictWeakOrdering>
void heap_sort(RandomAccessIterator first, RandomAccessIterator last, StrictWeakOrdering compare)
{
    // We simply call our heap algorithms to do the work for us.
    eastl::make_heap<RandomAccessIterator, StrictWeakOrdering>(first, last, compare);
    eastl::sort_heap<RandomAccessIterator, StrictWeakOrdering>(first, last, compare);
}

template <typename RandomAccessIterator>
inline void heap_sort(RandomAccessIterator first, RandomAccessIterator last)
{
    typedef eastl::less<typename eastl::iterator_traits<RandomAccessIterator>::value_type> Less;

    eastl::heap_sort<RandomAccessIterator, Less>(first, last, Less());
}

///////////////////////////////////////////////////////////////////////
// merge_sort_buffer
///////////////////////////////////////////////////////////////////////

/// merge_sort_buffer
///
/// Implements the MergeSort algorithm with a user-supplied buffer. The input buffer must be
/// able to hold a number of items equal to 'last - first'. Note that merge_sort_buffer requires
/// a random access iterator, which usually means an array (eg. vector, deque).
///
/// This is the simple recursive merge sort (sort both halves, copy to the buffer, merge back)
/// with one level of recursion inlined: each half is sorted as two quarters merged into the
/// buffer, which saves the copy.
///
// 0x828A30A8: merge_sort_buffer<tFocusLOD *,tFocusLOD,less<tFocusLOD> > (and 1 more)
template <typename RandomAccessIterator, typename T, typename StrictWeakOrdering>
void merge_sort_buffer(RandomAccessIterator first, RandomAccessIterator last, T *pBuffer, StrictWeakOrdering compare)
{
    typedef typename eastl::iterator_traits<RandomAccessIterator>::difference_type difference_type;
    const difference_type nCount = last - first;

    if (nCount > 1)
    {
        const difference_type nMid = nCount / 2;
        RandomAccessIterator  half = first + nMid;

        if (nMid > 1)   // Sort the first half's quarters, merging them into the buffer.
        {
            const difference_type nQ1(nMid / 2);
            RandomAccessIterator  part(first + nQ1);

            eastl::merge_sort_buffer<RandomAccessIterator, T, StrictWeakOrdering>(first, part, pBuffer,       compare);
            eastl::merge_sort_buffer<RandomAccessIterator, T, StrictWeakOrdering>(part,  half, pBuffer + nQ1, compare);
            eastl::merge<RandomAccessIterator, RandomAccessIterator, T *, StrictWeakOrdering>
                        (first, part, part, half, pBuffer, compare);
        }
        else
            *pBuffer = *first;

        if ((nCount - nMid) > 1)    // The same for the second half.
        {
            const difference_type nQ3((nMid + nCount) / 2);
            RandomAccessIterator  part(first + nQ3);

            eastl::merge_sort_buffer<RandomAccessIterator, T, StrictWeakOrdering>(half, part, pBuffer + nMid, compare);
            eastl::merge_sort_buffer<RandomAccessIterator, T, StrictWeakOrdering>(part, last, pBuffer + nQ3,  compare);
            eastl::merge<RandomAccessIterator, RandomAccessIterator, T *, StrictWeakOrdering>
                        (half, part, part, last, pBuffer + nMid, compare);
        }
        else
            *(pBuffer + nMid) = *half;

        eastl::merge<T *, T *, RandomAccessIterator, StrictWeakOrdering>
                    (pBuffer, pBuffer + nMid, pBuffer + nMid, pBuffer + nCount, first, compare);
    }
}

// 0x828A7BB8: merge_sort_buffer<tFocusLOD *,tFocusLOD>
template <typename RandomAccessIterator, typename T>
inline void merge_sort_buffer(RandomAccessIterator first, RandomAccessIterator last, T *pBuffer)
{
    typedef eastl::less<typename eastl::iterator_traits<RandomAccessIterator>::value_type> Less;

    eastl::merge_sort_buffer<RandomAccessIterator, T, Less>(first, last, pBuffer, Less());
}

///////////////////////////////////////////////////////////////////////
// quick_sort
//
// We do the "introspection sort" variant of quick sort: a median-of-three quick sort whereby
// the recursion depth is limited to some value (after which it gives up on quick sort and
// switches to a heap sort) and whereby after a certain amount of sorting the algorithm stops
// doing quick-sort and finishes the sorting via a simple insertion sort.
///////////////////////////////////////////////////////////////////////

static const int kQuickSortLimit = 28;  // For sorts of random arrays over 100 items, 28 - 32 have been found to be good numbers on VC++/Win32.

/// Log2
///
/// The integer base-2 logarithm of n (-1 for 0): the recursion limit of quick_sort is twice that.
///
// 0x828CA960: Log2<int>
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
// 0x828F5490: get_partition<unsigned int *,unsigned int> (and 7 more); stripped libraries: 0x830F22B8: get_partition<Attrib::ExportManager::ExportPolicyPair *,Attrib::ExportManager::ExportPolicyPair>
template <typename RandomAccessIterator, typename T>
inline RandomAccessIterator get_partition(RandomAccessIterator first, RandomAccessIterator last, T pivotValue)
{
    for (; ; ++first)
    {
        while (*first < pivotValue)
            ++first;
        --last;

        while (pivotValue < *last)
            --last;

        if (first >= last)  // Random access iterators allow operator >=
            return first;

        eastl::iter_swap(first, last);
    }
}

// 0x829C9B20: get_partition<ChallengeRuntime::cActivity * *,ChallengeRuntime::cActivity *,Sk8::Challenge::ActivityUtils::SortByChallengeName> (and 18 more)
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

        if (first >= last)
            return first;

        eastl::iter_swap(first, last);
    }
}

/// insertion_sort_simple
///
/// The insertion sort that finishes quick_sort, not intended to be used by itself: it does not
/// check for the start of the range, because quick_sort only calls it where an element no
/// greater than any to its right lies before the range. There is a standalone insertion_sort
/// function.
///
// 0x828CAA00: insertion_sort_simple<unsigned int *> (and 7 more); stripped libraries: 0x830F1458: insertion_sort_simple<Attrib::ExportManager::ExportPolicyPair *>
template <typename RandomAccessIterator>
inline void insertion_sort_simple(RandomAccessIterator first, RandomAccessIterator last)
{
    for (RandomAccessIterator current = first; current != last; ++current)
    {
        typedef typename eastl::iterator_traits<RandomAccessIterator>::value_type value_type;

        RandomAccessIterator end(current), prev(current);
        const value_type     value(*current);

        for (--prev; value < *prev; --end, --prev)  // No check for (prev >= first): see above.
            *end = *prev;

        *end = value;
    }
}

// 0x829B72D8: insertion_sort_simple<ChallengeRuntime::cActivity * *,Sk8::Challenge::ActivityUtils::SortByChallengeName> (and 18 more)
template <typename RandomAccessIterator, typename Compare>
inline void insertion_sort_simple(RandomAccessIterator first, RandomAccessIterator last, Compare compare)
{
    for (RandomAccessIterator current = first; current != last; ++current)
    {
        typedef typename eastl::iterator_traits<RandomAccessIterator>::value_type value_type;

        RandomAccessIterator end(current), prev(current);
        const value_type     value(*current);

        for (--prev; compare(value, *prev); --end, --prev)
            *end = *prev;

        *end = value;
    }
}

///////////////////////////////////////////////////////////////////////
// partial_sort
///////////////////////////////////////////////////////////////////////

/// partial_sort
///
/// Puts the smallest (middle - first) elements of [first, last) into [first, middle) in sorted
/// order; the order of the rest is unspecified. A heap of [first, middle) keeps the largest of
/// the smallest at its top, to be replaced by any smaller element found after middle.
///
// 0x828F5500: partial_sort<unsigned int *> (and 7 more); stripped libraries: 0x830F2340: partial_sort<Attrib::ExportManager::ExportPolicyPair *>
template <typename RandomAccessIterator>
inline void partial_sort(RandomAccessIterator first, RandomAccessIterator middle, RandomAccessIterator last)
{
    typedef typename eastl::iterator_traits<RandomAccessIterator>::difference_type difference_type;
    typedef typename eastl::iterator_traits<RandomAccessIterator>::value_type      value_type;

    eastl::make_heap<RandomAccessIterator>(first, middle);

    for (RandomAccessIterator i = middle; i < last; ++i)
    {
        if (*i < *first)
        {
            const value_type temp(*i);
            *i = *first;
            eastl::adjust_heap<RandomAccessIterator, difference_type, value_type>
                              (first, difference_type(0), difference_type(middle - first), difference_type(0), temp);
        }
    }

    eastl::sort_heap<RandomAccessIterator>(first, middle);
}

// 0x829C9BF8: partial_sort<ChallengeRuntime::cActivity * *,Sk8::Challenge::ActivityUtils::SortByChallengeName> (and 18 more)
template <typename RandomAccessIterator, typename Compare>
inline void partial_sort(RandomAccessIterator first, RandomAccessIterator middle, RandomAccessIterator last, Compare compare)
{
    typedef typename eastl::iterator_traits<RandomAccessIterator>::difference_type difference_type;
    typedef typename eastl::iterator_traits<RandomAccessIterator>::value_type      value_type;

    eastl::make_heap<RandomAccessIterator, Compare>(first, middle, compare);

    for (RandomAccessIterator i = middle; i < last; ++i)
    {
        if (compare(*i, *first))
        {
            const value_type temp(*i);
            *i = *first;
            eastl::adjust_heap<RandomAccessIterator, difference_type, value_type, Compare>
                              (first, difference_type(0), difference_type(middle - first), difference_type(0), temp, compare);
        }
    }

    eastl::sort_heap<RandomAccessIterator, Compare>(first, middle, compare);
}

///////////////////////////////////////////////////////////////////////
// nth_element
///////////////////////////////////////////////////////////////////////

/// nth_element
///
/// Rearranges [first, last) so that the element at nth is the one that would be there if the
/// range were sorted, no element before it being greater and none after it less.
///
template <typename RandomAccessIterator>
inline void nth_element(RandomAccessIterator first, RandomAccessIterator nth, RandomAccessIterator last)
{
    typedef typename iterator_traits<RandomAccessIterator>::value_type value_type;

    while ((last - first) > 5)
    {
        const value_type           midValue(eastl::median<value_type>(*first, *(first + (last - first) / 2), *(last - 1)));
        const RandomAccessIterator midPos(eastl::get_partition<RandomAccessIterator, value_type>(first, last, midValue));

        if (midPos <= nth)
            first = midPos;
        else
            last = midPos;
    }

    eastl::insertion_sort<RandomAccessIterator>(first, last);
}

template <typename RandomAccessIterator, typename Compare>
inline void nth_element(RandomAccessIterator first, RandomAccessIterator nth, RandomAccessIterator last, Compare compare)
{
    typedef typename iterator_traits<RandomAccessIterator>::value_type value_type;

    while ((last - first) > 5)
    {
        const value_type           midValue(eastl::median<value_type, Compare>(*first, *(first + (last - first) / 2), *(last - 1), compare));
        const RandomAccessIterator midPos(eastl::get_partition<RandomAccessIterator, value_type, Compare>(first, last, midValue, compare));

        if (midPos <= nth)
            first = midPos;
        else
            last = midPos;
    }

    eastl::insertion_sort<RandomAccessIterator, Compare>(first, last, compare);
}

///////////////////////////////////////////////////////////////////////
// quick_sort
///////////////////////////////////////////////////////////////////////

/// quick_sort_impl
///
/// Partitions around the median of the first, middle and last elements, recursing into the
/// upper part and looping on the lower one, until the parts are no longer than kQuickSortLimit
/// (left for quick_sort's final insertion sort) or the recursion budget kRecursionCount is used
/// up, in which case the part is heap-sorted.
///
// 0x828F8510: quick_sort_impl<unsigned int *,int> (and 7 more); stripped libraries: 0x830F23E0: quick_sort_impl<Attrib::ExportManager::ExportPolicyPair *,int>
template <typename RandomAccessIterator, typename Size>
inline void quick_sort_impl(RandomAccessIterator first, RandomAccessIterator last, Size kRecursionCount)
{
    typedef typename iterator_traits<RandomAccessIterator>::value_type value_type;

    while (((last - first) > kQuickSortLimit) && (kRecursionCount > 0))
    {
        const RandomAccessIterator position(eastl::get_partition<RandomAccessIterator, value_type>(first, last, eastl::median<value_type>(*first, *(first + (last - first) / 2), *(last - 1))));

        eastl::quick_sort_impl<RandomAccessIterator, Size>(position, last, --kRecursionCount);
        last = position;
    }

    if (kRecursionCount == 0)
        eastl::partial_sort<RandomAccessIterator>(first, last, last);
}

// 0x829CDC70: quick_sort_impl<ChallengeRuntime::cActivity * *,int,Sk8::Challenge::ActivityUtils::SortByChallengeName> (and 18 more)
template <typename RandomAccessIterator, typename Size, typename Compare>
inline void quick_sort_impl(RandomAccessIterator first, RandomAccessIterator last, Size kRecursionCount, Compare compare)
{
    typedef typename iterator_traits<RandomAccessIterator>::value_type value_type;

    while (((last - first) > kQuickSortLimit) && (kRecursionCount > 0))
    {
        const RandomAccessIterator position(eastl::get_partition<RandomAccessIterator, value_type, Compare>(first, last, eastl::median<value_type, Compare>(*first, *(first + (last - first) / 2), *(last - 1), compare), compare));

        eastl::quick_sort_impl<RandomAccessIterator, Size, Compare>(position, last, --kRecursionCount, compare);
        last = position;
    }

    if (kRecursionCount == 0)
        eastl::partial_sort<RandomAccessIterator, Compare>(first, last, last, compare);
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
// 0x828FBD08: quick_sort<unsigned int *> (and 7 more); stripped libraries: 0x830F24A0: quick_sort<Attrib::ExportManager::ExportPolicyPair *>
template <typename RandomAccessIterator>
void quick_sort(RandomAccessIterator first, RandomAccessIterator last)
{
    typedef typename eastl::iterator_traits<RandomAccessIterator>::difference_type difference_type;

    if (first != last)
    {
        eastl::quick_sort_impl<RandomAccessIterator, difference_type>(first, last, 2 * eastl::Log2(last - first));

        // Only the first kQuickSortLimit elements can hold the minimum, so after them the unchecked
        // insertion_sort_simple is safe.
        if ((last - first) > (difference_type)kQuickSortLimit)
        {
            eastl::insertion_sort<RandomAccessIterator>(first, first + kQuickSortLimit);
            eastl::insertion_sort_simple<RandomAccessIterator>(first + kQuickSortLimit, last);
        }
        else
            eastl::insertion_sort<RandomAccessIterator>(first, last);
    }
}

// 0x829D0A48: quick_sort<ChallengeRuntime::cActivity * *,Sk8::Challenge::ActivityUtils::SortByChallengeName> (and 18 more)
template <typename RandomAccessIterator, typename Compare>
void quick_sort(RandomAccessIterator first, RandomAccessIterator last, Compare compare)
{
    typedef typename eastl::iterator_traits<RandomAccessIterator>::difference_type difference_type;

    if (first != last)
    {
        eastl::quick_sort_impl<RandomAccessIterator, difference_type, Compare>(first, last, 2 * eastl::Log2(last - first), compare);

        if ((last - first) > (difference_type)kQuickSortLimit)
        {
            eastl::insertion_sort<RandomAccessIterator, Compare>(first, first + kQuickSortLimit, compare);
            eastl::insertion_sort_simple<RandomAccessIterator, Compare>(first + kQuickSortLimit, last, compare);
        }
        else
            eastl::insertion_sort<RandomAccessIterator, Compare>(first, last, compare);
    }
}

///////////////////////////////////////////////////////////////////////
// sort
///////////////////////////////////////////////////////////////////////

/// sort
///
/// We simply use quick_sort. See quick_sort for details.
///
// 0x828FD5A8: sort<unsigned int *> (and 6 more)
template <typename RandomAccessIterator>
inline void sort(RandomAccessIterator first, RandomAccessIterator last)
{
    eastl::quick_sort<RandomAccessIterator>(first, last);
}

// 0x829D2DD0: sort<ChallengeRuntime::cActivity * *,Sk8::Challenge::ActivityUtils::SortByChallengeName> (and 18 more)
template <typename RandomAccessIterator, typename Compare>
inline void sort(RandomAccessIterator first, RandomAccessIterator last, Compare compare)
{
    eastl::quick_sort<RandomAccessIterator, Compare>(first, last, compare);
}

} // namespace eastl

#endif // EASTL_SORT_H
