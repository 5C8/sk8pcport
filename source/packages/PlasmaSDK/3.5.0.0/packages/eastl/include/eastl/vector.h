// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PlasmaSDK's EASTL (namespace plasma_eastl): vector, a dynamic array as std::vector, built on
/// VectorBase, which owns the memory.
///
/// The generated file had one explicit specialization per element type (1077 instantiations of
/// 43 members in the binary); this is the one generic definition they came from. Each member's
/// // 0xADDRESS comment names one instantiation of it. This EASTL is older than the game's
/// (EASTL/vector.h), whose code this file otherwise shares: clear() goes through erase(), only
/// at() checks its argument, and push_back, insert and the DoInsert helpers differ in detail.
/// PlasmaSDK is a debug build (no inlining), so every member it uses is a function of its own in
/// the binary; the members it never uses have no code there and follow the game's version.

#ifndef PLASMA_EASTL_VECTOR_H
#define PLASMA_EASTL_VECTOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eastl/internal/config.h"
#include "eastl/allocator.h"
#include "eastl/type_traits.h"
#include "eastl/iterator.h"
#include "eastl/algorithm.h"
#include "eastl/memory.h"

#include <stddef.h>
#include <new>

// The macros carry the PLASMA_ prefix of the include guards: the game's EASTL defines the
// unprefixed ones, and both EASTLs can be included in the same translation unit.

/// PLASMA_EASTL_VECTOR_DEFAULT_NAME: the name of a vector's allocator when it is given none.
#ifndef PLASMA_EASTL_VECTOR_DEFAULT_NAME
    #define PLASMA_EASTL_VECTOR_DEFAULT_NAME "EASTL vector"
#endif

#ifndef PLASMA_EASTL_VECTOR_DEFAULT_ALLOCATOR
    #define PLASMA_EASTL_VECTOR_DEFAULT_ALLOCATOR allocator_type(PLASMA_EASTL_VECTOR_DEFAULT_NAME)
#endif

namespace plasma_eastl {

///////////////////////////////////////////////////////////////////////
// VectorBase
///////////////////////////////////////////////////////////////////////

/// VectorBase
///
/// The memory of a vector: allocates in its constructor and frees in its destructor, so that the
/// vector's own constructors need no clean-up if constructing the elements fails part way.
///
template <typename T, typename Allocator>
struct VectorBase
{
    typedef Allocator allocator_type;
    typedef size_t    size_type;
    typedef ptrdiff_t difference_type;

    static const size_type kAlignment       = EASTL_ALIGN_OF(T);
    static const size_type kAlignmentOffset = 0;
    static const size_type npos             = (size_type)-1;    ///< 'npos' means non-valid position or simply non-position.
    static const size_type kMaxSize         = (size_type)-2;    ///< -1 is reserved for npos.

protected:
    T              *mpBegin;
    T              *mpEnd;
    T              *mpCapacity;
    allocator_type  mAllocator;

public:
    VectorBase(const allocator_type &allocator);
    VectorBase(size_type n, const allocator_type &allocator);
    ~VectorBase();

    allocator_type &get_allocator();
    void            set_allocator(const allocator_type &allocator);

protected:
    T        *DoAllocate(size_type n);
    void      DoFree(T *p, size_type n);
    size_type GetNewCapacity(size_type currentCapacity);
};

// 0x83297420: VectorBase<Fesl::AssociationListImpl *,allocator> (and 63 others)
template <typename T, typename Allocator>
inline VectorBase<T, Allocator>::VectorBase(const allocator_type &allocator)
    : mpBegin(NULL), mpEnd(NULL), mpCapacity(NULL), mAllocator(allocator)
{
}

// 0x83362C90: VectorBase<pair<unsigned int,unsigned int>,allocator>
template <typename T, typename Allocator>
inline VectorBase<T, Allocator>::VectorBase(size_type n, const allocator_type &allocator)
    : mAllocator(allocator)
{
    mpBegin    = DoAllocate(n);
    mpEnd      = mpBegin;
    mpCapacity = mpBegin + n;
}

// 0x83297488: VectorBase<Fesl::AssociationListImpl *,allocator> (and 63 others)
template <typename T, typename Allocator>
inline VectorBase<T, Allocator>::~VectorBase()
{
    if (mpBegin)
        mAllocator.deallocate(mpBegin, (size_type)(mpCapacity - mpBegin) * sizeof(T));
}

// 0x832D7258: VectorBase<char const *,allocator> (and 24 others)
template <typename T, typename Allocator>
inline typename VectorBase<T, Allocator>::allocator_type &VectorBase<T, Allocator>::get_allocator()
{
    return mAllocator;
}

template <typename T, typename Allocator>
inline void VectorBase<T, Allocator>::set_allocator(const allocator_type &allocator)
{
    mAllocator = allocator;
}

/// Allocates n elements (NULL for none, which is what the default constructor leaves too).
// 0x832987A8: VectorBase<Fesl::AssociationListImpl *,allocator> (and 62 others)
template <typename T, typename Allocator>
inline T *VectorBase<T, Allocator>::DoAllocate(size_type n)
{
    return n ? (T *)allocate_memory(mAllocator, n * sizeof(T), kAlignment, kAlignmentOffset) : NULL;
}

// 0x832974E8: VectorBase<Fesl::AssociationListImpl *,allocator> (and 62 others)
template <typename T, typename Allocator>
inline void VectorBase<T, Allocator>::DoFree(T *p, size_type n)
{
    if (p)
        mAllocator.deallocate(p, n * sizeof(T));
}

/// The capacity to grow to from currentCapacity: double, starting at 1.
// 0x83298820: VectorBase<Fesl::AssociationListImpl *,allocator> (and 62 others)
template <typename T, typename Allocator>
inline typename VectorBase<T, Allocator>::size_type VectorBase<T, Allocator>::GetNewCapacity(size_type currentCapacity)
{
    return (currentCapacity > 0) ? (2 * currentCapacity) : 1;
}

///////////////////////////////////////////////////////////////////////
// vector
///////////////////////////////////////////////////////////////////////

/// vector
///
/// Implements a dynamic array, like std::vector. Only at() checks its argument, by asserting (see
/// PLASMA_EASTL_ASSERT) rather than throwing.
///
template <typename T, typename Allocator = allocator>
class vector : public VectorBase<T, Allocator>
{
public:
    typedef VectorBase<T, Allocator>                base_type;
    typedef vector<T, Allocator>                    this_type;
    typedef T                                       value_type;
    typedef T *                                     pointer;
    typedef const T *                               const_pointer;
    typedef T &                                     reference;
    typedef const T &                               const_reference;
    typedef T *                                     iterator;   // a plain pointer: some algorithms are faster with them
    typedef const T *                               const_iterator;
    typedef plasma_eastl::reverse_iterator<iterator>       reverse_iterator;
    typedef plasma_eastl::reverse_iterator<const_iterator> const_reverse_iterator;
    typedef typename base_type::size_type           size_type;
    typedef typename base_type::difference_type     difference_type;
    typedef typename base_type::allocator_type      allocator_type;

    using base_type::mpBegin;
    using base_type::mpEnd;
    using base_type::mpCapacity;
    using base_type::mAllocator;
    using base_type::npos;
    using base_type::DoAllocate;
    using base_type::DoFree;
    using base_type::GetNewCapacity;

public:
    vector(const allocator_type &allocator = PLASMA_EASTL_VECTOR_DEFAULT_ALLOCATOR);
    explicit vector(size_type n, const allocator_type &allocator = PLASMA_EASTL_VECTOR_DEFAULT_ALLOCATOR);
    vector(size_type n, const value_type &value, const allocator_type &allocator = PLASMA_EASTL_VECTOR_DEFAULT_ALLOCATOR);
    vector(const this_type &x);

    ~vector();

    this_type &operator=(const this_type &x);
    void swap(this_type &x);

    void assign(size_type n, const value_type &value);

    template <typename InputIterator>
    void assign(InputIterator first, InputIterator last);

    iterator               begin();
    const_iterator         begin() const;
    iterator               end();
    const_iterator         end() const;
    reverse_iterator       rbegin();
    const_reverse_iterator rbegin() const;
    reverse_iterator       rend();
    const_reverse_iterator rend() const;

    bool      empty() const;
    size_type size() const;
    size_type capacity() const;
    void      resize(size_type n, const value_type &value);
    void      resize(size_type n);
    void      reserve(size_type n);
    void      set_capacity(size_type n = npos);   ///< Shrinks to fit the contents when n is npos or no more than size().

    pointer       data();
    const_pointer data() const;

    reference       operator[](size_type n);
    const_reference operator[](size_type n) const;
    reference       at(size_type n);
    const_reference at(size_type n) const;
    reference       front();
    const_reference front() const;
    reference       back();
    const_reference back() const;

    void push_back(const value_type &value);
    void push_back();       ///< Appends a default-constructed element.
    void pop_back();

    iterator insert(iterator position, const value_type &value);
    void     insert(iterator position, size_type n, const value_type &value);

    template <typename InputIterator>
    void insert(iterator position, InputIterator first, InputIterator last);

    iterator erase(iterator position);
    iterator erase(iterator first, iterator last);

    void clear();
    void reset();           ///< Forgets the contents and the memory without freeing (the memory must be someone else's).

    bool validate() const;
    int  validate_iterator(const_iterator i) const;

protected:
    template <typename ForwardIterator>
    pointer DoRealloc(size_type n, ForwardIterator first, ForwardIterator last);

    template <typename Integer>
    void DoAssign(Integer n, Integer value, true_type);

    template <typename InputIterator>
    void DoAssign(InputIterator first, InputIterator last, false_type);

    void DoAssignValues(size_type n, const value_type &value);

    template <typename InputIterator>
    void DoAssignFromIterator(InputIterator first, InputIterator last, std::input_iterator_tag);

    template <typename ForwardIterator>
    void DoAssignFromIterator(ForwardIterator first, ForwardIterator last, std::forward_iterator_tag);

    template <typename Integer>
    void DoInsert(iterator position, Integer n, Integer value, true_type);

    template <typename InputIterator>
    void DoInsert(iterator position, InputIterator first, InputIterator last, false_type);

    template <typename InputIterator>
    void DoInsertFromIterator(iterator position, InputIterator first, InputIterator last, std::input_iterator_tag);

    template <typename ForwardIterator>
    void DoInsertFromIterator(iterator position, ForwardIterator first, ForwardIterator last, std::forward_iterator_tag);

    void DoInsertValues(iterator position, size_type n, const value_type &value);
    void DoInsertValue(iterator position, const value_type &value);

    void DoDestroyValues(pointer first, pointer last);
};

///////////////////////////////////////////////////////////////////////
// vector: construction, destruction, assignment
///////////////////////////////////////////////////////////////////////

// 0x832953A8: vector<Fesl::AssociationListImpl *,allocator> (and 63 others)
template <typename T, typename Allocator>
inline vector<T, Allocator>::vector(const allocator_type &allocator)
    : base_type(allocator)
{
}

/// n value-initialized elements (0 for numbers and pointers).
template <typename T, typename Allocator>
inline vector<T, Allocator>::vector(size_type n, const allocator_type &allocator)
    : base_type(n, allocator)
{
    plasma_eastl::uninitialized_fill_n_ptr(mpBegin, n, value_type());
    mpEnd = mpBegin + n;
}

template <typename T, typename Allocator>
inline vector<T, Allocator>::vector(size_type n, const value_type &value, const allocator_type &allocator)
    : base_type(n, allocator)
{
    plasma_eastl::uninitialized_fill_n_ptr(mpBegin, n, value);
    mpEnd = mpBegin + n;
}

// 0x8335E510: vector<pair<unsigned int,unsigned int>,allocator>
template <typename T, typename Allocator>
inline vector<T, Allocator>::vector(const this_type &x)
    : base_type(x.size(), x.mAllocator)
{
    mpEnd = plasma_eastl::uninitialized_copy_ptr(x.mpBegin, x.mpEnd, mpBegin);
}

// 0x832953E8: vector<Fesl::AssociationListImpl *,allocator> (and 63 others)
template <typename T, typename Allocator>
inline vector<T, Allocator>::~vector()
{
    // The memory itself is freed by ~VectorBase.
    DoDestroyValues(mpBegin, mpEnd);
}

/// Copies x's elements, reallocating only when they do not fit the current capacity.
// 0x83345760: vector<Fesl::GameManagerPlayerImpl *,allocator> (and 4 others)
template <typename T, typename Allocator>
typename vector<T, Allocator>::this_type &vector<T, Allocator>::operator=(const this_type &x)
{
    if (&x != this)
    {
        const size_type n = x.size();

        if (n > (size_type)(mpCapacity - mpBegin))     // more than the capacity
        {
            pointer const pNewData = DoRealloc(n, x.mpBegin, x.mpEnd);
            DoDestroyValues(mpBegin, mpEnd);
            DoFree(mpBegin, (size_type)(mpCapacity - mpBegin));
            mpBegin    = pNewData;
            mpCapacity = mpBegin + n;
        }
        else if (n > (size_type)(mpEnd - mpBegin))     // more than the size: assign over the elements, construct the rest
        {
            plasma_eastl::copy(x.mpBegin, x.mpBegin + (mpEnd - mpBegin), mpBegin);
            plasma_eastl::uninitialized_copy_ptr(x.mpBegin + (mpEnd - mpBegin), x.mpEnd, mpEnd);
        }
        else                                            // no more than the size: assign, then destroy the rest
        {
            iterator const position = plasma_eastl::copy(x.mpBegin, x.mpEnd, mpBegin);
            DoDestroyValues(position, mpEnd);
        }
        mpEnd = mpBegin + n;
    }
    return *this;
}

/// Exchanges the contents; with allocators that are not interchangeable, the elements are
/// copied rather than the buffers swapped.
template <typename T, typename Allocator>
inline void vector<T, Allocator>::swap(this_type &x)
{
    if (mAllocator == x.mAllocator)     // the allocators stay where they are
    {
        plasma_eastl::swap(mpBegin, x.mpBegin);
        plasma_eastl::swap(mpEnd, x.mpEnd);
        plasma_eastl::swap(mpCapacity, x.mpCapacity);
    }
    else
    {
        const this_type temp(*this);    // not plasma_eastl::swap, which would call this function again
        *this = x;
        x     = temp;
    }
}

template <typename T, typename Allocator>
inline void vector<T, Allocator>::assign(size_type n, const value_type &value)
{
    DoAssignValues(n, value);
}

/// Replaces the contents with [first, last). Two integers are taken as (count, value), as
/// std::vector requires, hence the is_integral dispatch.
// 0x832F8150: vector<pair<basic_string<char,allocator>,basic_string<char,allocator> >,allocator>::assign<pair<basic_string<char,allocator>,basic_string<char,allocator> > const *>
template <typename T, typename Allocator>
template <typename InputIterator>
inline void vector<T, Allocator>::assign(InputIterator first, InputIterator last)
{
    DoAssign(first, last, is_integral<InputIterator>());
}

///////////////////////////////////////////////////////////////////////
// vector: iteration, size
///////////////////////////////////////////////////////////////////////

// 0x83295458: vector<Fesl::AssociationListImpl *,allocator> (and 55 others)
template <typename T, typename Allocator>
inline typename vector<T, Allocator>::iterator vector<T, Allocator>::begin()
{
    return mpBegin;
}

// 0x83295428: vector<Fesl::AssociationListImpl *,allocator> (and 36 others)
template <typename T, typename Allocator>
inline typename vector<T, Allocator>::const_iterator vector<T, Allocator>::begin() const
{
    return mpBegin;
}

// 0x832954B8: vector<Fesl::AssociationListImpl *,allocator> (and 55 others)
template <typename T, typename Allocator>
inline typename vector<T, Allocator>::iterator vector<T, Allocator>::end()
{
    return mpEnd;
}

// 0x83295488: vector<Fesl::AssociationListImpl *,allocator> (and 36 others)
template <typename T, typename Allocator>
inline typename vector<T, Allocator>::const_iterator vector<T, Allocator>::end() const
{
    return mpEnd;
}

// 0x83344C08: vector<Fesl::GameManagerQueuedPlayerImpl *,allocator> (and 1 other)
template <typename T, typename Allocator>
inline typename vector<T, Allocator>::reverse_iterator vector<T, Allocator>::rbegin()
{
    return reverse_iterator(mpEnd);
}

template <typename T, typename Allocator>
inline typename vector<T, Allocator>::const_reverse_iterator vector<T, Allocator>::rbegin() const
{
    return const_reverse_iterator(mpEnd);
}

// 0x83344C48: vector<Fesl::GameManagerQueuedPlayerImpl *,allocator>
template <typename T, typename Allocator>
inline typename vector<T, Allocator>::reverse_iterator vector<T, Allocator>::rend()
{
    return reverse_iterator(mpBegin);
}

template <typename T, typename Allocator>
inline typename vector<T, Allocator>::const_reverse_iterator vector<T, Allocator>::rend() const
{
    return const_reverse_iterator(mpBegin);
}

// 0x832D0480: vector<Fesl::GameBrowserPingSiteImpl *,allocator> (and 3 others)
template <typename T, typename Allocator>
inline bool vector<T, Allocator>::empty() const
{
    return (mpBegin == mpEnd);
}

// 0x832954E8: vector<Fesl::AssociationListImpl *,allocator> (and 33 others)
template <typename T, typename Allocator>
inline typename vector<T, Allocator>::size_type vector<T, Allocator>::size() const
{
    return (size_type)(mpEnd - mpBegin);
}

// 0x83295528: vector<Fesl::AssociationListImpl *,allocator> (and 8 others)
template <typename T, typename Allocator>
inline typename vector<T, Allocator>::size_type vector<T, Allocator>::capacity() const
{
    return (size_type)(mpCapacity - mpBegin);
}

// 0x833459E0: vector<Fesl::GameManagerPlayerImpl *,allocator>
template <typename T, typename Allocator>
inline void vector<T, Allocator>::resize(size_type n, const value_type &value)
{
    if (n > (size_type)(mpEnd - mpBegin))
        insert(mpEnd, n - ((size_type)(mpEnd - mpBegin)), value);
    else
        erase(mpBegin + n, mpEnd);
}

template <typename T, typename Allocator>
inline void vector<T, Allocator>::resize(size_type n)
{
    // resize(n) is resize(n, value_type()); value_type() is 0 for built-in types.
    if (n > (size_type)(mpEnd - mpBegin))
        DoInsertValues(mpEnd, n - ((size_type)(mpEnd - mpBegin)), value_type());
    else
        erase(mpBegin + n, mpEnd);
}

/// Makes room for n elements; never reduces the capacity (see set_capacity).
// 0x83295568: vector<Fesl::AssociationListImpl *,allocator> (and 23 others)
template <typename T, typename Allocator>
void vector<T, Allocator>::reserve(size_type n)
{
    if (n > (size_type)(mpCapacity - mpBegin))
    {
        pointer const pNewData = DoRealloc(n, mpBegin, mpEnd);
        DoDestroyValues(mpBegin, mpEnd);
        DoFree(mpBegin, (size_type)(mpCapacity - mpBegin));

        const ptrdiff_t nPrevSize = mpEnd - mpBegin;
        mpBegin    = pNewData;
        mpEnd      = pNewData + nPrevSize;
        mpCapacity = mpBegin + n;
    }
}

template <typename T, typename Allocator>
void vector<T, Allocator>::set_capacity(size_type n)
{
    if ((n == npos) || (n <= (size_type)(mpEnd - mpBegin)))    // reduce the capacity to the size (and the size to n)
    {
        if (n < (size_type)(mpEnd - mpBegin))
            resize(n);

        this_type temp(*this);  // an exactly sized copy; the old buffer goes with temp
        swap(temp);
    }
    else
    {
        pointer const pNewData = DoRealloc(n, mpBegin, mpEnd);
        DoDestroyValues(mpBegin, mpEnd);
        DoFree(mpBegin, (size_type)(mpCapacity - mpBegin));

        const ptrdiff_t nPrevSize = mpEnd - mpBegin;
        mpBegin    = pNewData;
        mpEnd      = pNewData + nPrevSize;
        mpCapacity = mpBegin + n;
    }
}

template <typename T, typename Allocator>
inline typename vector<T, Allocator>::pointer vector<T, Allocator>::data()
{
    return mpBegin;
}

template <typename T, typename Allocator>
inline typename vector<T, Allocator>::const_pointer vector<T, Allocator>::data() const
{
    return mpBegin;
}

///////////////////////////////////////////////////////////////////////
// vector: element access
///////////////////////////////////////////////////////////////////////

// 0x832ACB70: vector<Fesl::AccountCountryListItem *,allocator> (and 12 others)
template <typename T, typename Allocator>
inline typename vector<T, Allocator>::reference vector<T, Allocator>::operator[](size_type n)
{
    return *(mpBegin + n);
}

// 0x83295680: vector<Fesl::AssociationListImpl *,allocator> (and 8 others)
template <typename T, typename Allocator>
inline typename vector<T, Allocator>::const_reference vector<T, Allocator>::operator[](size_type n) const
{
    return *(mpBegin + n);
}

// 0x83344D48: vector<Fesl::GameManagerQueuedPlayerImpl *,allocator> (and 1 other)
template <typename T, typename Allocator>
inline typename vector<T, Allocator>::reference vector<T, Allocator>::at(size_type n)
{
    if (n >= (size_type)(mpEnd - mpBegin))
        PLASMA_EASTL_ASSERT(!"vector::at -- out of range");

    return *(mpBegin + n);
}

template <typename T, typename Allocator>
inline typename vector<T, Allocator>::const_reference vector<T, Allocator>::at(size_type n) const
{
    if (n >= (size_type)(mpEnd - mpBegin))
        PLASMA_EASTL_ASSERT(!"vector::at -- out of range");

    return *(mpBegin + n);
}

// 0x8334A2F8: vector<pair<unsigned int,Fesl::LANBroadcastManager::FragmentedPacket>,allocator>
template <typename T, typename Allocator>
inline typename vector<T, Allocator>::reference vector<T, Allocator>::front()
{
    return *mpBegin;
}

// 0x83344DC8: vector<Fesl::GameManagerQueuedPlayerImpl *,allocator>
template <typename T, typename Allocator>
inline typename vector<T, Allocator>::const_reference vector<T, Allocator>::front() const
{
    return *mpBegin;
}

// 0x8327CA30: vector<fixed_string<char,65,0>,fixed_vector_allocator<84,32,4,0,0> > (and 2 others)
template <typename T, typename Allocator>
inline typename vector<T, Allocator>::reference vector<T, Allocator>::back()
{
    return *(mpEnd - 1);
}

template <typename T, typename Allocator>
inline typename vector<T, Allocator>::const_reference vector<T, Allocator>::back() const
{
    return *(mpEnd - 1);
}

///////////////////////////////////////////////////////////////////////
// vector: push, pop, insert, erase
///////////////////////////////////////////////////////////////////////

// 0x832956C0: vector<Fesl::AssociationListImpl *,allocator> (and 33 others)
template <typename T, typename Allocator>
inline void vector<T, Allocator>::push_back(const value_type &value)
{
    if (mpEnd < mpCapacity)
        ::new(mpEnd++) value_type(value);
    else
        DoInsertValue(mpEnd, value);
}

// 0x8327E870: vector<Fesl::TransactionState,fixed_vector_allocator<52,32,4,0,1> > (and 2 others)
template <typename T, typename Allocator>
inline void vector<T, Allocator>::push_back()
{
    if (mpEnd < mpCapacity)
        ::new(mpEnd++) value_type();
    else
        DoInsertValue(mpEnd, value_type());     // a temporary, unfortunately
}

// 0x83344EC0: vector<Fesl::GameManagerQueuedPlayerImpl *,allocator> (and 1 other)
template <typename T, typename Allocator>
inline void vector<T, Allocator>::pop_back()
{
    --mpEnd;
    mpEnd->~value_type();
}

/// Inserts value before position; returns the new element's position (reallocation may have moved it).
// 0x832ACC78: vector<Fesl::AccountCountryListItem *,allocator> (and 26 others)
template <typename T, typename Allocator>
inline typename vector<T, Allocator>::iterator vector<T, Allocator>::insert(iterator position, const value_type &value)
{
    const ptrdiff_t n = position - mpBegin;     // kept as an index: DoInsertValue may reallocate

    if ((position != mpEnd) || (mpEnd == mpCapacity))
        DoInsertValue(position, value);
    else
        ::new(mpEnd++) value_type(value);

    return mpBegin + n;
}

// 0x8334F6A8: vector<Fesl::GameManagerPlayerImpl *,allocator>
template <typename T, typename Allocator>
inline void vector<T, Allocator>::insert(iterator position, size_type n, const value_type &value)
{
    DoInsertValues(position, n, value);
}

/// Inserts [first, last) before position; two integers are taken as (count, value), as in assign.
template <typename T, typename Allocator>
template <typename InputIterator>
inline void vector<T, Allocator>::insert(iterator position, InputIterator first, InputIterator last)
{
    DoInsert(position, first, last, is_integral<InputIterator>());
}

// 0x83295788: vector<Fesl::AssociationListImpl *,allocator> (and 22 others)
template <typename T, typename Allocator>
inline typename vector<T, Allocator>::iterator vector<T, Allocator>::erase(iterator position)
{
    if ((position + 1) < mpEnd)
        plasma_eastl::copy(position + 1, mpEnd, position);
    --mpEnd;
    mpEnd->~value_type();
    return position;
}

/// Erases [first, last), moving the elements after it down.
///
/// (The shipped code, for element types copied with memmove, used memcpy of last - first
/// elements from last when erasing the tail; that copies nothing that is still part of the
/// vector, so the plain copy below leaves the same contents.)
// 0x832D5B48: vector<Fesl::GameBrowserPingSiteImpl *,allocator> (and 31 others)
template <typename T, typename Allocator>
inline typename vector<T, Allocator>::iterator vector<T, Allocator>::erase(iterator first, iterator last)
{
    iterator const position = plasma_eastl::copy(last, mpEnd, first);
    DoDestroyValues(position, mpEnd);
    mpEnd -= (last - first);
    return first;
}

// 0x832D0728: vector<Fesl::GameBrowserPingSiteImpl *,allocator> (and 30 others)
template <typename T, typename Allocator>
inline void vector<T, Allocator>::clear()
{
    erase(mpBegin, mpEnd);
}

template <typename T, typename Allocator>
inline void vector<T, Allocator>::reset()
{
    // The memory is owned elsewhere (e.g. by an arena that is about to be reset), so nothing is
    // freed and no destructors run.
    mpBegin = mpEnd = mpCapacity = NULL;
}

/// Checks the internal invariants (for debugging).
template <typename T, typename Allocator>
inline bool vector<T, Allocator>::validate() const
{
    if (mpEnd < mpBegin)
        return false;
    if (mpCapacity < mpEnd)
        return false;
    return true;
}

/// How an iterator relates to the vector, for debugging (see iterator_status_flag).
template <typename T, typename Allocator>
inline int vector<T, Allocator>::validate_iterator(const_iterator i) const
{
    if (i >= mpBegin)
    {
        if (i < mpEnd)
            return (isf_valid | isf_current | isf_can_dereference);

        if (i <= mpEnd)
            return (isf_valid | isf_current);
    }

    return isf_none;
}

///////////////////////////////////////////////////////////////////////
// vector: protected helpers
///////////////////////////////////////////////////////////////////////

/// Allocates n elements and copy-constructs [first, last) into them.
// 0x832982F8: vector<Fesl::AssociationListImpl *,allocator>::DoRealloc<Fesl::AssociationListImpl * *> (and 26 others)
template <typename T, typename Allocator>
template <typename ForwardIterator>
inline typename vector<T, Allocator>::pointer vector<T, Allocator>::DoRealloc(size_type n, ForwardIterator first, ForwardIterator last)
{
    T *const p = DoAllocate(n);
    plasma_eastl::uninitialized_copy_ptr(first, last, p);
    return p;
}

template <typename T, typename Allocator>
template <typename Integer>
inline void vector<T, Allocator>::DoAssign(Integer n, Integer value, true_type)
{
    DoAssignValues(static_cast<size_type>(n), static_cast<value_type>(value));
}

// 0x832FDB60: vector<pair<basic_string<char,allocator>,basic_string<char,allocator> >,allocator>::DoAssign<pair<basic_string<char,allocator>,basic_string<char,allocator> > const *>
template <typename T, typename Allocator>
template <typename InputIterator>
inline void vector<T, Allocator>::DoAssign(InputIterator first, InputIterator last, false_type)
{
    typedef typename plasma_eastl::iterator_traits<InputIterator>::iterator_category IC;
    DoAssignFromIterator(first, last, IC());
}

/// Replaces the contents with n copies of value.
template <typename T, typename Allocator>
void vector<T, Allocator>::DoAssignValues(size_type n, const value_type &value)
{
    if (n > (size_type)(mpCapacity - mpBegin))     // more than the capacity: reallocate
    {
        this_type temp(n, value, mAllocator);
        swap(temp);
    }
    else if (n > (size_type)(mpEnd - mpBegin))     // more than the size: assign over the elements, construct the rest
    {
        plasma_eastl::fill(mpBegin, mpEnd, value);
        plasma_eastl::uninitialized_fill_n_ptr(mpEnd, n - (size_type)(mpEnd - mpBegin), value);
        mpEnd += n - (size_type)(mpEnd - mpBegin);
    }
    else                                            // no more than the size: assign, then erase the rest
    {
        plasma_eastl::fill_n(mpBegin, n, value);
        erase(mpBegin + n, mpEnd);
    }
}

template <typename T, typename Allocator>
template <typename InputIterator>
void vector<T, Allocator>::DoAssignFromIterator(InputIterator first, InputIterator last, std::input_iterator_tag)
{
    iterator position(mpBegin);

    while ((position != mpEnd) && (first != last))
    {
       *position = *first;
        ++first;
        ++position;
    }
    if (first == last)
        erase(position, mpEnd);
    else
        insert(mpEnd, first, last);
}

/// assign for forward (and stronger) iterators: the count is known, so at most one reallocation.
// 0x83300A80: vector<pair<basic_string<char,allocator>,basic_string<char,allocator> >,allocator>::DoAssignFromIterator<pair<basic_string<char,allocator>,basic_string<char,allocator> > const *>
template <typename T, typename Allocator>
template <typename ForwardIterator>
void vector<T, Allocator>::DoAssignFromIterator(ForwardIterator first, ForwardIterator last, std::forward_iterator_tag)
{
    const size_type n = (size_type)plasma_eastl::distance(first, last);

    if (n > (size_type)(mpCapacity - mpBegin))     // more than the capacity
    {
        pointer const pNewData = DoRealloc(n, first, last);
        DoDestroyValues(mpBegin, mpEnd);
        DoFree(mpBegin, (size_type)(mpCapacity - mpBegin));

        mpBegin    = pNewData;
        mpEnd      = mpBegin + n;
        mpCapacity = mpEnd;
    }
    else if (n <= (size_type)(mpEnd - mpBegin))    // no more than the size
    {
        pointer const pNewEnd = plasma_eastl::copy(first, last, mpBegin);
        DoDestroyValues(pNewEnd, mpEnd);
        mpEnd = pNewEnd;
    }
    else                                            // between the size and the capacity
    {
        // (This EASTL steps ahead with +, not advance(): the iterators must be random access.)
        ForwardIterator position = first + (mpEnd - mpBegin);
        plasma_eastl::copy(first, position, mpBegin);
        mpEnd = plasma_eastl::uninitialized_copy_ptr(position, last, mpEnd);
    }
}

template <typename T, typename Allocator>
template <typename Integer>
inline void vector<T, Allocator>::DoInsert(iterator position, Integer n, Integer value, true_type)
{
    DoInsertValues(position, static_cast<size_type>(n), static_cast<value_type>(value));
}

template <typename T, typename Allocator>
template <typename InputIterator>
inline void vector<T, Allocator>::DoInsert(iterator position, InputIterator first, InputIterator last, false_type)
{
    typedef typename plasma_eastl::iterator_traits<InputIterator>::iterator_category IC;
    DoInsertFromIterator(position, first, last, IC());
}

template <typename T, typename Allocator>
template <typename InputIterator>
inline void vector<T, Allocator>::DoInsertFromIterator(iterator position, InputIterator first, InputIterator last, std::input_iterator_tag)
{
    for (; first != last; ++first, ++position)
        position = insert(position, *first);
}

/// insert for forward (and stronger) iterators: the count is known, so at most one reallocation.
template <typename T, typename Allocator>
template <typename ForwardIterator>
void vector<T, Allocator>::DoInsertFromIterator(iterator position, ForwardIterator first, ForwardIterator last, std::forward_iterator_tag)
{
    if (first != last)
    {
        const size_type n = (size_type)plasma_eastl::distance(first, last);

        if (n <= (size_type)(mpCapacity - mpEnd))  // fits in the remaining capacity
        {
            const size_type nExtra = static_cast<size_type>(mpEnd - position);
            const pointer   pEnd   = mpEnd;

            if (n < nExtra)     // the new elements all land within the old ones
            {
                plasma_eastl::uninitialized_copy_ptr(mpEnd - n, mpEnd, mpEnd);
                mpEnd += n;
                plasma_eastl::copy_backward(position, pEnd - n, pEnd);     // copy_backward: the ranges overlap
                plasma_eastl::copy(first, last, position);
            }
            else
            {
                ForwardIterator iTemp = first;
                plasma_eastl::advance(iTemp, nExtra);
                plasma_eastl::uninitialized_copy_ptr(iTemp, last, mpEnd);
                mpEnd += n - nExtra;
                plasma_eastl::uninitialized_copy_ptr(position, pEnd, mpEnd);
                mpEnd += nExtra;
                plasma_eastl::copy_backward(first, iTemp, position + nExtra);
            }
        }
        else                                        // reallocate
        {
            const size_type nPrevSize = (size_type)(mpEnd - mpBegin);
            const size_type nGrowSize = GetNewCapacity(nPrevSize);
            const size_type nNewSize  = nGrowSize > (nPrevSize + n) ? nGrowSize : (nPrevSize + n);
            pointer const   pNewData  = DoAllocate(nNewSize);

            pointer pNewEnd = plasma_eastl::uninitialized_copy_ptr(mpBegin, position, pNewData);
            pNewEnd         = plasma_eastl::uninitialized_copy_ptr(first, last, pNewEnd);
            pNewEnd         = plasma_eastl::uninitialized_copy_ptr(position, mpEnd, pNewEnd);

            DoDestroyValues(mpBegin, mpEnd);
            DoFree(mpBegin, (size_type)(mpCapacity - mpBegin));

            mpBegin    = pNewData;
            mpEnd      = pNewEnd;
            mpCapacity = pNewData + nNewSize;
        }
    }
}

/// Inserts n copies of value before position.
// 0x83357068: vector<Fesl::GameManagerPlayerImpl *,allocator>
template <typename T, typename Allocator>
void vector<T, Allocator>::DoInsertValues(iterator position, size_type n, const value_type &value)
{
    if (n <= (size_type)(mpCapacity - mpEnd))      // fits in the remaining capacity
    {
        if (n > 0)
        {
            const value_type temp   = value;        // value may be one of the elements that move
            const size_type  nExtra = static_cast<size_type>(mpEnd - position);
            const pointer    pEnd   = mpEnd;

            if (n < nExtra)     // the new elements all land within the old ones
            {
                plasma_eastl::uninitialized_copy_ptr(mpEnd - n, mpEnd, mpEnd);
                mpEnd += n;
                plasma_eastl::copy_backward(position, pEnd - n, pEnd);     // copy_backward: the ranges overlap
                plasma_eastl::fill(position, position + n, temp);
            }
            else
            {
                plasma_eastl::uninitialized_fill_n_ptr(mpEnd, n - nExtra, temp);
                mpEnd += n - nExtra;
                plasma_eastl::uninitialized_copy_ptr(position, pEnd, mpEnd);
                mpEnd += nExtra;
                plasma_eastl::fill(position, pEnd, temp);
            }
        }
    }
    else                                            // reallocate
    {
        const size_type nPrevSize = (size_type)(mpEnd - mpBegin);
        const size_type nGrowSize = GetNewCapacity(nPrevSize);
        const size_type nNewSize  = nGrowSize > (nPrevSize + n) ? nGrowSize : (nPrevSize + n);
        pointer const   pNewData  = DoAllocate(nNewSize);

        pointer pNewEnd = plasma_eastl::uninitialized_copy_ptr(mpBegin, position, pNewData);
        plasma_eastl::uninitialized_fill_n_ptr(pNewEnd, n, value);
        pNewEnd = plasma_eastl::uninitialized_copy_ptr(position, mpEnd, pNewEnd + n);

        DoDestroyValues(mpBegin, mpEnd);
        DoFree(mpBegin, (size_type)(mpCapacity - mpBegin));

        mpBegin    = pNewData;
        mpEnd      = pNewEnd;
        mpCapacity = pNewData + nNewSize;
    }
}

/// Inserts value before position (push_back's slow path, and insert's when position != end()).
// 0x832971D8: vector<Fesl::AssociationListImpl *,allocator> (and 61 others)
template <typename T, typename Allocator>
void vector<T, Allocator>::DoInsertValue(iterator position, const value_type &value)
{
    if (mpEnd != mpCapacity)    // room for one more
    {
        // value may be one of the elements about to move up by one: follow it.
        const T *pValue = &value;
        if ((pValue >= position) && (pValue < mpEnd))
            ++pValue;

        ::new(mpEnd) value_type(*(mpEnd - 1));
        plasma_eastl::copy_backward(position, mpEnd - 1, mpEnd);   // copy_backward: the ranges overlap
       *position = *pValue;
        ++mpEnd;
    }
    else                        // full: reallocate
    {
        const size_type nPrevSize = (size_type)(mpEnd - mpBegin);
        const size_type nNewSize  = GetNewCapacity(nPrevSize);
        pointer const   pNewData  = DoAllocate(nNewSize);

        pointer pNewEnd = plasma_eastl::uninitialized_copy_ptr(mpBegin, position, pNewData);
        ::new(pNewEnd) value_type(value);
        pNewEnd = plasma_eastl::uninitialized_copy_ptr(position, mpEnd, ++pNewEnd);

        DoDestroyValues(mpBegin, mpEnd);
        DoFree(mpBegin, (size_type)(mpCapacity - mpBegin));

        mpBegin    = pNewData;
        mpEnd      = pNewEnd;
        mpCapacity = pNewData + nNewSize;
    }
}

// 0x83297188: vector<Fesl::AssociationListImpl *,allocator> (and 63 others)
template <typename T, typename Allocator>
inline void vector<T, Allocator>::DoDestroyValues(pointer first, pointer last)
{
    for (; first < last; ++first)   // nothing at all for types without a destructor
        first->~value_type();
}

///////////////////////////////////////////////////////////////////////
// Global operators
///////////////////////////////////////////////////////////////////////

template <typename T, typename Allocator>
inline bool operator==(const vector<T, Allocator> &a, const vector<T, Allocator> &b)
{
    return ((a.size() == b.size()) && equal(a.begin(), a.end(), b.begin()));
}

template <typename T, typename Allocator>
inline bool operator!=(const vector<T, Allocator> &a, const vector<T, Allocator> &b)
{
    return !(a == b);
}

template <typename T, typename Allocator>
inline bool operator<(const vector<T, Allocator> &a, const vector<T, Allocator> &b)
{
    return lexicographical_compare(a.begin(), a.end(), b.begin(), b.end());
}

template <typename T, typename Allocator>
inline bool operator>(const vector<T, Allocator> &a, const vector<T, Allocator> &b)
{
    return b < a;
}

template <typename T, typename Allocator>
inline bool operator<=(const vector<T, Allocator> &a, const vector<T, Allocator> &b)
{
    return !(b < a);
}

template <typename T, typename Allocator>
inline bool operator>=(const vector<T, Allocator> &a, const vector<T, Allocator> &b)
{
    return !(a < b);
}

template <typename T, typename Allocator>
inline void swap(vector<T, Allocator> &a, vector<T, Allocator> &b)
{
    a.swap(b);
}

} // namespace plasma_eastl

#endif // PLASMA_EASTL_VECTOR_H
