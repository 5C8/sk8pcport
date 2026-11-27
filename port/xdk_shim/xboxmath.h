// <xboxmath.h> for the PC build (owner: CPU lane).
//
// The XDK's xboxmath (XDK 2.0.5632, packages/xenonsdk/.../include/xbox/xboxmath.h + xmvector.inl,
// xmmatrix.inl, xmmisc.inl, xmconvert.inl) is an inline library over __vector4.  This shim
// carries every xboxmath name the game and its packages use (census over the tree outside
// packages/xenonsdk, 2026-11-18: 49 names; the rwaudiocore XMA* hardware-decoder API is not
// math and lives in <xmadecoder.h>), the functions those depend on, the XMVECTOR operators and
// the header's macro set.
//
// NUMERICS: every function body is the XDK's _VMX128_INTRINSICS_ path, statement for statement,
// on the VMX128 compat layer (port/compat/ppc).  So XMVectorSin/Cos/SinCos/Tan/ASin/ACos/ATan,
// XMScalarSinCos, XMVectorPowEst ... evaluate the console's polynomials in the console's
// operation order, and the results are the console's up to the documented deviations of the
// compat layer (port/compat/README.md, "Known deviations"):
//   * __vrefp / __vrsqrtefp are exact instead of the hardware's 12-bit estimates, so functions
//     that refine an estimate (Reciprocal, Tan, ATan, ASin, ACos, Vector*Length, Normalize*,
//     TransformCoord, RotationAxis) can differ from the console in the last bits;
//   * __vexptefp / __vlogefp call exp2f / log2f (XMVectorPowEst);
//   * __vmaddfp is fused only with SK8_VMX_FMA=1 (the game build sets it, as on the console);
//   * __vmsum3fp / __vmsum4fp sum left to right (dot products, matrix multiply);
//   * scalar float code (XMScalarModAngle) is plain C: whether the console compiler fused its
//     multiply-subtract is not known.
// Bodies that only move data (XMVectorSet, XMVectorReplicate, XMVectorScale's splat) are
// written as direct element assignments: bit-identical to the XDK's __lvlx + __vrlimi
// sequences under the compat model, without taking the address of a by-value parameter.
// Matrices are passed by const reference (by value in the XDK): same results, and 32-bit
// targets cannot pass 16-byte-aligned structs by value.
//
// Names not listed here do not exist yet: add them from the XDK source the same way (its
// _VMX128_INTRINSICS_ branch) when a new caller appears.  port/compat/tests/xboxmath_test.cpp
// checks this header.
#ifndef SK8_XDK_SHIM_XBOXMATH_H
#define SK8_XDK_SHIM_XBOXMATH_H

#ifndef __cplusplus
#error "xboxmath.h (PC shim) is C++ only"
#endif

#include <math.h>
#include <stdio.h>
#include <vectorintrinsics.h>

// The console header selects this path from the compiler; nothing in the game tests it, but
// code ported from XDK samples might.
#ifndef _VMX128_INTRINSICS_
#define _VMX128_INTRINSICS_
#endif

#ifndef XMINLINE
#define XMINLINE inline
#endif
#ifndef XMFINLINE
#if defined(_MSC_VER) || defined(__clang__) && defined(_WIN32)
#define XMFINLINE __forceinline
#else
#define XMFINLINE inline __attribute__((always_inline))
#endif
#endif

#ifndef XMDEBUG
#ifdef _DEBUG
#define XMDEBUG
#endif
#endif // !XMDEBUG

#ifndef XMASSERT
#ifdef XMDEBUG
#define XMASSERT(Expression) ((void)((Expression) || (XMAssert(#Expression, __FILE__, __LINE__), 0)))
#else
#define XMASSERT(Expression) ((void)0)
#endif
#endif // !XMASSERT

#ifndef _NOALIGNMENT_
#define _DECLSPEC_ALIGN_16_ __declspec(align(16))
#else
#define _DECLSPEC_ALIGN_16_
#endif

// Defined by the XDK header (it is not a separate intrinsic in the 5632 SDK).
#ifndef __vmaddcfp
#define __vmaddcfp(VRA, VRC, VRB) __vmaddfp(VRA, VRC, VRB)
#endif

// ---- constants ---------------------------------------------------------------------------------

#define XM_PI               3.141592654f
#define XM_2PI              6.283185307f
#define XM_1DIVPI           0.318309886f
#define XM_1DIV2PI          0.159154943f
#define XM_PIDIV2           1.570796327f
#define XM_PIDIV4           0.785398163f

#define XM_SELECT_0         0x00000000
#define XM_SELECT_1         0xFFFFFFFF

#define XM_PERMUTE_0X       0x00010203
#define XM_PERMUTE_0Y       0x04050607
#define XM_PERMUTE_0Z       0x08090A0B
#define XM_PERMUTE_0W       0x0C0D0E0F
#define XM_PERMUTE_1X       0x10111213
#define XM_PERMUTE_1Y       0x14151617
#define XM_PERMUTE_1Z       0x18191A1B
#define XM_PERMUTE_1W       0x1C1D1E1F

#define XM_CRMASK_CR6       0x000000F0
#define XM_CRMASK_CR6TRUE   0x00000080
#define XM_CRMASK_CR6FALSE  0x00000020
#define XM_CRMASK_CR6BOUNDS XM_CRMASK_CR6FALSE

#define XM_CACHE_LINE_SIZE  128

// ---- macros ------------------------------------------------------------------------------------

#define XMConvertToRadians(Degrees)        ((Degrees) * (XM_PI / 180.0f))
#define XMConvertToDegrees(Radians)        ((Radians) * (180.0f / XM_PI))

#define XMComparisonAllTrue(CR)            (((CR) & XM_CRMASK_CR6TRUE) == XM_CRMASK_CR6TRUE)
#define XMComparisonAnyTrue(CR)            (((CR) & XM_CRMASK_CR6FALSE) != XM_CRMASK_CR6FALSE)
#define XMComparisonAllFalse(CR)           (((CR) & XM_CRMASK_CR6FALSE) == XM_CRMASK_CR6FALSE)
#define XMComparisonAnyFalse(CR)           (((CR) & XM_CRMASK_CR6TRUE) != XM_CRMASK_CR6TRUE)
#define XMComparisonMixed(CR)              (((CR) & XM_CRMASK_CR6) == 0)
#define XMComparisonAllInBounds(CR)        (((CR) & XM_CRMASK_CR6BOUNDS) == XM_CRMASK_CR6BOUNDS)
#define XMComparisonAnyOutOfBounds(CR)     (((CR) & XM_CRMASK_CR6BOUNDS) != XM_CRMASK_CR6BOUNDS)

#define XMConvertVectorIntToFloat(VectorInt, DivExponent)    __vcfsx(VectorInt, DivExponent)
#define XMConvertVectorUIntToFloat(VectorUInt, DivExponent)  __vcfux(VectorUInt, DivExponent)
#define XMConvertVectorFloatToInt(VectorFloat, MulExponent)  __vctsxs(VectorFloat, MulExponent)
#define XMConvertVectorFloatToUInt(VectorFloat, MulExponent) __vctuxs(VectorFloat, MulExponent)

#define XMVectorSetBinaryConstant(C0, C1, C2, C3)       __vpermwi(__vupkd3d(__vspltisw(0), VPACK_NORMSHORT2), \
                                                            ((((C0) & 1) + 2) << 6) | ((((C1) & 1) + 2) << 4) | \
                                                            ((((C2) & 1) + 2) << 2) | (((C3) & 1) + 2))
#define XMVectorSplatConstant(IntConstant, DivExponent) __vcfsx(__vspltisw((IntConstant)), (DivExponent))
#define XMVectorSplatConstantInt(IntConstant)           __vspltisw((IntConstant))

#define XMVectorShiftLeft(V1, V2, Elements) __vsldoi((V1), (V2), (Elements) << 2)
#define XMVectorRotateLeft(V, Elements)     __vsldoi((V), (V), (Elements) << 2)
#define XMVectorRotateRight(V, Elements)    __vsldoi((V), (V), ((4 - (Elements)) & 3) << 2)
#define XMVectorSwizzle(V, E0, E1, E2, E3)  __vpermwi((V), (((E0) & 3) << 6) | (((E1) & 3) << 4) | \
                                                           (((E2) & 3) << 2) | ((E3) & 3))
#define XMVectorInsert(VD, VS, VSLeftRotateElements, Select0, Select1, Select2, Select3) \
                                           __vrlimi((VD), (VS), (((Select0) & 1) << 3) | \
                                                                (((Select1) & 1) << 2) | \
                                                                (((Select2) & 1) << 1) | \
                                                                ((Select3) & 1), (VSLeftRotateElements) & 3)

#define XMDUMMY_INITIALIZE_VECTOR(V)    (V = __vspltisw(0))
#define XMDUMMY_INITIALIZE_UINT(U)      (U = 0)

// ---- types -------------------------------------------------------------------------------------

typedef __vector4 XMVECTOR;
typedef const XMVECTOR FXMVECTOR;   // later DirectXMath spellings, harmless here
typedef const XMVECTOR CXMVECTOR;

// Four uint32 (constant tables written as integers, read through *(XMVECTOR*)).
typedef _DECLSPEC_ALIGN_16_ unsigned int __vector4i[4];
typedef __vector4i XMVECTORI;

typedef unsigned short HALF;

// Row-major 4x4 matrix: r[0..3] are the rows.
typedef struct _XMMATRIX
{
    union
    {
        XMVECTOR r[4];
        struct
        {
            float _11, _12, _13, _14;
            float _21, _22, _23, _24;
            float _31, _32, _33, _34;
            float _41, _42, _43, _44;
        };
        float m[4][4];
    };

    _XMMATRIX() {}
    _XMMATRIX(XMVECTOR R0, XMVECTOR R1, XMVECTOR R2, XMVECTOR R3)
    {
        r[0] = R0;
        r[1] = R1;
        r[2] = R2;
        r[3] = R3;
    }
    _XMMATRIX(float m00, float m01, float m02, float m03,
              float m10, float m11, float m12, float m13,
              float m20, float m21, float m22, float m23,
              float m30, float m31, float m32, float m33)
    {
        m[0][0] = m00; m[0][1] = m01; m[0][2] = m02; m[0][3] = m03;
        m[1][0] = m10; m[1][1] = m11; m[1][2] = m12; m[1][3] = m13;
        m[2][0] = m20; m[2][1] = m21; m[2][2] = m22; m[2][3] = m23;
        m[3][0] = m30; m[3][1] = m31; m[3][2] = m32; m[3][3] = m33;
    }
    explicit _XMMATRIX(const float *pArray)
    {
        for (int i = 0; i < 16; ++i)
            m[i >> 2][i & 3] = pArray[i];
    }

    float operator()(unsigned int Row, unsigned int Column) const { return m[Row][Column]; }
    float &operator()(unsigned int Row, unsigned int Column) { return m[Row][Column]; }

    inline _XMMATRIX &operator*=(const _XMMATRIX &M);
    inline _XMMATRIX operator*(const _XMMATRIX &M) const;
} XMMATRIX;

typedef const XMMATRIX &CXMMATRIX;

// ---- global constants (the subset the functions below read) ------------------------------------

#if defined(_MSC_VER) || defined(_WIN32)
#define XMGLOBALCONST extern const __declspec(selectany)
#else
#define XMGLOBALCONST extern const __attribute__((weak))
#endif

XMGLOBALCONST XMVECTOR  g_XMSinCoefficients0    = {1.0f, -0.166666667f, 8.333333333e-3f, -1.984126984e-4f};
XMGLOBALCONST XMVECTOR  g_XMSinCoefficients1    = {2.755731922e-6f, -2.505210839e-8f, 1.605904384e-10f, -7.647163732e-13f};
XMGLOBALCONST XMVECTOR  g_XMSinCoefficients2    = {2.811457254e-15f, -8.220635247e-18f, 1.957294106e-20f, -3.868170171e-23f};
XMGLOBALCONST XMVECTOR  g_XMCosCoefficients0    = {1.0f, -0.5f, 4.166666667e-2f, -1.388888889e-3f};
XMGLOBALCONST XMVECTOR  g_XMCosCoefficients1    = {2.480158730e-5f, -2.755731922e-7f, 2.087675699e-9f, -1.147074560e-11f};
XMGLOBALCONST XMVECTOR  g_XMCosCoefficients2    = {4.779477332e-14f, -1.561920697e-16f, 4.110317623e-19f, -8.896791392e-22f};
XMGLOBALCONST XMVECTOR  g_XMASinCoefficients0   = {-0.05806367563904f, -0.41861972469416f, 0.22480114791621f, 2.17337241360606f};
XMGLOBALCONST XMVECTOR  g_XMASinCoefficients1   = {0.61657275907170f, 4.29696498283455f, -1.18942822255452f, -6.53784832094831f};
XMGLOBALCONST XMVECTOR  g_XMASinCoefficients2   = {-1.36926553863413f, -4.48179294237210f, 1.41810672941833f, 5.48179257935713f};
XMGLOBALCONST XMVECTOR  g_XMPiConstants0        = {XM_PI, XM_2PI, XM_1DIVPI, XM_1DIV2PI};
XMGLOBALCONST XMVECTORI g_XMNegativeZero        = {0x80000000, 0x80000000, 0x80000000, 0x80000000};
XMGLOBALCONST XMVECTOR  g_XMOne                 = {1.0f, 1.0f, 1.0f, 1.0f};
XMGLOBALCONST XMVECTOR  g_XMIdentityR0          = {1.0f, 0.0f, 0.0f, 0.0f};
XMGLOBALCONST XMVECTOR  g_XMIdentityR1          = {0.0f, 1.0f, 0.0f, 0.0f};
XMGLOBALCONST XMVECTOR  g_XMIdentityR2          = {0.0f, 0.0f, 1.0f, 0.0f};
XMGLOBALCONST XMVECTOR  g_XMIdentityR3          = {0.0f, 0.0f, 0.0f, 1.0f};

// ---- XMAssert (XMDEBUG builds) -----------------------------------------------------------------

#if defined(_WIN32)
extern "C" __declspec(dllimport) void __stdcall OutputDebugStringA(const char *lpOutputString);
#endif

XMINLINE void XMAssert(const char *pExpression, const char *pFileName, unsigned int LineNumber)
{
    char aLine[16];
    snprintf(aLine, sizeof(aLine), "%u", LineNumber);
#if defined(_WIN32)
    OutputDebugStringA("Assertion failed: ");
    OutputDebugStringA(pExpression);
    OutputDebugStringA(", file ");
    OutputDebugStringA(pFileName);
    OutputDebugStringA(", line ");
    OutputDebugStringA(aLine);
    OutputDebugStringA("\r\n");
    __debugbreak();
#else
    fprintf(stderr, "Assertion failed: %s, file %s, line %s\n", pExpression, pFileName, aLine);
    __builtin_trap();
#endif
}

// ---- initialisation, splats, selection ---------------------------------------------------------

XMFINLINE XMVECTOR XMVectorZero()
{
    return __vspltisw(0);
}

XMFINLINE XMVECTOR XMVectorSet(float x, float y, float z, float w)
{
    XMVECTOR V;
    V.v[0] = x;
    V.v[1] = y;
    V.v[2] = z;
    V.v[3] = w;
    return V;
}

XMFINLINE XMVECTOR XMVectorSetInt(unsigned int x, unsigned int y, unsigned int z, unsigned int w)
{
    XMVECTOR V;
    V.u[0] = x;
    V.u[1] = y;
    V.u[2] = z;
    V.u[3] = w;
    return V;
}

XMFINLINE XMVECTOR XMVectorReplicate(float Value)
{
    XMVECTOR V;
    V.v[0] = V.v[1] = V.v[2] = V.v[3] = Value;
    return V;
}

XMFINLINE XMVECTOR XMVectorTrueInt() { return __vspltisw(-1); }
XMFINLINE XMVECTOR XMVectorFalseInt() { return __vspltisw(0); }
XMFINLINE XMVECTOR XMVectorSplatX(XMVECTOR V) { return __vspltw(V, 0); }
XMFINLINE XMVECTOR XMVectorSplatY(XMVECTOR V) { return __vspltw(V, 1); }
XMFINLINE XMVECTOR XMVectorSplatZ(XMVECTOR V) { return __vspltw(V, 2); }
XMFINLINE XMVECTOR XMVectorSplatW(XMVECTOR V) { return __vspltw(V, 3); }

XMFINLINE XMVECTOR XMVectorPermute(XMVECTOR V1, XMVECTOR V2, XMVECTOR Control)
{
    return __vperm(V1, V2, Control);
}

XMFINLINE XMVECTOR XMVectorSelect(XMVECTOR V1, XMVECTOR V2, XMVECTOR Control)
{
    return __vsel(V1, V2, Control);
}

// ---- comparison --------------------------------------------------------------------------------

XMFINLINE XMVECTOR XMVectorEqual(XMVECTOR V1, XMVECTOR V2) { return __vcmpeqfp(V1, V2); }
XMFINLINE XMVECTOR XMVectorEqualInt(XMVECTOR V1, XMVECTOR V2) { return __vcmpequw(V1, V2); }
XMFINLINE XMVECTOR XMVectorGreater(XMVECTOR V1, XMVECTOR V2) { return __vcmpgtfp(V1, V2); }
XMFINLINE XMVECTOR XMVectorGreaterOrEqual(XMVECTOR V1, XMVECTOR V2) { return __vcmpgefp(V1, V2); }
XMFINLINE XMVECTOR XMVectorLess(XMVECTOR V1, XMVECTOR V2) { return __vcmpgtfp(V2, V1); }
XMFINLINE XMVECTOR XMVectorLessOrEqual(XMVECTOR V1, XMVECTOR V2) { return __vcmpgefp(V2, V1); }

XMFINLINE XMVECTOR XMVectorMin(XMVECTOR V1, XMVECTOR V2) { return __vminfp(V1, V2); }
XMFINLINE XMVECTOR XMVectorMax(XMVECTOR V1, XMVECTOR V2) { return __vmaxfp(V1, V2); }

// ---- arithmetic --------------------------------------------------------------------------------

XMFINLINE XMVECTOR XMVectorAdd(XMVECTOR V1, XMVECTOR V2) { return __vaddfp(V1, V2); }
XMFINLINE XMVECTOR XMVectorSubtract(XMVECTOR V1, XMVECTOR V2) { return __vsubfp(V1, V2); }
XMFINLINE XMVECTOR XMVectorMultiply(XMVECTOR V1, XMVECTOR V2) { return __vmulfp(V1, V2); }

XMFINLINE XMVECTOR XMVectorMultiplyAdd(XMVECTOR V1, XMVECTOR V2, XMVECTOR V3)
{
    return __vmaddfp(V1, V2, V3);
}

XMFINLINE XMVECTOR XMVectorNegativeMultiplySubtract(XMVECTOR V1, XMVECTOR V2, XMVECTOR V3)
{
    return __vnmsubfp(V1, V2, V3);
}

XMFINLINE XMVECTOR XMVectorNegate(XMVECTOR V)
{
    XMVECTOR SignMask = __vspltisw(-1);
    SignMask = __vslw(SignMask, SignMask);
    return __vxor(V, SignMask);
}

XMFINLINE XMVECTOR XMVectorAbs(XMVECTOR V)
{
    XMVECTOR SignMask = __vspltisw(-1);
    SignMask = __vslw(SignMask, SignMask);
    return __vandc(V, SignMask);
}

XMFINLINE XMVECTOR XMVectorScale(XMVECTOR V, float ScaleFactor)
{
    return __vmulfp(V, XMVectorReplicate(ScaleFactor));
}

XMFINLINE XMVECTOR XMVectorReciprocal(XMVECTOR V)
{
    XMVECTOR Reciprocal, S0, S1, Refine;
    XMDUMMY_INITIALIZE_VECTOR(S1);
    Reciprocal = __vrefp(V);
    // y1 = y0 + y0 * (1.0 - x * y0), twice
    S1 = __vupkd3d(S1, VPACK_NORMSHORT2);
    S0 = __vspltw(S1, 3);
    S0 = __vnmsubfp(V, Reciprocal, S0);
    S0 = __vmaddcfp(Reciprocal, S0, Reciprocal);
    S1 = __vspltw(S1, 3);
    S1 = __vnmsubfp(V, S0, S1);
    Refine = __vcmpeqfp(S0, S0);
    S0 = __vmaddfp(S0, S1, S0);
    Refine = __vsel(Reciprocal, S0, Refine);
    return Refine;
}

XMFINLINE XMVECTOR XMVectorSqrt(XMVECTOR V)
{
    XMVECTOR OneHalfV, Reciprocal, Scale, RsqNotNaN, ScaleNotNaN, Select, Result;
    Scale = __vspltisw(1);
    Result = __vrsqrtefp(V);
    Scale = __vcfsx(Scale, 1);
    OneHalfV = __vmulfp(V, Scale);
    Reciprocal = __vmulfp(Result, Result);
    RsqNotNaN = __vcmpeqfp(Result, Result);
    Scale = __vnmsubfp(OneHalfV, Reciprocal, Scale);
    Result = __vmaddfp(Result, Scale, Result);
    ScaleNotNaN = __vcmpeqfp(Scale, Scale);
    Select = __vxor(ScaleNotNaN, RsqNotNaN);
    Result = __vmulfp(V, Result);
    Select = __vsel(Result, V, Select);
    return Select;
}

XMFINLINE XMVECTOR XMVectorReciprocalSqrt(XMVECTOR V)
{
    XMVECTOR ReciprocalSqrt, OneHalfV, Reciprocal, Scale;
    Scale = __vspltisw(1);
    ReciprocalSqrt = __vrsqrtefp(V);
    Scale = __vcfsx(Scale, 1);
    OneHalfV = __vmulfp(V, Scale);
    Reciprocal = __vmulfp(ReciprocalSqrt, ReciprocalSqrt);
    Scale = __vnmsubfp(OneHalfV, Reciprocal, Scale);
    ReciprocalSqrt = __vmaddfp(ReciprocalSqrt, Scale, ReciprocalSqrt);
    return ReciprocalSqrt;
}

XMFINLINE XMVECTOR XMVectorReciprocalSqrtEst(XMVECTOR V) { return __vrsqrtefp(V); }
XMFINLINE XMVECTOR XMVectorReciprocalEst(XMVECTOR V) { return __vrefp(V); }

// ---- transcendental ----------------------------------------------------------------------------

XMINLINE XMVECTOR XMVectorSin(XMVECTOR V)
{
    XMVECTOR V1, V2, V3, V5, V7, V9, V11, V13, V15, V17, V19, V21, V23;
    XMVECTOR S1, S2, S3, S4, S5, S6, S7, S8, S9, S10, S11;
    XMVECTOR ReciprocalTwoPi, TwoPi;
    XMVECTOR Result;

    ReciprocalTwoPi = __vspltw(g_XMPiConstants0, 3);
    V1 = __vmulfp(V, ReciprocalTwoPi);
    TwoPi = __vspltw(g_XMPiConstants0, 1);
    Result = V;
    V1 = __vrfin(V1);
    Result = __vnmsubfp(TwoPi, V1, Result);

    V2 = __vmulfp(Result, Result);
    S1 = __vspltw(g_XMSinCoefficients0, 1);
    S2 = __vspltw(g_XMSinCoefficients0, 2);
    S3 = __vspltw(g_XMSinCoefficients0, 3);
    S4 = __vspltw(g_XMSinCoefficients1, 0);
    S5 = __vspltw(g_XMSinCoefficients1, 1);
    S6 = __vspltw(g_XMSinCoefficients1, 2);
    S7 = __vspltw(g_XMSinCoefficients1, 3);
    S8 = __vspltw(g_XMSinCoefficients2, 0);
    S9 = __vspltw(g_XMSinCoefficients2, 1);
    S10 = __vspltw(g_XMSinCoefficients2, 2);
    S11 = __vspltw(g_XMSinCoefficients2, 3);
    V3 = __vmulfp(V2, Result);
    V5 = __vmulfp(V3, V2);
    Result = __vmaddfp(S1, V3, Result);
    V7 = __vmulfp(V5, V2);
    Result = __vmaddfp(S2, V5, Result);
    V9 = __vmulfp(V7, V2);
    Result = __vmaddfp(S3, V7, Result);
    V11 = __vmulfp(V9, V2);
    Result = __vmaddfp(S4, V9, Result);
    V13 = __vmulfp(V11, V2);
    Result = __vmaddfp(S5, V11, Result);
    V15 = __vmulfp(V13, V2);
    Result = __vmaddfp(S6, V13, Result);
    V17 = __vmulfp(V15, V2);
    Result = __vmaddfp(S7, V15, Result);
    V19 = __vmulfp(V17, V2);
    Result = __vmaddfp(S8, V17, Result);
    V21 = __vmulfp(V19, V2);
    Result = __vmaddfp(S9, V19, Result);
    V23 = __vmulfp(V21, V2);
    Result = __vmaddfp(S10, V21, Result);
    Result = __vmaddfp(S11, V23, Result);

    return Result;
}

XMINLINE XMVECTOR XMVectorCos(XMVECTOR V)
{
    XMVECTOR VN, V1, V2, V4, V6, V8, V10, V12, V14, V16, V18, V20, V22;
    XMVECTOR C1, C2, C3, C4, C5, C6, C7, C8, C9, C10, C11;
    XMVECTOR ReciprocalTwoPi, TwoPi;
    XMVECTOR Result;

    XMDUMMY_INITIALIZE_VECTOR(Result);

    ReciprocalTwoPi = __vspltw(g_XMPiConstants0, 3);
    VN = __vmulfp(V, ReciprocalTwoPi);
    TwoPi = __vspltw(g_XMPiConstants0, 1);
    V1 = V;
    VN = __vrfin(VN);
    V1 = __vnmsubfp(TwoPi, VN, V1);

    V2 = __vmulfp(V1, V1);
    Result = __vupkd3d(Result, VPACK_NORMSHORT2);
    C1 = __vspltw(g_XMCosCoefficients0, 1);
    C2 = __vspltw(g_XMCosCoefficients0, 2);
    C3 = __vspltw(g_XMCosCoefficients0, 3);
    C4 = __vspltw(g_XMCosCoefficients1, 0);
    C5 = __vspltw(g_XMCosCoefficients1, 1);
    Result = __vspltw(Result, 3);
    V4 = __vmulfp(V2, V2);
    Result = __vmaddfp(C1, V2, Result);
    C6 = __vspltw(g_XMCosCoefficients1, 2);
    C7 = __vspltw(g_XMCosCoefficients1, 3);
    C8 = __vspltw(g_XMCosCoefficients2, 0);
    C9 = __vspltw(g_XMCosCoefficients2, 1);
    C10 = __vspltw(g_XMCosCoefficients2, 2);
    C11 = __vspltw(g_XMCosCoefficients2, 3);
    V6 = __vmulfp(V4, V2);
    Result = __vmaddfp(C2, V4, Result);
    V8 = __vmulfp(V4, V4);
    Result = __vmaddfp(C3, V6, Result);
    V10 = __vmulfp(V6, V4);
    Result = __vmaddfp(C4, V8, Result);
    V12 = __vmulfp(V6, V6);
    Result = __vmaddfp(C5, V10, Result);
    V14 = __vmulfp(V8, V6);
    Result = __vmaddfp(C6, V12, Result);
    V16 = __vmulfp(V8, V8);
    Result = __vmaddfp(C7, V14, Result);
    V18 = __vmulfp(V10, V8);
    Result = __vmaddfp(C8, V16, Result);
    V20 = __vmulfp(V10, V10);
    Result = __vmaddfp(C9, V18, Result);
    V22 = __vmulfp(V12, V10);
    Result = __vmaddfp(C10, V20, Result);
    Result = __vmaddfp(C11, V22, Result);

    return Result;
}

XMINLINE void XMVectorSinCos(XMVECTOR *pSin, XMVECTOR *pCos, XMVECTOR V)
{
    XMVECTOR VN, V1, V2, V3, V4, V5, V6, V7, V8, V9, V10, V11, V12, V13;
    XMVECTOR V14, V15, V16, V17, V18, V19, V20, V21, V22, V23;
    XMVECTOR S1, S2, S3, S4, S5, S6, S7, S8, S9, S10, S11;
    XMVECTOR C1, C2, C3, C4, C5, C6, C7, C8, C9, C10, C11;
    XMVECTOR ReciprocalTwoPi, TwoPi;
    XMVECTOR Sin, Cos;

    XMASSERT(pSin);
    XMASSERT(pCos);
    XMDUMMY_INITIALIZE_VECTOR(Cos);

    ReciprocalTwoPi = __vspltw(g_XMPiConstants0, 3);
    VN = __vmulfp(V, ReciprocalTwoPi);
    TwoPi = __vspltw(g_XMPiConstants0, 1);
    V1 = V;
    VN = __vrfin(VN);
    V1 = __vnmsubfp(TwoPi, VN, V1);
    Cos = __vupkd3d(Cos, VPACK_NORMSHORT2);
    V2 = __vmulfp(V1, V1);
    Cos = __vspltw(Cos, 3);
    C1 = __vspltw(g_XMCosCoefficients0, 1);
    S1 = __vspltw(g_XMSinCoefficients0, 1);
    C2 = __vspltw(g_XMCosCoefficients0, 2);
    S2 = __vspltw(g_XMSinCoefficients0, 2);
    C3 = __vspltw(g_XMCosCoefficients0, 3);
    S3 = __vspltw(g_XMSinCoefficients0, 3);
    C4 = __vspltw(g_XMCosCoefficients1, 0);
    S4 = __vspltw(g_XMSinCoefficients1, 0);
    V3 = __vmulfp(V2, V1);
    V4 = __vmulfp(V2, V2);
    Cos = __vmaddfp(C1, V2, Cos);
    C5 = __vspltw(g_XMCosCoefficients1, 1);
    S5 = __vspltw(g_XMSinCoefficients1, 1);
    C6 = __vspltw(g_XMCosCoefficients1, 2);
    S6 = __vspltw(g_XMSinCoefficients1, 2);
    C7 = __vspltw(g_XMCosCoefficients1, 3);
    S7 = __vspltw(g_XMSinCoefficients1, 3);
    C8 = __vspltw(g_XMCosCoefficients2, 0);
    S8 = __vspltw(g_XMSinCoefficients2, 0);
    V5 = __vmulfp(V3, V2);
    Sin = __vmaddfp(S1, V3, V1);
    V6 = __vmulfp(V3, V3);
    V7 = __vmulfp(V4, V3);
    Cos = __vmaddfp(C2, V4, Cos);
    C9 = __vspltw(g_XMCosCoefficients2, 1);
    S9 = __vspltw(g_XMSinCoefficients2, 1);
    C10 = __vspltw(g_XMCosCoefficients2, 2);
    S10 = __vspltw(g_XMSinCoefficients2, 2);
    C11 = __vspltw(g_XMCosCoefficients2, 3);
    S11 = __vspltw(g_XMSinCoefficients2, 3);
    Sin = __vmaddfp(S2, V5, Sin);
    V8 = __vmulfp(V4, V4);
    V9 = __vmulfp(V5, V4);
    Cos = __vmaddfp(C3, V6, Cos);
    Sin = __vmaddfp(S3, V7, Sin);
    V10 = __vmulfp(V5, V5);
    V11 = __vmulfp(V6, V5);
    Cos = __vmaddfp(C4, V8, Cos);
    Sin = __vmaddfp(S4, V9, Sin);
    V12 = __vmulfp(V6, V6);
    V13 = __vmulfp(V7, V6);
    Cos = __vmaddfp(C5, V10, Cos);
    Sin = __vmaddfp(S5, V11, Sin);
    V14 = __vmulfp(V7, V7);
    V15 = __vmulfp(V8, V7);
    Cos = __vmaddfp(C6, V12, Cos);
    Sin = __vmaddfp(S6, V13, Sin);
    V16 = __vmulfp(V8, V8);
    V17 = __vmulfp(V9, V8);
    Cos = __vmaddfp(C7, V14, Cos);
    Sin = __vmaddfp(S7, V15, Sin);
    V18 = __vmulfp(V9, V9);
    V19 = __vmulfp(V10, V9);
    Cos = __vmaddfp(C8, V16, Cos);
    Sin = __vmaddfp(S8, V17, Sin);
    V20 = __vmulfp(V10, V10);
    V21 = __vmulfp(V11, V10);
    Cos = __vmaddfp(C9, V18, Cos);
    Sin = __vmaddfp(S9, V19, Sin);
    V22 = __vmulfp(V11, V11);
    V23 = __vmulfp(V12, V11);
    Cos = __vmaddfp(C10, V20, Cos);
    Sin = __vmaddfp(S10, V21, Sin);
    Cos = __vmaddfp(C11, V22, Cos);
    Sin = __vmaddfp(S11, V23, Sin);

    *pCos = Cos;
    *pSin = Sin;
}

XMINLINE XMVECTOR XMVectorTan(XMVECTOR V)
{
    XMVECTOR VA, VB, VC, VC2;
    XMVECTOR T0, T1, T2, T3, T5, T6;
    XMVECTOR C0, C1, TwoDivPi, Epsilon;
    XMVECTOR N, D, NS, DS;
    XMVECTOR R0, R1;
    XMVECTOR Select;
    XMVECTOR Reciprocal0, Reciprocal1, Rcp0, Rcp1, Scale0, Scale1;
    XMVECTOR Mask;
    XMVECTOR SignMask;
    XMVECTOR One;
    XMVECTOR Zero;
    XMVECTOR Result;
    static const XMVECTOR TanCoefficients0 = {1.0f, -4.667168334e-1f, 2.566383229e-2f, -3.118153191e-4f};
    static const XMVECTOR TanCoefficients1 = {4.981943399e-7f, -1.333835001e-1f, 3.424887824e-3f, -1.786170734e-5f};
    static const XMVECTOR TanConstants = {1.570796371f, 6.077100628e-11f, 0.000244140625f, 2.0f / XM_PI};

    TwoDivPi = __vspltw(TanConstants, 3);
    SignMask = __vspltisw(-1);
    C0 = __vspltw(TanConstants, 0);
    C1 = __vspltw(TanConstants, 1);
    VA = __vmulfp(V, TwoDivPi);
    SignMask = __vslw(SignMask, SignMask);
    VC = V;
    VA = __vrfin(VA);
    VC = __vnmsubfp(VA, C0, VC);
    VB = __vandc(VA, SignMask);
    VC = __vnmsubfp(VA, C1, VC);
    VB = __vctsxs(VB, 0);
    Mask = __vspltisw(1);
    Zero = __vspltisw(0);
    VC2 = __vmulfp(VC, VC);
    N = __vspltw(TanCoefficients1, 3);
    T6 = __vspltw(TanCoefficients1, 2);
    D = __vspltw(TanCoefficients1, 0);
    T3 = __vspltw(TanCoefficients0, 3);
    T5 = __vspltw(TanCoefficients1, 1);
    T2 = __vspltw(TanCoefficients0, 2);
    T1 = __vspltw(TanCoefficients0, 1);
    T0 = __vspltw(TanCoefficients0, 0);
    Select = __vand(VB, Mask);
    Select = __vcmpequw(Select, Zero); // VBIsEven
    N = __vmaddcfp(VC2, N, T6);
    D = __vmaddcfp(VC2, D, T3);
    N = __vmaddcfp(VC2, N, T5);
    D = __vmaddcfp(VC2, D, T2);
    N = __vmulfp(VC2, N);
    D = __vmaddcfp(VC2, D, T1);
    Epsilon = __vspltw(TanConstants, 2);
    N = __vmaddcfp(VC, N, VC);
    One = __vcfsx(Mask, 0);
    D = __vmaddcfp(VC2, D, T0);
    NS = __vcmpbfp(VC, Epsilon); // VCNearZero
    DS = __vcmpbfp(VC, Epsilon); // VCNearZero
    NS = __vsel(N, VC, NS);
    DS = __vsel(D, One, DS);
    R0 = __vxor(NS, SignMask);
    Reciprocal0 = __vrefp(DS);
    Rcp0 = One;
    Reciprocal1 = __vrefp(R0);
    Rcp1 = One;
    Rcp0 = __vnmsubfp(DS, Reciprocal0, Rcp0);
    Rcp1 = __vnmsubfp(R0, Reciprocal1, Rcp1);
    Rcp0 = __vmaddcfp(Reciprocal0, Rcp0, Reciprocal0);
    Scale0 = One;
    Rcp1 = __vmaddcfp(Reciprocal1, Rcp1, Reciprocal1);
    Scale1 = One;
    Scale0 = __vnmsubfp(DS, Rcp0, Scale0);
    Scale1 = __vnmsubfp(R0, Rcp1, Scale1);
    R1 = __vcmpeqfp(Rcp0, Rcp0);
    R0 = __vcmpeqfp(Rcp1, Rcp1);
    Rcp0 = __vmaddfp(Rcp0, Scale0, Rcp0);
    Rcp1 = __vmaddfp(Rcp1, Scale1, Rcp1);
    R1 = __vsel(Reciprocal0, Rcp0, R1);
    R0 = __vsel(Reciprocal1, Rcp1, R0);
    R1 = __vmulfp(NS, R1);
    R0 = __vmulfp(DS, R0);
    Result = __vcmpeqfp(V, Zero); // VIsZero
    Select = __vsel(R0, R1, Select);
    Result = __vsel(Select, Zero, Result);
    return Result;
}

XMINLINE XMVECTOR XMVectorASin(XMVECTOR V)
{
    XMVECTOR V2, V3, AbsV;
    XMVECTOR C0, C1, C2, C3, C4, C5, C6, C7, C8, C9, C10, C11;
    XMVECTOR R0, R1, R2;
    XMVECTOR OneMinusAbsV, HalfOneMinusAbsV;
    XMVECTOR Rsq, Scale, H;
    XMVECTOR SignMask;
    static const XMVECTOR OnePlusEpsilon = {1.00000011921f, 1.00000011921f, 1.00000011921f, 1.00000011921f};

    SignMask = __vspltisw(-1);
    SignMask = __vslw(SignMask, SignMask);
    V2 = __vmulfp(V, V);
    AbsV = __vandc(V, SignMask);
    C3 = __vspltw(g_XMASinCoefficients0, 3);
    C7 = __vspltw(g_XMASinCoefficients1, 3);
    C1 = __vspltw(g_XMASinCoefficients0, 1);
    C5 = __vspltw(g_XMASinCoefficients1, 1);
    C2 = __vspltw(g_XMASinCoefficients0, 2);
    C6 = __vspltw(g_XMASinCoefficients1, 2);
    C0 = __vspltw(g_XMASinCoefficients0, 0);
    C4 = __vspltw(g_XMASinCoefficients1, 0);
    OneMinusAbsV = __vsubfp(OnePlusEpsilon, AbsV);
    H = __vspltisw(1);
    C7 = __vmaddfp(C3, AbsV, C7);
    C5 = __vmaddfp(C1, AbsV, C5);
    C6 = __vmaddfp(C2, AbsV, C6);
    C4 = __vmaddfp(C0, AbsV, C4);
    V3 = __vmulfp(V2, AbsV);
    H = __vcfsx(H, 1);
    C11 = __vspltw(g_XMASinCoefficients2, 3);
    C9 = __vspltw(g_XMASinCoefficients2, 1);
    C10 = __vspltw(g_XMASinCoefficients2, 2);
    C8 = __vspltw(g_XMASinCoefficients2, 0);
    Rsq = __vrsqrtefp(OneMinusAbsV);
    HalfOneMinusAbsV = __vmulfp(OneMinusAbsV, H);
    R2 = V;
    C11 = __vmaddfp(C7, AbsV, C11);
    C9 = __vmaddfp(C5, AbsV, C9);
    C10 = __vmaddfp(C6, AbsV, C10);
    C8 = __vmaddfp(C4, AbsV, C8);
    Scale = __vmulfp(Rsq, Rsq);
    R2 = __vnmsubfp(AbsV, R2, R2);
    C11 = __vmaddfp(C10, V3, C11);
    C9 = __vmaddfp(C8, V3, C9);
    H = __vnmsubfp(HalfOneMinusAbsV, Scale, H);
    R0 = __vmulfp(V, C11);
    R1 = __vmulfp(R2, C9);
    Rsq = __vmaddfp(Rsq, H, Rsq);
    R0 = __vmaddfp(R1, Rsq, R0);
    return R0;
}

XMINLINE XMVECTOR XMVectorACos(XMVECTOR V)
{
    XMVECTOR V2, V3, AbsV;
    XMVECTOR C0, C1, C2, C3, C4, C5, C6, C7, C8, C9, C10, C11;
    XMVECTOR R0, R1, R2;
    XMVECTOR OneMinusAbsV, HalfOneMinusAbsV;
    XMVECTOR Rsq, Scale, H;
    XMVECTOR HalfPi;
    XMVECTOR SignMask;
    static const XMVECTOR OnePlusEpsilon = {1.00000011921f, 1.00000011921f, 1.00000011921f, 1.00000011921f};

    SignMask = __vspltisw(-1);
    SignMask = __vslw(SignMask, SignMask);
    V2 = __vmulfp(V, V);
    AbsV = __vandc(V, SignMask);
    C3 = __vspltw(g_XMASinCoefficients0, 3);
    C7 = __vspltw(g_XMASinCoefficients1, 3);
    C1 = __vspltw(g_XMASinCoefficients0, 1);
    C5 = __vspltw(g_XMASinCoefficients1, 1);
    C2 = __vspltw(g_XMASinCoefficients0, 2);
    C6 = __vspltw(g_XMASinCoefficients1, 2);
    C0 = __vspltw(g_XMASinCoefficients0, 0);
    C4 = __vspltw(g_XMASinCoefficients1, 0);
    OneMinusAbsV = __vsubfp(OnePlusEpsilon, AbsV);
    H = __vspltisw(1);
    C7 = __vmaddfp(C3, AbsV, C7);
    C5 = __vmaddfp(C1, AbsV, C5);
    C6 = __vmaddfp(C2, AbsV, C6);
    C4 = __vmaddfp(C0, AbsV, C4);
    V3 = __vmulfp(V2, AbsV);
    H = __vcfsx(H, 1);
    C11 = __vspltw(g_XMASinCoefficients2, 3);
    C9 = __vspltw(g_XMASinCoefficients2, 1);
    C10 = __vspltw(g_XMASinCoefficients2, 2);
    C8 = __vspltw(g_XMASinCoefficients2, 0);
    Rsq = __vrsqrtefp(OneMinusAbsV);
    HalfOneMinusAbsV = __vmulfp(OneMinusAbsV, H);
    R2 = V;
    C11 = __vmaddfp(C7, AbsV, C11);
    C9 = __vmaddfp(C5, AbsV, C9);
    C10 = __vmaddfp(C6, AbsV, C10);
    C8 = __vmaddfp(C4, AbsV, C8);
    HalfPi = __vspltw(g_XMPiConstants0, 0);
    Scale = __vmulfp(Rsq, Rsq);
    R2 = __vnmsubfp(AbsV, R2, R2);
    C11 = __vmaddfp(C10, V3, C11);
    C9 = __vmaddfp(C8, V3, C9);
    HalfPi = __vmulfp(HalfPi, H);
    H = __vnmsubfp(HalfOneMinusAbsV, Scale, H);
    R0 = __vmulfp(V, C11);
    R1 = __vmulfp(R2, C9);
    Rsq = __vmaddfp(Rsq, H, Rsq);
    R0 = __vmaddfp(R1, Rsq, R0);
    R0 = __vsubfp(HalfPi, R0);
    return R0;
}

XMINLINE XMVECTOR XMVectorATan(XMVECTOR V)
{
    XMVECTOR P[4];
    XMVECTOR Q[4];
    XMVECTOR N, D;
    XMVECTOR VF, G, ReciprocalF, AbsF, FA, FB;
    XMVECTOR Sqrt3, Sqrt3MinusOne, TwoMinusSqrt3;
    XMVECTOR HalfPi, OneThirdPi, OneSixthPi, Epsilon, MinV, MaxV;
    XMVECTOR SignMask;
    XMVECTOR OneW, One, Zero, NegativeOne;
    XMVECTOR Scale, RcpE, Rcp, Refine;
    XMVECTOR NegativeHalfPi;
    XMVECTOR Angle1, Angle2;
    XMVECTOR GT1, GT2, F_GT_One, AbsF_LT_Epsilon, V_LT_Zero, V_GT_MaxV, V_LT_MinV;
    XMVECTOR NegativeResult, Result;
    static const XMVECTOR ATanConstants0 = {-1.3688768894e+1f, -2.0505855195e+1f, -8.4946240351f, -8.3758299368e-1f};
    static const XMVECTOR ATanConstants1 = {4.1066306682e+1f, 8.6157349597e+1f, 5.9578436142e+1f, 1.5024001160e+1f};
    static const XMVECTOR ATanConstants2 = {1.732050808f, 7.320508076e-1f, 2.679491924e-1f, 0.000244140625f}; // <sqrt(3), sqrt(3) - 1, 2 - sqrt(3), Epsilon>
    static const XMVECTOR ATanConstants3 = {XM_PIDIV2, XM_PI / 3.0f, XM_PI / 6.0f, 8.507059173e+37f};       // <Pi / 2, Pi / 3, Pi / 6, MaxV>

    XMDUMMY_INITIALIZE_VECTOR(OneW);

    SignMask = __vspltisw(-1);
    SignMask = __vslw(SignMask, SignMask);
    Zero = __vspltisw(0);
    OneW = __vupkd3d(OneW, VPACK_NORMSHORT2);
    VF = __vandc(V, SignMask);
    HalfPi = __vspltw(ATanConstants3, 0);
    OneThirdPi = __vspltw(ATanConstants3, 1);
    OneSixthPi = __vspltw(ATanConstants3, 2);
    MaxV = __vspltw(ATanConstants3, 3);
    One = __vspltw(OneW, 3);
    ReciprocalF = __vrefp(VF);
    Angle1 = __vcmpgtfp(VF, One);
    Angle2 = __vcmpgtfp(VF, One);
    F_GT_One = __vcmpgtfp(VF, One);
    Sqrt3 = __vspltw(ATanConstants2, 0);
    Sqrt3MinusOne = __vspltw(ATanConstants2, 1);
    TwoMinusSqrt3 = __vspltw(ATanConstants2, 2);
    Epsilon = __vspltw(ATanConstants2, 3);
    V_LT_Zero = __vcmpgtfp(Zero, V);
    NegativeHalfPi = __vxor(HalfPi, SignMask);
    Scale = __vspltw(OneW, 3);
    Scale = __vnmsubfp(VF, ReciprocalF, Scale);
    Rcp = ReciprocalF;
    Angle1 = __vsel(Zero, HalfPi, Angle1);
    Angle2 = __vsel(OneSixthPi, OneThirdPi, Angle2);
    MinV = __vxor(MaxV, SignMask);
    Rcp = __vmaddfp(Rcp, Scale, Rcp);
    Scale = __vspltw(OneW, 3);
    Q[0] = __vspltw(ATanConstants1, 0);
    Q[1] = __vspltw(ATanConstants1, 1);
    Q[2] = __vspltw(ATanConstants1, 2);
    Q[3] = __vspltw(ATanConstants1, 3);
    Scale = __vnmsubfp(VF, Rcp, Scale);
    Refine = __vcmpeqfp(Rcp, Rcp);
    P[0] = __vspltw(ATanConstants0, 0);
    P[1] = __vspltw(ATanConstants0, 1);
    P[2] = __vspltw(ATanConstants0, 2);
    N = __vspltw(ATanConstants0, 3);
    V_GT_MaxV = __vcmpgtfp(V, MaxV);
    V_LT_MinV = __vcmpgtfp(MinV, V);
    Rcp = __vmaddfp(Rcp, Scale, Rcp);
    Refine = __vsel(ReciprocalF, Rcp, Refine);
    VF = __vsel(VF, Refine, F_GT_One);
    FB = __vaddfp(VF, Sqrt3);
    GT1 = __vcmpgtfp(VF, TwoMinusSqrt3); // F_GT_TwoMinusSqrt3
    GT2 = __vcmpgtfp(VF, TwoMinusSqrt3);
    Sqrt3MinusOne = __vmaddcfp(VF, Sqrt3MinusOne, VF);
    RcpE = __vrefp(FB);
    NegativeOne = __vspltisw(-1);
    NegativeOne = __vcfsx(NegativeOne, 0);
    FA = __vaddfp(Sqrt3MinusOne, NegativeOne);
    GT1 = __vsel(Angle1, Angle2, GT1);
    Scale = __vspltw(OneW, 3);
    Rcp = __vnmsubfp(FB, RcpE, Scale);
    Rcp = __vmaddcfp(RcpE, Rcp, RcpE);
    Scale = __vspltw(OneW, 3);
    Scale = __vnmsubfp(FB, Rcp, Scale);
    Refine = __vcmpeqfp(Rcp, Rcp);
    Rcp = __vmaddfp(Rcp, Scale, Rcp);
    Refine = __vsel(RcpE, Rcp, Refine);
    FA = __vmulfp(FA, Refine);
    GT2 = __vsel(VF, FA, GT2);
    AbsF = __vandc(GT2, SignMask);
    G = __vmulfp(GT2, GT2);
    AbsF_LT_Epsilon = __vcmpgtfp(Epsilon, AbsF);
    D = __vaddfp(G, Q[3]);
    N = __vmaddcfp(G, N, P[2]);
    D = __vmaddcfp(G, D, Q[2]);
    N = __vmaddcfp(G, N, P[1]);
    D = __vmaddcfp(G, D, Q[1]);
    N = __vmaddcfp(G, N, P[0]);
    D = __vmaddcfp(G, D, Q[0]);
    N = __vmulfp(N, G);
    RcpE = __vrefp(D);
    Scale = __vspltw(OneW, 3);
    Rcp = __vnmsubfp(D, RcpE, Scale);
    Rcp = __vmaddcfp(RcpE, Rcp, RcpE);
    Scale = __vspltw(OneW, 3);
    Scale = __vnmsubfp(D, Rcp, Scale);
    Refine = __vcmpeqfp(Rcp, Rcp);
    Rcp = __vmaddfp(Rcp, Scale, Rcp);
    Refine = __vsel(RcpE, Rcp, Refine);
    Result = __vmulfp(N, Refine);
    Result = __vmaddcfp(GT2, Result, GT2);
    AbsF_LT_Epsilon = __vsel(Result, GT2, AbsF_LT_Epsilon);
    NegativeResult = __vxor(AbsF_LT_Epsilon, SignMask);
    F_GT_One = __vsel(AbsF_LT_Epsilon, NegativeResult, F_GT_One);
    Result = __vaddfp(F_GT_One, GT1);
    NegativeResult = __vxor(Result, SignMask);
    V_LT_Zero = __vsel(Result, NegativeResult, V_LT_Zero);
    V_GT_MaxV = __vsel(V_LT_Zero, HalfPi, V_GT_MaxV);
    V_LT_MinV = __vsel(V_GT_MaxV, NegativeHalfPi, V_LT_MinV);
    return V_LT_MinV;
}

XMFINLINE XMVECTOR XMVectorPowEst(XMVECTOR V1, XMVECTOR V2)
{
    XMVECTOR AbsV1, PowEst;
    XMVECTOR V1IsNegative, V1IsZero, V1Sign, V2IsNegative, V1OrV2IsZero, V2Int, V2IsInt, ResultIsAlt, Alt, ResultAlt;
    XMVECTOR Shift, SignMask, Sign;
    XMVECTOR Zero, SignedZero, One, OneInt, QNaN;

    XMDUMMY_INITIALIZE_VECTOR(One);

    Shift = __vspltisw(-1); // Shift 31
    SignMask = __vslw(Shift, Shift);
    AbsV1 = __vandc(V1, SignMask);
    PowEst = __vlogefp(AbsV1);
    V2IsInt = __vrfiz(V2);
    OneInt = __vspltisw(1);
    Zero = __vspltisw(0);
    QNaN = __vspltisw(-9); // Shift 23
    V2Int = __vctsxs(V2, 0);
    PowEst = __vmulfp(PowEst, V2);
    Sign = __vand(V2Int, OneInt);
    V1Sign = __vand(V1, SignMask);
    QNaN = __vslw(Shift, QNaN);
    Sign = __vslw(Sign, Shift);
    V2IsNegative = __vcmpgtfp(Zero, V2);
    V1IsZero = __vcmpeqfp(V1, Zero);
    ResultAlt = __vcmpeqfp(V2, Zero); // V2IsZero
    QNaN = __vsrw(QNaN, OneInt);
    Sign = __vand(V1Sign, Sign);
    V1IsNegative = __vcmpgtfp(Zero, V1);
    PowEst = __vexptefp(PowEst);
    SignedZero = __vor(Zero, Sign);
    Alt = __vandc(V1IsZero, V2IsNegative);
    One = __vupkd3d(One, VPACK_NORMSHORT2);
    V2IsInt = __vcmpeqfp(V2, V2IsInt);
    V1OrV2IsZero = __vor(V1IsZero, ResultAlt);
    Alt = __vsel(QNaN, SignedZero, Alt);
    One = __vspltw(One, 3);
    ResultIsAlt = __vandc(V1IsNegative, V2IsInt);
    ResultAlt = __vsel(Alt, One, ResultAlt);
    ResultIsAlt = __vor(ResultIsAlt, V1OrV2IsZero);
    PowEst = __vor(PowEst, Sign);
    ResultIsAlt = __vsel(PowEst, ResultAlt, ResultIsAlt);
    return ResultIsAlt;
}

// ---- scalar ------------------------------------------------------------------------------------

XMFINLINE float XMScalarModAngle(float Angle)
{
    // -XM_PI <= result < XM_PI: Angle - 2Pi * truncate((Angle + Offset) / 2Pi),
    // Offset = Angle < 0.0 ? -Pi : Pi
    union { float f; unsigned int u; } Pi, A, Offset;
    Pi.f = XM_PI;
    A.f = Angle;
    Offset.u = Pi.u | (A.u & 0x80000000u);
    return Angle - XM_2PI * (float)(int)((Angle + Offset.f) / XM_2PI);
}

XMINLINE void XMScalarSinCos(float *pSin, float *pCos, float Value)
{
    XMVECTOR V0123, V0246, V1357, V8101214, V9111315, V16182022, V17192123;
    XMVECTOR V1, V2, V6, V8;
    XMVECTOR S0, S1, S2, C0, C1, C2;

    XMASSERT(pSin);
    XMASSERT(pCos);

    V0123.v[0] = 1.0f;
    V0123.v[1] = XMScalarModAngle(Value);
    V0123.v[2] = V0123.v[1] * V0123.v[1];
    V0123.v[3] = V0123.v[2] * V0123.v[1];

    V1 = __vspltw(V0123, 1);
    V2 = __vspltw(V0123, 2);
    V0246 = __vmulfp(V0123, V0123);
    V1357 = __vmulfp(V0246, V1);
    V6 = __vspltw(V0246, 3);
    V8 = __vmulfp(V6, V2);
    V8101214 = __vmulfp(V0246, V8);
    V9111315 = __vmulfp(V1357, V8);
    V16182022 = __vmulfp(V8101214, V8);
    V17192123 = __vmulfp(V9111315, V8);

    C0 = __vmsum4fp(V0246, g_XMCosCoefficients0);
    S0 = __vmsum4fp(V1357, g_XMSinCoefficients0);
    C1 = __vmsum4fp(V8101214, g_XMCosCoefficients1);
    S1 = __vmsum4fp(V9111315, g_XMSinCoefficients1);
    C2 = __vmsum4fp(V16182022, g_XMCosCoefficients2);
    S2 = __vmsum4fp(V17192123, g_XMSinCoefficients2);

    *pCos = C0.v[0] + C1.v[0] + C2.v[0];
    *pSin = S0.v[0] + S1.v[0] + S2.v[0];
}

// ---- 2D / 3D / 4D vector -----------------------------------------------------------------------

XMFINLINE unsigned int XMVector2InBoundsR(XMVECTOR V, XMVECTOR Bounds)
{
    XMVECTOR C1, C2;
    unsigned int CR;
    XMDUMMY_INITIALIZE_UINT(CR);
    C1 = __vpermwi(V, 0x11);
    C2 = __vpermwi(Bounds, 0x11);
    __vcmpbfpR(C1, C2, &CR);
    return CR;
}

XMFINLINE int XMVector2InBounds(XMVECTOR V, XMVECTOR Bounds)
{
    return XMComparisonAllInBounds(XMVector2InBoundsR(V, Bounds));
}

XMFINLINE XMVECTOR XMVector2Length(XMVECTOR V)
{
    // Returns a QNaN on infinite vectors.
    XMVECTOR D, Rsq, Rcp, RT, Result, Zero, Length, H;
    Zero = __vspltisw(0);
    D = __vsldoi(Zero, V, 2 << 2);
    H = __vspltisw(1);
    D = __vmsum4fp(D, D);
    H = __vcfsx(H, 1);
    Rsq = __vrsqrtefp(D);
    RT = __vmulfp(D, H);
    Rcp = __vmulfp(Rsq, Rsq);
    H = __vnmsubfp(RT, Rcp, H);
    Rsq = __vmaddfp(Rsq, H, Rsq);
    Result = __vcmpeqfp(D, Zero);
    Length = __vmulfp(D, Rsq);
    Result = __vsel(Length, D, Result);
    return Result;
}

XMFINLINE unsigned int XMVector3EqualR(XMVECTOR V1, XMVECTOR V2)
{
    XMVECTOR C1, C2;
    unsigned int CR;
    XMDUMMY_INITIALIZE_UINT(CR);
    C1 = __vpermwi(V1, 0x18);
    C2 = __vpermwi(V2, 0x18);
    __vcmpeqfpR(C1, C2, &CR);
    return CR;
}

XMFINLINE int XMVector3Equal(XMVECTOR V1, XMVECTOR V2)
{
    return XMComparisonAllTrue(XMVector3EqualR(V1, V2));
}

XMFINLINE int XMVector3IsInfinite(XMVECTOR V)
{
    XMVECTOR OneInt, TrueInt, XYZX, VShifted, InfinityShifted, Shift;
    unsigned int CR;
    XMDUMMY_INITIALIZE_UINT(CR);
    XYZX = __vpermwi(V, 0x18);
    OneInt = __vspltisw(1);
    TrueInt = __vspltisw(-1);
    Shift = __vspltisw(-8); // Shift 24
    VShifted = __vslw(XYZX, OneInt);
    InfinityShifted = __vslw(TrueInt, Shift);
    __vcmpequwR(VShifted, InfinityShifted, &CR);
    return XMComparisonAnyTrue(CR);
}

XMFINLINE XMVECTOR XMVector3Dot(XMVECTOR V1, XMVECTOR V2)
{
    return __vmsum3fp(V1, V2);
}

XMFINLINE XMVECTOR XMVector3Cross(XMVECTOR V1, XMVECTOR V2)
{
    XMVECTOR CrossV1, CrossV2, CrossR;
    CrossV1 = __vpermwi(V1, 0x63);
    CrossV2 = __vpermwi(V2, 0x87);
    CrossR = __vmulfp(CrossV1, CrossV2);
    CrossV1 = __vpermwi(V1, 0x87);
    CrossV2 = __vpermwi(V2, 0x63);
    CrossR = __vnmsubfp(CrossV1, CrossV2, CrossR);
    return CrossR;
}

XMFINLINE XMVECTOR XMVector3Length(XMVECTOR V)
{
    // Returns a QNaN on infinite vectors.
    XMVECTOR D, Rsq, Rcp, RT, Result, Zero, Length, H;
    H = __vspltisw(1);
    D = __vmsum3fp(V, V);
    H = __vcfsx(H, 1);
    Rsq = __vrsqrtefp(D);
    RT = __vmulfp(D, H);
    Rcp = __vmulfp(Rsq, Rsq);
    Zero = __vspltisw(0);
    H = __vnmsubfp(RT, Rcp, H);
    Rsq = __vmaddfp(Rsq, H, Rsq);
    Result = __vcmpeqfp(D, Zero);
    Length = __vmulfp(D, Rsq);
    Result = __vsel(Length, D, Result);
    return Result;
}

XMFINLINE XMVECTOR XMVector3Normalize(XMVECTOR V)
{
    // Returns a QNaN on infinite vectors.
    XMVECTOR D, RcpLength, OneHalfLengthSq, Scale, Result, Zero, H, N;
    H = __vspltisw(1);
    D = __vmsum3fp(V, V);
    H = __vcfsx(H, 1);
    Zero = __vspltisw(0);
    RcpLength = __vrsqrtefp(D);
    OneHalfLengthSq = __vmulfp(D, H);
    Result = __vcmpeqfp(D, Zero);
    Scale = __vmulfp(RcpLength, RcpLength);
    H = __vnmsubfp(OneHalfLengthSq, Scale, H);
    H = __vmaddcfp(RcpLength, H, RcpLength);
    N = __vmulfp(V, H);
    Result = __vsel(N, D, Result);
    return Result;
}

XMFINLINE XMVECTOR XMVector3NormalizeEst(XMVECTOR V)
{
    // Faster, but returns a QNaN on zero and infinite vectors.
    XMVECTOR D = __vmsum3fp(V, V);
    XMVECTOR Rsq = __vrsqrtefp(D);
    return __vmulfp(V, Rsq);
}

XMFINLINE XMVECTOR XMVector3Transform(XMVECTOR V, CXMMATRIX M)
{
    XMVECTOR X, Y, Result;
    Result = __vspltw(V, 2);
    Y = __vspltw(V, 1);
    X = __vspltw(V, 0);
    Result = __vmaddcfp(M.r[2], Result, M.r[3]);
    Result = __vmaddfp(Y, M.r[1], Result);
    Result = __vmaddfp(X, M.r[0], Result);
    return Result;
}

XMFINLINE XMVECTOR XMVector3TransformCoord(XMVECTOR V, CXMMATRIX M)
{
    XMVECTOR X, Y, InverseW, Reciprocal, S0, S1, Result;
    XMDUMMY_INITIALIZE_VECTOR(S1);
    Result = __vspltw(V, 2);
    Y = __vspltw(V, 1);
    X = __vspltw(V, 0);
    Result = __vmaddcfp(M.r[2], Result, M.r[3]);
    Result = __vmaddfp(Y, M.r[1], Result);
    Result = __vmaddfp(X, M.r[0], Result);
    InverseW = __vspltw(Result, 3);
    Reciprocal = __vrefp(InverseW);
    S1 = __vupkd3d(S1, VPACK_NORMSHORT2);
    S0 = __vspltw(S1, 3);
    S0 = __vnmsubfp(InverseW, Reciprocal, S0);
    S0 = __vmaddcfp(Reciprocal, S0, Reciprocal);
    S1 = __vspltw(S1, 3);
    S1 = __vnmsubfp(InverseW, S0, S1);
    InverseW = __vcmpeqfp(S0, S0);
    S0 = __vmaddfp(S0, S1, S0);
    InverseW = __vsel(Reciprocal, S0, InverseW);
    Result = __vmulfp(Result, InverseW);
    return Result;
}

XMFINLINE unsigned int XMVector4InBoundsR(XMVECTOR V, XMVECTOR Bounds)
{
    unsigned int CR;
    XMDUMMY_INITIALIZE_UINT(CR);
    __vcmpbfpR(V, Bounds, &CR);
    return CR;
}

XMFINLINE int XMVector4InBounds(XMVECTOR V, XMVECTOR Bounds)
{
    return XMComparisonAllInBounds(XMVector4InBoundsR(V, Bounds));
}

XMFINLINE XMVECTOR XMVector4Dot(XMVECTOR V1, XMVECTOR V2)
{
    return __vmsum4fp(V1, V2);
}

XMFINLINE XMVECTOR XMVector4Transform(XMVECTOR V, CXMMATRIX M)
{
    XMMATRIX P, MT;
    XMVECTOR R0, R1, R2, R3, R0R2, R1R3;
    P.r[0] = __vmrghw(M.r[0], M.r[2]);
    P.r[1] = __vmrghw(M.r[1], M.r[3]);
    P.r[2] = __vmrglw(M.r[0], M.r[2]);
    P.r[3] = __vmrglw(M.r[1], M.r[3]);
    MT.r[0] = __vmrghw(P.r[0], P.r[1]);
    MT.r[1] = __vmrglw(P.r[0], P.r[1]);
    MT.r[2] = __vmrghw(P.r[2], P.r[3]);
    MT.r[3] = __vmrglw(P.r[2], P.r[3]);
    R0 = __vmsum4fp(V, MT.r[0]);
    R1 = __vmsum4fp(V, MT.r[1]);
    R2 = __vmsum4fp(V, MT.r[2]);
    R3 = __vmsum4fp(V, MT.r[3]);
    R0R2 = __vmrghw(R0, R2);
    R1R3 = __vmrghw(R1, R3);
    return __vmrghw(R0R2, R1R3);
}

// ---- stores ------------------------------------------------------------------------------------

XMFINLINE void XMStoreVector3(void *pDestination, XMVECTOR V)
{
    XMVECTOR X, Y, Z;
    XMASSERT(pDestination);
    XMASSERT(((size_t)pDestination & 3) == 0);
    X = __vspltw(V, 0);
    Y = __vspltw(V, 1);
    Z = __vspltw(V, 2);
    __stvewx(X, pDestination, 0);
    __stvewx(Y, pDestination, 4);
    __stvewx(Z, pDestination, 8);
}

// ---- matrix ------------------------------------------------------------------------------------

XMFINLINE XMMATRIX XMMatrixIdentity()
{
    XMVECTOR ZO;
    XMMATRIX M;
    XMDUMMY_INITIALIZE_VECTOR(ZO);
    ZO = __vupkd3d(ZO, VPACK_NORMSHORT2);
    M.r[0] = __vpermwi(ZO, 0xEA);
    M.r[1] = __vpermwi(ZO, 0xBA);
    M.r[2] = __vpermwi(ZO, 0xAE);
    M.r[3] = __vpermwi(ZO, 0xAB);
    return M;
}

XMFINLINE XMMATRIX XMMatrixTranspose(CXMMATRIX M)
{
    XMMATRIX P, MT;
    P.r[0] = __vmrghw(M.r[0], M.r[2]);
    P.r[1] = __vmrghw(M.r[1], M.r[3]);
    P.r[2] = __vmrglw(M.r[0], M.r[2]);
    P.r[3] = __vmrglw(M.r[1], M.r[3]);
    MT.r[0] = __vmrghw(P.r[0], P.r[1]);
    MT.r[1] = __vmrglw(P.r[0], P.r[1]);
    MT.r[2] = __vmrghw(P.r[2], P.r[3]);
    MT.r[3] = __vmrglw(P.r[2], P.r[3]);
    return MT;
}

XMFINLINE XMMATRIX XMMatrixMultiply(CXMMATRIX M1, CXMMATRIX M2)
{
    XMVECTOR M00, M01, M02, M03, M10, M11, M12, M13, M20, M21, M22, M23, M30, M31, M32, M33;
    XMVECTOR M00M02, M01M03, M10M12, M11M13, M20M22, M21M23, M30M32, M31M33;
    XMMATRIX M2T, P;
    XMMATRIX Result;
    P.r[0] = __vmrghw(M2.r[0], M2.r[2]);
    P.r[1] = __vmrghw(M2.r[1], M2.r[3]);
    P.r[2] = __vmrglw(M2.r[0], M2.r[2]);
    P.r[3] = __vmrglw(M2.r[1], M2.r[3]);
    M2T.r[0] = __vmrghw(P.r[0], P.r[1]);
    M2T.r[2] = __vmrghw(P.r[2], P.r[3]);
    M2T.r[1] = __vmrglw(P.r[0], P.r[1]);
    M2T.r[3] = __vmrglw(P.r[2], P.r[3]);
    M00 = __vmsum4fp(M1.r[0], M2T.r[0]);
    M02 = __vmsum4fp(M1.r[0], M2T.r[2]);
    M01 = __vmsum4fp(M1.r[0], M2T.r[1]);
    M03 = __vmsum4fp(M1.r[0], M2T.r[3]);
    M10 = __vmsum4fp(M1.r[1], M2T.r[0]);
    M12 = __vmsum4fp(M1.r[1], M2T.r[2]);
    M11 = __vmsum4fp(M1.r[1], M2T.r[1]);
    M13 = __vmsum4fp(M1.r[1], M2T.r[3]);
    M20 = __vmsum4fp(M1.r[2], M2T.r[0]);
    M22 = __vmsum4fp(M1.r[2], M2T.r[2]);
    M21 = __vmsum4fp(M1.r[2], M2T.r[1]);
    M23 = __vmsum4fp(M1.r[2], M2T.r[3]);
    M30 = __vmsum4fp(M1.r[3], M2T.r[0]);
    M32 = __vmsum4fp(M1.r[3], M2T.r[2]);
    M31 = __vmsum4fp(M1.r[3], M2T.r[1]);
    M33 = __vmsum4fp(M1.r[3], M2T.r[3]);
    M00M02 = __vmrghw(M00, M02);
    M01M03 = __vmrghw(M01, M03);
    M10M12 = __vmrghw(M10, M12);
    M11M13 = __vmrghw(M11, M13);
    M20M22 = __vmrghw(M20, M22);
    M21M23 = __vmrghw(M21, M23);
    M30M32 = __vmrghw(M30, M32);
    M31M33 = __vmrghw(M31, M33);
    Result.r[0] = __vmrghw(M00M02, M01M03);
    Result.r[1] = __vmrghw(M10M12, M11M13);
    Result.r[2] = __vmrghw(M20M22, M21M23);
    Result.r[3] = __vmrghw(M30M32, M31M33);
    return Result;
}

inline _XMMATRIX &_XMMATRIX::operator*=(const _XMMATRIX &M)
{
    *this = XMMatrixMultiply(*this, M);
    return *this;
}

inline _XMMATRIX _XMMATRIX::operator*(const _XMMATRIX &M) const
{
    return XMMatrixMultiply(*this, M);
}

XMINLINE XMMATRIX XMMatrixRotationX(float Angle)
{
    float SinAngle, CosAngle;
    XMVECTOR V, ZO;
    XMMATRIX M;
    XMDUMMY_INITIALIZE_VECTOR(ZO);
    XMScalarSinCos(&SinAngle, &CosAngle, Angle);
    ZO = __vupkd3d(ZO, VPACK_NORMSHORT2);
    V = XMVectorSet(SinAngle, -SinAngle, CosAngle, 0.0f);
    M.r[0] = __vpermwi(ZO, 0xEA);
    M.r[3] = __vpermwi(ZO, 0xAB);
    M.r[1] = __vpermwi(V, 0xE3);
    M.r[2] = __vpermwi(V, 0xDB);
    return M;
}

XMINLINE XMMATRIX XMMatrixRotationY(float Angle)
{
    float SinAngle, CosAngle;
    XMVECTOR V, ZO;
    XMMATRIX M;
    XMDUMMY_INITIALIZE_VECTOR(ZO);
    XMScalarSinCos(&SinAngle, &CosAngle, Angle);
    ZO = __vupkd3d(ZO, VPACK_NORMSHORT2);
    V = XMVectorSet(SinAngle, -SinAngle, CosAngle, 0.0f);
    M.r[1] = __vpermwi(ZO, 0xBA);
    M.r[3] = __vpermwi(ZO, 0xAB);
    M.r[0] = __vpermwi(V, 0xB7);
    M.r[2] = __vpermwi(V, 0x3B);
    return M;
}

XMINLINE XMMATRIX XMMatrixRotationZ(float Angle)
{
    float SinAngle, CosAngle;
    XMVECTOR V, ZO;
    XMMATRIX M;
    XMDUMMY_INITIALIZE_VECTOR(ZO);
    XMScalarSinCos(&SinAngle, &CosAngle, Angle);
    ZO = __vupkd3d(ZO, VPACK_NORMSHORT2);
    V = XMVectorSet(SinAngle, -SinAngle, CosAngle, 0.0f);
    M.r[2] = __vpermwi(ZO, 0xAE);
    M.r[3] = __vpermwi(ZO, 0xAB);
    M.r[0] = __vpermwi(V, 0x8F);
    M.r[1] = __vpermwi(V, 0x6F);
    return M;
}

namespace sk8_xboxmath_detail
{
    // The shared tail of XMMatrixRotationNormal / XMMatrixRotationAxis (identical in the XDK).
    XMFINLINE XMMATRIX RotationFromNormal(XMVECTOR NormalAxis, float Angle)
    {
        float SinAngle, CosAngle;
        XMVECTOR N0, N1, A, V0, R0, R1, R2, C0, C1, C2, ZO;
        XMMATRIX M;
        XMDUMMY_INITIALIZE_VECTOR(ZO);
        XMScalarSinCos(&SinAngle, &CosAngle, Angle);
        N0 = __vpermwi(NormalAxis, 0x63);
        N1 = __vpermwi(NormalAxis, 0x87);
        A.v[0] = SinAngle;
        A.v[1] = CosAngle;
        A.v[2] = 1.0f - CosAngle;
        A.v[3] = 0.0f;
        C2 = __vspltw(A, 2);
        C1 = __vspltw(A, 1);
        C0 = __vspltw(A, 0);
        R1 = __vspltw(A, 0);
        V0 = __vmulfp(C2, N0);
        R0 = __vmulfp(C2, NormalAxis);
        M.r[0] = __vspltisw(0);
        M.r[1] = __vspltisw(0);
        M.r[2] = __vspltisw(0);
        R2 = __vmulfp(V0, N1);
        R0 = __vmaddcfp(NormalAxis, R0, C1);
        R1 = __vmaddcfp(NormalAxis, R1, R2);
        R2 = __vnmsubfp(NormalAxis, C0, R2);
        M.r[0] = __vrlimi(M.r[0], R0, 0x8, 0);
        M.r[1] = __vrlimi(M.r[1], R2, 0x8, 2);
        M.r[2] = __vrlimi(M.r[2], R1, 0x8, 1);
        M.r[0] = __vrlimi(M.r[0], R1, 0x4, 1);
        M.r[1] = __vrlimi(M.r[1], R0, 0x4, 0);
        M.r[2] = __vrlimi(M.r[2], R2, 0x4, 3);
        ZO = __vupkd3d(ZO, VPACK_NORMSHORT2);
        M.r[0] = __vrlimi(M.r[0], R2, 0x2, 3); // <R0.x, R1.z, R2.y, 0>
        M.r[1] = __vrlimi(M.r[1], R1, 0x2, 2); // <R2.z, R0.y, R1.x, 0>
        M.r[2] = __vrlimi(M.r[2], R0, 0x2, 0); // <R1.y, R2.x, R0.z, 0>
        M.r[3] = __vpermwi(ZO, 0xAB);
        return M;
    }
}

XMINLINE XMMATRIX XMMatrixRotationNormal(XMVECTOR NormalAxis, float Angle)
{
    return sk8_xboxmath_detail::RotationFromNormal(NormalAxis, Angle);
}

XMINLINE XMMATRIX XMMatrixRotationAxis(XMVECTOR Axis, float Angle)
{
    XMVECTOR NormalAxis, D, RcpLength, OneHalfLengthSq, Scale, Zero, H, N;

    XMASSERT(!XMVector3Equal(Axis, XMVectorZero()));
    XMASSERT(!XMVector3IsInfinite(Axis));

    H = __vspltisw(1);
    D = __vmsum3fp(Axis, Axis);
    H = __vcfsx(H, 1);
    Zero = __vspltisw(0);
    RcpLength = __vrsqrtefp(D);
    OneHalfLengthSq = __vmulfp(D, H);
    NormalAxis = __vcmpeqfp(D, Zero);
    Scale = __vmulfp(RcpLength, RcpLength);
    H = __vnmsubfp(OneHalfLengthSq, Scale, H);
    H = __vmaddcfp(RcpLength, H, RcpLength);
    N = __vmulfp(Axis, H);
    NormalAxis = __vsel(N, D, NormalAxis);
    return sk8_xboxmath_detail::RotationFromNormal(NormalAxis, Angle);
}

// ---- XMVECTOR operators ------------------------------------------------------------------------

XMFINLINE XMVECTOR operator+(XMVECTOR V) { return V; }
XMFINLINE XMVECTOR operator-(XMVECTOR V) { return XMVectorNegate(V); }

XMFINLINE XMVECTOR &operator+=(XMVECTOR &V1, const XMVECTOR V2) { V1 = XMVectorAdd(V1, V2); return V1; }
XMFINLINE XMVECTOR &operator-=(XMVECTOR &V1, const XMVECTOR V2) { V1 = XMVectorSubtract(V1, V2); return V1; }
XMFINLINE XMVECTOR &operator*=(XMVECTOR &V1, const XMVECTOR V2) { V1 = XMVectorMultiply(V1, V2); return V1; }
XMFINLINE XMVECTOR &operator/=(XMVECTOR &V1, const XMVECTOR V2)
{
    XMVECTOR InvV = XMVectorReciprocal(V2);
    V1 = XMVectorMultiply(V1, InvV);
    return V1;
}
XMFINLINE XMVECTOR &operator*=(XMVECTOR &V, const float S) { V = XMVectorScale(V, S); return V; }
XMFINLINE XMVECTOR &operator/=(XMVECTOR &V, const float S) { V = XMVectorScale(V, 1.0f / S); return V; }

XMFINLINE XMVECTOR operator+(const XMVECTOR V1, const XMVECTOR V2) { return XMVectorAdd(V1, V2); }
XMFINLINE XMVECTOR operator-(const XMVECTOR V1, const XMVECTOR V2) { return XMVectorSubtract(V1, V2); }
XMFINLINE XMVECTOR operator*(const XMVECTOR V1, const XMVECTOR V2) { return XMVectorMultiply(V1, V2); }
XMFINLINE XMVECTOR operator/(const XMVECTOR V1, const XMVECTOR V2)
{
    XMVECTOR InvV = XMVectorReciprocal(V2);
    return XMVectorMultiply(V1, InvV);
}
XMFINLINE XMVECTOR operator*(const XMVECTOR V, float S) { return XMVectorScale(V, S); }
XMFINLINE XMVECTOR operator/(const XMVECTOR V, float S) { return XMVectorScale(V, 1.0f / S); }
XMFINLINE XMVECTOR operator*(float S, const XMVECTOR V) { return XMVectorScale(V, S); }

#endif // SK8_XDK_SHIM_XBOXMATH_H
