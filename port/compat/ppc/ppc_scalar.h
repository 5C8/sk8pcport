// ppc_scalar.h - the non-vector half of the XDK <ppcintrinsics.h>: cache control, barriers,
// byte-reversed loads/stores, multiply-high, FPU helpers, count-leading-zeros, time base.
// Header-only, C++14, portable (the few compiler-specific paths have generic fallbacks).
//
// Policy macros
//   SK8_PPC_DCBZ        1 (default): __dcbz/__dcbz128 zero memory exactly like the hardware.
//                       0: no-ops (to find code that zeroes past a buffer that is laid out
//                       differently on PC; only valid where the zeroing is a pure cache hint).
//   SK8_PPC_LWSYNC_FULL 0 (default): __lwsync is an acquire/release fence (what lwsync
//                       guarantees: everything except store->load ordering; free on x86).
//                       1: full sequentially consistent barrier.
#ifndef SK8_PPC_SCALAR_H
#define SK8_PPC_SCALAR_H

#ifndef __cplusplus
#error "ppc_scalar.h is C++ only"
#endif

#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include <atomic>
#include <chrono>

#if defined(_MSC_VER)
#include <intrin.h>
#endif
#if defined(__SSE2__) || defined(_M_X64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
#include <emmintrin.h>
#define SK8_PPC_X86 1
#else
#define SK8_PPC_X86 0
#endif

#ifndef SK8_PPC_DCBZ
#define SK8_PPC_DCBZ 1
#endif
#ifndef SK8_PPC_LWSYNC_FULL
#define SK8_PPC_LWSYNC_FULL 0
#endif

#if defined(_MSC_VER) && !defined(__clang__)
#define SK8_PPC_INLINE static __forceinline
#else
#define SK8_PPC_INLINE static inline __attribute__((always_inline))
#endif

// ---- cache control -------------------------------------------------------------------------------
// Prefetch hint. Never faults, like dcbt.
SK8_PPC_INLINE void __dcbt(int offset, const void *base)
{
#if SK8_PPC_X86
    _mm_prefetch((const char *)base + offset, _MM_HINT_T0);
#elif defined(__GNUC__) || defined(__clang__)
    __builtin_prefetch((const char *)base + offset);
#else
    (void)offset;
    (void)base;
#endif
}
// Zero the 128-byte block containing base + offset (address rounded down to 128).
SK8_PPC_INLINE void __dcbz128(int offset, void *base)
{
#if SK8_PPC_DCBZ
    memset((void *)(((uintptr_t)base + (uintptr_t)(intptr_t)offset) & ~(uintptr_t)127), 0, 128);
#else
    (void)offset;
    (void)base;
#endif
}
// Xenon's plain dcbz zeroes a 32-byte block (address rounded down to 32).
SK8_PPC_INLINE void __dcbz(int offset, void *base)
{
#if SK8_PPC_DCBZ
    memset((void *)(((uintptr_t)base + (uintptr_t)(intptr_t)offset) & ~(uintptr_t)31), 0, 32);
#else
    (void)offset;
    (void)base;
#endif
}
// Cache flush / store hints have no observable effect.
SK8_PPC_INLINE void __dcbst(int, const void *) {}
SK8_PPC_INLINE void __dcbf(int, const void *) {}

// ---- synchronisation -----------------------------------------------------------------------------
SK8_PPC_INLINE void __sync() { std::atomic_thread_fence(std::memory_order_seq_cst); }
SK8_PPC_INLINE void __lwsync()
{
#if SK8_PPC_LWSYNC_FULL
    std::atomic_thread_fence(std::memory_order_seq_cst);
#else
    std::atomic_thread_fence(std::memory_order_acq_rel);
#endif
}
SK8_PPC_INLINE void __eieio() { std::atomic_thread_fence(std::memory_order_acq_rel); }
SK8_PPC_INLINE void sk8_ppc_yield()
{
#if SK8_PPC_X86
    _mm_pause();
#elif defined(__aarch64__) && (defined(__GNUC__) || defined(__clang__))
    __asm__ __volatile__("yield");
#endif
}
// Only the opcodes the XDK itself emits through macros are recognised; anything else is ignored.
SK8_PPC_INLINE void __emit(unsigned int opcode)
{
    switch (opcode)
    {
    case 0x7C0004ACu: __sync(); break;        // sync
    case 0x7C2004ACu: __lwsync(); break;      // lwsync
    case 0x7C0006ACu: __eieio(); break;       // eieio
    case 0x7FFFFB78u: sk8_ppc_yield(); break; // or r31,r31,r31 (YieldProcessor)
    default: break;
    }
}
// <windows.h> supplies these two on Windows.
#if !defined(_WIN32)
#ifndef MemoryBarrier
#define MemoryBarrier __lwsync
#endif
#ifndef YieldProcessor
#define YieldProcessor sk8_ppc_yield
#endif
#endif

// ---- byte reversal ---------------------------------------------------------------------------------
// On the console these read/write LITTLE-ENDIAN values in memory. They keep that meaning here
// (byte-order defined, host independent), so on a little-endian host they are plain unaligned
// loads/stores, not swaps.
SK8_PPC_INLINE uint16_t __loadshortbytereverse(int offset, const void *base)
{
    const unsigned char *p = (const unsigned char *)base + offset;
    return (uint16_t)(p[0] | (p[1] << 8));
}
SK8_PPC_INLINE uint32_t __loadwordbytereverse(int offset, const void *base)
{
    const unsigned char *p = (const unsigned char *)base + offset;
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
SK8_PPC_INLINE uint64_t __loaddoublewordbytereverse(int offset, const void *base)
{
    return (uint64_t)__loadwordbytereverse(offset, base) | ((uint64_t)__loadwordbytereverse(offset + 4, base) << 32);
}
SK8_PPC_INLINE void __storeshortbytereverse(uint16_t val, int offset, void *base)
{
    unsigned char *p = (unsigned char *)base + offset;
    p[0] = (unsigned char)val;
    p[1] = (unsigned char)(val >> 8);
}
SK8_PPC_INLINE void __storewordbytereverse(uint32_t val, int offset, void *base)
{
    unsigned char *p = (unsigned char *)base + offset;
    p[0] = (unsigned char)val;
    p[1] = (unsigned char)(val >> 8);
    p[2] = (unsigned char)(val >> 16);
    p[3] = (unsigned char)(val >> 24);
}
SK8_PPC_INLINE void __storedoublewordbytereverse(uint64_t val, int offset, void *base)
{
    __storewordbytereverse((uint32_t)val, offset, base);
    __storewordbytereverse((uint32_t)(val >> 32), offset + 4, base);
}
SK8_PPC_INLINE uint16_t __loadvolatileshortbytereverse(int offset, const volatile void *base) { return __loadshortbytereverse(offset, (const void *)base); }
SK8_PPC_INLINE uint32_t __loadvolatilewordbytereverse(int offset, const volatile void *base) { return __loadwordbytereverse(offset, (const void *)base); }
SK8_PPC_INLINE uint64_t __loadvolatiledoublewordbytereverse(int offset, const volatile void *base) { return __loaddoublewordbytereverse(offset, (const void *)base); }
SK8_PPC_INLINE void __storevolatileshortbytereverse(uint16_t val, int offset, volatile void *base) { __storeshortbytereverse(val, offset, (void *)base); }
SK8_PPC_INLINE void __storevolatilewordbytereverse(uint32_t val, int offset, volatile void *base) { __storewordbytereverse(val, offset, (void *)base); }
SK8_PPC_INLINE void __storevolatiledoublewordbytereverse(uint64_t val, int offset, volatile void *base) { __storedoublewordbytereverse(val, offset, (void *)base); }
#define __loadshortbytereverseG __loadshortbytereverse
#define __loadwordbytereverseG __loadwordbytereverse
#define __loaddoublewordbytereverseG __loaddoublewordbytereverse
#define __storeshortbytereverseG __storeshortbytereverse
#define __storewordbytereverseG __storewordbytereverse
#define __storedoublewordbytereverseG __storedoublewordbytereverse
#define __loadvolatileshortbytereverseG __loadvolatileshortbytereverse
#define __loadvolatilewordbytereverseG __loadvolatilewordbytereverse
#define __loadvolatiledoublewordbytereverseG __loadvolatiledoublewordbytereverse
#define __storevolatileshortbytereverseG __storevolatileshortbytereverse
#define __storevolatilewordbytereverseG __storevolatilewordbytereverse
#define __storevolatiledoublewordbytereverseG __storevolatiledoublewordbytereverse

// _byteswap_* come from <stdlib.h> with the Microsoft CRT.
#if !defined(_MSC_VER)
SK8_PPC_INLINE uint16_t _byteswap_ushort(uint16_t v) { return (uint16_t)((v >> 8) | (v << 8)); }
SK8_PPC_INLINE uint32_t _byteswap_ulong(uint32_t v) { return (v >> 24) | ((v >> 8) & 0xFF00u) | ((v << 8) & 0xFF0000u) | (v << 24); }
SK8_PPC_INLINE uint64_t _byteswap_uint64(uint64_t v) { return ((uint64_t)_byteswap_ulong((uint32_t)v) << 32) | _byteswap_ulong((uint32_t)(v >> 32)); }
#endif

// ---- multiply high ---------------------------------------------------------------------------------
// 64-bit Microsoft targets already have __mulh/__umulh in <intrin.h>.
#if !(defined(_MSC_VER) && (defined(_M_X64) || defined(_M_ARM64)))
SK8_PPC_INLINE uint64_t __umulh(uint64_t a, uint64_t b)
{
    const uint64_t al = (uint32_t)a, ah = a >> 32, bl = (uint32_t)b, bh = b >> 32;
    const uint64_t ll = al * bl, lh = al * bh, hl = ah * bl, hh = ah * bh;
    const uint64_t mid = (ll >> 32) + (uint32_t)lh + (uint32_t)hl;
    return hh + (lh >> 32) + (hl >> 32) + (mid >> 32);
}
SK8_PPC_INLINE int64_t __mulh(int64_t a, int64_t b)
{
    uint64_t r = __umulh((uint64_t)a, (uint64_t)b);
    if (a < 0)
        r -= (uint64_t)b;
    if (b < 0)
        r -= (uint64_t)a;
    return (int64_t)r;
}
#endif
#define __mulhd __mulh
#define __mulhdu __umulh

// ---- floating point --------------------------------------------------------------------------------
SK8_PPC_INLINE double __fsqrt(double v) { return sqrt(v); }
SK8_PPC_INLINE float __fsqrts(float v) { return sqrtf(v); }
// Estimates are computed exactly (deterministic on every CPU; the console's were ~5-bit / 12-bit).
SK8_PPC_INLINE double __frsqrte(double v) { return 1.0 / sqrt(v); }
SK8_PPC_INLINE float __fres(double v) { return 1.0f / (float)v; }
#ifndef __fabs
#define __fabs fabs
#endif
// comparand >= 0 ? ge : lt   (-0 counts as >= 0; NaN selects lt)
SK8_PPC_INLINE double __fsel(double comparand, double ge, double lt) { return comparand >= 0.0 ? ge : lt; }
#ifndef fpmax
#define fpmax(a, b) __fsel((a) - (b), a, b)
#endif
#ifndef fpmin
#define fpmin(a, b) __fsel((a) - (b), b, a)
#endif

SK8_PPC_INLINE double sk8_ppc_bits_to_double(int64_t i)
{
    double d;
    memcpy(&d, &i, 8);
    return d;
}
SK8_PPC_INLINE int64_t sk8_ppc_double_to_bits(double d)
{
    int64_t i;
    memcpy(&i, &d, 8);
    return i;
}
SK8_PPC_INLINE int64_t sk8_ppc_sat32(double v) // v already integral; NaN -> INT32_MIN
{
    if (v != v)
        return -2147483647ll - 1;
    if (v >= 2147483648.0)
        return 2147483647ll;
    if (v <= -2147483648.0)
        return -2147483647ll - 1;
    return (int64_t)(int32_t)v;
}
SK8_PPC_INLINE int64_t sk8_ppc_sat64(double v) // v already integral; NaN -> INT64_MIN
{
    if (v != v)
        return INT64_MIN;
    if (v >= 9223372036854775808.0)
        return INT64_MAX;
    if (v <= -9223372036854775808.0)
        return INT64_MIN;
    return (int64_t)v;
}
// Float -> integer conversions that leave the integer in an FPR: the result is a double whose
// BIT PATTERN is the integer. The 32-bit forms return the int32 sign-extended to 64 bits (as
// Xenon does; rwmath relies on __fcfid(__fctiwz(x))). Code that stored such a double and read
// the int32 back from memory at byte offset 4 must read offset 0 on a little-endian host.
SK8_PPC_INLINE double __fctiwz(double v) { return sk8_ppc_bits_to_double(sk8_ppc_sat32(trunc(v))); }
SK8_PPC_INLINE double __fctidz(double v) { return sk8_ppc_bits_to_double(sk8_ppc_sat64(trunc(v))); }
// Current rounding mode (nearest even unless the program changed it).
SK8_PPC_INLINE double __fctiw(double v) { return sk8_ppc_bits_to_double(sk8_ppc_sat32(nearbyint(v))); }
SK8_PPC_INLINE double __fctid(double v) { return sk8_ppc_bits_to_double(sk8_ppc_sat64(nearbyint(v))); }
// int64 bit pattern held in a double -> double value
SK8_PPC_INLINE double __fcfid(double i64bits) { return (double)sk8_ppc_double_to_bits(i64bits); }
SK8_PPC_INLINE double __frnd(double v) { return __fcfid(__fctid(v)); }

// ---- count leading zeros (32 for 0, 64 for 0) --------------------------------------------------------
// Microsoft ARM targets already have both (same semantics) as compiler intrinsics in <intrin.h>.
#if !(defined(_MSC_VER) && (defined(_M_ARM64) || defined(_M_ARM)))
SK8_PPC_INLINE unsigned int _CountLeadingZeros(uint32_t val)
{
#if defined(__GNUC__) || defined(__clang__)
    return val ? (unsigned int)__builtin_clz(val) : 32u;
#elif defined(_MSC_VER)
    unsigned long idx;
    return _BitScanReverse(&idx, val) ? 31u - (unsigned int)idx : 32u;
#else
    unsigned int n = 0;
    if (!val)
        return 32;
    while (!(val & 0x80000000u))
    {
        val <<= 1;
        ++n;
    }
    return n;
#endif
}
SK8_PPC_INLINE unsigned int _CountLeadingZeros64(uint64_t val)
{
    const uint32_t hi = (uint32_t)(val >> 32);
    return hi ? _CountLeadingZeros(hi) : 32u + _CountLeadingZeros((uint32_t)val);
}
#endif

// ---- time base ---------------------------------------------------------------------------------------
// Monotonic counter at the Xbox 360 time-base rate, 49,875,000 ticks per second (derived from
// std::chrono::steady_clock, which is QueryPerformanceCounter on Windows and CLOCK_MONOTONIC
// elsewhere). The origin is arbitrary.
#define SK8_PPC_TIMEBASE_HZ 49875000ull
SK8_PPC_INLINE uint64_t __mftb()
{
    const uint64_t ns = (uint64_t)std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
    // ns * 49875000 / 1e9 = ns * 399 / 8000, without overflowing 64 bits
    return (ns / 8000u) * 399u + ((ns % 8000u) * 399u) / 8000u;
}
SK8_PPC_INLINE unsigned int __mftb32() { return (unsigned int)__mftb(); }

#endif // SK8_PPC_SCALAR_H
