// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EASTL function objects: comparisons, binders and member function adaptors (as the C++ standard
/// library's <functional>), and the hash functions EASTL's hashed containers use.

#ifndef EASTL_FUNCTIONAL_H
#define EASTL_FUNCTIONAL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/internal/config.h"

#include <stddef.h>

namespace eastl {

///////////////////////////////////////////////////////////////////////
// Base classes: the argument and result types adaptors read
///////////////////////////////////////////////////////////////////////

template <typename Argument, typename Result>
struct unary_function
{
    typedef Argument argument_type;
    typedef Result   result_type;
};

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

/// \brief a == b.
template <typename T>
struct equal_to : public binary_function<T, T, bool>
{
    // 0x827FCE18: equal_to<Sk8::AIPath::AIPathID>
    bool operator()(const T &a, const T &b) const
    {
        return a == b;
    }
};

/// \brief a == b for operands of two different types (a string and a C string, say).
template <typename T, typename U>
struct equal_to_2 : public binary_function<T, U, bool>
{
    // 0x83081C58: equal_to_2<basic_string<char,allocator> const ,char const *>
    bool operator()(const T &a, const U &b) const
    {
        return a == b;
    }
};

/// \brief a != b.
template <typename T>
struct not_equal_to : public binary_function<T, T, bool>
{
    // 0x83914108: not_equal_to<unsigned int>
    bool operator()(const T &a, const T &b) const
    {
        return a != b;
    }
};

/// \brief a < b: the ordering of sorted containers and algorithms.
template <typename T>
struct less : public binary_function<T, T, bool>
{
    // 0x82841798: less<Anim::AnimTree::PhaseBlend::ValuePointer>
    // 0x830E4AF8: less<Attrib::TypeDesc> (stripped libraries)
    bool operator()(const T &a, const T &b) const
    {
        return a < b;
    }
};

///////////////////////////////////////////////////////////////////////
// Binders
///////////////////////////////////////////////////////////////////////

/**
  \brief A binary function object with its second argument fixed: calling it with x calls op(x, value).
*/
template <typename Operation>
class binder2nd : public unary_function<typename Operation::first_argument_type, typename Operation::result_type>
{
protected:
    Operation op;
    typename Operation::second_argument_type value;

public:
    // 0x82A3DD58: binder2nd<mem_fun1_t<void,Sk8::ISkaterObserver,Sk8::Actor const *> >
    binder2nd(const Operation &x, const typename Operation::second_argument_type &y)
        : op(x), value(y)
    {
    }

    // 0x82A42698: binder2nd<mem_fun1_t<void,Sk8::ISkaterObserver,Sk8::Actor const *> >
    typename Operation::result_type operator()(typename Operation::first_argument_type &x) const
    {
        return op(x, value);
    }

    typename Operation::result_type operator()(const typename Operation::first_argument_type &x) const
    {
        return op(x, value);
    }
};

/**
  \brief Binds the second argument of \a op to \a x.
  \param op  A binary function object.
  \param x   Value to pass as its second argument.
  \return    The bound function object.
*/
// 0x82A42210: bind2nd<mem_fun1_t<void,Sk8::ISkaterObserver,Sk8::Actor const *>,Sk8::Actor *>
template <typename Operation, typename T>
inline binder2nd<Operation> bind2nd(const Operation &op, const T &x)
{
    typedef typename Operation::second_argument_type value;
    return binder2nd<Operation>(op, value(x));
}

///////////////////////////////////////////////////////////////////////
// Member function adaptors: call a member function through a pointer to the object
///////////////////////////////////////////////////////////////////////

/// \brief pT->*memberFunction() as a function object.
template <typename Result, typename T>
class mem_fun_t : public unary_function<T *, Result>
{
    typedef Result (T::*MemberFunction)();

protected:
    MemberFunction mpMemberFunction;

public:
    // 0x82A5F570: mem_fun_t<void,Sk8::Phantom>
    explicit mem_fun_t(MemberFunction pMemberFunction)
        : mpMemberFunction(pMemberFunction)
    {
    }

    // 0x82A5F580: mem_fun_t<void,Sk8::Phantom>
    Result operator()(T *pT) const
    {
        return (pT->*mpMemberFunction)();
    }
};

/// \brief pT->*memberFunction(arg) as a function object.
template <typename Result, typename T, typename Argument>
class mem_fun1_t : public binary_function<T *, Argument, Result>
{
    typedef Result (T::*MemberFunction)(Argument);

protected:
    MemberFunction mpMemberFunction;

public:
    // 0x82A3DD48: mem_fun1_t<void,Sk8::ISkaterObserver,Sk8::Actor const *>
    explicit mem_fun1_t(MemberFunction pMemberFunction)
        : mpMemberFunction(pMemberFunction)
    {
    }

    // 0x82A3DDA8: mem_fun1_t<void,Sk8::ISkaterObserver,Sk8::Actor const *>
    Result operator()(T *pT, Argument arg) const
    {
        return (pT->*mpMemberFunction)(arg);
    }
};

/// \return  A function object calling \a MemberFunction on the object pointer it is given.
// 0x82A60D98: mem_fun<void,Sk8::Phantom>
template <typename Result, typename T>
inline mem_fun_t<Result, T> mem_fun(Result (T::*MemberFunction)())
{
    return mem_fun_t<Result, T>(MemberFunction);
}

/// \return  A function object calling \a MemberFunction on the object pointer it is given, with one argument.
// 0x82A42200: mem_fun<void,Sk8::ISkaterObserver,Sk8::Actor const *>
template <typename Result, typename T, typename Argument>
inline mem_fun1_t<Result, T, Argument> mem_fun(Result (T::*MemberFunction)(Argument))
{
    return mem_fun1_t<Result, T, Argument>(MemberFunction);
}

///////////////////////////////////////////////////////////////////////
// Hashes (hash_map, hash_set): a size_t key for a value
///////////////////////////////////////////////////////////////////////

template <typename T>
struct hash;

/// A pointer hashes to its address.
template <typename T>
struct hash<T *>
{
    // 0x82A1BF38: hash<void const *>
    size_t operator()(T *p) const
    {
        return (size_t)p;
    }
};

template <> struct hash<bool>           { size_t operator()(bool val) const           { return (size_t)val; } };
template <> struct hash<char>           { size_t operator()(char val) const           { return (size_t)val; } };
template <> struct hash<signed char>    { size_t operator()(signed char val) const    { return (size_t)val; } };
template <> struct hash<unsigned char>  { size_t operator()(unsigned char val) const  { return (size_t)val; } };
template <> struct hash<signed short>   { size_t operator()(signed short val) const   { return (size_t)val; } };
template <> struct hash<unsigned short> { size_t operator()(unsigned short val) const { return (size_t)val; } };
template <> struct hash<signed int>     { size_t operator()(signed int val) const     { return (size_t)val; } };
// 0x82880E90: hash<unsigned int>
template <> struct hash<unsigned int>   { size_t operator()(unsigned int val) const   { return (size_t)val; } };
template <> struct hash<signed long>    { size_t operator()(signed long val) const    { return (size_t)val; } };
template <> struct hash<unsigned long>  { size_t operator()(unsigned long val) const  { return (size_t)val; } };

/// 64-bit integers hash to their low 32 bits.
// 0x82DF0A88: hash<__int64>
template <> struct hash<__int64>          { size_t operator()(__int64 val) const          { return (size_t)val; } };
// 0x82AC9480: hash<unsigned __int64>
template <> struct hash<unsigned __int64> { size_t operator()(unsigned __int64 val) const { return (size_t)val; } };

/**
  \brief C strings hash by content (FNV-1), so equal strings at different addresses collide.
*/
template <>
struct hash<const char *>
{
    // 0x82EE3178: hash<char const *>
    size_t operator()(const char *p) const
    {
        unsigned int c, result = 2166136261U;      // FNV offset basis
        while ((c = (unsigned char)*p++) != 0)
            result = (result * 16777619) ^ c;    // FNV prime
        return (size_t)result;
    }
};

} // namespace eastl

#endif // EASTL_FUNCTIONAL_H
