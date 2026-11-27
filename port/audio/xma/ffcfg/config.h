/* FFmpeg configuration for sk8xma (Skate 1 PC port), written by hand for the few FFmpeg 8.0 files the
 * library compiles (port/audio/xma/CMakeLists.txt). Portable C paths only: every ARCH_* / SIMD switch is 0,
 * so the same sources build for x86, x64, ARM and ARM64; host features are detected here instead of by
 * FFmpeg's configure. LGPL-2.1-or-later, like the FFmpeg code it configures. */
#ifndef SK8XMA_FFMPEG_CONFIG_H
#define SK8XMA_FFMPEG_CONFIG_H

#define FFMPEG_CONFIGURATION "sk8xma (portable C, wmapro/xma only)"
#define FFMPEG_LICENSE "LGPL version 2.1 or later"
#define CONFIG_THIS_YEAR 2025
#define FFMPEG_DATADIR "."
#define AVCONV_DATADIR "."
#define CC_IDENT "sk8xma"
#define OS_NAME "sk8xma"
#define EXTERN_PREFIX ""
#define EXTERN_ASM
#define BUILDSUF ""
#define SLIBSUF ""
#define SWS_MAX_FILTER_SIZE 256

/* architecture: none of the hand-written SIMD paths */
#define ARCH_AARCH64 0
#define ARCH_ALPHA 0
#define ARCH_ARM 0
#define ARCH_AVR32 0
#define ARCH_AVR32_AP 0
#define ARCH_AVR32_UC 0
#define ARCH_BFIN 0
#define ARCH_IA64 0
#define ARCH_LOONGARCH 0
#define ARCH_LOONGARCH32 0
#define ARCH_LOONGARCH64 0
#define ARCH_M68K 0
#define ARCH_MIPS 0
#define ARCH_MIPS64 0
#define ARCH_PARISC 0
#define ARCH_PPC 0
#define ARCH_PPC64 0
#define ARCH_RISCV 0
#define ARCH_S390 0
#define ARCH_SH4 0
#define ARCH_SPARC 0
#define ARCH_SPARC64 0
#define ARCH_TILEGX 0
#define ARCH_TILEPRO 0
#define ARCH_WASM 0
#define ARCH_X86 0
#define ARCH_X86_32 0
#define ARCH_X86_64 0

#define HAVE_ARMV5TE 0
#define HAVE_ARMV6 0
#define HAVE_ARMV6T2 0
#define HAVE_ARMV8 0
#define HAVE_NEON 0
#define HAVE_VFP 0
#define HAVE_VFPV3 0
#define HAVE_SETEND 0
#define HAVE_ALTIVEC 0
#define HAVE_VSX 0
#define HAVE_POWER8 0
#define HAVE_MMX 0
#define HAVE_MMXEXT 0
#define HAVE_SSE 0
#define HAVE_SSE2 0
#define HAVE_SSE3 0
#define HAVE_SSSE3 0
#define HAVE_SSE4 0
#define HAVE_SSE42 0
#define HAVE_AVX 0
#define HAVE_AVX2 0
#define HAVE_AVX512 0
#define HAVE_AVX512ICL 0
#define HAVE_FMA3 0
#define HAVE_FMA4 0
#define HAVE_XOP 0
#define HAVE_AESNI 0
#define HAVE_I686 0
#define HAVE_CMOV 0
#define HAVE_X86ASM 0
#define HAVE_INLINE_ASM 0
#define HAVE_MMX_INLINE 0
#define HAVE_MMX_EXTERNAL 0
#define HAVE_SSE2_EXTERNAL 0
#define HAVE_AVX_EXTERNAL 0
#define HAVE_AVX2_EXTERNAL 0
#define HAVE_NEON_INLINE 0
#define HAVE_SIMD_ALIGN_16 1
#define HAVE_SIMD_ALIGN_32 1
#define HAVE_SIMD_ALIGN_64 0
#define HAVE_LOCAL_ALIGNED 1
#define HAVE_FAST_CLZ 1
#define HAVE_FAST_CMOV 0
#define HAVE_FAST_UNALIGNED 0      /* portable: intreadwrite uses byte reads */
#define HAVE_FAST_64BIT 0
#define HAVE_RDTSC 0
#define HAVE_MM_EMPTY 0

#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
#define HAVE_BIGENDIAN 1
#else
#define HAVE_BIGENDIAN 0
#endif

/* toolchain */
#define HAVE_ATTRIBUTE_PACKED 1
#define HAVE_ATTRIBUTE_MAY_ALIAS 1
#define HAVE_EBP_AVAILABLE 0
#define HAVE_EBX_AVAILABLE 0
#define HAVE_PRAGMA_DEPRECATED 1
#define HAVE_SYMVER 0
#define HAVE_THREADS 1
#define HAVE_ATOMICS_NATIVE 1

/* host OS */
#if defined(_WIN32)
#define HAVE_W32THREADS 1
#define HAVE_PTHREADS 0
#define HAVE_OS2THREADS 0
#define HAVE_DOS_PATHS 1
#define HAVE_IO_H 1
#define HAVE_UNISTD_H 0
#define HAVE_SYS_PARAM_H 0
#define HAVE_ALIGNED_MALLOC 1
#define HAVE_POSIX_MEMALIGN 0
#define HAVE_MEMALIGN 0
#define HAVE_MALLOC_H 1
#define HAVE_GETPROCESSAFFINITYMASK 1
#define HAVE_GETSTDHANDLE 1
#define HAVE_SETCONSOLETEXTATTRIBUTE 1
#define HAVE_ISATTY 1
#define HAVE_KBHIT 1
#define HAVE_WINDOWS_H 1
#define HAVE_WINRT 0
#define HAVE_UWP 0
#define HAVE_SYSCONF 0
#define HAVE_SCHED_GETAFFINITY 0
#define HAVE_SYSCTL 0
#define HAVE_STRERROR_R 0
#define HAVE_GETAUXVAL 0
#define HAVE_ELF_AUX_INFO 0
#else
#define HAVE_W32THREADS 0
#define HAVE_PTHREADS 1
#define HAVE_OS2THREADS 0
#define HAVE_DOS_PATHS 0
#define HAVE_IO_H 0
#define HAVE_UNISTD_H 1
#define HAVE_SYS_PARAM_H 1
#define HAVE_ALIGNED_MALLOC 0
#define HAVE_POSIX_MEMALIGN 1
#define HAVE_MEMALIGN 0
#define HAVE_MALLOC_H 0
#define HAVE_GETPROCESSAFFINITYMASK 0
#define HAVE_GETSTDHANDLE 0
#define HAVE_SETCONSOLETEXTATTRIBUTE 0
#define HAVE_ISATTY 1
#define HAVE_KBHIT 0
#define HAVE_WINDOWS_H 0
#define HAVE_WINRT 0
#define HAVE_UWP 0
#define HAVE_SYSCONF 1
#define HAVE_SCHED_GETAFFINITY 0
#define HAVE_SYSCTL 0
#define HAVE_STRERROR_R 1
#define HAVE_GETAUXVAL 0
#define HAVE_ELF_AUX_INFO 0
#endif
#define HAVE_VALGRIND_VALGRIND_H 0
#define HAVE_CBRT 1
#define HAVE_CBRTF 1
#define HAVE_COPYSIGN 1
#define HAVE_ERF 1
#define HAVE_EXP2 1
#define HAVE_EXP2F 1
#define HAVE_EXPF 1
#define HAVE_HYPOT 1
#define HAVE_ISFINITE 1
#define HAVE_ISINF 1
#define HAVE_ISNAN 1
#define HAVE_LDEXPF 1
#define HAVE_LLRINT 1
#define HAVE_LLRINTF 1
#define HAVE_LOG2 1
#define HAVE_LOG2F 1
#define HAVE_LOG10F 1
#define HAVE_LRINT 1
#define HAVE_LRINTF 1
#define HAVE_POWF 1
#define HAVE_RINT 1
#define HAVE_ROUND 1
#define HAVE_ROUNDF 1
#define HAVE_SINF 1
#define HAVE_TRUNC 1
#define HAVE_TRUNCF 1
#define HAVE_GMTIME_R 0
#define HAVE_LOCALTIME_R 0

/* library features */
#define CONFIG_SMALL 0
#define CONFIG_MEMORY_POISONING 0
#define CONFIG_VALGRIND_BACKTRACE 0
#define CONFIG_HARDCODED_TABLES 0
#define CONFIG_RUNTIME_CPUDETECT 0
#define CONFIG_SAFE_BITSTREAM_READER 1
#define CONFIG_FTRAPV 0
#define CONFIG_GPL 0
#define CONFIG_VERSION3 0
#define CONFIG_NONFREE 0
#define CONFIG_SHARED 0
#define CONFIG_STATIC 1
#define CONFIG_AVCODEC 1
#define CONFIG_AVUTIL 1
#define CONFIG_FRAME_THREAD_ENCODER 0
#define CONFIG_PIXELUTILS 0
#define CONFIG_LCMS2 0

#endif
