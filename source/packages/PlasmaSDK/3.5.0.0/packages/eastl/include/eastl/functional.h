// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PlasmaSDK's EASTL (namespace plasma_eastl): the function objects of <functional> that PlasmaSDK
/// uses (equal_to and less, on their binary_function base) and the hash functions of the hashed
/// containers.
///
/// This EASTL is older than the game's (EASTL/functional.h), whose code this file otherwise shares:
/// it also specializes hash for wchar_t, float, double and long double, and for the string pointers
/// of all three character types, char8_t, char16_t and char32_t (char, wchar_t and unsigned int on
/// this platform), which hash by content. hash<string> and hash<wstring> are in string.h. Of these
/// only equal_to<int>, less and hash<int> have code in the binary.

#ifndef PLASMA_EASTL_FUNCTIONAL_H
#define PLASMA_EASTL_FUNCTIONAL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eastl/internal/config.h"

#include <stddef.h>

namespace plasma_eastl {

///////////////////////////////////////////////////////////////////////
// Base classes: the argument and result types adaptors read
///////////////////////////////////////////////////////////////////////

/// unary_function: the argument and result types of a one-argument function object.
template <typename Argument, typename Result>
struct unary_function
{
    typedef Argument argument_type;
    typedef Result   result_type;
};

/// binary_function: the argument and result types of a two-argument function object (the base of
/// the comparisons here and of the containers' value comparers).
template <typename Argument1, typename Argument2, typename Result>
struct binary_function
{
    typedef Argument1 first_argument_type;
    typedef Argument2 second_argument_type;
    typedef Result    result_type;
};

///////////////////////////////////////////////////////////////////////
// Comparisons
///////////////////////////////////////////////////////////////////////

/// \brief a == b: the key comparison of the hashed containers.
template <typename T>
struct equal_to : public binary_function<T, T, bool>
{
    // 0x83280608: equal_to<int>
    bool operator()(const T &a, const T &b) const
    {
        return a == b;
    }
};

/// \brief a == b for operands of two different types (a string and a C string, say): the
/// comparison hashtable's find_as(const U &) uses. The binary never instantiates it.
template <typename T, typename U>
struct equal_to_2 : public binary_function<T, U, bool>
{
    bool operator()(const T &a, const U &b) const
    {
        return a == b;
    }
};

/// \brief a < b: the ordering of the sorted containers and algorithms.
template <typename T>
struct less : public binary_function<T, T, bool>
{
    // 0x83280288: less<fixed_string<char,64,1> > (and 11 more)
    bool operator()(const T &a, const T &b) const
    {
        return a < b;
    }
};

///////////////////////////////////////////////////////////////////////
// Hashes (hash_map, hash_set): a size_t key for a value
///////////////////////////////////////////////////////////////////////

template <typename T>
struct hash;

/// A pointer hashes to its address (it is not divided by the object size: the bucket count is a
/// prime, so that would not spread the values any better).
template <typename T>
struct hash<T *>
{
    size_t operator()(T *p) const
    {
        return (size_t)p;
    }
};

/// Numbers hash to their value converted to size_t: 64-bit integers to their low 32 bits,
/// floating-point values to their integer part.
template <> struct hash<bool>           { size_t operator()(bool val) const           { return (size_t)val; } };
template <> struct hash<char>           { size_t operator()(char val) const           { return (size_t)val; } };
template <> struct hash<signed char>    { size_t operator()(signed char val) const    { return (size_t)val; } };
template <> struct hash<unsigned char>  { size_t operator()(unsigned char val) const  { return (size_t)val; } };
template <> struct hash<wchar_t>        { size_t operator()(wchar_t val) const        { return (size_t)val; } };
template <> struct hash<signed short>   { size_t operator()(signed short val) const   { return (size_t)val; } };
template <> struct hash<unsigned short> { size_t operator()(unsigned short val) const { return (size_t)val; } };
// 0x8327FF50: hash<int>
template <> struct hash<signed int>     { size_t operator()(signed int val) const     { return (size_t)val; } };
template <> struct hash<unsigned int>   { size_t operator()(unsigned int val) const   { return (size_t)val; } };
template <> struct hash<signed long>    { size_t operator()(signed long val) const    { return (size_t)val; } };
template <> struct hash<unsigned long>  { size_t operator()(unsigned long val) const  { return (size_t)val; } };
template <> struct hash<__int64>          { size_t operator()(__int64 val) const          { return (size_t)val; } };
template <> struct hash<unsigned __int64> { size_t operator()(unsigned __int64 val) const { return (size_t)val; } };
template <> struct hash<float>          { size_t operator()(float val) const          { return (size_t)val; } };
template <> struct hash<double>         { size_t operator()(double val) const         { return (size_t)val; } };
template <> struct hash<long double>    { size_t operator()(long double val) const    { return (size_t)val; } };

/**
  \brief Strings hash by content (FNV-1 over the characters, up to the terminating 0), so equal
         strings at different addresses collide. One pair of specializations (pointer to
         characters and to const characters) per character type: char8_t (char), char16_t
         (wchar_t) and char32_t (unsigned int).
*/
template <>
struct hash<char *>
{
    size_t operator()(const char *p) const
    {
        unsigned int c, result = 2166136261U;       // FNV offset basis
        while ((c = (unsigned char)*p++) != 0)
            result = (result * 16777619) ^ c;       // FNV prime
        return (size_t)result;
    }
};

template <>
struct hash<const char *>
{
    size_t operator()(const char *p) const
    {
        unsigned int c, result = 2166136261U;
        while ((c = (unsigned char)*p++) != 0)
            result = (result * 16777619) ^ c;
        return (size_t)result;
    }
};

template <>
struct hash<wchar_t *>
{
    size_t operator()(const wchar_t *p) const
    {
        unsigned int c, result = 2166136261U;
        while ((c = (unsigned short)*p++) != 0)
            result = (result * 16777619) ^ c;
        return (size_t)result;
    }
};

template <>
struct hash<const wchar_t *>
{
    size_t operator()(const wchar_t *p) const
    {
        unsigned int c, result = 2166136261U;
        while ((c = (unsigned short)*p++) != 0)
            result = (result * 16777619) ^ c;
        return (size_t)result;
    }
};

template <>
struct hash<unsigned int *>
{
    size_t operator()(const unsigned int *p) const
    {
        unsigned int c, result = 2166136261U;
        while ((c = *p++) != 0)
            result = (result * 16777619) ^ c;
        return (size_t)result;
    }
};

template <>
struct hash<const unsigned int *>
{
    size_t operator()(const unsigned int *p) const
    {
        unsigned int c, result = 2166136261U;
        while ((c = *p++) != 0)
            result = (result * 16777619) ^ c;
        return (size_t)result;
    }
};

} // namespace plasma_eastl

#endif // PLASMA_EASTL_FUNCTIONAL_H
