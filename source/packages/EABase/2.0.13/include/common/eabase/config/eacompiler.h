// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EABase compiler identification (EA_COMPILER_*), for the Xbox 360 XDK's VC++ (VC8), desktop VC++, clang and GCC.
///
/// The PDB names it in the file lists of 108 modules, always with eabase.h, eaplatform.h and
/// eacompilertraits.h. A newer version is in the references: Extra AE Stuff\Extra Code\EABase\config.
/// EABase 2.0.x layout (EABase 2.0.12-1 in Burnout Headers\SDKs\Packages\EABase): eabase.h includes
/// config/eacompiler.h, which includes config/eaplatform.h at its end, then config/eacompilertraits.h.
/// The content was in eabase.h until files3 split it back out unchanged.

#ifndef INCLUDED_eacompiler_H
#define INCLUDED_eacompiler_H

#if defined _MSC_VER
    #pragma once
#endif

/// EA_COMPILER_MSVC, EA_COMPILER_MICROSOFT: Microsoft VC++ (the XDK compiler, or a desktop VC++).
/// EA_COMPILER_CLANG: clang. In MSVC-compatible mode (clang-cl, or clang++ for a *-windows-msvc
///     target, which defines _MSC_VER) EA_COMPILER_MICROSOFT is defined as well, because the
///     Microsoft language extensions (__declspec, __int64, __forceinline, SEH) are available;
///     EA_COMPILER_MSVC stays reserved for the real VC++.
/// EA_COMPILER_GNUC: GCC.
/// EA_COMPILER_VERSION: compiler version number. EA_COMPILER_NAME: printable compiler name.
#if defined(__clang__)
    #define EA_COMPILER_CLANG 1
    #define EA_COMPILER_VERSION (__clang_major__ * 100 + __clang_minor__)
    #define EA_COMPILER_NAME "clang"
    #if defined(_MSC_VER)
        #define EA_COMPILER_MICROSOFT 1
    #endif
#elif defined(__GNUC__)
    #define EA_COMPILER_GNUC 1
    #define EA_COMPILER_VERSION (__GNUC__ * 1000 + __GNUC_MINOR__)
    #define EA_COMPILER_NAME "GCC"
#elif defined(_MSC_VER)
    #define EA_COMPILER_MSVC 1
    #define EA_COMPILER_MICROSOFT 1
    #define EA_COMPILER_VERSION _MSC_VER
    #define EA_COMPILER_NAME "Microsoft Visual C++"

    #if (_MSC_VER >= 1400) && (_MSC_VER < 1500) // _MSC_VER of 1400 means VC8 (VS2005), the XDK compiler.
        #define EA_COMPILER_MSVC8_2005 1
        #define EA_COMPILER_MSVC8_0    1
    #endif
#else
    #error Unknown compiler: EABase here supports VC++ (XDK and desktop), clang and GCC.
#endif

/// EA_COMPILER_CPP11_ENABLED: the language has the C++11 native types char16_t / char32_t.
#if defined(__cplusplus) && ((__cplusplus >= 201103L) || (defined(_MSC_VER) && _MSC_VER >= 1900))
    #define EA_COMPILER_CPP11_ENABLED 1
#endif

#include <eabase/config/eaplatform.h>

#endif // INCLUDED_eacompiler_H
