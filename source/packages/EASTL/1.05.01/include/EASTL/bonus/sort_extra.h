// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EASTL extra sort algorithms beyond the basic set: radix_sort, comb_sort, bubble_sort,
/// selection_sort, shaker_sort and bucket_sort.
///
/// The generated file had one function per instantiation (5 functions in the binary: the render
/// queue's radix sort of Sk8::SORT_KEY_TYPE and the anim phase blend's bubble sort of
/// PhaseBlend::ValuePointer); these are the EASTL 1.05 templates they came from. The PDB lines
/// follow the EASTL 1.11 bonus/sort_extra.h less its EASTL_VALIDATE_COMPARE lines, which this
/// version does not have.

#ifndef EASTL_BONUS_SORT_EXTRA_H
#define EASTL_BONUS_SORT_EXTRA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/internal/config.h"
#include "EASTL/iterator.h"
#include "EASTL/algorithm.h"
#include "EASTL/functional.h"
#include "EASTL/heap.h"
#include "EASTL/allocator.h"
#include <string.h>

namespace eastl {

/// extract_radix_key
///
/// Default radix sort integer value reader. It expects the sorted elements to have an integer
/// member of type radix_type and of name "mKey".
///
template <typename Node>
struct extract_radix_key
{
    typedef typename Node::radix_type radix_type;

    // 0x82EF1550: extract_radix_key<Sk8::SORT_KEY_TYPE>
    const radix_type operator()(const Node &x) const
        { return x.mKey; }
};


/// radix_sort
///
/// Implements a classic LSD (least significant digit) radix sort.
/// See http://en.wikipedia.org/wiki/Radix_sort.
/// To consider: A static linked-list implementation may be faster than the version here.
///
/// Example usage:
///     struct Element {
///         typedef uint16_t radix_type;
///         uint16_t mKey;
///         uint16_t mData;
///     };
///
///     Element elementArray[100];
///     Element buffer[100];
///
///     radix_sort<Element*, extract_radix_key<Element> >(elementArray, elementArray + 100, buffer);
///
/// The result ends up in buffer for 8-bit keys and in the input range for 16-bit keys; the
/// general version passes the data back and forth once per key byte (an even count for 32-bit
/// keys, so the result is back in the input range).
template <typename RandomAccessIterator, typename ExtractKey>
void radix_sort_impl(RandomAccessIterator first, RandomAccessIterator last, RandomAccessIterator buffer, ExtractKey extractKey, uint8_t)
{
    uint32_t bucketSize[256];
    uint32_t bucketPosition[256];
    RandomAccessIterator temp;
    uint32_t i;

    memset(bucketSize, 0, sizeof(bucketSize));

    for (temp = first; temp != last; ++temp)
        ++bucketSize[extractKey(*temp)];

    for (bucketPosition[0] = 0, i = 0; i < 255; i++)
        bucketPosition[i + 1] = bucketPosition[i] + bucketSize[i];

    for (temp = first; temp != last; ++temp)
    {
        const size_t radixByte = extractKey(*temp);
        buffer[bucketPosition[radixByte]++] = *temp;
    }
}

template <typename RandomAccessIterator, typename ExtractKey>
void radix_sort_impl(RandomAccessIterator first, RandomAccessIterator last, RandomAccessIterator buffer, ExtractKey extractKey, uint16_t)
{
    uint32_t bucketSize[256];
    uint32_t bucketPosition[256];
    RandomAccessIterator temp;
    uint32_t i;

    // Process byte 0 (least significant byte).
    memset(bucketSize, 0, sizeof(bucketSize));

    for (temp = first; temp != last; ++temp)
        ++bucketSize[extractKey(*temp) & 0xff];

    for (bucketPosition[0] = 0, i = 0; i < 255; i++)
        bucketPosition[i + 1] = bucketPosition[i] + bucketSize[i];

    for (temp = first; temp != last; ++temp)
    {
        const size_t radixByte = extractKey(*temp) & 0xff;
        buffer[bucketPosition[radixByte]++] = *temp;
    }


    // Process byte 1 (second least significant byte).
    memset(bucketSize, 0, sizeof(bucketSize));

    for (temp = buffer, last = buffer + (last - first); temp != last; ++temp)
        ++bucketSize[extractKey(*temp) >> 8];

    for (bucketPosition[0] = 0, i = 0; i < 255; i++)
        bucketPosition[i + 1] = bucketPosition[i] + bucketSize[i];

    for (temp = buffer; temp != last; ++temp)
    {
        const size_t radixByte = extractKey(*temp) >> 8;
        first[bucketPosition[radixByte]++] = *temp;
    }
}

// 0x82F01F60: radix_sort_impl<Sk8::SORT_KEY_TYPE *,extract_radix_key<Sk8::SORT_KEY_TYPE>,unsigned int>
template <typename RandomAccessIterator, typename ExtractKey, typename IntegerType>
void radix_sort_impl(RandomAccessIterator first, RandomAccessIterator last, RandomAccessIterator buffer, ExtractKey extractKey, IntegerType)
{
    uint32_t bucketSize[256];
    uint32_t bucketPosition[256];
    RandomAccessIterator temp;
    uint32_t i;

    for (uint32_t j = 0; j < (8 * sizeof(IntegerType)); j += 8)
    {
        memset(bucketSize, 0, sizeof(bucketSize));

        for (temp = first; temp != last; ++temp)
            ++bucketSize[(extractKey(*temp) >> j) & 0xff];

        bucketPosition[0] = 0;
        for (i = 0; i < 255; i++)
            bucketPosition[i + 1] = bucketPosition[i] + bucketSize[i];

        for (temp = first; temp != last; ++temp)
        {
            const size_t radixByte = ((extractKey(*temp) >> j) & 0xff);
            buffer[bucketPosition[radixByte]++] = *temp;
        }

        // The sorted pass becomes the input of the next one.
        last   = buffer + (last - first);
        temp   = first;
        first  = buffer;
        buffer = temp;
    }
}

// 0x82F11CD8: radix_sort<Sk8::SORT_KEY_TYPE *,extract_radix_key<Sk8::SORT_KEY_TYPE> >
template <typename RandomAccessIterator, typename ExtractKey>
void radix_sort(RandomAccessIterator first, RandomAccessIterator last, RandomAccessIterator buffer)
{
    radix_sort_impl<RandomAccessIterator>(first, last, buffer, ExtractKey(), typename ExtractKey::radix_type());
}


/// comb_sort
///
/// Implements the CombSort algorithm; in particular, implements the CombSort11 variation of the
/// CombSort algorithm, based on the reference to '11' in the implementation.
///
/// To consider: Use a comb sort table instead of the '((nSpace * 10) + 3) / 13' expression.
///              Ideal tables can be found on the Internet by looking up "comb sort table".
///
template <typename ForwardIterator, typename StrictWeakOrdering>
void comb_sort(ForwardIterator first, ForwardIterator last, StrictWeakOrdering compare)
{
    typedef typename eastl::iterator_traits<ForwardIterator>::difference_type difference_type;

    ForwardIterator iCurrent, iNext;
    difference_type length = eastl::distance(first, last);
    difference_type nSpace = length;

    for (bool bSwapped = false; (nSpace > 1) || bSwapped; )
    {
        nSpace = ((nSpace * 10) + 3) / 13; // Integer division is less than ideal.

        if ((nSpace == 9) || (nSpace == 10))
            nSpace = 11;

        iCurrent = iNext = first;
        eastl::advance(iNext, nSpace);

        for (bSwapped = false; iNext != last; iCurrent++, iNext++)
        {
            if (compare(*iNext, *iCurrent))
            {
                eastl::iter_swap(iCurrent, iNext);
                bSwapped = true;
            }
        }
    }
} // comb_sort

template <typename ForwardIterator>
inline void comb_sort(ForwardIterator first, ForwardIterator last)
{
    typedef eastl::less<typename eastl::iterator_traits<ForwardIterator>::value_type> Less;

    eastl::comb_sort<ForwardIterator, Less>(first, last, Less());
}


/// bubble_sort
///
/// Implements the BubbleSort algorithm. This algorithm is only useful for small range sizes, such
/// as 10 or less items. You may be better off using insertion_sort for cases where bubble_sort
/// works. (The iterator category tags are std's in this configuration, see iterator.h.)
///
template <typename ForwardIterator, typename StrictWeakOrdering>
void bubble_sort_impl(ForwardIterator first, ForwardIterator last, StrictWeakOrdering compare, std::forward_iterator_tag)
{
    ForwardIterator iCurrent, iNext;

    while (first != last)
    {
        iNext = iCurrent = first;

        for (++iNext; iNext != last; iCurrent = iNext, ++iNext)
        {
            if (compare(*iNext, *iCurrent))
                eastl::iter_swap(iCurrent, iNext);
        }
        last = iCurrent;
    }
}

// 0x8284ED20: bubble_sort_impl<Anim::AnimTree::PhaseBlend::ValuePointer *,less<Anim::AnimTree::PhaseBlend::ValuePointer> >
template <typename BidirectionalIterator, typename StrictWeakOrdering>
void bubble_sort_impl(BidirectionalIterator first, BidirectionalIterator last, StrictWeakOrdering compare, std::bidirectional_iterator_tag)
{
    if (first != last)
    {
        BidirectionalIterator iCurrent, iNext, iLastModified;

        last--;

        while (first != last)
        {
            iLastModified = iNext = iCurrent = first;

            for (++iNext; iCurrent != last; iCurrent = iNext, ++iNext)
            {
                if (compare(*iNext, *iCurrent))
                {
                    iLastModified = iCurrent;
                    eastl::iter_swap(iCurrent, iNext);
                }
            }

            // Everything after the last swap is in place.
            last = iLastModified;
        }
    }
}

template <typename ForwardIterator, typename StrictWeakOrdering>
inline void bubble_sort(ForwardIterator first, ForwardIterator last, StrictWeakOrdering compare)
{
    typedef typename eastl::iterator_traits<ForwardIterator>::iterator_category IC;

    eastl::bubble_sort_impl<ForwardIterator, StrictWeakOrdering>(first, last, compare, IC());
}

// 0x8284FBF0: bubble_sort<Anim::AnimTree::PhaseBlend::ValuePointer *>
template <typename ForwardIterator>
inline void bubble_sort(ForwardIterator first, ForwardIterator last)
{
    typedef eastl::less<typename eastl::iterator_traits<ForwardIterator>::value_type> Less;
    typedef typename eastl::iterator_traits<ForwardIterator>::iterator_category IC;

    eastl::bubble_sort_impl<ForwardIterator, Less>(first, last, Less(), IC());
}


/// selection_sort
///
/// Implements the SelectionSort algorithm.
///
template <typename ForwardIterator, typename StrictWeakOrdering>
void selection_sort(ForwardIterator first, ForwardIterator last, StrictWeakOrdering compare)
{
    if (first != last)
    {
        ForwardIterator iCurrent, iMin;

        for (; first != last; ++first)
        {
            iCurrent = first;
            iMin     = iCurrent;

            for (++iCurrent; iCurrent != last; ++iCurrent)
            {
                if (compare(*iCurrent, *iMin))
                    iMin = iCurrent;
            }

            if (first != iMin)
                eastl::iter_swap(first, iMin);
        }
    }
} // selection_sort

template <typename ForwardIterator>
inline void selection_sort(ForwardIterator first, ForwardIterator last)
{
    typedef eastl::less<typename eastl::iterator_traits<ForwardIterator>::value_type> Less;

    eastl::selection_sort<ForwardIterator, Less>(first, last, Less());
}


/// shaker_sort
///
/// Implements the ShakerSort algorithm, which is a sorting algorithm which improves on
/// bubble_sort by sweeping both from left to right and right to left, resulting in less
/// iteration.
///
template <typename BidirectionalIterator, typename StrictWeakOrdering>
void shaker_sort(BidirectionalIterator first, BidirectionalIterator last, StrictWeakOrdering compare)
{
    if (first != last)
    {
        BidirectionalIterator iCurrent, iNext, iLastModified;

        --last;

        while (first != last)
        {
            iLastModified = first;

            for (iCurrent = first; iCurrent != last; iCurrent = iNext)
            {
                iNext = iCurrent;
                ++iNext;

                if (compare(*iNext, *iCurrent))
                {
                    iLastModified = iCurrent;
                    eastl::iter_swap(iCurrent, iNext);
                }
            }

            last = iLastModified;

            if (first != last)
            {
                for (iCurrent = last; iCurrent != first; iCurrent = iNext)
                {
                    iNext = iCurrent;
                    --iNext;

                    if (compare(*iCurrent, *iNext))
                    {
                        iLastModified = iCurrent;
                        eastl::iter_swap(iNext, iCurrent);
                    }
                }
                first = iLastModified;
            }
        }
    }
} // shaker_sort

template <typename BidirectionalIterator>
inline void shaker_sort(BidirectionalIterator first, BidirectionalIterator last)
{
    typedef eastl::less<typename eastl::iterator_traits<BidirectionalIterator>::value_type> Less;

    eastl::shaker_sort<BidirectionalIterator, Less>(first, last, Less());
}


/// bucket_sort
///
/// Implements the BucketSort algorithm.
///
/// Example usage:
///     int* pArray = new int[1000];
///     for(int i = 0; i < 1000; i++)
///         pArray[i] = rand() % 32; // Note: The C rand function is a poor random number generator.
///     vector<int> intVector[32];
///     bucket_sort(pArray, pArray + 1000; intVector);
///     delete[] pArray;
///
template <typename T>
struct hash_use_self
{
    T operator()(const T &x) const
        { return x; }
};

template <typename ForwardIterator, typename ContainerArray, typename HashFunction>
void bucket_sort(ForwardIterator first, ForwardIterator last, ContainerArray &bucketArray, HashFunction hash /*= hash_use_self*/)
{
    for (ForwardIterator iInput = first; iInput != last; ++iInput)
        bucketArray[hash(*iInput)].push_back(*iInput);

    for (typename ContainerArray::const_iterator iBucket = bucketArray.begin(); iBucket != bucketArray.end(); ++iBucket)
        first = eastl::copy((*iBucket).begin(), (*iBucket).end(), first);
}

} // namespace eastl

#endif // EASTL_BONUS_SORT_EXTRA_H
