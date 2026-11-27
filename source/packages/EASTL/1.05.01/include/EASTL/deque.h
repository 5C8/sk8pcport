// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EASTL deque: a double-ended queue stored as an array of pointers to fixed-size subarrays, so
/// that elements can be added and removed at both ends in constant time without moving the others.
///
/// The generated file had one explicit specialization per instantiation (10 deque classes and
/// their bases and iterators; 46 members in the binary); these are the generic templates they came
/// from, with the member sets the PDB lists for EASTL 1.05: no asserts (none in the binary's
/// deque code), DoPushFront/DoPushBack/DoPopFront/DoPopBack/DoInsertValue as out-of-line slow
/// paths, and a pointer array that DoReallocPtrArray recenters in place (as SGI STL does) before
/// it reallocates.

#ifndef EASTL_DEQUE_H
#define EASTL_DEQUE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/internal/config.h"
#include "EASTL/allocator.h"
#include "EASTL/type_traits.h"
#include "EASTL/iterator.h"
#include "EASTL/algorithm.h"
#include "EASTL/memory.h"

#include <string.h>
#include <stddef.h>
#include <new>

namespace eastl {

/// EASTL_DEQUE_DEFAULT_NAME: the name of a deque's allocator when it is given none.
#ifndef EASTL_DEQUE_DEFAULT_NAME
    #define EASTL_DEQUE_DEFAULT_NAME EASTL_DEFAULT_NAME_PREFIX " deque" // "EASTL deque"
#endif

/// EASTL_DEQUE_DEFAULT_ALLOCATOR
#ifndef EASTL_DEQUE_DEFAULT_ALLOCATOR
    #define EASTL_DEQUE_DEFAULT_ALLOCATOR allocator_type(EASTL_DEQUE_DEFAULT_NAME)
#endif

/// DEQUE_DEFAULT_SUBARRAY_SIZE
///
/// Defines the default number of items in a subarray: subarrays of about 256 bytes, but at least
/// 4 items (int: 64, a pair of floats: 32, anything larger than 32 bytes: 4).
///
#ifndef DEQUE_DEFAULT_SUBARRAY_SIZE
    #define DEQUE_DEFAULT_SUBARRAY_SIZE(T) ((sizeof(T) <= 4) ? 64 : ((sizeof(T) <= 8) ? 32 : ((sizeof(T) <= 16) ? 16 : ((sizeof(T) <= 32) ? 8 : 4))))
#endif



/// DequeIterator
///
/// The deque iterator: a position within one subarray (mpCurrent in [mpBegin, mpEnd)) plus the
/// slot of that subarray in the deque's pointer array, so that stepping past either end of the
/// subarray moves on to the neighbouring one. Pointer and Reference only tell the iterator and
/// const_iterator types apart; the members work on T in both.
///
template <typename T, typename Pointer, typename Reference, unsigned kDequeSubarraySize>
struct DequeIterator
{
    typedef DequeIterator<T, Pointer, Reference, kDequeSubarraySize>  this_type;
    typedef DequeIterator<T, T *, T &, kDequeSubarraySize>             iterator;
    typedef DequeIterator<T, const T *, const T &, kDequeSubarraySize> const_iterator;
    typedef ptrdiff_t                                                  difference_type;
    typedef std::random_access_iterator_tag                            iterator_category;
    typedef T                                                          value_type;
    typedef T *                                                        pointer;
    typedef T &                                                        reference;

    struct Increment { };   ///< Tag: construct an iterator one past the given one.
    struct Decrement { };   ///< Tag: construct an iterator one before the given one.

    T  *mpCurrent;          // Where we currently point. Declared first because it's used most often.
    T  *mpBegin;            // The beginning of the current subarray.
    T  *mpEnd;              // The end of the current subarray (mpBegin + kDequeSubarraySize).
    T **mpCurrentArrayPtr;  // The current subarray's slot in the pointer array.

    DequeIterator();
    DequeIterator(T **pCurrentArrayPtr, T *pCurrent);
    DequeIterator(const iterator &x);
    DequeIterator(const iterator &x, Increment);
    DequeIterator(const iterator &x, Decrement);

    pointer   operator->() const;
    reference operator*() const;

    this_type &operator++();
    this_type  operator++(int);

    this_type &operator--();
    this_type  operator--(int);

    this_type &operator+=(difference_type n);
    this_type &operator-=(difference_type n);

    this_type operator+(difference_type n) const;
    this_type operator-(difference_type n) const;

    this_type copy(const iterator &first, const iterator &last, true_type);   // true: value_type has trivial relocate (memmove within a subarray)
    this_type copy(const iterator &first, const iterator &last, false_type);  // false: element-wise operator=

    void copy_backward(const iterator &first, const iterator &last, true_type);
    void copy_backward(const iterator &first, const iterator &last, false_type);

    void SetSubarray(T **pCurrentArrayPtr);
};



/// DequeBase
///
/// The deque's memory: the pointer array (mpPtrArray, mnPtrArraySize slots), the subarrays it
/// points to, and the begin/end iterators of the elements in them. deque derives from this so
/// that the memory is freed by this destructor after deque's has destroyed the elements.
///
template <typename T, typename Allocator, unsigned kDequeSubarraySize>
struct DequeBase
{
    typedef T                                                          value_type;
    typedef Allocator                                                  allocator_type;
    typedef size_t                                                     size_type;
    typedef ptrdiff_t                                                  difference_type;
    typedef DequeIterator<T, T *, T &, kDequeSubarraySize>             iterator;
    typedef DequeIterator<T, const T *, const T &, kDequeSubarraySize> const_iterator;

    static const size_type kMinPtrArraySize = 8;                                 ///< A pointer array is never smaller.
    static const size_type kSubarraySize    = kDequeSubarraySize;                ///< Items per subarray.
    static const size_type kAlignment       = EASTL_ALIGN_OF(T);
    static const size_type kAlignmentOffset = 0;
    static const size_type kNodeSize        = kDequeSubarraySize * sizeof(T);    ///< Bytes per subarray.

    /// The side of the deque: front or back.
    enum Side
    {
        kSideFront,     ///< Identifies the front side of the deque.
        kSideBack       ///< Identifies the back side of the deque.
    };

protected:
    T             **mpPtrArray;         // Array of pointers to subarrays.
    size_type       mnPtrArraySize;     // Possibly we should store this as T** mpArrayEnd.
    iterator        mItBegin;           // Where within the subarrays is our beginning.
    iterator        mItEnd;             // Where within the subarrays is our end.
    allocator_type  mAllocator;         // To do: Use base class optimization to make this go away.

public:
    DequeBase(const allocator_type &allocator);
    DequeBase(size_type n, const allocator_type &allocator);
   ~DequeBase();

    allocator_type &get_allocator();
    void            set_allocator(const allocator_type &allocator);

protected:
    T   *DoAllocateSubarray();
    void DoFreeSubarray(T *p);
    void DoFreeSubarrays(T **pBegin, T **pEnd);

    T  **DoAllocatePtrArray(size_type n);
    void DoFreePtrArray(T **p, size_type n);

    iterator DoReallocSubarray(size_type nAdditionalCapacity, Side allocationSide);
    void     DoReallocPtrArray(size_type nAdditionalCapacity, Side allocationSide);

    void DoInit(size_type n);
};



/// deque
///
/// Implements a conventional C++ double-ended queue. Elements live in subarrays of
/// kDequeSubarraySize items; pushing at either end allocates a new subarray only when the end
/// one is full, and never moves the existing elements.
///
template <typename T, typename Allocator = EASTLAllocatorType, unsigned kDequeSubarraySize = DEQUE_DEFAULT_SUBARRAY_SIZE(T)>
class deque : public DequeBase<T, Allocator, kDequeSubarraySize>
{
public:
    typedef DequeBase<T, Allocator, kDequeSubarraySize>                base_type;
    typedef deque<T, Allocator, kDequeSubarraySize>                    this_type;
    typedef T                                                          value_type;
    typedef T *                                                        pointer;
    typedef const T *                                                  const_pointer;
    typedef T &                                                        reference;
    typedef const T &                                                  const_reference;
    typedef DequeIterator<T, T *, T &, kDequeSubarraySize>             iterator;
    typedef DequeIterator<T, const T *, const T &, kDequeSubarraySize> const_iterator;
    typedef eastl::reverse_iterator<iterator>                          reverse_iterator;
    typedef eastl::reverse_iterator<const_iterator>                    const_reverse_iterator;
    typedef typename base_type::size_type                              size_type;
    typedef typename base_type::difference_type                        difference_type;
    typedef typename base_type::allocator_type                         allocator_type;

    using base_type::kSideFront;
    using base_type::kSideBack;
    using base_type::mpPtrArray;
    using base_type::mnPtrArraySize;
    using base_type::mItBegin;
    using base_type::mItEnd;
    using base_type::mAllocator;
    using base_type::DoAllocateSubarray;
    using base_type::DoFreeSubarray;
    using base_type::DoFreeSubarrays;
    using base_type::DoAllocatePtrArray;
    using base_type::DoFreePtrArray;
    using base_type::DoReallocSubarray;
    using base_type::DoReallocPtrArray;

public:
    explicit deque(const allocator_type &allocator = EASTL_DEQUE_DEFAULT_ALLOCATOR);
    explicit deque(size_type n, const allocator_type &allocator = EASTL_DEQUE_DEFAULT_ALLOCATOR);
    deque(size_type n, const value_type &value, const allocator_type &allocator = EASTL_DEQUE_DEFAULT_ALLOCATOR);
    deque(const this_type &x);

    template <typename InputIterator>
    deque(InputIterator first, InputIterator last);

   ~deque();

    this_type &operator=(const this_type &x);

    void assign(size_type n, const value_type &value);

    template <typename InputIterator>                       // The C++ std::deque<int, int> specifies a two-argument
    void assign(InputIterator first, InputIterator last);   // assign that takes (int size, int value); DoAssign tells them apart.

    iterator       begin();
    const_iterator begin() const;

    iterator       end();
    const_iterator end() const;

    reverse_iterator       rbegin();
    const_reverse_iterator rbegin() const;

    reverse_iterator       rend();
    const_reverse_iterator rend() const;

    bool      empty() const;
    size_type size() const;

    void resize(size_type n, const value_type &value);
    void resize(size_type n);

    reference       operator[](size_type n);
    const_reference operator[](size_type n) const;

    reference       at(size_type n);
    const_reference at(size_type n) const;

    reference       front();
    const_reference front() const;

    reference       back();
    const_reference back() const;

    void push_front(const value_type &value);
    void push_front();

    void push_back(const value_type &value);
    void push_back();

    void pop_front();
    void pop_back();

    iterator insert(iterator position, const value_type &value);
    void     insert(iterator position, size_type n, const value_type &value);

    template <typename InputIterator>
    void insert(iterator position, InputIterator first, InputIterator last);

    iterator erase(iterator position);
    iterator erase(iterator first, iterator last);

    void clear();

    void swap(this_type &x);

    bool validate() const;
    int  validate_iterator(const_iterator i) const;

protected:
    template <typename Integer>
    void DoInit(Integer n, Integer value, true_type);

    template <typename InputIterator>
    void DoInit(InputIterator first, InputIterator last, false_type);

    template <typename InputIterator>
    void DoInitFromIterator(InputIterator first, InputIterator last, std::input_iterator_tag);

    template <typename ForwardIterator>
    void DoInitFromIterator(ForwardIterator first, ForwardIterator last, std::forward_iterator_tag);

    void DoFillInit(const value_type &value);

    template <typename Integer>
    void DoAssign(Integer n, Integer value, true_type);

    template <typename InputIterator>
    void DoAssign(InputIterator first, InputIterator last, false_type);

    void DoAssignValues(size_type n, const value_type &value);

    template <typename Integer>
    void DoInsert(const iterator &position, Integer n, Integer value, true_type);

    template <typename InputIterator>
    void DoInsert(const iterator &position, const InputIterator &first, const InputIterator &last, false_type);

    template <typename ForwardIterator>
    void DoInsertFromIterator(iterator position, const ForwardIterator &first, const ForwardIterator &last, std::forward_iterator_tag);

    void     DoInsertValues(iterator position, size_type n, const value_type &value);
    iterator DoInsertValue(iterator position, const value_type &value);

    void DoPushFront(const value_type &value);
    void DoPushBack(const value_type &value);
    void DoPopFront();
    void DoPopBack();

}; // class deque



///////////////////////////////////////////////////////////////////////
// DequeBase
///////////////////////////////////////////////////////////////////////

template <typename T, typename Allocator, unsigned kDequeSubarraySize>
DequeBase<T, Allocator, kDequeSubarraySize>::DequeBase(const allocator_type &allocator)
    : mpPtrArray(NULL),
      mnPtrArraySize(0),
      mItBegin(),
      mItEnd(),
      mAllocator(allocator)
{
    // It is assumed here that the deque subclass will init us when/as needed.
}


/// Sets up the pointer array and subarrays for n elements (see DoInit); the elements are not
/// constructed: the deque constructor that calls this constructs them.
// 0x82A2D078: DequeBase<eastl::pair<float,float>,xcore::eastl_allocator<18,0>,32> (and the other 9); stripped libraries: 0x83A51870: DequeBase<RealmcCore::IRunnableTask *,RealmcCore::allocator,64>
template <typename T, typename Allocator, unsigned kDequeSubarraySize>
DequeBase<T, Allocator, kDequeSubarraySize>::DequeBase(size_type n, const allocator_type &allocator)
    : mpPtrArray(NULL),
      mnPtrArraySize(0),
      mItBegin(),
      mItEnd(),
      mAllocator(allocator)
{
    DoInit(n);
}


/// Frees the subarrays in use and the pointer array (deque's destructor has destroyed the elements).
// 0x829F4A70: DequeBase<int,allocator,64> (and the other 9); stripped libraries: 0x83A515C8: DequeBase<RealmcCore::IRunnableTask *,RealmcCore::allocator,64>
template <typename T, typename Allocator, unsigned kDequeSubarraySize>
DequeBase<T, Allocator, kDequeSubarraySize>::~DequeBase()
{
    if (mpPtrArray)
    {
        DoFreeSubarrays(mItBegin.mpCurrentArrayPtr, mItEnd.mpCurrentArrayPtr + 1);
        DoFreePtrArray(mpPtrArray, mnPtrArraySize);
    }
}


template <typename T, typename Allocator, unsigned kDequeSubarraySize>
typename DequeBase<T, Allocator, kDequeSubarraySize>::allocator_type &
DequeBase<T, Allocator, kDequeSubarraySize>::get_allocator()
{
    return mAllocator;
}


template <typename T, typename Allocator, unsigned kDequeSubarraySize>
void DequeBase<T, Allocator, kDequeSubarraySize>::set_allocator(const allocator_type &allocator)
{
    // The only time you can set an allocator is with an empty unused container, such as right after construction.
    mAllocator = allocator;
}


// 0x829FA3F0: DequeBase<Sk8::Net::Ptr<Sk8::Flow::StateMessage>,xcore::eastl_allocator<46,0>,64> (and the other 9); stripped libraries: 0x83A50C00: DequeBase<RealmcCore::IRunnableTask *,RealmcCore::allocator,64>
template <typename T, typename Allocator, unsigned kDequeSubarraySize>
T *DequeBase<T, Allocator, kDequeSubarraySize>::DoAllocateSubarray()
{
    return (T *)allocate_memory(mAllocator, kNodeSize, kAlignment, kAlignmentOffset);
}


// 0x829E9CA8: DequeBase<int,allocator,64> (and the other 9); stripped libraries: 0x83A4FE18: DequeBase<RealmcCore::IRunnableTask *,RealmcCore::allocator,64>
template <typename T, typename Allocator, unsigned kDequeSubarraySize>
void DequeBase<T, Allocator, kDequeSubarraySize>::DoFreeSubarray(T *p)
{
    if (p)
        mAllocator.deallocate(p, kNodeSize);
}


// 0x829EEC00: DequeBase<int,allocator,64> (and the other 9); stripped libraries: 0x83A508B0: DequeBase<RealmcCore::IRunnableTask *,RealmcCore::allocator,64>
template <typename T, typename Allocator, unsigned kDequeSubarraySize>
void DequeBase<T, Allocator, kDequeSubarraySize>::DoFreeSubarrays(T **pBegin, T **pEnd)
{
    while (pBegin < pEnd)
        DoFreeSubarray(*pBegin++);
}


// 0x829F5888: DequeBase<Sk8::Net::Ptr<Sk8::Flow::StateMessage>,xcore::eastl_allocator<46,0>,64> (and the other 9); stripped libraries: 0x83A4FFC0: DequeBase<RealmcCore::IRunnableTask *,RealmcCore::allocator,64>
template <typename T, typename Allocator, unsigned kDequeSubarraySize>
T **DequeBase<T, Allocator, kDequeSubarraySize>::DoAllocatePtrArray(size_type n)
{
    return (T **)allocate_memory(mAllocator, n * sizeof(T *), kAlignment, kAlignmentOffset);
}


// 0x829E95A0: DequeBase<int,allocator,64> (and the other 9); stripped libraries: 0x83A4FCB8: DequeBase<RealmcCore::IRunnableTask *,RealmcCore::allocator,64>
template <typename T, typename Allocator, unsigned kDequeSubarraySize>
void DequeBase<T, Allocator, kDequeSubarraySize>::DoFreePtrArray(T **pp, size_type n)
{
    if (pp)
        mAllocator.deallocate(pp, n * sizeof(T *));
}


/**
  \brief Makes room for nAdditionalCapacity more elements at the front or back, allocating
         subarrays (and growing the pointer array) as needed.
  \param nAdditionalCapacity  The number of elements to make room for.
  \param allocationSide       The side at which the room is made.
  \return                     The new begin (front) or end (back) the room extends the deque to;
                              the elements in between are not constructed.
*/
// 0x82CDF6C0: DequeBase<unsigned int,allocator,64>
template <typename T, typename Allocator, unsigned kDequeSubarraySize>
typename DequeBase<T, Allocator, kDequeSubarraySize>::iterator
DequeBase<T, Allocator, kDequeSubarraySize>::DoReallocSubarray(size_type nAdditionalCapacity, Side allocationSide)
{
    if (allocationSide == kSideFront)
    {
        // There might be some free space (nCurrentAdditionalCapacity) at the front of the existing subarray.
        const size_type nCurrentAdditionalCapacity = (size_type)(mItBegin.mpCurrent - mItBegin.mpBegin);

        if (nCurrentAdditionalCapacity < nAdditionalCapacity) // If we need to grow downward into a new subarray...
        {
            const difference_type nSubarrayIncrease = (difference_type)(((nAdditionalCapacity - nCurrentAdditionalCapacity) + kDequeSubarraySize - 1) / kDequeSubarraySize);

            if (nSubarrayIncrease > (mItBegin.mpCurrentArrayPtr - mpPtrArray)) // If there are not enough pointers in front of the current (first) one...
                DoReallocPtrArray((size_type)(nSubarrayIncrease - (mItBegin.mpCurrentArrayPtr - mpPtrArray)), kSideFront);

            for (difference_type i = 1; i <= nSubarrayIncrease; ++i)
                mItBegin.mpCurrentArrayPtr[-i] = DoAllocateSubarray();
        }

        return mItBegin - (difference_type)nAdditionalCapacity;
    }
    else // else kSideBack
    {
        const size_type nCurrentAdditionalCapacity = (size_type)((mItEnd.mpEnd - 1) - mItEnd.mpCurrent);

        if (nCurrentAdditionalCapacity < nAdditionalCapacity) // If we need to grow forward into a new subarray...
        {
            const difference_type nSubarrayIncrease = (difference_type)(((nAdditionalCapacity - nCurrentAdditionalCapacity) + kDequeSubarraySize - 1) / kDequeSubarraySize);

            if (nSubarrayIncrease > ((mpPtrArray + mnPtrArraySize) - mItEnd.mpCurrentArrayPtr) - 1) // If there are not enough pointers after the current (last) one...
                DoReallocPtrArray((size_type)(nSubarrayIncrease - (((mpPtrArray + mnPtrArraySize) - mItEnd.mpCurrentArrayPtr) - 1)), kSideBack);

            for (difference_type i = 1; i <= nSubarrayIncrease; ++i)
                mItEnd.mpCurrentArrayPtr[i] = DoAllocateSubarray();
        }

        return mItEnd + (difference_type)nAdditionalCapacity;
    }
}


/**
  \brief Makes room for nAdditionalCapacity more subarray pointers at the front or back of the
         pointer array. If the array is more than twice as large as needed, the pointers in use
         are only recentered in it; otherwise a larger array is allocated.
  \param nAdditionalCapacity  The number of pointer slots to make room for.
  \param allocationSide       The side at which the room is made.
*/
// 0x829EEF80: DequeBase<int,allocator,64> (and the other 9); stripped libraries: 0x83A50C10: DequeBase<RealmcCore::IRunnableTask *,RealmcCore::allocator,64>
template <typename T, typename Allocator, unsigned kDequeSubarraySize>
void DequeBase<T, Allocator, kDequeSubarraySize>::DoReallocPtrArray(size_type nAdditionalCapacity, Side allocationSide)
{
    const size_type nUsedPtrCount    = (size_type)(mItEnd.mpCurrentArrayPtr - mItBegin.mpCurrentArrayPtr) + 1;
    const size_type nNewUsedPtrCount = nUsedPtrCount + nAdditionalCapacity;
    T             **pPtrArrayBegin;

    if (mnPtrArraySize <= (nNewUsedPtrCount * 2)) // If the array is not more than twice as large as needed, reallocate it...
    {
        const size_type nNewPtrArraySize = mnPtrArraySize + eastl::max_alt(mnPtrArraySize, nAdditionalCapacity) + 2;  // Allocate extra capacity.
        T **const       pNewPtrArray     = DoAllocatePtrArray(nNewPtrArraySize);

        pPtrArrayBegin = pNewPtrArray + (mItBegin.mpCurrentArrayPtr - mpPtrArray) + ((allocationSide == kSideFront) ? nAdditionalCapacity : 0);

        // It's OK to use memcpy instead of memmove because the destination is guaranteed to not overlap the source.
        if (mpPtrArray)
            memcpy(pPtrArrayBegin, mItBegin.mpCurrentArrayPtr, (size_t)((uintptr_t)(mItEnd.mpCurrentArrayPtr + 1) - (uintptr_t)mItBegin.mpCurrentArrayPtr));

        DoFreePtrArray(mpPtrArray, mnPtrArraySize);

        mpPtrArray     = pNewPtrArray;
        mnPtrArraySize = nNewPtrArraySize;
    }
    else // Else just recenter the pointers in the existing array.
    {
        pPtrArrayBegin = mpPtrArray + ((mnPtrArraySize - nNewUsedPtrCount) / 2) + ((allocationSide == kSideFront) ? nAdditionalCapacity : 0);

        if (pPtrArrayBegin < mItBegin.mpCurrentArrayPtr)
            eastl::copy(mItBegin.mpCurrentArrayPtr, mItEnd.mpCurrentArrayPtr + 1, pPtrArrayBegin);
        else
            eastl::copy_backward(mItBegin.mpCurrentArrayPtr, mItEnd.mpCurrentArrayPtr + 1, pPtrArrayBegin + nUsedPtrCount);
    }

    // We need to reset the begin and end iterators, as code that calls this expects them to *not* be invalidated.
    mItBegin.SetSubarray(pPtrArrayBegin);
    mItEnd.SetSubarray((pPtrArrayBegin + nUsedPtrCount) - 1);
}


/**
  \brief Allocates a pointer array (at least kMinPtrArraySize slots) and the subarrays for n
         elements, placed in the middle of the array, and points mItBegin/mItEnd at them.
  \param n  The number of elements to make room for (they are not constructed).
*/
// 0x82A29D88: DequeBase<eastl::pair<float,float>,xcore::eastl_allocator<18,0>,32> (and the other 9); stripped libraries: 0x83A50D88: DequeBase<RealmcCore::IRunnableTask *,RealmcCore::allocator,64>
template <typename T, typename Allocator, unsigned kDequeSubarraySize>
void DequeBase<T, Allocator, kDequeSubarraySize>::DoInit(size_type n)
{
    const size_type nNewPtrArraySize  = (size_type)((n / kDequeSubarraySize) + 1); // Always have at least one, even if n is zero.
    const size_type kMinPtrArraySize_ = kMinPtrArraySize;

    mnPtrArraySize = eastl::max_alt(kMinPtrArraySize_, (nNewPtrArraySize + 2));
    mpPtrArray     = DoAllocatePtrArray(mnPtrArraySize);

    T **const pPtrArrayBegin   = (mpPtrArray + ((mnPtrArraySize - nNewPtrArraySize) / 2)); // Try to place it in the middle.
    T **const pPtrArrayEnd     = pPtrArrayBegin + nNewPtrArraySize;
    T       **pPtrArrayCurrent = pPtrArrayBegin;

    while (pPtrArrayCurrent < pPtrArrayEnd)
        *pPtrArrayCurrent++ = DoAllocateSubarray();

    mItBegin.SetSubarray(pPtrArrayBegin);
    mItBegin.mpCurrent = mItBegin.mpBegin;

    mItEnd.SetSubarray(pPtrArrayEnd - 1);
    mItEnd.mpCurrent = mItEnd.mpBegin + (difference_type)(n % kDequeSubarraySize);
}



///////////////////////////////////////////////////////////////////////
// DequeIterator
///////////////////////////////////////////////////////////////////////

// 0x829E9CC8: DequeIterator<int,int *,int &,64> (and the other 9); stripped libraries: 0x83A4FE30: DequeIterator<RealmcCore::IRunnableTask *,RealmcCore::IRunnableTask * *,RealmcCore::IRunnableTask * &,64>
template <typename T, typename Pointer, typename Reference, unsigned kDequeSubarraySize>
DequeIterator<T, Pointer, Reference, kDequeSubarraySize>::DequeIterator()
    : mpCurrent(NULL), mpBegin(NULL), mpEnd(NULL), mpCurrentArrayPtr(NULL)
{
    // Empty
}


template <typename T, typename Pointer, typename Reference, unsigned kDequeSubarraySize>
DequeIterator<T, Pointer, Reference, kDequeSubarraySize>::DequeIterator(T **pCurrentArrayPtr, T *pCurrent)
    : mpCurrent(pCurrent), mpBegin(*pCurrentArrayPtr), mpEnd(pCurrent + kDequeSubarraySize), mpCurrentArrayPtr(pCurrentArrayPtr)
{
    // Empty
}


// 0x829E8F68: DequeIterator<int,int *,int &,64> (and the other 10); stripped libraries: 0x83A4FB60: DequeIterator<RealmcCore::IRunnableTask *,RealmcCore::IRunnableTask * *,RealmcCore::IRunnableTask * &,64>
template <typename T, typename Pointer, typename Reference, unsigned kDequeSubarraySize>
DequeIterator<T, Pointer, Reference, kDequeSubarraySize>::DequeIterator(const iterator &x)
    : mpCurrent(x.mpCurrent), mpBegin(x.mpBegin), mpEnd(x.mpEnd), mpCurrentArrayPtr(x.mpCurrentArrayPtr)
{
    // Empty
}


template <typename T, typename Pointer, typename Reference, unsigned kDequeSubarraySize>
DequeIterator<T, Pointer, Reference, kDequeSubarraySize>::DequeIterator(const iterator &x, Increment)
    : mpCurrent(x.mpCurrent), mpBegin(x.mpBegin), mpEnd(x.mpEnd), mpCurrentArrayPtr(x.mpCurrentArrayPtr)
{
    operator++();
}


// 0x82A23B18: DequeIterator<eastl::pair<float,float>,...,32> (and the other 1)
template <typename T, typename Pointer, typename Reference, unsigned kDequeSubarraySize>
DequeIterator<T, Pointer, Reference, kDequeSubarraySize>::DequeIterator(const iterator &x, Decrement)
    : mpCurrent(x.mpCurrent), mpBegin(x.mpBegin), mpEnd(x.mpEnd), mpCurrentArrayPtr(x.mpCurrentArrayPtr)
{
    operator--();
}


// 0x82A1BCF0: DequeIterator<eastl::pair<float,float>,...,32> (and the other 1)
template <typename T, typename Pointer, typename Reference, unsigned kDequeSubarraySize>
typename DequeIterator<T, Pointer, Reference, kDequeSubarraySize>::pointer
DequeIterator<T, Pointer, Reference, kDequeSubarraySize>::operator->() const
{
    return mpCurrent;
}


// 0x829E95C0: DequeIterator<int,int *,int &,64> (and the other 9); stripped libraries: 0x83A4FCD0: DequeIterator<RealmcCore::IRunnableTask *,RealmcCore::IRunnableTask * *,RealmcCore::IRunnableTask * &,64>
template <typename T, typename Pointer, typename Reference, unsigned kDequeSubarraySize>
typename DequeIterator<T, Pointer, Reference, kDequeSubarraySize>::reference
DequeIterator<T, Pointer, Reference, kDequeSubarraySize>::operator*() const
{
    return *mpCurrent;
}


// 0x829E8F98: DequeIterator<int,int *,int &,64> (and the other 10); stripped libraries: 0x83A4FB88: DequeIterator<RealmcCore::IRunnableTask *,RealmcCore::IRunnableTask * *,RealmcCore::IRunnableTask * &,64>
template <typename T, typename Pointer, typename Reference, unsigned kDequeSubarraySize>
typename DequeIterator<T, Pointer, Reference, kDequeSubarraySize>::this_type &
DequeIterator<T, Pointer, Reference, kDequeSubarraySize>::operator++()
{
    if (++mpCurrent == mpEnd) // If we stepped off the end of the subarray, move to the start of the next one.
    {
        mpBegin   = *++mpCurrentArrayPtr;
        mpEnd     = mpBegin + kDequeSubarraySize;
        mpCurrent = mpBegin;
    }
    return *this;
}


template <typename T, typename Pointer, typename Reference, unsigned kDequeSubarraySize>
typename DequeIterator<T, Pointer, Reference, kDequeSubarraySize>::this_type
DequeIterator<T, Pointer, Reference, kDequeSubarraySize>::operator++(int)
{
    const this_type temp(*this);
    operator++();
    return temp;
}


// 0x82A1C7B8: DequeIterator<eastl::pair<float,float>,...,32> (and the other 2)
template <typename T, typename Pointer, typename Reference, unsigned kDequeSubarraySize>
typename DequeIterator<T, Pointer, Reference, kDequeSubarraySize>::this_type &
DequeIterator<T, Pointer, Reference, kDequeSubarraySize>::operator--()
{
    if (mpCurrent == mpBegin) // If we are at the start of the subarray, move to the end of the previous one.
    {
        mpBegin   = *--mpCurrentArrayPtr;
        mpEnd     = mpBegin + kDequeSubarraySize;
        mpCurrent = mpEnd; // fall through...
    }
    --mpCurrent;
    return *this;
}


template <typename T, typename Pointer, typename Reference, unsigned kDequeSubarraySize>
typename DequeIterator<T, Pointer, Reference, kDequeSubarraySize>::this_type
DequeIterator<T, Pointer, Reference, kDequeSubarraySize>::operator--(int)
{
    const this_type temp(*this);
    operator--();
    return temp;
}


// 0x82CD42A8: DequeIterator<unsigned int,unsigned int *,unsigned int &,64>
template <typename T, typename Pointer, typename Reference, unsigned kDequeSubarraySize>
typename DequeIterator<T, Pointer, Reference, kDequeSubarraySize>::this_type &
DequeIterator<T, Pointer, Reference, kDequeSubarraySize>::operator+=(difference_type n)
{
    const difference_type subarrayPosition = (mpCurrent - mpBegin) + n;

    // Cast from signed to unsigned (size_t) in order to obviate the need to compare to < 0.
    if ((size_t)subarrayPosition < (size_t)kDequeSubarraySize) // If the new position is within the current subarray (i.e. >= 0 && < kSubArraySize)...
        mpCurrent += n;
    else
    {
        // This is a branchless version which works by offsetting the math to always be in the
        // positive range. The multiplication and division are by a power of two, so this compiles
        // down to one addition, one shift and one subtraction. It fails if n is >= 2^32 - 2^24 or
        // if kDequeSubarraySize is >= 2^24.
        const difference_type subarrayIndex = (((16777216 + subarrayPosition) / (difference_type)kDequeSubarraySize)) - (16777216 / (difference_type)kDequeSubarraySize);

        SetSubarray(mpCurrentArrayPtr + subarrayIndex);
        mpCurrent = mpBegin + (subarrayPosition - (subarrayIndex * (difference_type)kDequeSubarraySize));
    }
    return *this;
}


template <typename T, typename Pointer, typename Reference, unsigned kDequeSubarraySize>
typename DequeIterator<T, Pointer, Reference, kDequeSubarraySize>::this_type &
DequeIterator<T, Pointer, Reference, kDequeSubarraySize>::operator-=(difference_type n)
{
    return (*this).operator+=(-n);
}


// 0x82CDDAB8: DequeIterator<unsigned int,unsigned int *,unsigned int &,64>
template <typename T, typename Pointer, typename Reference, unsigned kDequeSubarraySize>
typename DequeIterator<T, Pointer, Reference, kDequeSubarraySize>::this_type
DequeIterator<T, Pointer, Reference, kDequeSubarraySize>::operator+(difference_type n) const
{
    return this_type(*this).operator+=(n);
}


// 0x82CD4340: DequeIterator<unsigned int,unsigned int *,unsigned int &,64>
template <typename T, typename Pointer, typename Reference, unsigned kDequeSubarraySize>
typename DequeIterator<T, Pointer, Reference, kDequeSubarraySize>::this_type
DequeIterator<T, Pointer, Reference, kDequeSubarraySize>::operator-(difference_type n) const
{
    return this_type(*this).operator+=(-n);
}


/**
  \brief Copies [first, last) to this position: one memmove when everything lies in this one
         subarray, else element by element.
  \return  The end of the copied range.
*/
// 0x82CE8678: DequeIterator<unsigned int,unsigned int *,unsigned int &,64>
template <typename T, typename Pointer, typename Reference, unsigned kDequeSubarraySize>
typename DequeIterator<T, Pointer, Reference, kDequeSubarraySize>::this_type
DequeIterator<T, Pointer, Reference, kDequeSubarraySize>::copy(const iterator &first, const iterator &last, true_type)
{
    // To do: Implement this as a loop which does memcpys between subarrays appropriately.
    //        Currently we only do memcpy if the entire operation occurs within a single subarray.
    if ((first.mpBegin == last.mpBegin) && (first.mpBegin == mpBegin)) // If all operations are within the same subarray, implement the operation as a memmove.
    {
        memmove(mpCurrent, first.mpCurrent, (size_t)((uintptr_t)last.mpCurrent - (uintptr_t)first.mpCurrent));
        return *this + (last.mpCurrent - first.mpCurrent);
    }
    return eastl::copy(first, last, *this);
}


template <typename T, typename Pointer, typename Reference, unsigned kDequeSubarraySize>
typename DequeIterator<T, Pointer, Reference, kDequeSubarraySize>::this_type
DequeIterator<T, Pointer, Reference, kDequeSubarraySize>::copy(const iterator &first, const iterator &last, false_type)
{
    return eastl::copy(first, last, *this);
}


/// Copies [first, last) backward to end at this position: one memmove when everything lies in
/// this one subarray, else element by element.
// 0x82CEBEB0: DequeIterator<unsigned int,unsigned int *,unsigned int &,64>
template <typename T, typename Pointer, typename Reference, unsigned kDequeSubarraySize>
void DequeIterator<T, Pointer, Reference, kDequeSubarraySize>::copy_backward(const iterator &first, const iterator &last, true_type)
{
    // To do: Implement this as a loop which does memmoves between subarrays appropriately.
    //        Currently we only do memcpy if the entire operation occurs within a single subarray.
    if ((first.mpBegin == last.mpBegin) && (first.mpBegin == mpBegin)) // If all operations are within the same subarray, implement the operation as a memmove.
        memmove(mpCurrent - (last.mpCurrent - first.mpCurrent), first.mpCurrent, (size_t)((uintptr_t)last.mpCurrent - (uintptr_t)first.mpCurrent));
    else
        eastl::copy_backward(first, last, *this);
}


template <typename T, typename Pointer, typename Reference, unsigned kDequeSubarraySize>
void DequeIterator<T, Pointer, Reference, kDequeSubarraySize>::copy_backward(const iterator &first, const iterator &last, false_type)
{
    eastl::copy_backward(first, last, *this);
}


// 0x829E9BE8: DequeIterator<Sk8::Net::Ptr<Sk8::Flow::StateMessage>,...,64> (and the other 9); stripped libraries: 0x83A4FE48: DequeIterator<RealmcCore::IRunnableTask *,RealmcCore::IRunnableTask * *,RealmcCore::IRunnableTask * &,64>
template <typename T, typename Pointer, typename Reference, unsigned kDequeSubarraySize>
void DequeIterator<T, Pointer, Reference, kDequeSubarraySize>::SetSubarray(T **pCurrentArrayPtr)
{
    mpCurrentArrayPtr = pCurrentArrayPtr;
    mpBegin           = *pCurrentArrayPtr;
    mpEnd             = mpBegin + kDequeSubarraySize;
}


// The C++ defect report #179 requires that we support comparisons between const and non-const
// iterators; hence the additional template parameters here.
template <typename T, typename PointerA, typename ReferenceA, typename PointerB, typename ReferenceB, unsigned kDequeSubarraySize>
inline bool operator==(const DequeIterator<T, PointerA, ReferenceA, kDequeSubarraySize> &a,
                       const DequeIterator<T, PointerB, ReferenceB, kDequeSubarraySize> &b)
{
    return a.mpCurrent == b.mpCurrent;
}


template <typename T, typename PointerA, typename ReferenceA, typename PointerB, typename ReferenceB, unsigned kDequeSubarraySize>
inline bool operator!=(const DequeIterator<T, PointerA, ReferenceA, kDequeSubarraySize> &a,
                       const DequeIterator<T, PointerB, ReferenceB, kDequeSubarraySize> &b)
{
    return a.mpCurrent != b.mpCurrent;
}


// We provide a version of operator!= for the case where the iterators are of the same type.
// This helps prevent ambiguity errors in the presence of rel_ops.
// 0x829E8FF0: operator!=<int,int *,int &,64> (and the other 10); stripped libraries: 0x83A4FC68: operator!=<RealmcCore::IRunnableTask *,RealmcCore::IRunnableTask * *,RealmcCore::IRunnableTask * &,64>
template <typename T, typename Pointer, typename Reference, unsigned kDequeSubarraySize>
inline bool operator!=(const DequeIterator<T, Pointer, Reference, kDequeSubarraySize> &a,
                       const DequeIterator<T, Pointer, Reference, kDequeSubarraySize> &b)
{
    return a.mpCurrent != b.mpCurrent;
}


template <typename T, typename PointerA, typename ReferenceA, typename PointerB, typename ReferenceB, unsigned kDequeSubarraySize>
inline bool operator<(const DequeIterator<T, PointerA, ReferenceA, kDequeSubarraySize> &a,
                      const DequeIterator<T, PointerB, ReferenceB, kDequeSubarraySize> &b)
{
    return (a.mpCurrentArrayPtr == b.mpCurrentArrayPtr) ? (a.mpCurrent < b.mpCurrent) : (a.mpCurrentArrayPtr < b.mpCurrentArrayPtr);
}


template <typename T, typename PointerA, typename ReferenceA, typename PointerB, typename ReferenceB, unsigned kDequeSubarraySize>
inline bool operator>(const DequeIterator<T, PointerA, ReferenceA, kDequeSubarraySize> &a,
                      const DequeIterator<T, PointerB, ReferenceB, kDequeSubarraySize> &b)
{
    return (a.mpCurrentArrayPtr == b.mpCurrentArrayPtr) ? (a.mpCurrent > b.mpCurrent) : (a.mpCurrentArrayPtr > b.mpCurrentArrayPtr);
}


template <typename T, typename PointerA, typename ReferenceA, typename PointerB, typename ReferenceB, unsigned kDequeSubarraySize>
inline bool operator<=(const DequeIterator<T, PointerA, ReferenceA, kDequeSubarraySize> &a,
                       const DequeIterator<T, PointerB, ReferenceB, kDequeSubarraySize> &b)
{
    return (a.mpCurrentArrayPtr == b.mpCurrentArrayPtr) ? (a.mpCurrent <= b.mpCurrent) : (a.mpCurrentArrayPtr <= b.mpCurrentArrayPtr);
}


template <typename T, typename PointerA, typename ReferenceA, typename PointerB, typename ReferenceB, unsigned kDequeSubarraySize>
inline bool operator>=(const DequeIterator<T, PointerA, ReferenceA, kDequeSubarraySize> &a,
                       const DequeIterator<T, PointerB, ReferenceB, kDequeSubarraySize> &b)
{
    return (a.mpCurrentArrayPtr == b.mpCurrentArrayPtr) ? (a.mpCurrent >= b.mpCurrent) : (a.mpCurrentArrayPtr >= b.mpCurrentArrayPtr);
}


// Random access iterators must support operator + and operator -.
// You can only add an integer to an iterator, and you cannot add two iterators.
template <typename T, typename Pointer, typename Reference, unsigned kDequeSubarraySize>
inline DequeIterator<T, Pointer, Reference, kDequeSubarraySize>
operator+(ptrdiff_t n, const DequeIterator<T, Pointer, Reference, kDequeSubarraySize> &x)
{
    return x + n; // Implement (n + x) in terms of (x + n).
}


/// The distance between two iterators (const and non-const may be mixed, per defect report #179).
// 0x829E9638: operator-<int,int *,int &,int *,int &,64> (and the other 4)
template <typename T, typename PointerA, typename ReferenceA, typename PointerB, typename ReferenceB, unsigned kDequeSubarraySize>
inline typename DequeIterator<T, PointerA, ReferenceA, kDequeSubarraySize>::difference_type
operator-(const DequeIterator<T, PointerA, ReferenceA, kDequeSubarraySize> &a,
          const DequeIterator<T, PointerB, ReferenceB, kDequeSubarraySize> &b)
{
    // This is a fairly clever algorithm that has been used in STL deque implementations since the original HP STL:
    typedef typename DequeIterator<T, PointerA, ReferenceA, kDequeSubarraySize>::difference_type difference_type;

    return ((difference_type)kDequeSubarraySize * ((a.mpCurrentArrayPtr - b.mpCurrentArrayPtr) - 1)) + (a.mpCurrent - a.mpBegin) + (b.mpEnd - b.mpCurrent);
}



///////////////////////////////////////////////////////////////////////
// deque
///////////////////////////////////////////////////////////////////////

// 0x83847490: deque<Sk8::FE::CaCSelectionRingManager::eCACSelRingCmd,allocator,64> (and the other 7); stripped libraries: 0x83A52390: deque<RealmcCore::IRunnableTask *,RealmcCore::allocator,64>
template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline deque<T, Allocator, kDequeSubarraySize>::deque(const allocator_type &allocator)
    : base_type((size_type)0, allocator)
{
    // Empty
}


// 0x82C6DD30: deque<Sk8::Net::Ptr<Sk8::Flow::StateMessage>,xcore::eastl_allocator<46,0>,64> (and the other 1)
template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline deque<T, Allocator, kDequeSubarraySize>::deque(size_type n, const allocator_type &allocator)
    : base_type(n, allocator)
{
    DoFillInit(value_type());
}


template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline deque<T, Allocator, kDequeSubarraySize>::deque(size_type n, const value_type &value, const allocator_type &allocator)
    : base_type(n, allocator)
{
    DoFillInit(value);
}


// 0x82CF1CB8: deque<unsigned int,allocator,64>
template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline deque<T, Allocator, kDequeSubarraySize>::deque(const this_type &x)
    : base_type(x.size(), x.mAllocator)
{
    eastl::uninitialized_copy(x.mItBegin, x.mItEnd, mItBegin);
}


template <typename T, typename Allocator, unsigned kDequeSubarraySize>
template <typename InputIterator>
inline deque<T, Allocator, kDequeSubarraySize>::deque(InputIterator first, InputIterator last)
    : base_type(EASTL_DEQUE_DEFAULT_ALLOCATOR) // Call the empty base constructor, which does nothing. We need to do all the work in our own DoInit.
{
    DoInit(first, last, is_integral<InputIterator>());
}


/// Destroys the elements; the base destructor then frees the memory.
// 0x8383F968: deque<Sk8::FE::CaCSelectionRingManager::eCACSelRingCmd,allocator,64> (and the other 9); stripped libraries: 0x83A52160: deque<RealmcCore::IRunnableTask *,RealmcCore::allocator,64>
template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline deque<T, Allocator, kDequeSubarraySize>::~deque()
{
    for (iterator itCurrent(mItBegin); itCurrent != mItEnd; ++itCurrent)
        itCurrent.mpCurrent->~value_type();
}


template <typename T, typename Allocator, unsigned kDequeSubarraySize>
typename deque<T, Allocator, kDequeSubarraySize>::this_type &
deque<T, Allocator, kDequeSubarraySize>::operator=(const this_type &x)
{
    if (&x != this) // If not assigning to ourselves...
        DoAssign(x.begin(), x.end(), false_type());
    return *this;
}


template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline void deque<T, Allocator, kDequeSubarraySize>::assign(size_type n, const value_type &value)
{
    DoAssignValues(n, value);
}


// It turns out that the C++ std::deque<int, int> specifies a two argument version of assign that
// takes (int size, int value). These are not iterators, so we need to do a template compiler
// trick to do the right thing.
template <typename T, typename Allocator, unsigned kDequeSubarraySize>
template <typename InputIterator>
inline void deque<T, Allocator, kDequeSubarraySize>::assign(InputIterator first, InputIterator last)
{
    DoAssign(first, last, is_integral<InputIterator>());
}


// 0x82A234C0: deque<eastl::pair<float,float>,xcore::eastl_allocator<18,0>,32> (and the other 1)
template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline typename deque<T, Allocator, kDequeSubarraySize>::iterator
deque<T, Allocator, kDequeSubarraySize>::begin()
{
    return mItBegin;
}


template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline typename deque<T, Allocator, kDequeSubarraySize>::const_iterator
deque<T, Allocator, kDequeSubarraySize>::begin() const
{
    return mItBegin;
}


// 0x82A234F0: deque<eastl::pair<float,float>,xcore::eastl_allocator<18,0>,32> (and the other 1)
template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline typename deque<T, Allocator, kDequeSubarraySize>::iterator
deque<T, Allocator, kDequeSubarraySize>::end()
{
    return mItEnd;
}


template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline typename deque<T, Allocator, kDequeSubarraySize>::const_iterator
deque<T, Allocator, kDequeSubarraySize>::end() const
{
    return mItEnd;
}


template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline typename deque<T, Allocator, kDequeSubarraySize>::reverse_iterator
deque<T, Allocator, kDequeSubarraySize>::rbegin()
{
    return reverse_iterator(mItEnd);
}


template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline typename deque<T, Allocator, kDequeSubarraySize>::const_reverse_iterator
deque<T, Allocator, kDequeSubarraySize>::rbegin() const
{
    return const_reverse_iterator(mItEnd);
}


template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline typename deque<T, Allocator, kDequeSubarraySize>::reverse_iterator
deque<T, Allocator, kDequeSubarraySize>::rend()
{
    return reverse_iterator(mItBegin);
}


template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline typename deque<T, Allocator, kDequeSubarraySize>::const_reverse_iterator
deque<T, Allocator, kDequeSubarraySize>::rend() const
{
    return const_reverse_iterator(mItBegin);
}


// 0x82A1BCD0: deque<eastl::pair<float,float>,xcore::eastl_allocator<18,0>,32> (and the other 8); stripped libraries: 0x83A4FAF8: deque<RealmcCore::IRunnableTask *,RealmcCore::allocator,64>
template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline bool deque<T, Allocator, kDequeSubarraySize>::empty() const
{
    return mItBegin.mpCurrent == mItEnd.mpCurrent;
}


// 0x829EE050: deque<int,allocator,64> (and the other 4)
template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline typename deque<T, Allocator, kDequeSubarraySize>::size_type
deque<T, Allocator, kDequeSubarraySize>::size() const
{
    return (size_type)(mItEnd - mItBegin);
}


// 0x82CFA6D8: deque<unsigned int,allocator,64>
template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline void deque<T, Allocator, kDequeSubarraySize>::resize(size_type n, const value_type &value)
{
    const size_type nSizeCurrent = size();

    if (n > nSizeCurrent) // We expect that more often than not, resizes will be upsizes.
        insert(mItEnd, n - nSizeCurrent, value);
    else
        erase(mItBegin + (difference_type)n, mItEnd);
}


template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline void deque<T, Allocator, kDequeSubarraySize>::resize(size_type n)
{
    resize(n, value_type());
}


template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline typename deque<T, Allocator, kDequeSubarraySize>::reference
deque<T, Allocator, kDequeSubarraySize>::operator[](size_type n)
{
    #if EASTL_ASSERT_ENABLED
        if (n >= (size_type)(mItEnd - mItBegin))
            EASTL_ASSERT(!"deque::operator[] -- out of range");
    #endif

    return *(mItBegin + (difference_type)n);
}


template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline typename deque<T, Allocator, kDequeSubarraySize>::const_reference
deque<T, Allocator, kDequeSubarraySize>::operator[](size_type n) const
{
    #if EASTL_ASSERT_ENABLED
        if (n >= (size_type)(mItEnd - mItBegin))
            EASTL_ASSERT(!"deque::operator[] -- out of range");
    #endif

    return *(mItBegin + (difference_type)n);
}


template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline typename deque<T, Allocator, kDequeSubarraySize>::reference
deque<T, Allocator, kDequeSubarraySize>::at(size_type n)
{
    #if EASTL_ASSERT_ENABLED
        if (n >= (size_type)(mItEnd - mItBegin))
            EASTL_ASSERT(!"deque::at -- out of range");
    #endif

    return *(mItBegin + (difference_type)n);
}


template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline typename deque<T, Allocator, kDequeSubarraySize>::const_reference
deque<T, Allocator, kDequeSubarraySize>::at(size_type n) const
{
    #if EASTL_ASSERT_ENABLED
        if (n >= (size_type)(mItEnd - mItBegin))
            EASTL_ASSERT(!"deque::at -- out of range");
    #endif

    return *(mItBegin + (difference_type)n);
}


// 0x829EE0A8: deque<int,allocator,64> (and the other 9); stripped libraries: 0x83A50748: deque<RealmcCore::IRunnableTask *,RealmcCore::allocator,64>
template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline typename deque<T, Allocator, kDequeSubarraySize>::reference
deque<T, Allocator, kDequeSubarraySize>::front()
{
    return *mItBegin;
}


// 0x82CD28F0: deque<Sk8::Net::CommandQueue::CommandInfo,allocator,4> (and the other 1)
template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline typename deque<T, Allocator, kDequeSubarraySize>::const_reference
deque<T, Allocator, kDequeSubarraySize>::front() const
{
    return *mItBegin;
}


// 0x82A291C8: deque<eastl::pair<float,float>,xcore::eastl_allocator<18,0>,32> (and the other 1)
template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline typename deque<T, Allocator, kDequeSubarraySize>::reference
deque<T, Allocator, kDequeSubarraySize>::back()
{
    return *iterator(mItEnd, typename iterator::Decrement());
}


template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline typename deque<T, Allocator, kDequeSubarraySize>::const_reference
deque<T, Allocator, kDequeSubarraySize>::back() const
{
    return *iterator(mItEnd, typename iterator::Decrement());
}


template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline void deque<T, Allocator, kDequeSubarraySize>::push_front(const value_type &value)
{
    if (mItBegin.mpCurrent != mItBegin.mpBegin) // If we have room in the first subarray we are using...
        ::new((void *)--mItBegin.mpCurrent) value_type(value);
    else
        DoPushFront(value);
}


template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline void deque<T, Allocator, kDequeSubarraySize>::push_front()
{
    push_front(value_type());
}


// 0x829F9CD0: deque<int,allocator,64> (and the other 9); stripped libraries: 0x83A52408: deque<RealmcCore::IRunnableTask *,RealmcCore::allocator,64>
template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline void deque<T, Allocator, kDequeSubarraySize>::push_back(const value_type &value)
{
    if ((mItEnd.mpCurrent + 1) != mItEnd.mpEnd) // If we have room in the last subarray we are using...
        ::new((void *)mItEnd.mpCurrent++) value_type(value);
    else
        DoPushBack(value);
}


template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline void deque<T, Allocator, kDequeSubarraySize>::push_back()
{
    push_back(value_type());
}


// 0x82A2CCC8: deque<eastl::pair<float,float>,xcore::eastl_allocator<18,0>,32> (and the other 9); stripped libraries: 0x83A515A8: deque<RealmcCore::IRunnableTask *,RealmcCore::allocator,64>
template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline void deque<T, Allocator, kDequeSubarraySize>::pop_front()
{
    if ((mItBegin.mpCurrent + 1) != mItBegin.mpEnd) // If the operation is very simple...
        (mItBegin.mpCurrent++)->~value_type();
    else
        DoPopFront();
}


template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline void deque<T, Allocator, kDequeSubarraySize>::pop_back()
{
    if (mItEnd.mpCurrent != mItEnd.mpBegin) // If the operation is very simple...
        (--mItEnd.mpCurrent)->~value_type();
    else
        DoPopBack();
}


template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline typename deque<T, Allocator, kDequeSubarraySize>::iterator
deque<T, Allocator, kDequeSubarraySize>::insert(iterator position, const value_type &value)
{
    if (position.mpCurrent == mItEnd.mpCurrent) // If we are doing the same thing as push_back...
    {
        push_back(value);
        return iterator(mItEnd, typename iterator::Decrement()); // Unfortunately, we need to make an iterator here, as the above push_back is an operation that can invalidate existing iterators.
    }
    else if (position.mpCurrent == mItBegin.mpCurrent) // If we are doing the same thing as push_front...
    {
        push_front(value);
        return mItBegin;
    }

    return DoInsertValue(position, value);
}


// 0x82CF6458: deque<unsigned int,allocator,64>
template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline void deque<T, Allocator, kDequeSubarraySize>::insert(iterator position, size_type n, const value_type &value)
{
    DoInsertValues(position, n, value);
}


template <typename T, typename Allocator, unsigned kDequeSubarraySize>
template <typename InputIterator>
inline void deque<T, Allocator, kDequeSubarraySize>::insert(iterator position, InputIterator first, InputIterator last)
{
    DoInsert(position, first, last, is_integral<InputIterator>()); // The C++ standard requires this sort of behaviour, as InputIterator might actually be Integer and 'first' is really 'count' and 'last' is really 'value'.
}


/// Erases the element at position, moving the shorter side (front or back) over it.
template <typename T, typename Allocator, unsigned kDequeSubarraySize>
typename deque<T, Allocator, kDequeSubarraySize>::iterator
deque<T, Allocator, kDequeSubarraySize>::erase(iterator position)
{
    iterator itNext(position, typename iterator::Increment());
    const difference_type i(position - mItBegin);

    if (i < (difference_type)(size() / 2)) // Should we move the front entries forward or the back entries backward? We divide the range in half.
    {
        itNext.copy_backward(mItBegin, position, has_trivial_relocate<value_type>());
        pop_front();
    }
    else
    {
        position.copy(itNext, mItEnd, has_trivial_relocate<value_type>());
        pop_back();
    }

    return mItBegin + i;
}


/**
  \brief Erases [first, last), moving the shorter side (front or back) over the gap and freeing
         the subarrays that become unused.
  \return  The position after the erased range.
*/
// 0x82CF24F8: deque<unsigned int,allocator,64>
template <typename T, typename Allocator, unsigned kDequeSubarraySize>
typename deque<T, Allocator, kDequeSubarraySize>::iterator
deque<T, Allocator, kDequeSubarraySize>::erase(iterator first, iterator last)
{
    if ((first != mItBegin) || (last != mItEnd)) // If not erasing everything... (We expect that the user won't call erase(begin, end) because instead the user would just call clear.)
    {
        const difference_type n(last - first);
        const difference_type i(first - mItBegin);

        if (i < (difference_type)((size() - n) / 2)) // Should we move the front entries forward or the back entries backward? We divide the range in half.
        {
            const iterator itNewBegin(mItBegin + n);
            T **const      pPtrArrayBegin = mItBegin.mpCurrentArrayPtr;

            last.copy_backward(mItBegin, first, has_trivial_relocate<value_type>());

            for (; mItBegin != itNewBegin; ++mItBegin) // Question: If value_type is a POD type, will the compiler generate this loop at all?
                mItBegin.mpCurrent->~value_type();     //           If so, then we need to make a specialization for destructing PODs.

            DoFreeSubarrays(pPtrArrayBegin, itNewBegin.mpCurrentArrayPtr);

            // mItBegin = itNewBegin; <-- Not necessary, as the above loop makes it so already.
        }
        else // Else we will be moving back entries backward.
        {
            iterator  itNewEnd(mItEnd - n);
            T **const pPtrArrayEnd = itNewEnd.mpCurrentArrayPtr + 1;

            first.copy(last, mItEnd, has_trivial_relocate<value_type>());

            for (iterator itTemp(itNewEnd); itTemp != mItEnd; ++itTemp)
                itTemp.mpCurrent->~value_type();

            DoFreeSubarrays(pPtrArrayEnd, mItEnd.mpCurrentArrayPtr + 1);

            mItEnd = itNewEnd;
        }

        return mItBegin + i;
    }

    clear();
    return mItEnd;
}


/// Destroys all elements and frees all subarrays except the first, which mItBegin/mItEnd keep.
// 0x82CD25D8: deque<unsigned int,allocator,64> (and the other 3)
template <typename T, typename Allocator, unsigned kDequeSubarraySize>
void deque<T, Allocator, kDequeSubarraySize>::clear()
{
    // Destroy all values and all subarrays they belong to, except for the first one,
    // as we need to reserve some space for a valid mItBegin/mItEnd.
    if (mItBegin.mpCurrentArrayPtr != mItEnd.mpCurrentArrayPtr) // If there are multiple subarrays (more often than not, this will be so)...
    {
        for (value_type *p1 = mItBegin.mpCurrent; p1 < mItBegin.mpEnd; ++p1)
            p1->~value_type();
        for (value_type *p2 = mItEnd.mpBegin; p2 < mItEnd.mpCurrent; ++p2)
            p2->~value_type();
        DoFreeSubarray(mItEnd.mpBegin); // Leave mItBegin with a valid subarray.
    }
    else
    {
        for (value_type *p = mItBegin.mpCurrent; p < mItEnd.mpCurrent; ++p)
            p->~value_type();
        // Don't free the one existing subarray, as we need it for mItBegin/mItEnd.
    }

    for (value_type **pPtrArray = mItBegin.mpCurrentArrayPtr + 1; pPtrArray < mItEnd.mpCurrentArrayPtr; ++pPtrArray)
    {
        for (value_type *p = *pPtrArray, *pEnd = *pPtrArray + kDequeSubarraySize; p < pEnd; ++p)
            p->~value_type();
        DoFreeSubarray(*pPtrArray);
    }

    mItEnd = mItBegin; // mItBegin/mItEnd will not be dereferencable.
}


template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline void deque<T, Allocator, kDequeSubarraySize>::swap(deque &x)
{
    eastl::swap(mpPtrArray,     x.mpPtrArray);
    eastl::swap(mnPtrArraySize, x.mnPtrArraySize);
    eastl::swap(mItBegin,       x.mItBegin);
    eastl::swap(mItEnd,         x.mItEnd);
    eastl::swap(mAllocator,     x.mAllocator);
}


template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline bool deque<T, Allocator, kDequeSubarraySize>::validate() const
{
    // To do: More detailed validation.
    // To do: Try to make the validation resistant to crashes if the data is invalid.
    if ((end() - begin()) < 0)
        return false;
    return true;
}


template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline int deque<T, Allocator, kDequeSubarraySize>::validate_iterator(const_iterator i) const
{
    // To do: We don't currently track isf_current, will need to make it do so.
    // To do: Fix the validation below, as it will not catch all invalid iterators.
    if ((i - begin()) < 0)
        return isf_none;

    if ((end() - i) < 0)
        return isf_none;

    if (i == end())
        return (isf_valid | isf_current);

    return (isf_valid | isf_current | isf_can_dereference);
}


template <typename T, typename Allocator, unsigned kDequeSubarraySize>
template <typename Integer>
inline void deque<T, Allocator, kDequeSubarraySize>::DoInit(Integer n, Integer value, true_type)
{
    base_type::DoInit(n); // Call the base uninitialized init function.
    DoFillInit(value);
}


template <typename T, typename Allocator, unsigned kDequeSubarraySize>
template <typename InputIterator>
inline void deque<T, Allocator, kDequeSubarraySize>::DoInit(InputIterator first, InputIterator last, false_type)
{
    typedef typename eastl::iterator_traits<InputIterator>::iterator_category IC;
    DoInitFromIterator(first, last, IC());
}


template <typename T, typename Allocator, unsigned kDequeSubarraySize>
template <typename InputIterator>
inline void deque<T, Allocator, kDequeSubarraySize>::DoInitFromIterator(InputIterator first, InputIterator last, std::input_iterator_tag)
{
    base_type::DoInit(0); // Call the base uninitialized init function, but don't actually allocate any values.

    // We have little choice but to turn through the source iterator and call push_back for each
    // item. It can be slow because it will keep reallocating the container memory as we go. We
    // are not allowed to use distance() on an InputIterator.
    for (; first != last; ++first)
        push_back(*first);
}


template <typename T, typename Allocator, unsigned kDequeSubarraySize>
template <typename ForwardIterator>
inline void deque<T, Allocator, kDequeSubarraySize>::DoInitFromIterator(ForwardIterator first, ForwardIterator last, std::forward_iterator_tag)
{
    const size_type n = (size_type)eastl::distance(first, last);
    value_type    **pPtrArrayCurrent;

    base_type::DoInit(n); // Call the base uninitialized init function.

    for (pPtrArrayCurrent = mItBegin.mpCurrentArrayPtr; pPtrArrayCurrent < mItEnd.mpCurrentArrayPtr; ++pPtrArrayCurrent) // Copy to the known-to-be-completely-used subarrays.
    {
        // We use uninitialized_copy() and advance() instead of just iterating from first to last
        // and constructing as we go, so that POD data types can be copied with memcpy.
        ForwardIterator current(first);

        eastl::advance(current, kDequeSubarraySize);
        eastl::uninitialized_copy(first, current, *pPtrArrayCurrent);
        first = current;
    }

    eastl::uninitialized_copy(first, last, mItEnd.mpBegin);
}


/// Copy-constructs value into every element of the uninitialized range DoInit set up.
// 0x82A29670: deque<eastl::pair<float,float>,xcore::eastl_allocator<18,0>,32> (and the other 1)
template <typename T, typename Allocator, unsigned kDequeSubarraySize>
void deque<T, Allocator, kDequeSubarraySize>::DoFillInit(const value_type &value)
{
    value_type **pPtrArrayCurrent = mItBegin.mpCurrentArrayPtr;

    while (pPtrArrayCurrent < mItEnd.mpCurrentArrayPtr)
    {
        eastl::uninitialized_fill(*pPtrArrayCurrent, *pPtrArrayCurrent + kDequeSubarraySize, value);
        ++pPtrArrayCurrent;
    }
    eastl::uninitialized_fill(mItEnd.mpBegin, mItEnd.mpCurrent, value);
}


template <typename T, typename Allocator, unsigned kDequeSubarraySize>
template <typename Integer>
inline void deque<T, Allocator, kDequeSubarraySize>::DoAssign(Integer n, Integer value, true_type) // true_type means this is the integer version instead of iterator version.
{
    DoAssignValues(static_cast<size_type>(n), static_cast<value_type>(value));
}


template <typename T, typename Allocator, unsigned kDequeSubarraySize>
template <typename InputIterator>
inline void deque<T, Allocator, kDequeSubarraySize>::DoAssign(InputIterator first, InputIterator last, false_type) // false_type means this is the iterator version instead of integer version.
{
    // Actually, the implementation below requires first/last to be a ForwardIterator and not just an InputIterator.
    const size_type n     = (size_type)eastl::distance(first, last);
    const size_type nSize = size();

    if (n > nSize) // If we are increasing the size...
    {
        InputIterator atEnd(first);

        eastl::advance(atEnd, (difference_type)nSize);
        eastl::copy(first, atEnd, mItBegin);
        insert(mItEnd, atEnd, last);
    }
    else // n is <= size.
    {
        iterator itEnd(eastl::copy(first, last, mItBegin));

        if (n < nSize) // If we need to erase any trailing elements...
            erase(itEnd, mItEnd);
    }
}


template <typename T, typename Allocator, unsigned kDequeSubarraySize>
void deque<T, Allocator, kDequeSubarraySize>::DoAssignValues(size_type n, const value_type &value)
{
    const size_type nSize = size();

    if (n > nSize) // If we are increasing the size...
    {
        eastl::fill(mItBegin, mItEnd, value);
        insert(mItEnd, n - nSize, value);
    }
    else
    {
        erase(mItBegin + (difference_type)n, mItEnd);
        eastl::fill(mItBegin, mItEnd, value);
    }
}


template <typename T, typename Allocator, unsigned kDequeSubarraySize>
template <typename Integer>
inline void deque<T, Allocator, kDequeSubarraySize>::DoInsert(const iterator &position, Integer n, Integer value, true_type)
{
    DoInsertValues(position, (size_type)n, (value_type)value);
}


template <typename T, typename Allocator, unsigned kDequeSubarraySize>
template <typename InputIterator>
inline void deque<T, Allocator, kDequeSubarraySize>::DoInsert(const iterator &position, const InputIterator &first, const InputIterator &last, false_type)
{
    typedef typename eastl::iterator_traits<InputIterator>::iterator_category IC;
    DoInsertFromIterator(position, first, last, IC());
}


template <typename T, typename Allocator, unsigned kDequeSubarraySize>
template <typename ForwardIterator>
void deque<T, Allocator, kDequeSubarraySize>::DoInsertFromIterator(iterator position, const ForwardIterator &first, const ForwardIterator &last, std::forward_iterator_tag)
{
    const size_type n = (size_type)eastl::distance(first, last);

    // This implementation is nearly identical to DoInsertValues below.
    // If you make a bug fix to one, you will likely want to fix the other.
    if (position.mpCurrent == mItBegin.mpCurrent) // If inserting at the beginning or into an empty container...
    {
        iterator itNewBegin(DoReallocSubarray(n, kSideFront)); // Note that itNewBegin.mpCurrent != mItBegin.mpCurrent.

        eastl::uninitialized_copy(first, last, itNewBegin);
        mItBegin = itNewBegin;
    }
    else if (position.mpCurrent == mItEnd.mpCurrent) // If inserting at the end (i.e. appending)...
    {
        const iterator itNewEnd(DoReallocSubarray(n, kSideBack)); // Note that itNewEnd.mpCurrent != mItEnd.mpCurrent.

        eastl::uninitialized_copy(first, last, mItEnd);
        mItEnd = itNewEnd;
    }
    else
    {
        const difference_type nInsertionIndex = position - mItBegin;
        const size_type       nSize           = size();

        if (nInsertionIndex < (difference_type)(nSize / 2)) // If the insertion index is in the front half of the deque... grow the deque at the front.
        {
            const iterator itNewBegin(DoReallocSubarray(n, kSideFront)); // Note that itNewBegin.mpCurrent != mItBegin.mpCurrent.
            const iterator itOldBegin(mItBegin);
            position = mItBegin + nInsertionIndex; // We need to reset this value because the reallocation above can invalidate iterators.

            if (nInsertionIndex >= (difference_type)n) // If the newly inserted items will be entirely within the old area...
            {
                iterator itUCopyEnd(mItBegin + (difference_type)n);

                eastl::uninitialized_copy(mItBegin, itUCopyEnd, itNewBegin);
                itUCopyEnd = eastl::copy(itUCopyEnd, position, itOldBegin); // Recycle 'itUCopyEnd' to mean something else.
                eastl::copy(first, last, itUCopyEnd);
            }
            else // Else the newly inserted items are going within the newly allocated area at the front.
            {
                ForwardIterator mid(first);

                eastl::advance(mid, (difference_type)n - nInsertionIndex);
                eastl::uninitialized_copy_copy(mItBegin, position, first, mid, itNewBegin);
                eastl::copy(mid, last, itOldBegin);
            }
            mItBegin = itNewBegin;
        }
        else
        {
            const iterator        itNewEnd(DoReallocSubarray(n, kSideBack));
            const iterator        itOldEnd(mItEnd);
            const difference_type nPushedCount = (difference_type)nSize - nInsertionIndex;
            position = mItEnd - nPushedCount; // We need to reset this value because the reallocation above can invalidate iterators.

            if ((difference_type)n < nPushedCount) // If the newly inserted items will be entirely within the old area...
            {
                iterator itUCopyEnd(mItEnd - (difference_type)n);

                eastl::uninitialized_copy(itUCopyEnd, mItEnd, mItEnd);
                itUCopyEnd = eastl::copy_backward(position, itUCopyEnd, itOldEnd); // Recycle 'itUCopyEnd' to mean something else.
                eastl::copy(first, last, position);
            }
            else // Else the newly inserted items are going within the newly allocated area at the back.
            {
                ForwardIterator mid(first);

                eastl::advance(mid, nPushedCount);
                eastl::uninitialized_copy_copy(mid, last, position, mItEnd, mItEnd);
                eastl::copy(first, mid, position);
            }
            mItEnd = itNewEnd;
        }
    }
}


/**
  \brief Inserts n copies of value before position: at either end into newly reserved room,
         elsewhere by moving the shorter side (front or back) out of the way.
  \param position  Where to insert.
  \param n         How many copies.
  \param value     The value (copied first, as it may be an element of this deque).
*/
// 0x82CF3A48: deque<unsigned int,allocator,64>
template <typename T, typename Allocator, unsigned kDequeSubarraySize>
void deque<T, Allocator, kDequeSubarraySize>::DoInsertValues(iterator position, size_type n, const value_type &value)
{
    if (position.mpCurrent == mItBegin.mpCurrent) // If inserting at the beginning or into an empty container...
    {
        iterator itNewBegin(DoReallocSubarray(n, kSideFront)); // itNewBegin to mItBegin refers to memory that isn't initialized yet; so it's not truly a valid iterator. Or at least not a dereferencable one.

        // Note that we don't make a temp copy of 'value' here. This is because in a deque,
        // insertion at either the front or back doesn't cause a reallocation or move of data in
        // the middle. That's a key feature of deques, in fact.
        eastl::uninitialized_fill(itNewBegin, mItBegin, value);
        mItBegin = itNewBegin;
    }
    else if (position.mpCurrent == mItEnd.mpCurrent) // If inserting at the end (i.e. appending)...
    {
        const iterator itNewEnd(DoReallocSubarray(n, kSideBack)); // mItEnd to itNewEnd refers to memory that isn't initialized yet; so it's not truly a valid iterator. Or at least not a dereferencable one.

        eastl::uninitialized_fill(mItEnd, itNewEnd, value);
        mItEnd = itNewEnd;
    }
    else
    {
        // Note that we have a 'value' parameter which could be coming from within the container.
        // If this is so, then we need to make a temp copy of it, as the code below will move data
        // around in the container, which could result in 'value' being overwritten.
        const value_type      valueSaved(value);
        const difference_type nInsertionIndex = position - mItBegin;
        const size_type       nSize = size();

        if (nInsertionIndex < (difference_type)(nSize / 2)) // If the insertion index is in the front half of the deque... grow the deque at the front.
        {
            const iterator itNewBegin(DoReallocSubarray(n, kSideFront)); // itNewBegin to mItBegin refers to memory that isn't initialized yet; so it's not truly a valid iterator. Or at least not a dereferencable one.
            const iterator itOldBegin(mItBegin);
            position = mItBegin + nInsertionIndex; // We need to reset this value because the reallocation above can invalidate iterators.

            if (nInsertionIndex >= (difference_type)n) // If the newly inserted items will be entirely within the old area...
            {
                iterator itUCopyEnd(mItBegin + (difference_type)n);

                eastl::uninitialized_copy(mItBegin, itUCopyEnd, itNewBegin);
                itUCopyEnd = eastl::copy(itUCopyEnd, position, itOldBegin); // Recycle 'itUCopyEnd' to mean something else.
                eastl::fill(itUCopyEnd, position, valueSaved);
            }
            else // Else the newly inserted items are going within the newly allocated area at the front.
            {
                eastl::uninitialized_copy_fill(mItBegin, position, itNewBegin, mItBegin, valueSaved);
                eastl::fill(itOldBegin, position, valueSaved);
            }
            mItBegin = itNewBegin;
        }
        else // Else the insertion index is in the back half of the deque, so grow the deque at the back.
        {
            const iterator        itNewEnd(DoReallocSubarray(n, kSideBack)); // mItEnd to itNewEnd refers to memory that isn't initialized yet; so it's not truly a valid iterator. Or at least not a dereferencable one.
            const iterator        itOldEnd(mItEnd);
            const difference_type nPushedCount = (difference_type)nSize - nInsertionIndex;
            position = mItEnd - nPushedCount; // We need to reset this value because the reallocation above can invalidate iterators.

            if ((difference_type)n < nPushedCount) // If the newly inserted items will be entirely within the old area...
            {
                iterator itUCopyEnd(mItEnd - (difference_type)n);

                eastl::uninitialized_copy(itUCopyEnd, mItEnd, mItEnd);
                itUCopyEnd = eastl::copy_backward(position, itUCopyEnd, itOldEnd); // Recycle 'itUCopyEnd' to mean something else.
                eastl::fill(position, itUCopyEnd, valueSaved);
            }
            else // Else the newly inserted items are going within the newly allocated area at the back.
            {
                eastl::uninitialized_fill_copy(mItEnd, position + (difference_type)n, valueSaved, position, mItEnd);
                eastl::fill(position, itOldEnd, valueSaved);
            }
            mItEnd = itNewEnd;
        }
    }
}


/// insert() of one value in the middle: moves the shorter side (front or back) by one element.
template <typename T, typename Allocator, unsigned kDequeSubarraySize>
typename deque<T, Allocator, kDequeSubarraySize>::iterator
deque<T, Allocator, kDequeSubarraySize>::DoInsertValue(iterator position, const value_type &value)
{
    value_type            valueSaved(value); // value could be an element of this deque, which the code below moves.
    const difference_type i(position - mItBegin);

    if (i < (difference_type)(size() / 2)) // Should we insert at the front or at the back? We divide the range in half.
    {
        push_front(front()); // This operation potentially invalidates all existing iterators and so we need to assign them anew relative to mItBegin below.

        position = mItBegin + i;

        const iterator newPosition  (position, typename iterator::Increment());
              iterator oldBegin     (mItBegin, typename iterator::Increment());
        const iterator oldBeginPlus1(oldBegin, typename iterator::Increment());

        oldBegin.copy(oldBeginPlus1, newPosition, has_trivial_relocate<value_type>());
    }
    else
    {
        push_back(back());

        position = mItBegin + i;

              iterator oldBack      (mItEnd,  typename iterator::Decrement());
        const iterator oldBackMinus1(oldBack, typename iterator::Decrement());

        oldBack.copy_backward(position, oldBackMinus1, has_trivial_relocate<value_type>());
    }

    *position = valueSaved;

    return position;
}


/// push_back when the last subarray is full: starts a new subarray (growing the pointer array
/// when it has no slot after the last one).
// 0x82A2CF90: deque<eastl::pair<float,float>,xcore::eastl_allocator<18,0>,32> (and the other 9); stripped libraries: 0x83A517C0: deque<RealmcCore::IRunnableTask *,RealmcCore::allocator,64>
template <typename T, typename Allocator, unsigned kDequeSubarraySize>
void deque<T, Allocator, kDequeSubarraySize>::DoPushBack(const value_type &value)
{
    value_type valueSaved(value); // We need to make a temporary, because if value refers to something within this container that will be moved during the realloc, the reference becomes invalid.

    if (((mItEnd.mpCurrentArrayPtr - mpPtrArray) + 1) >= (difference_type)mnPtrArraySize) // If we are at the end of the pointer array...
        DoReallocPtrArray(1, kSideBack);

    mItEnd.mpCurrentArrayPtr[1] = DoAllocateSubarray();

    ::new((void *)mItEnd.mpCurrent) value_type(valueSaved);
    mItEnd.SetSubarray(mItEnd.mpCurrentArrayPtr + 1);
    mItEnd.mpCurrent = mItEnd.mpBegin;
}


/// push_front when the first subarray is full: starts a new subarray before it (growing the
/// pointer array when it has no slot before the first one).
template <typename T, typename Allocator, unsigned kDequeSubarraySize>
void deque<T, Allocator, kDequeSubarraySize>::DoPushFront(const value_type &value)
{
    value_type valueSaved(value); // We need to make a temporary, because if value refers to something within this container that will be moved during the realloc, the reference becomes invalid.

    if (mItBegin.mpCurrentArrayPtr == mpPtrArray) // If we are at the beginning of the pointer array...
        DoReallocPtrArray(1, kSideFront);

    mItBegin.mpCurrentArrayPtr[-1] = DoAllocateSubarray();

    mItBegin.SetSubarray(mItBegin.mpCurrentArrayPtr - 1);
    mItBegin.mpCurrent = mItBegin.mpEnd - 1;
    ::new((void *)mItBegin.mpCurrent) value_type(valueSaved);
}


/// pop_front of the last element of the first subarray: frees that subarray.
// 0x8384FDB0: deque<Sk8::FE::CaCSelectionRingManager::eCACSelRingCmd,allocator,64> (and the other 9); stripped libraries: 0x83A507D8: deque<RealmcCore::IRunnableTask *,RealmcCore::allocator,64>
template <typename T, typename Allocator, unsigned kDequeSubarraySize>
void deque<T, Allocator, kDequeSubarraySize>::DoPopFront()
{
    mItBegin.mpCurrent->~value_type(); // mpCurrent == mpEnd - 1
    DoFreeSubarray(mItBegin.mpBegin);
    mItBegin.SetSubarray(mItBegin.mpCurrentArrayPtr + 1);
    mItBegin.mpCurrent = mItBegin.mpBegin;
}


/// pop_back when the last subarray is empty: frees it and destroys the last element of the one before.
template <typename T, typename Allocator, unsigned kDequeSubarraySize>
void deque<T, Allocator, kDequeSubarraySize>::DoPopBack()
{
    DoFreeSubarray(mItEnd.mpBegin);
    mItEnd.SetSubarray(mItEnd.mpCurrentArrayPtr - 1);
    mItEnd.mpCurrent = mItEnd.mpEnd - 1;
    mItEnd.mpCurrent->~value_type();
}



///////////////////////////////////////////////////////////////////////
// global operators
///////////////////////////////////////////////////////////////////////

template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline bool operator==(const deque<T, Allocator, kDequeSubarraySize> &a, const deque<T, Allocator, kDequeSubarraySize> &b)
{
    return ((a.size() == b.size()) && eastl::equal(a.begin(), a.end(), b.begin()));
}

template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline bool operator!=(const deque<T, Allocator, kDequeSubarraySize> &a, const deque<T, Allocator, kDequeSubarraySize> &b)
{
    return ((a.size() != b.size()) || !eastl::equal(a.begin(), a.end(), b.begin()));
}

template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline bool operator<(const deque<T, Allocator, kDequeSubarraySize> &a, const deque<T, Allocator, kDequeSubarraySize> &b)
{
    return eastl::lexicographical_compare(a.begin(), a.end(), b.begin(), b.end());
}

template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline bool operator>(const deque<T, Allocator, kDequeSubarraySize> &a, const deque<T, Allocator, kDequeSubarraySize> &b)
{
    return b < a;
}

template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline bool operator<=(const deque<T, Allocator, kDequeSubarraySize> &a, const deque<T, Allocator, kDequeSubarraySize> &b)
{
    return !(b < a);
}

template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline bool operator>=(const deque<T, Allocator, kDequeSubarraySize> &a, const deque<T, Allocator, kDequeSubarraySize> &b)
{
    return !(a < b);
}

template <typename T, typename Allocator, unsigned kDequeSubarraySize>
inline void swap(deque<T, Allocator, kDequeSubarraySize> &a, deque<T, Allocator, kDequeSubarraySize> &b)
{
    a.swap(b);
}

} // namespace eastl

#endif // EASTL_DEQUE_H
