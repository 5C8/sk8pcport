// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PlasmaSDK's EASTL (namespace plasma_eastl): fixed_string, a basic_string whose characters live
/// in a buffer inside the object, so that short strings never allocate. With overflow enabled a
/// string that outgrows the buffer moves to the overflow allocator; without, outgrowing it is an
/// error.
///
/// The generated file had one explicit specialization per instantiation (fixed_string<char, n,
/// overflow> for 32, 64, 128, 256, 512 and 4096 with overflow, 65 without); this is the generic
/// template they came from. As in the game's EASTL 1.05 fixed_string, but this older EASTL has no
/// Allocator parameter (fixed_vector_allocator always overflows to plasma_eastl::allocator) and
/// no fixed_swap. The destructor is compiler-generated (PDB attr 0x103), so none is declared.

#ifndef PLASMA_EASTL_FIXED_STRING_H
#define PLASMA_EASTL_FIXED_STRING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eastl/internal/config.h"
#include "eastl/string.h"
#include "eastl/internal/fixed_pool.h"

#include <stdarg.h>

namespace plasma_eastl {

/// fixed_string
///
/// nodeCount is the number of characters the buffer holds, the terminating 0 included, so the
/// buffer fits nodeCount - 1 characters (kMaxSize).
///
template <typename T, int nodeCount, bool bEnableOverflow = true>
class fixed_string : public basic_string<T, fixed_vector_allocator<sizeof(T), nodeCount, basic_string<T>::kAlignment, basic_string<T>::kAlignmentOffset, bEnableOverflow> >
{
public:
    typedef fixed_vector_allocator<sizeof(T), nodeCount, basic_string<T>::kAlignment, basic_string<T>::kAlignmentOffset, bEnableOverflow> fixed_allocator_type;
    typedef basic_string<T, fixed_allocator_type>                                   base_type;
    typedef fixed_string<T, nodeCount, bEnableOverflow>                             this_type;
    typedef typename base_type::size_type                                           size_type;
    typedef typename base_type::value_type                                          value_type;
    typedef typename base_type::CtorDoNotInitialize                                 CtorDoNotInitialize;
    typedef typename base_type::CtorSprintf                                         CtorSprintf;
    typedef aligned_buffer<nodeCount * sizeof(T), basic_string<T>::kAlignment>      aligned_buffer_type;

    static const size_type kMaxSize = nodeCount - 1;    ///< One element goes to the terminating 0.

    using base_type::npos;
    using base_type::mpBegin;
    using base_type::mpEnd;
    using base_type::mpCapacity;
    using base_type::append;
    using base_type::resize;
    using base_type::clear;
    using base_type::size;
    using base_type::sprintf_va_list;

protected:
    union   // the buffer, seen as characters or as aligned storage
    {
        value_type          mArray[1];
        aligned_buffer_type mBuffer;
    };

public:
    fixed_string();
    fixed_string(const this_type &x);
    fixed_string(const base_type &x);
    fixed_string(const base_type &x, size_type position, size_type n = base_type::npos);
    fixed_string(const value_type *p, size_type n);
    fixed_string(const value_type *p);
    fixed_string(size_type n, const value_type &value);
    fixed_string(const value_type *pBegin, const value_type *pEnd);
    fixed_string(CtorDoNotInitialize, size_type n);
    fixed_string(CtorSprintf, const value_type *pFormat, ...);

    this_type &operator=(const this_type &x);
    this_type &operator=(const base_type &x);
    this_type &operator=(const value_type *p);
    this_type &operator=(const value_type c);

    void swap(this_type &x);

    void      set_capacity(size_type n);
    void      reset();
    size_type max_size() const;

    // basic_string's versions would build their result with a default (non-fixed) allocator,
    // which fails when overflow is disabled.
    this_type substr(size_type position, size_type n) const;
    this_type left(size_type n) const;
    this_type right(size_type n) const;
};

// Every constructor starts the same way: the base string is made with an allocator on the
// internal buffer, then pointed at that buffer as an empty string.

// 0x83279B98: fixed_string<char,256,1> (and 4 more)
template <typename T, int nodeCount, bool bEnableOverflow>
inline fixed_string<T, nodeCount, bEnableOverflow>::fixed_string()
    : base_type(fixed_allocator_type(mBuffer.buffer))
{
    mpBegin = mpEnd = mArray;
    mpCapacity = mpBegin + nodeCount;
   *mpBegin = 0;
}

// 0x832800C0: fixed_string<char,65,0> (and 4 more)
template <typename T, int nodeCount, bool bEnableOverflow>
inline fixed_string<T, nodeCount, bEnableOverflow>::fixed_string(const this_type &x)
    : base_type(fixed_allocator_type(mBuffer.buffer))
{
    mpBegin = mpEnd = mArray;
    mpCapacity = mpBegin + nodeCount;
   *mpBegin = 0;
    append(x);
}

template <typename T, int nodeCount, bool bEnableOverflow>
inline fixed_string<T, nodeCount, bEnableOverflow>::fixed_string(const base_type &x)
    : base_type(fixed_allocator_type(mBuffer.buffer))
{
    mpBegin = mpEnd = mArray;
    mpCapacity = mpBegin + nodeCount;
   *mpBegin = 0;
    append(x);
}

template <typename T, int nodeCount, bool bEnableOverflow>
inline fixed_string<T, nodeCount, bEnableOverflow>::fixed_string(const base_type &x, size_type position, size_type n)
    : base_type(fixed_allocator_type(mBuffer.buffer))
{
    mpBegin = mpEnd = mArray;
    mpCapacity = mpBegin + nodeCount;
   *mpBegin = 0;
    append(x, position, n);
}

template <typename T, int nodeCount, bool bEnableOverflow>
inline fixed_string<T, nodeCount, bEnableOverflow>::fixed_string(const value_type *p, size_type n)
    : base_type(fixed_allocator_type(mBuffer.buffer))
{
    mpBegin = mpEnd = mArray;
    mpCapacity = mpBegin + nodeCount;
   *mpBegin = 0;
    append(p, n);
}

// 0x832788B0: fixed_string<char,65,0> (and 5 more)
template <typename T, int nodeCount, bool bEnableOverflow>
inline fixed_string<T, nodeCount, bEnableOverflow>::fixed_string(const value_type *p)
    : base_type(fixed_allocator_type(mBuffer.buffer))
{
    mpBegin = mpEnd = mArray;
    mpCapacity = mpBegin + nodeCount;
   *mpBegin = 0;
    append(p);
}

template <typename T, int nodeCount, bool bEnableOverflow>
inline fixed_string<T, nodeCount, bEnableOverflow>::fixed_string(size_type n, const value_type &value)
    : base_type(fixed_allocator_type(mBuffer.buffer))
{
    mpBegin = mpEnd = mArray;
    mpCapacity = mpBegin + nodeCount;
   *mpBegin = 0;
    append(n, value);
}

template <typename T, int nodeCount, bool bEnableOverflow>
inline fixed_string<T, nodeCount, bEnableOverflow>::fixed_string(const value_type *pBegin, const value_type *pEnd)
    : base_type(fixed_allocator_type(mBuffer.buffer))
{
    mpBegin = mpEnd = mArray;
    mpCapacity = mpBegin + nodeCount;
   *mpBegin = 0;
    append(pBegin, pEnd);
}

/// Room for n characters, left uninitialized (on the heap if they do not fit the buffer).
template <typename T, int nodeCount, bool bEnableOverflow>
inline fixed_string<T, nodeCount, bEnableOverflow>::fixed_string(CtorDoNotInitialize, size_type n)
    : base_type(fixed_allocator_type(mBuffer.buffer))
{
    mpBegin = mArray;
    mpCapacity = mpBegin + nodeCount;

    if ((mpBegin + n) < mpCapacity)
    {
        mpEnd = mpBegin + n;
       *mpEnd = 0;
    }
    else
    {
        mpEnd = mArray;
       *mpEnd = 0;
        resize(n);
    }
}

template <typename T, int nodeCount, bool bEnableOverflow>
inline fixed_string<T, nodeCount, bEnableOverflow>::fixed_string(CtorSprintf, const value_type *pFormat, ...)
    : base_type(fixed_allocator_type(mBuffer.buffer))
{
    mpBegin = mpEnd = mArray;
    mpCapacity = mpBegin + nodeCount;
   *mpBegin = 0;

    va_list arguments;
    va_start(arguments, pFormat);
    sprintf_va_list(pFormat, arguments);
    va_end(arguments);
}

// 0x83285360: fixed_string<char,65,0> (and 4 more)
template <typename T, int nodeCount, bool bEnableOverflow>
inline typename fixed_string<T, nodeCount, bEnableOverflow>::this_type &
fixed_string<T, nodeCount, bEnableOverflow>::operator=(const this_type &x)
{
    if (this != &x)
    {
        clear();
        append(x);
    }
    return *this;
}

template <typename T, int nodeCount, bool bEnableOverflow>
inline typename fixed_string<T, nodeCount, bEnableOverflow>::this_type &
fixed_string<T, nodeCount, bEnableOverflow>::operator=(const base_type &x)
{
    if (static_cast<base_type *>(this) != &x)
    {
        clear();
        append(x);
    }
    return *this;
}

// 0x8327AB30: fixed_string<char,64,1> (and 3 more)
template <typename T, int nodeCount, bool bEnableOverflow>
inline typename fixed_string<T, nodeCount, bEnableOverflow>::this_type &
fixed_string<T, nodeCount, bEnableOverflow>::operator=(const value_type *p)
{
    if (mpBegin != p)
    {
        clear();
        append(p);
    }
    return *this;
}

template <typename T, int nodeCount, bool bEnableOverflow>
inline typename fixed_string<T, nodeCount, bEnableOverflow>::this_type &
fixed_string<T, nodeCount, bEnableOverflow>::operator=(const value_type c)
{
    clear();
    append((size_type)1, c);
    return *this;
}

/// Swaps by copying: each buffer is part of its object.
template <typename T, int nodeCount, bool bEnableOverflow>
inline void fixed_string<T, nodeCount, bEnableOverflow>::swap(this_type &x)
{
    const this_type temp(*this);
    *this = x;
    x = temp;
}

/// Only reduces the size if n is smaller; the buffer itself cannot change.
template <typename T, int nodeCount, bool bEnableOverflow>
inline void fixed_string<T, nodeCount, bEnableOverflow>::set_capacity(size_type n)
{
    if (n < size())
        resize(n);
}

/// Back to an empty string in the buffer, without freeing anything.
template <typename T, int nodeCount, bool bEnableOverflow>
inline void fixed_string<T, nodeCount, bEnableOverflow>::reset()
{
    mpBegin = mpEnd = mArray;
    mpCapacity = mpBegin + nodeCount;
}

template <typename T, int nodeCount, bool bEnableOverflow>
inline typename fixed_string<T, nodeCount, bEnableOverflow>::size_type
fixed_string<T, nodeCount, bEnableOverflow>::max_size() const
{
    return kMaxSize;
}

template <typename T, int nodeCount, bool bEnableOverflow>
inline typename fixed_string<T, nodeCount, bEnableOverflow>::this_type
fixed_string<T, nodeCount, bEnableOverflow>::substr(size_type position, size_type n) const
{
    return fixed_string(mpBegin + position, mpBegin + position + plasma_eastl::min_alt(n, (size_type)(mpEnd - mpBegin) - position));
}

template <typename T, int nodeCount, bool bEnableOverflow>
inline typename fixed_string<T, nodeCount, bEnableOverflow>::this_type
fixed_string<T, nodeCount, bEnableOverflow>::left(size_type n) const
{
    const size_type nLength = size();
    if (n < nLength)
        return fixed_string(mpBegin, mpBegin + n);
    return *this;
}

template <typename T, int nodeCount, bool bEnableOverflow>
inline typename fixed_string<T, nodeCount, bEnableOverflow>::this_type
fixed_string<T, nodeCount, bEnableOverflow>::right(size_type n) const
{
    const size_type nLength = size();
    if (n < nLength)
        return fixed_string(mpEnd - n, mpEnd);
    return *this;
}

} // namespace plasma_eastl

#endif // PLASMA_EASTL_FIXED_STRING_H
