# Compile definitions and options shared by every library of the PC build.
# docs/build_plan.md section "Macro set" explains each choice.

# ---- platform / flavour macros ---------------------------------------------------------------
# Replaces the Xbox build's _XBOX / XBOX / _XBOX_VER=200 (never defined here).
set(SK8_DEFINITIONS
  EA_PLATFORM_WINDOWS=1     # EABase platform (pre-defined so bulk units can test it before any include)
  rwHOST_WIN32=1            # RenderWare host (build machine/OS services); xbox2 twin: rwHOST_XBOX2
  rwTARGET_WIN32=1          # RenderWare target (data layout / device); xbox2 twin: rwTARGET_XBOX2
  EA_DEBUG=1                # "zd" = Debug-Opt: asserts and debug features stay in
  RWDEBUG=1
  SK8_VMX_FMA=1             # VMX128 compat layer: __vmaddfp/__vnmsubfp fused, as on the console
  SK8_PC=1                  # port-only code that has no EA-era macro (shims, stubs)
  WIN32
  _WINDOWS
  WIN32_LEAN_AND_MEAN
  NOMINMAX
  _CRT_SECURE_NO_WARNINGS
  _CRT_NONSTDC_NO_WARNINGS
  _CRT_NONSTDC_NO_DEPRECATE
  _SCL_SECURE_NO_WARNINGS
  _SILENCE_ALL_CXX17_DEPRECATION_WARNINGS
  _WINSOCK_DEPRECATED_NO_WARNINGS
  _USE_MATH_DEFINES
)

# ---- language / dialect ----------------------------------------------------------------------
# The tree was written for VC8 (2005).  C++14 is the oldest dialect the current Microsoft STL
# accepts; MSVC-compatibility + delayed template parsing give VC8's lenient template lookup.
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_C_STANDARD 90)        # K&R definitions / implicit int in zlib, libjpeg, lua, vp6
set(CMAKE_C_EXTENSIONS ON)

set(SK8_ARCH_FLAGS "-mavx2 -mfma" CACHE STRING "CPU baseline: FMA3 is the minimum (the console vmaddfp is fused; port/compat/README.md)")
separate_arguments(_sk8_arch NATIVE_COMMAND "${SK8_ARCH_FLAGS}")

# Warning flags. Default: none shown (the tree's thousands of VC8-era warnings are not actionable).
# That is -Wno-everything, not -w: -w would also silence the -Werror= promotions below. The UB-audit
# build dir (docs/ub_audit.md) passes the UB classes instead. A cached "-w" is read as the default.
set(SK8_WARNING_FLAGS "-Wno-everything" CACHE STRING "warning flags of every library (docs/ub_audit.md for the audit set)")
if(SK8_WARNING_FLAGS STREQUAL "-w")
  set(_sk8_warn -Wno-everything)
else()
  separate_arguments(_sk8_warn NATIVE_COMMAND "${SK8_WARNING_FLAGS}")
endif()
# Undefined-behaviour classes clang exploits and the Xbox compiler did not: errors in every library
# (all at 0 sites, docs/ub_audit.md), so a new `a[n] = n++`, full-width constant shift or missing
# return fails the build instead of becoming a gameplay bug.
set(SK8_UB_ERRORS
  -Werror=unsequenced
  -Werror=shift-count-overflow
  -Werror=shift-count-negative
  -Werror=shift-negative-value
  -Werror=return-type
  -Werror=sometimes-uninitialized
  -Werror=null-dereference
  -Werror=tautological-undefined-compare
  -Werror=undefined-bool-conversion
  -Werror=varargs
  -Werror=return-stack-address
  -Werror=dangling
  -Werror=integer-overflow
  -Werror=division-by-zero
  -Werror=mismatched-new-delete
)
# Extra flags of every library, for audit builds only (e.g. the UBSan dir: docs/ub_audit.md).
set(SK8_EXTRA_FLAGS "" CACHE STRING "extra compile flags of every library (audit builds; default empty)")
separate_arguments(_sk8_extra NATIVE_COMMAND "${SK8_EXTRA_FLAGS}")

set(SK8_COMMON_OPTIONS
  ${_sk8_arch}
  -ffp-contract=off             # no fused multiply-add: keep the PPC non-fused results reproducible
  -fno-strict-aliasing          # VC8-era code type-puns freely (docs/DECISIONS.md, 2026-11-19)
  # The console's semantics where C++ says undefined and clang optimises on it (docs/ub_audit.md):
  -fwrapv                       # signed overflow wraps (PowerPC add / mullw)
  -fno-strict-return            # falling off a non-void function returns garbage, not "unreachable"
  -fno-strict-bool              # a bool byte other than 0/1 is true (lbz + cmpwi 0), as cl tested it
  -fms-extensions
  -fms-compatibility
  ${_sk8_extra}
  ${_sk8_warn}                  # none by default: warnings are not actionable yet; errors are the dashboard's subject
  ${SK8_UB_ERRORS}
  -ferror-limit=${SK8_ERROR_LIMIT}
  -fno-caret-diagnostics
  -fno-diagnostics-fixit-info
  -fdiagnostics-absolute-paths
  -fno-color-diagnostics
)
# ---- Linux / POSIX hosts (docs/linux_port.md) ---------------------------------------------------
# The game keeps its Windows personality on Linux: the same EA_PLATFORM_WINDOWS / rwHOST_WIN32 code paths
# and the same MSVC data layouts as the Windows build, with the Win32 subset the code calls implemented on
# POSIX (port/compat/win32: <windows.h> & co. and their implementation). So:
#   * the Microsoft compiler macros the Windows clang predefines (_MSC_VER, _M_IX86, ...), not _WIN32 (that
#     one keeps meaning "the host is Windows": the platform layer, SDL, the RHI);
#   * the MSVC x86 ABI's layouts: 16-bit wchar_t, 8-byte aligned double / long long in structs, MS bit-field
#     packing, 64-bit long double;
#   * no PIC: the executable is not position independent (i386 PIC costs a register).
if(NOT WIN32)
  list(APPEND SK8_DEFINITIONS
    SK8_POSIX=1
    _MSC_VER=1944
    _MSC_FULL_VER=194435228
    _M_IX86=600
    _INTEGRAL_MAX_BITS=64
    _NATIVE_WCHAR_T_DEFINED=1
    _WCHAR_T_DEFINED=1
    # glibc's <sys/select.h> (pulled in by <stdlib.h>) would declare a BSD fd_set and select(): game code gets
    # Winsock's from port/compat/win32/include/winsock2.h instead.
    _SYS_SELECT_H=1
  )
  # -fms-compatibility hides clang's GCC identity (__GNUC__, __STDC__, the __GCC_ATOMIC_* set ...) that glibc and
  # libstdc++ need: give the headers the values clang predefines outside MSVC mode on this target (C and C++
  # differ in the inline flavour), and the MSVC version of the Windows clang (char16_t keywords, 2015+ rules).
  set(_sk8_gnu_id __GNUC__=4 __GNUC_MINOR__=2 __GNUC_PATCHLEVEL__=1 __STDC__=1 __GXX_ABI_VERSION=1002)
  foreach(_t BOOL CHAR CHAR16_T CHAR32_T WCHAR_T SHORT INT LONG LLONG POINTER)
    list(APPEND _sk8_gnu_id __GCC_ATOMIC_${_t}_LOCK_FREE=2)
  endforeach()
  list(APPEND _sk8_gnu_id __GCC_ATOMIC_TEST_AND_SET_TRUEVAL=1)
  list(TRANSFORM _sk8_gnu_id PREPEND -D)
  set(SK8_POSIX_CXX_IDENTITY ${_sk8_gnu_id} -D__GNUG__=4 -D__GNUC_GNU_INLINE__=1 -D__GXX_RTTI=1 -D__GXX_WEAK__=1
      -D__GXX_EXPERIMENTAL_CXX0X__=1)
  set(SK8_POSIX_C_IDENTITY ${_sk8_gnu_id} -D__GNUC_STDC_INLINE__=1)
  # 16-bit wchar_t: LLVM's loop idiom pass turns hand-written 16-bit string loops (LocalizerManager::StringLength,
  # our own sk8w_wcslen ...) into calls of the C library's wcslen, which glibc implements for 32-bit wchar_t:
  # wrong lengths -> undersized buffers -> heap corruption. Keep the wide C functions unknown to the optimiser.
  set(SK8_NO_WIDE_BUILTINS -fno-builtin-wcslen -fno-builtin-wcsnlen -fno-builtin-wcschr -fno-builtin-wcscmp
      -fno-builtin-wcsncmp -fno-builtin-wmemchr -fno-builtin-wmemcmp -fno-builtin-wmemcpy -fno-builtin-wmemmove
      -fno-builtin-wmemset -fno-builtin-wcscpy -fno-builtin-wcsncpy)
  list(APPEND SK8_COMMON_OPTIONS
    -fms-compatibility-version=19.44
    ${SK8_NO_WIDE_BUILTINS}
    -fshort-wchar
    -malign-double
    -mms-bitfields
    -mlong-double-64
    -fno-pic
    -Wno-error=ignored-attributes
  )
endif()

set(SK8_CXX_OPTIONS
  ${SK8_POSIX_CXX_IDENTITY}
  -fdelayed-template-parsing
  # No C++ exceptions, as the Xbox build (no try/catch in the tree; the PDB declares the classes'
  # placement operator deletes without a body: nothing referenced them). With exceptions on, every
  # placement new-expression references its matching placement delete.
  -fno-exceptions
  -D_HAS_EXCEPTIONS=0
  # VC8 accepted these; clang makes them hard errors unless told otherwise.
  -Wno-error=c++11-narrowing
  -Wno-c++11-narrowing
  -Wno-error=non-pod-varargs
  -Wno-error=invalid-token-paste
  -Wno-error=reserved-user-defined-literal
  -Wno-reserved-user-defined-literal
  -Wno-error=microsoft-cast
  -Wno-error=address-of-temporary
  -Wno-error=incompatible-ms-struct
  -Wno-error=register
  -Wno-error=dynamic-exception-spec
  -Wno-error=invalid-constexpr
)
set(SK8_C_OPTIONS
  ${SK8_POSIX_C_IDENTITY}
  -Wno-error=implicit-function-declaration
  -Wno-error=implicit-int
  -Wno-error=int-conversion
  -Wno-error=incompatible-pointer-types
  -Wno-error=incompatible-function-pointer-types
  -Wno-error=return-type
)

set(SK8_PRELUDE ${CMAKE_SOURCE_DIR}/port/xdk_shim/sk8_platform_prelude.h)

# sk8_configure_target(<target>): apply the shared settings.
function(sk8_configure_target tgt)
  target_include_directories(${tgt} PRIVATE ${SK8_INCLUDE_DIRS})
  target_compile_definitions(${tgt} PRIVATE ${SK8_DEFINITIONS})
  target_compile_options(${tgt} PRIVATE
    # First in every TU (before pch.h): EABase's EA_PLATFORM_* / EA_PROCESSOR_* / EA_SYSTEM_*_ENDIAN /
    # EA_COMPILER_* exist from line 1, so no `#if defined(EA_...)` can silently take the console branch
    # (docs/branch_audit.md; tools/check_branches.py checks it).
    -include${SK8_PRELUDE}
    ${SK8_COMMON_OPTIONS}
    $<$<COMPILE_LANGUAGE:CXX>:${SK8_CXX_OPTIONS}>
    $<$<COMPILE_LANGUAGE:C>:${SK8_C_OPTIONS}>)
  # The libraries that do use C++ exceptions keep them (unit: TestRunner catches a throwing test).
  if(";${SK8_EXCEPTION_TARGETS};" MATCHES ";${tgt};")
    target_compile_options(${tgt} PRIVATE
      $<$<COMPILE_LANGUAGE:CXX>:-fexceptions -fcxx-exceptions -U_HAS_EXCEPTIONS>)
  endif()
endfunction()
set(SK8_EXCEPTION_TARGETS unit)

# sk8_force_include(<target> <header>): what /Yu<header> + /FI did in the original build.
# With SK8_USE_PCH=ON the header is really precompiled; OFF (default while the tree does not
# compile) it is textually force-included so every TU reports its own errors.
function(sk8_force_include tgt header)
  if(SK8_USE_PCH)
    target_precompile_headers(${tgt} PRIVATE ${header})
  else()
    target_compile_options(${tgt} PRIVATE $<$<COMPILE_LANGUAGE:CXX>:-include${header}>)
  endif()
endfunction()

# sk8_c_as_cxx(<target>): compile the target's .c files as C++.
# Several packages keep C++ in .c files (namespaces, bool, classes as parameters): the original
# projects built them with /TP.  Also needed for .c files that use VMX intrinsics, because the
# compat layer in port/compat/ppc is C++ only.
function(sk8_c_as_cxx tgt)
  get_target_property(_srcs ${tgt} SOURCES)
  foreach(_s IN LISTS _srcs)
    if(_s MATCHES "\.c$")
      set_source_files_properties(${_s} PROPERTIES LANGUAGE CXX)
    endif()
  endforeach()
endfunction()
