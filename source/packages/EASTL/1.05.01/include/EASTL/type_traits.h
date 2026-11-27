// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EASTL type traits: compile-time facts about types (is_pod, has_trivial_assign, ...) that the
/// containers and algorithms use to pick memcpy/memmove paths over element-wise loops.
///
/// This file was not in the generated tree (its classes have no code of their own). It is restored
/// from the EASTL reference to the extent EASTL 1.05 had it: the helper names (is_scalar_value,
/// is_pod_value, is_empty_value, is_enum_helper, is_enum_value, add_reference_impl, type_and/or/not,
/// no_type) are the ones the PDB lists, and the has_trivial_* traits follow is_pod, which is what
/// selects the instantiations the binary has (e.g. pair<float,float> takes the non-trivial path).

#ifndef EASTL_TYPE_TRAITS_H
#define EASTL_TYPE_TRAITS_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>

namespace eastl {

///////////////////////////////////////////////////////////////////////
// integral_constant, true_type, false_type
///////////////////////////////////////////////////////////////////////

/// integral_constant
///
/// A type wrapping a compile-time constant; the base of every trait below.
///
template <typename T, T v>
struct integral_constant
{
    static const T value = v;
    typedef T value_type;
    typedef integral_constant<T, v> type;
};

typedef integral_constant<bool, true>  true_type;
typedef integral_constant<bool, false> false_type;

/// yes_type, no_type
///
/// Return types of overloads that are only looked at with sizeof: which one overload resolution
/// picks tells whether an expression is valid.
///
typedef char yes_type;                      // sizeof(yes_type) == 1
struct       no_type { char padding[8]; };  // sizeof(no_type)  != 1

///////////////////////////////////////////////////////////////////////
// type_select: a type chosen by a bool constant
///////////////////////////////////////////////////////////////////////

/// type_select<b, A, B>::type is A if b is true, else B.
template <bool bCondition, typename ConditionIsTrueType, typename ConditionIsFalseType>
struct type_select { typedef ConditionIsTrueType type; };

template <typename ConditionIsTrueType, typename ConditionIsFalseType>
struct type_select<false, ConditionIsTrueType, ConditionIsFalseType> { typedef ConditionIsFalseType type; };

///////////////////////////////////////////////////////////////////////
// type_or, type_and, type_not: logic on bool constants
///////////////////////////////////////////////////////////////////////

template <bool b1, bool b2, bool b3 = false, bool b4 = false, bool b5 = false>
struct type_or                                      { static const bool value = true; };

template <>
struct type_or<false, false, false, false, false>   { static const bool value = false; };

template <bool b1, bool b2, bool b3 = true, bool b4 = true, bool b5 = true>
struct type_and                                     { static const bool value = false; };

template <>
struct type_and<true, true, true, true, true>       { static const bool value = true; };

template <bool b>
struct type_not                                     { static const bool value = true; };

template <>
struct type_not<true>                               { static const bool value = false; };

///////////////////////////////////////////////////////////////////////
// is_same, cv-qualification, references and pointers
///////////////////////////////////////////////////////////////////////

template <typename T, typename U> struct is_same : public false_type {};
template <typename T>             struct is_same<T, T> : public true_type {};

template <typename T> struct is_const : public false_type {};
template <typename T> struct is_const<const T> : public true_type {};

template <typename T> struct is_volatile : public false_type {};
template <typename T> struct is_volatile<volatile T> : public true_type {};

template <typename T> struct is_reference : public false_type {};
template <typename T> struct is_reference<T &> : public true_type {};

template <typename T> struct is_pointer : public false_type {};
template <typename T> struct is_pointer<T *> : public true_type {};
template <typename T> struct is_pointer<T *const> : public true_type {};
template <typename T> struct is_pointer<T *volatile> : public true_type {};
template <typename T> struct is_pointer<T *const volatile> : public true_type {};

/// is_member_pointer: pointers to data members and to member functions.
template <typename T>             struct is_member_pointer : public false_type {};
template <typename T, typename C> struct is_member_pointer<T C::*> : public true_type {};

template <typename T> struct remove_const                   { typedef T type; };
template <typename T> struct remove_const<const T>          { typedef T type; };

template <typename T> struct remove_volatile                { typedef T type; };
template <typename T> struct remove_volatile<volatile T>    { typedef T type; };

template <typename T> struct remove_cv                      { typedef typename remove_volatile<typename remove_const<T>::type>::type type; };

/// add_reference: T &, except that void stays void (there are no references to void).
template <typename T> struct add_reference_impl             { typedef T &  type; };
template <typename T> struct add_reference_impl<T &>        { typedef T &  type; };
template <>           struct add_reference_impl<void>       { typedef void type; };

template <typename T> struct add_reference { typedef typename add_reference_impl<T>::type type; };

///////////////////////////////////////////////////////////////////////
// Fundamental types
///////////////////////////////////////////////////////////////////////

// Declares trait<T> true for T and its const, volatile and const volatile forms.
#define EASTL_DECLARE_TRAIT_CV(trait, T)                                       \
    template <> struct trait<T> : public true_type {};                         \
    template <> struct trait<T const> : public true_type {};                   \
    template <> struct trait<T volatile> : public true_type {};                \
    template <> struct trait<T const volatile> : public true_type {};

template <typename T> struct is_void : public false_type {};
EASTL_DECLARE_TRAIT_CV(is_void, void)

template <typename T> struct is_integral : public false_type {};
EASTL_DECLARE_TRAIT_CV(is_integral, bool)
EASTL_DECLARE_TRAIT_CV(is_integral, char)
EASTL_DECLARE_TRAIT_CV(is_integral, signed char)
EASTL_DECLARE_TRAIT_CV(is_integral, unsigned char)
EASTL_DECLARE_TRAIT_CV(is_integral, wchar_t)
EASTL_DECLARE_TRAIT_CV(is_integral, signed short)
EASTL_DECLARE_TRAIT_CV(is_integral, unsigned short)
EASTL_DECLARE_TRAIT_CV(is_integral, signed int)
EASTL_DECLARE_TRAIT_CV(is_integral, unsigned int)
EASTL_DECLARE_TRAIT_CV(is_integral, signed long)
EASTL_DECLARE_TRAIT_CV(is_integral, unsigned long)
EASTL_DECLARE_TRAIT_CV(is_integral, signed __int64)
EASTL_DECLARE_TRAIT_CV(is_integral, unsigned __int64)

template <typename T> struct is_floating_point : public false_type {};
EASTL_DECLARE_TRAIT_CV(is_floating_point, float)
EASTL_DECLARE_TRAIT_CV(is_floating_point, double)
EASTL_DECLARE_TRAIT_CV(is_floating_point, long double)

/// is_signed, is_unsigned: integral types only (char is signed with this compiler).
template <typename T> struct is_signed : public false_type {};
EASTL_DECLARE_TRAIT_CV(is_signed, char)
EASTL_DECLARE_TRAIT_CV(is_signed, signed char)
EASTL_DECLARE_TRAIT_CV(is_signed, signed short)
EASTL_DECLARE_TRAIT_CV(is_signed, signed int)
EASTL_DECLARE_TRAIT_CV(is_signed, signed long)
EASTL_DECLARE_TRAIT_CV(is_signed, signed __int64)

template <typename T> struct is_unsigned : public false_type {};
EASTL_DECLARE_TRAIT_CV(is_unsigned, bool)
EASTL_DECLARE_TRAIT_CV(is_unsigned, unsigned char)
EASTL_DECLARE_TRAIT_CV(is_unsigned, wchar_t)
EASTL_DECLARE_TRAIT_CV(is_unsigned, unsigned short)
EASTL_DECLARE_TRAIT_CV(is_unsigned, unsigned int)
EASTL_DECLARE_TRAIT_CV(is_unsigned, unsigned long)
EASTL_DECLARE_TRAIT_CV(is_unsigned, unsigned __int64)

#undef EASTL_DECLARE_TRAIT_CV

template <typename T>
struct is_arithmetic : public integral_constant<bool, is_integral<T>::value || is_floating_point<T>::value> {};

template <typename T>
struct is_fundamental : public integral_constant<bool, is_void<T>::value || is_arithmetic<T>::value> {};

///////////////////////////////////////////////////////////////////////
// is_convertible, is_class, is_enum
///////////////////////////////////////////////////////////////////////

/// is_convertible: whether a From converts implicitly to a To (overload resolution under sizeof).
template <typename From, typename To, bool bFromIsVoid = is_void<From>::value>
struct is_convertible_helper
{
    static yes_type Test(To);
    static no_type  Test(...);
    static From     MakeFrom();

    static const bool value = (sizeof(Test(MakeFrom())) == sizeof(yes_type));
};

template <typename From, typename To>
struct is_convertible_helper<From, To, true>        // void converts to void only
{
    static const bool value = is_void<To>::value;
};

template <typename From, typename To>
struct is_convertible : public integral_constant<bool, is_convertible_helper<From, To>::value> {};

/// is_class: whether T is a class (or union): only class types have pointers to members.
template <typename U> yes_type is_class_helper(void (U::*)());
template <typename U> no_type  is_class_helper(...);

template <typename T>
struct is_class : public integral_constant<bool, sizeof(is_class_helper<T>(0)) == sizeof(yes_type)> {};

/// is_enum: an enumeration is the one non-arithmetic, non-reference, non-class type that converts
/// to int.
struct int_convertible { int_convertible(int); };

template <bool bIsArithmeticOrReferenceOrClass>
struct is_enum_helper { template <typename T> struct nest : public is_convertible<T, int_convertible> {}; };

template <>
struct is_enum_helper<true> { template <typename T> struct nest : public false_type {}; };

template <typename T>
struct is_enum_value
{
    typedef type_or<is_arithmetic<T>::value, is_reference<T>::value, is_class<T>::value> selector;
    typedef typename add_reference<T>::type ref_type;

    static const bool value = is_enum_helper<selector::value>::template nest<ref_type>::value;
};

template <typename T>
struct is_enum : public integral_constant<bool, is_enum_value<T>::value> {};

///////////////////////////////////////////////////////////////////////
// is_scalar, is_pod, is_empty
///////////////////////////////////////////////////////////////////////

template <typename T>
struct is_scalar_value
{
    static const bool value = type_or<is_arithmetic<T>::value, is_enum<T>::value, is_pointer<T>::value, is_member_pointer<T>::value>::value;
};

template <typename T>
struct is_scalar : public integral_constant<bool, is_scalar_value<T>::value> {};

/// is_pod: scalars, void, and the classes the compiler reports as POD. VC++'s __is_pod is false for
/// non-class types, so those are covered by is_scalar and is_void.
template <typename T>
struct is_pod_value
{
    static const bool value = (__has_trivial_constructor(T) && __is_pod(T)) || is_void<T>::value || is_scalar<T>::value;
};

template <typename T>
struct is_pod : public integral_constant<bool, is_pod_value<T>::value> {};

/// is_empty helper: a class of known size, to compare a derived class's size against (the PDB has
/// it; is_empty_value below uses the compiler's __is_empty instead).
struct empty_helper_t2
{
    char m[64];
};

template <typename T>
struct is_empty_value
{
    static const bool value = __is_empty(T);
};

template <typename T>
struct is_empty : public integral_constant<bool, is_empty_value<T>::value> {};

///////////////////////////////////////////////////////////////////////
// has_trivial_*: what may be done with memcpy/memset instead of constructors and operator=
///////////////////////////////////////////////////////////////////////

template <typename T>
struct has_trivial_constructor : public is_pod<T> {};

template <typename T>
struct has_trivial_copy : public integral_constant<bool, is_pod<T>::value && !is_volatile<T>::value> {};

template <typename T>
struct has_trivial_assign : public integral_constant<bool, is_pod<T>::value && !is_const<T>::value && !is_volatile<T>::value> {};

template <typename T>
struct has_trivial_destructor : public is_pod<T> {};

/// has_trivial_relocate: whether an object may be moved to new memory with memcpy (and the old
/// copy forgotten without destruction).
template <typename T>
struct has_trivial_relocate : public integral_constant<bool, is_pod<T>::value && !is_volatile<T>::value> {};

} // namespace eastl

#endif // EASTL_TYPE_TRAITS_H
