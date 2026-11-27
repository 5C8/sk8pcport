# Toolchain of the Linux build (docs/linux_port.md): 32-bit x86 (i686) ELF with clang + lld.
#
# The game is a 32-bit program (docs/DECISIONS.md 2026-11-17: the data layouts and ~650 pointer -> 32-bit sites
# need a 32-bit address space), so the Linux build is i686, as the Windows one. It runs on any x86-64 Linux with
# the 32-bit runtime libraries (glibc, libstdc++, Vulkan loader + driver; Steam's i386 set has them).
#
#   SK8_LINUX_SYSROOT  "" (default) = the host's multilib (Debian/Ubuntu: gcc-multilib g++-multilib
#                      libvulkan-dev:i386 ...); or a directory with an i386 root (tools/linux/make_sysroot.sh
#                      makes one without root rights from the distribution's i386 packages).
#   SK8_LLVM_DIR       an LLVM install (bin/clang, bin/ld.lld, bin/llvm-ar), e.g. the official LLVM-23.x-Linux-X64
#                      release; else clang${SK8_CLANG_SUFFIX} from PATH. The tree needs clang 23 or newer
#                      (-fno-strict-bool, cmake/sk8_compile.cmake), as on Windows.
#   SK8_CLANG_SUFFIX   e.g. "-23": clang-23 / clang++-23 from PATH (empty: plain clang / clang++).

set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR i686)

if(NOT DEFINED SK8_LLVM_DIR)
  set(SK8_LLVM_DIR "$ENV{SK8_LLVM_DIR}")
endif()
set(SK8_LLVM_DIR "${SK8_LLVM_DIR}" CACHE PATH "LLVM install with clang 23+ (empty: clang from PATH)")
if(NOT DEFINED SK8_CLANG_SUFFIX)
  set(SK8_CLANG_SUFFIX "$ENV{SK8_CLANG_SUFFIX}")
endif()
if(NOT DEFINED SK8_LINUX_SYSROOT)
  set(SK8_LINUX_SYSROOT "$ENV{SK8_LINUX_SYSROOT}")
endif()
set(SK8_CLANG_SUFFIX "${SK8_CLANG_SUFFIX}" CACHE STRING "clang name suffix (e.g. -20)")
set(SK8_LINUX_SYSROOT "${SK8_LINUX_SYSROOT}" CACHE PATH "i386 sysroot (empty: the host's multilib)")

if(SK8_LLVM_DIR)
  set(CMAKE_C_COMPILER   "${SK8_LLVM_DIR}/bin/clang")
  set(CMAKE_CXX_COMPILER "${SK8_LLVM_DIR}/bin/clang++")
  set(CMAKE_AR           "${SK8_LLVM_DIR}/bin/llvm-ar" CACHE FILEPATH "")
  set(CMAKE_RANLIB       "${SK8_LLVM_DIR}/bin/llvm-ranlib" CACHE FILEPATH "")
  set(CMAKE_NM           "${SK8_LLVM_DIR}/bin/llvm-nm" CACHE FILEPATH "")
else()
  set(CMAKE_C_COMPILER   clang${SK8_CLANG_SUFFIX})
  set(CMAKE_CXX_COMPILER clang++${SK8_CLANG_SUFFIX})
endif()
set(CMAKE_ASM_COMPILER "${CMAKE_C_COMPILER}")   # .S files (the built-in shader containers: .incbin)
set(CMAKE_C_COMPILER_TARGET   i686-linux-gnu)
set(CMAKE_ASM_COMPILER_TARGET i686-linux-gnu)
set(CMAKE_CXX_COMPILER_TARGET i686-linux-gnu)
set(CMAKE_LINKER_TYPE LLD)

if(SK8_LINUX_SYSROOT)
  set(CMAKE_SYSROOT "${SK8_LINUX_SYSROOT}")
  set(CMAKE_FIND_ROOT_PATH "${SK8_LINUX_SYSROOT}")
  set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
  set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
  set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
  set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
  # pkg-config (SDL3's optional X11 / Wayland / PipeWire / PulseAudio checks) inside the sysroot.
  set(ENV{PKG_CONFIG_SYSROOT_DIR} "${SK8_LINUX_SYSROOT}")
  set(ENV{PKG_CONFIG_LIBDIR} "${SK8_LINUX_SYSROOT}/usr/lib/i386-linux-gnu/pkgconfig:${SK8_LINUX_SYSROOT}/usr/share/pkgconfig")
  set(ENV{PKG_CONFIG_PATH} "")
else()
  set(ENV{PKG_CONFIG_LIBDIR} "/usr/lib/i386-linux-gnu/pkgconfig:/usr/lib32/pkgconfig:/usr/share/pkgconfig")
endif()

# The Windows i686 target's baseline: SSE2 with SSE scalar float math (_M_IX86_FP 2), not x87.
# 64-bit file offsets and time_t, as the MSVC runtime has (and stat() works on file systems with 64-bit inode
# numbers: without it a 32-bit stat fails with EOVERFLOW, e.g. on WSL's drvfs or large XFS volumes).
set(CMAKE_C_FLAGS_INIT "-msse2 -mfpmath=sse -D_FILE_OFFSET_BITS=64 -D_TIME_BITS=64")
set(CMAKE_CXX_FLAGS_INIT "-msse2 -mfpmath=sse -D_FILE_OFFSET_BITS=64 -D_TIME_BITS=64")
# Executables are not position independent (the game's objects are built with -fno-pic: cmake/sk8_compile.cmake).
set(CMAKE_EXE_LINKER_FLAGS_INIT "-no-pie")
