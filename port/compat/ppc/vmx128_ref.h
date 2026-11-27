// vmx128_ref.h - portable scalar reference back-end (namespace sk8vmx_ref).
// Follows the PowerPC AltiVec / VMX128 definitions literally on the logical big-endian element
// numbering described in vmx128.h. Selected with SK8_VMX_SCALAR=1; also the test oracle and
// the fallback for the rarely used operations of the SIMD back-ends.
// Include through vmx128.h only.
#ifndef SK8_PPC_VMX128_REF_H
#define SK8_PPC_VMX128_REF_H

namespace sk8vmx_ref
{
typedef __vector4 V;
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int8_t s8;
typedef int16_t s16;
typedef int32_t s32;
typedef int64_t s64;

// ---- element access on the logical numbering ---------------------------------------------------
SK8_VMX_INLINE u32 getb(const V &a, int j) { return (a.u[j >> 2] >> ((~j & 3) * 8)) & 0xFFu; }
SK8_VMX_INLINE u32 geth(const V &a, int h) { return (a.u[h >> 1] >> ((~h & 1) * 16)) & 0xFFFFu; }
SK8_VMX_INLINE void setb(V &a, int j, u32 x)
{
    const int s = (~j & 3) * 8;
    a.u[j >> 2] = (a.u[j >> 2] & ~(0xFFu << s)) | ((x & 0xFFu) << s);
}
SK8_VMX_INLINE void seth(V &a, int h, u32 x)
{
    const int s = (~h & 1) * 16;
    a.u[h >> 1] = (a.u[h >> 1] & ~(0xFFFFu << s)) | ((x & 0xFFFFu) << s);
}
SK8_VMX_INLINE V zero()
{
    V r;
    r.u[0] = r.u[1] = r.u[2] = r.u[3] = 0;
    return r;
}
SK8_VMX_INLINE u32 f2u(float f)
{
    u32 u;
    memcpy(&u, &f, 4);
    return u;
}
SK8_VMX_INLINE float u2f(u32 u)
{
    float f;
    memcpy(&f, &u, 4);
    return f;
}
SK8_VMX_INLINE s64 clamp64(s64 v, s64 lo, s64 hi) { return v < lo ? lo : (v > hi ? hi : v); }
SK8_VMX_INLINE float pow2f(int e) { return u2f((u32)(127 + e) << 23); } // 2^e, -126 <= e <= 127
SK8_VMX_INLINE s32 sext5(int s) { return (s32)(((u32)s & 0x1Fu) ^ 0x10u) - 0x10; }
SK8_VMX_INLINE uintptr_t ea_of(const void *base, int off) { return (uintptr_t)base + (uintptr_t)(intptr_t)off; }
// The address ea_of(base, off) - (ea & low) as a pointer derived from base, not from an integer:
// the optimizer then knows which object an access touches. With integer-made pointers clang
// dropped the store of a local float before __lvlx(&f, 0) read it back (vpu::VecFloat(float):
// every Log / Pow / Ceil / divide result was garbage at -O2; the 0-high font texture).
SK8_VMX_INLINE const char *ea_ptr(const void *base, int off, uintptr_t low) { return (const char *)base + off - (ea_of(base, off) & low); }
SK8_VMX_INLINE char *ea_ptr(void *base, int off, uintptr_t low) { return (char *)base + off - (ea_of(base, off) & low); }

// ---- element-wise integer operations ------------------------------------------------------------
#define SK8_REF_W(name, T, expr)                                                                   \
    SK8_VMX_INLINE V name(V a, V b)                                                                \
    {                                                                                              \
        V r;                                                                                       \
        for (int i = 0; i < 4; ++i)                                                                \
        {                                                                                          \
            const T x = (T)a.u[i], y = (T)b.u[i];                                                  \
            r.u[i] = (u32)(expr);                                                                  \
        }                                                                                          \
        return r;                                                                                  \
    }
#define SK8_REF_H(name, T, expr)                                                                   \
    SK8_VMX_INLINE V name(V a, V b)                                                                \
    {                                                                                              \
        V r = zero();                                                                              \
        for (int i = 0; i < 8; ++i)                                                                \
        {                                                                                          \
            const T x = (T)geth(a, i), y = (T)geth(b, i);                                          \
            seth(r, i, (u32)(expr));                                                               \
        }                                                                                          \
        return r;                                                                                  \
    }
#define SK8_REF_B(name, T, expr)                                                                   \
    SK8_VMX_INLINE V name(V a, V b)                                                                \
    {                                                                                              \
        V r = zero();                                                                              \
        for (int i = 0; i < 16; ++i)                                                               \
        {                                                                                          \
            const T x = (T)getb(a, i), y = (T)getb(b, i);                                          \
            setb(r, i, (u32)(expr));                                                               \
        }                                                                                          \
        return r;                                                                                  \
    }

// modulo add / subtract
SK8_REF_B(__vaddubm, u8, x + y)
SK8_REF_H(__vadduhm, u16, x + y)
SK8_REF_W(__vadduwm, u32, x + y)
SK8_REF_B(__vsububm, u8, x - y)
SK8_REF_H(__vsubuhm, u16, x - y)
SK8_REF_W(__vsubuwm, u32, x - y)
// carry out
SK8_REF_W(__vaddcuw, u32, ((u64)x + y) >> 32)
SK8_REF_W(__vsubcuw, u32, x >= y ? 1 : 0)
// saturating
SK8_REF_B(__vaddubs, u8, clamp64((s64)x + y, 0, 0xFF))
SK8_REF_H(__vadduhs, u16, clamp64((s64)x + y, 0, 0xFFFF))
SK8_REF_W(__vadduws, u32, clamp64((s64)x + y, 0, 0xFFFFFFFFll))
SK8_REF_B(__vaddsbs, s8, clamp64((s64)x + y, -128, 127))
SK8_REF_H(__vaddshs, s16, clamp64((s64)x + y, -32768, 32767))
SK8_REF_W(__vaddsws, s32, clamp64((s64)x + y, -2147483647ll - 1, 2147483647ll))
SK8_REF_B(__vsububs, u8, clamp64((s64)x - y, 0, 0xFF))
SK8_REF_H(__vsubuhs, u16, clamp64((s64)x - y, 0, 0xFFFF))
SK8_REF_W(__vsubuws, u32, clamp64((s64)x - y, 0, 0xFFFFFFFFll))
SK8_REF_B(__vsubsbs, s8, clamp64((s64)x - y, -128, 127))
SK8_REF_H(__vsubshs, s16, clamp64((s64)x - y, -32768, 32767))
SK8_REF_W(__vsubsws, s32, clamp64((s64)x - y, -2147483647ll - 1, 2147483647ll))
// rounded average
SK8_REF_B(__vavgub, u8, ((s64)x + y + 1) >> 1)
SK8_REF_H(__vavguh, u16, ((s64)x + y + 1) >> 1)
SK8_REF_W(__vavguw, u32, ((s64)x + y + 1) >> 1)
SK8_REF_B(__vavgsb, s8, ((s64)x + y + 1) >> 1)
SK8_REF_H(__vavgsh, s16, ((s64)x + y + 1) >> 1)
SK8_REF_W(__vavgsw, s32, ((s64)x + y + 1) >> 1)
// compares
SK8_REF_B(__vcmpequb, u8, x == y ? ~0u : 0u)
SK8_REF_H(__vcmpequh, u16, x == y ? ~0u : 0u)
SK8_REF_W(__vcmpequw, u32, x == y ? ~0u : 0u)
SK8_REF_B(__vcmpgtsb, s8, x > y ? ~0u : 0u)
SK8_REF_H(__vcmpgtsh, s16, x > y ? ~0u : 0u)
SK8_REF_W(__vcmpgtsw, s32, x > y ? ~0u : 0u)
SK8_REF_B(__vcmpgtub, u8, x > y ? ~0u : 0u)
SK8_REF_H(__vcmpgtuh, u16, x > y ? ~0u : 0u)
SK8_REF_W(__vcmpgtuw, u32, x > y ? ~0u : 0u)
// min / max
SK8_REF_B(__vmaxsb, s8, x > y ? x : y)
SK8_REF_H(__vmaxsh, s16, x > y ? x : y)
SK8_REF_W(__vmaxsw, s32, x > y ? x : y)
SK8_REF_B(__vmaxub, u8, x > y ? x : y)
SK8_REF_H(__vmaxuh, u16, x > y ? x : y)
SK8_REF_W(__vmaxuw, u32, x > y ? x : y)
SK8_REF_B(__vminsb, s8, x < y ? x : y)
SK8_REF_H(__vminsh, s16, x < y ? x : y)
SK8_REF_W(__vminsw, s32, x < y ? x : y)
SK8_REF_B(__vminub, u8, x < y ? x : y)
SK8_REF_H(__vminuh, u16, x < y ? x : y)
SK8_REF_W(__vminuw, u32, x < y ? x : y)
// per-element shifts and rotates (count = low bits of the matching element of VRB)
SK8_REF_B(__vslb, u8, (u32)x << (y & 7))
SK8_REF_H(__vslh, u16, (u32)x << (y & 15))
SK8_REF_W(__vslw, u32, x << (y & 31))
SK8_REF_B(__vsrb, u8, (u32)x >> (y & 7))
SK8_REF_H(__vsrh, u16, (u32)x >> (y & 15))
SK8_REF_W(__vsrw, u32, x >> (y & 31))
SK8_REF_B(__vsrab, s8, (s32)x >> (y & 7))
SK8_REF_H(__vsrah, s16, (s32)x >> (y & 15))
SK8_REF_W(__vsraw, s32, x >> (y & 31))
SK8_REF_B(__vrlb, u8, ((u32)x << (y & 7)) | ((u32)x >> (8 - (y & 7))))
SK8_REF_H(__vrlh, u16, ((u32)x << (y & 15)) | ((u32)x >> (16 - (y & 15))))
SK8_REF_W(__vrlw, u32, (y & 31) ? ((x << (y & 31)) | (x >> (32 - (y & 31)))) : x)
// logic
SK8_REF_W(__vand, u32, x & y)
SK8_REF_W(__vandc, u32, x & ~y)
SK8_REF_W(__vor, u32, x | y)
SK8_REF_W(__vnor, u32, ~(x | y))
SK8_REF_W(__vxor, u32, x ^ y)

SK8_VMX_INLINE V __vsel(V a, V b, V c)
{
    V r;
    for (int i = 0; i < 4; ++i)
        r.u[i] = (a.u[i] & ~c.u[i]) | (b.u[i] & c.u[i]);
    return r;
}

// ---- floating point -------------------------------------------------------------------------------
// Every float operation is a separate statement so the compiler's default expression-level
// contraction cannot fuse them.
SK8_VMX_INLINE V __vaddfp(V a, V b)
{
    V r;
    for (int i = 0; i < 4; ++i)
        r.v[i] = a.v[i] + b.v[i];
    return r;
}
SK8_VMX_INLINE V __vsubfp(V a, V b)
{
    V r;
    for (int i = 0; i < 4; ++i)
        r.v[i] = a.v[i] - b.v[i];
    return r;
}
SK8_VMX_INLINE V __vmulfp(V a, V b)
{
    V r;
    for (int i = 0; i < 4; ++i)
        r.v[i] = a.v[i] * b.v[i];
    return r;
}
// VRA * VRC + VRB
SK8_VMX_INLINE V __vmaddfp(V a, V c, V b)
{
    V r;
    for (int i = 0; i < 4; ++i)
    {
#if SK8_VMX_FMA
        r.v[i] = fmaf(a.v[i], c.v[i], b.v[i]);
#else
        const float p = a.v[i] * c.v[i];
        r.v[i] = p + b.v[i];
#endif
    }
    return r;
}
// -(a * b - c)   (XDK argument order: __vnmsubfp(est, x, one) == 1 - est * x)
SK8_VMX_INLINE V __vnmsubfp(V a, V b, V c)
{
    V r;
    for (int i = 0; i < 4; ++i)
    {
#if SK8_VMX_FMA
        const float d = fmaf(a.v[i], b.v[i], -c.v[i]);
#else
        const float p = a.v[i] * b.v[i];
        const float d = p - c.v[i];
#endif
        r.u[i] = f2u(d) ^ 0x80000000u;
    }
    return r;
}
// max/min: a NaN operand gives a NaN; max(+0,-0) = +0, min(+0,-0) = -0.
SK8_VMX_INLINE V __vmaxfp(V a, V b)
{
    V r;
    for (int i = 0; i < 4; ++i)
    {
        const float x = a.v[i], y = b.v[i];
        if (x != x || y != y)
            r.v[i] = x + y;
        else if (x == y)
            r.u[i] = a.u[i] & b.u[i];
        else
            r.v[i] = x > y ? x : y;
    }
    return r;
}
SK8_VMX_INLINE V __vminfp(V a, V b)
{
    V r;
    for (int i = 0; i < 4; ++i)
    {
        const float x = a.v[i], y = b.v[i];
        if (x != x || y != y)
            r.v[i] = x + y;
        else if (x == y)
            r.u[i] = a.u[i] | b.u[i];
        else
            r.v[i] = x < y ? x : y;
    }
    return r;
}
// Exact reciprocal / reciprocal square root (see vmx128.h).
SK8_VMX_INLINE V __vrefp(V b)
{
    V r;
    for (int i = 0; i < 4; ++i)
        r.v[i] = 1.0f / b.v[i];
    return r;
}
SK8_VMX_INLINE V __vrsqrtefp(V b)
{
    V r;
    for (int i = 0; i < 4; ++i)
    {
        const float s = sqrtf(b.v[i]);
        r.v[i] = 1.0f / s;
    }
    return r;
}
SK8_VMX_INLINE V __vexptefp(V b)
{
    V r;
    for (int i = 0; i < 4; ++i)
        r.v[i] = exp2f(b.v[i]);
    return r;
}
SK8_VMX_INLINE V __vlogefp(V b)
{
    V r;
    for (int i = 0; i < 4; ++i)
        r.v[i] = log2f(b.v[i]);
    return r;
}
// Round to integral. mode: 0 nearest-even, 1 toward zero, 2 up, 3 down.
SK8_VMX_INLINE float round_lane(float x, int mode)
{
    const u32 sign = f2u(x) & 0x80000000u;
    const float ax = u2f(f2u(x) & 0x7FFFFFFFu);
    if (!(ax < 8388608.0f))
        return x + 0.0f; // already integral, infinity, or NaN (quieted)
    const float t = (float)(s32)x; // truncation, exact
    float r = t;
    if (mode == 0)
    {
        const float d = ax - u2f(f2u(t) & 0x7FFFFFFFu); // fraction, exact, in [0,1)
        const bool odd = ((s32)t & 1) != 0;
        if (d > 0.5f || (d == 0.5f && odd))
            r = sign ? t - 1.0f : t + 1.0f;
    }
    else if (mode == 2)
    {
        if (t < x)
            r = t + 1.0f;
    }
    else if (mode == 3)
    {
        if (t > x)
            r = t - 1.0f;
    }
    return u2f(f2u(r) | sign); // keep the sign of zero results
}
SK8_VMX_INLINE V __vrfin(V b)
{
    V r;
    for (int i = 0; i < 4; ++i)
        r.v[i] = round_lane(b.v[i], 0);
    return r;
}
SK8_VMX_INLINE V __vrfiz(V b)
{
    V r;
    for (int i = 0; i < 4; ++i)
        r.v[i] = round_lane(b.v[i], 1);
    return r;
}
SK8_VMX_INLINE V __vrfip(V b)
{
    V r;
    for (int i = 0; i < 4; ++i)
        r.v[i] = round_lane(b.v[i], 2);
    return r;
}
SK8_VMX_INLINE V __vrfim(V b)
{
    V r;
    for (int i = 0; i < 4; ++i)
        r.v[i] = round_lane(b.v[i], 3);
    return r;
}
// Dot products (VMX128): left-to-right sum of unfused products, replicated to all four lanes.
SK8_VMX_INLINE V __vmsum3fp(V a, V b)
{
    const float p0 = a.v[0] * b.v[0];
    const float p1 = a.v[1] * b.v[1];
    const float p2 = a.v[2] * b.v[2];
    const float s01 = p0 + p1;
    const float s = s01 + p2;
    V r;
    r.v[0] = r.v[1] = r.v[2] = r.v[3] = s;
    return r;
}
SK8_VMX_INLINE V __vmsum4fp(V a, V b)
{
    const float p0 = a.v[0] * b.v[0];
    const float p1 = a.v[1] * b.v[1];
    const float p2 = a.v[2] * b.v[2];
    const float p3 = a.v[3] * b.v[3];
    const float s01 = p0 + p1;
    const float s012 = s01 + p2;
    const float s = s012 + p3;
    V r;
    r.v[0] = r.v[1] = r.v[2] = r.v[3] = s;
    return r;
}
// Float compares (NaN compares false).
SK8_VMX_INLINE V __vcmpeqfp(V a, V b)
{
    V r;
    for (int i = 0; i < 4; ++i)
        r.u[i] = a.v[i] == b.v[i] ? ~0u : 0u;
    return r;
}
SK8_VMX_INLINE V __vcmpgefp(V a, V b)
{
    V r;
    for (int i = 0; i < 4; ++i)
        r.u[i] = a.v[i] >= b.v[i] ? ~0u : 0u;
    return r;
}
SK8_VMX_INLINE V __vcmpgtfp(V a, V b)
{
    V r;
    for (int i = 0; i < 4; ++i)
        r.u[i] = a.v[i] > b.v[i] ? ~0u : 0u;
    return r;
}
// Bounds compare: bit 0x80000000 = !(a <= b), bit 0x40000000 = !(a >= -b).
SK8_VMX_INLINE V __vcmpbfp(V a, V b)
{
    V r;
    for (int i = 0; i < 4; ++i)
    {
        const float nb = u2f(b.u[i] ^ 0x80000000u);
        r.u[i] = (!(a.v[i] <= b.v[i]) ? 0x80000000u : 0u) | (!(a.v[i] >= nb) ? 0x40000000u : 0u);
    }
    return r;
}
// Recording forms: *CR receives the CR6 field in its mfcr position (0x80 all true, 0x20 none).
SK8_VMX_INLINE u32 cr6_of(const V &m)
{
    const u32 all = m.u[0] & m.u[1] & m.u[2] & m.u[3];
    const u32 any = m.u[0] | m.u[1] | m.u[2] | m.u[3];
    return (all == 0xFFFFFFFFu ? SK8_VMX_CR6_ALL_TRUE : 0u) | (any == 0u ? SK8_VMX_CR6_ALL_FALSE : 0u);
}
#define SK8_VMX_RECORDING(name)                                                                    \
    SK8_VMX_INLINE V name##R(V a, V b, unsigned int *cr)                                           \
    {                                                                                              \
        const V r = name(a, b);                                                                    \
        *cr = cr6_of(r);                                                                           \
        return r;                                                                                  \
    }
#define SK8_VMX_RECORDING_ALL                                                                      \
    SK8_VMX_RECORDING(__vcmpeqfp)                                                                  \
    SK8_VMX_RECORDING(__vcmpgefp)                                                                  \
    SK8_VMX_RECORDING(__vcmpgtfp)                                                                  \
    SK8_VMX_RECORDING(__vcmpequb)                                                                  \
    SK8_VMX_RECORDING(__vcmpequh)                                                                  \
    SK8_VMX_RECORDING(__vcmpequw)                                                                  \
    SK8_VMX_RECORDING(__vcmpgtsb)                                                                  \
    SK8_VMX_RECORDING(__vcmpgtsh)                                                                  \
    SK8_VMX_RECORDING(__vcmpgtsw)                                                                  \
    SK8_VMX_RECORDING(__vcmpgtub)                                                                  \
    SK8_VMX_RECORDING(__vcmpgtuh)                                                                  \
    SK8_VMX_RECORDING(__vcmpgtuw)                                                                  \
    SK8_VMX_INLINE V __vcmpbfpR(V a, V b, unsigned int *cr)                                        \
    {                                                                                              \
        const V r = __vcmpbfp(a, b);                                                               \
        *cr = (r.u[0] | r.u[1] | r.u[2] | r.u[3]) == 0 ? SK8_VMX_CR6_ALL_FALSE : 0u;               \
        return r;                                                                                  \
    }
SK8_VMX_RECORDING_ALL

// ---- int <-> float conversions ----------------------------------------------------------------------
// float(int) / 2^scale
SK8_VMX_INLINE V __vcfsx(V b, unsigned int scale)
{
    const float k = pow2f(-(int)(scale & 31));
    V r;
    for (int i = 0; i < 4; ++i)
    {
        const float f = (float)(s32)b.u[i];
        r.v[i] = f * k;
    }
    return r;
}
SK8_VMX_INLINE V __vcfux(V b, unsigned int scale)
{
    const float k = pow2f(-(int)(scale & 31));
    V r;
    for (int i = 0; i < 4; ++i)
    {
        const float f = (float)(double)b.u[i]; // u32 -> double exact, one rounding to float
        r.v[i] = f * k;
    }
    return r;
}
// saturate(trunc(x * 2^scale)); NaN -> 0
SK8_VMX_INLINE V __vctsxs(V b, unsigned int scale)
{
    const float k = pow2f((int)(scale & 31));
    V r;
    for (int i = 0; i < 4; ++i)
    {
        const float x = b.v[i] * k;
        if (x != x)
            r.u[i] = 0;
        else if (x >= 2147483648.0f)
            r.u[i] = 0x7FFFFFFFu;
        else if (x <= -2147483648.0f)
            r.u[i] = 0x80000000u;
        else
            r.u[i] = (u32)(s32)x;
    }
    return r;
}
SK8_VMX_INLINE V __vctuxs(V b, unsigned int scale)
{
    const float k = pow2f((int)(scale & 31));
    V r;
    for (int i = 0; i < 4; ++i)
    {
        const float x = b.v[i] * k;
        if (!(x > 0.0f))
            r.u[i] = 0; // NaN, zero, negative
        else if (x >= 4294967296.0f)
            r.u[i] = 0xFFFFFFFFu;
        else if (x >= 2147483648.0f)
            r.u[i] = (u32)(s32)(x - 2147483648.0f) + 0x80000000u;
        else
            r.u[i] = (u32)(s32)x;
    }
    return r;
}

// ---- splats ---------------------------------------------------------------------------------------
SK8_VMX_INLINE V __vspltw(V b, unsigned int uim)
{
    V r;
    r.u[0] = r.u[1] = r.u[2] = r.u[3] = b.u[uim & 3];
    return r;
}
SK8_VMX_INLINE V __vsplth(V b, unsigned int uim)
{
    const u32 h = geth(b, (int)(uim & 7));
    V r;
    r.u[0] = r.u[1] = r.u[2] = r.u[3] = h * 0x00010001u;
    return r;
}
SK8_VMX_INLINE V __vspltb(V b, unsigned int uim)
{
    const u32 x = getb(b, (int)(uim & 15));
    V r;
    r.u[0] = r.u[1] = r.u[2] = r.u[3] = x * 0x01010101u;
    return r;
}
// 5-bit signed immediates.
SK8_VMX_INLINE V __vspltisw(int sim)
{
    V r;
    r.u[0] = r.u[1] = r.u[2] = r.u[3] = (u32)sext5(sim);
    return r;
}
SK8_VMX_INLINE V __vspltish(int sim)
{
    V r;
    r.u[0] = r.u[1] = r.u[2] = r.u[3] = ((u32)sext5(sim) & 0xFFFFu) * 0x00010001u;
    return r;
}
SK8_VMX_INLINE V __vspltisb(int sim)
{
    V r;
    r.u[0] = r.u[1] = r.u[2] = r.u[3] = ((u32)sext5(sim) & 0xFFu) * 0x01010101u;
    return r;
}

// ---- merges ---------------------------------------------------------------------------------------
SK8_VMX_INLINE V __vmrghb(V a, V b)
{
    V r = zero();
    for (int i = 0; i < 8; ++i)
    {
        setb(r, 2 * i, getb(a, i));
        setb(r, 2 * i + 1, getb(b, i));
    }
    return r;
}
SK8_VMX_INLINE V __vmrglb(V a, V b)
{
    V r = zero();
    for (int i = 0; i < 8; ++i)
    {
        setb(r, 2 * i, getb(a, i + 8));
        setb(r, 2 * i + 1, getb(b, i + 8));
    }
    return r;
}
SK8_VMX_INLINE V __vmrghh(V a, V b)
{
    V r = zero();
    for (int i = 0; i < 4; ++i)
    {
        seth(r, 2 * i, geth(a, i));
        seth(r, 2 * i + 1, geth(b, i));
    }
    return r;
}
SK8_VMX_INLINE V __vmrglh(V a, V b)
{
    V r = zero();
    for (int i = 0; i < 4; ++i)
    {
        seth(r, 2 * i, geth(a, i + 4));
        seth(r, 2 * i + 1, geth(b, i + 4));
    }
    return r;
}
SK8_VMX_INLINE V __vmrghw(V a, V b)
{
    V r;
    r.u[0] = a.u[0];
    r.u[1] = b.u[0];
    r.u[2] = a.u[1];
    r.u[3] = b.u[1];
    return r;
}
SK8_VMX_INLINE V __vmrglw(V a, V b)
{
    V r;
    r.u[0] = a.u[2];
    r.u[1] = b.u[2];
    r.u[2] = a.u[3];
    r.u[3] = b.u[3];
    return r;
}

// ---- packs ----------------------------------------------------------------------------------------
#define SK8_REF_PKW(name, expr)                                                                    \
    SK8_VMX_INLINE V name(V a, V b)                                                                \
    {                                                                                              \
        V r = zero();                                                                              \
        for (int i = 0; i < 8; ++i)                                                                \
        {                                                                                          \
            const u32 x = i < 4 ? a.u[i] : b.u[i - 4];                                             \
            seth(r, i, (u32)(expr));                                                               \
        }                                                                                          \
        return r;                                                                                  \
    }
#define SK8_REF_PKH(name, expr)                                                                    \
    SK8_VMX_INLINE V name(V a, V b)                                                                \
    {                                                                                              \
        V r = zero();                                                                              \
        for (int i = 0; i < 16; ++i)                                                               \
        {                                                                                          \
            const u32 x = i < 8 ? geth(a, i) : geth(b, i - 8);                                     \
            setb(r, i, (u32)(expr));                                                               \
        }                                                                                          \
        return r;                                                                                  \
    }
SK8_REF_PKW(__vpkuwum, x)
SK8_REF_PKW(__vpkuwus, x > 0xFFFFu ? 0xFFFFu : x)
SK8_REF_PKW(__vpkswss, clamp64((s32)x, -32768, 32767))
SK8_REF_PKW(__vpkswus, clamp64((s32)x, 0, 65535))
SK8_REF_PKH(__vpkuhum, x)
SK8_REF_PKH(__vpkuhus, x > 0xFFu ? 0xFFu : x)
SK8_REF_PKH(__vpkshss, clamp64((s16)x, -128, 127))
SK8_REF_PKH(__vpkshus, clamp64((s16)x, 0, 255))
// 8:8:8:8 -> 1:5:5:5 pixels
SK8_REF_PKW(__vpkpx, (((x >> 24) & 1u) << 15) | (((x >> 19) & 0x1Fu) << 10) | (((x >> 11) & 0x1Fu) << 5) | ((x >> 3) & 0x1Fu))

// ---- unpacks --------------------------------------------------------------------------------------
SK8_VMX_INLINE V __vupkhsb(V b)
{
    V r = zero();
    for (int i = 0; i < 8; ++i)
        seth(r, i, (u32)(s32)(s8)getb(b, i));
    return r;
}
SK8_VMX_INLINE V __vupklsb(V b)
{
    V r = zero();
    for (int i = 0; i < 8; ++i)
        seth(r, i, (u32)(s32)(s8)getb(b, i + 8));
    return r;
}
SK8_VMX_INLINE V __vupkhsh(V b)
{
    V r;
    for (int i = 0; i < 4; ++i)
        r.u[i] = (u32)(s32)(s16)geth(b, i);
    return r;
}
SK8_VMX_INLINE V __vupklsh(V b)
{
    V r;
    for (int i = 0; i < 4; ++i)
        r.u[i] = (u32)(s32)(s16)geth(b, i + 4);
    return r;
}
SK8_VMX_INLINE u32 unpack_px(u32 h)
{
    return ((h & 0x8000u) ? 0xFF000000u : 0u) | (((h >> 10) & 0x1Fu) << 16) | (((h >> 5) & 0x1Fu) << 8) | (h & 0x1Fu);
}
SK8_VMX_INLINE V __vupkhpx(V b)
{
    V r;
    for (int i = 0; i < 4; ++i)
        r.u[i] = unpack_px(geth(b, i));
    return r;
}
SK8_VMX_INLINE V __vupklpx(V b)
{
    V r;
    for (int i = 0; i < 4; ++i)
        r.u[i] = unpack_px(geth(b, i + 4));
    return r;
}

// ---- permutes and whole-register shifts ---------------------------------------------------------------
SK8_VMX_INLINE V __vperm(V a, V b, V c)
{
    V r = zero();
    for (int j = 0; j < 16; ++j)
    {
        const u32 k = getb(c, j) & 0x1Fu;
        setb(r, j, k < 16 ? getb(a, (int)k) : getb(b, (int)k - 16));
    }
    return r;
}
// VMX128: result word i = VRB word ((imm >> (6 - 2i)) & 3)
SK8_VMX_INLINE V __vpermwi(V b, unsigned int imm)
{
    V r;
    for (int i = 0; i < 4; ++i)
        r.u[i] = b.u[(imm >> (6 - 2 * i)) & 3];
    return r;
}
// VMX128: rotate VRB left by SHW words, then copy the words selected by WMASK (8 = word 0 ... 1 =
// word 3) over VRT.
SK8_VMX_INLINE V __vrlimi(V t, V b, unsigned int wmask, unsigned int shw)
{
    V r = t;
    for (int i = 0; i < 4; ++i)
        if (wmask & (8u >> i))
            r.u[i] = b.u[(i + shw) & 3];
    return r;
}
SK8_VMX_INLINE V __vsldoi(V a, V b, unsigned int shb)
{
    V r = zero();
    shb &= 15;
    for (int j = 0; j < 16; ++j)
    {
        const int k = j + (int)shb;
        setb(r, j, k < 16 ? getb(a, k) : getb(b, k - 16));
    }
    return r;
}
// Shift the 128-bit value by octets; count = bits 121:124 of VRB.
SK8_VMX_INLINE V __vslo(V a, V b)
{
    const int n = (int)((b.u[3] >> 3) & 15);
    V r = zero();
    for (int j = 0; j + n < 16; ++j)
        setb(r, j, getb(a, j + n));
    return r;
}
SK8_VMX_INLINE V __vsro(V a, V b)
{
    const int n = (int)((b.u[3] >> 3) & 15);
    V r = zero();
    for (int j = n; j < 16; ++j)
        setb(r, j, getb(a, j - n));
    return r;
}
// Shift the 128-bit value by 0..7 bits; count = low 3 bits of VRB (the architecture requires
// every byte of VRB to carry the same count; the last byte is used).
SK8_VMX_INLINE V __vsl(V a, V b)
{
    const int n = (int)(b.u[3] & 7);
    V r = zero();
    for (int j = 0; j < 16; ++j)
        setb(r, j, (getb(a, j) << n) | (j < 15 ? getb(a, j + 1) >> (8 - n) : 0u));
    return r;
}
SK8_VMX_INLINE V __vsr(V a, V b)
{
    const int n = (int)(b.u[3] & 7);
    V r = zero();
    for (int j = 0; j < 16; ++j)
        setb(r, j, (getb(a, j) >> n) | (j > 0 ? getb(a, j - 1) << (8 - n) : 0u));
    return r;
}

// ---- D3D pack / unpack (VMX128) ---------------------------------------------------------------------
// Half floats use the Xenos encoding: no infinity/NaN (exponent 31 is an ordinary binade),
// denormals are not produced or accepted (flush to signed zero), out-of-range saturates to
// 0x7FFF. FLOAT16_4 packs round to nearest even, FLOAT16_2 truncates.
SK8_VMX_INLINE u32 float_to_half(u32 bits, bool round_nearest_even)
{
    const u32 a = bits & 0x7FFFFFFFu;
    u32 r;
    if (a >= 0x47FFE000u)
        r = 0x7FFFu;
    else
    {
        r = a < 0x38800000u ? 0u : a + 0xC8000000u;
        if (round_nearest_even)
            r += 0xFFFu + ((r >> 13) & 1u);
        r = (r >> 13) & 0x7FFFu;
    }
    return r | ((bits & 0x80000000u) >> 16);
}
SK8_VMX_INLINE u32 half_to_float(u32 h)
{
    const u32 sign = (h & 0x8000u) << 16;
    const u32 e = (h >> 10) & 0x1Fu;
    if (e == 0)
        return sign;
    return sign | ((e + 112u) << 23) | ((h & 0x3FFu) << 13);
}
// Clamp a float (given as bits) to [lo, hi] (also bits); NaN gives lo. Returns bits.
SK8_VMX_INLINE u32 clamp_bits(u32 x, u32 lo, u32 hi)
{
    const float f = u2f(x), fl = u2f(lo), fh = u2f(hi);
    if (!(f >= fl))
        return lo;
    return f > fh ? hi : x;
}
// Pack VRB into a 64-bit value (hi:lo). 32-bit formats leave hi = 0.
SK8_VMX_INLINE void d3d_pack(const V &b, int type, u32 &hi, u32 &lo)
{
    hi = lo = 0;
    switch (type)
    {
    case VPACK_D3DCOLOR: // x,y,z,w = R,G,B,A in "3.0 + n * 2^-22" form -> ARGB
    {
        u32 c[4];
        for (int i = 0; i < 4; ++i)
            c[i] = clamp_bits(b.u[i], 0x40400000u, 0x404000FFu) & 0xFFu;
        lo = (c[3] << 24) | (c[0] << 16) | (c[1] << 8) | c[2];
        break;
    }
    case VPACK_NORMSHORT2:
        lo = ((clamp_bits(b.u[0], 0x403F8001u, 0x40407FFFu) & 0xFFFFu) << 16) | (clamp_bits(b.u[1], 0x403F8001u, 0x40407FFFu) & 0xFFFFu);
        break;
    case VPACK_NORMPACKED32: // w:2 z:10 y:10 x:10
        lo = (clamp_bits(b.u[0], 0x403FFE01u, 0x404001FFu) & 0x3FFu) | ((clamp_bits(b.u[1], 0x403FFE01u, 0x404001FFu) & 0x3FFu) << 10) |
             ((clamp_bits(b.u[2], 0x403FFE01u, 0x404001FFu) & 0x3FFu) << 20) | ((clamp_bits(b.u[3], 0x40400000u, 0x40400001u) & 0x3u) << 30);
        break;
    case VPACK_FLOAT16_2:
        lo = (float_to_half(b.u[0], false) << 16) | float_to_half(b.u[1], false);
        break;
    case VPACK_NORMSHORT4:
        hi = ((clamp_bits(b.u[0], 0x403F8001u, 0x40407FFFu) & 0xFFFFu) << 16) | (clamp_bits(b.u[1], 0x403F8001u, 0x40407FFFu) & 0xFFFFu);
        lo = ((clamp_bits(b.u[2], 0x403F8001u, 0x40407FFFu) & 0xFFFFu) << 16) | (clamp_bits(b.u[3], 0x403F8001u, 0x40407FFFu) & 0xFFFFu);
        break;
    case VPACK_FLOAT16_4:
        hi = (float_to_half(b.u[0], true) << 16) | float_to_half(b.u[1], true);
        lo = (float_to_half(b.u[2], true) << 16) | float_to_half(b.u[3], true);
        break;
    default: // VPACK_NORMPACKED64: not implemented (unused by the game)
        break;
    }
}
// Insert the packed 64-bit value (hi:lo) into VRT according to mask-select and shift.
SK8_VMX_INLINE V d3d_insert(V t, u32 hi, u32 lo, int ms, unsigned int shw)
{
    V r = t;
    shw &= 3;
    if (ms == VPACK_32)
        r.u[3 - shw] = lo;
    else if (ms == VPACK_64LO || ms == VPACK_64HI)
    {
        if (shw < 3)
        {
            r.u[2 - shw] = hi;
            r.u[3 - shw] = lo;
        }
        else if (ms == VPACK_64LO)
            r.u[0] = lo;
        else
            r.u[3] = hi;
    }
    return r;
}
SK8_VMX_INLINE V __vpkd3d(V t, V b, int dt, int ms, unsigned int shw)
{
    u32 hi, lo;
    d3d_pack(b, dt, hi, lo);
    return d3d_insert(t, hi, lo, ms, shw);
}
SK8_VMX_INLINE u32 normshort_unpack(u32 s) // 3.0 + n * 2^-22; -32768 gives a NaN
{
    const u32 r = 0x40400000u + (u32)(s32)(s16)s;
    return r == 0x403F8000u ? 0x7FC00000u : r;
}
SK8_VMX_INLINE u32 norm10_unpack(u32 x)
{
    const s32 n = (s32)(x << 22) >> 22;
    return n == -512 ? 0x7FC00000u : 0x40400000u + (u32)n;
}
// The packed value is read from the low words: word 3 (32-bit formats) or words 2:3.
SK8_VMX_INLINE V __vupkd3d(V b, int dt)
{
    V r = zero();
    const u32 hi = b.u[2], lo = b.u[3];
    switch (dt)
    {
    case VPACK_D3DCOLOR: // ARGB -> x,y,z,w = R,G,B,A as 1.0 + n * 2^-23
        r.u[0] = 0x3F800000u | ((lo >> 16) & 0xFFu);
        r.u[1] = 0x3F800000u | ((lo >> 8) & 0xFFu);
        r.u[2] = 0x3F800000u | (lo & 0xFFu);
        r.u[3] = 0x3F800000u | (lo >> 24);
        break;
    case VPACK_NORMSHORT2:
        r.u[0] = normshort_unpack(lo >> 16);
        r.u[1] = normshort_unpack(lo & 0xFFFFu);
        r.u[2] = 0;
        r.u[3] = 0x3F800000u;
        break;
    case VPACK_NORMPACKED32:
        r.u[0] = norm10_unpack(lo);
        r.u[1] = norm10_unpack(lo >> 10);
        r.u[2] = norm10_unpack(lo >> 20);
        r.u[3] = 0x3F800000u | (lo >> 30);
        break;
    case VPACK_FLOAT16_2:
        r.u[0] = half_to_float(lo >> 16);
        r.u[1] = half_to_float(lo & 0xFFFFu);
        r.u[2] = 0;
        r.u[3] = 0x3F800000u;
        break;
    case VPACK_NORMSHORT4:
        r.u[0] = normshort_unpack(hi >> 16);
        r.u[1] = normshort_unpack(hi & 0xFFFFu);
        r.u[2] = normshort_unpack(lo >> 16);
        r.u[3] = normshort_unpack(lo & 0xFFFFu);
        break;
    case VPACK_FLOAT16_4:
        r.u[0] = half_to_float(hi >> 16);
        r.u[1] = half_to_float(hi & 0xFFFFu);
        r.u[2] = half_to_float(lo >> 16);
        r.u[3] = half_to_float(lo & 0xFFFFu);
        break;
    default: // VPACK_NORMPACKED64: not implemented (unused by the game)
        break;
    }
    return r;
}

// ---- loads and stores -------------------------------------------------------------------------------
// Aligned load/store; the low four address bits are ignored, as on the hardware.
SK8_VMX_INLINE V __lvx(const void *base, int off)
{
    V r;
    memcpy(&r, ea_ptr(base, off, 15), 16);
    return r;
}
SK8_VMX_INLINE void __stvx(V v, void *base, int off) { memcpy(ea_ptr(base, off, 15), &v, 16); }
// Left / right partial loads and stores on the raw memory image (see vmx128.h, MEMORY CAVEAT).
SK8_VMX_INLINE V __lvlx(const void *base, int off)
{
    const uintptr_t ea = ea_of(base, off);
    const size_t n = (size_t)(ea & 15);
    V r = zero();
    memcpy(&r, ea_ptr(base, off, 0), 16 - n);
    return r;
}
SK8_VMX_INLINE V __lvrx(const void *base, int off)
{
    const uintptr_t ea = ea_of(base, off);
    const size_t n = (size_t)(ea & 15);
    V r = zero();
    if (n)
        memcpy((char *)&r + (16 - n), ea_ptr(base, off, 15), n);
    return r;
}
SK8_VMX_INLINE void __stvlx(V v, void *base, int off)
{
    const uintptr_t ea = ea_of(base, off);
    const size_t n = (size_t)(ea & 15);
    if (n == 0)
        memcpy(ea_ptr(base, off, 0), &v, 16);
    else
        memcpy(ea_ptr(base, off, 0), &v, 16 - n);
}
SK8_VMX_INLINE void __stvrx(V v, void *base, int off)
{
    const uintptr_t ea = ea_of(base, off);
    const size_t n = (size_t)(ea & 15);
    if (n)
        memcpy(ea_ptr(base, off, 15), (const char *)&v + (16 - n), n);
}
// Permute controls for the unaligned-access idiom: logical bytes sh..sh+15 / 16-sh..31-sh.
SK8_VMX_INLINE V __lvsl(const void *base, int off)
{
    const u32 sh = (u32)(ea_of(base, off) & 15);
    V r;
    for (int i = 0; i < 4; ++i)
        r.u[i] = 0x00010203u + (sh + 4u * (u32)i) * 0x01010101u;
    return r;
}
SK8_VMX_INLINE V __lvsr(const void *base, int off)
{
    const u32 sh = (u32)(ea_of(base, off) & 15);
    V r;
    for (int i = 0; i < 4; ++i)
        r.u[i] = 0x00010203u + (16u - sh + 4u * (u32)i) * 0x01010101u;
    return r;
}
// Typed element loads/stores: the native uint8/uint16/uint32 at the (element-aligned) address
// goes to / comes from the logical element (ea & 15) / size. Other elements load as zero
// (undefined on the hardware).
SK8_VMX_INLINE V __lvebx(const void *base, int off)
{
    const uintptr_t ea = ea_of(base, off);
    V r = zero();
    setb(r, (int)(ea & 15), *(const u8 *)ea_ptr(base, off, 0));
    return r;
}
SK8_VMX_INLINE V __lvehx(const void *base, int off)
{
    const uintptr_t ea = ea_of(base, off) & ~(uintptr_t)1;
    u16 x;
    memcpy(&x, ea_ptr(base, off, 1), 2);
    V r = zero();
    seth(r, (int)((ea & 15) >> 1), x);
    return r;
}
SK8_VMX_INLINE V __lvewx(const void *base, int off)
{
    const uintptr_t ea = ea_of(base, off) & ~(uintptr_t)3;
    V r = zero();
    memcpy(&r.u[(ea & 15) >> 2], ea_ptr(base, off, 3), 4);
    return r;
}
SK8_VMX_INLINE void __stvebx(V v, void *base, int off)
{
    const uintptr_t ea = ea_of(base, off);
    *(u8 *)ea_ptr(base, off, 0) = (u8)getb(v, (int)(ea & 15));
}
SK8_VMX_INLINE void __stvehx(V v, void *base, int off)
{
    const uintptr_t ea = ea_of(base, off) & ~(uintptr_t)1;
    const u16 x = (u16)geth(v, (int)((ea & 15) >> 1));
    memcpy(ea_ptr(base, off, 1), &x, 2);
}
SK8_VMX_INLINE void __stvewx(V v, void *base, int off)
{
    const uintptr_t ea = ea_of(base, off) & ~(uintptr_t)3;
    memcpy(ea_ptr(base, off, 3), &v.u[(ea & 15) >> 2], 4);
}

} // namespace sk8vmx_ref

#endif // SK8_PPC_VMX128_REF_H
