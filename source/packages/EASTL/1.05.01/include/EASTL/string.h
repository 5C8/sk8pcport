// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EASTL basic_string: a string with the std::basic_string interface plus a few extensions
/// (sprintf, make_lower, trim, left/right, comparei). The characters are stored contiguously and
/// always 0-terminated; mpCapacity counts the terminator, so an empty string can share the
/// static gEmptyString instead of allocating (mpCapacity == mpBegin + 1 marks that case).

#ifndef EASTL_STRING_H
#define EASTL_STRING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/internal/config.h"
#include "EASTL/allocator.h"
#include "EASTL/algorithm.h"
#include "EASTL/functional.h"
#include "EASTL/iterator.h"

#include <ctype.h>
#include <stdarg.h>
#include <stddef.h>
#include <string.h>
#include <wctype.h>

///////////////////////////////////////////////////////////////////////
// Configuration
///////////////////////////////////////////////////////////////////////

/// EASTL_STRING_INITIAL_CAPACITY: the capacity a string first grows to.
#ifndef EASTL_STRING_INITIAL_CAPACITY
    #define EASTL_STRING_INITIAL_CAPACITY 8
#endif

/// EASTL_BASIC_STRING_DEFAULT_NAME: the name of a string's allocator when it is given none.
#ifndef EASTL_BASIC_STRING_DEFAULT_NAME
    #define EASTL_BASIC_STRING_DEFAULT_NAME EASTL_DEFAULT_NAME_PREFIX " basic_string"   // "EASTL basic_string"
#endif

#ifndef EASTL_BASIC_STRING_DEFAULT_ALLOCATOR
    #define EASTL_BASIC_STRING_DEFAULT_ALLOCATOR allocator_type(EASTL_BASIC_STRING_DEFAULT_NAME)
#endif

/// The application provides the formatting functions (here scaffold's string.cpp does).
int Vsnprintf8(char *pDestination, size_t n, const char *pFormat, va_list arguments);
int Vsnprintf16(wchar_t *pDestination, size_t n, const wchar_t *pFormat, va_list arguments);

namespace eastl {

/// The shared buffer of every empty string: always 0, so that an empty string's c_str() is "".
extern unsigned int gEmptyString;

inline const char *GetEmptyString(char)       { return (const char *)&gEmptyString; }
inline const wchar_t *GetEmptyString(wchar_t) { return (const wchar_t *)&gEmptyString; }

///////////////////////////////////////////////////////////////////////
// Character helpers, overloaded for char and wchar_t
///////////////////////////////////////////////////////////////////////

// 0x829B2820
inline int Vsnprintf(char *pDestination, size_t n, const char *pFormat, va_list arguments)
    { return Vsnprintf8(pDestination, n, pFormat, arguments); }

inline int Vsnprintf(wchar_t *pDestination, size_t n, const wchar_t *pFormat, va_list arguments)
    { return Vsnprintf16(pDestination, n, pFormat, arguments); }

// 0x83844700
inline char CharToLower(char c)
    { return (char)tolower((unsigned char)c); }

inline wchar_t CharToLower(wchar_t c)
    { return (wchar_t)towlower(c); }

// 0x83844798
inline char CharToUpper(char c)
    { return (char)toupper((unsigned char)c); }

inline wchar_t CharToUpper(wchar_t c)
    { return (wchar_t)towupper(c); }

/// Compares n characters as unsigned values: < 0, 0 or > 0 as p1 orders before, with or after p2.
// 0x829C3018
inline int Compare(const char *p1, const char *p2, size_t n)
{
    for (; n > 0; ++p1, ++p2, --n)
    {
        if (*p1 != *p2)
            return (int)(unsigned char)*p1 - (int)(unsigned char)*p2;
    }
    return 0;
}

inline int Compare(const wchar_t *p1, const wchar_t *p2, size_t n)
{
    for (; n > 0; ++p1, ++p2, --n)
    {
        if (*p1 != *p2)
            return (int)*p1 - (int)*p2;
    }
    return 0;
}

/// The first of the n characters at p that equals c, or NULL.
// 0x8384D728
inline const char *Find(const char *p, char c, size_t n)
    { return (const char *)memchr(p, c, n); }

inline const wchar_t *Find(const wchar_t *p, wchar_t c, size_t n)
{
    for (; n > 0; --n, ++p)
    {
        if (*p == c)
            return p;
    }
    return NULL;
}

// 0x82842690
inline size_t CharStrlen(const char *p)
{
    // VC++ implements strlen as an intrinsic (EASTL's _MSC_VER branch): the binary's copy is the
    // inline strlen loop, and calls on literals fold to the literal's length.
    return (size_t)strlen(p);
}


// 0x83A4F480: CharStrlen(wchar_t const *) (stripped libraries)
inline size_t CharStrlen(const wchar_t *p)
{
    const wchar_t *pCurrent = p;
    while (*pCurrent)
        ++pCurrent;
    return (size_t)(pCurrent - p);
}

/// Copies [pSource, pSourceEnd) to pDestination (the ranges may overlap); returns the end of the copy.
// 0x82841A18: CharStringUninitializedCopy<char>
// 0x83A4FDC8: CharStringUninitializedCopy<wchar_t> (stripped libraries)
template <typename T>
inline T *CharStringUninitializedCopy(const T *pSource, const T *pSourceEnd, T *pDestination)
{
    memmove(pDestination, pSource, (size_t)(pSourceEnd - pSource) * sizeof(T));
    return pDestination + (pSourceEnd - pSource);
}

/// Sets the n characters at pDestination to c; returns the end of the range.
// 0x829B2828
inline char *CharStringUninitializedFillN(char *pDestination, size_t n, const char c)
{
    memset(pDestination, (unsigned char)c, n);
    return pDestination + n;
}

inline wchar_t *CharStringUninitializedFillN(wchar_t *pDestination, size_t n, const wchar_t c)
{
    for (wchar_t *pDest = pDestination, *const pEnd = pDestination + n; pDest < pEnd; ++pDest)
        *pDest = c;
    return pDestination + n;
}

///////////////////////////////////////////////////////////////////////
// basic_string
///////////////////////////////////////////////////////////////////////

/// basic_string
///
/// Implements a templated string class, like std::basic_string. Notable differences:
///  - The capacity counts the terminating 0, and all empty strings share gEmptyString.
///  - There are no traits; characters compare as unsigned values.
///  - sprintf/append_sprintf, make_lower/make_upper, ltrim/rtrim/trim, left/right and the
///    case-insensitive comparei are extensions.
///  - Range errors assert (see EASTL_ASSERT) rather than throw.
///
template <typename T, typename Allocator = EASTLAllocatorType>
class basic_string
{
public:
    typedef basic_string<T, Allocator>              this_type;
    typedef T                                       value_type;
    typedef T *                                     pointer;
    typedef const T *                               const_pointer;
    typedef T &                                     reference;
    typedef const T &                               const_reference;
    typedef T *                                     iterator;           // a plain pointer: some algorithms are faster with them
    typedef const T *                               const_iterator;
    typedef eastl::reverse_iterator<iterator>       reverse_iterator;
    typedef eastl::reverse_iterator<const_iterator> const_reverse_iterator;
    typedef size_t                                  size_type;
    typedef ptrdiff_t                               difference_type;
    typedef Allocator                               allocator_type;

    // CtorDoNotInitialize selects the constructor that allocates without initializing; CtorSprintf
    // the one that takes printf-style arguments. Being types, they cannot collide with any other
    // constructor's arguments.
    struct CtorDoNotInitialize { };
    struct CtorSprintf { };

    static const size_type kAlignment       = EASTL_ALIGN_OF(T);
    static const size_type kAlignmentOffset = 0;
    static const size_type npos             = (size_type)-1;    ///< 'npos' means non-valid position or simply non-position.
    static const size_type kMaxSize         = (size_type)-2;    ///< -1 is reserved for npos.

protected:
    value_type     *mpBegin;        ///< Start of the string.
    value_type     *mpEnd;          ///< End of the string: *mpEnd is always 0. mpEnd < mpCapacity.
    value_type     *mpCapacity;     ///< End of the allocation, including the room for the terminating 0.
    allocator_type  mAllocator;

public:
    // Construction and destruction
    basic_string(const allocator_type &allocator = EASTL_BASIC_STRING_DEFAULT_ALLOCATOR);
    basic_string(const this_type &x, size_type position, size_type n = npos);
    basic_string(const value_type *p, size_type n, const allocator_type &allocator = EASTL_BASIC_STRING_DEFAULT_ALLOCATOR);
    basic_string(const value_type *p, const allocator_type &allocator = EASTL_BASIC_STRING_DEFAULT_ALLOCATOR);
    basic_string(size_type n, value_type c, const allocator_type &allocator = EASTL_BASIC_STRING_DEFAULT_ALLOCATOR);
    basic_string(const this_type &x);
    basic_string(const value_type *pBegin, const value_type *pEnd, const allocator_type &allocator = EASTL_BASIC_STRING_DEFAULT_ALLOCATOR);
    basic_string(CtorDoNotInitialize, size_type n, const allocator_type &allocator = EASTL_BASIC_STRING_DEFAULT_ALLOCATOR);
    basic_string(CtorSprintf, const value_type *pFormat, ...);

    ~basic_string();

    // Allocator
    allocator_type &get_allocator();
    void set_allocator(const allocator_type &allocator);

    // Assignment
    this_type &operator=(const this_type &x);
    this_type &operator=(const value_type *p);
    this_type &operator=(value_type c);

    void swap(this_type &x);

    this_type &assign(const this_type &x);
    this_type &assign(const this_type &x, size_type position, size_type n);
    this_type &assign(const value_type *p, size_type n);
    this_type &assign(const value_type *p);
    this_type &assign(size_type n, value_type c);
    this_type &assign(const value_type *pBegin, const value_type *pEnd);

    // Iteration
    iterator               begin();
    const_iterator         begin() const;
    iterator               end();
    const_iterator         end() const;
    reverse_iterator       rbegin();
    const_reverse_iterator rbegin() const;
    reverse_iterator       rend();
    const_reverse_iterator rend() const;

    // Size and capacity
    bool      empty() const;
    size_type size() const;
    size_type length() const;
    size_type max_size() const;
    size_type capacity() const;
    void      resize(size_type n, value_type c);
    void      resize(size_type n);
    void      reserve(size_type n = 0);
    void      set_capacity(size_type n = npos);
    void      clear();
    void      reset();      ///< Back to the empty state without freeing anything (the memory must be someone else's).

    // Raw access
    const value_type *data() const;
    const value_type *c_str() const;

    // Element access
    reference       operator[](size_type n);
    const_reference operator[](size_type n) const;
    reference       at(size_type n);
    const_reference at(size_type n) const;
    reference       front();
    const_reference front() const;
    reference       back();
    const_reference back() const;

    // Append
    this_type &operator+=(const this_type &x);
    this_type &operator+=(const value_type *p);
    this_type &operator+=(value_type c);

    this_type &append(const this_type &x);
    this_type &append(const this_type &x, size_type position, size_type n);
    this_type &append(const value_type *p, size_type n);
    this_type &append(const value_type *p);
    this_type &append(size_type n, value_type c);
    this_type &append(const value_type *pBegin, const value_type *pEnd);

    this_type &append_sprintf_va_list(const value_type *pFormat, va_list arguments);
    this_type &append_sprintf(const value_type *pFormat, ...);

    void push_back(value_type c);
    void pop_back();

    // Insert
    this_type &insert(size_type position, const this_type &x);
    this_type &insert(size_type position, const this_type &x, size_type beg, size_type n);
    this_type &insert(size_type position, const value_type *p, size_type n);
    this_type &insert(size_type position, const value_type *p);
    this_type &insert(size_type position, size_type n, value_type c);
    iterator   insert(iterator p, value_type c);
    void       insert(iterator p, size_type n, value_type c);
    void       insert(iterator p, const value_type *pBegin, const value_type *pEnd);

    // Erase
    this_type &erase(size_type position = 0, size_type n = npos);
    iterator   erase(iterator p);
    iterator   erase(iterator pBegin, iterator pEnd);

    // Replace
    this_type &replace(size_type position, size_type n, const this_type &x);
    this_type &replace(size_type pos1, size_type n1, const this_type &x, size_type pos2, size_type n2);
    this_type &replace(size_type position, size_type n1, const value_type *p, size_type n2);
    this_type &replace(size_type position, size_type n1, const value_type *p);
    this_type &replace(size_type position, size_type n1, size_type n2, value_type c);
    this_type &replace(iterator first, iterator last, const this_type &x);
    this_type &replace(iterator first, iterator last, const value_type *p, size_type n);
    this_type &replace(iterator first, iterator last, const value_type *p);
    this_type &replace(iterator first, iterator last, size_type n, value_type c);
    this_type &replace(iterator first, iterator last, const value_type *pBegin, const value_type *pEnd);

    size_type copy(value_type *p, size_type n, size_type position = 0) const;

    // Find operations
    size_type find(const this_type &x, size_type position = 0) const;
    size_type find(const value_type *p, size_type position = 0) const;
    size_type find(const value_type *p, size_type position, size_type n) const;
    size_type find(value_type c, size_type position = 0) const;

    size_type rfind(const this_type &x, size_type position = npos) const;
    size_type rfind(const value_type *p, size_type position = npos) const;
    size_type rfind(const value_type *p, size_type position, size_type n) const;
    size_type rfind(value_type c, size_type position = npos) const;

    size_type find_first_of(const this_type &x, size_type position = 0) const;
    size_type find_first_of(const value_type *p, size_type position = 0) const;
    size_type find_first_of(const value_type *p, size_type position, size_type n) const;
    size_type find_first_of(value_type c, size_type position = 0) const;

    size_type find_last_of(const this_type &x, size_type position = npos) const;
    size_type find_last_of(const value_type *p, size_type position = npos) const;
    size_type find_last_of(const value_type *p, size_type position, size_type n) const;
    size_type find_last_of(value_type c, size_type position = npos) const;

    size_type find_first_not_of(const this_type &x, size_type position = 0) const;
    size_type find_first_not_of(const value_type *p, size_type position = 0) const;
    size_type find_first_not_of(const value_type *p, size_type position, size_type n) const;
    size_type find_first_not_of(value_type c, size_type position = 0) const;

    size_type find_last_not_of(const this_type &x, size_type position = npos) const;
    size_type find_last_not_of(const value_type *p, size_type position = npos) const;
    size_type find_last_not_of(const value_type *p, size_type position, size_type n) const;
    size_type find_last_not_of(value_type c, size_type position = npos) const;

    this_type substr(size_type position = 0, size_type n = npos) const;

    // Comparison
    int compare(const this_type &x) const;
    int compare(size_type pos1, size_type n1, const this_type &x) const;
    int compare(size_type pos1, size_type n1, const this_type &x, size_type pos2, size_type n2) const;
    int compare(const value_type *p) const;
    int compare(size_type pos1, size_type n1, const value_type *p) const;
    int compare(size_type pos1, size_type n1, const value_type *p, size_type n2) const;
    static int compare(const value_type *pBegin1, const value_type *pEnd1, const value_type *pBegin2, const value_type *pEnd2);

    int comparei(const this_type &x) const;
    int comparei(const value_type *p) const;
    static int comparei(const value_type *pBegin1, const value_type *pEnd1, const value_type *pBegin2, const value_type *pEnd2);

    // Extensions
    void make_lower();
    void make_upper();
    void ltrim();
    void rtrim();
    void trim();
    this_type left(size_type n) const;
    this_type right(size_type n) const;
    this_type &sprintf_va_list(const value_type *pFormat, va_list arguments);
    this_type &sprintf(const value_type *pFormat, ...);

    bool validate() const;
    int  validate_iterator(const_iterator i) const;

protected:
    // Helpers
    value_type *DoAllocate(size_type n);
    void        DoFree(value_type *p, size_type n);
    size_type   GetNewCapacity(size_type currentCapacity);

    void        AllocateSelf();
    void        AllocateSelf(size_type n);
    void        DeallocateSelf();
    iterator    InsertInternal(iterator p, value_type c);
    void        RangeInitialize(const value_type *pBegin, const value_type *pEnd);
    void        RangeInitialize(const value_type *pBegin);
    void        SizeInitialize(size_type n, value_type c);
    void        ThrowLengthException() const;
    void        ThrowRangeException() const;
    void        ThrowInvalidArgumentException() const;

    // Replacements for the STL search algorithms, written for characters
    static const value_type *CharTypeStringFindEnd(const value_type *pBegin, const value_type *pEnd, value_type c);
    static const value_type *CharTypeStringRFind(const value_type *pRBegin, const value_type *pREnd, const value_type c);
    static const value_type *CharTypeStringSearch(const value_type *p1Begin, const value_type *p1End, const value_type *p2Begin, const value_type *p2End);
    static const value_type *CharTypeStringRSearch(const value_type *p1Begin, const value_type *p1End, const value_type *p2Begin, const value_type *p2End);
    static const value_type *CharTypeStringFindFirstOf(const value_type *p1Begin, const value_type *p1End, const value_type *p2Begin, const value_type *p2End);
    static const value_type *CharTypeStringRFindFirstOf(const value_type *p1RBegin, const value_type *p1REnd, const value_type *p2Begin, const value_type *p2End);
    static const value_type *CharTypeStringFindFirstNotOf(const value_type *p1Begin, const value_type *p1End, const value_type *p2Begin, const value_type *p2End);
    static const value_type *CharTypeStringRFindFirstNotOf(const value_type *p1RBegin, const value_type *p1REnd, const value_type *p2Begin, const value_type *p2End);
};

///////////////////////////////////////////////////////////////////////
// basic_string: construction and destruction
///////////////////////////////////////////////////////////////////////

// 0x82842920: basic_string<char,allocator>
// 0x83A506C0: basic_string<wchar_t,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
inline basic_string<T, Allocator>::basic_string(const allocator_type &allocator)
    : mpBegin(NULL), mpEnd(NULL), mpCapacity(NULL), mAllocator(allocator)
{
    AllocateSelf();
}

template <typename T, typename Allocator>
inline basic_string<T, Allocator>::basic_string(const this_type &x, size_type position, size_type n)
    : mpBegin(NULL), mpEnd(NULL), mpCapacity(NULL), mAllocator(x.mAllocator)
{
    #if EASTL_ASSERT_ENABLED
        if (position > (size_type)(x.mpEnd - x.mpBegin))
            EASTL_ASSERT(!"basic_string(const basic_string &, size_type, size_type) -- invalid position");
    #endif

    RangeInitialize(x.mpBegin + position, x.mpBegin + position + eastl::min_alt(n, (size_type)(x.mpEnd - x.mpBegin) - position));
}

// 0x82CEAF00: basic_string<char,xcore::eastl_allocator<32,0> >
template <typename T, typename Allocator>
inline basic_string<T, Allocator>::basic_string(const value_type *p, size_type n, const allocator_type &allocator)
    : mpBegin(NULL), mpEnd(NULL), mpCapacity(NULL), mAllocator(allocator)
{
    RangeInitialize(p, p + n);
}

// 0x829FD6B8: basic_string<char,allocator>
// 0x83A52DC8: basic_string<wchar_t,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
inline basic_string<T, Allocator>::basic_string(const value_type *p, const allocator_type &allocator)
    : mpBegin(NULL), mpEnd(NULL), mpCapacity(NULL), mAllocator(allocator)
{
    RangeInitialize(p);
}

template <typename T, typename Allocator>
inline basic_string<T, Allocator>::basic_string(size_type n, value_type c, const allocator_type &allocator)
    : mpBegin(NULL), mpEnd(NULL), mpCapacity(NULL), mAllocator(allocator)
{
    SizeInitialize(n, c);
}

// 0x829C8840: basic_string<char,allocator>
// 0x83A52220: basic_string<char,RealmcCore::allocator>, 0x83A52298: basic_string<wchar_t,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
inline basic_string<T, Allocator>::basic_string(const this_type &x)
    : mpBegin(NULL), mpEnd(NULL), mpCapacity(NULL), mAllocator(x.mAllocator)
{
    RangeInitialize(x.mpBegin, x.mpEnd);
}

// 0x82C49358: basic_string<char,allocator>
template <typename T, typename Allocator>
inline basic_string<T, Allocator>::basic_string(const value_type *pBegin, const value_type *pEnd, const allocator_type &allocator)
    : mpBegin(NULL), mpEnd(NULL), mpCapacity(NULL), mAllocator(allocator)
{
    RangeInitialize(pBegin, pEnd);
}

/// Allocates room for n characters (plus the terminator) and leaves the string empty.
// 0x82FEEC38: basic_string<char,fixed_vector_allocator<1,64,1,0,1,allocator> >
template <typename T, typename Allocator>
inline basic_string<T, Allocator>::basic_string(CtorDoNotInitialize, size_type n, const allocator_type &allocator)
    : mpBegin(NULL), mpEnd(NULL), mpCapacity(NULL), mAllocator(allocator)
{
    AllocateSelf(n + 1);
    *mpEnd = 0;
}

/// Makes the string the printf-style formatting of pFormat and the arguments after it.
// 0x830C32E0: basic_string<char,allocator>
template <typename T, typename Allocator>
inline basic_string<T, Allocator>::basic_string(CtorSprintf, const value_type *pFormat, ...)
    : mpBegin(NULL), mpEnd(NULL), mpCapacity(NULL), mAllocator()
{
    const size_type n = (size_type)CharStrlen(pFormat);
    AllocateSelf(n + 1);    // at least this much will be needed (+1 for the terminator)

    va_list arguments;
    va_start(arguments, pFormat);
    append_sprintf_va_list(pFormat, arguments);
    va_end(arguments);
}

// 0x8284E228: basic_string<char,allocator>
// 0x83A51550: basic_string<char,RealmcCore::allocator>, 0x83A51578: basic_string<wchar_t,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
inline basic_string<T, Allocator>::~basic_string()
{
    DeallocateSelf();
}

///////////////////////////////////////////////////////////////////////
// basic_string: allocator, raw access, iteration, size
///////////////////////////////////////////////////////////////////////

// 0x82FE6BC0: basic_string<char,fixed_vector_allocator<1,64,1,0,1,allocator> >
template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::allocator_type &basic_string<T, Allocator>::get_allocator()
{
    return mAllocator;
}

template <typename T, typename Allocator>
inline void basic_string<T, Allocator>::set_allocator(const allocator_type &allocator)
{
    mAllocator = allocator;
}

// 0x829E9018: basic_string<char,allocator>
template <typename T, typename Allocator>
inline const typename basic_string<T, Allocator>::value_type *basic_string<T, Allocator>::data() const
{
    return mpBegin;
}

// 0x828429C0: basic_string<char,allocator>
// 0x83A4FAE8: basic_string<wchar_t,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
inline const typename basic_string<T, Allocator>::value_type *basic_string<T, Allocator>::c_str() const
{
    return mpBegin;
}

template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::iterator basic_string<T, Allocator>::begin()
{
    return mpBegin;
}

template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::iterator basic_string<T, Allocator>::end()
{
    return mpEnd;
}

// 0x82FE73A8: basic_string<char,allocator>
template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::const_iterator basic_string<T, Allocator>::begin() const
{
    return mpBegin;
}

// 0x82FE73B8: basic_string<char,allocator>
template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::const_iterator basic_string<T, Allocator>::end() const
{
    return mpEnd;
}

template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::reverse_iterator basic_string<T, Allocator>::rbegin()
{
    return reverse_iterator(mpEnd);
}

template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::reverse_iterator basic_string<T, Allocator>::rend()
{
    return reverse_iterator(mpBegin);
}

template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::const_reverse_iterator basic_string<T, Allocator>::rbegin() const
{
    return const_reverse_iterator(mpEnd);
}

template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::const_reverse_iterator basic_string<T, Allocator>::rend() const
{
    return const_reverse_iterator(mpBegin);
}

// 0x82C2F2B0: basic_string<char,allocator>
template <typename T, typename Allocator>
inline bool basic_string<T, Allocator>::empty() const
{
    return (mpEnd == mpBegin);
}

// 0x829B75C8: basic_string<char,allocator>
template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::size_type basic_string<T, Allocator>::size() const
{
    return (size_type)(mpEnd - mpBegin);
}

// 0x829F95E0: basic_string<char,allocator>
template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::size_type basic_string<T, Allocator>::length() const
{
    return (size_type)(mpEnd - mpBegin);
}

template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::size_type basic_string<T, Allocator>::max_size() const
{
    return kMaxSize;
}

template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::size_type basic_string<T, Allocator>::capacity() const
{
    return (size_type)((mpCapacity - mpBegin) - 1);   // the terminator's room does not count
}

///////////////////////////////////////////////////////////////////////
// basic_string: element access
///////////////////////////////////////////////////////////////////////

// The trailing 0 may be referenced (n == size()) without asserting.
template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::const_reference basic_string<T, Allocator>::operator[](size_type n) const
{
    #if EASTL_ASSERT_ENABLED
        if (n > (size_type)(mpEnd - mpBegin))
            EASTL_ASSERT(!"basic_string::operator[] -- out of range");
    #endif

    return mpBegin[n];
}

// 0x82CC9A88: basic_string<char,allocator>
template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::reference basic_string<T, Allocator>::operator[](size_type n)
{
    #if EASTL_ASSERT_ENABLED
        if (n > (size_type)(mpEnd - mpBegin))
            EASTL_ASSERT(!"basic_string::operator[] -- out of range");
    #endif

    return mpBegin[n];
}

template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::const_reference basic_string<T, Allocator>::at(size_type n) const
{
    #if EASTL_ASSERT_ENABLED
        if (n >= (size_type)(mpEnd - mpBegin))
            EASTL_ASSERT(!"basic_string::at -- out of range");
    #endif

    return mpBegin[n];
}

// 0x838444C8: basic_string<char,allocator>
template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::reference basic_string<T, Allocator>::at(size_type n)
{
    #if EASTL_ASSERT_ENABLED
        if (n >= (size_type)(mpEnd - mpBegin))
            EASTL_ASSERT(!"basic_string::at -- out of range");
    #endif

    return mpBegin[n];
}

template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::reference basic_string<T, Allocator>::front()
{
    #if EASTL_ASSERT_ENABLED
        if (mpEnd <= mpBegin)   // the string must not be empty
            EASTL_ASSERT(!"basic_string::front -- empty string");
    #endif

    return *mpBegin;
}

template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::const_reference basic_string<T, Allocator>::front() const
{
    #if EASTL_ASSERT_ENABLED
        if (mpEnd <= mpBegin)
            EASTL_ASSERT(!"basic_string::front -- empty string");
    #endif

    return *mpBegin;
}

template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::reference basic_string<T, Allocator>::back()
{
    #if EASTL_ASSERT_ENABLED
        if (mpEnd <= mpBegin)
            EASTL_ASSERT(!"basic_string::back -- empty string");
    #endif

    return *(mpEnd - 1);
}

template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::const_reference basic_string<T, Allocator>::back() const
{
    #if EASTL_ASSERT_ENABLED
        if (mpEnd <= mpBegin)
            EASTL_ASSERT(!"basic_string::back -- empty string");
    #endif

    return *(mpEnd - 1);
}

///////////////////////////////////////////////////////////////////////
// basic_string: assignment
///////////////////////////////////////////////////////////////////////

// 0x829C8900: basic_string<char,allocator>
// 0x83A52350: basic_string<wchar_t,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
inline basic_string<T, Allocator> &basic_string<T, Allocator>::operator=(const this_type &x)
{
    if (&x != this)
        assign(x.mpBegin, x.mpEnd);
    return *this;
}

// 0x829C88C8: basic_string<char,allocator>
// 0x83A52318: basic_string<wchar_t,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
inline basic_string<T, Allocator> &basic_string<T, Allocator>::operator=(const value_type *p)
{
    return assign(p, p + CharStrlen(p));
}

template <typename T, typename Allocator>
inline basic_string<T, Allocator> &basic_string<T, Allocator>::operator=(value_type c)
{
    return assign((size_type)1, c);
}

/// Exchanges the contents; with allocators that are not interchangeable, the characters are
/// copied rather than the buffers swapped.
// 0x829CA868: basic_string<char,allocator>
template <typename T, typename Allocator>
inline void basic_string<T, Allocator>::swap(this_type &x)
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

template <typename T, typename Allocator>
inline basic_string<T, Allocator> &basic_string<T, Allocator>::assign(const this_type &x)
{
    return assign(x.mpBegin, x.mpEnd);
}

template <typename T, typename Allocator>
inline basic_string<T, Allocator> &basic_string<T, Allocator>::assign(const this_type &x, size_type position, size_type n)
{
    #if EASTL_ASSERT_ENABLED
        if (position > (size_type)(x.mpEnd - x.mpBegin))
            EASTL_ASSERT(!"basic_string::assign -- invalid position");
    #endif

    return assign(x.mpBegin + position, x.mpBegin + position + eastl::min_alt(n, (size_type)(x.mpEnd - x.mpBegin) - position));
}

// 0x829C4198: basic_string<char,allocator>
template <typename T, typename Allocator>
inline basic_string<T, Allocator> &basic_string<T, Allocator>::assign(const value_type *p, size_type n)
{
    return assign(p, p + n);
}

template <typename T, typename Allocator>
inline basic_string<T, Allocator> &basic_string<T, Allocator>::assign(const value_type *p)
{
    return assign(p, p + CharStrlen(p));
}

template <typename T, typename Allocator>
basic_string<T, Allocator> &basic_string<T, Allocator>::assign(size_type n, value_type c)
{
    if (n <= (size_type)(mpEnd - mpBegin))
    {
        CharStringUninitializedFillN(mpBegin, n, c);
        erase(mpBegin + n, mpEnd);
    }
    else
    {
        CharStringUninitializedFillN(mpBegin, (size_type)(mpEnd - mpBegin), c);
        append(n - (size_type)(mpEnd - mpBegin), c);
    }
    return *this;
}

/// Replaces the contents with [pBegin, pEnd); the source may be part of this string.
// 0x829C40F0: basic_string<char,allocator>
// 0x83A51680: basic_string<wchar_t,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
basic_string<T, Allocator> &basic_string<T, Allocator>::assign(const value_type *pBegin, const value_type *pEnd)
{
    const ptrdiff_t n = pEnd - pBegin;

    if ((size_type)n <= (size_type)(mpEnd - mpBegin))
    {
        memmove(mpBegin, pBegin, (size_t)n * sizeof(value_type));
        erase(mpBegin + n, mpEnd);
    }
    else
    {
        memmove(mpBegin, pBegin, (size_t)(mpEnd - mpBegin) * sizeof(value_type));
        append(pBegin + (size_type)(mpEnd - mpBegin), pEnd);
    }
    return *this;
}

///////////////////////////////////////////////////////////////////////
// basic_string: size and capacity
///////////////////////////////////////////////////////////////////////

// 0x82CDD5D0: basic_string<char,allocator>
template <typename T, typename Allocator>
void basic_string<T, Allocator>::resize(size_type n, value_type c)
{
    const size_type s = (size_type)(mpEnd - mpBegin);

    if (n < s)
        erase(mpBegin + n, mpEnd);
    else if (n > s)
        append(n - s, c);
}

// 0x829C4ED8: basic_string<char,allocator>
template <typename T, typename Allocator>
void basic_string<T, Allocator>::resize(size_type n)
{
    // C++ basic_string specifies that resize(n) is resize(n, value_type()). For built-in types,
    // value_type() is 0.
    const size_type s = (size_type)(mpEnd - mpBegin);

    if (n < s)
        erase(mpBegin + n, mpEnd);
    else if (n > s)
        append(n - s, value_type());
}

/// Makes room for n characters. Like vector, the capacity is only ever increased here; use
/// set_capacity to reduce it.
// 0x829B8218: basic_string<char,allocator>
template <typename T, typename Allocator>
void basic_string<T, Allocator>::reserve(size_type n)
{
    n = eastl::max_alt(n, (size_type)(mpEnd - mpBegin)) + 1;    // never less than the contents; + 1 for the terminator

    if (n > (size_type)(mpCapacity - mpBegin))
        set_capacity(n);
}

/// Reallocates to exactly n characters of room (n includes the terminator here; reserve adds
/// it). npos, or anything no larger than the contents, shrinks the allocation to fit them.
// 0x829CEAE8: basic_string<char,allocator>
template <typename T, typename Allocator>
void basic_string<T, Allocator>::set_capacity(size_type n)
{
    if ((n == npos) || (n <= (size_type)(mpEnd - mpBegin)))    // the user wants to reduce the capacity
    {
        if (n < (size_type)(mpEnd - mpBegin))
            erase(mpBegin + n, mpEnd);

        this_type temp(mpBegin, mpEnd, mAllocator);     // an exactly sized copy; the old buffer goes with temp
        swap(temp);
    }
    else
    {
        pointer pNewBegin = DoAllocate(n);
        pointer pNewEnd   = CharStringUninitializedCopy(mpBegin, mpEnd, pNewBegin);
       *pNewEnd = 0;

        DeallocateSelf();
        mpBegin    = pNewBegin;
        mpEnd      = pNewEnd;
        mpCapacity = pNewBegin + n;
    }
}

// 0x82970710: basic_string<char,fixed_vector_allocator<1,64,1,0,1,allocator> >
template <typename T, typename Allocator>
inline void basic_string<T, Allocator>::clear()
{
    if (mpBegin != mpEnd)
    {
       *mpBegin = value_type(0);
        mpEnd   = mpBegin;
    }
}

template <typename T, typename Allocator>
inline void basic_string<T, Allocator>::reset()
{
    // The memory is owned elsewhere (e.g. by an arena that is about to be reset), so nothing is
    // freed and no destructors run.
    AllocateSelf();
}

///////////////////////////////////////////////////////////////////////
// basic_string: append
///////////////////////////////////////////////////////////////////////

template <typename T, typename Allocator>
inline basic_string<T, Allocator> &basic_string<T, Allocator>::operator+=(const this_type &x)
{
    return append(x);
}

// 0x8284FA10: basic_string<char,allocator>
template <typename T, typename Allocator>
inline basic_string<T, Allocator> &basic_string<T, Allocator>::operator+=(const value_type *p)
{
    return append(p);
}

template <typename T, typename Allocator>
inline basic_string<T, Allocator> &basic_string<T, Allocator>::operator+=(value_type c)
{
    push_back(c);
    return *this;
}

// 0x8299F718: basic_string<char,fixed_vector_allocator<1,64,1,0,1,allocator> >
template <typename T, typename Allocator>
inline basic_string<T, Allocator> &basic_string<T, Allocator>::append(const this_type &x)
{
    return append(x.mpBegin, x.mpEnd);
}

template <typename T, typename Allocator>
inline basic_string<T, Allocator> &basic_string<T, Allocator>::append(const this_type &x, size_type position, size_type n)
{
    #if EASTL_ASSERT_ENABLED
        if (position > (size_type)(x.mpEnd - x.mpBegin))
            EASTL_ASSERT(!"basic_string::append -- invalid position");
    #endif

    return append(x.mpBegin + position, x.mpBegin + position + eastl::min_alt(n, (size_type)(x.mpEnd - x.mpBegin) - position));
}

// 0x82A10B40: basic_string<char,fixed_vector_allocator<1,128,1,0,1,allocator> >
template <typename T, typename Allocator>
inline basic_string<T, Allocator> &basic_string<T, Allocator>::append(const value_type *p, size_type n)
{
    return append(p, p + n);
}

// 0x8284EDD0: basic_string<char,allocator>
template <typename T, typename Allocator>
inline basic_string<T, Allocator> &basic_string<T, Allocator>::append(const value_type *p)
{
    return append(p, p + CharStrlen(p));
}

// 0x829BDF48: basic_string<char,allocator>
template <typename T, typename Allocator>
basic_string<T, Allocator> &basic_string<T, Allocator>::append(size_type n, value_type c)
{
    const size_type s         = (size_type)(mpEnd - mpBegin);
    const size_type nCapacity = (size_type)((mpCapacity - mpBegin) - 1);

    if ((s + n) > nCapacity)
        reserve(eastl::max_alt((size_type)GetNewCapacity(nCapacity), (size_type)(s + n)));

    if (n > 0)
    {
        CharStringUninitializedFillN(mpEnd + 1, n - 1, c);
       *mpEnd  = c;
        mpEnd += n;
       *mpEnd  = 0;
    }

    return *this;
}

/// Appends [pBegin, pEnd). When it fits, the first character is written last, over the old
/// terminator, so the string stays terminated throughout.
// 0x8284D980: basic_string<char,allocator>
// 0x83A50A10: basic_string<wchar_t,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
basic_string<T, Allocator> &basic_string<T, Allocator>::append(const value_type *pBegin, const value_type *pEnd)
{
    if (pBegin != pEnd)
    {
        const size_type nOldSize  = (size_type)(mpEnd - mpBegin);
        const size_type n         = (size_type)(pEnd - pBegin);
        const size_type nCapacity = (size_type)((mpCapacity - mpBegin) - 1);

        if ((nOldSize + n) > nCapacity)
        {
            const size_type nLength = eastl::max_alt((size_type)GetNewCapacity(nCapacity), (size_type)(nOldSize + n)) + 1;   // + 1 for the terminator

            pointer pNewBegin = DoAllocate(nLength);
            pointer pNewEnd   = pNewBegin;

            pNewEnd = CharStringUninitializedCopy(mpBegin, mpEnd, pNewBegin);
            pNewEnd = CharStringUninitializedCopy(pBegin, pEnd, pNewEnd);
           *pNewEnd = 0;

            DeallocateSelf();
            mpBegin    = pNewBegin;
            mpEnd      = pNewEnd;
            mpCapacity = pNewBegin + nLength;
        }
        else
        {
            const value_type *pTemp = pBegin;
            ++pTemp;
            CharStringUninitializedCopy(pTemp, pEnd, mpEnd + 1);
            mpEnd[n] = 0;
           *mpEnd    = *pBegin;
            mpEnd   += n;
        }
    }

    return *this;
}

/// Appends the printf-style formatting of pFormat with arguments.
///
/// Vsnprintf may follow C99 (it returns the length the output needs) or the older C89 extension
/// (it returns a negative value if the output does not fit); both are handled.
// 0x829C9398: basic_string<char,allocator>
template <typename T, typename Allocator>
basic_string<T, Allocator> &basic_string<T, Allocator>::append_sprintf_va_list(const value_type *pFormat, va_list arguments)
{
    const size_type nInitialSize = (size_type)(mpEnd - mpBegin);
    int nReturnValue;

    // The shared empty string has no room at all: writing even a terminator to it would break it.
    if (mpBegin == GetEmptyString(value_type()))
        nReturnValue = eastl::Vsnprintf(mpEnd, 0, pFormat, arguments);
    else
        nReturnValue = eastl::Vsnprintf(mpEnd, (size_t)(mpCapacity - mpEnd), pFormat, arguments);

    if (nReturnValue >= (int)(mpCapacity - mpEnd))     // C99: the needed length, which did not fit
    {
        resize(nInitialSize + nReturnValue);
        nReturnValue = eastl::Vsnprintf(mpBegin + nInitialSize, (size_t)(nReturnValue + 1), pFormat, arguments);   // + 1: the size includes the terminator
    }
    else if (nReturnValue < 0)                          // C89 extension: grow until it fits
    {
        // - 1 because resize adds one for the terminator, keeping the allocations on block sizes.
        size_type n = eastl::max_alt((size_type)(EASTL_STRING_INITIAL_CAPACITY - 1), (size_type)(size() * 2));

        for (; (nReturnValue < 0) && (n < 1000000); n *= 2)
        {
            resize(n);
            nReturnValue = eastl::Vsnprintf(mpBegin + nInitialSize, (size_t)(n - nInitialSize + 1), pFormat, arguments);
        }
    }

    if (nReturnValue >= 0)
        mpEnd = mpBegin + nInitialSize + nReturnValue;  // the logic above guarantees mpEnd <= mpCapacity

    return *this;
}

// 0x8383F900: basic_string<char,fixed_vector_allocator<1,64,1,0,0,xcore::eastl_allocator<9,0> > >
template <typename T, typename Allocator>
basic_string<T, Allocator> &basic_string<T, Allocator>::append_sprintf(const value_type *pFormat, ...)
{
    va_list arguments;
    va_start(arguments, pFormat);
    append_sprintf_va_list(pFormat, arguments);
    va_end(arguments);

    return *this;
}

// 0x838F54D0: basic_string<char,fixed_vector_allocator<1,128,1,0,0,xcore::eastl_allocator<9,0> > >
template <typename T, typename Allocator>
inline void basic_string<T, Allocator>::push_back(value_type c)
{
    if ((mpEnd + 1) == mpCapacity)  // full (the last slot is the terminator's)
        reserve(eastl::max_alt(GetNewCapacity((size_type)((mpCapacity - mpBegin) - 1)), (size_type)(mpEnd - mpBegin) + 1));
   *mpEnd++ = c;
   *mpEnd   = 0;
}

template <typename T, typename Allocator>
inline void basic_string<T, Allocator>::pop_back()
{
    #if EASTL_ASSERT_ENABLED
        if (mpEnd <= mpBegin)
            EASTL_ASSERT(!"basic_string::pop_back -- empty string");
    #endif

    mpEnd[-1] = value_type(0);
    --mpEnd;
}

///////////////////////////////////////////////////////////////////////
// basic_string: insert
///////////////////////////////////////////////////////////////////////

template <typename T, typename Allocator>
basic_string<T, Allocator> &basic_string<T, Allocator>::insert(size_type position, const this_type &x)
{
    #if EASTL_ASSERT_ENABLED
        if (position > (size_type)(mpEnd - mpBegin))
            EASTL_ASSERT(!"basic_string::insert -- invalid position");
    #endif

    insert(mpBegin + position, x.mpBegin, x.mpEnd);
    return *this;
}

template <typename T, typename Allocator>
basic_string<T, Allocator> &basic_string<T, Allocator>::insert(size_type position, const this_type &x, size_type beg, size_type n)
{
    #if EASTL_ASSERT_ENABLED
        if ((position > (size_type)(mpEnd - mpBegin)) || (beg > (size_type)(x.mpEnd - x.mpBegin)))
            EASTL_ASSERT(!"basic_string::insert -- invalid position");
    #endif

    const size_type nLength = eastl::min_alt(n, (size_type)(x.mpEnd - x.mpBegin) - beg);
    insert(mpBegin + position, x.mpBegin + beg, x.mpBegin + beg + nLength);
    return *this;
}

template <typename T, typename Allocator>
basic_string<T, Allocator> &basic_string<T, Allocator>::insert(size_type position, const value_type *p, size_type n)
{
    #if EASTL_ASSERT_ENABLED
        if (position > (size_type)(mpEnd - mpBegin))
            EASTL_ASSERT(!"basic_string::insert -- invalid position");
    #endif

    insert(mpBegin + position, p, p + n);
    return *this;
}

template <typename T, typename Allocator>
basic_string<T, Allocator> &basic_string<T, Allocator>::insert(size_type position, const value_type *p)
{
    #if EASTL_ASSERT_ENABLED
        if (position > (size_type)(mpEnd - mpBegin))
            EASTL_ASSERT(!"basic_string::insert -- invalid position");
    #endif

    insert(mpBegin + position, p, p + CharStrlen(p));
    return *this;
}

template <typename T, typename Allocator>
basic_string<T, Allocator> &basic_string<T, Allocator>::insert(size_type position, size_type n, value_type c)
{
    #if EASTL_ASSERT_ENABLED
        if (position > (size_type)(mpEnd - mpBegin))
            EASTL_ASSERT(!"basic_string::insert -- invalid position");
    #endif

    insert(mpBegin + position, n, c);
    return *this;
}

template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::iterator basic_string<T, Allocator>::insert(iterator p, value_type c)
{
    if (p == mpEnd)
    {
        push_back(c);
        return mpEnd - 1;
    }
    return InsertInternal(p, c);
}

/// Inserts n copies of c before p.
template <typename T, typename Allocator>
void basic_string<T, Allocator>::insert(iterator p, size_type n, value_type c)
{
    #if EASTL_ASSERT_ENABLED
        if ((p < mpBegin) || (p > mpEnd))
            EASTL_ASSERT(!"basic_string::insert -- invalid position");
    #endif

    if (n)
    {
        if ((size_type)(mpCapacity - mpEnd) >= (n + 1))    // there is room
        {
            memmove(p + n, p, (size_t)((mpEnd - p) + 1) * sizeof(value_type));    // the tail, with its terminator
            CharStringUninitializedFillN(p, n, c);
            mpEnd += n;
        }
        else
        {
            const size_type nOldSize = (size_type)(mpEnd - mpBegin);
            const size_type nOldCap  = (size_type)((mpCapacity - mpBegin) - 1);
            const size_type nLength  = eastl::max_alt((size_type)GetNewCapacity(nOldCap), (size_type)(nOldSize + n)) + 1;

            iterator pNewBegin = DoAllocate(nLength);
            iterator pNewEnd   = pNewBegin;

            pNewEnd = CharStringUninitializedCopy(mpBegin, p, pNewBegin);
            pNewEnd = CharStringUninitializedFillN(pNewEnd, n, c);
            pNewEnd = CharStringUninitializedCopy(p, mpEnd, pNewEnd);
           *pNewEnd = 0;

            DeallocateSelf();
            mpBegin    = pNewBegin;
            mpEnd      = pNewEnd;
            mpCapacity = pNewBegin + nLength;
        }
    }
}

/// Inserts [pBegin, pEnd) before p. A source inside this string is handled by reallocating,
/// since both source and destination would otherwise move during the copy.
template <typename T, typename Allocator>
void basic_string<T, Allocator>::insert(iterator p, const value_type *pBegin, const value_type *pEnd)
{
    #if EASTL_ASSERT_ENABLED
        if ((p < mpBegin) || (p > mpEnd))
            EASTL_ASSERT(!"basic_string::insert -- invalid position");
    #endif

    const size_type n = (size_type)(pEnd - pBegin);

    if (n)
    {
        const bool bCapacityIsSufficient = ((mpCapacity - mpEnd) >= (difference_type)(n + 1));
        const bool bSourceIsFromSelf     = ((pEnd >= mpBegin) && (pBegin <= mpEnd));

        if (bCapacityIsSufficient && !bSourceIsFromSelf)
        {
            memmove(p + n, p, (size_t)((mpEnd - p) + 1) * sizeof(value_type));    // the tail, with its terminator
            memmove(p, pBegin, (size_t)n * sizeof(value_type));
            mpEnd += n;
        }
        else
        {
            const size_type nOldSize = (size_type)(mpEnd - mpBegin);
            const size_type nOldCap  = (size_type)((mpCapacity - mpBegin) - 1);
            size_type nLength;

            if (bCapacityIsSufficient)  // then the source is in this string: just make an exact copy
                nLength = nOldSize + n + 1;
            else
                nLength = eastl::max_alt((size_type)GetNewCapacity(nOldCap), (size_type)(nOldSize + n)) + 1;

            pointer pNewBegin = DoAllocate(nLength);
            pointer pNewEnd   = pNewBegin;

            pNewEnd = CharStringUninitializedCopy(mpBegin, p, pNewBegin);
            pNewEnd = CharStringUninitializedCopy(pBegin, pEnd, pNewEnd);
            pNewEnd = CharStringUninitializedCopy(p, mpEnd, pNewEnd);
           *pNewEnd = 0;

            DeallocateSelf();
            mpBegin    = pNewBegin;
            mpEnd      = pNewEnd;
            mpCapacity = pNewBegin + nLength;
        }
    }
}

///////////////////////////////////////////////////////////////////////
// basic_string: erase
///////////////////////////////////////////////////////////////////////

// 0x83844578: basic_string<char,allocator>
template <typename T, typename Allocator>
inline basic_string<T, Allocator> &basic_string<T, Allocator>::erase(size_type position, size_type n)
{
    #if EASTL_ASSERT_ENABLED
        if (position > (size_type)(mpEnd - mpBegin))
            EASTL_ASSERT(!"basic_string::erase -- invalid position");
    #endif

    erase(mpBegin + position, mpBegin + position + eastl::min_alt(n, (size_type)(mpEnd - mpBegin) - position));
    return *this;
}

template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::iterator basic_string<T, Allocator>::erase(iterator p)
{
    #if EASTL_ASSERT_ENABLED
        if ((p < mpBegin) || (p >= mpEnd))
            EASTL_ASSERT(!"basic_string::erase -- invalid position");
    #endif

    memmove(p, p + 1, (size_t)(mpEnd - p) * sizeof(value_type));   // the rest, with its terminator
    --mpEnd;
    return p;
}

// 0x829B75E0: basic_string<char,allocator>
// 0x83A4FD10: basic_string<wchar_t,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
typename basic_string<T, Allocator>::iterator basic_string<T, Allocator>::erase(iterator pBegin, iterator pEnd)
{
    #if EASTL_ASSERT_ENABLED
        if ((pBegin < mpBegin) || (pBegin > mpEnd) || (pEnd < mpBegin) || (pEnd > mpEnd) || (pEnd < pBegin))
            EASTL_ASSERT(!"basic_string::erase -- invalid position");
    #endif

    if (pBegin != pEnd)
    {
        memmove(pBegin, pEnd, (size_t)((mpEnd - pEnd) + 1) * sizeof(value_type));    // the rest, with its terminator
        const iterator pNewEnd = (mpEnd - (pEnd - pBegin));
        mpEnd = pNewEnd;
    }
    return pBegin;
}

///////////////////////////////////////////////////////////////////////
// basic_string: replace
///////////////////////////////////////////////////////////////////////

template <typename T, typename Allocator>
basic_string<T, Allocator> &basic_string<T, Allocator>::replace(size_type position, size_type n, const this_type &x)
{
    #if EASTL_ASSERT_ENABLED
        if (position > (size_type)(mpEnd - mpBegin))
            EASTL_ASSERT(!"basic_string::replace -- invalid position");
    #endif

    const size_type nLength = eastl::min_alt(n, (size_type)(mpEnd - mpBegin) - position);
    return replace(mpBegin + position, mpBegin + position + nLength, x.mpBegin, x.mpEnd);
}

template <typename T, typename Allocator>
basic_string<T, Allocator> &basic_string<T, Allocator>::replace(size_type pos1, size_type n1, const this_type &x, size_type pos2, size_type n2)
{
    #if EASTL_ASSERT_ENABLED
        if ((pos1 > (size_type)(mpEnd - mpBegin)) || (pos2 > (size_type)(x.mpEnd - x.mpBegin)))
            EASTL_ASSERT(!"basic_string::replace -- invalid position");
    #endif

    const size_type nLength1 = eastl::min_alt(n1, (size_type)(mpEnd - mpBegin) - pos1);
    const size_type nLength2 = eastl::min_alt(n2, (size_type)(x.mpEnd - x.mpBegin) - pos2);
    return replace(mpBegin + pos1, mpBegin + pos1 + nLength1, x.mpBegin + pos2, x.mpBegin + pos2 + nLength2);
}

template <typename T, typename Allocator>
basic_string<T, Allocator> &basic_string<T, Allocator>::replace(size_type position, size_type n1, const value_type *p, size_type n2)
{
    #if EASTL_ASSERT_ENABLED
        if (position > (size_type)(mpEnd - mpBegin))
            EASTL_ASSERT(!"basic_string::replace -- invalid position");
    #endif

    const size_type nLength = eastl::min_alt(n1, (size_type)(mpEnd - mpBegin) - position);
    return replace(mpBegin + position, mpBegin + position + nLength, p, p + n2);
}

template <typename T, typename Allocator>
basic_string<T, Allocator> &basic_string<T, Allocator>::replace(size_type position, size_type n1, const value_type *p)
{
    #if EASTL_ASSERT_ENABLED
        if (position > (size_type)(mpEnd - mpBegin))
            EASTL_ASSERT(!"basic_string::replace -- invalid position");
    #endif

    const size_type nLength = eastl::min_alt(n1, (size_type)(mpEnd - mpBegin) - position);
    return replace(mpBegin + position, mpBegin + position + nLength, p, p + CharStrlen(p));
}

template <typename T, typename Allocator>
basic_string<T, Allocator> &basic_string<T, Allocator>::replace(size_type position, size_type n1, size_type n2, value_type c)
{
    #if EASTL_ASSERT_ENABLED
        if (position > (size_type)(mpEnd - mpBegin))
            EASTL_ASSERT(!"basic_string::replace -- invalid position");
    #endif

    const size_type nLength = eastl::min_alt(n1, (size_type)(mpEnd - mpBegin) - position);
    return replace(mpBegin + position, mpBegin + position + nLength, n2, c);
}

template <typename T, typename Allocator>
inline basic_string<T, Allocator> &basic_string<T, Allocator>::replace(iterator first, iterator last, const this_type &x)
{
    return replace(first, last, x.mpBegin, x.mpEnd);
}

template <typename T, typename Allocator>
inline basic_string<T, Allocator> &basic_string<T, Allocator>::replace(iterator first, iterator last, const value_type *p, size_type n)
{
    return replace(first, last, p, p + n);
}

template <typename T, typename Allocator>
inline basic_string<T, Allocator> &basic_string<T, Allocator>::replace(iterator first, iterator last, const value_type *p)
{
    return replace(first, last, p, p + CharStrlen(p));
}

/// Replaces [first, last) with n copies of c.
template <typename T, typename Allocator>
basic_string<T, Allocator> &basic_string<T, Allocator>::replace(iterator first, iterator last, size_type n, value_type c)
{
    #if EASTL_ASSERT_ENABLED
        if ((first < mpBegin) || (first > mpEnd) || (last < mpBegin) || (last > mpEnd) || (last < first))
            EASTL_ASSERT(!"basic_string::replace -- invalid position");
    #endif

    const size_type nLength = (size_type)(last - first);

    if (nLength >= n)   // the replacement is no longer than the range
    {
        CharStringUninitializedFillN(first, n, c);
        erase(first + n, last);
    }
    else
    {
        const size_type nOffset = (size_type)(first - mpBegin);     // insert may reallocate
        CharStringUninitializedFillN(first, nLength, c);
        insert(mpBegin + nOffset + nLength, n - nLength, c);
    }
    return *this;
}

/// Replaces [first, last) with [pBegin, pEnd); the source may lie within this string.
template <typename T, typename Allocator>
basic_string<T, Allocator> &basic_string<T, Allocator>::replace(iterator first, iterator last, const value_type *pBegin, const value_type *pEnd)
{
    #if EASTL_ASSERT_ENABLED
        if ((first < mpBegin) || (first > mpEnd) || (last < mpBegin) || (last > mpEnd) || (last < first))
            EASTL_ASSERT(!"basic_string::replace -- invalid position");
    #endif

    const size_type nLength1 = (size_type)(last - first);
    const size_type nLength2 = (size_type)(pEnd - pBegin);

    if ((pBegin >= mpBegin) && (pBegin < mpEnd))    // the source is part of this string: work from a copy
    {
        const this_type temp(pBegin, pEnd, mAllocator);
        return replace(first, last, temp.mpBegin, temp.mpEnd);
    }

    if (nLength1 >= nLength2)       // the replacement fits in the range
    {
        memmove(first, pBegin, (size_t)nLength2 * sizeof(value_type));
        erase(first + nLength2, last);
    }
    else
    {
        const size_type nOffset = (size_type)(first - mpBegin);     // insert may reallocate
        memmove(first, pBegin, (size_t)nLength1 * sizeof(value_type));
        insert(mpBegin + nOffset + nLength1, pBegin + nLength1, pEnd);
    }
    return *this;
}

/// Copies up to n characters from position to p (no terminator is written); returns the count.
template <typename T, typename Allocator>
typename basic_string<T, Allocator>::size_type basic_string<T, Allocator>::copy(value_type *p, size_type n, size_type position) const
{
    #if EASTL_ASSERT_ENABLED
        if (position > (size_type)(mpEnd - mpBegin))
            EASTL_ASSERT(!"basic_string::copy -- invalid position");
    #endif

    const size_type nLength = eastl::min_alt(n, (size_type)(mpEnd - mpBegin) - position);
    CharStringUninitializedCopy(mpBegin + position, mpBegin + position + nLength, p);
    return nLength;
}

///////////////////////////////////////////////////////////////////////
// basic_string: find
///////////////////////////////////////////////////////////////////////

template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::size_type basic_string<T, Allocator>::find(const this_type &x, size_type position) const
{
    return find(x.mpBegin, position, (size_type)(x.mpEnd - x.mpBegin));
}

// 0x838F6E80: basic_string<char,allocator>
template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::size_type basic_string<T, Allocator>::find(const value_type *p, size_type position) const
{
    return find(p, position, (size_type)CharStrlen(p));
}

/// The first position at or after position where the n characters at p occur, or npos. An empty
/// pattern is found at position itself (when position is within the string).
// 0x838FFFF8: basic_string<char,allocator>
template <typename T, typename Allocator>
typename basic_string<T, Allocator>::size_type basic_string<T, Allocator>::find(const value_type *p, size_type position, size_type n) const
{
    const size_type nLength = (size_type)(mpEnd - mpBegin);

    if (n || (position > nLength))
    {
        if (position < nLength)
        {
            size_type nRemain = nLength - position;

            if (n <= nRemain)
            {
                // Look for the first character with Find, then compare the rest from there.
                nRemain -= (n - 1);

                for (const value_type *p1, *p2 = mpBegin + position;
                     (p1 = Find(p2, *p, nRemain)) != 0;
                     nRemain -= (size_type)(p1 - p2) + 1, p2 = p1 + 1)
                {
                    if (Compare(p1, p, n) == 0)
                        return (size_type)(p1 - mpBegin);
                }
            }
        }

        return npos;
    }

    return position;
}

// 0x82A10368: basic_string<char,fixed_vector_allocator<1,128,1,0,1,allocator> >
template <typename T, typename Allocator>
typename basic_string<T, Allocator>::size_type basic_string<T, Allocator>::find(value_type c, size_type position) const
{
    if (position < (size_type)(mpEnd - mpBegin))
    {
        const const_iterator pResult = eastl::find(mpBegin + position, mpEnd, c);

        if (pResult != mpEnd)
            return (size_type)(pResult - mpBegin);
    }
    return npos;
}

template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::size_type basic_string<T, Allocator>::rfind(const this_type &x, size_type position) const
{
    return rfind(x.mpBegin, position, (size_type)(x.mpEnd - x.mpBegin));
}

template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::size_type basic_string<T, Allocator>::rfind(const value_type *p, size_type position) const
{
    return rfind(p, position, (size_type)CharStrlen(p));
}

/// The last position at or before position where the n characters at p occur, or npos.
template <typename T, typename Allocator>
typename basic_string<T, Allocator>::size_type basic_string<T, Allocator>::rfind(const value_type *p, size_type position, size_type n) const
{
    const size_type nLength = (size_type)(mpEnd - mpBegin);

    if (n <= nLength)
    {
        if (n)
        {
            const const_iterator pEnd    = mpBegin + eastl::min_alt(nLength - n, position) + n;
            const const_iterator pResult = CharTypeStringRSearch(mpBegin, pEnd, p, p + n);

            if (pResult != pEnd)
                return (size_type)(pResult - mpBegin);
        }
        else
            return eastl::min_alt(nLength, position);
    }
    return npos;
}

template <typename T, typename Allocator>
typename basic_string<T, Allocator>::size_type basic_string<T, Allocator>::rfind(value_type c, size_type position) const
{
    const size_type nLength = (size_type)(mpEnd - mpBegin);

    if (nLength)
    {
        if (position >= nLength)
            position = nLength - 1;

        const const_reverse_iterator pEnd(mpBegin);
        const const_reverse_iterator pResult = eastl::find(const_reverse_iterator(mpBegin + position + 1), pEnd, c);

        if (pResult != pEnd)
            return (size_type)((pResult.base() - 1) - mpBegin);
    }
    return npos;
}

template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::size_type basic_string<T, Allocator>::find_first_of(const this_type &x, size_type position) const
{
    return find_first_of(x.mpBegin, position, (size_type)(x.mpEnd - x.mpBegin));
}

// 0x83844648: basic_string<char,allocator> (the string overload)
template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::size_type basic_string<T, Allocator>::find_first_of(const value_type *p, size_type position) const
{
    return find_first_of(p, position, (size_type)CharStrlen(p));
}

/// The first position at or after position whose character is one of the n at p, or npos.
// 0x8384D660: basic_string<char,allocator>
template <typename T, typename Allocator>
typename basic_string<T, Allocator>::size_type basic_string<T, Allocator>::find_first_of(const value_type *p, size_type position, size_type n) const
{
    if (n && (position < (size_type)(mpEnd - mpBegin)))
    {
        for (const value_type *p1 = mpBegin + position; p1 < mpEnd; ++p1)
        {
            if (Find(p, *p1, n) != 0)
                return (size_type)(p1 - mpBegin);
        }
    }
    return npos;
}

template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::size_type basic_string<T, Allocator>::find_first_of(value_type c, size_type position) const
{
    return find(c, position);
}

template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::size_type basic_string<T, Allocator>::find_last_of(const this_type &x, size_type position) const
{
    return find_last_of(x.mpBegin, position, (size_type)(x.mpEnd - x.mpBegin));
}

template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::size_type basic_string<T, Allocator>::find_last_of(const value_type *p, size_type position) const
{
    return find_last_of(p, position, (size_type)CharStrlen(p));
}

/// The last position at or before position whose character is one of the n at p, or npos.
template <typename T, typename Allocator>
typename basic_string<T, Allocator>::size_type basic_string<T, Allocator>::find_last_of(const value_type *p, size_type position, size_type n) const
{
    const size_type nLength = (size_type)(mpEnd - mpBegin);

    if (nLength)
    {
        if (--position >= nLength)      // npos (or anything past the end) means the last character
            position = nLength - 1;
        else
            ++position;

        const value_type *const pResult = CharTypeStringRFindFirstOf(mpBegin + position + 1, mpBegin, p, p + n);

        if (pResult != mpBegin)
            return (size_type)((pResult - 1) - mpBegin);
    }
    return npos;
}

template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::size_type basic_string<T, Allocator>::find_last_of(value_type c, size_type position) const
{
    return rfind(c, position);
}

template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::size_type basic_string<T, Allocator>::find_first_not_of(const this_type &x, size_type position) const
{
    return find_first_not_of(x.mpBegin, position, (size_type)(x.mpEnd - x.mpBegin));
}

template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::size_type basic_string<T, Allocator>::find_first_not_of(const value_type *p, size_type position) const
{
    return find_first_not_of(p, position, (size_type)CharStrlen(p));
}

/// The first position at or after position whose character is none of the n at p, or npos.
template <typename T, typename Allocator>
typename basic_string<T, Allocator>::size_type basic_string<T, Allocator>::find_first_not_of(const value_type *p, size_type position, size_type n) const
{
    if (position <= (size_type)(mpEnd - mpBegin))
    {
        const const_iterator pResult = CharTypeStringFindFirstNotOf(mpBegin + position, mpEnd, p, p + n);

        if (pResult != mpEnd)
            return (size_type)(pResult - mpBegin);
    }
    return npos;
}

template <typename T, typename Allocator>
typename basic_string<T, Allocator>::size_type basic_string<T, Allocator>::find_first_not_of(value_type c, size_type position) const
{
    if (position <= (size_type)(mpEnd - mpBegin))
    {
        const const_iterator pResult = CharTypeStringFindFirstNotOf(mpBegin + position, mpEnd, &c, &c + 1);

        if (pResult != mpEnd)
            return (size_type)(pResult - mpBegin);
    }
    return npos;
}

template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::size_type basic_string<T, Allocator>::find_last_not_of(const this_type &x, size_type position) const
{
    return find_last_not_of(x.mpBegin, position, (size_type)(x.mpEnd - x.mpBegin));
}

template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::size_type basic_string<T, Allocator>::find_last_not_of(const value_type *p, size_type position) const
{
    return find_last_not_of(p, position, (size_type)CharStrlen(p));
}

/// The last position at or before position whose character is none of the n at p, or npos.
template <typename T, typename Allocator>
typename basic_string<T, Allocator>::size_type basic_string<T, Allocator>::find_last_not_of(const value_type *p, size_type position, size_type n) const
{
    const size_type nLength = (size_type)(mpEnd - mpBegin);

    if (nLength)
    {
        if (--position >= nLength)
            position = nLength - 1;
        else
            ++position;

        const value_type *const pResult = CharTypeStringRFindFirstNotOf(mpBegin + position + 1, mpBegin, p, p + n);

        if (pResult != mpBegin)
            return (size_type)((pResult - 1) - mpBegin);
    }
    return npos;
}

template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::size_type basic_string<T, Allocator>::find_last_not_of(value_type c, size_type position) const
{
    return find_last_not_of(&c, position, 1);
}

/// The characters from position, at most n of them, as a new string (with a default allocator).
// 0x82C5C478: basic_string<char,allocator>
template <typename T, typename Allocator>
inline basic_string<T, Allocator> basic_string<T, Allocator>::substr(size_type position, size_type n) const
{
    #if EASTL_ASSERT_ENABLED
        if (position > (size_type)(mpEnd - mpBegin))
            EASTL_ASSERT(!"basic_string::substr -- invalid position");
    #endif

    return this_type(mpBegin + position, mpBegin + position + eastl::min_alt(n, (size_type)(mpEnd - mpBegin) - position));
}

///////////////////////////////////////////////////////////////////////
// basic_string: comparison
///////////////////////////////////////////////////////////////////////

template <typename T, typename Allocator>
inline int basic_string<T, Allocator>::compare(const this_type &x) const
{
    return compare(mpBegin, mpEnd, x.mpBegin, x.mpEnd);
}

template <typename T, typename Allocator>
inline int basic_string<T, Allocator>::compare(size_type pos1, size_type n1, const this_type &x) const
{
    return compare(mpBegin + pos1, mpBegin + pos1 + eastl::min_alt(n1, (size_type)(mpEnd - mpBegin) - pos1), x.mpBegin, x.mpEnd);
}

template <typename T, typename Allocator>
inline int basic_string<T, Allocator>::compare(size_type pos1, size_type n1, const this_type &x, size_type pos2, size_type n2) const
{
    return compare(mpBegin + pos1, mpBegin + pos1 + eastl::min_alt(n1, (size_type)(mpEnd - mpBegin) - pos1),
                   x.mpBegin + pos2, x.mpBegin + pos2 + eastl::min_alt(n2, (size_type)(x.mpEnd - x.mpBegin) - pos2));
}

// 0x829C3348: basic_string<char,allocator>
template <typename T, typename Allocator>
inline int basic_string<T, Allocator>::compare(const value_type *p) const
{
    return compare(mpBegin, mpEnd, p, p + CharStrlen(p));
}

template <typename T, typename Allocator>
inline int basic_string<T, Allocator>::compare(size_type pos1, size_type n1, const value_type *p) const
{
    return compare(mpBegin + pos1, mpBegin + pos1 + eastl::min_alt(n1, (size_type)(mpEnd - mpBegin) - pos1), p, p + CharStrlen(p));
}

// 0x829F96D8: basic_string<char,allocator>
template <typename T, typename Allocator>
inline int basic_string<T, Allocator>::compare(size_type pos1, size_type n1, const value_type *p, size_type n2) const
{
    return compare(mpBegin + pos1, mpBegin + pos1 + eastl::min_alt(n1, (size_type)(mpEnd - mpBegin) - pos1), p, p + n2);
}

/// Compares two character ranges: by the first differing character, else the shorter first.
// 0x829C30E0: basic_string<char,allocator>
template <typename T, typename Allocator>
int basic_string<T, Allocator>::compare(const value_type *pBegin1, const value_type *pEnd1, const value_type *pBegin2, const value_type *pEnd2)
{
    const ptrdiff_t n1   = pEnd1 - pBegin1;
    const ptrdiff_t n2   = pEnd2 - pBegin2;
    const ptrdiff_t nMin = eastl::min_alt(n1, n2);
    const int       cmp  = Compare(pBegin1, pBegin2, (size_t)nMin);

    return (cmp != 0 ? cmp : (n1 < n2 ? -1 : (n1 > n2 ? 1 : 0)));
}

template <typename T, typename Allocator>
inline int basic_string<T, Allocator>::comparei(const this_type &x) const
{
    return comparei(mpBegin, mpEnd, x.mpBegin, x.mpEnd);
}

template <typename T, typename Allocator>
inline int basic_string<T, Allocator>::comparei(const value_type *p) const
{
    return comparei(mpBegin, mpEnd, p, p + CharStrlen(p));
}

/// compare, ignoring case (both sides lowered with CharToLower).
template <typename T, typename Allocator>
int basic_string<T, Allocator>::comparei(const value_type *pBegin1, const value_type *pEnd1, const value_type *pBegin2, const value_type *pEnd2)
{
    const ptrdiff_t n1   = pEnd1 - pBegin1;
    const ptrdiff_t n2   = pEnd2 - pBegin2;
    const ptrdiff_t nMin = eastl::min_alt(n1, n2);

    for (const value_type *const pEnd = pBegin1 + nMin; pBegin1 < pEnd; ++pBegin1, ++pBegin2)
    {
        const value_type c1 = CharToLower(*pBegin1);
        const value_type c2 = CharToLower(*pBegin2);

        if (c1 != c2)
            return (c1 < c2) ? -1 : 1;
    }

    return (n1 < n2 ? -1 : (n1 > n2 ? 1 : 0));
}

///////////////////////////////////////////////////////////////////////
// basic_string: extensions
///////////////////////////////////////////////////////////////////////

// 0x83844698: basic_string<char,allocator>
template <typename T, typename Allocator>
inline void basic_string<T, Allocator>::make_lower()
{
    for (pointer p = mpBegin; p < mpEnd; ++p)
       *p = (value_type)CharToLower(*p);
}

// 0x83844730: basic_string<char,allocator>
template <typename T, typename Allocator>
inline void basic_string<T, Allocator>::make_upper()
{
    for (pointer p = mpBegin; p < mpEnd; ++p)
       *p = (value_type)CharToUpper(*p);
}

/// Removes leading spaces and tabs.
template <typename T, typename Allocator>
inline void basic_string<T, Allocator>::ltrim()
{
    const value_type array[] = { ' ', '\t', 0 };
    erase(0, find_first_not_of(array));
}

/// Removes trailing spaces and tabs.
template <typename T, typename Allocator>
inline void basic_string<T, Allocator>::rtrim()
{
    const value_type array[] = { ' ', '\t', 0 };
    erase(find_last_not_of(array) + 1);
}

template <typename T, typename Allocator>
inline void basic_string<T, Allocator>::trim()
{
    ltrim();
    rtrim();
}

/// The first n characters (all of them, if there are fewer).
template <typename T, typename Allocator>
inline basic_string<T, Allocator> basic_string<T, Allocator>::left(size_type n) const
{
    const size_type nLength = length();
    if (n < nLength)
        return substr(0, n);
    return *this;
}

/// The last n characters (all of them, if there are fewer).
template <typename T, typename Allocator>
inline basic_string<T, Allocator> basic_string<T, Allocator>::right(size_type n) const
{
    const size_type nLength = length();
    if (n < nLength)
        return substr(nLength - n, n);
    return *this;
}

// 0x83744040: basic_string<char,allocator>
template <typename T, typename Allocator>
inline basic_string<T, Allocator> &basic_string<T, Allocator>::sprintf_va_list(const value_type *pFormat, va_list arguments)
{
    // Empty the string first (the old terminator stays: append_sprintf writes over it).
    mpEnd = mpBegin;

    return append_sprintf_va_list(pFormat, arguments);
}

// 0x829CCD18: basic_string<char,allocator>
template <typename T, typename Allocator>
inline basic_string<T, Allocator> &basic_string<T, Allocator>::sprintf(const value_type *pFormat, ...)
{
    va_list arguments;
    va_start(arguments, pFormat);
    mpEnd = mpBegin;    // empty the string first
    append_sprintf_va_list(pFormat, arguments);
    va_end(arguments);

    return *this;
}

/// Checks the internal invariants (for debugging).
template <typename T, typename Allocator>
inline bool basic_string<T, Allocator>::validate() const
{
    if ((mpBegin == NULL) || (mpEnd == NULL))
        return false;
    if (mpEnd < mpBegin)
        return false;
    if (mpCapacity < mpEnd)
        return false;
    return true;
}

/// How an iterator relates to the string, for debugging (see iterator_status_flag).
template <typename T, typename Allocator>
inline int basic_string<T, Allocator>::validate_iterator(const_iterator i) const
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
// basic_string: protected helpers
///////////////////////////////////////////////////////////////////////

/// Allocates n characters (n > 1: a capacity of 1 means the shared gEmptyString).
// 0x8284A0F0: basic_string<char,allocator>
// 0x83A4FE80: basic_string<char,RealmcCore::allocator>, 0x83A4FF38: basic_string<wchar_t,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::value_type *basic_string<T, Allocator>::DoAllocate(size_type n)
{
    EASTL_ASSERT(n > 1);
    return (value_type *)mAllocator.allocate(n * sizeof(value_type));
}

// 0x828497B8: basic_string<char,allocator>
// 0x83A4FCF8: basic_string<char,RealmcCore::allocator>, 0x83A4FDB0: basic_string<wchar_t,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
inline void basic_string<T, Allocator>::DoFree(value_type *p, size_type n)
{
    if (p)
        mAllocator.deallocate(p, n * sizeof(value_type));
}

/// The capacity to grow to from currentCapacity: double, but at least EASTL_STRING_INITIAL_CAPACITY.
// 0x82841AC8: basic_string<char,allocator>
// 0x83A4FF90: basic_string<wchar_t,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::size_type basic_string<T, Allocator>::GetNewCapacity(size_type currentCapacity)
{
    return (currentCapacity > EASTL_STRING_INITIAL_CAPACITY) ? (2 * currentCapacity) : EASTL_STRING_INITIAL_CAPACITY;
}

/// Points the string at the shared empty buffer.
// 0x82840BF0: basic_string<char,allocator>
// 0x83A4FC08: basic_string<wchar_t,RealmcCore::allocator>, 0x83A4FED8: basic_string<char,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
inline void basic_string<T, Allocator>::AllocateSelf()
{
    EASTL_ASSERT(gEmptyString == 0);
    mpBegin    = const_cast<value_type *>(GetEmptyString(value_type()));
    mpEnd      = mpBegin;
    mpCapacity = mpBegin + 1;   // mpCapacity == mpEnd + 1 is what marks the shared empty string
}

/// Allocates n characters (including the terminator), or uses the empty buffer for n <= 1.
// 0x829BD1B0: basic_string<char,allocator>
// 0x83A50990: basic_string<char,RealmcCore::allocator>, 0x83A50B78: basic_string<wchar_t,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
void basic_string<T, Allocator>::AllocateSelf(size_type n)
{
    #if EASTL_ASSERT_ENABLED
        if (n >= 0x40000000)
            EASTL_ASSERT(!"basic_string::AllocateSelf -- improbably large request.");
    #endif

    if (n > 1)
    {
        mpBegin    = DoAllocate(n);
        mpEnd      = mpBegin;
        mpCapacity = mpBegin + n;
    }
    else
        AllocateSelf();
}

/// Frees the buffer unless it is the shared empty one.
// 0x8284CFB8: basic_string<char,allocator>
// 0x83A50780: basic_string<char,RealmcCore::allocator>, 0x83A507A8: basic_string<wchar_t,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
inline void basic_string<T, Allocator>::DeallocateSelf()
{
    if ((mpCapacity - mpBegin) > 1)
        DoFree(mpBegin, (size_type)(mpCapacity - mpBegin));
}

/// Inserts c before p (p != end(); insert(p, c) handles end() itself).
template <typename T, typename Allocator>
typename basic_string<T, Allocator>::iterator basic_string<T, Allocator>::InsertInternal(iterator p, value_type c)
{
    iterator pNewPosition = p;

    if ((mpEnd + 1) < mpCapacity)
    {
       *(mpEnd + 1) = 0;
        memmove(p + 1, p, (size_t)(mpEnd - p) * sizeof(value_type));
       *p = c;
        ++mpEnd;
    }
    else
    {
        const size_type nOldSize = (size_type)(mpEnd - mpBegin);
        const size_type nOldCap  = (size_type)((mpCapacity - mpBegin) - 1);
        const size_type nLength  = eastl::max_alt((size_type)GetNewCapacity(nOldCap), (size_type)(nOldSize + 1)) + 1;

        iterator pNewBegin = DoAllocate(nLength);
        iterator pNewEnd   = pNewBegin;

        pNewPosition = CharStringUninitializedCopy(mpBegin, p, pNewBegin);
       *pNewPosition = c;

        pNewEnd = pNewPosition + 1;
        pNewEnd = CharStringUninitializedCopy(p, mpEnd, pNewEnd);
       *pNewEnd = 0;

        DeallocateSelf();
        mpBegin    = pNewBegin;
        mpEnd      = pNewEnd;
        mpCapacity = pNewBegin + nLength;
    }
    return pNewPosition;
}

// 0x829C41A8: basic_string<char,allocator>
// 0x83A51628: basic_string<char,RealmcCore::allocator>, 0x83A51720: basic_string<wchar_t,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
inline void basic_string<T, Allocator>::RangeInitialize(const value_type *pBegin, const value_type *pEnd)
{
    const size_type n = (size_type)(pEnd - pBegin);

    AllocateSelf(n + 1);    // + 1 for the terminator
    mpEnd = CharStringUninitializedCopy(pBegin, pEnd, mpBegin);
   *mpEnd = 0;
}

// 0x829FA058: basic_string<char,allocator>
// 0x83A52438: basic_string<wchar_t,RealmcCore::allocator> (stripped libraries)
template <typename T, typename Allocator>
inline void basic_string<T, Allocator>::RangeInitialize(const value_type *pBegin)
{
    RangeInitialize(pBegin, pBegin + CharStrlen(pBegin));
}

template <typename T, typename Allocator>
inline void basic_string<T, Allocator>::SizeInitialize(size_type n, value_type c)
{
    AllocateSelf(n + 1);    // + 1 for the terminator
    mpEnd = CharStringUninitializedFillN(mpBegin, n, c);
   *mpEnd = 0;
}

// Exceptions are disabled in this build: the length, range and argument errors assert instead.
template <typename T, typename Allocator>
inline void basic_string<T, Allocator>::ThrowLengthException() const
{
    EASTL_ASSERT(!"basic_string -- length_error");
}

template <typename T, typename Allocator>
inline void basic_string<T, Allocator>::ThrowRangeException() const
{
    EASTL_ASSERT(!"basic_string -- out of range");
}

template <typename T, typename Allocator>
inline void basic_string<T, Allocator>::ThrowInvalidArgumentException() const
{
    EASTL_ASSERT(!"basic_string -- invalid argument");
}

/// The first c in [pBegin, pEnd), or pEnd.
template <typename T, typename Allocator>
const typename basic_string<T, Allocator>::value_type *basic_string<T, Allocator>::CharTypeStringFindEnd(const value_type *pBegin, const value_type *pEnd, value_type c)
{
    const value_type *pTemp = pEnd;
    while (--pTemp >= pBegin)
    {
        if (*pTemp == c)
            return pTemp;
    }
    return pEnd;
}

/// Searching backwards from pRBegin to pREnd (pRBegin > pREnd): one past the last c, or pREnd.
template <typename T, typename Allocator>
const typename basic_string<T, Allocator>::value_type *basic_string<T, Allocator>::CharTypeStringRFind(const value_type *pRBegin, const value_type *pREnd, const value_type c)
{
    while (pRBegin > pREnd)
    {
        if (*(pRBegin - 1) == c)
            return pRBegin;
        --pRBegin;
    }
    return pREnd;
}

/// The first occurrence of [p2Begin, p2End) in [p1Begin, p1End), or p1End (also for an empty pattern).
template <typename T, typename Allocator>
const typename basic_string<T, Allocator>::value_type *basic_string<T, Allocator>::CharTypeStringSearch(const value_type *p1Begin, const value_type *p1End, const value_type *p2Begin, const value_type *p2End)
{
    if (p2Begin == p2End)
        return p1Begin;
    else if ((p2Begin + 1) == p2End)
        return eastl::find(p1Begin, p1End, *p2Begin);

    const value_type *pTemp;
    const value_type *pTemp1 = (p2Begin + 1);
    const value_type *pCurrent = p1Begin;

    while (p1Begin != p1End)
    {
        p1Begin = eastl::find(p1Begin, p1End, *p2Begin);
        if (p1Begin == p1End)
            return p1End;

        pTemp = pTemp1;
        pCurrent = p1Begin;

        if (++pCurrent == p1End)
            return p1End;

        while (*pCurrent == *pTemp)
        {
            if (++pTemp == p2End)
                return p1Begin;
            if (++pCurrent == p1End)
                return p1End;
        }

        ++p1Begin;
    }

    return p1Begin;
}

/// The last occurrence of [p2Begin, p2End) in [p1Begin, p1End), or p1End.
template <typename T, typename Allocator>
const typename basic_string<T, Allocator>::value_type *basic_string<T, Allocator>::CharTypeStringRSearch(const value_type *p1Begin, const value_type *p1End, const value_type *p2Begin, const value_type *p2End)
{
    if ((p1Begin == p1End) || (p2Begin == p2End))
        return p1End;
    if ((p2Begin + 1) == p2End)
        return CharTypeStringFindEnd(p1Begin, p1End, *p2Begin);
    if ((p2End - p2Begin) > (p1End - p1Begin))
        return p1End;

    const value_type *pSearchEnd  = (p1End - (p2End - p2Begin) + 1);
    const value_type *pCurrent1;
    const value_type *pCurrent2;

    while (pSearchEnd != p1Begin)
    {
        pCurrent1 = CharTypeStringFindEnd(p1Begin, pSearchEnd, *p2Begin);
        if (pCurrent1 == pSearchEnd)
            return p1End;

        pCurrent2 = p2Begin;
        while (*pCurrent1++ == *pCurrent2++)
        {
            if (pCurrent2 == p2End)
                return (pCurrent1 - (p2End - p2Begin));
        }

        --pSearchEnd;   // look again, before the false match
    }

    return p1End;
}

/// The first character of [p1Begin, p1End) that is in [p2Begin, p2End), or p1End.
template <typename T, typename Allocator>
const typename basic_string<T, Allocator>::value_type *basic_string<T, Allocator>::CharTypeStringFindFirstOf(const value_type *p1Begin, const value_type *p1End, const value_type *p2Begin, const value_type *p2End)
{
    for (; p1Begin != p1End; ++p1Begin)
    {
        for (const value_type *pTemp = p2Begin; pTemp != p2End; ++pTemp)
        {
            if (*p1Begin == *pTemp)
                return p1Begin;
        }
    }
    return p1End;
}

/// Searching backwards from p1RBegin to p1REnd: one past the last character in [p2Begin, p2End), or p1REnd.
template <typename T, typename Allocator>
const typename basic_string<T, Allocator>::value_type *basic_string<T, Allocator>::CharTypeStringRFindFirstOf(const value_type *p1RBegin, const value_type *p1REnd, const value_type *p2Begin, const value_type *p2End)
{
    for (; p1RBegin != p1REnd; --p1RBegin)
    {
        for (const value_type *pTemp = p2Begin; pTemp != p2End; ++pTemp)
        {
            if (*(p1RBegin - 1) == *pTemp)
                return p1RBegin;
        }
    }
    return p1REnd;
}

/// The first character of [p1Begin, p1End) that is not in [p2Begin, p2End), or p1End.
template <typename T, typename Allocator>
const typename basic_string<T, Allocator>::value_type *basic_string<T, Allocator>::CharTypeStringFindFirstNotOf(const value_type *p1Begin, const value_type *p1End, const value_type *p2Begin, const value_type *p2End)
{
    for (; p1Begin != p1End; ++p1Begin)
    {
        const value_type *pTemp;
        for (pTemp = p2Begin; pTemp != p2End; ++pTemp)
        {
            if (*p1Begin == *pTemp)
                break;
        }
        if (pTemp == p2End)
            return p1Begin;
    }
    return p1End;
}

/// Searching backwards from p1RBegin to p1REnd: one past the last character not in [p2Begin, p2End), or p1REnd.
template <typename T, typename Allocator>
const typename basic_string<T, Allocator>::value_type *basic_string<T, Allocator>::CharTypeStringRFindFirstNotOf(const value_type *p1RBegin, const value_type *p1REnd, const value_type *p2Begin, const value_type *p2End)
{
    for (; p1RBegin != p1REnd; --p1RBegin)
    {
        const value_type *pTemp;
        for (pTemp = p2Begin; pTemp != p2End; ++pTemp)
        {
            if (*(p1RBegin - 1) == *pTemp)
                break;
        }
        if (pTemp == p2End)
            return p1RBegin;
    }
    return p1REnd;
}

///////////////////////////////////////////////////////////////////////
// Global operators
///////////////////////////////////////////////////////////////////////

// The results of operator+ take the allocator of their left string operand.

// 0x82FF2470: operator+<char,fixed_vector_allocator<1,64,1,0,1,allocator> >
template <typename T, typename Allocator>
basic_string<T, Allocator> operator+(const basic_string<T, Allocator> &a, const basic_string<T, Allocator> &b)
{
    typedef typename basic_string<T, Allocator>::CtorDoNotInitialize CtorDoNotInitialize;
    CtorDoNotInitialize cDNI;
    basic_string<T, Allocator> result(cDNI, a.size() + b.size(), const_cast<basic_string<T, Allocator> &>(a).get_allocator());
    result.append(a);
    result.append(b);
    return result;
}

template <typename T, typename Allocator>
basic_string<T, Allocator> operator+(const typename basic_string<T, Allocator>::value_type *p, const basic_string<T, Allocator> &b)
{
    typedef typename basic_string<T, Allocator>::CtorDoNotInitialize CtorDoNotInitialize;
    CtorDoNotInitialize cDNI;
    const typename basic_string<T, Allocator>::size_type n = (typename basic_string<T, Allocator>::size_type)CharStrlen(p);
    basic_string<T, Allocator> result(cDNI, n + b.size(), const_cast<basic_string<T, Allocator> &>(b).get_allocator());
    result.append(p, p + n);
    result.append(b);
    return result;
}

template <typename T, typename Allocator>
basic_string<T, Allocator> operator+(typename basic_string<T, Allocator>::value_type c, const basic_string<T, Allocator> &b)
{
    typedef typename basic_string<T, Allocator>::CtorDoNotInitialize CtorDoNotInitialize;
    CtorDoNotInitialize cDNI;
    basic_string<T, Allocator> result(cDNI, 1 + b.size(), const_cast<basic_string<T, Allocator> &>(b).get_allocator());
    result.push_back(c);
    result.append(b);
    return result;
}

// 0x82FF2398: operator+<char,fixed_vector_allocator<1,64,1,0,1,allocator> >
template <typename T, typename Allocator>
basic_string<T, Allocator> operator+(const basic_string<T, Allocator> &a, const typename basic_string<T, Allocator>::value_type *p)
{
    typedef typename basic_string<T, Allocator>::CtorDoNotInitialize CtorDoNotInitialize;
    CtorDoNotInitialize cDNI;
    const typename basic_string<T, Allocator>::size_type n = (typename basic_string<T, Allocator>::size_type)CharStrlen(p);
    basic_string<T, Allocator> result(cDNI, a.size() + n, const_cast<basic_string<T, Allocator> &>(a).get_allocator());
    result.append(a);
    result.append(p, p + n);
    return result;
}

template <typename T, typename Allocator>
basic_string<T, Allocator> operator+(const basic_string<T, Allocator> &a, typename basic_string<T, Allocator>::value_type c)
{
    typedef typename basic_string<T, Allocator>::CtorDoNotInitialize CtorDoNotInitialize;
    CtorDoNotInitialize cDNI;
    basic_string<T, Allocator> result(cDNI, a.size() + 1, const_cast<basic_string<T, Allocator> &>(a).get_allocator());
    result.append(a);
    result.push_back(c);
    return result;
}

// 0x82C3A3F8: operator==<char,allocator>
template <typename T, typename Allocator>
inline bool operator==(const basic_string<T, Allocator> &a, const basic_string<T, Allocator> &b)
{
    return ((a.size() == b.size()) && (Compare(a.data(), b.data(), (size_t)a.size()) == 0));
}

// 0x82F5ACA8: operator==<char,xcore::eastl_alloc<39> >
template <typename T, typename Allocator>
inline bool operator==(const typename basic_string<T, Allocator>::value_type *p, const basic_string<T, Allocator> &b)
{
    typedef typename basic_string<T, Allocator>::size_type size_type;
    const size_type n = (size_type)CharStrlen(p);
    return ((n == b.size()) && (Compare(p, b.data(), (size_t)n) == 0));
}

// 0x829EDB10: operator==<char,allocator>
template <typename T, typename Allocator>
inline bool operator==(const basic_string<T, Allocator> &a, const typename basic_string<T, Allocator>::value_type *p)
{
    typedef typename basic_string<T, Allocator>::size_type size_type;
    const size_type n = (size_type)CharStrlen(p);
    return ((a.size() == n) && (Compare(a.data(), p, (size_t)n) == 0));
}

template <typename T, typename Allocator>
inline bool operator!=(const basic_string<T, Allocator> &a, const basic_string<T, Allocator> &b)
{
    return !(a == b);
}

template <typename T, typename Allocator>
inline bool operator!=(const typename basic_string<T, Allocator>::value_type *p, const basic_string<T, Allocator> &b)
{
    return !(p == b);
}

// 0x82AA52C8: operator!=<char,fixed_vector_allocator<1,64,1,0,0,xcore::eastl_allocator<9,1> > >
template <typename T, typename Allocator>
inline bool operator!=(const basic_string<T, Allocator> &a, const typename basic_string<T, Allocator>::value_type *p)
{
    return !(a == p);
}

// 0x82FEAFD8: operator< <char,allocator>
template <typename T, typename Allocator>
inline bool operator<(const basic_string<T, Allocator> &a, const basic_string<T, Allocator> &b)
{
    return basic_string<T, Allocator>::compare(a.begin(), a.end(), b.begin(), b.end()) < 0;
}

template <typename T, typename Allocator>
inline bool operator<(const typename basic_string<T, Allocator>::value_type *p, const basic_string<T, Allocator> &b)
{
    typedef typename basic_string<T, Allocator>::size_type size_type;
    const size_type n = (size_type)CharStrlen(p);
    return basic_string<T, Allocator>::compare(p, p + n, b.begin(), b.end()) < 0;
}

template <typename T, typename Allocator>
inline bool operator<(const basic_string<T, Allocator> &a, const typename basic_string<T, Allocator>::value_type *p)
{
    typedef typename basic_string<T, Allocator>::size_type size_type;
    const size_type n = (size_type)CharStrlen(p);
    return basic_string<T, Allocator>::compare(a.begin(), a.end(), p, p + n) < 0;
}

template <typename T, typename Allocator>
inline bool operator>(const basic_string<T, Allocator> &a, const basic_string<T, Allocator> &b)
{
    return b < a;
}

template <typename T, typename Allocator>
inline bool operator>(const typename basic_string<T, Allocator>::value_type *p, const basic_string<T, Allocator> &b)
{
    return b < p;
}

template <typename T, typename Allocator>
inline bool operator>(const basic_string<T, Allocator> &a, const typename basic_string<T, Allocator>::value_type *p)
{
    return p < a;
}

template <typename T, typename Allocator>
inline bool operator<=(const basic_string<T, Allocator> &a, const basic_string<T, Allocator> &b)
{
    return !(b < a);
}

template <typename T, typename Allocator>
inline bool operator<=(const typename basic_string<T, Allocator>::value_type *p, const basic_string<T, Allocator> &b)
{
    return !(b < p);
}

template <typename T, typename Allocator>
inline bool operator<=(const basic_string<T, Allocator> &a, const typename basic_string<T, Allocator>::value_type *p)
{
    return !(p < a);
}

template <typename T, typename Allocator>
inline bool operator>=(const basic_string<T, Allocator> &a, const basic_string<T, Allocator> &b)
{
    return !(a < b);
}

template <typename T, typename Allocator>
inline bool operator>=(const typename basic_string<T, Allocator>::value_type *p, const basic_string<T, Allocator> &b)
{
    return !(p < b);
}

template <typename T, typename Allocator>
inline bool operator>=(const basic_string<T, Allocator> &a, const typename basic_string<T, Allocator>::value_type *p)
{
    return !(a < p);
}

template <typename T, typename Allocator>
inline void swap(basic_string<T, Allocator> &a, basic_string<T, Allocator> &b)
{
    a.swap(b);
}

/// Strings hash by content (FNV-1 over the characters), for hash_map and hash_set.
template <typename T, typename Allocator>
struct hash<basic_string<T, Allocator> >
{
    // 0x82FE91C0: hash<basic_string<char,allocator> >
    size_t operator()(const basic_string<T, Allocator> &s) const
    {
        const unsigned char *p = (const unsigned char *)s.c_str();
        unsigned int c, result = 2166136261U;       // FNV offset basis
        while ((c = *p++) != 0)
            result = (result * 16777619) ^ c;     // FNV prime
        return (size_t)result;
    }
};

typedef basic_string<char>    string;
typedef basic_string<wchar_t> wstring;

} // namespace eastl

#endif // EASTL_STRING_H
