// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EABase compiler traits (EA_WCHAR_SIZE, Microsoft keyword spellings for other compilers).
///
/// The PDB names it in the file lists of 117 modules: the 108 that name eabase.h, and 9 game libraries
/// built with the precompiled header (anim_lib, debug_lib, entity_lib, ice_lib, livingworldentity_lib,
/// livingworldpresentation_lib, presentation_lib, tests_lib, utility_lib) that list it alone. A newer
/// version is in the references: Extra AE Stuff\Extra Code\EABase\config.
/// EABase 2.0.x layout (EABase 2.0.12-1 in Burnout Headers\SDKs\Packages\EABase): eabase.h includes
/// config/eacompiler.h, which includes config/eaplatform.h at its end, then config/eacompilertraits.h.
/// The content was in eabase.h until files3 split it back out unchanged.

#ifndef INCLUDED_eacompilertraits_H
#define INCLUDED_eacompilertraits_H

#if defined _MSC_VER
    #pragma once
#endif

/// EA_WCHAR_SIZE: sizeof(wchar_t); VC++ and every Windows compiler use 16-bit wchar_t, the Unix
/// ABIs 32-bit.
#ifndef EA_WCHAR_SIZE
    #if defined(__WCHAR_MAX__)
        #if (__WCHAR_MAX__ == 2147483647) || (__WCHAR_MAX__ == 4294967295U)
            #define EA_WCHAR_SIZE 4
        #elif (__WCHAR_MAX__ == 32767) || (__WCHAR_MAX__ == 65535)
            #define EA_WCHAR_SIZE 2
        #else
            #define EA_WCHAR_SIZE 1
        #endif
    #elif defined(_MSC_VER)
        #define EA_WCHAR_SIZE 2
    #else
        #define EA_WCHAR_SIZE 4
    #endif
#endif

/// Microsoft spellings used throughout the game and the packages (__int64 6484 times,
/// __forceinline, __restrict, __declspec(align), __cdecl / __stdcall, __debugbreak, __alignof).
/// VC++ and clang in MSVC-compatible mode accept them natively; for GCC, and clang for a non-Windows
/// target, they are mapped here so the sources stay as they are.
#if !defined(EA_COMPILER_MICROSOFT)
    #ifndef __int64
        #define __int64 long long
    #endif
    #ifndef __forceinline
        #define __forceinline inline __attribute__((always_inline))
    #endif
    #ifndef __inline
        #define __inline inline
    #endif
    #ifndef __alignof
        #define __alignof(x) __alignof__(x)
    #endif
    #ifndef __cdecl
        #define __cdecl
    #endif
    #ifndef __stdcall
        #define __stdcall
    #endif
    #ifndef __fastcall
        #define __fastcall
    #endif
    #ifndef __debugbreak
        #define __debugbreak() __builtin_trap()
    #endif
#endif

#endif // INCLUDED_eacompilertraits_H
