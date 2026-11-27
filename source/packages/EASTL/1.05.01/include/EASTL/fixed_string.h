// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EASTL fixed_string: a basic_string whose characters live in a buffer inside the object, so
/// that short strings never allocate. With overflow enabled a string that outgrows the buffer
/// moves to the overflow allocator; without, outgrowing it is an error.

#ifndef EASTL_FIXED_STRING_H
#define EASTL_FIXED_STRING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/internal/config.h"
#include "EASTL/string.h"
#include "EASTL/internal/fixed_pool.h"

#include <stdarg.h>

namespace eastl {

/// fixed_string
///
/// nodeCount is the number of characters the buffer holds, the terminating 0 included, so the
/// buffer fits nodeCount - 1 characters (kMaxSize).
///
template <typename T, int nodeCount, bool bEnableOverflow = true, typename Allocator = EASTLAllocatorType>
class fixed_string : public basic_string<T, fixed_vector_allocator<sizeof(T), nodeCount, basic_string<T>::kAlignment, basic_string<T>::kAlignmentOffset, bEnableOverflow, Allocator> >
{
public:
    typedef fixed_vector_allocator<sizeof(T), nodeCount, basic_string<T>::kAlignment, basic_string<T>::kAlignmentOffset, bEnableOverflow, Allocator> fixed_allocator_type;
    typedef basic_string<T, fixed_allocator_type>                                   base_type;
    typedef fixed_string<T, nodeCount, bEnableOverflow, Allocator>                  this_type;
    typedef typename base_type::size_type                                           size_type;
    typedef typename base_type::value_type                                          value_type;
    typedef typename base_type::CtorDoNotInitialize                                 CtorDoNotInitialize;
    typedef typename base_type::CtorSprintf                                         CtorSprintf;
    typedef aligned_buffer<nodeCount * sizeof(T), basic_string<T>::kAlignment>      aligned_buffer_type;

    static const size_type kMaxSize = nodeCount - 1;    ///< One element goes to the terminating 0.

    using base_type::mAllocator;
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
    fixed_string(const base_type &x, size_type position, size_type n = base_type::npos);
    fixed_string(const value_type *p, size_type n);
    fixed_string(const value_type *p);
    fixed_string(size_type n, const value_type &value);
    fixed_string(const this_type &x);
    fixed_string(const base_type &x);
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

// 0x829CC648: fixed_string<char,256,0,allocator>
template <typename T, int nodeCount, bool bEnableOverflow, typename Allocator>
inline fixed_string<T, nodeCount, bEnableOverflow, Allocator>::fixed_string()
    : base_type(fixed_allocator_type(mBuffer.buffer))
{
    mpBegin = mpEnd = mArray;
    mpCapacity = mpBegin + nodeCount;
   *mpBegin = 0;
}

template <typename T, int nodeCount, bool bEnableOverflow, typename Allocator>
inline fixed_string<T, nodeCount, bEnableOverflow, Allocator>::fixed_string(const base_type &x, size_type position, size_type n)
    : base_type(fixed_allocator_type(mBuffer.buffer))
{
    mpBegin = mpEnd = mArray;
    mpCapacity = mpBegin + nodeCount;
   *mpBegin = 0;
    append(x, position, n);
}

// 0x82A10D50: fixed_string<char,128,1,allocator>
template <typename T, int nodeCount, bool bEnableOverflow, typename Allocator>
inline fixed_string<T, nodeCount, bEnableOverflow, Allocator>::fixed_string(const value_type *p, size_type n)
    : base_type(fixed_allocator_type(mBuffer.buffer))
{
    mpBegin = mpEnd = mArray;
    mpCapacity = mpBegin + nodeCount;
   *mpBegin = 0;
    append(p, n);
}

// 0x829A6308: fixed_string<char,64,1,allocator>
template <typename T, int nodeCount, bool bEnableOverflow, typename Allocator>
inline fixed_string<T, nodeCount, bEnableOverflow, Allocator>::fixed_string(const value_type *p)
    : base_type(fixed_allocator_type(mBuffer.buffer))
{
    mpBegin = mpEnd = mArray;
    mpCapacity = mpBegin + nodeCount;
   *mpBegin = 0;
    append(p);
}

template <typename T, int nodeCount, bool bEnableOverflow, typename Allocator>
inline fixed_string<T, nodeCount, bEnableOverflow, Allocator>::fixed_string(size_type n, const value_type &value)
    : base_type(fixed_allocator_type(mBuffer.buffer))
{
    mpBegin = mpEnd = mArray;
    mpCapacity = mpBegin + nodeCount;
   *mpBegin = 0;
    append(n, value);
}

// 0x829A3EC8: fixed_string<char,64,1,allocator>
template <typename T, int nodeCount, bool bEnableOverflow, typename Allocator>
inline fixed_string<T, nodeCount, bEnableOverflow, Allocator>::fixed_string(const this_type &x)
    : base_type(fixed_allocator_type(mBuffer.buffer))
{
    mpBegin = mpEnd = mArray;
    mpCapacity = mpBegin + nodeCount;
   *mpBegin = 0;
    append(x);
}

template <typename T, int nodeCount, bool bEnableOverflow, typename Allocator>
inline fixed_string<T, nodeCount, bEnableOverflow, Allocator>::fixed_string(const base_type &x)
    : base_type(fixed_allocator_type(mBuffer.buffer))
{
    mpBegin = mpEnd = mArray;
    mpCapacity = mpBegin + nodeCount;
   *mpBegin = 0;
    append(x);
}

template <typename T, int nodeCount, bool bEnableOverflow, typename Allocator>
inline fixed_string<T, nodeCount, bEnableOverflow, Allocator>::fixed_string(const value_type *pBegin, const value_type *pEnd)
    : base_type(fixed_allocator_type(mBuffer.buffer))
{
    mpBegin = mpEnd = mArray;
    mpCapacity = mpBegin + nodeCount;
   *mpBegin = 0;
    append(pBegin, pEnd);
}

/// Room for n characters, left uninitialized (on the heap if they do not fit the buffer).
template <typename T, int nodeCount, bool bEnableOverflow, typename Allocator>
inline fixed_string<T, nodeCount, bEnableOverflow, Allocator>::fixed_string(CtorDoNotInitialize, size_type n)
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

template <typename T, int nodeCount, bool bEnableOverflow, typename Allocator>
inline fixed_string<T, nodeCount, bEnableOverflow, Allocator>::fixed_string(CtorSprintf, const value_type *pFormat, ...)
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

// 0x8299F728: fixed_string<char,64,1,allocator>
template <typename T, int nodeCount, bool bEnableOverflow, typename Allocator>
inline typename fixed_string<T, nodeCount, bEnableOverflow, Allocator>::this_type &
fixed_string<T, nodeCount, bEnableOverflow, Allocator>::operator=(const this_type &x)
{
    if (this != &x)
    {
        clear();
        append(x);
    }
    return *this;
}

// 0x82FF4B80: fixed_string<char,64,1,allocator>
template <typename T, int nodeCount, bool bEnableOverflow, typename Allocator>
inline typename fixed_string<T, nodeCount, bEnableOverflow, Allocator>::this_type &
fixed_string<T, nodeCount, bEnableOverflow, Allocator>::operator=(const base_type &x)
{
    if (static_cast<base_type *>(this) != &x)
    {
        clear();
        append(x);
    }
    return *this;
}

// 0x829D0378: fixed_string<char,256,0,allocator>
template <typename T, int nodeCount, bool bEnableOverflow, typename Allocator>
inline typename fixed_string<T, nodeCount, bEnableOverflow, Allocator>::this_type &
fixed_string<T, nodeCount, bEnableOverflow, Allocator>::operator=(const value_type *p)
{
    if (mpBegin != p)
    {
        clear();
        append(p);
    }
    return *this;
}

template <typename T, int nodeCount, bool bEnableOverflow, typename Allocator>
inline typename fixed_string<T, nodeCount, bEnableOverflow, Allocator>::this_type &
fixed_string<T, nodeCount, bEnableOverflow, Allocator>::operator=(const value_type c)
{
    clear();
    append((size_type)1, c);
    return *this;
}

/// Swaps by copying: the buffers are part of the objects (see fixed_swap).
template <typename T, int nodeCount, bool bEnableOverflow, typename Allocator>
inline void fixed_string<T, nodeCount, bEnableOverflow, Allocator>::swap(this_type &x)
{
    eastl::fixed_swap(*this, x);
}

/// Only reduces the size if n is smaller; the buffer itself cannot change.
template <typename T, int nodeCount, bool bEnableOverflow, typename Allocator>
inline void fixed_string<T, nodeCount, bEnableOverflow, Allocator>::set_capacity(size_type n)
{
    if (n < size())
        resize(n);
}

/// Back to an empty string in the buffer, without freeing anything.
template <typename T, int nodeCount, bool bEnableOverflow, typename Allocator>
inline void fixed_string<T, nodeCount, bEnableOverflow, Allocator>::reset()
{
    mpBegin = mpEnd = mArray;
    mpCapacity = mpBegin + nodeCount;
}

template <typename T, int nodeCount, bool bEnableOverflow, typename Allocator>
inline typename fixed_string<T, nodeCount, bEnableOverflow, Allocator>::size_type
fixed_string<T, nodeCount, bEnableOverflow, Allocator>::max_size() const
{
    return kMaxSize;
}

template <typename T, int nodeCount, bool bEnableOverflow, typename Allocator>
inline typename fixed_string<T, nodeCount, bEnableOverflow, Allocator>::this_type
fixed_string<T, nodeCount, bEnableOverflow, Allocator>::substr(size_type position, size_type n) const
{
    #if EASTL_ASSERT_ENABLED
        if (position > (size_type)(mpEnd - mpBegin))
            EASTL_ASSERT(!"fixed_string::substr -- invalid position");
    #endif

    return fixed_string(mpBegin + position, mpBegin + position + eastl::min_alt(n, (size_type)(mpEnd - mpBegin) - position));
}

template <typename T, int nodeCount, bool bEnableOverflow, typename Allocator>
inline typename fixed_string<T, nodeCount, bEnableOverflow, Allocator>::this_type
fixed_string<T, nodeCount, bEnableOverflow, Allocator>::left(size_type n) const
{
    const size_type nLength = size();
    if (n < nLength)
        return fixed_string(mpBegin, mpBegin + n);
    return *this;
}

template <typename T, int nodeCount, bool bEnableOverflow, typename Allocator>
inline typename fixed_string<T, nodeCount, bEnableOverflow, Allocator>::this_type
fixed_string<T, nodeCount, bEnableOverflow, Allocator>::right(size_type n) const
{
    const size_type nLength = size();
    if (n < nLength)
        return fixed_string(mpEnd - n, mpEnd);
    return *this;
}

} // namespace eastl

#endif // EASTL_FIXED_STRING_H
