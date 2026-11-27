// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EABase: identifies the compiler and the platform (EA_COMPILER_*, EA_PLATFORM_*, EA_PROCESSOR_*,
/// EA_SYSTEM_*) and defines the sized types the EA packages build on (int8_t ... uint64_t, bool8_t,
/// ssize_t, char8_t, char16_t, char32_t).
///
/// This file was not in the generated tree (it holds only macros and typedefs). It is restored from
/// the EABase reference, as are config/eacompiler.h, config/eaplatform.h and config/eacompilertraits.h
/// that it includes. The shipped target of this game is the Xbox 360 (Xenon),
/// built with the XDK's VC++ for PowerPC (_MSC_VER and _M_PPC from the compiler, _XBOX and XBOX from
/// the build). The type choices match the binary's mangled names: int32_t is int, uint32_t is
/// unsigned int and uint64_t is unsigned __int64 (EA::Thread::AtomicInt<H>, <I>, <_K>), and wchar_t is
/// a native type (_W).
/// The Windows / Linux / Android branches were added for the PC port (see config/eaplatform.h).

#ifndef INCLUDED_eabase_H
#define INCLUDED_eabase_H

#if defined _MSC_VER
    #pragma once
#endif

// Compiler and platform identification (config/eacompiler.h includes config/eaplatform.h), then
// the compiler traits, in the order of EABase 2.0.x.
#include <eabase/config/eacompiler.h>
#include <eabase/config/eacompilertraits.h>

///////////////////////////////////////////////////////////////////////
// Sized types
///////////////////////////////////////////////////////////////////////

// size_t, ptrdiff_t, wchar_t, intptr_t, uintptr_t and NULL come from the compiler's headers.
#include <stddef.h>

// The XDK's VC++ (VC8) has no <stdint.h>, so the C99 sized types are defined here for it. Every
// other compiler takes them from <stdint.h>; the Windows headers agree with the choices below
// (int32_t is int, uint64_t is unsigned long long).
#if defined(EA_COMPILER_MSVC) && (EA_COMPILER_VERSION < 1600)
typedef signed char        int8_t;     ///< 8 bit signed integer
typedef signed short       int16_t;    ///< 16 bit signed integer
typedef signed int         int32_t;    ///< 32 bit signed integer
typedef signed __int64     int64_t;    ///< 64 bit signed integer
typedef unsigned char      uint8_t;    ///< 8 bit unsigned integer
typedef unsigned short     uint16_t;   ///< 16 bit unsigned integer
typedef unsigned int       uint32_t;   ///< 32 bit unsigned integer
typedef unsigned __int64   uint64_t;   ///< 64 bit unsigned integer
#else
    #ifndef __STDC_LIMIT_MACROS
        #define __STDC_LIMIT_MACROS 1
    #endif
    #ifndef __STDC_CONSTANT_MACROS
        #define __STDC_CONSTANT_MACROS 1
    #endif
    #include <stdint.h>
    #define INT8_C_DEFINED      // <stdint.h> supplied INT8_C ... UINT64_C
    #define INT8_MAX_DEFINED    // ... and INT8_MIN ... UINT64_MAX
#endif

// Macros for declaring constants in a portable way, e.g. uint64_t x = UINT64_C(0x1111111122222222).
#ifndef INT8_C_DEFINED // If the user hasn't already defined these...
    #define INT8_C_DEFINED

    #define  INT8_C(x)    int8_t(x)
    #define UINT8_C(x)   uint8_t(x)
    #define  INT16_C(x)   int16_t(x)
    #define UINT16_C(x)  uint16_t(x)
    #define  INT32_C(x)  x##L
    #define UINT32_C(x)  x##UL
    #define  INT64_C(x)  x##LL
    #define UINT64_C(x)  x##ULL
#endif

// Limits of the sized types.
#ifndef INT8_MAX_DEFINED // If the user hasn't already defined these...
    #define INT8_MAX_DEFINED

    #define INT8_MIN     -128
    #define INT8_MAX     127
    #define INT16_MIN    -32768
    #define INT16_MAX    32767
    #define INT32_MIN    (-INT32_MAX - 1)  // -2147483648
    #define INT32_MAX    2147483647
    #define INT64_MIN    (-INT64_MAX - 1)  // -9223372036854775808
    #define INT64_MAX    INT64_C(9223372036854775807)

    #define UINT8_MAX    0xffU                        // 255
    #define UINT16_MAX   0xffffU                      // 65535
    #define UINT32_MAX   UINT32_C(0xffffffff)         // 4294967295
    #define UINT64_MAX   UINT64_C(0xffffffffffffffff) // 18446744073709551615
#endif

/// bool8_t: an 8 bit boolean. VC++'s bool is one byte, so it is bool itself.
#ifndef BOOL8_T_DEFINED // If the user hasn't already defined this...
    #define BOOL8_T_DEFINED
    typedef bool bool8_t;
#endif

/// ssize_t: the signed equivalent of size_t.
#if !defined(_SSIZE_T_) && !defined(_SSIZE_T_DEFINED)
    #if defined(EA_PLATFORM_UNIX) || defined(SK8_POSIX)   // SK8_POSIX: the Linux build (docs/linux_port.md)
        #include <sys/types.h>      // POSIX defines ssize_t
    #else
        #define _SSIZE_T_
        #define _SSIZE_T_DEFINED
        #if EA_PLATFORM_PTR_SIZE == 8
            typedef int64_t ssize_t;
        #else
            typedef long ssize_t;
        #endif
    #endif
#endif

///////////////////////////////////////////////////////////////////////
// Character types
///////////////////////////////////////////////////////////////////////

/// char8_t:  the compiler's char (UTF-8 text).
/// char16_t: a 16 bit character. On the XDK compiler it is wchar_t (VC++'s wchar_t is 16 bits, so
///           char16_t strings work with the standard wchar_t functions). C++11 compilers have a
///           native, distinct char16_t; it is used as is, and EA_CHAR16 produces u"" literals.
/// char32_t: a 32 bit character (native from C++11).
#ifndef CHAR8_T_DEFINED // If the user hasn't already defined these...
    #define CHAR8_T_DEFINED

    #if !defined(__cpp_char8_t)         // C++20 makes char8_t a keyword
        typedef char     char8_t;
    #endif
    #if defined(EA_COMPILER_CPP11_ENABLED)
        #define EA_CHAR16_NATIVE 1
        #define EA_CHAR32_NATIVE 1
    #elif defined(__cplusplus) || (EA_WCHAR_SIZE == 2)
        typedef wchar_t  char16_t;
        typedef uint32_t char32_t;
    #else
        typedef uint16_t char16_t;
        typedef uint32_t char32_t;
    #endif
#endif

/// EA_CHAR16(s): a char16_t string or character literal (L"" where char16_t is wchar_t).
#ifndef EA_CHAR16
    #if defined(EA_CHAR16_NATIVE)
        #define EA_CHAR16_(s) u ## s
    #else
        #define EA_CHAR16_(s) L ## s
    #endif
    #define EA_CHAR16(s)  EA_CHAR16_(s)
#endif

#endif // INCLUDED_eabase_H
