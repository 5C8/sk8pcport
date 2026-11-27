// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EABase platform identification (EA_PLATFORM_*, EA_PROCESSOR_*, EA_SYSTEM_*) and the platform's
/// pointer, word and cache line sizes: Xbox 360 (Xenon, the shipped target), Windows, Linux, Android.
///
/// The PDB names it in the file lists of 108 modules, always with eabase.h and eacompiler.h. A newer
/// version is in the references: Extra AE Stuff\Extra Code\EABase\config.
/// EABase 2.0.x layout (EABase 2.0.12-1 in Burnout Headers\SDKs\Packages\EABase): eabase.h includes
/// config/eacompiler.h, which includes config/eaplatform.h at its end, then config/eacompilertraits.h.
/// The content was in eabase.h until files3 split it back out unchanged.

#ifndef INCLUDED_eaplatform_H
#define INCLUDED_eaplatform_H

#if defined _MSC_VER
    #pragma once
#endif

// Platform identification. Each branch defines:
//    EA_PLATFORM_<name>, EA_PLATFORM_NAME, EA_PLATFORM_DESCRIPTION
//    EA_PROCESSOR_<name>, EA_SYSTEM_BIG_ENDIAN or EA_SYSTEM_LITTLE_ENDIAN
//    EA_ASM_STYLE_INTEL / _ATT / _ARM, and the family macros EA_PLATFORM_CONSOLE,
//    EA_PLATFORM_DESKTOP, EA_PLATFORM_MOBILE, EA_PLATFORM_MICROSOFT, EA_PLATFORM_UNIX,
//    EA_PLATFORM_POSIX where they apply.
// The build may pre-define EA_PLATFORM_<name> to select a branch explicitly (the PC build of this
// game passes EA_PLATFORM_WINDOWS so that bulk units can test it before any header is included).
//
// The Xenon branch is the one this tree shipped with. The other branches restore the normal
// multi-platform shape of this header; they follow the layout of the open-source EABase
// (github.com/electronicarts/EABase, Copyright (c) Electronic Arts Inc., BSD 3-clause licence).

// Xenon (XBox 360)
// The Xenon compiler doesn't define anything in particular to indicate that the target is the
// Xenon platform. The Xenon SDK, however, expects that XBOX and _XBOX are #defined, so the project
// build file must make sure these are defined. Since the Xenon compiler in fact defines _M_PPC, we
// can use this information to infer that Xenon is the target if neither _XENON nor _XBOX2 are
// specifically defined by the project build file.
#if defined(EA_PLATFORM_XENON) || defined(_XENON) || defined(_XBOX2) || ((defined(_XBOX) || defined(XBOX)) && defined(_M_PPC))
    #undef  EA_PLATFORM_XENON
    #define EA_PLATFORM_XENON 1
    #define EA_PLATFORM_NAME "Xenon"
    #define EA_PROCESSOR_POWERPC 1
    #define EA_PROCESSOR_POWERPC_64 1
    #define EA_SYSTEM_BIG_ENDIAN 1
    #define EA_PLATFORM_DESCRIPTION "Xenon on PowerPC"
    #define EA_ASM_STYLE_INTEL 1
    #define EA_PLATFORM_CONSOLE 1
    #define EA_PLATFORM_MICROSOFT 1
    // 32-bit pointers, 64-bit registers, 128-byte cache lines.
    #ifndef EA_PLATFORM_PTR_SIZE
        #define EA_PLATFORM_PTR_SIZE 4
    #endif
    #ifndef EA_PLATFORM_WORD_SIZE
        #define EA_PLATFORM_WORD_SIZE 8
    #endif
    #ifndef EA_MISALIGNED_SUPPORT_LEVEL
        #define EA_MISALIGNED_SUPPORT_LEVEL 1
    #endif
    #ifndef EA_CACHE_LINE_SIZE
        #define EA_CACHE_LINE_SIZE 128
    #endif

// Android (tested before Linux: Android toolchains also define __linux__)
// Linux build of the game (SK8_POSIX, docs/linux_port.md): the build pre-defines EA_PLATFORM_WINDOWS and the
// Windows branch below is taken on Linux too (the game keeps its Win32 code paths on a POSIX Win32 subset).
#elif !(defined(SK8_POSIX) && defined(EA_PLATFORM_WINDOWS)) && (defined(EA_PLATFORM_ANDROID) || defined(__ANDROID__))
    #undef  EA_PLATFORM_ANDROID
    #define EA_PLATFORM_ANDROID 1
    #define EA_PLATFORM_LINUX 1
    #define EA_PLATFORM_UNIX 1
    #define EA_PLATFORM_POSIX 1
    #define EA_PLATFORM_MOBILE 1
    #define EA_PLATFORM_NAME "Android"
    #define EA_ASM_STYLE_ATT 1
    #if defined(__aarch64__)
        #define EA_PROCESSOR_ARM 1
        #define EA_PROCESSOR_ARM64 1
        #define EA_SYSTEM_LITTLE_ENDIAN 1
        #define EA_PLATFORM_DESCRIPTION "Android on ARM64"
    #elif defined(__arm__)
        #define EA_PROCESSOR_ARM 1
        #define EA_PROCESSOR_ARM32 1
        #define EA_SYSTEM_LITTLE_ENDIAN 1
        #define EA_PLATFORM_DESCRIPTION "Android on ARM"
    #elif defined(__x86_64__)
        #define EA_PROCESSOR_X86_64 1
        #define EA_SYSTEM_LITTLE_ENDIAN 1
        #define EA_PLATFORM_DESCRIPTION "Android on x64"
    #elif defined(__i386__)
        #define EA_PROCESSOR_X86 1
        #define EA_SYSTEM_LITTLE_ENDIAN 1
        #define EA_PLATFORM_DESCRIPTION "Android on x86"
    #else
        #error Unknown processor
    #endif

// Linux
#elif !(defined(SK8_POSIX) && defined(EA_PLATFORM_WINDOWS)) && (defined(EA_PLATFORM_LINUX) || defined(__linux) || defined(__linux__))
    #undef  EA_PLATFORM_LINUX
    #define EA_PLATFORM_LINUX 1
    #define EA_PLATFORM_UNIX 1
    #define EA_PLATFORM_POSIX 1
    #define EA_PLATFORM_DESKTOP 1
    #define EA_PLATFORM_NAME "Linux"
    #define EA_ASM_STYLE_ATT 1
    #if defined(__x86_64__)
        #define EA_PROCESSOR_X86_64 1
        #define EA_SYSTEM_LITTLE_ENDIAN 1
        #define EA_PLATFORM_DESCRIPTION "Linux on x64"
    #elif defined(__i386__) || defined(__intel__)
        #define EA_PROCESSOR_X86 1
        #define EA_SYSTEM_LITTLE_ENDIAN 1
        #define EA_PLATFORM_DESCRIPTION "Linux on x86"
    #elif defined(__aarch64__)
        #define EA_PROCESSOR_ARM 1
        #define EA_PROCESSOR_ARM64 1
        #define EA_SYSTEM_LITTLE_ENDIAN 1
        #define EA_PLATFORM_DESCRIPTION "Linux on ARM64"
    #elif defined(__arm__)
        #define EA_PROCESSOR_ARM 1
        #define EA_PROCESSOR_ARM32 1
        #define EA_SYSTEM_LITTLE_ENDIAN 1
        #define EA_PLATFORM_DESCRIPTION "Linux on ARM"
    #else
        #error Unknown processor
    #endif

// Windows (desktop Win32 API, 32 or 64 bit).
// _WIN32 is defined by every Windows compiler for both pointer sizes; _WIN64 only for 64 bit.
#elif defined(EA_PLATFORM_WINDOWS) || defined(_WIN32) || defined(__WIN32__) || defined(_WIN64)
    #undef  EA_PLATFORM_WINDOWS
    #define EA_PLATFORM_WINDOWS 1
    #define EA_PLATFORM_NAME "Windows"
    #define EA_PLATFORM_DESKTOP 1
    #define EA_PLATFORM_MICROSOFT 1
    #ifdef _WIN64
        #define EA_PLATFORM_WIN64 1
    #else
        #define EA_PLATFORM_WIN32 1
    #endif
    #if defined(_M_AMD64) || defined(_AMD64_) || defined(__x86_64__)
        #define EA_PROCESSOR_X86_64 1
        #define EA_SYSTEM_LITTLE_ENDIAN 1
        #define EA_PLATFORM_DESCRIPTION "Windows on x64"
    #elif defined(_M_IX86) || defined(_X86_) || defined(__i386__)
        #define EA_PROCESSOR_X86 1
        #define EA_SYSTEM_LITTLE_ENDIAN 1
        #define EA_PLATFORM_DESCRIPTION "Windows on x86"
    #elif defined(_M_ARM64) || defined(__aarch64__)
        #define EA_PROCESSOR_ARM 1
        #define EA_PROCESSOR_ARM64 1
        #define EA_SYSTEM_LITTLE_ENDIAN 1
        #define EA_PLATFORM_DESCRIPTION "Windows on ARM64"
    #elif defined(_M_ARM) || defined(__arm__)
        #define EA_PROCESSOR_ARM 1
        #define EA_PROCESSOR_ARM32 1
        #define EA_SYSTEM_LITTLE_ENDIAN 1
        #define EA_PLATFORM_DESCRIPTION "Windows on ARM"
    #else
        #error Unknown processor
    #endif
    #if defined(__GNUC__) && !defined(_MSC_VER)
        #define EA_ASM_STYLE_ATT 1
    #elif defined(EA_PROCESSOR_ARM)
        #define EA_ASM_STYLE_ARM 1
    #else
        #define EA_ASM_STYLE_INTEL 1
    #endif

#else
    #error Unknown platform: EABase here knows Xenon (_XBOX with _M_PPC), Windows, Linux and Android.
#endif

/// EA_PLATFORM_PTR_SIZE: size of a pointer in bytes.
#ifndef EA_PLATFORM_PTR_SIZE
    #if defined(_WIN64) || defined(__LP64__) || defined(_LP64) || defined(EA_PROCESSOR_X86_64) || defined(EA_PROCESSOR_ARM64)
        #define EA_PLATFORM_PTR_SIZE 8
    #else
        #define EA_PLATFORM_PTR_SIZE 4
    #endif
#endif

/// EA_PLATFORM_WORD_SIZE: size of a machine word (register) in bytes. Xenon has 64-bit registers
/// but 32-bit pointers; elsewhere it is the pointer size.
#ifndef EA_PLATFORM_WORD_SIZE
    #define EA_PLATFORM_WORD_SIZE EA_PLATFORM_PTR_SIZE
#endif

/// EA_MISALIGNED_SUPPORT_LEVEL: whether built-in types may be read and written unaligned
/// (0: not supported, 1: supported but slow, 2: supported and fast).
#ifndef EA_MISALIGNED_SUPPORT_LEVEL
    #if defined(EA_PROCESSOR_X86) || defined(EA_PROCESSOR_X86_64)
        #define EA_MISALIGNED_SUPPORT_LEVEL 2
    #else
        #define EA_MISALIGNED_SUPPORT_LEVEL 1
    #endif
#endif

/// EA_CACHE_LINE_SIZE: cache line size in bytes (128 on Xenon; 64 elsewhere).
#ifndef EA_CACHE_LINE_SIZE
    #define EA_CACHE_LINE_SIZE 64
#endif

#endif // INCLUDED_eaplatform_H
