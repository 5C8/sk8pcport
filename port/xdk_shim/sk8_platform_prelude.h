/* sk8_platform_prelude.h: force-included first into every C / C++ translation unit of the PC build
 * (cmake/sk8_compile.cmake, sk8_configure_target: -include before the TU's first line).
 *
 * Why: the tree tests EABase's derived configuration (EA_PROCESSOR_*, EA_SYSTEM_*_ENDIAN,
 * EA_PLATFORM_PTR_SIZE, EA_COMPILER_*, EA_PLATFORM_MICROSOFT / _DESKTOP ...) with `#if defined(...)`
 * and `#if X`. In a translation unit that had not included <eabase/eabase.h> before such a test the
 * macro was silently undefined and the wrong branch compiled (rwaudiocore csis.cpp / saems.cpp took the
 * big-endian branch on PC). With this prelude EABase's configuration exists from the first line of every
 * TU, exactly as the console build's force-included PCH / xtl.h made _XBOX-derived macros exist.
 * docs/branch_audit.md has the audit; tools/check_branches.py keeps it that way (dashboard).
 *
 * Plain C (zlib, lua, libjpeg, vp6 are C): only the preprocessor and EABase. */
#ifndef SK8_PLATFORM_PRELUDE_H
#define SK8_PLATFORM_PRELUDE_H

/* ---- the PC macro set (docs/build_plan.md section 3) -------------------------------------------
 * Normally on the command line (cmake/sk8_compile.cmake); defaulted here so a TU built by another
 * tool (try_tu.py, an IDE) sees the same configuration. */
#ifndef EA_PLATFORM_WINDOWS
    #define EA_PLATFORM_WINDOWS 1
#endif
#ifndef rwHOST_WIN32
    #define rwHOST_WIN32 1
#endif
#ifndef rwTARGET_WIN32
    #define rwTARGET_WIN32 1
#endif
#ifndef SK8_PC
    #define SK8_PC 1
#endif

/* ---- EABase: compiler, platform, processor, endianness ------------------------------------------
 * C++: all of eabase.h (configuration + sized / char types), as every EA package expects.
 * C: only the configuration headers (macros, no declarations): eabase.h's types are C++-era
 * (bool8_t is `bool`) and the C libraries (dirtysdk, zlib, lua, libjpeg, vp6) declare their own;
 * a C file that includes eabase.h itself still gets it. The macros are the same in both. */
#ifdef __cplusplus
    #include <eabase/eabase.h>
#else
    #include <eabase/config/eacompiler.h>
    #include <eabase/config/eacompilertraits.h>
#endif

/* ---- what the PC build relies on --------------------------------------------------------------- */
#if defined(EA_PLATFORM_XENON) || defined(rwHOST_XBOX2) || defined(rwTARGET_XBOX2) || defined(_XBOX) || defined(XBOX)
    #error "sk8_platform_prelude.h: an Xbox 360 platform macro is defined in the PC build"
#endif
#if !defined(EA_PLATFORM_MICROSOFT) || !defined(EA_SYSTEM_LITTLE_ENDIAN) || defined(EA_SYSTEM_BIG_ENDIAN)
    #error "sk8_platform_prelude.h: EABase did not derive the Windows / little-endian configuration"
#endif
#if !defined(EA_PROCESSOR_X86) && !defined(EA_PROCESSOR_X86_64)
    #error "sk8_platform_prelude.h: the PC build targets x86 / x64"
#endif

/* ---- Linux / POSIX hosts (docs/linux_port.md) ---------------------------------------------------
 * The MSVC C runtime names the tree calls (_stricmp, _snprintf, _aligned_malloc, the 16-bit wide-string
 * functions ...), declared on Windows by the CRT headers every TU includes. */
#if defined(SK8_POSIX)
    #include <sk8win32_crt.h>
#endif

#endif /* SK8_PLATFORM_PRELUDE_H */
