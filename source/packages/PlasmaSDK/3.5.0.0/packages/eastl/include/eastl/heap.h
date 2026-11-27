// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PlasmaSDK's copy of the EASTL heap algorithms (namespace plasma_eastl): an array kept in heap
/// order (each parent no less than its children), used by sort.h for partial_sort and for the
/// heap sort quick_sort falls back to.
///
/// The generated file had one explicit specialization per instantiation; these are the generic
/// templates they came from. The binary only instantiates the versions taking a compare function
/// (for Fesl::Owner * and Fesl::GameManagerQueuedPlayerImpl **, both through sort), so only those
/// are here. Their PDB line numbers (84..350) are those of the game's EASTL 1.05 heap.h, and the
/// code is the same: promote_heap and adjust_heap take the value by value, and make_heap hands
/// adjust_heap an unnamed copy of the parent entry (the PDB lists no local for it; the /Od code
/// copies the entry to a stack temporary first). /Od /RTCs codegen of all ten instantiations
/// matches the binary instruction for instruction.

#ifndef PLASMA_EASTL_HEAP_H
#define PLASMA_EASTL_HEAP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eastl/internal/config.h"
#include "eastl/iterator.h"

#include <stddef.h>

namespace plasma_eastl {

///////////////////////////////////////////////////////////////////////
// promote_heap (internal function)
///////////////////////////////////////////////////////////////////////

/// promote_heap
///
/// Moves a value in the heap from a given position upward until it is sorted correctly. It's
/// kind of like bubble-sort, except that instead of moving linearly from the back of a list to
/// the front, it moves from the bottom of the tree up the branches towards the top.
///
/// Takes a Compare(a, b) function (or function object) which returns true if a < b, e.g. the
/// standard 'less' comparison object. It must work equivalently to the compare function used to
/// make and maintain the heap.
///
// 0x8329B2D8: promote_heap<Fesl::Owner *,int,Fesl::Owner,bool (*)(Fesl::Owner const &,Fesl::Owner const &)>
// 0x833677F8: promote_heap<Fesl::GameManagerQueuedPlayerImpl * *,int,Fesl::GameManagerQueuedPlayerImpl *,bool (*)(Fesl::GameManagerQueuedPlayer *,Fesl::GameManagerQueuedPlayer *)>
template <typename RandomAccessIterator, typename Distance, typename T, typename Compare>
inline void promote_heap(RandomAccessIterator first, Distance topPosition, Distance position, T value, Compare compare)
{
    for (Distance parentPosition = (position - 1) >> 1;
         (position > topPosition) && compare(*(first + parentPosition), value);
         parentPosition = (position - 1) >> 1)
    {
        *(first + position) = *(first + parentPosition);
        position = parentPosition;
    }

    *(first + position) = value;
}

///////////////////////////////////////////////////////////////////////
// adjust_heap (internal function)
///////////////////////////////////////////////////////////////////////

/// adjust_heap
///
/// Given a position that has just been vacated, this function moves new values into that
/// vacated position appropriately. The value argument is an entry which will be inserted into
/// the heap after we move nodes into the positions that were vacated.
///
/// The Compare function must work equivalently to the compare function used to make and
/// maintain the heap.
///
// 0x8329ACE8: adjust_heap<Fesl::Owner *,int,Fesl::Owner,bool (*)(Fesl::Owner const &,Fesl::Owner const &)>
// 0x833652B0: adjust_heap<Fesl::GameManagerQueuedPlayerImpl * *,int,Fesl::GameManagerQueuedPlayerImpl *,bool (*)(Fesl::GameManagerQueuedPlayer *,Fesl::GameManagerQueuedPlayer *)>
template <typename RandomAccessIterator, typename Distance, typename T, typename Compare>
void adjust_heap(RandomAccessIterator first, Distance topPosition, Distance heapSize, Distance position, T value, Compare compare)
{
    Distance childPosition = (2 * position) + 2;

    for (; childPosition < heapSize; childPosition = (2 * childPosition) + 2)
    {
        if (compare(*(first + childPosition), *(first + (childPosition - 1))))    // Choose the larger of the two children.
            --childPosition;
        *(first + position) = *(first + childPosition);
        position = childPosition;
    }

    if (childPosition == heapSize)
    {
        *(first + position) = *(first + (childPosition - 1));
        position = childPosition - 1;
    }

    plasma_eastl::promote_heap<RandomAccessIterator, Distance, T, Compare>(first, topPosition, position, value, compare);
}

///////////////////////////////////////////////////////////////////////
// pop_heap
///////////////////////////////////////////////////////////////////////

/// pop_heap
///
/// Removes the first item from the heap (which is an array), and adjusts the heap so that the
/// highest priority item becomes the new first item.
///
/// Example usage:
///    vector<int> heap;
///
///    heap.push_back(2);
///    heap.push_back(3);
///    heap.push_back(1);
///    <use heap[0], which is the highest priority item in the heap>
///    pop_heap(heap.begin(), heap.end(), compare);  // Moves heap[0] to the back of the heap and adjusts the heap.
///    heap.pop_back();                              // Removes the value that was just at the top of the heap.
///
/// The Compare function must work equivalently to the compare function used to make and
/// maintain the heap.
///
// 0x8329B418: pop_heap<Fesl::Owner *,bool (*)(Fesl::Owner const &,Fesl::Owner const &)>
// 0x833678D8: pop_heap<Fesl::GameManagerQueuedPlayerImpl * *,bool (*)(Fesl::GameManagerQueuedPlayer *,Fesl::GameManagerQueuedPlayer *)>
template <typename RandomAccessIterator, typename Compare>
inline void pop_heap(RandomAccessIterator first, RandomAccessIterator last, Compare compare)
{
    typedef typename plasma_eastl::iterator_traits<RandomAccessIterator>::difference_type difference_type;
    typedef typename plasma_eastl::iterator_traits<RandomAccessIterator>::value_type      value_type;

    const value_type tempBottom(*(last - 1));
    *(last - 1) = *first;
    plasma_eastl::adjust_heap<RandomAccessIterator, difference_type, value_type, Compare>
                             (first, (difference_type)0, (difference_type)(last - first - 1), 0, tempBottom, compare);
}

///////////////////////////////////////////////////////////////////////
// make_heap
///////////////////////////////////////////////////////////////////////

/// make_heap
///
/// Given an array, this function converts it into heap format. The complexity is O(n), where n
/// is count of the range. The input range is not required to be in any order.
///
/// The Compare function must work equivalently to the compare function used to make and
/// maintain the heap.
///
// 0x8329ABF8: make_heap<Fesl::Owner *,bool (*)(Fesl::Owner const &,Fesl::Owner const &)>
// 0x83365200: make_heap<Fesl::GameManagerQueuedPlayerImpl * *,bool (*)(Fesl::GameManagerQueuedPlayer *,Fesl::GameManagerQueuedPlayer *)>
template <typename RandomAccessIterator, typename Compare>
void make_heap(RandomAccessIterator first, RandomAccessIterator last, Compare compare)
{
    typedef typename plasma_eastl::iterator_traits<RandomAccessIterator>::difference_type difference_type;
    typedef typename plasma_eastl::iterator_traits<RandomAccessIterator>::value_type      value_type;

    const difference_type heapSize = last - first;

    if (heapSize >= 2) // If there is anything to do... (we need this check because otherwise the math fails below).
    {
        difference_type parentPosition = ((heapSize - 2) >> 1) + 1; // We do the +1 because we decrement at the beginning of the loop.

        do
        {
            --parentPosition;
            plasma_eastl::adjust_heap<RandomAccessIterator, difference_type, value_type, Compare>
                                     (first, parentPosition, heapSize, parentPosition, value_type(*(first + parentPosition)), compare);
        }
        while (parentPosition != 0);
    }
}

///////////////////////////////////////////////////////////////////////
// sort_heap
///////////////////////////////////////////////////////////////////////

/// sort_heap
///
/// After the application if this algorithm, the range it was applied to is no longer a heap,
/// though it will be a reverse heap (smallest first). This is not a stable sort. The complexity
/// is at most O(n * log(n)), where n is count of the range.
///
/// The Compare function must work equivalently to the compare function used to make and
/// maintain the heap.
///
// 0x8329AE90: sort_heap<Fesl::Owner *,bool (*)(Fesl::Owner const &,Fesl::Owner const &)>
// 0x833653F0: sort_heap<Fesl::GameManagerQueuedPlayerImpl * *,bool (*)(Fesl::GameManagerQueuedPlayer *,Fesl::GameManagerQueuedPlayer *)>
template <typename RandomAccessIterator, typename Compare>
inline void sort_heap(RandomAccessIterator first, RandomAccessIterator last, Compare compare)
{
    for (; (last - first) > 1; --last)
        plasma_eastl::pop_heap<RandomAccessIterator, Compare>(first, last, compare);
}

} // namespace plasma_eastl

#endif // PLASMA_EASTL_HEAP_H
