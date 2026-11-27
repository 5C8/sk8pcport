// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PlasmaSDK's EASTL (namespace plasma_eastl): basic_string, a string with the std::basic_string
/// interface plus a few extensions (sprintf, make_lower, trim, left/right, comparei). The
/// characters are stored contiguously and always 0-terminated; mpCapacity counts the terminator,
/// so an empty string can share the static gEmptyString instead of allocating
/// (mpCapacity == mpBegin + 1 marks that case).
///
/// This EASTL is older than the game's (EASTL/string.h), whose code this file otherwise shares:
/// the char helpers call the C library (memcmp, strlen, memcpy), set_capacity shrinks through
/// resize and a copy of the string, empty strings point at gEmptyString directly, and there are
/// no range-check asserts. PlasmaSDK is a debug build (no inlining), so every member it uses is
/// a function of its own in the binary; the members it never uses have no code there and follow
/// the game's version.

#ifndef PLASMA_EASTL_STRING_H
#define PLASMA_EASTL_STRING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eastl/internal/config.h"
#include "eastl/allocator.h"
#include "eastl/algorithm.h"
#include "eastl/iterator.h"

#include <ctype.h>
#include <stdarg.h>
#include <stddef.h>
#include <string.h>
#include <wctype.h>

///////////////////////////////////////////////////////////////////////
// Configuration
//
// The macros carry the PLASMA_ prefix of the include guards: the game's EASTL defines the
// unprefixed ones, and both EASTLs can be included in the same translation unit.
///////////////////////////////////////////////////////////////////////

/// PLASMA_EASTL_STRING_INITIAL_CAPACITY: the capacity a string first grows to.
#ifndef PLASMA_EASTL_STRING_INITIAL_CAPACITY
    #define PLASMA_EASTL_STRING_INITIAL_CAPACITY 8
#endif

/// PLASMA_EASTL_BASIC_STRING_DEFAULT_NAME: the name of a string's allocator when it is given none.
#ifndef PLASMA_EASTL_BASIC_STRING_DEFAULT_NAME
    #define PLASMA_EASTL_BASIC_STRING_DEFAULT_NAME "EASTL basic_string"
#endif

#ifndef PLASMA_EASTL_BASIC_STRING_DEFAULT_ALLOCATOR
    #define PLASMA_EASTL_BASIC_STRING_DEFAULT_ALLOCATOR allocator_type(PLASMA_EASTL_BASIC_STRING_DEFAULT_NAME)
#endif

/// The application provides the formatting functions (the game's scaffold string.cpp does).
int Vsnprintf8(char *pDestination, size_t n, const char *pFormat, va_list arguments);
int Vsnprintf16(wchar_t *pDestination, size_t n, const wchar_t *pFormat, va_list arguments);

namespace plasma_eastl {

/// The shared buffer of every empty string: always 0, so that an empty string's c_str() is "".
extern unsigned int gEmptyString;

///////////////////////////////////////////////////////////////////////
// Character helpers, overloaded for char and wchar_t
///////////////////////////////////////////////////////////////////////

inline int Vsnprintf(char *pDestination, size_t n, const char *pFormat, va_list arguments)
    { return Vsnprintf8(pDestination, n, pFormat, arguments); }

inline int Vsnprintf(wchar_t *pDestination, size_t n, const wchar_t *pFormat, va_list arguments)
    { return Vsnprintf16(pDestination, n, pFormat, arguments); }

inline char CharToLower(char c)
    { return (char)tolower((unsigned char)c); }

inline wchar_t CharToLower(wchar_t c)
    { return (wchar_t)towlower(c); }

inline char CharToUpper(char c)
    { return (char)toupper((unsigned char)c); }

inline wchar_t CharToUpper(wchar_t c)
    { return (wchar_t)towupper(c); }

/// Compares n characters as unsigned values: < 0, 0 or > 0 as p1 orders before, with or after p2.
// 0x83286780
inline int Compare(const char *p1, const char *p2, size_t n)
{
    return memcmp(p1, p2, n);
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

// 0x8327C730
inline size_t CharStrlen(const char *p)
{
    return strlen(p);
}

inline size_t CharStrlen(const wchar_t *p)
{
    const wchar_t *pCurrent = p;
    while (*pCurrent)
        ++pCurrent;
    return (size_t)(pCurrent - p);
}

/// Copies [pSource, pSourceEnd) to pDestination (the ranges must not overlap); returns the end of
/// the copy.
// 0x83288270: CharStringUninitializedCopy<char>
template <typename T>
inline T *CharStringUninitializedCopy(const T *pSource, const T *pSourceEnd, T *pDestination)
{
    memcpy(pDestination, pSource, (size_t)(pSourceEnd - pSource) * sizeof(T));
    return pDestination + (pSourceEnd - pSource);
}

/// Sets the n characters at pDestination to c; returns the end of the range.
// 0x83289DD8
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
///  - Positions and iterators are not range-checked (this EASTL predates those asserts); the
///    Throw*Exception helpers assert (see PLASMA_EASTL_ASSERT) rather than throw.
///
template <typename T, typename Allocator = allocator>
class basic_string
{
public:
    typedef basic_string<T, Allocator>                     this_type;
    typedef T                                              value_type;
    typedef T *                                            pointer;
    typedef const T *                                      const_pointer;
    typedef T &                                            reference;
    typedef const T &                                      const_reference;
    typedef T *                                            iterator;           // a plain pointer: some algorithms are faster with them
    typedef const T *                                      const_iterator;
    typedef plasma_eastl::reverse_iterator<iterator>       reverse_iterator;
    typedef plasma_eastl::reverse_iterator<const_iterator> const_reverse_iterator;
    typedef size_t                                         size_type;
    typedef ptrdiff_t                                      difference_type;
    typedef Allocator                                      allocator_type;

    /// Constructor tags: CtorDoNotInitialize selects the constructor that allocates without
    /// initializing, CtorSprintf the one that takes printf-style arguments. Being types, they
    /// cannot collide with any other constructor's arguments.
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
    basic_string(const allocator_type &allocator = PLASMA_EASTL_BASIC_STRING_DEFAULT_ALLOCATOR);
    basic_string(const this_type &x, size_type position, size_type n = npos);
    basic_string(const value_type *p, size_type n, const allocator_type &allocator = PLASMA_EASTL_BASIC_STRING_DEFAULT_ALLOCATOR);
    basic_string(const value_type *p, const allocator_type &allocator = PLASMA_EASTL_BASIC_STRING_DEFAULT_ALLOCATOR);
    basic_string(size_type n, value_type c, const allocator_type &allocator = PLASMA_EASTL_BASIC_STRING_DEFAULT_ALLOCATOR);
    basic_string(const this_type &x);
    basic_string(const value_type *pBegin, const value_type *pEnd, const allocator_type &allocator = PLASMA_EASTL_BASIC_STRING_DEFAULT_ALLOCATOR);
    basic_string(CtorDoNotInitialize, size_type n, const allocator_type &allocator = PLASMA_EASTL_BASIC_STRING_DEFAULT_ALLOCATOR);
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

// 0x8327C650: basic_string<char,allocator> (and 7 others)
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
    RangeInitialize(x.mpBegin + position, x.mpBegin + position + plasma_eastl::min_alt(n, (size_type)(x.mpEnd - x.mpBegin) - position));
}

template <typename T, typename Allocator>
inline basic_string<T, Allocator>::basic_string(const value_type *p, size_type n, const allocator_type &allocator)
    : mpBegin(NULL), mpEnd(NULL), mpCapacity(NULL), mAllocator(allocator)
{
    RangeInitialize(p, p + n);
}

// 0x832AC8C0: basic_string<char,allocator>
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

// 0x83285AE8: basic_string<char,allocator> (and 2 others)
template <typename T, typename Allocator>
inline basic_string<T, Allocator>::basic_string(const this_type &x)
    : mpBegin(NULL), mpEnd(NULL), mpCapacity(NULL), mAllocator(x.mAllocator)
{
    RangeInitialize(x.mpBegin, x.mpEnd);
}

template <typename T, typename Allocator>
inline basic_string<T, Allocator>::basic_string(const value_type *pBegin, const value_type *pEnd, const allocator_type &allocator)
    : mpBegin(NULL), mpEnd(NULL), mpCapacity(NULL), mAllocator(allocator)
{
    RangeInitialize(pBegin, pEnd);
}

/// Allocates room for n characters (plus the terminator) and leaves the string empty.
template <typename T, typename Allocator>
inline basic_string<T, Allocator>::basic_string(CtorDoNotInitialize, size_type n, const allocator_type &allocator)
    : mpBegin(NULL), mpEnd(NULL), mpCapacity(NULL), mAllocator(allocator)
{
    AllocateSelf(n + 1);
    *mpEnd = 0;
}

/// Makes the string the printf-style formatting of pFormat and the arguments after it.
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

// 0x8327C6C0: basic_string<char,allocator> (and 7 others)
template <typename T, typename Allocator>
inline basic_string<T, Allocator>::~basic_string()
{
    DeallocateSelf();
}

///////////////////////////////////////////////////////////////////////
// basic_string: allocator, raw access, iteration, size
///////////////////////////////////////////////////////////////////////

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

template <typename T, typename Allocator>
inline const typename basic_string<T, Allocator>::value_type *basic_string<T, Allocator>::data() const
{
    return mpBegin;
}

// 0x8327C760: basic_string<char,allocator> (and 7 others)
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

// 0x832DA980: basic_string<char,allocator> (and 4 others)
template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::const_iterator basic_string<T, Allocator>::begin() const
{
    return mpBegin;
}

// 0x832DA9B0: basic_string<char,allocator> (and 4 others)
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

// 0x8327C790: basic_string<char,allocator>
template <typename T, typename Allocator>
inline bool basic_string<T, Allocator>::empty() const
{
    return (mpEnd == mpBegin);
}

// 0x8327E460: basic_string<char,fixed_vector_allocator<1,256,1,0,1> >
template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::size_type basic_string<T, Allocator>::size() const
{
    return (size_type)(mpEnd - mpBegin);
}

// 0x8327D1D8: basic_string<char,fixed_vector_allocator<1,64,1,0,1> > (and 1 other)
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

// 0x8327E4A0: basic_string<char,fixed_vector_allocator<1,256,1,0,1> >
template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::size_type basic_string<T, Allocator>::capacity() const
{
    return (size_type)((mpCapacity - mpBegin) - 1);   // the terminator's room does not count
}

///////////////////////////////////////////////////////////////////////
// basic_string: element access
///////////////////////////////////////////////////////////////////////

// Unchecked: n == size() refers to the trailing 0, and at() checks no more than operator[].
// 0x832D20D0: basic_string<char,fixed_vector_allocator<1,64,1,0,1> >
template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::const_reference basic_string<T, Allocator>::operator[](size_type n) const
{
    return mpBegin[n];
}

// 0x832D0A58: basic_string<char,fixed_vector_allocator<1,128,1,0,1> > (and 1 other)
template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::reference basic_string<T, Allocator>::operator[](size_type n)
{
    return mpBegin[n];
}

template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::const_reference basic_string<T, Allocator>::at(size_type n) const
{
    return mpBegin[n];
}

template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::reference basic_string<T, Allocator>::at(size_type n)
{
    return mpBegin[n];
}

template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::reference basic_string<T, Allocator>::front()
{
    return *mpBegin;
}

template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::const_reference basic_string<T, Allocator>::front() const
{
    return *mpBegin;
}

template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::reference basic_string<T, Allocator>::back()
{
    return *(mpEnd - 1);
}

template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::const_reference basic_string<T, Allocator>::back() const
{
    return *(mpEnd - 1);
}

///////////////////////////////////////////////////////////////////////
// basic_string: assignment
///////////////////////////////////////////////////////////////////////

// 0x83289C50: basic_string<char,allocator> (and 2 others)
template <typename T, typename Allocator>
inline basic_string<T, Allocator> &basic_string<T, Allocator>::operator=(const this_type &x)
{
    if (&x != this)
        assign(x.mpBegin, x.mpEnd);
    return *this;
}

// 0x8327C6E8: basic_string<char,allocator>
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
// 0x83285E98: basic_string<char,allocator> (and 2 others)
template <typename T, typename Allocator>
inline void basic_string<T, Allocator>::swap(this_type &x)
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
inline basic_string<T, Allocator> &basic_string<T, Allocator>::assign(const this_type &x)
{
    return assign(x.mpBegin, x.mpEnd);
}

template <typename T, typename Allocator>
inline basic_string<T, Allocator> &basic_string<T, Allocator>::assign(const this_type &x, size_type position, size_type n)
{
    return assign(x.mpBegin + position, x.mpBegin + position + plasma_eastl::min_alt(n, (size_type)(x.mpEnd - x.mpBegin) - position));
}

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

/// Replaces the contents with [pBegin, pEnd): the part that fits over the current characters is
/// copied there (memcpy, so the source should not overlap them), then the rest is erased or
/// appended.
// 0x83281270: basic_string<char,allocator> (and 2 others)
template <typename T, typename Allocator>
basic_string<T, Allocator> &basic_string<T, Allocator>::assign(const value_type *pBegin, const value_type *pEnd)
{
    const ptrdiff_t n = pEnd - pBegin;

    if ((size_type)n <= (size_type)(mpEnd - mpBegin))
    {
        memcpy(mpBegin, pBegin, (size_t)n * sizeof(value_type));
        erase(mpBegin + n, mpEnd);
    }
    else
    {
        memcpy(mpBegin, pBegin, (size_t)(mpEnd - mpBegin) * sizeof(value_type));
        append(pBegin + (size_type)(mpEnd - mpBegin), pEnd);
    }
    return *this;
}

///////////////////////////////////////////////////////////////////////
// basic_string: size and capacity
///////////////////////////////////////////////////////////////////////

template <typename T, typename Allocator>
void basic_string<T, Allocator>::resize(size_type n, value_type c)
{
    const size_type s = (size_type)(mpEnd - mpBegin);

    if (n < s)
        erase(mpBegin + n, mpEnd);
    else if (n > s)
        append(n - s, c);
}

// 0x83285B68: basic_string<char,allocator> (and 2 others)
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
// 0x8327C7D8: basic_string<char,allocator> (and 2 others)
template <typename T, typename Allocator>
void basic_string<T, Allocator>::reserve(size_type n)
{
    n = plasma_eastl::max_alt(n, (size_type)(mpEnd - mpBegin)) + 1;    // never less than the contents; + 1 for the terminator

    if (n > (size_type)(mpCapacity - mpBegin))
        set_capacity(n);
}

/// Reallocates to exactly n characters of room (n includes the terminator here; reserve adds
/// it). npos, or anything no larger than the contents, shrinks the allocation to fit them.
// 0x83281130: basic_string<char,allocator> (and 2 others)
template <typename T, typename Allocator>
void basic_string<T, Allocator>::set_capacity(size_type n)
{
    if ((n == npos) || (n <= (size_type)(mpEnd - mpBegin)))    // the user wants to reduce the capacity
    {
        if (n < (size_type)(mpEnd - mpBegin))
            resize(n);

        this_type temp(*this);  // an exactly sized copy; the old buffer goes with temp
        swap(temp);
    }
    else
    {
        pointer pNewBegin = DoAllocate(n);
        pointer pNewEnd   = pNewBegin;

        pNewEnd = CharStringUninitializedCopy(mpBegin, mpEnd, pNewBegin);
       *pNewEnd = 0;

        DeallocateSelf();
        mpBegin    = pNewBegin;
        mpEnd      = pNewEnd;
        mpCapacity = pNewBegin + n;
    }
}

// 0x832CFC68: basic_string<char,allocator> (and 5 others)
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

// 0x83281630: basic_string<char,fixed_vector_allocator<1,65,1,0,0> > (and 4 others)
template <typename T, typename Allocator>
inline basic_string<T, Allocator> &basic_string<T, Allocator>::append(const this_type &x)
{
    return append(x.mpBegin, x.mpEnd);
}

template <typename T, typename Allocator>
inline basic_string<T, Allocator> &basic_string<T, Allocator>::append(const this_type &x, size_type position, size_type n)
{
    return append(x.mpBegin + position, x.mpBegin + position + plasma_eastl::min_alt(n, (size_type)(x.mpEnd - x.mpBegin) - position));
}

template <typename T, typename Allocator>
inline basic_string<T, Allocator> &basic_string<T, Allocator>::append(const value_type *p, size_type n)
{
    return append(p, p + n);
}

// 0x832CFCC0: basic_string<char,allocator> (and 7 others)
template <typename T, typename Allocator>
inline basic_string<T, Allocator> &basic_string<T, Allocator>::append(const value_type *p)
{
    return append(p, p + CharStrlen(p));
}

// 0x83289CA8: basic_string<char,allocator> (and 2 others)
template <typename T, typename Allocator>
basic_string<T, Allocator> &basic_string<T, Allocator>::append(size_type n, value_type c)
{
    const size_type s         = (size_type)(mpEnd - mpBegin);
    const size_type nCapacity = (size_type)((mpCapacity - mpBegin) - 1);

    if ((s + n) > nCapacity)
        reserve(plasma_eastl::max_alt((size_type)GetNewCapacity(nCapacity), (size_type)(s + n)));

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
// 0x83285C10: basic_string<char,allocator> (and 7 others)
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
            const size_type nLength = plasma_eastl::max_alt((size_type)GetNewCapacity(nCapacity), (size_type)(nOldSize + n)) + 1;   // + 1 for the terminator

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
template <typename T, typename Allocator>
basic_string<T, Allocator> &basic_string<T, Allocator>::append_sprintf_va_list(const value_type *pFormat, va_list arguments)
{
    const size_type nInitialSize = (size_type)(mpEnd - mpBegin);
    int nReturnValue;

    // The shared empty string has no room at all: writing even a terminator to it would break it.
    if (mpBegin == (value_type *)&gEmptyString)
        nReturnValue = plasma_eastl::Vsnprintf(mpEnd, 0, pFormat, arguments);
    else
        nReturnValue = plasma_eastl::Vsnprintf(mpEnd, (size_t)(mpCapacity - mpEnd), pFormat, arguments);

    if (nReturnValue >= (int)(mpCapacity - mpEnd))     // C99: the needed length, which did not fit
    {
        resize(nInitialSize + nReturnValue);
        nReturnValue = plasma_eastl::Vsnprintf(mpBegin + nInitialSize, (size_t)(nReturnValue + 1), pFormat, arguments);   // + 1: the size includes the terminator
    }
    else if (nReturnValue < 0)                          // C89 extension: grow until it fits
    {
        // - 1 because resize adds one for the terminator, keeping the allocations on block sizes.
        size_type n = plasma_eastl::max_alt((size_type)(PLASMA_EASTL_STRING_INITIAL_CAPACITY - 1), (size_type)(size() * 2));

        for (; (nReturnValue < 0) && (n < 1000000); n *= 2)
        {
            resize(n);
            nReturnValue = plasma_eastl::Vsnprintf(mpBegin + nInitialSize, (size_t)(n - nInitialSize + 1), pFormat, arguments);
        }
    }

    if (nReturnValue >= 0)
        mpEnd = mpBegin + nInitialSize + nReturnValue;  // the logic above guarantees mpEnd <= mpCapacity

    return *this;
}

template <typename T, typename Allocator>
basic_string<T, Allocator> &basic_string<T, Allocator>::append_sprintf(const value_type *pFormat, ...)
{
    va_list arguments;
    va_start(arguments, pFormat);
    append_sprintf_va_list(pFormat, arguments);
    va_end(arguments);

    return *this;
}

// 0x832D2110: basic_string<char,fixed_vector_allocator<1,64,1,0,1> >
template <typename T, typename Allocator>
inline void basic_string<T, Allocator>::push_back(value_type c)
{
    if ((mpEnd + 1) == mpCapacity)  // full (the last slot is the terminator's)
        reserve(plasma_eastl::max_alt(GetNewCapacity((size_type)((mpCapacity - mpBegin) - 1)), (size_type)(mpEnd - mpBegin) + 1));
   *mpEnd++ = c;
   *mpEnd   = 0;
}

template <typename T, typename Allocator>
inline void basic_string<T, Allocator>::pop_back()
{
    mpEnd[-1] = value_type(0);
    --mpEnd;
}

///////////////////////////////////////////////////////////////////////
// basic_string: insert
///////////////////////////////////////////////////////////////////////

template <typename T, typename Allocator>
basic_string<T, Allocator> &basic_string<T, Allocator>::insert(size_type position, const this_type &x)
{
    insert(mpBegin + position, x.mpBegin, x.mpEnd);
    return *this;
}

template <typename T, typename Allocator>
basic_string<T, Allocator> &basic_string<T, Allocator>::insert(size_type position, const this_type &x, size_type beg, size_type n)
{
    const size_type nLength = plasma_eastl::min_alt(n, (size_type)(x.mpEnd - x.mpBegin) - beg);
    insert(mpBegin + position, x.mpBegin + beg, x.mpBegin + beg + nLength);
    return *this;
}

template <typename T, typename Allocator>
basic_string<T, Allocator> &basic_string<T, Allocator>::insert(size_type position, const value_type *p, size_type n)
{
    insert(mpBegin + position, p, p + n);
    return *this;
}

template <typename T, typename Allocator>
basic_string<T, Allocator> &basic_string<T, Allocator>::insert(size_type position, const value_type *p)
{
    insert(mpBegin + position, p, p + CharStrlen(p));
    return *this;
}

template <typename T, typename Allocator>
basic_string<T, Allocator> &basic_string<T, Allocator>::insert(size_type position, size_type n, value_type c)
{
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
            const size_type nLength  = plasma_eastl::max_alt((size_type)GetNewCapacity(nOldCap), (size_type)(nOldSize + n)) + 1;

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
                nLength = plasma_eastl::max_alt((size_type)GetNewCapacity(nOldCap), (size_type)(nOldSize + n)) + 1;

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

template <typename T, typename Allocator>
inline basic_string<T, Allocator> &basic_string<T, Allocator>::erase(size_type position, size_type n)
{
    erase(mpBegin + position, mpBegin + position + plasma_eastl::min_alt(n, (size_type)(mpEnd - mpBegin) - position));
    return *this;
}

template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::iterator basic_string<T, Allocator>::erase(iterator p)
{
    memmove(p, p + 1, (size_t)(mpEnd - p) * sizeof(value_type));   // the rest, with its terminator
    --mpEnd;
    return p;
}

// 0x83285E00: basic_string<char,allocator> (and 2 others)
template <typename T, typename Allocator>
typename basic_string<T, Allocator>::iterator basic_string<T, Allocator>::erase(iterator pBegin, iterator pEnd)
{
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
    const size_type nLength = plasma_eastl::min_alt(n, (size_type)(mpEnd - mpBegin) - position);
    return replace(mpBegin + position, mpBegin + position + nLength, x.mpBegin, x.mpEnd);
}

template <typename T, typename Allocator>
basic_string<T, Allocator> &basic_string<T, Allocator>::replace(size_type pos1, size_type n1, const this_type &x, size_type pos2, size_type n2)
{
    const size_type nLength1 = plasma_eastl::min_alt(n1, (size_type)(mpEnd - mpBegin) - pos1);
    const size_type nLength2 = plasma_eastl::min_alt(n2, (size_type)(x.mpEnd - x.mpBegin) - pos2);
    return replace(mpBegin + pos1, mpBegin + pos1 + nLength1, x.mpBegin + pos2, x.mpBegin + pos2 + nLength2);
}

template <typename T, typename Allocator>
basic_string<T, Allocator> &basic_string<T, Allocator>::replace(size_type position, size_type n1, const value_type *p, size_type n2)
{
    const size_type nLength = plasma_eastl::min_alt(n1, (size_type)(mpEnd - mpBegin) - position);
    return replace(mpBegin + position, mpBegin + position + nLength, p, p + n2);
}

template <typename T, typename Allocator>
basic_string<T, Allocator> &basic_string<T, Allocator>::replace(size_type position, size_type n1, const value_type *p)
{
    const size_type nLength = plasma_eastl::min_alt(n1, (size_type)(mpEnd - mpBegin) - position);
    return replace(mpBegin + position, mpBegin + position + nLength, p, p + CharStrlen(p));
}

template <typename T, typename Allocator>
basic_string<T, Allocator> &basic_string<T, Allocator>::replace(size_type position, size_type n1, size_type n2, value_type c)
{
    const size_type nLength = plasma_eastl::min_alt(n1, (size_type)(mpEnd - mpBegin) - position);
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
    const size_type nLength = plasma_eastl::min_alt(n, (size_type)(mpEnd - mpBegin) - position);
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

template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::size_type basic_string<T, Allocator>::find(const value_type *p, size_type position) const
{
    return find(p, position, (size_type)CharStrlen(p));
}

/// The first position at or after position where the n characters at p occur, or npos. An empty
/// pattern is found at position itself (when position is within the string).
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

template <typename T, typename Allocator>
typename basic_string<T, Allocator>::size_type basic_string<T, Allocator>::find(value_type c, size_type position) const
{
    if (position < (size_type)(mpEnd - mpBegin))
    {
        const const_iterator pResult = plasma_eastl::find(mpBegin + position, mpEnd, c);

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
            const const_iterator pEnd    = mpBegin + plasma_eastl::min_alt(nLength - n, position) + n;
            const const_iterator pResult = CharTypeStringRSearch(mpBegin, pEnd, p, p + n);

            if (pResult != pEnd)
                return (size_type)(pResult - mpBegin);
        }
        else
            return plasma_eastl::min_alt(nLength, position);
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
        const const_reverse_iterator pResult = plasma_eastl::find(const_reverse_iterator(mpBegin + position + 1), pEnd, c);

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

template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::size_type basic_string<T, Allocator>::find_first_of(const value_type *p, size_type position) const
{
    return find_first_of(p, position, (size_type)CharStrlen(p));
}

/// The first position at or after position whose character is one of the n at p, or npos.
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
template <typename T, typename Allocator>
inline basic_string<T, Allocator> basic_string<T, Allocator>::substr(size_type position, size_type n) const
{
    return this_type(mpBegin + position, mpBegin + position + plasma_eastl::min_alt(n, (size_type)(mpEnd - mpBegin) - position));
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
    return compare(mpBegin + pos1, mpBegin + pos1 + plasma_eastl::min_alt(n1, (size_type)(mpEnd - mpBegin) - pos1), x.mpBegin, x.mpEnd);
}

template <typename T, typename Allocator>
inline int basic_string<T, Allocator>::compare(size_type pos1, size_type n1, const this_type &x, size_type pos2, size_type n2) const
{
    return compare(mpBegin + pos1, mpBegin + pos1 + plasma_eastl::min_alt(n1, (size_type)(mpEnd - mpBegin) - pos1),
                   x.mpBegin + pos2, x.mpBegin + pos2 + plasma_eastl::min_alt(n2, (size_type)(x.mpEnd - x.mpBegin) - pos2));
}

// 0x832CFD08: basic_string<char,allocator>
template <typename T, typename Allocator>
inline int basic_string<T, Allocator>::compare(const value_type *p) const
{
    return compare(mpBegin, mpEnd, p, p + CharStrlen(p));
}

template <typename T, typename Allocator>
inline int basic_string<T, Allocator>::compare(size_type pos1, size_type n1, const value_type *p) const
{
    return compare(mpBegin + pos1, mpBegin + pos1 + plasma_eastl::min_alt(n1, (size_type)(mpEnd - mpBegin) - pos1), p, p + CharStrlen(p));
}

template <typename T, typename Allocator>
inline int basic_string<T, Allocator>::compare(size_type pos1, size_type n1, const value_type *p, size_type n2) const
{
    return compare(mpBegin + pos1, mpBegin + pos1 + plasma_eastl::min_alt(n1, (size_type)(mpEnd - mpBegin) - pos1), p, p + n2);
}

/// Compares two character ranges: by the first differing character, else the shorter first.
// 0x832D5260: basic_string<char,allocator> (and 4 others)
template <typename T, typename Allocator>
int basic_string<T, Allocator>::compare(const value_type *pBegin1, const value_type *pEnd1, const value_type *pBegin2, const value_type *pEnd2)
{
    const ptrdiff_t n1   = pEnd1 - pBegin1;
    const ptrdiff_t n2   = pEnd2 - pBegin2;
    const ptrdiff_t nMin = plasma_eastl::min_alt(n1, n2);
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
    const ptrdiff_t nMin = plasma_eastl::min_alt(n1, n2);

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

template <typename T, typename Allocator>
inline void basic_string<T, Allocator>::make_lower()
{
    for (pointer p = mpBegin; p < mpEnd; ++p)
       *p = (value_type)CharToLower(*p);
}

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

template <typename T, typename Allocator>
inline basic_string<T, Allocator> &basic_string<T, Allocator>::sprintf_va_list(const value_type *pFormat, va_list arguments)
{
    // Empty the string first (the old terminator stays: append_sprintf writes over it).
    mpEnd = mpBegin;

    return append_sprintf_va_list(pFormat, arguments);
}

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
// 0x83285F70: basic_string<char,allocator> (and 7 others)
template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::value_type *basic_string<T, Allocator>::DoAllocate(size_type n)
{
    PLASMA_EASTL_ASSERT(n > 1);
    return (value_type *)mAllocator.allocate(n * sizeof(value_type));
}

// 0x83285FC8: basic_string<char,allocator> (and 7 others)
template <typename T, typename Allocator>
inline void basic_string<T, Allocator>::DoFree(value_type *p, size_type n)
{
    if (p)
        mAllocator.deallocate(p, n * sizeof(value_type));
}

/// The capacity to grow to from currentCapacity: double, but at least PLASMA_EASTL_STRING_INITIAL_CAPACITY.
// 0x83289E28: basic_string<char,allocator> (and 7 others)
template <typename T, typename Allocator>
inline typename basic_string<T, Allocator>::size_type basic_string<T, Allocator>::GetNewCapacity(size_type currentCapacity)
{
    return (currentCapacity > PLASMA_EASTL_STRING_INITIAL_CAPACITY) ? (2 * currentCapacity) : PLASMA_EASTL_STRING_INITIAL_CAPACITY;
}

/// Points the string at the shared empty buffer.
// 0x83281368: basic_string<char,allocator> (and 7 others)
template <typename T, typename Allocator>
inline void basic_string<T, Allocator>::AllocateSelf()
{
    PLASMA_EASTL_ASSERT(gEmptyString == 0);
    mpBegin    = (value_type *)&gEmptyString;
    mpEnd      = mpBegin;
    mpCapacity = mpBegin + 1;   // mpCapacity == mpEnd + 1 is what marks the shared empty string
}

/// Allocates n characters (including the terminator), or uses the empty buffer for n <= 1.
// 0x8328C448: basic_string<char,allocator> (and 2 others)
template <typename T, typename Allocator>
void basic_string<T, Allocator>::AllocateSelf(size_type n)
{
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
// 0x832813E0: basic_string<char,allocator> (and 7 others)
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
        const size_type nLength  = plasma_eastl::max_alt((size_type)GetNewCapacity(nOldCap), (size_type)(nOldSize + 1)) + 1;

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

// 0x83289E88: basic_string<char,allocator> (and 2 others)
template <typename T, typename Allocator>
inline void basic_string<T, Allocator>::RangeInitialize(const value_type *pBegin, const value_type *pEnd)
{
    const size_type n = (size_type)(pEnd - pBegin);

    AllocateSelf(n + 1);    // + 1 for the terminator
    mpEnd = CharStringUninitializedCopy(pBegin, pEnd, mpBegin);
   *mpEnd = 0;
}

// 0x832AF278: basic_string<char,allocator>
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
    PLASMA_EASTL_ASSERT(!"basic_string -- length_error");
}

template <typename T, typename Allocator>
inline void basic_string<T, Allocator>::ThrowRangeException() const
{
    PLASMA_EASTL_ASSERT(!"basic_string -- out of range");
}

template <typename T, typename Allocator>
inline void basic_string<T, Allocator>::ThrowInvalidArgumentException() const
{
    PLASMA_EASTL_ASSERT(!"basic_string -- invalid argument");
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
        return plasma_eastl::find(p1Begin, p1End, *p2Begin);

    const value_type *pTemp;
    const value_type *pTemp1 = (p2Begin + 1);
    const value_type *pCurrent = p1Begin;

    while (p1Begin != p1End)
    {
        p1Begin = plasma_eastl::find(p1Begin, p1End, *p2Begin);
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

template <typename T, typename Allocator>
inline bool operator==(const basic_string<T, Allocator> &a, const basic_string<T, Allocator> &b)
{
    return ((a.size() == b.size()) && (Compare(a.data(), b.data(), (size_t)a.size()) == 0));
}

template <typename T, typename Allocator>
inline bool operator==(const typename basic_string<T, Allocator>::value_type *p, const basic_string<T, Allocator> &b)
{
    typedef typename basic_string<T, Allocator>::size_type size_type;
    const size_type n = (size_type)CharStrlen(p);
    return ((n == b.size()) && (Compare(p, b.data(), (size_t)n) == 0));
}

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

template <typename T, typename Allocator>
inline bool operator!=(const basic_string<T, Allocator> &a, const typename basic_string<T, Allocator>::value_type *p)
{
    return !(a == p);
}

// 0x832DA258: operator< <char,allocator> (and 4 others)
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

typedef basic_string<char>    string;
typedef basic_string<wchar_t> wstring;

/// hash<string>, hash<wstring>
///
/// Strings hash by content (FNV-1 over the characters), for hash_map and hash_set. This EASTL
/// specializes hash for the two string typedefs only (the PDB has them as plain classes).
template <typename T>
struct hash;

template <>
struct hash<string>
{
    size_t operator()(const string &s) const
    {
        const unsigned char *p = (const unsigned char *)s.c_str();
        unsigned int c, result = 2166136261U;       // FNV offset basis
        while ((c = *p++) != 0)
            result = (result * 16777619) ^ c;       // FNV prime
        return (size_t)result;
    }
};

template <>
struct hash<wstring>
{
    size_t operator()(const wstring &s) const
    {
        const wchar_t *p = s.c_str();
        unsigned int c, result = 2166136261U;       // FNV offset basis
        while ((c = (unsigned int)*p++) != 0)
            result = (result * 16777619) ^ c;       // FNV prime
        return (size_t)result;
    }
};

} // namespace plasma_eastl

#endif // PLASMA_EASTL_STRING_H
