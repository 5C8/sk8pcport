// vmx128.h - Xbox 360 VMX128 / AltiVec intrinsic compatibility layer (__vector4 and __v*/__lv*/__stv*).
//
// Replaces the XDK <vectorintrinsics.h>. Header-only, C++14, no global state.
//
// ============================================================================================
// THE MODEL
// ============================================================================================
// 1. __vector4 is the XDK type: a 16-byte, 16-byte-aligned union of {x,y,z,w}, float v[4] and
//    unsigned int u[4]. Element 0 (x, v[0], u[0]) is the PowerPC "most significant / lowest
//    address" element, exactly as on the console.
//
// 2. LANE RULE. Word element i lives in host lane i (v[i] / u[i] / SSE lane i), in the host's
//    native byte order. So a float[4] / uint32[4] in PC memory IS a valid __vector4 image, and
//    __lvx / __stvx are plain aligned 16-byte loads/stores.
//
// 3. LOGICAL BYTE NUMBERING. Every operation that looks inside a word (bytes, halfwords, the
//    128-bit value) is defined on the big-endian numbering the PowerPC code was written for:
//        logical byte  j (0..15) = the (j%4)-th MOST significant byte of word j/4
//                                = (u[j/4] >> (8*(3 - j%4))) & 0xFF
//        logical half  h (0..7)  = (u[h/2] >> (16*(1 - h%2))) & 0xFFFF
//        the 128-bit value       = u[0]<<96 | u[1]<<64 | u[2]<<32 | u[3]
//    __vperm, __vsldoi, __lvsl/__lvsr, __vpk*, __vupk*, __vmrg*b/h, __vsplt[bh], __vsl/__vsr,
//    __vslo/__vsro, all b/h arithmetic and compares use this numbering. Results are therefore
//    the same *values per element* the console produced: a permute control word 0x00010203
//    still means "word 0 of A", __vsldoi(a,b,4) still shifts by one word, __vupkhsh still
//    sign-extends the high halfword of each of the first two words, and so on.
//    On a little-endian host, logical byte j is at memory offset j^3 inside the __vector4 and
//    logical halfword h is the native uint16 at index h^1.
//
// 4. MEMORY CAVEAT (the one thing this layer cannot fix by itself). Rule 2 says memory is
//    read as four native 32-bit lanes. That is right for float / int32 data, but data that the
//    console code treated as a stream of BYTES or of 16-bit values does not come out in the
//    logical order of rule 3:
//        memory bytes   m0 m1 m2 m3   -> word 0 = logical bytes  m3 m2 m1 m0
//        memory uint16  s0 s1         -> word 0 = logical halves s1 s0
//    This applies to every load and store: __lvx/__stvx, __lvlx/__lvrx/__stvlx/__stvrx,
//    direct `*(__vector4*)p` casts, and permute-control tables declared as byte arrays.
//    Implemented interpretation: RAW MEMORY IMAGE ("element preserving for 32-bit lanes").
//        __lvlx(ea):  image[k] = mem[ea + k]            for k <  16 - (ea & 15), else 0
//        __lvrx(ea):  image[k] = mem[ea - 16 + k]       for k >= 16 - (ea & 15), else 0
//        __stvlx / __stvrx: the same bytes, written back.   (image = the 16 bytes of the
//        __vector4 object.) No access crosses the 16-byte block the hardware touches.
//    Why: __vor(__lvlx(p,0), __lvrx(p,16)) must load an unaligned float[4] correctly and agree
//    with __lvx on aligned data; 4-byte aligned partial loads (`__vspltw(__lvlx(&f,0),0)`,
//    3-float vertices) then also match the console element for element. For addresses that are
//    not 4-byte aligned, a lone __lvlx/__lvrx differs from the console (the pair still gives
//    the raw image).
//    For byte / 16-bit streams convert explicitly at the load or store site:
//        sk8_vmx_bytes(v)   : image <-> logical bytes   (byte-reverse each word; involution)
//        sk8_vmx_halves(v)  : image <-> logical halves  (rotate each word by 16; involution)
//        sk8_vmx_lvx_u8 / sk8_vmx_lvx_u16 / sk8_vmx_loadu_u8 / sk8_vmx_loadu_u16 and the
//        matching sk8_vmx_stvx_* / sk8_vmx_storeu_* helpers do load/store + conversion.
//    README.md lists every call site in the game that needs this audit.
//
//    Typed element accesses (__lvebx/__lvehx/__lvewx, __stvebx/__stvehx/__stvewx) know the
//    element size, so they ARE value- and index-preserving: the native uint8/uint16/uint32 at
//    the address goes to / comes from the logical element the console used.
//
// 5. __lvx/__stvx ignore the low 4 address bits like the hardware (the game uses
//    `__vperm(__lvx(p,0), __lvx(p,15), __lvsl(p,0))`). The lvsl idiom yields the raw image
//    only when p is 4-byte aligned.
//
// Floating point
//  * __vmaddfp/__vnmsubfp: SK8_VMX_FMA=0 (default) multiply then add, two roundings, on every
//    CPU; SK8_VMX_FMA=1 fused (single rounding, as on the console; hardware FMA when the
//    translation unit is built with it, otherwise a correctly rounded software fma).
//    Build with -ffp-contract=off (or on), never =fast, or the compiler re-fuses behind us.
//  * __vrefp/__vrsqrtefp are EXACT 1/x and 1/sqrt(x) (divide; sqrt then divide), not the
//    console's ~12-bit estimates, so results are identical on every host CPU.
//  * __vmsum3fp/__vmsum4fp: products summed left to right, never fused, replicated to all lanes.
//  * __vexptefp/__vlogefp: libm exp2f/log2f per lane (not used by the game).
//  * VMX128 runs in non-Java mode on the console (denormal inputs/results flushed to zero).
//    This layer does NOT flush and does NOT touch MXCSR; denormals follow IEEE.
//  * Rounding conversions assume the default MXCSR rounding mode (nearest even).
//  * A generated default NaN is the host's (x86: 0xFFC00000; console: 0x7FC00000).
//
// Back-ends: SSE (SSE2 baseline; SSSE3 / SSE4.1 / AVX2 / FMA paths when enabled for the
// translation unit) and the portable scalar reference (SK8_VMX_SCALAR=1), which is also the
// test oracle. A NEON back-end slots in as a third namespace next to vmx128_sse.h.
// ============================================================================================
#ifndef SK8_PPC_VMX128_H
#define SK8_PPC_VMX128_H

#ifndef __cplusplus
#error "vmx128.h is C++ only (compile C sources that use VMX intrinsics as C++)"
#endif

#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <math.h>

// ---- policy macros ---------------------------------------------------------------------------
#ifndef SK8_VMX_SCALAR
#define SK8_VMX_SCALAR 0 // 1 = use the portable scalar reference back-end
#endif
#ifndef SK8_VMX_FMA
#define SK8_VMX_FMA 0 // 0 = mul then add, 1 = fused multiply-add
#endif

// ---- compiler glue ---------------------------------------------------------------------------
#if defined(_MSC_VER) && !defined(__clang__)
#define SK8_VMX_INLINE static __forceinline
#define SK8_VMX_ALIGN16 __declspec(align(16))
#pragma warning(push)
#pragma warning(disable : 4201) // nameless struct/union
#else
#define SK8_VMX_INLINE static inline __attribute__((always_inline))
#define SK8_VMX_ALIGN16 __attribute__((aligned(16)))
#endif

#if defined(__SSE2__) || defined(_M_X64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
#define SK8_VMX_X86_SSE2 1
#include <emmintrin.h>
#else
#define SK8_VMX_X86_SSE2 0
#endif
#define SK8_VMX_HAVE_SSE (SK8_VMX_X86_SSE2 && !SK8_VMX_SCALAR)

// ---- the type (same members as the XDK declaration) ------------------------------------------
#if SK8_VMX_X86_SSE2
// The __m128 member supplies the 16-byte alignment (MSVC x86 refuses by-value parameters of
// types aligned with __declspec(align)); it is not part of the XDK type, do not use it in
// game code.
typedef struct __vector4
{
    union
    {
        struct
        {
            float x;
            float y;
            float z;
            float w;
        };
        float v[4];
        unsigned int u[4];
        __m128 sk8_m128;
    };
} __vector4;
#else
typedef struct SK8_VMX_ALIGN16 __vector4
{
    union
    {
        struct
        {
            float x;
            float y;
            float z;
            float w;
        };
        float v[4];
        unsigned int u[4];
    };
} __vector4;
#endif

typedef enum __VECTOR_PACK_TYPES
{
    VPACK_D3DCOLOR = 0x00,
    VPACK_NORMSHORT2 = 0x01,
    VPACK_NORMPACKED32 = 0x02,
    VPACK_FLOAT16_2 = 0x03,
    VPACK_NORMSHORT4 = 0x04,
    VPACK_FLOAT16_4 = 0x05,
    VPACK_NORMPACKED64 = 0x06,
} __VECTOR_PACK_TYPES;

typedef enum __VECTOR_PACK_MASK
{
    VPACK_32 = 1,   // inserts one 32-bit value based on shift
    VPACK_64LO = 2, // inserts one 64-bit value based on shift (only the low word for shift 3)
    VPACK_64HI = 3, // same, but only the high word for shift 3
} __VECTOR_PACK_MASK;

// CR values written by the recording compares (__vcmp*R): the CR6 field in mfcr position.
#define SK8_VMX_CR6_ALL_TRUE 0x00000080u  // every element compared true
#define SK8_VMX_CR6_ALL_FALSE 0x00000020u // no element compared true (vcmpbfp: all in bounds)

// ---- back-ends -------------------------------------------------------------------------------
#include "vmx128_ref.h" // namespace sk8vmx_ref : always available (oracle + fallbacks)
#if SK8_VMX_HAVE_SSE
#include "vmx128_sse.h" // namespace sk8vmx_sse
#define SK8_VMX_BACKEND sk8vmx_sse
#else
#define SK8_VMX_BACKEND sk8vmx_ref
#endif
// Publish the intrinsics (and only them) of the selected back-end in the global namespace.
#define SK8_VMX_NAME(name) using SK8_VMX_BACKEND::name;
#include "vmx128_names.h"
#undef SK8_VMX_NAME

// ---- XDK macros ------------------------------------------------------------------------------
#define __vcsxwfp __vcfsx
#define __vcuxwfp __vcfux
#define __vcfpsxws __vctsxs
#define __vcfpuxws __vctuxs
#define __vzero() __vspltisw(0)
#define __vdot3fp __vmsum3fp
#define __vdot4fp __vmsum4fp
#define VPERMWI_CONST(x, y, z, w) ((((x)&3) << 6) | (((y)&3) << 4) | (((z)&3) << 2) | ((w)&3))
#define __loadunalignedvector(ptr) __vor(__lvlx(ptr, 0), __lvrx(ptr, 16))
#define __storeunalignedvector(v, ptr) (__stvlx(v, ptr, 0), __stvrx(v, ptr, 16))
#define __loadunalignedvectorelement(v, ptr, dstelem)                                              \
    {                                                                                              \
        __vector4 tmp = __lvlx(ptr, 0);                                                            \
        v = __vrlimi(v, tmp, 0x8 >> (dstelem), (4 - (dstelem)) % 4);                               \
    }

// ---- porting helpers for byte / 16-bit streams (see MEMORY CAVEAT) ----------------------------
// image <-> logical bytes: byte-reverse every word.
SK8_VMX_INLINE __vector4 sk8_vmx_bytes(__vector4 a)
{
    __vector4 r;
    for (int i = 0; i < 4; ++i)
    {
        unsigned int x = a.u[i];
        r.u[i] = (x >> 24) | ((x >> 8) & 0xFF00u) | ((x << 8) & 0xFF0000u) | (x << 24);
    }
    return r;
}
// image <-> logical halfwords: swap the two halves of every word.
SK8_VMX_INLINE __vector4 sk8_vmx_halves(__vector4 a)
{
    __vector4 r;
    for (int i = 0; i < 4; ++i)
        r.u[i] = (a.u[i] << 16) | (a.u[i] >> 16);
    return r;
}
// Aligned / unaligned loads and stores of uint8[16] and uint16[8] data in logical order
// (logical byte j = p[j], logical halfword h = p[h]).
SK8_VMX_INLINE __vector4 sk8_vmx_loadu_raw(const void *p)
{
    __vector4 r;
    memcpy(&r, p, 16);
    return r;
}
SK8_VMX_INLINE void sk8_vmx_storeu_raw(__vector4 v, void *p) { memcpy(p, &v, 16); }
SK8_VMX_INLINE __vector4 sk8_vmx_lvx_u8(const void *base, int off) { return sk8_vmx_bytes(__lvx(base, off)); }
SK8_VMX_INLINE __vector4 sk8_vmx_lvx_u16(const void *base, int off) { return sk8_vmx_halves(__lvx(base, off)); }
SK8_VMX_INLINE void sk8_vmx_stvx_u8(__vector4 v, void *base, int off) { __stvx(sk8_vmx_bytes(v), base, off); }
SK8_VMX_INLINE void sk8_vmx_stvx_u16(__vector4 v, void *base, int off) { __stvx(sk8_vmx_halves(v), base, off); }
SK8_VMX_INLINE __vector4 sk8_vmx_loadu_u8(const void *p) { return sk8_vmx_bytes(sk8_vmx_loadu_raw(p)); }
SK8_VMX_INLINE __vector4 sk8_vmx_loadu_u16(const void *p) { return sk8_vmx_halves(sk8_vmx_loadu_raw(p)); }
SK8_VMX_INLINE void sk8_vmx_storeu_u8(__vector4 v, void *p) { sk8_vmx_storeu_raw(sk8_vmx_bytes(v), p); }
SK8_VMX_INLINE void sk8_vmx_storeu_u16(__vector4 v, void *p) { sk8_vmx_storeu_raw(sk8_vmx_halves(v), p); }
// Initializers of constant byte tables that are read back as a vector (__lvx of an unsigned char[16],
// a union of unsigned char[16] and __vector4): list the 16 bytes in console (logical) order, the
// macro stores each word's four bytes reversed so that the vector image has logical byte j = bj.
// SK8_VMX_HALVES_INIT does the same for unsigned short[8] tables (logical halfword h = hh).
#define SK8_VMX_BYTES_INIT(b0, b1, b2, b3, b4, b5, b6, b7, b8, b9, b10, b11, b12, b13, b14, b15)            \
    b3, b2, b1, b0, b7, b6, b5, b4, b11, b10, b9, b8, b15, b14, b13, b12
#define SK8_VMX_HALVES_INIT(h0, h1, h2, h3, h4, h5, h6, h7) h1, h0, h3, h2, h5, h4, h7, h6
// Index of logical byte j / logical halfword h of a vector image viewed as unsigned char[16] /
// unsigned short[8] (code that writes single elements of a vector through a byte pointer).
#define SK8_VMX_BYTE_INDEX(j) ((j) ^ 3)
#define SK8_VMX_HALF_INDEX(h) ((h) ^ 1)

#if defined(_MSC_VER) && !defined(__clang__)
#pragma warning(pop)
#endif

#endif // SK8_PPC_VMX128_H
