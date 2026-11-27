// vmx128_sse.h - SSE back-end (namespace sk8vmx_sse). SSE2 baseline; SSSE3, SSE4.1, AVX2 and FMA
// paths are used when the translation unit is compiled with them. Bit-identical to the scalar
// reference (vmx128_ref.h) except for the payload/sign of NaN results.
// Operations the game never uses and that have no cheap SSE2 form are taken from the reference
// back-end (see the using-declarations at the end).
// Include through vmx128.h only.
#ifndef SK8_PPC_VMX128_SSE_H
#define SK8_PPC_VMX128_SSE_H

#include <emmintrin.h>
#if defined(__SSSE3__) || defined(__AVX__)
#define SK8_VMX_SSSE3 1
#include <tmmintrin.h>
#else
#define SK8_VMX_SSSE3 0
#endif
#if defined(__SSE4_1__) || defined(__AVX__)
#define SK8_VMX_SSE41 1
#include <smmintrin.h>
#else
#define SK8_VMX_SSE41 0
#endif
#if defined(__AVX2__)
#define SK8_VMX_AVX2 1
#include <immintrin.h>
#else
#define SK8_VMX_AVX2 0
#endif
#if SK8_VMX_FMA && (defined(__FMA__) || (defined(_MSC_VER) && !defined(__clang__) && defined(__AVX2__)))
#define SK8_VMX_HW_FMA 1
#include <immintrin.h>
#else
#define SK8_VMX_HW_FMA 0
#endif

namespace sk8vmx_sse
{
typedef __vector4 V;
typedef uint32_t u32;
typedef int32_t s32;

SK8_VMX_INLINE __m128 F(const V &a) { return _mm_load_ps(a.v); }
SK8_VMX_INLINE __m128i I(const V &a) { return _mm_load_si128((const __m128i *)(const void *)&a); }
SK8_VMX_INLINE V RF(__m128 x)
{
    V r;
    _mm_store_ps(r.v, x);
    return r;
}
SK8_VMX_INLINE V RI(__m128i x)
{
    V r;
    _mm_store_si128((__m128i *)(void *)&r, x);
    return r;
}
SK8_VMX_INLINE __m128i sel(__m128i mask, __m128i t, __m128i f) { return _mm_or_si128(_mm_and_si128(mask, t), _mm_andnot_si128(mask, f)); }
SK8_VMX_INLINE __m128 self(__m128 mask, __m128 t, __m128 f) { return _mm_or_ps(_mm_and_ps(mask, t), _mm_andnot_ps(mask, f)); }
SK8_VMX_INLINE __m128i sign32() { return _mm_set1_epi32((int)0x80000000u); }
// Swap the two 16-bit halves of every word (x86 uint16 lane order <-> logical halfword order).
SK8_VMX_INLINE __m128i rot16(__m128i x) { return _mm_or_si128(_mm_slli_epi32(x, 16), _mm_srli_epi32(x, 16)); }
// Swap words 0<->1 and 2<->3.
SK8_VMX_INLINE __m128i swap_pairs(__m128i x) { return _mm_shuffle_epi32(x, _MM_SHUFFLE(2, 3, 0, 1)); }
// Reverse the word order: lane form <-> native little-endian 128-bit integer.
SK8_VMX_INLINE __m128i rev_words(__m128i x) { return _mm_shuffle_epi32(x, _MM_SHUFFLE(0, 1, 2, 3)); }
// x86 byte shifts with a run-time count 0..16 (toward lower / higher memory addresses).
#if SK8_VMX_SSSE3
SK8_VMX_INLINE __m128i bytes_down(__m128i x, unsigned n)
{
    const __m128i iota = _mm_setr_epi8(0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x7B, 0x7C, 0x7D, 0x7E, 0x7F);
    return _mm_shuffle_epi8(x, _mm_add_epi8(iota, _mm_set1_epi8((char)n)));
}
SK8_VMX_INLINE __m128i bytes_up(__m128i x, unsigned n)
{
    const __m128i iota = _mm_setr_epi8(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);
    return _mm_shuffle_epi8(x, _mm_sub_epi8(iota, _mm_set1_epi8((char)n)));
}
#else
#define SK8_VMX_BYTE_SHIFT(fn, op)                                                                 \
    SK8_VMX_INLINE __m128i fn(__m128i x, unsigned n)                                               \
    {                                                                                              \
        switch (n)                                                                                 \
        {                                                                                          \
        case 0: return x;                                                                          \
        case 1: return op(x, 1);                                                                   \
        case 2: return op(x, 2);                                                                   \
        case 3: return op(x, 3);                                                                   \
        case 4: return op(x, 4);                                                                   \
        case 5: return op(x, 5);                                                                   \
        case 6: return op(x, 6);                                                                   \
        case 7: return op(x, 7);                                                                   \
        case 8: return op(x, 8);                                                                   \
        case 9: return op(x, 9);                                                                   \
        case 10: return op(x, 10);                                                                 \
        case 11: return op(x, 11);                                                                 \
        case 12: return op(x, 12);                                                                 \
        case 13: return op(x, 13);                                                                 \
        case 14: return op(x, 14);                                                                 \
        case 15: return op(x, 15);                                                                 \
        default: return _mm_setzero_si128();                                                       \
        }                                                                                          \
    }
SK8_VMX_BYTE_SHIFT(bytes_down, _mm_srli_si128)
SK8_VMX_BYTE_SHIFT(bytes_up, _mm_slli_si128)
#undef SK8_VMX_BYTE_SHIFT
#endif

// ---- logic ------------------------------------------------------------------------------------------
SK8_VMX_INLINE V __vand(V a, V b) { return RI(_mm_and_si128(I(a), I(b))); }
SK8_VMX_INLINE V __vandc(V a, V b) { return RI(_mm_andnot_si128(I(b), I(a))); }
SK8_VMX_INLINE V __vor(V a, V b) { return RI(_mm_or_si128(I(a), I(b))); }
SK8_VMX_INLINE V __vxor(V a, V b) { return RI(_mm_xor_si128(I(a), I(b))); }
SK8_VMX_INLINE V __vnor(V a, V b) { return RI(_mm_xor_si128(_mm_or_si128(I(a), I(b)), _mm_set1_epi32(-1))); }
SK8_VMX_INLINE V __vsel(V a, V b, V c) { return RI(sel(I(c), I(b), I(a))); }

// ---- floating point -----------------------------------------------------------------------------------
SK8_VMX_INLINE V __vaddfp(V a, V b) { return RF(_mm_add_ps(F(a), F(b))); }
SK8_VMX_INLINE V __vsubfp(V a, V b) { return RF(_mm_sub_ps(F(a), F(b))); }
SK8_VMX_INLINE V __vmulfp(V a, V b) { return RF(_mm_mul_ps(F(a), F(b))); }
#if SK8_VMX_FMA && !SK8_VMX_HW_FMA
using sk8vmx_ref::__vmaddfp; // correctly rounded software fma per lane
using sk8vmx_ref::__vnmsubfp;
#else
// VRA * VRC + VRB
SK8_VMX_INLINE V __vmaddfp(V a, V c, V b)
{
#if SK8_VMX_HW_FMA
    return RF(_mm_fmadd_ps(F(a), F(c), F(b)));
#else
    return RF(_mm_add_ps(_mm_mul_ps(F(a), F(c)), F(b)));
#endif
}
// -(a * b - c)
SK8_VMX_INLINE V __vnmsubfp(V a, V b, V c)
{
#if SK8_VMX_HW_FMA
    const __m128 d = _mm_fmsub_ps(F(a), F(b), F(c));
#else
    const __m128 d = _mm_sub_ps(_mm_mul_ps(F(a), F(b)), F(c));
#endif
    return RF(_mm_xor_ps(d, _mm_castsi128_ps(sign32())));
}
#endif
SK8_VMX_INLINE V __vmaxfp(V a, V b)
{
    const __m128 x = F(a), y = F(b);
    const __m128 m = _mm_and_ps(_mm_max_ps(x, y), _mm_max_ps(y, x)); // max(+0,-0) = +0
    return RF(self(_mm_cmpunord_ps(x, y), _mm_add_ps(x, y), m));
}
SK8_VMX_INLINE V __vminfp(V a, V b)
{
    const __m128 x = F(a), y = F(b);
    const __m128 m = _mm_or_ps(_mm_min_ps(x, y), _mm_min_ps(y, x)); // min(+0,-0) = -0
    return RF(self(_mm_cmpunord_ps(x, y), _mm_add_ps(x, y), m));
}
SK8_VMX_INLINE V __vrefp(V b) { return RF(_mm_div_ps(_mm_set1_ps(1.0f), F(b))); }
SK8_VMX_INLINE V __vrsqrtefp(V b) { return RF(_mm_div_ps(_mm_set1_ps(1.0f), _mm_sqrt_ps(F(b)))); }

#if SK8_VMX_SSE41
SK8_VMX_INLINE V __vrfin(V b) { return RF(_mm_round_ps(F(b), _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC)); }
SK8_VMX_INLINE V __vrfiz(V b) { return RF(_mm_round_ps(F(b), _MM_FROUND_TO_ZERO | _MM_FROUND_NO_EXC)); }
SK8_VMX_INLINE V __vrfip(V b) { return RF(_mm_round_ps(F(b), _MM_FROUND_TO_POS_INF | _MM_FROUND_NO_EXC)); }
SK8_VMX_INLINE V __vrfim(V b) { return RF(_mm_round_ps(F(b), _MM_FROUND_TO_NEG_INF | _MM_FROUND_NO_EXC)); }
#else
// SSE2: |x| < 2^23 goes through an int32 round trip; the rest (integral already, inf, NaN) is
// passed through x + 0. The sign of x is OR-ed back so zero results keep it.
SK8_VMX_INLINE __m128 round_fix(__m128 x, __m128 r)
{
    const __m128 signmask = _mm_castsi128_ps(sign32());
    const __m128 small = _mm_cmplt_ps(_mm_andnot_ps(signmask, x), _mm_set1_ps(8388608.0f));
    r = _mm_or_ps(r, _mm_and_ps(x, signmask));
    return self(small, r, _mm_add_ps(x, _mm_setzero_ps()));
}
SK8_VMX_INLINE V __vrfin(V b)
{
    const __m128 x = F(b);
    return RF(round_fix(x, _mm_cvtepi32_ps(_mm_cvtps_epi32(x)))); // MXCSR default: nearest even
}
SK8_VMX_INLINE V __vrfiz(V b)
{
    const __m128 x = F(b);
    return RF(round_fix(x, _mm_cvtepi32_ps(_mm_cvttps_epi32(x))));
}
SK8_VMX_INLINE V __vrfip(V b)
{
    const __m128 x = F(b);
    const __m128 t = _mm_cvtepi32_ps(_mm_cvttps_epi32(x));
    return RF(round_fix(x, _mm_add_ps(t, _mm_and_ps(_mm_cmplt_ps(t, x), _mm_set1_ps(1.0f)))));
}
SK8_VMX_INLINE V __vrfim(V b)
{
    const __m128 x = F(b);
    const __m128 t = _mm_cvtepi32_ps(_mm_cvttps_epi32(x));
    return RF(round_fix(x, _mm_sub_ps(t, _mm_and_ps(_mm_cmpgt_ps(t, x), _mm_set1_ps(1.0f)))));
}
#endif

// Dot products: left-to-right sum of unfused products, replicated.
SK8_VMX_INLINE V __vmsum3fp(V a, V b)
{
    const __m128 p = _mm_mul_ps(F(a), F(b));
    __m128 s = _mm_add_ss(p, _mm_shuffle_ps(p, p, _MM_SHUFFLE(1, 1, 1, 1)));
    s = _mm_add_ss(s, _mm_shuffle_ps(p, p, _MM_SHUFFLE(2, 2, 2, 2)));
    return RF(_mm_shuffle_ps(s, s, _MM_SHUFFLE(0, 0, 0, 0)));
}
SK8_VMX_INLINE V __vmsum4fp(V a, V b)
{
    const __m128 p = _mm_mul_ps(F(a), F(b));
    __m128 s = _mm_add_ss(p, _mm_shuffle_ps(p, p, _MM_SHUFFLE(1, 1, 1, 1)));
    s = _mm_add_ss(s, _mm_shuffle_ps(p, p, _MM_SHUFFLE(2, 2, 2, 2)));
    s = _mm_add_ss(s, _mm_shuffle_ps(p, p, _MM_SHUFFLE(3, 3, 3, 3)));
    return RF(_mm_shuffle_ps(s, s, _MM_SHUFFLE(0, 0, 0, 0)));
}

SK8_VMX_INLINE V __vcmpeqfp(V a, V b) { return RF(_mm_cmpeq_ps(F(a), F(b))); }
SK8_VMX_INLINE V __vcmpgefp(V a, V b) { return RF(_mm_cmpge_ps(F(a), F(b))); }
SK8_VMX_INLINE V __vcmpgtfp(V a, V b) { return RF(_mm_cmpgt_ps(F(a), F(b))); }
SK8_VMX_INLINE V __vcmpbfp(V a, V b)
{
    const __m128 x = F(a), y = F(b);
    const __m128 ny = _mm_xor_ps(y, _mm_castsi128_ps(sign32()));
    const __m128i hi = _mm_and_si128(_mm_castps_si128(_mm_cmpnle_ps(x, y)), sign32());
    const __m128i lo = _mm_and_si128(_mm_castps_si128(_mm_cmpnge_ps(x, ny)), _mm_set1_epi32(0x40000000));
    return RI(_mm_or_si128(hi, lo));
}

// ---- int <-> float --------------------------------------------------------------------------------------
SK8_VMX_INLINE __m128 pow2ps(int e) { return _mm_castsi128_ps(_mm_set1_epi32((127 + e) << 23)); }
SK8_VMX_INLINE V __vcfsx(V b, unsigned int scale) { return RF(_mm_mul_ps(_mm_cvtepi32_ps(I(b)), pow2ps(-(int)(scale & 31)))); }
SK8_VMX_INLINE V __vcfux(V b, unsigned int scale)
{
    const __m128i x = I(b);
    const __m128 hi = _mm_mul_ps(_mm_cvtepi32_ps(_mm_srli_epi32(x, 16)), _mm_set1_ps(65536.0f)); // exact
    const __m128 lo = _mm_cvtepi32_ps(_mm_and_si128(x, _mm_set1_epi32(0xFFFF)));                 // exact
    return RF(_mm_mul_ps(_mm_add_ps(hi, lo), pow2ps(-(int)(scale & 31))));                        // one rounding
}
SK8_VMX_INLINE V __vctsxs(V b, unsigned int scale)
{
    const __m128 x = _mm_mul_ps(F(b), pow2ps((int)(scale & 31)));
    __m128i t = _mm_cvttps_epi32(x); // 0x80000000 for NaN and out of range
    t = _mm_xor_si128(t, _mm_castps_si128(_mm_cmpge_ps(x, _mm_set1_ps(2147483648.0f))));
    return RI(_mm_and_si128(t, _mm_castps_si128(_mm_cmpord_ps(x, x))));
}
SK8_VMX_INLINE V __vctuxs(V b, unsigned int scale)
{
    __m128 x = _mm_mul_ps(F(b), pow2ps((int)(scale & 31)));
    x = _mm_max_ps(x, _mm_setzero_ps()); // NaN and negative -> 0
    const __m128 two31 = _mm_set1_ps(2147483648.0f);
    const __m128 big = _mm_cmpge_ps(x, two31);
    __m128i t = _mm_cvttps_epi32(_mm_sub_ps(x, _mm_and_ps(big, two31)));
    t = _mm_add_epi32(t, _mm_and_si128(_mm_castps_si128(big), sign32()));
    return RI(_mm_or_si128(t, _mm_castps_si128(_mm_cmpge_ps(x, _mm_set1_ps(4294967296.0f)))));
}

// ---- integer add / subtract / average ---------------------------------------------------------------------
SK8_VMX_INLINE V __vaddubm(V a, V b) { return RI(_mm_add_epi8(I(a), I(b))); }
SK8_VMX_INLINE V __vadduhm(V a, V b) { return RI(_mm_add_epi16(I(a), I(b))); }
SK8_VMX_INLINE V __vadduwm(V a, V b) { return RI(_mm_add_epi32(I(a), I(b))); }
SK8_VMX_INLINE V __vsububm(V a, V b) { return RI(_mm_sub_epi8(I(a), I(b))); }
SK8_VMX_INLINE V __vsubuhm(V a, V b) { return RI(_mm_sub_epi16(I(a), I(b))); }
SK8_VMX_INLINE V __vsubuwm(V a, V b) { return RI(_mm_sub_epi32(I(a), I(b))); }
SK8_VMX_INLINE V __vaddubs(V a, V b) { return RI(_mm_adds_epu8(I(a), I(b))); }
SK8_VMX_INLINE V __vadduhs(V a, V b) { return RI(_mm_adds_epu16(I(a), I(b))); }
SK8_VMX_INLINE V __vaddsbs(V a, V b) { return RI(_mm_adds_epi8(I(a), I(b))); }
SK8_VMX_INLINE V __vaddshs(V a, V b) { return RI(_mm_adds_epi16(I(a), I(b))); }
SK8_VMX_INLINE V __vsububs(V a, V b) { return RI(_mm_subs_epu8(I(a), I(b))); }
SK8_VMX_INLINE V __vsubuhs(V a, V b) { return RI(_mm_subs_epu16(I(a), I(b))); }
SK8_VMX_INLINE V __vsubsbs(V a, V b) { return RI(_mm_subs_epi8(I(a), I(b))); }
SK8_VMX_INLINE V __vsubshs(V a, V b) { return RI(_mm_subs_epi16(I(a), I(b))); }
SK8_VMX_INLINE __m128i cmpgt_u32(__m128i x, __m128i y) { return _mm_cmpgt_epi32(_mm_xor_si128(x, sign32()), _mm_xor_si128(y, sign32())); }
SK8_VMX_INLINE V __vaddsws(V a, V b)
{
    const __m128i x = I(a), y = I(b), s = _mm_add_epi32(x, y);
    const __m128i ovf = _mm_srai_epi32(_mm_and_si128(_mm_xor_si128(x, s), _mm_xor_si128(y, s)), 31);
    const __m128i sat = _mm_xor_si128(_mm_srai_epi32(x, 31), _mm_set1_epi32(0x7FFFFFFF));
    return RI(sel(ovf, sat, s));
}
SK8_VMX_INLINE V __vsubsws(V a, V b)
{
    const __m128i x = I(a), y = I(b), d = _mm_sub_epi32(x, y);
    const __m128i ovf = _mm_srai_epi32(_mm_and_si128(_mm_xor_si128(x, y), _mm_xor_si128(x, d)), 31);
    const __m128i sat = _mm_xor_si128(_mm_srai_epi32(x, 31), _mm_set1_epi32(0x7FFFFFFF));
    return RI(sel(ovf, sat, d));
}
SK8_VMX_INLINE V __vadduws(V a, V b)
{
    const __m128i x = I(a), s = _mm_add_epi32(x, I(b));
    return RI(_mm_or_si128(s, cmpgt_u32(x, s)));
}
SK8_VMX_INLINE V __vsubuws(V a, V b)
{
    const __m128i x = I(a), y = I(b);
    return RI(_mm_and_si128(_mm_sub_epi32(x, y), cmpgt_u32(x, y)));
}
SK8_VMX_INLINE V __vaddcuw(V a, V b)
{
    const __m128i x = I(a), s = _mm_add_epi32(x, I(b));
    return RI(_mm_srli_epi32(cmpgt_u32(x, s), 31));
}
SK8_VMX_INLINE V __vsubcuw(V a, V b) { return RI(_mm_andnot_si128(cmpgt_u32(I(b), I(a)), _mm_set1_epi32(1))); }
SK8_VMX_INLINE V __vavgub(V a, V b) { return RI(_mm_avg_epu8(I(a), I(b))); }
SK8_VMX_INLINE V __vavguh(V a, V b) { return RI(_mm_avg_epu16(I(a), I(b))); }
SK8_VMX_INLINE V __vavgsb(V a, V b)
{
    const __m128i k = _mm_set1_epi8(-128);
    return RI(_mm_xor_si128(_mm_avg_epu8(_mm_xor_si128(I(a), k), _mm_xor_si128(I(b), k)), k));
}
SK8_VMX_INLINE V __vavgsh(V a, V b)
{
    const __m128i k = _mm_set1_epi16(-32768);
    return RI(_mm_xor_si128(_mm_avg_epu16(_mm_xor_si128(I(a), k), _mm_xor_si128(I(b), k)), k));
}

// ---- integer compares, min, max ------------------------------------------------------------------------------
SK8_VMX_INLINE __m128i gt_sb(__m128i x, __m128i y) { return _mm_cmpgt_epi8(x, y); }
SK8_VMX_INLINE __m128i gt_sh(__m128i x, __m128i y) { return _mm_cmpgt_epi16(x, y); }
SK8_VMX_INLINE __m128i gt_sw(__m128i x, __m128i y) { return _mm_cmpgt_epi32(x, y); }
SK8_VMX_INLINE __m128i gt_ub(__m128i x, __m128i y)
{
    const __m128i k = _mm_set1_epi8(-128);
    return _mm_cmpgt_epi8(_mm_xor_si128(x, k), _mm_xor_si128(y, k));
}
SK8_VMX_INLINE __m128i gt_uh(__m128i x, __m128i y)
{
    const __m128i k = _mm_set1_epi16(-32768);
    return _mm_cmpgt_epi16(_mm_xor_si128(x, k), _mm_xor_si128(y, k));
}
SK8_VMX_INLINE __m128i gt_uw(__m128i x, __m128i y) { return cmpgt_u32(x, y); }
SK8_VMX_INLINE V __vcmpequb(V a, V b) { return RI(_mm_cmpeq_epi8(I(a), I(b))); }
SK8_VMX_INLINE V __vcmpequh(V a, V b) { return RI(_mm_cmpeq_epi16(I(a), I(b))); }
SK8_VMX_INLINE V __vcmpequw(V a, V b) { return RI(_mm_cmpeq_epi32(I(a), I(b))); }
#define SK8_SSE_CMP_MINMAX(sfx)                                                                    \
    SK8_VMX_INLINE V __vcmpgt##sfx(V a, V b) { return RI(gt_##sfx(I(a), I(b))); }                  \
    SK8_VMX_INLINE V __vmax##sfx(V a, V b)                                                         \
    {                                                                                              \
        const __m128i x = I(a), y = I(b);                                                          \
        return RI(sel(gt_##sfx(x, y), x, y));                                                      \
    }                                                                                              \
    SK8_VMX_INLINE V __vmin##sfx(V a, V b)                                                         \
    {                                                                                              \
        const __m128i x = I(a), y = I(b);                                                          \
        return RI(sel(gt_##sfx(x, y), y, x));                                                      \
    }
SK8_SSE_CMP_MINMAX(sb)
SK8_SSE_CMP_MINMAX(sh)
SK8_SSE_CMP_MINMAX(sw)
SK8_SSE_CMP_MINMAX(ub)
SK8_SSE_CMP_MINMAX(uh)
SK8_SSE_CMP_MINMAX(uw)
#undef SK8_SSE_CMP_MINMAX

// Recording forms (same definition as the reference: CR6 from the result mask).
using sk8vmx_ref::cr6_of;
SK8_VMX_RECORDING_ALL

// ---- word shifts and rotates (per-lane counts) -----------------------------------------------------------------
#if SK8_VMX_AVX2
SK8_VMX_INLINE __m128i cnt31(const V &b) { return _mm_and_si128(I(b), _mm_set1_epi32(31)); }
SK8_VMX_INLINE V __vslw(V a, V b) { return RI(_mm_sllv_epi32(I(a), cnt31(b))); }
SK8_VMX_INLINE V __vsrw(V a, V b) { return RI(_mm_srlv_epi32(I(a), cnt31(b))); }
SK8_VMX_INLINE V __vsraw(V a, V b) { return RI(_mm_srav_epi32(I(a), cnt31(b))); }
SK8_VMX_INLINE V __vrlw(V a, V b)
{
    const __m128i x = I(a), n = cnt31(b);
    return RI(_mm_or_si128(_mm_sllv_epi32(x, n), _mm_srlv_epi32(x, _mm_sub_epi32(_mm_set1_epi32(32), n))));
}
#else
// SSE2 has no per-lane variable shift; plain lane code (folds to immediate shifts for the
// constant counts the game uses).
SK8_VMX_INLINE V __vslw(V a, V b)
{
    V r;
    for (int i = 0; i < 4; ++i)
        r.u[i] = a.u[i] << (b.u[i] & 31);
    return r;
}
SK8_VMX_INLINE V __vsrw(V a, V b)
{
    V r;
    for (int i = 0; i < 4; ++i)
        r.u[i] = a.u[i] >> (b.u[i] & 31);
    return r;
}
SK8_VMX_INLINE V __vsraw(V a, V b)
{
    V r;
    for (int i = 0; i < 4; ++i)
        r.u[i] = (u32)((s32)a.u[i] >> (b.u[i] & 31));
    return r;
}
SK8_VMX_INLINE V __vrlw(V a, V b)
{
    V r;
    for (int i = 0; i < 4; ++i)
    {
        const u32 n = b.u[i] & 31;
        r.u[i] = n ? (a.u[i] << n) | (a.u[i] >> (32 - n)) : a.u[i];
    }
    return r;
}
#endif

// ---- splats ------------------------------------------------------------------------------------------------------
SK8_VMX_INLINE V __vspltw(V b, unsigned int uim) { return RI(_mm_set1_epi32((int)b.u[uim & 3])); }
SK8_VMX_INLINE V __vsplth(V b, unsigned int uim) { return RI(_mm_set1_epi16((short)sk8vmx_ref::geth(b, (int)(uim & 7)))); }
SK8_VMX_INLINE V __vspltb(V b, unsigned int uim) { return RI(_mm_set1_epi8((char)sk8vmx_ref::getb(b, (int)(uim & 15)))); }
SK8_VMX_INLINE V __vspltisw(int sim) { return RI(_mm_set1_epi32(sk8vmx_ref::sext5(sim))); }
SK8_VMX_INLINE V __vspltish(int sim) { return RI(_mm_set1_epi16((short)sk8vmx_ref::sext5(sim))); }
SK8_VMX_INLINE V __vspltisb(int sim) { return RI(_mm_set1_epi8((char)sk8vmx_ref::sext5(sim))); }

// ---- merges --------------------------------------------------------------------------------------------------------
SK8_VMX_INLINE V __vmrghw(V a, V b) { return RI(_mm_unpacklo_epi32(I(a), I(b))); }
SK8_VMX_INLINE V __vmrglw(V a, V b) { return RI(_mm_unpackhi_epi32(I(a), I(b))); }
SK8_VMX_INLINE V __vmrghh(V a, V b) { return RI(swap_pairs(_mm_unpacklo_epi16(I(b), I(a)))); }
SK8_VMX_INLINE V __vmrglh(V a, V b) { return RI(swap_pairs(_mm_unpackhi_epi16(I(b), I(a)))); }
SK8_VMX_INLINE V __vmrghb(V a, V b) { return RI(swap_pairs(_mm_unpacklo_epi8(I(b), I(a)))); }
SK8_VMX_INLINE V __vmrglb(V a, V b) { return RI(swap_pairs(_mm_unpackhi_epi8(I(b), I(a)))); }

// ---- packs ---------------------------------------------------------------------------------------------------------
SK8_VMX_INLINE __m128i low16_sx(__m128i x) { return _mm_srai_epi32(_mm_slli_epi32(x, 16), 16); }
SK8_VMX_INLINE V __vpkuwum(V a, V b) { return RI(rot16(_mm_packs_epi32(low16_sx(I(a)), low16_sx(I(b))))); }
SK8_VMX_INLINE V __vpkswss(V a, V b) { return RI(rot16(_mm_packs_epi32(I(a), I(b)))); }
SK8_VMX_INLINE __m128i sat_u32_to_u16(__m128i x) { return _mm_or_si128(x, cmpgt_u32(x, _mm_set1_epi32(0xFFFF))); }
SK8_VMX_INLINE V __vpkuwus(V a, V b) { return RI(rot16(_mm_packs_epi32(low16_sx(sat_u32_to_u16(I(a))), low16_sx(sat_u32_to_u16(I(b)))))); }
SK8_VMX_INLINE __m128i sat_s32_to_u16(__m128i x)
{
    x = _mm_andnot_si128(_mm_srai_epi32(x, 31), x);                       // negative -> 0
    return _mm_or_si128(x, _mm_cmpgt_epi32(x, _mm_set1_epi32(0xFFFF))); // > 65535 -> low 16 bits all ones
}
SK8_VMX_INLINE V __vpkswus(V a, V b) { return RI(rot16(_mm_packs_epi32(low16_sx(sat_s32_to_u16(I(a))), low16_sx(sat_s32_to_u16(I(b)))))); }
SK8_VMX_INLINE V __vpkshss(V a, V b) { return RI(rot16(_mm_packs_epi16(I(a), I(b)))); }
SK8_VMX_INLINE V __vpkshus(V a, V b) { return RI(rot16(_mm_packus_epi16(I(a), I(b)))); }
SK8_VMX_INLINE V __vpkuhum(V a, V b)
{
    const __m128i k = _mm_set1_epi16(0xFF);
    return RI(rot16(_mm_packus_epi16(_mm_and_si128(I(a), k), _mm_and_si128(I(b), k))));
}
SK8_VMX_INLINE __m128i min_u16_255(__m128i x) { return _mm_sub_epi16(x, _mm_subs_epu16(x, _mm_set1_epi16(0xFF))); }
SK8_VMX_INLINE V __vpkuhus(V a, V b) { return RI(rot16(_mm_packus_epi16(min_u16_255(I(a)), min_u16_255(I(b))))); }

// ---- unpacks -------------------------------------------------------------------------------------------------------
SK8_VMX_INLINE V __vupkhsb(V b)
{
    const __m128i x = I(b);
    return RI(swap_pairs(_mm_srai_epi16(_mm_unpacklo_epi8(x, x), 8)));
}
SK8_VMX_INLINE V __vupklsb(V b)
{
    const __m128i x = I(b);
    return RI(swap_pairs(_mm_srai_epi16(_mm_unpackhi_epi8(x, x), 8)));
}
SK8_VMX_INLINE V __vupkhsh(V b)
{
    const __m128i x = I(b);
    return RI(swap_pairs(_mm_srai_epi32(_mm_unpacklo_epi16(x, x), 16)));
}
SK8_VMX_INLINE V __vupklsh(V b)
{
    const __m128i x = I(b);
    return RI(swap_pairs(_mm_srai_epi32(_mm_unpackhi_epi16(x, x), 16)));
}

// ---- permutes and whole-register shifts ----------------------------------------------------------------------------------
SK8_VMX_INLINE V __vperm(V a, V b, V c)
{
#if SK8_VMX_SSSE3
    // memory byte m of the result = memory byte ((ctrl[m] & 0x1F) ^ 3) of the concatenation
    const __m128i idx = _mm_and_si128(_mm_xor_si128(I(c), _mm_set1_epi8(3)), _mm_set1_epi8(0x1F));
    const __m128i k70 = _mm_set1_epi8(0x70);
    const __m128i ia = _mm_add_epi8(idx, k70);                                       // 16..31 -> bit 7 -> zero
    const __m128i ib = _mm_add_epi8(_mm_xor_si128(idx, _mm_set1_epi8(0x10)), k70); // 0..15  -> bit 7 -> zero
    return RI(_mm_or_si128(_mm_shuffle_epi8(I(a), ia), _mm_shuffle_epi8(I(b), ib)));
#else
    const unsigned char *pa = (const unsigned char *)&a, *pb = (const unsigned char *)&b, *pc = (const unsigned char *)&c;
    V r;
    unsigned char *pr = (unsigned char *)&r;
    for (int m = 0; m < 16; ++m)
    {
        const unsigned k = (pc[m] & 0x1Fu) ^ 3u;
        pr[m] = k < 16 ? pa[k] : pb[k - 16];
    }
    return r;
#endif
}
SK8_VMX_INLINE V __vpermwi(V b, unsigned int imm)
{
    return RI(_mm_set_epi32((int)b.u[imm & 3], (int)b.u[(imm >> 2) & 3], (int)b.u[(imm >> 4) & 3], (int)b.u[(imm >> 6) & 3]));
}
SK8_VMX_INLINE V __vrlimi(V t, V b, unsigned int wmask, unsigned int shw)
{
    const __m128i rot = _mm_set_epi32((int)b.u[(3 + shw) & 3], (int)b.u[(2 + shw) & 3], (int)b.u[(1 + shw) & 3], (int)b.u[shw & 3]);
    const __m128i mask = _mm_set_epi32(-(int)(wmask & 1), -(int)((wmask >> 1) & 1), -(int)((wmask >> 2) & 1), -(int)((wmask >> 3) & 1));
    return RI(sel(mask, rot, I(t)));
}
SK8_VMX_INLINE V __vsldoi(V a, V b, unsigned int shb)
{
    shb &= 15;
    const __m128i hi = bytes_up(rev_words(I(a)), shb);
    const __m128i lo = bytes_down(rev_words(I(b)), 16 - shb);
    return RI(rev_words(_mm_or_si128(hi, lo)));
}
SK8_VMX_INLINE V __vslo(V a, V b) { return RI(rev_words(bytes_up(rev_words(I(a)), (b.u[3] >> 3) & 15))); }
SK8_VMX_INLINE V __vsro(V a, V b) { return RI(rev_words(bytes_down(rev_words(I(a)), (b.u[3] >> 3) & 15))); }
SK8_VMX_INLINE V __vsl(V a, V b)
{
    const int n = (int)(b.u[3] & 7);
    const __m128i x = I(a);
    const __m128i next = _mm_srli_si128(x, 4); // lane i = word i + 1
    return RI(_mm_or_si128(_mm_sll_epi32(x, _mm_cvtsi32_si128(n)), _mm_srl_epi32(next, _mm_cvtsi32_si128(32 - n))));
}
SK8_VMX_INLINE V __vsr(V a, V b)
{
    const int n = (int)(b.u[3] & 7);
    const __m128i x = I(a);
    const __m128i prev = _mm_slli_si128(x, 4); // lane i = word i - 1
    return RI(_mm_or_si128(_mm_srl_epi32(x, _mm_cvtsi32_si128(n)), _mm_sll_epi32(prev, _mm_cvtsi32_si128(32 - n))));
}

// ---- D3D pack / unpack: FLOAT16_4 (the only format the game uses) is vectorised ------------------------------------------
SK8_VMX_INLINE V __vpkd3d(V t, V b, int dt, int ms, unsigned int shw)
{
    if (dt != VPACK_FLOAT16_4)
        return sk8vmx_ref::__vpkd3d(t, b, dt, ms, shw);
    const __m128i x = I(b);
    const __m128i a = _mm_and_si128(x, _mm_set1_epi32(0x7FFFFFFF));
    __m128i r = _mm_add_epi32(a, _mm_set1_epi32((int)0xC8000000u));
    r = _mm_andnot_si128(_mm_cmplt_epi32(a, _mm_set1_epi32(0x38800000)), r); // too small -> 0
    r = _mm_add_epi32(r, _mm_add_epi32(_mm_set1_epi32(0xFFF), _mm_and_si128(_mm_srli_epi32(r, 13), _mm_set1_epi32(1))));
    r = _mm_and_si128(_mm_srli_epi32(r, 13), _mm_set1_epi32(0x7FFF));
    r = _mm_or_si128(r, _mm_cmpgt_epi32(a, _mm_set1_epi32(0x47FFDFFF))); // saturate
    r = _mm_and_si128(r, _mm_set1_epi32(0x7FFF));
    r = _mm_or_si128(r, _mm_and_si128(_mm_srli_epi32(x, 16), _mm_set1_epi32(0x8000)));
    const V h = RI(r);
    return sk8vmx_ref::d3d_insert(t, (h.u[0] << 16) | h.u[1], (h.u[2] << 16) | h.u[3], ms, shw);
}
SK8_VMX_INLINE V __vupkd3d(V b, int dt)
{
    if (dt != VPACK_FLOAT16_4)
        return sk8vmx_ref::__vupkd3d(b, dt);
    // halves of words 2 and 3, in logical order, zero-extended to words
    const __m128i x = _mm_unpackhi_epi16(I(b), _mm_setzero_si128()); // lo(w2) hi(w2) lo(w3) hi(w3)
    const __m128i h = swap_pairs(x);
    const __m128i e = _mm_and_si128(_mm_srli_epi32(h, 10), _mm_set1_epi32(0x1F));
    __m128i r = _mm_or_si128(_mm_slli_epi32(_mm_add_epi32(e, _mm_set1_epi32(112)), 23), _mm_slli_epi32(_mm_and_si128(h, _mm_set1_epi32(0x3FF)), 13));
    r = _mm_andnot_si128(_mm_cmpeq_epi32(e, _mm_setzero_si128()), r); // exponent 0 -> signed zero
    return RI(_mm_or_si128(r, _mm_slli_epi32(_mm_and_si128(h, _mm_set1_epi32(0x8000)), 16)));
}

// ---- loads and stores ------------------------------------------------------------------------------------------------------
using sk8vmx_ref::ea_of;
SK8_VMX_INLINE V __lvx(const void *base, int off) { return RF(_mm_load_ps((const float *)sk8vmx_ref::ea_ptr(base, off, 15))); }
SK8_VMX_INLINE void __stvx(V v, void *base, int off) { _mm_store_ps((float *)sk8vmx_ref::ea_ptr(base, off, 15), F(v)); }
// The partial loads read exactly the bytes the hardware returns (the reference back-end's memcpy):
// a whole aligned 16-byte load around a smaller object (`__lvlx(&f, 0)` of a local float in
// vpu::VecFloat(float)) is out of that object's bounds, which clang treats as undefined and folds
// away (every vpu Log / Pow / Ceil / divide result was garbage at -O2: the font texture got
// height 0 and its upload overwrote the shaders next to it).
using sk8vmx_ref::__lvlx;
using sk8vmx_ref::__lvrx;
using sk8vmx_ref::__lvebx;
using sk8vmx_ref::__lvehx;
using sk8vmx_ref::__lvewx;
using sk8vmx_ref::__lvsl;
using sk8vmx_ref::__lvsr;
using sk8vmx_ref::__stvebx;
using sk8vmx_ref::__stvehx;
using sk8vmx_ref::__stvewx;
using sk8vmx_ref::__stvlx;
using sk8vmx_ref::__stvrx;

// ---- taken from the reference back-end (unused by the game, or libm based) -------------------------------------------------
using sk8vmx_ref::__vavgsw;
using sk8vmx_ref::__vavguw;
using sk8vmx_ref::__vexptefp;
using sk8vmx_ref::__vlogefp;
using sk8vmx_ref::__vpkpx;
using sk8vmx_ref::__vrlb;
using sk8vmx_ref::__vrlh;
using sk8vmx_ref::__vslb;
using sk8vmx_ref::__vslh;
using sk8vmx_ref::__vsrab;
using sk8vmx_ref::__vsrah;
using sk8vmx_ref::__vsrb;
using sk8vmx_ref::__vsrh;
using sk8vmx_ref::__vupkhpx;
using sk8vmx_ref::__vupklpx;

} // namespace sk8vmx_sse

#endif // SK8_PPC_VMX128_SSE_H
