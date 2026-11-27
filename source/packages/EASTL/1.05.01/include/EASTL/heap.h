// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EASTL heap algorithms, much like the std C++ ones: an array kept in heap order (each parent
/// no less than its children), the basis of priority queues and of heap_sort/partial_sort.
///
/// The publicly usable functions are:
///    push_heap     -- Adds an entry to a heap.                 Same as C++ std::push_heap.
///    pop_heap      -- Removes the top entry from a heap.       Same as C++ std::pop_heap.
///    make_heap     -- Converts an array to a heap.             Same as C++ std::make_heap.
///    sort_heap     -- Sorts a heap in place.                   Same as C++ std::sort_heap.
///    remove_heap   -- Removes an arbitrary entry from a heap.
///    change_heap   -- Changes the priority of an entry in the heap.
///    is_heap       -- Returns true if an array is in heap format.
///
/// The generated file had one explicit specialization per instantiation (135 functions of 10
/// templates in the binary); these are the generic templates they came from. In this EASTL
/// version promote_heap and adjust_heap take the value by value (the binary symbols do; later
/// versions take const T &). push_heap, remove_heap, change_heap and is_heap are not
/// instantiated in the binary and follow EASTL 1.x (the PDB line numbers leave room for
/// push_heap between adjust_heap and pop_heap, as in 1.x).

#ifndef EASTL_HEAP_H
#define EASTL_HEAP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/internal/config.h"
#include "EASTL/iterator.h"

#include <stddef.h>

namespace eastl {

///////////////////////////////////////////////////////////////////////
// promote_heap (internal function)
///////////////////////////////////////////////////////////////////////

/// promote_heap
///
/// Moves a value in the heap from a given position upward until it is sorted correctly. It's
/// kind of like bubble-sort, except that instead of moving linearly from the back of a list to
/// the front, it moves from the bottom of the tree up the branches towards the top.
///
// 0x828CAED8: promote_heap<unsigned int *,int,unsigned int> (and 7 more); stripped libraries: 0x830F15A8: promote_heap<Attrib::ExportManager::ExportPolicyPair *,int,Attrib::ExportManager::ExportPolicyPair>
template <typename RandomAccessIterator, typename Distance, typename T>
inline void promote_heap(RandomAccessIterator first, Distance topPosition, Distance position, T value)
{
    // (position - 1) >> 1 is the parent; the formula assumes position > 0.
    for (Distance parentPosition = (position - 1) >> 1;
         (position > topPosition) && (*(first + parentPosition) < value);
         parentPosition = (position - 1) >> 1)
    {
        *(first + position) = *(first + parentPosition);    // Move the parent down.
        position = parentPosition;
    }

    *(first + position) = value;
}

/// promote_heap
///
/// Takes a Compare(a, b) function (or function object) which returns true if a < b, e.g. the
/// standard 'less' comparison object. It must work equivalently to the compare function used to
/// make and maintain the heap.
///
// 0x829B8508: promote_heap<ChallengeRuntime::cActivity * *,int,ChallengeRuntime::cActivity *,Sk8::Challenge::ActivityUtils::SortByChallengeName> (and 18 more)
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
// 0x828D58F8: adjust_heap<unsigned int *,int,unsigned int> (and 7 more); stripped libraries: 0x830F1800: adjust_heap<Attrib::ExportManager::ExportPolicyPair *,int,Attrib::ExportManager::ExportPolicyPair>
template <typename RandomAccessIterator, typename Distance, typename T>
void adjust_heap(RandomAccessIterator first, Distance topPosition, Distance heapSize, Distance position, T value)
{
    // The conventional approach: move the hole down to the bottom, always towards the larger
    // child, then put the value in it and move it back up.
    Distance childPosition = (2 * position) + 2;

    for (; childPosition < heapSize; childPosition = (2 * childPosition) + 2)
    {
        if (*(first + childPosition) < *(first + (childPosition - 1)))  // Choose the larger of the two children.
            --childPosition;
        *(first + position) = *(first + childPosition);
        position = childPosition;
    }

    if (childPosition == heapSize)  // The last node has a left child only.
    {
        *(first + position) = *(first + (childPosition - 1));
        position = childPosition - 1;
    }

    eastl::promote_heap<RandomAccessIterator, Distance, T>(first, topPosition, position, value);
}

/// adjust_heap
///
/// The Compare function must work equivalently to the compare function used to make and
/// maintain the heap.
///
// 0x829BE1C8: adjust_heap<ChallengeRuntime::cActivity * *,int,ChallengeRuntime::cActivity *,Sk8::Challenge::ActivityUtils::SortByChallengeName> (and 18 more)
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

    eastl::promote_heap<RandomAccessIterator, Distance, T, Compare>(first, topPosition, position, value, compare);
}

///////////////////////////////////////////////////////////////////////
// push_heap
///////////////////////////////////////////////////////////////////////

/// push_heap
///
/// Adds an item to a heap (which is an array). The item necessarily comes from the back of the
/// heap (array). Thus, the insertion of a new item in a heap is a two step process: push_back
/// and push_heap.
///
/// Example usage:
///    vector<int> heap;
///
///    heap.push_back(3);
///    push_heap(heap.begin(), heap.end()); // Places '3' appropriately.
///
template <typename RandomAccessIterator>
inline void push_heap(RandomAccessIterator first, RandomAccessIterator last)
{
    typedef typename eastl::iterator_traits<RandomAccessIterator>::difference_type difference_type;
    typedef typename eastl::iterator_traits<RandomAccessIterator>::value_type      value_type;

    const value_type tempBottom(*(last - 1));

    eastl::promote_heap<RandomAccessIterator, difference_type, value_type>
                       (first, (difference_type)0, (difference_type)(last - first - 1), tempBottom);
}

/// push_heap
///
/// This version is useful for cases where your object comparison is unusual or where you want
/// to have the heap store pointers to objects instead of storing the objects themselves.
/// The Compare function must work equivalently to the compare function used to make and
/// maintain the heap.
///
template <typename RandomAccessIterator, typename Compare>
inline void push_heap(RandomAccessIterator first, RandomAccessIterator last, Compare compare)
{
    typedef typename eastl::iterator_traits<RandomAccessIterator>::difference_type difference_type;
    typedef typename eastl::iterator_traits<RandomAccessIterator>::value_type      value_type;

    const value_type tempBottom(*(last - 1));

    eastl::promote_heap<RandomAccessIterator, difference_type, value_type, Compare>
                       (first, (difference_type)0, (difference_type)(last - first - 1), tempBottom, compare);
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
///    pop_heap(heap.begin(), heap.end());  // Moves heap[0] to the back of the heap and adjusts the heap.
///    heap.pop_back();                     // Removes the value that was just at the top of the heap.
///
// 0x828D5AB8: pop_heap<unsigned int *> (and 7 more); stripped libraries: 0x830F1908: pop_heap<Attrib::ExportManager::ExportPolicyPair *>
template <typename RandomAccessIterator>
inline void pop_heap(RandomAccessIterator first, RandomAccessIterator last)
{
    typedef typename eastl::iterator_traits<RandomAccessIterator>::difference_type difference_type;
    typedef typename eastl::iterator_traits<RandomAccessIterator>::value_type      value_type;

    const value_type tempBottom(*(last - 1));
    *(last - 1) = *first;
    eastl::adjust_heap<RandomAccessIterator, difference_type, value_type>
                      (first, (difference_type)0, (difference_type)(last - first - 1), 0, tempBottom);
}

/// pop_heap
///
/// The Compare function must work equivalently to the compare function used to make and
/// maintain the heap.
///
// 0x829BE588: pop_heap<ChallengeRuntime::cActivity * *,Sk8::Challenge::ActivityUtils::SortByChallengeName> (and 18 more)
template <typename RandomAccessIterator, typename Compare>
inline void pop_heap(RandomAccessIterator first, RandomAccessIterator last, Compare compare)
{
    typedef typename eastl::iterator_traits<RandomAccessIterator>::difference_type difference_type;
    typedef typename eastl::iterator_traits<RandomAccessIterator>::value_type      value_type;

    const value_type tempBottom(*(last - 1));
    *(last - 1) = *first;
    eastl::adjust_heap<RandomAccessIterator, difference_type, value_type, Compare>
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
// 0x828E85A0: make_heap<unsigned int *> (and 7 more); stripped libraries: 0x830F1AE8: make_heap<Attrib::ExportManager::ExportPolicyPair *>
template <typename RandomAccessIterator>
void make_heap(RandomAccessIterator first, RandomAccessIterator last)
{
    // Bottom-up heap construction as per Sedgewick, which is O(n).
    typedef typename eastl::iterator_traits<RandomAccessIterator>::difference_type difference_type;
    typedef typename eastl::iterator_traits<RandomAccessIterator>::value_type      value_type;

    const difference_type heapSize = last - first;

    if (heapSize >= 2)  // Otherwise there is nothing to do (and the math below fails).
    {
        difference_type parentPosition = ((heapSize - 2) >> 1) + 1;

        do
        {
            --parentPosition;
            const value_type temp(*(first + parentPosition));
            eastl::adjust_heap<RandomAccessIterator, difference_type, value_type>
                              (first, parentPosition, heapSize, parentPosition, temp);
        }
        while (parentPosition != 0);
    }
}

// 0x829C5768: make_heap<ChallengeRuntime::cActivity * *,Sk8::Challenge::ActivityUtils::SortByChallengeName> (and 18 more)
template <typename RandomAccessIterator, typename Compare>
void make_heap(RandomAccessIterator first, RandomAccessIterator last, Compare compare)
{
    typedef typename eastl::iterator_traits<RandomAccessIterator>::difference_type difference_type;
    typedef typename eastl::iterator_traits<RandomAccessIterator>::value_type      value_type;

    const difference_type heapSize = last - first;

    if (heapSize >= 2)
    {
        difference_type parentPosition = ((heapSize - 2) >> 1) + 1;

        do
        {
            --parentPosition;
            const value_type temp(*(first + parentPosition));
            eastl::adjust_heap<RandomAccessIterator, difference_type, value_type, Compare>
                              (first, parentPosition, heapSize, parentPosition, temp, compare);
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
// 0x828E8620: sort_heap<unsigned int *> (and 7 more); stripped libraries: 0x830F1B60: sort_heap<Attrib::ExportManager::ExportPolicyPair *>
template <typename RandomAccessIterator>
inline void sort_heap(RandomAccessIterator first, RandomAccessIterator last)
{
    for (; (last - first) > 1; --last)     // We simply use the heap to sort itself.
        eastl::pop_heap<RandomAccessIterator>(first, last);
}

/// sort_heap
///
/// The Compare function must work equivalently to the compare function used to make and
/// maintain the heap.
///
// 0x829C57F0: sort_heap<ChallengeRuntime::cActivity * *,Sk8::Challenge::ActivityUtils::SortByChallengeName> (and 18 more)
template <typename RandomAccessIterator, typename Compare>
inline void sort_heap(RandomAccessIterator first, RandomAccessIterator last, Compare compare)
{
    for (; (last - first) > 1; --last)
        eastl::pop_heap<RandomAccessIterator, Compare>(first, last, compare);
}

///////////////////////////////////////////////////////////////////////
// remove_heap
///////////////////////////////////////////////////////////////////////

/// remove_heap
///
/// Removes an arbitrary entry from the heap and adjusts the heap appropriately. Unlike pop_heap,
/// which moves the top item to the back of the heap, this moves the item at position there; the
/// caller erases it from the container.
///
template <typename RandomAccessIterator, typename Distance>
inline void remove_heap(RandomAccessIterator first, Distance heapSize, Distance position)
{
    typedef typename eastl::iterator_traits<RandomAccessIterator>::difference_type difference_type;
    typedef typename eastl::iterator_traits<RandomAccessIterator>::value_type      value_type;

    const value_type tempBottom(*(first + heapSize - 1));
    *(first + heapSize - 1) = *(first + position);
    eastl::adjust_heap<RandomAccessIterator, difference_type, value_type>
                      (first, (difference_type)0, (difference_type)(heapSize - 1), (difference_type)position, tempBottom);
}

/// remove_heap
///
/// The Compare function must work equivalently to the compare function used to make and
/// maintain the heap.
///
template <typename RandomAccessIterator, typename Distance, typename Compare>
inline void remove_heap(RandomAccessIterator first, Distance heapSize, Distance position, Compare compare)
{
    typedef typename eastl::iterator_traits<RandomAccessIterator>::difference_type difference_type;
    typedef typename eastl::iterator_traits<RandomAccessIterator>::value_type      value_type;

    const value_type tempBottom(*(first + heapSize - 1));
    *(first + heapSize - 1) = *(first + position);
    eastl::adjust_heap<RandomAccessIterator, difference_type, value_type, Compare>
                      (first, (difference_type)0, (difference_type)(heapSize - 1), (difference_type)position, tempBottom, compare);
}

///////////////////////////////////////////////////////////////////////
// change_heap
///////////////////////////////////////////////////////////////////////

/// change_heap
///
/// Given a value in the heap that has changed in priority, this function adjusts the heap
/// appropriately. The heap size remains unchanged after this operation.
///
template <typename RandomAccessIterator, typename Distance>
inline void change_heap(RandomAccessIterator first, Distance heapSize, Distance position)
{
    typedef typename eastl::iterator_traits<RandomAccessIterator>::difference_type difference_type;
    typedef typename eastl::iterator_traits<RandomAccessIterator>::value_type      value_type;

    eastl::remove_heap<RandomAccessIterator, Distance>(first, heapSize, position);

    value_type tempBottom(*(first + heapSize - 1));

    eastl::promote_heap<RandomAccessIterator, difference_type, value_type>
                       (first, (difference_type)0, (difference_type)(heapSize - 1), tempBottom);
}

/// change_heap
///
/// The Compare function must work equivalently to the compare function used to make and
/// maintain the heap.
///
template <typename RandomAccessIterator, typename Distance, typename Compare>
inline void change_heap(RandomAccessIterator first, Distance heapSize, Distance position, Compare compare)
{
    typedef typename eastl::iterator_traits<RandomAccessIterator>::difference_type difference_type;
    typedef typename eastl::iterator_traits<RandomAccessIterator>::value_type      value_type;

    eastl::remove_heap<RandomAccessIterator, Distance, Compare>(first, heapSize, position, compare);

    value_type tempBottom(*(first + heapSize - 1));

    eastl::promote_heap<RandomAccessIterator, difference_type, value_type, Compare>
                       (first, (difference_type)0, (difference_type)(heapSize - 1), tempBottom, compare);
}

///////////////////////////////////////////////////////////////////////
// is_heap
///////////////////////////////////////////////////////////////////////

/// is_heap
///
/// This is a useful debugging algorithm for verifying that a random access container is in
/// heap format.
///
template <typename RandomAccessIterator>
inline bool is_heap(RandomAccessIterator first, RandomAccessIterator last)
{
    int counter = 0;

    for (RandomAccessIterator child = first + 1; child < last; ++child, counter ^= 1)
    {
        if (*first < *child)
            return false;
        first += counter;   // counter switches between 0 and 1 every time through, so first steps to each parent twice.
    }

    return true;
}

/// is_heap
///
/// The Compare function must work equivalently to the compare function used to make and
/// maintain the heap.
///
template <typename RandomAccessIterator, typename Compare>
inline bool is_heap(RandomAccessIterator first, RandomAccessIterator last, Compare compare)
{
    int counter = 0;

    for (RandomAccessIterator child = first + 1; child < last; ++child, counter ^= 1)
    {
        if (compare(*first, *child))
            return false;
        first += counter;
    }

    return true;
}

} // namespace eastl

#endif // EASTL_HEAP_H
