// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EASTL vector: a dynamic array, as std::vector, built on VectorBase, which owns the memory.
///
/// The generated file had one explicit specialization per element type (4923 instantiations of
/// 55 members in the binary); this is the one generic definition they came from. Each member's
/// // 0xADDRESS comment names one instantiation of it.

#ifndef EASTL_VECTOR_H
#define EASTL_VECTOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/internal/config.h"
#include "EASTL/allocator.h"
#include "EASTL/type_traits.h"
#include "EASTL/iterator.h"
#include "EASTL/algorithm.h"
#include "EASTL/memory.h"

#include <stddef.h>
#include <new>

/// EASTL_VECTOR_DEFAULT_NAME: the name of a vector's allocator when it is given none.
#ifndef EASTL_VECTOR_DEFAULT_NAME
    #define EASTL_VECTOR_DEFAULT_NAME EASTL_DEFAULT_NAME_PREFIX " vector"  // "EASTL vector"
#endif

#ifndef EASTL_VECTOR_DEFAULT_ALLOCATOR
    #define EASTL_VECTOR_DEFAULT_ALLOCATOR allocator_type(EASTL_VECTOR_DEFAULT_NAME)
#endif

namespace eastl {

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

    static const size_type kAlignment;      // = EASTL_ALIGN_OF(T), defined after the class: T may still be incomplete here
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
template <typename T, typename Allocator> const typename VectorBase<T, Allocator>::size_type VectorBase<T, Allocator>::kAlignment = EASTL_ALIGN_OF(T);
// 0x829B5FD8: VectorBase<int,allocator> (and 325 more)
// 0x830E4F18: VectorBase<Attrib::TypeDesc const *,allocator>, 0x83A4FB10: VectorBase<int,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
inline VectorBase<T, Allocator>::VectorBase(const allocator_type &allocator)
    : mpBegin(NULL), mpEnd(NULL), mpCapacity(NULL), mAllocator(allocator)
{
}

// 0x82E03538: VectorBase<Sk8::BlendJob_t,allocator> (and 18 more)
template <typename T, typename Allocator>
inline VectorBase<T, Allocator>::VectorBase(size_type n, const allocator_type &allocator)
    : mAllocator(allocator)
{
    mpBegin    = DoAllocate(n);
    mpEnd      = mpBegin;
    mpCapacity = mpBegin + n;
}

// 0x829B6000: VectorBase<int,allocator> (and 326 more)
// 0x830E4F38: VectorBase<Attrib::TypeDesc const *,allocator>, 0x83A4FB38: VectorBase<int,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
inline VectorBase<T, Allocator>::~VectorBase()
{
    if (mpBegin)
        mAllocator.deallocate(mpBegin, (size_type)(mpCapacity - mpBegin) * sizeof(T));
}

// 0x82E4A918: VectorBase<pair<unsigned __int64,ROPA::Effect *>,allocator> (and 5 more)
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
// 0x829BCE58: VectorBase<int,allocator> (and 323 more; 0x82A105F8 shows the aligned path for Vector3)
// 0x830E6938: VectorBase<Attrib::TypeDesc const *,allocator>, 0x83A50840: VectorBase<int,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
inline T *VectorBase<T, Allocator>::DoAllocate(size_type n)
{
    #if EASTL_ASSERT_ENABLED
        if (n >= 0x80000000)
            EASTL_ASSERT(!"vector::DoAllocate -- improbably large request.");
    #endif

    return n ? (T *)allocate_memory(mAllocator, n * sizeof(T), kAlignment, kAlignmentOffset) : NULL;
}

// 0x829B6F78: VectorBase<int,allocator> (and 323 more)
// 0x830E4F50: VectorBase<Attrib::TypeDesc const *,allocator>, 0x83A4FC88: VectorBase<int,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
inline void VectorBase<T, Allocator>::DoFree(T *p, size_type n)
{
    if (p)
        mAllocator.deallocate(p, n * sizeof(T));
}

/// The capacity to grow to from currentCapacity: double, starting at 1.
// 0x829B6F98: VectorBase<int,allocator> (and 322 more)
// 0x830E5018: VectorBase<Attrib::TypeDesc const *,allocator>, 0x83A4FCA0: VectorBase<int,RealmcCore::allocator> (stripped libraries)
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
/// Implements a dynamic array, like std::vector. Range errors assert (see EASTL_ASSERT) rather
/// than throw.
///
template <typename T, typename Allocator = EASTLAllocatorType>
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
    typedef eastl::reverse_iterator<iterator>       reverse_iterator;
    typedef eastl::reverse_iterator<const_iterator> const_reverse_iterator;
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
    vector(const allocator_type &allocator = EASTL_VECTOR_DEFAULT_ALLOCATOR);
    explicit vector(size_type n, const allocator_type &allocator = EASTL_VECTOR_DEFAULT_ALLOCATOR);
    vector(size_type n, const value_type &value, const allocator_type &allocator = EASTL_VECTOR_DEFAULT_ALLOCATOR);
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

// 0x829BAEC8: vector<int,allocator> (and 325 more)
// 0x830E66A0: vector<Attrib::TypeDesc const *,allocator>, 0x83A50618: vector<int,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
inline vector<T, Allocator>::vector(const allocator_type &allocator)
    : base_type(allocator)
{
}

/// n value-initialized elements (0 for numbers and pointers).
// 0x83747A20: vector<unsigned __int64,allocator> (and 2 more)
template <typename T, typename Allocator>
inline vector<T, Allocator>::vector(size_type n, const allocator_type &allocator)
    : base_type(n, allocator)
{
    eastl::uninitialized_fill_n_ptr(mpBegin, n, value_type());
    mpEnd = mpBegin + n;
}

// 0x82BD70F0: vector<bool,xcore::eastl_allocator<26,0> >
template <typename T, typename Allocator>
inline vector<T, Allocator>::vector(size_type n, const value_type &value, const allocator_type &allocator)
    : base_type(n, allocator)
{
    eastl::uninitialized_fill_n_ptr(mpBegin, n, value);
    mpEnd = mpBegin + n;
}

// 0x82E37608: vector<Sk8::BlendJob_t,allocator> (and 15 more)
template <typename T, typename Allocator>
inline vector<T, Allocator>::vector(const this_type &x)
    : base_type(x.size(), x.mAllocator)
{
    mpEnd = eastl::uninitialized_copy_ptr(x.mpBegin, x.mpEnd, mpBegin);
}

// 0x829BAEF0: vector<int,allocator> (and 326 more)
// 0x830E66C0: vector<Attrib::TypeDesc const *,allocator>, 0x83A50640: vector<int,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
inline vector<T, Allocator>::~vector()
{
    // The memory itself is freed by ~VectorBase.
    DoDestroyValues(mpBegin, mpEnd);
}

/// Copies x's elements, reallocating only when they do not fit the current capacity.
// 0x829D2F28: vector<unsigned __int64,allocator> (and 14 more)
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
            eastl::copy(x.mpBegin, x.mpBegin + (mpEnd - mpBegin), mpBegin);
            eastl::uninitialized_copy_ptr(x.mpBegin + (mpEnd - mpBegin), x.mpEnd, mpEnd);
        }
        else                                            // no more than the size: assign, then destroy the rest
        {
            iterator const position = eastl::copy(x.mpBegin, x.mpEnd, mpBegin);
            DoDestroyValues(position, mpEnd);
        }
        mpEnd = mpBegin + n;
    }
    return *this;
}

/// Exchanges the contents; with allocators that are not interchangeable, the elements are
/// copied rather than the buffers swapped.
// 0x82BDBF58: vector<bool,xcore::eastl_allocator<26,0> > (and 2 more)
template <typename T, typename Allocator>
inline void vector<T, Allocator>::swap(this_type &x)
{
    if (mAllocator == x.mAllocator)     // the allocators stay where they are
    {
        eastl::swap(mpBegin, x.mpBegin);
        eastl::swap(mpEnd, x.mpEnd);
        eastl::swap(mpCapacity, x.mpCapacity);
    }
    else
    {
        const this_type temp(*this);    // not eastl::swap, which would call this function again
        *this = x;
        x     = temp;
    }
}

// 0x82BE0048: vector<bool,xcore::eastl_allocator<26,0> >
template <typename T, typename Allocator>
inline void vector<T, Allocator>::assign(size_type n, const value_type &value)
{
    DoAssignValues(n, value);
}

/// Replaces the contents with [first, last). Two integers are taken as (count, value), as
/// std::vector requires, hence the is_integral dispatch.
// 0x82B125D0: vector<float,fixed_vector_allocator<4,4,4,0,0,allocator> >::assign<float const *> (and 14 more)
template <typename T, typename Allocator>
template <typename InputIterator>
inline void vector<T, Allocator>::assign(InputIterator first, InputIterator last)
{
    DoAssign(first, last, is_integral<InputIterator>());
}

///////////////////////////////////////////////////////////////////////
// vector: iteration, size
///////////////////////////////////////////////////////////////////////

// 0x829B4DF8: vector<int,allocator> (and 216 more)
template <typename T, typename Allocator>
inline typename vector<T, Allocator>::iterator vector<T, Allocator>::begin()
{
    return mpBegin;
}

// 0x8383FAB8: vector<int,allocator> (and 48 more)
template <typename T, typename Allocator>
inline typename vector<T, Allocator>::const_iterator vector<T, Allocator>::begin() const
{
    return mpBegin;
}

// 0x829B4E08: vector<int,allocator> (and 204 more)
template <typename T, typename Allocator>
inline typename vector<T, Allocator>::iterator vector<T, Allocator>::end()
{
    return mpEnd;
}

// 0x8383FAC8: vector<int,allocator> (and 47 more)
template <typename T, typename Allocator>
inline typename vector<T, Allocator>::const_iterator vector<T, Allocator>::end() const
{
    return mpEnd;
}

// 0x82CD32C0: vector<Sk8::Net::Ptr<Sk8::Net::IPresenceHandle>,fixed_vector_allocator<...> > (and 1 more)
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

// 0x82CD32D0: vector<Sk8::Net::Ptr<Sk8::Net::IPresenceHandle>,fixed_vector_allocator<...> >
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

// 0x82883640: vector<assman::cAssetID,allocator> (and 61 more)
// 0x83A4F940: vector<int,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
inline bool vector<T, Allocator>::empty() const
{
    return (mpBegin == mpEnd);
}

// 0x829B4E18: vector<int,allocator> (and 215 more)
// 0x830E4ED8: vector<Attrib::TypeDesc const *,allocator> (stripped libraries)
template <typename T, typename Allocator>
inline typename vector<T, Allocator>::size_type vector<T, Allocator>::size() const
{
    return (size_type)(mpEnd - mpBegin);
}

// 0x83913A88: vector<xcore::ASyncLoadOp *,allocator> (and 17 more)
template <typename T, typename Allocator>
inline typename vector<T, Allocator>::size_type vector<T, Allocator>::capacity() const
{
    return (size_type)(mpCapacity - mpBegin);
}

// 0x8383E618: vector<rw::math::vpu::Vector3,allocator> (and 2 more)
template <typename T, typename Allocator>
inline void vector<T, Allocator>::resize(size_type n, const value_type &value)
{
    if (n > (size_type)(mpEnd - mpBegin))
        insert(mpEnd, n - ((size_type)(mpEnd - mpBegin)), value);
    else
        erase(mpBegin + n, mpEnd);
}

// 0x82E30AD8: vector<unsigned int,allocator> (and 26 more)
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
// 0x838F6FE8: vector<unsigned int,allocator> (and 46 more)
// 0x830E8E50: vector<Attrib::TypeDesc const *,allocator> (stripped libraries)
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

// 0x82E8E210: vector<int,allocator> (and 132 more)
// 0x830E49D0: vector<Attrib::TypeDesc const *,allocator> (stripped libraries)
template <typename T, typename Allocator>
inline typename vector<T, Allocator>::reference vector<T, Allocator>::operator[](size_type n)
{
    #if EASTL_ASSERT_ENABLED
        if (n >= (size_type)(mpEnd - mpBegin))
            EASTL_ASSERT(!"vector::operator[] -- out of range");
    #endif

    return *(mpBegin + n);
}

// 0x82D0E798: vector<bool,allocator> (and 33 more)
template <typename T, typename Allocator>
inline typename vector<T, Allocator>::const_reference vector<T, Allocator>::operator[](size_type n) const
{
    #if EASTL_ASSERT_ENABLED
        if (n >= (size_type)(mpEnd - mpBegin))
            EASTL_ASSERT(!"vector::operator[] -- out of range");
    #endif

    return *(mpBegin + n);
}

// 0x82C29688: vector<int,allocator> (and 17 more)
template <typename T, typename Allocator>
inline typename vector<T, Allocator>::reference vector<T, Allocator>::at(size_type n)
{
    #if EASTL_ASSERT_ENABLED
        if (n >= (size_type)(mpEnd - mpBegin))
            EASTL_ASSERT(!"vector::at -- out of range");
    #endif

    return *(mpBegin + n);
}

// 0x8373A2C8: vector<AppModuleFactory::ModuleData,allocator> (and 5 more)
template <typename T, typename Allocator>
inline typename vector<T, Allocator>::const_reference vector<T, Allocator>::at(size_type n) const
{
    #if EASTL_ASSERT_ENABLED
        if (n >= (size_type)(mpEnd - mpBegin))
            EASTL_ASSERT(!"vector::at -- out of range");
    #endif

    return *(mpBegin + n);
}

// 0x82A1BBC0: vector<void *,xcore::eastl_allocator<18,0> > (and 4 more)
template <typename T, typename Allocator>
inline typename vector<T, Allocator>::reference vector<T, Allocator>::front()
{
    #if EASTL_ASSERT_ENABLED
        if (mpEnd <= mpBegin)
            EASTL_ASSERT(!"vector::front -- empty vector");
    #endif

    return *mpBegin;
}

// 0x8296E570: vector<Sk8::Camera::GameCameraController *,fixed_vector_allocator<...> >
// 0x83A4F958: vector<int,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
inline typename vector<T, Allocator>::const_reference vector<T, Allocator>::front() const
{
    #if EASTL_ASSERT_ENABLED
        if (mpEnd <= mpBegin)
            EASTL_ASSERT(!"vector::front -- empty vector");
    #endif

    return *mpBegin;
}

// 0x82A1B6E0: vector<void const *,allocator> (and 45 more)
// 0x83A4F9F0: vector<int,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
inline typename vector<T, Allocator>::reference vector<T, Allocator>::back()
{
    #if EASTL_ASSERT_ENABLED
        if (mpEnd <= mpBegin)
            EASTL_ASSERT(!"vector::back -- empty vector");
    #endif

    return *(mpEnd - 1);
}

// 0x838F7FB0: vector<Sk8::sStateStack,allocator> (and 3 more)
// 0x83A4F9A0: vector<int,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
inline typename vector<T, Allocator>::const_reference vector<T, Allocator>::back() const
{
    #if EASTL_ASSERT_ENABLED
        if (mpEnd <= mpBegin)
            EASTL_ASSERT(!"vector::back -- empty vector");
    #endif

    return *(mpEnd - 1);
}

///////////////////////////////////////////////////////////////////////
// vector: push, pop, insert, erase
///////////////////////////////////////////////////////////////////////

// 0x829D6B90: vector<int,allocator> (and 293 more)
// 0x830E8ED8: vector<Attrib::TypeDesc const *,allocator>, 0x83A53EF0: vector<int,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
inline void vector<T, Allocator>::push_back(const value_type &value)
{
    if (mpEnd < mpCapacity)
        ::new(mpEnd++) value_type(value);
    else
        DoInsertValue(mpEnd, value);
}

template <typename T, typename Allocator>
inline void vector<T, Allocator>::push_back()
{
    if (mpEnd < mpCapacity)
        ::new(mpEnd++) value_type();
    else
        DoInsertValue(mpEnd, value_type());     // a temporary, unfortunately
}

// 0x82A1B740: vector<void const *,allocator> (and 37 more)
// 0x83A4FA40: vector<int,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
inline void vector<T, Allocator>::pop_back()
{
    #if EASTL_ASSERT_ENABLED
        if (mpEnd <= mpBegin)
            EASTL_ASSERT(!"vector::pop_back -- empty vector");
    #endif

    --mpEnd;
    mpEnd->~value_type();
}

/// Inserts value before position; returns the new element's position (reallocation may have moved it).
// 0x83747928: vector<UCOM::Object::_IPair,allocator> (and 10 more)
template <typename T, typename Allocator>
inline typename vector<T, Allocator>::iterator vector<T, Allocator>::insert(iterator position, const value_type &value)
{
    #if EASTL_ASSERT_ENABLED
        if ((position < mpBegin) || (position > mpEnd))
            EASTL_ASSERT(!"vector::insert -- invalid position");
    #endif

    const ptrdiff_t n = position - mpBegin;     // kept as an index: DoInsertValue may reallocate

    if ((mpEnd == mpCapacity) || (position != mpEnd))
        DoInsertValue(position, value);
    else
        ::new(mpEnd++) value_type(value);

    return mpBegin + n;
}

// 0x82E2D4B8: vector<unsigned int,allocator> (and 29 more)
template <typename T, typename Allocator>
inline void vector<T, Allocator>::insert(iterator position, size_type n, const value_type &value)
{
    DoInsertValues(position, n, value);
}

/// Inserts [first, last) before position; two integers are taken as (count, value), as in assign.
// 0x82F39E48: vector<Sk8::SORT_KEY_TYPE,xcore::eastl_allocator<37,0> >::insert<Sk8::SORT_KEY_TYPE const *> (and 1 more)
template <typename T, typename Allocator>
template <typename InputIterator>
inline void vector<T, Allocator>::insert(iterator position, InputIterator first, InputIterator last)
{
    DoInsert(position, first, last, is_integral<InputIterator>());
}

// 0x838F3BC8: vector<int,allocator> (and 63 more)
template <typename T, typename Allocator>
inline typename vector<T, Allocator>::iterator vector<T, Allocator>::erase(iterator position)
{
    #if EASTL_ASSERT_ENABLED
        if ((position < mpBegin) || (position >= mpEnd))
            EASTL_ASSERT(!"vector::erase -- invalid position");
    #endif

    if ((position + 1) < mpEnd)
        eastl::copy(position + 1, mpEnd, position);
    --mpEnd;
    mpEnd->~value_type();
    return position;
}

/// Erases [first, last), moving the elements after it down.
///
/// (The shipped code, for element types copied with memmove, used memcpy of last - first
/// elements from last when erasing the tail; that copies nothing that is still part of the
/// vector, so the plain copy below leaves the same contents.)
// 0x82E117C0: vector<unsigned int,allocator> (and 39 more)
template <typename T, typename Allocator>
inline typename vector<T, Allocator>::iterator vector<T, Allocator>::erase(iterator first, iterator last)
{
    #if EASTL_ASSERT_ENABLED
        if ((first < mpBegin) || (first > mpEnd) || (last < mpBegin) || (last > mpEnd) || (last < first))
            EASTL_ASSERT(!"vector::erase -- invalid position");
    #endif

    iterator const position = eastl::copy(last, mpEnd, first);
    DoDestroyValues(position, mpEnd);
    mpEnd -= (last - first);
    return first;
}

// 0x8383FAD8: vector<int,allocator> (and 172 more)
// 0x830E91F8: vector<Attrib::TypeDesc const *,allocator> (stripped libraries)
template <typename T, typename Allocator>
inline void vector<T, Allocator>::clear()
{
    DoDestroyValues(mpBegin, mpEnd);
    mpEnd = mpBegin;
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
// 0x82FA7918: vector<Sk8::Entity *,fixed_vector_allocator<4,7,4,0,0,allocator> >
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
// 0x838FFAC8: vector<unsigned int,allocator>::DoRealloc<unsigned int *> (and 74 more)
// 0x830E8E18: vector<Attrib::TypeDesc const *,allocator>::DoRealloc<Attrib::TypeDesc const * *> (stripped libraries)
template <typename T, typename Allocator>
template <typename ForwardIterator>
inline typename vector<T, Allocator>::pointer vector<T, Allocator>::DoRealloc(size_type n, ForwardIterator first, ForwardIterator last)
{
    T *const p = DoAllocate(n);
    eastl::uninitialized_copy_ptr(first, last, p);
    return p;
}

template <typename T, typename Allocator>
template <typename Integer>
inline void vector<T, Allocator>::DoAssign(Integer n, Integer value, true_type)
{
    DoAssignValues(static_cast<size_type>(n), static_cast<value_type>(value));
}

// 0x82B10260: vector<float,fixed_vector_allocator<4,4,4,0,0,allocator> >::DoAssign<float const *> (and 14 more)
template <typename T, typename Allocator>
template <typename InputIterator>
inline void vector<T, Allocator>::DoAssign(InputIterator first, InputIterator last, false_type)
{
    typedef typename eastl::iterator_traits<InputIterator>::iterator_category IC;
    DoAssignFromIterator(first, last, IC());
}

/// Replaces the contents with n copies of value.
// 0x82BDE808: vector<bool,xcore::eastl_allocator<26,0> >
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
        eastl::fill(mpBegin, mpEnd, value);
        eastl::uninitialized_fill_n_ptr(mpEnd, n - (size_type)(mpEnd - mpBegin), value);
        mpEnd += n - (size_type)(mpEnd - mpBegin);
    }
    else                                            // no more than the size: assign, then erase the rest
    {
        eastl::fill_n(mpBegin, n, value);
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
// 0x82B0DCD0: vector<float,fixed_vector_allocator<4,4,4,0,0,allocator> >::DoAssignFromIterator<float const *> (and 14 more)
template <typename T, typename Allocator>
template <typename ForwardIterator>
void vector<T, Allocator>::DoAssignFromIterator(ForwardIterator first, ForwardIterator last, std::forward_iterator_tag)
{
    const size_type n = (size_type)eastl::distance(first, last);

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
        pointer const pNewEnd = eastl::copy(first, last, mpBegin);
        DoDestroyValues(pNewEnd, mpEnd);
        mpEnd = pNewEnd;
    }
    else                                            // between the size and the capacity
    {
        ForwardIterator position = first;
        eastl::advance(position, mpEnd - mpBegin);
        eastl::copy(first, position, mpBegin);
        mpEnd = eastl::uninitialized_copy_ptr(position, last, mpEnd);
    }
}

template <typename T, typename Allocator>
template <typename Integer>
inline void vector<T, Allocator>::DoInsert(iterator position, Integer n, Integer value, true_type)
{
    DoInsertValues(position, static_cast<size_type>(n), static_cast<value_type>(value));
}

// 0x82F37AB0: vector<Sk8::SORT_KEY_TYPE,xcore::eastl_allocator<37,0> >::DoInsert<Sk8::SORT_KEY_TYPE const *> (and 1 more)
template <typename T, typename Allocator>
template <typename InputIterator>
inline void vector<T, Allocator>::DoInsert(iterator position, InputIterator first, InputIterator last, false_type)
{
    typedef typename eastl::iterator_traits<InputIterator>::iterator_category IC;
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
// 0x82F33550: vector<Sk8::SORT_KEY_TYPE,xcore::eastl_allocator<37,0> >::DoInsertFromIterator<Sk8::SORT_KEY_TYPE const *> (and 1 more)
template <typename T, typename Allocator>
template <typename ForwardIterator>
void vector<T, Allocator>::DoInsertFromIterator(iterator position, ForwardIterator first, ForwardIterator last, std::forward_iterator_tag)
{
    #if EASTL_ASSERT_ENABLED
        if ((position < mpBegin) || (position > mpEnd))
            EASTL_ASSERT(!"vector::insert -- invalid position");
    #endif

    if (first != last)
    {
        const size_type n = (size_type)eastl::distance(first, last);

        if (n <= (size_type)(mpCapacity - mpEnd))  // fits in the remaining capacity
        {
            const size_type nExtra = static_cast<size_type>(mpEnd - position);
            const pointer   pEnd   = mpEnd;

            if (n < nExtra)     // the new elements all land within the old ones
            {
                eastl::uninitialized_copy_ptr(mpEnd - n, mpEnd, mpEnd);
                mpEnd += n;
                eastl::copy_backward(position, pEnd - n, pEnd);     // copy_backward: the ranges overlap
                eastl::copy(first, last, position);
            }
            else
            {
                ForwardIterator iTemp = first;
                eastl::advance(iTemp, nExtra);
                eastl::uninitialized_copy_ptr(iTemp, last, mpEnd);
                mpEnd += n - nExtra;
                eastl::uninitialized_copy_ptr(position, pEnd, mpEnd);
                mpEnd += nExtra;
                eastl::copy_backward(first, iTemp, position + nExtra);
            }
        }
        else                                        // reallocate
        {
            const size_type nPrevSize = (size_type)(mpEnd - mpBegin);
            const size_type nGrowSize = GetNewCapacity(nPrevSize);
            const size_type nNewSize  = nGrowSize > (nPrevSize + n) ? nGrowSize : (nPrevSize + n);
            pointer const   pNewData  = DoAllocate(nNewSize);

            pointer pNewEnd = eastl::uninitialized_copy_ptr(mpBegin, position, pNewData);
            pNewEnd         = eastl::uninitialized_copy_ptr(first, last, pNewEnd);
            pNewEnd         = eastl::uninitialized_copy_ptr(position, mpEnd, pNewEnd);

            DoDestroyValues(mpBegin, mpEnd);
            DoFree(mpBegin, (size_type)(mpCapacity - mpBegin));

            mpBegin    = pNewData;
            mpEnd      = pNewEnd;
            mpCapacity = pNewData + nNewSize;
        }
    }
}

/// Inserts n copies of value before position.
// 0x82E18DB8: vector<unsigned int,allocator> (and 29 more)
template <typename T, typename Allocator>
void vector<T, Allocator>::DoInsertValues(iterator position, size_type n, const value_type &value)
{
    #if EASTL_ASSERT_ENABLED
        if ((position < mpBegin) || (position > mpEnd))
            EASTL_ASSERT(!"vector::insert -- invalid position");
    #endif

    if (n <= (size_type)(mpCapacity - mpEnd))      // fits in the remaining capacity
    {
        if (n > 0)
        {
            const value_type temp   = value;        // value may be one of the elements that move
            const size_type  nExtra = static_cast<size_type>(mpEnd - position);
            const pointer    pEnd   = mpEnd;

            if (n < nExtra)     // the new elements all land within the old ones
            {
                eastl::uninitialized_copy_ptr(mpEnd - n, mpEnd, mpEnd);
                mpEnd += n;
                eastl::copy_backward(position, pEnd - n, pEnd);     // copy_backward: the ranges overlap
                eastl::fill(position, position + n, temp);
            }
            else
            {
                eastl::uninitialized_fill_n_ptr(mpEnd, n - nExtra, temp);
                mpEnd += n - nExtra;
                eastl::uninitialized_copy_ptr(position, pEnd, mpEnd);
                mpEnd += nExtra;
                eastl::fill(position, pEnd, temp);
            }
        }
    }
    else                                            // reallocate
    {
        const size_type nPrevSize = (size_type)(mpEnd - mpBegin);
        const size_type nGrowSize = GetNewCapacity(nPrevSize);
        const size_type nNewSize  = nGrowSize > (nPrevSize + n) ? nGrowSize : (nPrevSize + n);
        pointer const   pNewData  = DoAllocate(nNewSize);

        eastl::uninitialized_copy_ptr(mpBegin, position, pNewData);
        eastl::uninitialized_fill_n_ptr(pNewData + (position - mpBegin), n, value);
        pointer pNewEnd = eastl::uninitialized_copy_ptr(position, mpEnd, pNewData + n + (position - mpBegin));

        DoDestroyValues(mpBegin, mpEnd);
        DoFree(mpBegin, (size_type)(mpCapacity - mpBegin));

        mpBegin    = pNewData;
        mpEnd      = pNewEnd;
        mpCapacity = pNewData + nNewSize;
    }
}

/// Inserts value before position (push_back's slow path, and insert's when position != end()).
// 0x829D30F0: vector<int,allocator> (and 302 more)
// 0x830E8CB8: vector<Attrib::TypeDesc const *,allocator>, 0x83A53C78: vector<int,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
void vector<T, Allocator>::DoInsertValue(iterator position, const value_type &value)
{
    #if EASTL_ASSERT_ENABLED
        if ((position < mpBegin) || (position > mpEnd))
            EASTL_ASSERT(!"vector::insert -- invalid position");
    #endif

    if (mpEnd != mpCapacity)    // room for one more
    {
        // value may be one of the elements about to move up by one: follow it.
        const T *pValue = &value;
        if ((pValue >= position) && (pValue < mpEnd))
            ++pValue;

        ::new(mpEnd) value_type(*(mpEnd - 1));
        eastl::copy_backward(position, mpEnd - 1, mpEnd);   // copy_backward: the ranges overlap
       *position = *pValue;
        ++mpEnd;
    }
    else                        // full: reallocate
    {
        const size_type nPrevSize = (size_type)(mpEnd - mpBegin);
        const size_type nNewSize  = GetNewCapacity(nPrevSize);
        pointer const   pNewData  = DoAllocate(nNewSize);

        pointer pNewEnd = eastl::uninitialized_copy_ptr(mpBegin, position, pNewData);
        ::new(pNewEnd) value_type(value);
        pNewEnd = eastl::uninitialized_copy_ptr(position, mpEnd, ++pNewEnd);

        DoDestroyValues(mpBegin, mpEnd);
        DoFree(mpBegin, (size_type)(mpCapacity - mpBegin));

        mpBegin    = pNewData;
        mpEnd      = pNewEnd;
        mpCapacity = pNewData + nNewSize;
    }
}

// 0x829B6068: vector<int,allocator> (and 326 more)
// 0x830E4F10: vector<Attrib::TypeDesc const *,allocator>, 0x83A4FAF0: vector<int,RealmcCore::allocator> (stripped libraries)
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

// 0x82A33A80: swap<Sk8::Debug::PathTracer::Snapshot,allocator> (and 1 more)
template <typename T, typename Allocator>
inline void swap(vector<T, Allocator> &a, vector<T, Allocator> &b)
{
    a.swap(b);
}

} // namespace eastl

#endif // EASTL_VECTOR_H
