// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EASTL algorithms: min/max helpers, swap, copy, fill, searches over sorted ranges, find and
/// remove. copy, copy_backward, fill and fill_n choose memmove/memset or a scalar loop at compile
/// time from the type traits; the dispatch structs (copy_impl, fill_imp, ...) are those of
/// EASTL 1.x, whose instantiations the binary has.

#ifndef EASTL_ALGORITHM_H
#define EASTL_ALGORITHM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/iterator.h"
#include "EASTL/type_traits.h"
#include "EASTL/utility.h"
#include "EASTL/internal/generic_iterator.h"

#include <stddef.h>
#include <string.h>

#if defined(_M_PPC)
    #include <ppcintrinsics.h>  // __fsel, for the floating-point min_alt / max_alt
#endif

namespace eastl {

///////////////////////////////////////////////////////////////////////
// min_alt, max_alt, median
///////////////////////////////////////////////////////////////////////

/// min_alt
///
/// The lesser of a and b (a when neither is less). Named so as not to collide with the min/max
/// macros of the Microsoft headers.
///
// 0x828CA050: min_alt<unsigned int>
template <typename T>
inline const T &min_alt(const T &a, const T &b)
{
    return b < a ? b : a;
}

// On PowerPC the floating-point versions select with fsel (on the sign of a - b) instead of
// branching. Of these only max_alt(float, float) has code in the binary.
#if defined(_M_PPC)
    inline float       min_alt(float a, float b)              { return (float)__fsel(a - b, b, a); }
    inline double      min_alt(double a, double b)            { return __fsel(a - b, b, a); }
    inline long double min_alt(long double a, long double b)  { return (long double)__fsel(a - b, b, a); }
#else
    inline float       min_alt(float a, float b)              { return b < a ? b : a; }
    inline double      min_alt(double a, double b)            { return b < a ? b : a; }
    inline long double min_alt(long double a, long double b)  { return b < a ? b : a; }
#endif

/// max_alt
///
/// The greater of a and b (a when neither is greater).
///
// 0x828419F8: max_alt<unsigned int>
template <typename T>
inline const T &max_alt(const T &a, const T &b)
{
    return a < b ? b : a;
}

#if defined(_M_PPC)
    // 0x8371C898
    inline float       max_alt(float a, float b)              { return (float)__fsel(a - b, a, b); }
    inline double      max_alt(double a, double b)            { return __fsel(a - b, a, b); }
    inline long double max_alt(long double a, long double b)  { return (long double)__fsel(a - b, a, b); }
#else
    inline float       max_alt(float a, float b)              { return a < b ? b : a; }
    inline double      max_alt(double a, double b)            { return a < b ? b : a; }
    inline long double max_alt(long double a, long double b)  { return a < b ? b : a; }
#endif

/// median
///
/// The middle value of a, b and c (used to choose quicksort pivots).
///
// 0x828CADD8: median<unsigned int>
// 0x830F14D0: median<Attrib::ExportManager::ExportPolicyPair> (stripped libraries)
template <typename T>
inline const T &median(const T &a, const T &b, const T &c)
{
    if (a < b)
    {
        if (b < c)
            return b;
        else if (a < c)
            return c;
        else
            return a;
    }
    else if (a < c)
        return a;
    else if (b < c)
        return c;
    return b;
}

// 0x829B7B70: median<ChallengeRuntime::cActivity *,Sk8::Challenge::ActivityUtils::SortByChallengeName>
template <typename T, typename Compare>
inline const T &median(const T &a, const T &b, const T &c, Compare compare)
{
    if (compare(a, b))
    {
        if (compare(b, c))
            return b;
        else if (compare(a, c))
            return c;
        else
            return a;
    }
    else if (compare(a, c))
        return a;
    else if (compare(b, c))
        return c;
    return b;
}

///////////////////////////////////////////////////////////////////////
// swap, iter_swap
///////////////////////////////////////////////////////////////////////

// 0x82841D88: swap<Anim::AnimTree::PhaseBlend::ValuePointer>
// 0x830F1630: swap<Attrib::ExportManager::ExportPolicyPair> (stripped libraries)
template <typename T>
inline void swap(T &a, T &b)
{
    T temp(a);
    a = b;
    b = temp;
}

template <bool bTypesAreEqual>
struct iter_swap_impl
{
    template <typename ForwardIterator1, typename ForwardIterator2>
    static void iter_swap(ForwardIterator1 a, ForwardIterator2 b)
    {
        typedef typename eastl::iterator_traits<ForwardIterator1>::value_type value_type_a;

        value_type_a temp(*a);
        *a = *b;
        *b = temp;
    }
};

template <>
struct iter_swap_impl<true>
{
    // 0x82849ED8: iter_swap_impl<1>::iter_swap<Anim::AnimTree::PhaseBlend::ValuePointer *,Anim::AnimTree::PhaseBlend::ValuePointer *>
    // 0x830F18E0: iter_swap_impl<1>::iter_swap<Attrib::ExportManager::ExportPolicyPair *,Attrib::ExportManager::ExportPolicyPair *> (stripped libraries)
    template <typename ForwardIterator1, typename ForwardIterator2>
    static void iter_swap(ForwardIterator1 a, ForwardIterator2 b)
    {
        eastl::swap(*a, *b);  // Same types: swap directly, without a temporary of our own.
    }
};

/// iter_swap
///
/// Swaps the values a and b point at. When both iterators refer to the same value type through
/// real references, this is swap(*a, *b); otherwise the value goes through a temporary.
///
// 0x8284D908: iter_swap<Anim::AnimTree::PhaseBlend::ValuePointer *,Anim::AnimTree::PhaseBlend::ValuePointer *>
// 0x830F1AC0: iter_swap<Attrib::ExportManager::ExportPolicyPair *,Attrib::ExportManager::ExportPolicyPair *> (stripped libraries)
template <typename ForwardIterator1, typename ForwardIterator2>
inline void iter_swap(ForwardIterator1 a, ForwardIterator2 b)
{
    typedef typename eastl::iterator_traits<ForwardIterator1>::value_type value_type_a;
    typedef typename eastl::iterator_traits<ForwardIterator2>::value_type value_type_b;
    typedef typename eastl::iterator_traits<ForwardIterator1>::reference  reference_a;
    typedef typename eastl::iterator_traits<ForwardIterator2>::reference  reference_b;

    eastl::iter_swap_impl<type_and<is_same<value_type_a, value_type_b>::value,
                                   is_same<value_type_a &, reference_a>::value,
                                   is_same<value_type_b &, reference_b>::value>::value>::iter_swap(a, b);
}

///////////////////////////////////////////////////////////////////////
// copy
///////////////////////////////////////////////////////////////////////

/// copy_impl
///
/// Copies [first, last) to result with operator=, or with memmove when the value type is
/// trivially assignable and both ranges are pointers to it.
///
template <bool bHasTrivialCopy, typename IteratorTag>
struct copy_impl
{
    // 0x82842100: copy_impl<0,std::random_access_iterator_tag>::do_copy<PoolStack<Anim::AnimTree::Animation> *,PoolStack<Anim::AnimTree::Animation> *>
    template <typename InputIterator, typename OutputIterator>
    static OutputIterator do_copy(InputIterator first, InputIterator last, OutputIterator result)
    {
        for (; first != last; ++result, ++first)
            *result = *first;
        return result;
    }
};

template <>
struct copy_impl<true, std::random_access_iterator_tag>
{
    // memmove rather than memcpy: copy only requires that result not lie within [first, last),
    // so the ranges may still overlap.
    // 0x827CEB28: copy_impl<1,std::random_access_iterator_tag>::do_copy<Hermes::_h_HHANDLER__ *>
    // 0x830E5088: copy_impl<1,std::random_access_iterator_tag>::do_copy<Attrib::TypeDesc const *> (stripped libraries)
    template <typename T>
    static T *do_copy(const T *first, const T *last, T *result)
    {
        return (T *)memmove(result, first, (size_t)((const char *)last - (const char *)first)) + (last - first);
    }
};

// 0x827E41B0: copy_chooser<Hermes::_h_HHANDLER__ * *,Hermes::_h_HHANDLER__ * *>
// 0x830E6BE0: copy_chooser<Attrib::TypeDesc const * *,Attrib::TypeDesc const * *> (stripped libraries)
template <typename InputIterator, typename OutputIterator>
inline OutputIterator copy_chooser(InputIterator first, InputIterator last, OutputIterator result)
{
    typedef typename eastl::iterator_traits<InputIterator>::iterator_category IC;
    typedef typename eastl::iterator_traits<InputIterator>::value_type        value_type_input;
    typedef typename eastl::iterator_traits<OutputIterator>::value_type       value_type_output;

    const bool bHasTrivialCopy = type_and<has_trivial_assign<value_type_input>::value,
                                          is_pointer<InputIterator>::value,
                                          is_pointer<OutputIterator>::value,
                                          is_same<value_type_input, value_type_output>::value>::value;

    return eastl::copy_impl<bHasTrivialCopy, IC>::do_copy(first, last, result);
}

/// copy_generic_iterator
///
/// Unwraps generic_iterators to the pointers inside them, so that copy_chooser can take the
/// memmove path for them too.
///
template <bool bInputIsGenericIterator, bool bOutputIsGenericIterator>
struct copy_generic_iterator
{
    // 0x8281B248: copy_generic_iterator<0,0>::do_copy<Sk8::AIPath::Path * *,Sk8::AIPath::Path * *>
    template <typename InputIterator, typename OutputIterator>
    static OutputIterator do_copy(InputIterator first, InputIterator last, OutputIterator result)
    {
        return eastl::copy_chooser(first, last, result);
    }
};

template <>
struct copy_generic_iterator<true, false>
{
    template <typename InputIterator, typename OutputIterator>
    static OutputIterator do_copy(InputIterator first, InputIterator last, OutputIterator result)
    {
        return eastl::copy_chooser(first.base(), last.base(), result);
    }
};

template <>
struct copy_generic_iterator<false, true>
{
    template <typename InputIterator, typename OutputIterator>
    static OutputIterator do_copy(InputIterator first, InputIterator last, OutputIterator result)
    {
        return OutputIterator(eastl::copy_chooser(first, last, result.base()));   // result.base() is a pointer
    }
};

template <>
struct copy_generic_iterator<true, true>
{
    // 0x827E4AC0: copy_generic_iterator<1,1>::do_copy<generic_iterator<Hermes::_h_HHANDLER__ * *,void>,generic_iterator<Hermes::_h_HHANDLER__ * *,void> >
    // 0x830E7718: copy_generic_iterator<1,1>::do_copy<generic_iterator<Attrib::TypeDesc const * *,void>,generic_iterator<Attrib::TypeDesc const * *,void>> (stripped libraries)
    template <typename InputIterator, typename OutputIterator>
    static OutputIterator do_copy(InputIterator first, InputIterator last, OutputIterator result)
    {
        return OutputIterator(eastl::copy_chooser(first.base(), last.base(), result.base()));
    }
};

/// copy
///
/// Copies [first, last) to the range starting at result, front to back; returns the end of the
/// copied range. result must not lie within [first, last) (use copy_backward then).
///
// 0x827E5528: copy<generic_iterator<Hermes::_h_HHANDLER__ * *,void>,generic_iterator<Hermes::_h_HHANDLER__ * *,void> >
// 0x830E8200: copy<generic_iterator<Attrib::TypeDesc const * *,void>,generic_iterator<Attrib::TypeDesc const * *,void>> (stripped libraries)
template <typename InputIterator, typename OutputIterator>
inline OutputIterator copy(InputIterator first, InputIterator last, OutputIterator result)
{
    const bool bInputIsGenericIterator  = is_generic_iterator<InputIterator>::value;
    const bool bOutputIsGenericIterator = is_generic_iterator<OutputIterator>::value;

    return eastl::copy_generic_iterator<bInputIsGenericIterator, bOutputIsGenericIterator>::do_copy(first, last, result);
}

///////////////////////////////////////////////////////////////////////
// copy_backward
///////////////////////////////////////////////////////////////////////

template <bool bHasTrivialCopy, typename IteratorTag>
struct copy_backward_impl
{
    // 0x827FDB10: copy_backward_impl<0,std::random_access_iterator_tag>::do_copy<Sk8::AIPath::AIPathID *,Sk8::AIPath::AIPathID *>
    template <typename BidirectionalIterator1, typename BidirectionalIterator2>
    static BidirectionalIterator2 do_copy(BidirectionalIterator1 first, BidirectionalIterator1 last, BidirectionalIterator2 result)
    {
        while (last != first)
            *--result = *--last;
        return result;
    }
};

template <>
struct copy_backward_impl<true, std::random_access_iterator_tag>
{
    // 0x827CEB00: copy_backward_impl<1,std::random_access_iterator_tag>::do_copy<Hermes::_h_HHANDLER__ *>
    // 0x830E5068: copy_backward_impl<1,std::random_access_iterator_tag>::do_copy<Attrib::TypeDesc const *> (stripped libraries)
    template <typename T>
    static T *do_copy(const T *first, const T *last, T *result)
    {
        return (T *)memmove(result - (last - first), first, (size_t)((const char *)last - (const char *)first));
    }
};

// 0x827E4188: copy_backward_chooser<Hermes::_h_HHANDLER__ * *,Hermes::_h_HHANDLER__ * *>
// 0x830E6BC0: copy_backward_chooser<Attrib::TypeDesc const * *,Attrib::TypeDesc const * *> (stripped libraries)
template <typename BidirectionalIterator1, typename BidirectionalIterator2>
inline BidirectionalIterator2 copy_backward_chooser(BidirectionalIterator1 first, BidirectionalIterator1 last, BidirectionalIterator2 result)
{
    typedef typename eastl::iterator_traits<BidirectionalIterator1>::iterator_category IC;
    typedef typename eastl::iterator_traits<BidirectionalIterator1>::value_type        value_type_input;
    typedef typename eastl::iterator_traits<BidirectionalIterator2>::value_type        value_type_output;

    const bool bHasTrivialCopy = type_and<has_trivial_assign<value_type_input>::value,
                                          is_pointer<BidirectionalIterator1>::value,
                                          is_pointer<BidirectionalIterator2>::value,
                                          is_same<value_type_input, value_type_output>::value>::value;

    return eastl::copy_backward_impl<bHasTrivialCopy, IC>::do_copy(first, last, result);
}

template <bool bInputIsGenericIterator, bool bOutputIsGenericIterator>
struct copy_backward_generic_iterator
{
    // 0x827E4A98: copy_backward_generic_iterator<0,0>::do_copy<Hermes::_h_HHANDLER__ * *,Hermes::_h_HHANDLER__ * *>
    // 0x830E76F8: copy_backward_generic_iterator<0,0>::do_copy<Attrib::TypeDesc const * *,Attrib::TypeDesc const * *> (stripped libraries)
    template <typename BidirectionalIterator1, typename BidirectionalIterator2>
    static BidirectionalIterator2 do_copy(BidirectionalIterator1 first, BidirectionalIterator1 last, BidirectionalIterator2 result)
    {
        return eastl::copy_backward_chooser(first, last, result);
    }
};

template <>
struct copy_backward_generic_iterator<true, false>
{
    template <typename BidirectionalIterator1, typename BidirectionalIterator2>
    static BidirectionalIterator2 do_copy(BidirectionalIterator1 first, BidirectionalIterator1 last, BidirectionalIterator2 result)
    {
        return eastl::copy_backward_chooser(first.base(), last.base(), result);
    }
};

template <>
struct copy_backward_generic_iterator<false, true>
{
    template <typename BidirectionalIterator1, typename BidirectionalIterator2>
    static BidirectionalIterator2 do_copy(BidirectionalIterator1 first, BidirectionalIterator1 last, BidirectionalIterator2 result)
    {
        return BidirectionalIterator2(eastl::copy_backward_chooser(first, last, result.base()));
    }
};

template <>
struct copy_backward_generic_iterator<true, true>
{
    template <typename BidirectionalIterator1, typename BidirectionalIterator2>
    static BidirectionalIterator2 do_copy(BidirectionalIterator1 first, BidirectionalIterator1 last, BidirectionalIterator2 result)
    {
        return BidirectionalIterator2(eastl::copy_backward_chooser(first.base(), last.base(), result.base()));
    }
};

/// copy_backward
///
/// Copies [first, last) to the range ending at result, back to front; returns the start of the
/// copied range. Use it instead of copy when the ranges overlap with result after first.
///
// 0x827E5500: copy_backward<Hermes::_h_HHANDLER__ * *,Hermes::_h_HHANDLER__ * *>
// 0x830E81E0: copy_backward<Attrib::TypeDesc const * *,Attrib::TypeDesc const * *> (stripped libraries)
template <typename BidirectionalIterator1, typename BidirectionalIterator2>
inline BidirectionalIterator2 copy_backward(BidirectionalIterator1 first, BidirectionalIterator1 last, BidirectionalIterator2 result)
{
    const bool bInputIsGenericIterator  = is_generic_iterator<BidirectionalIterator1>::value;
    const bool bOutputIsGenericIterator = is_generic_iterator<BidirectionalIterator2>::value;

    return eastl::copy_backward_generic_iterator<bInputIsGenericIterator, bOutputIsGenericIterator>::do_copy(first, last, result);
}

///////////////////////////////////////////////////////////////////////
// fill, fill_n
///////////////////////////////////////////////////////////////////////

template <bool bIsScalar>
struct fill_imp
{
    // 0x82841D38: fill_imp<0>::do_fill<PoolStack<Anim::AnimTree::Animation> *,PoolStack<Anim::AnimTree::Animation> >
    template <typename ForwardIterator, typename T>
    static void do_fill(ForwardIterator first, ForwardIterator last, const T &value)
    {
        for (; first != last; ++first)
            *first = value;
    }
};

template <>
struct fill_imp<true>
{
    // Filling from a local copy: value might alias the destination range, which would keep the
    // compiler from holding it in a register.
    // 0x82887F38: fill_imp<1>::do_fill<cGameStream * *,cGameStream *>
    template <typename ForwardIterator, typename T>
    static void do_fill(ForwardIterator first, ForwardIterator last, const T &value)
    {
        for (const T temp(value); first != last; ++first)
            *first = temp;
    }
};

/// fill
///
/// Assigns value to every element of [first, last).
///
// 0x8284A0A0: fill<PoolStack<Anim::AnimTree::Animation> *,PoolStack<Anim::AnimTree::Animation> >
template <typename ForwardIterator, typename T>
inline void fill(ForwardIterator first, ForwardIterator last, const T &value)
{
    eastl::fill_imp<is_scalar<T>::value>::do_fill(first, last, value);
}

inline void fill(char *first, char *last, const char &c)
{
    memset(first, (unsigned char)c, (size_t)(last - first));
}

inline void fill(unsigned char *first, unsigned char *last, const unsigned char &c)
{
    memset(first, (unsigned char)c, (size_t)(last - first));
}

inline void fill(signed char *first, signed char *last, const signed char &c)
{
    memset(first, (unsigned char)c, (size_t)(last - first));
}

// 0x82B76528
inline void fill(bool *first, bool *last, const bool &b)
{
    memset(first, (char)b, (size_t)(last - first));
}

template <bool bIsScalar>
struct fill_n_imp
{
    // 0x829F0460: fill_n_imp<0>::do_fill<generic_iterator<unsigned __int64 *,void>,unsigned int,unsigned __int64>
    template <typename OutputIterator, typename Size, typename T>
    static OutputIterator do_fill(OutputIterator first, Size n, const T &value)
    {
        for (; n-- > 0; ++first)
            *first = value;
        return first;
    }
};

template <>
struct fill_n_imp<true>
{
    // 0x82890958: fill_n_imp<1>::do_fill<generic_iterator<cGameStream * *,void>,unsigned int,cGameStream *>
    template <typename OutputIterator, typename Size, typename T>
    static OutputIterator do_fill(OutputIterator first, Size n, const T &value)
    {
        for (const T temp = value; n-- > 0; ++first)
            *first = temp;
        return first;
    }
};

/// fill_n
///
/// Assigns value to the n elements starting at first; returns the end of the filled range.
///
// 0x82898930: fill_n<generic_iterator<cGameStream * *,void>,unsigned int,cGameStream *>
template <typename OutputIterator, typename Size, typename T>
inline OutputIterator fill_n(OutputIterator first, Size n, const T &value)
{
    // VC++ (up to VC8) miscompiles the scalar path for 64-bit scalars, so those take the
    // general one (hence fill_n_imp<0> for unsigned __int64 in the binary).
    return eastl::fill_n_imp<is_scalar<T>::value && (sizeof(T) <= sizeof(unsigned int))>::do_fill(first, n, value);
}

template <typename Size>
inline char *fill_n(char *first, Size n, const char &c)
{
    memset(first, (unsigned char)c, (size_t)n);
    return first + n;
}

template <typename Size>
inline unsigned char *fill_n(unsigned char *first, Size n, const unsigned char &c)
{
    memset(first, (unsigned char)c, (size_t)n);
    return first + n;
}

template <typename Size>
inline signed char *fill_n(signed char *first, Size n, const signed char &c)
{
    memset(first, (unsigned char)c, (size_t)n);
    return first + n;
}

// 0x82B85900: fill_n<unsigned int>
template <typename Size>
inline bool *fill_n(bool *first, Size n, const bool &b)
{
    memset(first, (char)b, (size_t)n);
    return first + n;
}

///////////////////////////////////////////////////////////////////////
// find, find_if, for_each
///////////////////////////////////////////////////////////////////////

/// find
///
/// The first iterator i in [first, last) for which *i == value, or last if there is none.
///
// 0x82848ED0: find<ListIterator<PoolStack<Anim::AnimTree::Animation> *,...>,PoolStack<Anim::AnimTree::Animation> *>
// 0x830E68A8: find<ListIterator<Attrib::Collection const *,Attrib::Collection const * *,Attrib::Collection const * &>,Attrib::Collection const *>, 0x830E68F0: find<ListIterator<Attrib::Class const *,Attrib::Class const * *,Attrib::Class const * &>,Attrib::Class const *> (stripped libraries)
template <typename InputIterator, typename T>
inline InputIterator find(InputIterator first, InputIterator last, const T &value)
{
    while ((first != last) && !(*first == value))   // value comparisons are always expressed with == or <
        ++first;
    return first;
}

/// find_if
///
/// The first iterator i in [first, last) for which predicate(*i) is true, or last.
///
// 0x829F4288: find_if<basic_string<char,allocator> * *,Sk8::Challenge::FindLocation>
// 0x83A514B8: find_if<ListIterator<pair<RealmcCore::MessagePtr,RealmcCore::ResponsePtr>,pair<RealmcCore::MessagePtr,RealmcCore::ResponsePtr> *,pair<RealmcCore::MessagePtr,RealmcCore::ResponsePtr> &>,RealmcCore::message_equal> (stripped libraries)
template <typename InputIterator, typename Predicate>
inline InputIterator find_if(InputIterator first, InputIterator last, Predicate predicate)
{
    while ((first != last) && !predicate(*first))
        ++first;
    return first;
}

/// for_each
///
/// Calls function on every element of [first, last); returns the function object.
///
// 0x8297FFB0: for_each<Sk8::Camera::ICamera * *,xcore::DeleteItem>
template <typename InputIterator, typename Function>
inline Function for_each(InputIterator first, InputIterator last, Function function)
{
    for (; first != last; ++first)
        function(*first);
    return function;
}

///////////////////////////////////////////////////////////////////////
// equal, lexicographical_compare
///////////////////////////////////////////////////////////////////////

/// equal
///
/// Whether [first1, last1) and the range of the same length at first2 are element-wise equal.
///
template <typename InputIterator1, typename InputIterator2>
inline bool equal(InputIterator1 first1, InputIterator1 last1, InputIterator2 first2)
{
    for (; first1 != last1; ++first1, ++first2)
    {
        if (!(*first1 == *first2))  // value comparisons are always expressed with == or <
            return false;
    }
    return true;
}

template <typename InputIterator1, typename InputIterator2, typename BinaryPredicate>
inline bool equal(InputIterator1 first1, InputIterator1 last1, InputIterator2 first2, BinaryPredicate predicate)
{
    for (; first1 != last1; ++first1, ++first2)
    {
        if (!predicate(*first1, *first2))
            return false;
    }
    return true;
}

/// lexicographical_compare
///
/// Whether [first1, last1) orders before [first2, last2): by the first differing element, else
/// the shorter range first (dictionary order).
///
template <typename InputIterator1, typename InputIterator2>
inline bool lexicographical_compare(InputIterator1 first1, InputIterator1 last1, InputIterator2 first2, InputIterator2 last2)
{
    for (; (first1 != last1) && (first2 != last2); ++first1, ++first2)
    {
        if (*first1 < *first2)
            return true;
        if (*first2 < *first1)
            return false;
    }
    return (first1 == last1) && (first2 != last2);
}

template <typename InputIterator1, typename InputIterator2, typename Compare>
inline bool lexicographical_compare(InputIterator1 first1, InputIterator1 last1, InputIterator2 first2, InputIterator2 last2, Compare compare)
{
    for (; (first1 != last1) && (first2 != last2); ++first1, ++first2)
    {
        if (compare(*first1, *first2))
            return true;
        if (compare(*first2, *first1))
            return false;
    }
    return (first1 == last1) && (first2 != last2);
}

///////////////////////////////////////////////////////////////////////
// Searches over sorted ranges
///////////////////////////////////////////////////////////////////////

/// lower_bound
///
/// The first position in the sorted range [first, last) at which value could be inserted
/// without breaking the order: the first element not less than value.
///
// 0x8284D350: lower_bound<Anim::AnimTree::PhaseBlend::ValuePointer *,Anim::AnimTree::PhaseBlend::ValuePointer>
// 0x830EB9B8: lower_bound<Attrib::Definition const *,Attrib::Definition>, 0x830F1A60: lower_bound<Attrib::ExportManager::ExportPolicyPair *,Attrib::ExportManager::ExportPolicyPair> (stripped libraries)
template <typename ForwardIterator, typename T>
ForwardIterator lower_bound(ForwardIterator first, ForwardIterator last, const T &value)
{
    typedef typename eastl::iterator_traits<ForwardIterator>::difference_type DifferenceType;

    DifferenceType d = eastl::distance(first, last);    // constant time for random access iterators

    while (d > 0)
    {
        ForwardIterator i  = first;
        DifferenceType  d2 = d >> 1;    // '>> 1' rather than '/ 2': VC++ generates worse code for the latter

        eastl::advance(i, d2);

        if (*i < value)
        {
            first = ++i;
            d    -= d2 + 1;
        }
        else
            d = d2;
    }
    return first;
}

// 0x828589A0: lower_bound<pair<Util::FastString<36>,Anim::DataHeaderSt *> const *,Util::FastString<36>,map_value_compare<...> >
template <typename ForwardIterator, typename T, typename Compare>
ForwardIterator lower_bound(ForwardIterator first, ForwardIterator last, const T &value, Compare compare)
{
    typedef typename eastl::iterator_traits<ForwardIterator>::difference_type DifferenceType;

    DifferenceType d = eastl::distance(first, last);

    while (d > 0)
    {
        ForwardIterator i  = first;
        DifferenceType  d2 = d >> 1;

        eastl::advance(i, d2);

        if (compare(*i, value))
        {
            first = ++i;
            d    -= d2 + 1;
        }
        else
            d = d2;
    }
    return first;
}

/// upper_bound
///
/// The last position in the sorted range [first, last) at which value could be inserted without
/// breaking the order: the first element greater than value.
///
// 0x82B67888: upper_bound<float *,float>
template <typename ForwardIterator, typename T>
ForwardIterator upper_bound(ForwardIterator first, ForwardIterator last, const T &value)
{
    typedef typename eastl::iterator_traits<ForwardIterator>::difference_type DifferenceType;

    DifferenceType len = eastl::distance(first, last);

    while (len > 0)
    {
        ForwardIterator i    = first;
        DifferenceType  len2 = len >> 1;

        eastl::advance(i, len2);

        if (!(value < *i))
        {
            first = ++i;
            len  -= len2 + 1;
        }
        else
            len = len2;
    }
    return first;
}

// 0x82B67600: upper_bound<Sk8::LivingWorld::RAIN::Segment *,float,Sk8::LivingWorld::RAIN::CompareSegmentArclengths>
template <typename ForwardIterator, typename T, typename Compare>
ForwardIterator upper_bound(ForwardIterator first, ForwardIterator last, const T &value, Compare compare)
{
    typedef typename eastl::iterator_traits<ForwardIterator>::difference_type DifferenceType;

    DifferenceType len = eastl::distance(first, last);

    while (len > 0)
    {
        ForwardIterator i    = first;
        DifferenceType  len2 = len >> 1;

        eastl::advance(i, len2);

        if (!compare(value, *i))
        {
            first = ++i;
            len  -= len2 + 1;
        }
        else
            len = len2;
    }
    return first;
}

/// equal_range
///
/// The subrange of the sorted range [first, last) whose elements are equivalent to value:
/// (lower_bound, upper_bound), found with one bisection until an equivalent element turns up.
///
template <typename ForwardIterator, typename T>
pair<ForwardIterator, ForwardIterator> equal_range(ForwardIterator first, ForwardIterator last, const T &value)
{
    typedef pair<ForwardIterator, ForwardIterator> ResultType;
    typedef typename eastl::iterator_traits<ForwardIterator>::difference_type DifferenceType;

    DifferenceType d = eastl::distance(first, last);

    while (d > 0)
    {
        ForwardIterator i(first);
        DifferenceType  d2 = d >> 1;

        eastl::advance(i, d2);

        if (*i < value)
        {
            first = ++i;
            d    -= d2 + 1;
        }
        else if (value < *i)
        {
            d    = d2;
            last = i;
        }
        else
        {
            ForwardIterator j(i);

            return ResultType(eastl::lower_bound(first, i, value), eastl::upper_bound(++j, last, value));
        }
    }
    return ResultType(first, first);
}

// 0x82CDE138: equal_range<pair<assman::cAssetID,pegasus::tMassiveData::tEntity const *> *,assman::cAssetID,multimap_value_compare<...> >
template <typename ForwardIterator, typename T, typename Compare>
pair<ForwardIterator, ForwardIterator> equal_range(ForwardIterator first, ForwardIterator last, const T &value, Compare compare)
{
    typedef pair<ForwardIterator, ForwardIterator> ResultType;
    typedef typename eastl::iterator_traits<ForwardIterator>::difference_type DifferenceType;

    DifferenceType d = eastl::distance(first, last);

    while (d > 0)
    {
        ForwardIterator i(first);
        DifferenceType  d2 = d >> 1;

        eastl::advance(i, d2);

        if (compare(*i, value))
        {
            first = ++i;
            d    -= d2 + 1;
        }
        else if (compare(value, *i))
        {
            d    = d2;
            last = i;
        }
        else
        {
            ForwardIterator j(i);

            return ResultType(eastl::lower_bound(first, i, value, compare), eastl::upper_bound(++j, last, value, compare));
        }
    }
    return ResultType(first, first);
}

/// binary_search_i
///
/// Like binary_search, but returns the position of an element equivalent to value (or last)
/// instead of a bool.
///
// 0x82BBAEA0: binary_search_i<Pathogen::tMeshCell *,Pathogen::tMeshCell>
template <typename ForwardIterator, typename T>
inline ForwardIterator binary_search_i(ForwardIterator first, ForwardIterator last, const T &value)
{
    ForwardIterator i(eastl::lower_bound<ForwardIterator, T>(first, last, value));

    if ((i != last) && !(value < *i))
        return i;
    return last;
}

///////////////////////////////////////////////////////////////////////
// remove
///////////////////////////////////////////////////////////////////////

/// remove_copy
///
/// Copies the elements of [first, last) that are not equal to value to result; returns the end
/// of the copied range.
///
// 0x82A3E228: remove_copy<Sk8::Entity * *,Sk8::Entity * *,Sk8::Entity *>
template <typename InputIterator, typename OutputIterator, typename T>
inline OutputIterator remove_copy(InputIterator first, InputIterator last, OutputIterator result, const T &value)
{
    for (; first != last; ++first)
    {
        if (!(*first == value))
        {
            *result = *first;
            ++result;
        }
    }
    return result;
}

// 0x82CDDB58: remove_copy_if<Sk8::Net::Ptr<Sk8::Net::IPresenceHandle> *,Sk8::Net::Ptr<Sk8::Net::IPresenceHandle> *,Sk8::Net::IsUnique>
template <typename InputIterator, typename OutputIterator, typename Predicate>
inline OutputIterator remove_copy_if(InputIterator first, InputIterator last, OutputIterator result, Predicate predicate)
{
    for (; first != last; ++first)
    {
        if (!predicate(*first))
        {
            *result = *first;
            ++result;
        }
    }
    return result;
}

/// remove
///
/// Moves the elements of [first, last) that are not equal to value to the front of the range,
/// keeping their order; returns the new end. Nothing is erased: the caller erases [result, last).
///
// 0x82A42918: remove<Sk8::Entity * *,Sk8::Entity *>
template <typename ForwardIterator, typename T>
inline ForwardIterator remove(ForwardIterator first, ForwardIterator last, const T &value)
{
    first = eastl::find(first, last, value);
    if (first != last)
    {
        ForwardIterator i(first);
        return eastl::remove_copy<ForwardIterator, ForwardIterator, T>(++i, last, first, value);
    }
    return first;
}

// 0x82CE3538: remove_if<Sk8::Net::Ptr<Sk8::Net::IPresenceHandle> *,Sk8::Net::IsUnique>
template <typename ForwardIterator, typename Predicate>
inline ForwardIterator remove_if(ForwardIterator first, ForwardIterator last, Predicate predicate)
{
    first = eastl::find_if(first, last, predicate);
    if (first != last)
    {
        ForwardIterator i(first);
        return eastl::remove_copy_if<ForwardIterator, ForwardIterator, Predicate>(++i, last, first, predicate);
    }
    return first;
}

///////////////////////////////////////////////////////////////////////
// set_difference
///////////////////////////////////////////////////////////////////////

/// set_difference
///
/// Copies the elements of the sorted range [first1, last1) that are not in the sorted range
/// [first2, last2) to result; returns the end of the copied range.
///
// 0x829C84D8: set_difference<ChallengeRuntime::cActivity * const *,ChallengeRuntime::cActivity * *,ChallengeRuntime::cActivity * *>
template <typename InputIterator1, typename InputIterator2, typename OutputIterator>
OutputIterator set_difference(InputIterator1 first1, InputIterator1 last1, InputIterator2 first2, InputIterator2 last2, OutputIterator result)
{
    while ((first1 != last1) && (first2 != last2))
    {
        if (*first1 < *first2)
        {
            *result = *first1;
            ++first1;
            ++result;
        }
        else if (*first2 < *first1)
            ++first2;
        else
        {
            ++first1;
            ++first2;
        }
    }

    return eastl::copy(first1, last1, result);
}

} // namespace eastl

#endif // EASTL_ALGORITHM_H
