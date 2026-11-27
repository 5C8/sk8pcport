// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The vector intrinsic type and the low-level operations on it that the vpu math classes are
/// built on: arithmetic, splats, element stores, comparisons, the 4x4 determinant and inverse.
///
/// Each function is a thin wrapper around one of the RW_MATH_VPU_* macros of
/// detail/xbox2/vector_intrinsic_operation_macros.h. This tree has no rw/math/vpu/vector_intrinsic.h,
/// vector_axis.h or vector_intrinsic_operation.h, so what those declare (VectorIntrinsic,
/// VectorAxis, detail::VectorIntrinsicUnion and the constant tables of src/constants.cpp) is
/// declared here, ahead of its first use. The functions follow the order of the PDB line numbers;
/// those without an out-of-line copy in the binary (the gaps between the lines) follow the
/// reference. The alignment-check asserts of the reference are compiled out in this build.

#ifndef RW_MATH_VPU_DETAIL_VECTOR_INTRINSIC_OPERATION_INLINE_H
#define RW_MATH_VPU_DETAIL_VECTOR_INTRINSIC_OPERATION_INLINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>
#include "rw/math/fpu/constants.h"

/// RW_MATH_VPU_IMPLICIT_COPY: 1 on 32-bit Windows (PC port), where the vpu classes' copy
/// constructors are left implicit. They are memberwise copies of the vector registers, but a
/// user-written one makes the class (and every class derived from it or holding it, e.g.
/// renderengine::RGBA32 / xcore::tRGBA) non-trivial for calls: the 32-bit MSVC ABI then builds a
/// by-value argument in place in the outgoing argument area (inalloca), which is only 4-byte
/// aligned, and clang still stores the 16-byte member with aligned moves: a #GP crash depending
/// on the caller's stack offset (SplashMan::Render, QuadList(.., tRGBA)). clang::trivial_abi does
/// not propagate to derived classes under the MSVC ABI, so the declarations go. With the implicit
/// (trivial) copy the argument is an aligned copy in the caller's frame passed by address.
/// The console build and x64 keep the declared constructors.
#if defined(SK8_PC) && (defined(_M_IX86) || defined(__i386__))
#define RW_MATH_VPU_IMPLICIT_COPY 1
#else
#define RW_MATH_VPU_IMPLICIT_COPY 0
#endif
#include "rw/math/vpu/detail/xbox2/vector_intrinsic_operation_macros.h"

namespace rw {
namespace math {
namespace vpu {

/// The hardware vector: four floats in a VMX128 register.
typedef __vector4 VectorIntrinsic;

/// Vectors are passed by reference: passing them by value makes the compiler store them to memory.
typedef const VectorIntrinsic &VectorIntrinsicInParam;

/// Older names of VectorIntrinsic and VectorIntrinsicInParam.
typedef VectorIntrinsic        Vector4Intrinsic_32;
typedef VectorIntrinsicInParam Vector4Intrinsic_32_InParam;

/// An element of a vector.
enum VectorAxis
{
    VectorAxisX = 0,
    VectorAxisY = 1,
    VectorAxisZ = 2,
    VectorAxisW = 3
};

namespace detail {

/// A vector seen as its elements, to read one of them through memory.
union VectorIntrinsicUnion
{
    unsigned int    scalarUInt[4];
    int             scalarInt[4];
    float           scalarFloat[4];
    unsigned short  scalarUShort[8];
    short           scalarShort[8];
    unsigned char   scalarUChar[16];
    signed char     scalarChar[16];
    VectorIntrinsic vector;
};

// Constant vectors, defined in src/constants.cpp.
extern const VectorIntrinsic gQuatFromMat_xSigns;
extern const VectorIntrinsic gQuatFromMat_ySigns;
extern const VectorIntrinsic gQuatFromMat_zSigns;
extern const VectorIntrinsic gXYZMask;
extern const VectorIntrinsic gGatherMostSignificantBytesV3;
extern const VectorIntrinsic gGatherMostSignificantBytesV4;
extern const VectorIntrinsic gPI;
extern const VectorIntrinsic gSqrt2s;
extern const VectorIntrinsic gIVector;
extern const VectorIntrinsic gJVector;
extern const VectorIntrinsic gKVector;
extern const VectorIntrinsic gLVector;
extern const VectorIntrinsic g2PI;
extern const VectorIntrinsic g2PIReciprocal;

/// The permute controls of the swizzle-store macros, indexed by dest * 4 + src.
const size_t NUM_SWIZZLE_STORE_CONSTANTS = 16;  // (4 choices for dest) * (4 choices for src)
extern const VectorIntrinsic gSwizzleStoreConstants[NUM_SWIZZLE_STORE_CONSTANTS];

/// The masks for false (all bits clear) and true (all bits set).
extern const VectorIntrinsic gBooleanConstants[2];

} // namespace detail

/**
  \brief Multiply-add.
  \return a * b + c.
*/
// 0x83444950
inline VectorIntrinsic _asmMultAdd(VectorIntrinsicInParam a, VectorIntrinsicInParam b, VectorIntrinsicInParam c)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_MultAdd(ret, a, b, c);
    return ret;
}

/**
  \brief Multiplication.
  \return a * b.
*/
// 0x83444968
inline VectorIntrinsic _asmMult(VectorIntrinsicInParam a, VectorIntrinsicInParam b)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Mult(ret, a, b);
    return ret;
}

/**
  \brief Subtraction.
  \return a - b.
*/
// 0x83444978
inline VectorIntrinsic _asmSubtract(VectorIntrinsicInParam a, VectorIntrinsicInParam b)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Subtract(ret, a, b);
    return ret;
}

/**
  \brief The zero vector.
  \return (0, 0, 0, 0).
*/
inline VectorIntrinsic _asmGetZero()
{
    VectorIntrinsic ret;
    RW_MATH_VPU_GetZero(ret);
    return ret;
}

/**
  \brief The vector of ones.
  \return (1, 1, 1, 1).
*/
inline VectorIntrinsic _asmGetOne()
{
    VectorIntrinsic ret;
    RW_MATH_VPU_GetOne(ret);
    return ret;
}

/**
  \brief Splats an element chosen at compile time.
  \param v  The source vector.
  \return   v[INDEX] in every element.
*/
// 0x8345A190: _asmSplat<0> (0x8345A1A0 <1>, 0x8345A1B0 <2>, 0x8345A1C0 <3>)
template <VectorAxis INDEX>
inline VectorIntrinsic _asmSplat(VectorIntrinsicInParam v)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Splat_I(ret, v, INDEX);
    return ret;
}

/**
  \brief Splats an element chosen at run time.
  \param v      The source vector.
  \param index  The element.
  \return       v[index] in every element.
*/
inline VectorIntrinsic _asmSplat(VectorIntrinsicInParam v, VectorAxis index)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Splat(ret, v, index);
    return ret;
}

/**
  \brief The hardware estimate of 1 / sqrt(v).
*/
// 0x83444988
inline VectorIntrinsic _asmReciprocalSquareRootEstimate(VectorIntrinsicInParam v)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_ReciprocalSquareRootEstimate(ret, v);
    return ret;
}

/**
  \brief The hardware estimate of 1 / in.
*/
// 0x83444998
inline VectorIntrinsic _asmReciprocalEstimate(VectorIntrinsicInParam in)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_ReciprocalEstimate(ret, in);
    return ret;
}

/**
  \brief 1 / in: the hardware estimate refined by one Newton-Raphson step.
*/
inline VectorIntrinsic _asmReciprocalFast(VectorIntrinsicInParam in)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_ReciprocalFast(ret, in);
    return ret;
}

/**
  \brief 1 / v: the hardware estimate refined by two Newton-Raphson steps.
*/
// 0x8340C3D0
inline VectorIntrinsic _asmReciprocal(VectorIntrinsicInParam v)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Reciprocal(ret, v);
    return ret;
}

/**
  \brief The four-element dot product.
  \return v0 . v1 in every element.
*/
inline VectorIntrinsic _asmDot(VectorIntrinsicInParam v0,
                               VectorIntrinsicInParam v1)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_DotV4(ret, v0, v1);
    return ret;
}

/**
  \brief The dot product of x, y, z.
  \return v0.x * v1.x + v0.y * v1.y + v0.z * v1.z in every element.
*/
// 0x834449A8
inline VectorIntrinsic _asmDotV3(VectorIntrinsicInParam v0,
                                 VectorIntrinsicInParam v1)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_DotV3(ret, v0, v1);
    return ret;
}

/**
  \brief The dot product of x, y.
  \return v0.x * v1.x + v0.y * v1.y in every element.
*/
inline VectorIntrinsic _asmDotV2(VectorIntrinsicInParam v0,
                                 VectorIntrinsicInParam v1)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_DotV2(ret, v0, v1);
    return ret;
}

/**
  \brief A vector whose x is x[XAXIS] (the element splatted).
*/
template <VectorAxis XAXIS>
inline VectorIntrinsic _asmCreateVectorAxis(VectorIntrinsicInParam x)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_CreateVectorAxisA1_I(ret, x, XAXIS);
    return ret;
}

/// x already has its x element in place.
template <>
inline VectorIntrinsic _asmCreateVectorAxis<VectorAxisX>(VectorIntrinsicInParam x)
{
    return x;
}

/**
  \brief A vector of elements taken from two vectors.
  \return (x[XAXIS], y[YAXIS], x.x, x.x).
*/
// 0x827FD2F8: _asmCreateVectorAxis<0,2> (0x82965F18 <0,1>, 0x8296EB18 <1,0>)
template <VectorAxis XAXIS, VectorAxis YAXIS>
inline VectorIntrinsic _asmCreateVectorAxis(VectorIntrinsicInParam x,
                                            VectorIntrinsicInParam y)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_CreateVectorAxisA2_I(ret, x, XAXIS, y, YAXIS);
    return ret;
}

/**
  \brief A vector of elements taken from three vectors.
  \return (x[XAXIS], y[YAXIS], z[ZAXIS], x.x).
*/
// 0x82965F40: _asmCreateVectorAxis<0,1,2> (0x8296EB70 <0,1,1>, 0x83433690 <0,0,0>,
// 0x834336B8 <1,1,1>, 0x834336E0 <2,2,2>)
template <VectorAxis XAXIS, VectorAxis YAXIS, VectorAxis ZAXIS>
inline VectorIntrinsic _asmCreateVectorAxis(VectorIntrinsicInParam x,
                                            VectorIntrinsicInParam y,
                                            VectorIntrinsicInParam z)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_CreateVectorAxisA3_I(ret, x, XAXIS, y, YAXIS, z, ZAXIS);
    return ret;
}

/**
  \brief A vector of elements taken from four vectors.
  \return (x[XAXIS], y[YAXIS], z[ZAXIS], w[WAXIS]).
*/
// 0x82842878: _asmCreateVectorAxis<0,1,2,3> (0x83433658 <3,3,3,3>)
template <VectorAxis XAXIS, VectorAxis YAXIS, VectorAxis ZAXIS, VectorAxis WAXIS>
inline VectorIntrinsic _asmCreateVectorAxis(VectorIntrinsicInParam x,
                                            VectorIntrinsicInParam y,
                                            VectorIntrinsicInParam z,
                                            VectorIntrinsicInParam w)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_CreateVectorAxisA4_I(ret, x, XAXIS, y, YAXIS, z, ZAXIS, w, WAXIS);
    return ret;
}

//------------------------------------------------------------------------------------------------
// Axis extraction

/**
  \brief Divides by one element of a vector.
  \return v0 / v1[INDEX].
*/
template <VectorAxis INDEX>
inline VectorIntrinsic _asmDivideAxis(VectorIntrinsicInParam v0,
                                      VectorIntrinsicInParam v1)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_DivideAxisA1_I(ret, v0, v1, INDEX);
    return ret;
}

/**
  \brief Divides three vectors by one element of a fourth (one reciprocal for all three).
  \param o0, o1, o2  Receive i0, i1, i2 / scale[INDEX].
*/
template <VectorAxis INDEX>
inline void _asmDivideAxis(VectorIntrinsic &o0,
                           VectorIntrinsic &o1,
                           VectorIntrinsic &o2,
                           VectorIntrinsicInParam i0,
                           VectorIntrinsicInParam i1,
                           VectorIntrinsicInParam i2,
                           VectorIntrinsicInParam scale)
{
    RW_MATH_VPU_DivideAxisA3_I(o0, o1, o2, i0, i1, i2, scale, INDEX);
}

/**
  \brief Multiplies by one element of a vector.
  \return v0 * v1[INDEX].
*/
template <VectorAxis INDEX>
inline VectorIntrinsic _asmMultAxis(VectorIntrinsicInParam v0,
                                    VectorIntrinsicInParam v1)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_MultAxisA1_I(ret, v0, v1, INDEX);
    return ret;
}

/**
  \brief Exact equality of all four elements.
*/
// 0x827EEBF0
inline bool _asmIsEqualV4(VectorIntrinsicInParam v0, VectorIntrinsicInParam v1)
{
    bool ret;
    RW_MATH_VPU_IsEqualV4(ret, v0, v1);
    return ret;
}

/**
  \brief Exact equality of x, y, z (w is replaced by x before the four-element compare).
*/
// 0x827EEC10
inline bool _asmIsEqualV3(VectorIntrinsicInParam v0, VectorIntrinsicInParam v1)
{
    bool ret;
    RW_MATH_VPU_IsEqualV3(ret, v0, v1);
    return ret;
}

/**
  \brief Exact equality of x, y (z, w are replaced by x, y before the four-element compare).
*/
// 0x830A23C8
inline bool _asmIsEqualV2(VectorIntrinsicInParam v0, VectorIntrinsicInParam v1)
{
    bool ret;
    RW_MATH_VPU_IsEqualV2(ret, v0, v1);
    return ret;
}

/**
  \brief Whether no element of v is further from zero than tolerance.
*/
inline bool _asmIsZeroV4(VectorIntrinsicInParam v,
                         VectorIntrinsicInParam tolerance)
{
    bool ret;
    RW_MATH_VPU_IsZeroA1V4(ret, v, tolerance);
    return ret;
}

/**
  \brief Whether no element of x, y, z, w is further from zero than tolerance.
*/
inline bool _asmIsZeroV4(VectorIntrinsicInParam x,
                         VectorIntrinsicInParam y,
                         VectorIntrinsicInParam z,
                         VectorIntrinsicInParam w,
                         VectorIntrinsicInParam tolerance)
{
    bool ret;
    RW_MATH_VPU_IsZeroA4V4(ret, x, y, z, w, tolerance);
    return ret;
}

/**
  \brief Whether neither x nor y of v is further from zero than tolerance.
*/
inline bool _asmIsZeroV2(VectorIntrinsicInParam v,
                         VectorIntrinsicInParam tolerance)
{
    bool ret;
    RW_MATH_VPU_IsZeroA1V2(ret, v, tolerance);
    return ret;
}

/**
  \brief Whether none of x, y, z of v is further from zero than tolerance.
*/
// 0x827EEC48
inline bool _asmIsZeroV3(VectorIntrinsicInParam v,
                         VectorIntrinsicInParam tolerance)
{
    bool ret;
    RW_MATH_VPU_IsZeroA1V3(ret, v, tolerance);
    return ret;
}

/**
  \brief Whether none of x, y, z of the three vectors is further from zero than tolerance.
*/
inline bool _asmIsZeroV3(VectorIntrinsicInParam x,
                         VectorIntrinsicInParam y,
                         VectorIntrinsicInParam z,
                         VectorIntrinsicInParam tolerance)
{
    bool ret;
    RW_MATH_VPU_IsZeroA3V3(ret, x, y, z, tolerance);
    return ret;
}

/**
  \brief Whether none of x, y, z of the four vectors is further from zero than tolerance.
*/
inline bool _asmIsZeroV3(VectorIntrinsicInParam x,
                         VectorIntrinsicInParam y,
                         VectorIntrinsicInParam z,
                         VectorIntrinsicInParam w,
                         VectorIntrinsicInParam tolerance)
{
    bool ret;
    RW_MATH_VPU_IsZeroA4V3(ret, x, y, z, w, tolerance);
    return ret;
}

/**
  \brief Whether v0 and v1 differ by no more than tolerance in any element.
*/
inline bool _asmIsSimilarV4(VectorIntrinsicInParam v0,
                            VectorIntrinsicInParam v1,
                            VectorIntrinsicInParam tolerance)
{
    bool ret;
    RW_MATH_VPU_IsSimilarA1V4(ret, v0, v1, tolerance);
    return ret;
}

/**
  \brief Whether two matrices (rows x0..w0 and x1..w1) differ by no more than tolerance anywhere.
*/
inline bool _asmIsSimilarV4(VectorIntrinsicInParam x0,
                            VectorIntrinsicInParam y0,
                            VectorIntrinsicInParam z0,
                            VectorIntrinsicInParam w0,
                            VectorIntrinsicInParam x1,
                            VectorIntrinsicInParam y1,
                            VectorIntrinsicInParam z1,
                            VectorIntrinsicInParam w1,
                            VectorIntrinsicInParam tolerance)
{
    bool ret;
    RW_MATH_VPU_IsSimilarA4V4(ret, x0, y0, z0, w0, x1, y1, z1, w1, tolerance);
    return ret;
}

/**
  \brief Whether v0 and v1 differ by no more than tolerance in x and y.
*/
inline bool _asmIsSimilarV2(VectorIntrinsicInParam v0,
                            VectorIntrinsicInParam v1,
                            VectorIntrinsicInParam tolerance)
{
    bool ret;
    RW_MATH_VPU_IsSimilarA1V2(ret, v0, v1, tolerance);
    return ret;
}

/**
  \brief Whether v0 and v1 differ by no more than tolerance in x, y and z.
*/
// 0x82964468
inline bool _asmIsSimilarV3(VectorIntrinsicInParam v0,
                            VectorIntrinsicInParam v1,
                            VectorIntrinsicInParam tolerance)
{
    bool ret;
    RW_MATH_VPU_IsSimilarA1V3(ret, v0, v1, tolerance);
    return ret;
}

/**
  \brief Whether two sets of three vectors differ by no more than tolerance in x, y and z.
*/
// 0x83439708
inline bool _asmIsSimilarV3(VectorIntrinsicInParam x0,
                            VectorIntrinsicInParam y0,
                            VectorIntrinsicInParam z0,
                            VectorIntrinsicInParam x1,
                            VectorIntrinsicInParam y1,
                            VectorIntrinsicInParam z1,
                            VectorIntrinsicInParam tolerance)
{
    bool ret;
    RW_MATH_VPU_IsSimilarA3V3(ret, x0, y0, z0, x1, y1, z1, tolerance);
    return ret;
}

/**
  \brief Whether two sets of four vectors differ by no more than tolerance in x, y and z.
*/
inline bool _asmIsSimilarV3(VectorIntrinsicInParam x0,
                            VectorIntrinsicInParam y0,
                            VectorIntrinsicInParam z0,
                            VectorIntrinsicInParam w0,
                            VectorIntrinsicInParam x1,
                            VectorIntrinsicInParam y1,
                            VectorIntrinsicInParam z1,
                            VectorIntrinsicInParam w1,
                            VectorIntrinsicInParam tolerance)
{
    bool ret;
    RW_MATH_VPU_IsSimilarA4V3(ret, x0, y0, z0, w0, x1, y1, z1, w1, tolerance);
    return ret;
}

/**
  \brief Stores one element of a vector into another, both elements chosen at compile time
         (a single vrlimi128).
  \return dest with dest[INDEX_DEST] = src[INDEX_SRC].
*/
// 0x82965F98: _asmSwizzleStore<2,2> (0x829B2990 <0,0>, 0x829B29B0 <1,1>, 0x82A1D840 <3,3>,
// 0x837ADC10 <3,0>)
template <VectorAxis INDEX_DEST, VectorAxis INDEX_SRC>
inline VectorIntrinsic _asmSwizzleStore(VectorIntrinsicInParam dest, VectorIntrinsicInParam src)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_SwizzleStore_I_I(ret, dest, INDEX_DEST, src, INDEX_SRC);
    return ret;
}

/**
  \brief Stores one element of a vector into another, the source element chosen at run time.
  \return dest with dest[INDEX_DEST] = src[srcIndex].
*/
template <VectorAxis INDEX_DEST>
inline VectorIntrinsic _asmSwizzleStore(VectorIntrinsicInParam dest, VectorIntrinsicInParam src, VectorAxis srcIndex)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_SwizzleStore_I_V(ret, dest, INDEX_DEST, src, srcIndex);
    return ret;
}

/**
  \brief Stores one element of a vector into another, the destination element chosen at run time.
  \return dest with dest[destIndex] = src[INDEX_SRC].
*/
template <VectorAxis INDEX_SRC>
inline VectorIntrinsic _asmSwizzleStore(VectorIntrinsicInParam dest, VectorAxis destIndex, VectorIntrinsicInParam src)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_SwizzleStore_V_I(ret, dest, destIndex, src, INDEX_SRC);
    return ret;
}

/**
  \brief Stores one element of a vector into another, both elements chosen at run time (a vperm
         with a control from detail::gSwizzleStoreConstants).
  \return dest with dest[destIndex] = src[srcIndex].
*/
// 0x82DEFD10
inline VectorIntrinsic _asmSwizzleStore(VectorIntrinsicInParam dest, VectorAxis destIndex, VectorIntrinsicInParam src, VectorAxis srcIndex)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_SwizzleStore_V_V(ret, dest, destIndex, src, srcIndex);
    return ret;
}

//------------------------------------------------------------------------------------------------

/**
  \brief The determinant of the 4x4 matrix with rows ix, iy, iz, iw.
  \param od  Receives the determinant in every element.
*/
inline void _asmDeterminant(VectorIntrinsic &od,
                            VectorIntrinsicInParam ix,
                            VectorIntrinsicInParam iy,
                            VectorIntrinsicInParam iz,
                            VectorIntrinsicInParam iw)
{
    VectorIntrinsic shift1Y, shift1Z, shift1W, shift2Y, shift2Z, shift2W, shift3Y, shift3Z, shift3W;

    RW_MATH_VPU_SwizzleYZWX(shift1Y, iy);
    RW_MATH_VPU_SwizzleYZWX(shift1Z, iz);
    RW_MATH_VPU_SwizzleYZWX(shift1W, iw);
    RW_MATH_VPU_SwizzleYZWX(shift2Y, shift1Y);
    RW_MATH_VPU_SwizzleYZWX(shift2Z, shift1Z);
    RW_MATH_VPU_SwizzleYZWX(shift2W, shift1W);
    RW_MATH_VPU_SwizzleYZWX(shift3Y, shift2Y);
    RW_MATH_VPU_SwizzleYZWX(shift3Z, shift2Z);
    RW_MATH_VPU_SwizzleYZWX(shift3W, shift2W);

    VectorIntrinsic productYZW;
    VectorIntrinsic tmp0, tmp1, tmp2;
    RW_MATH_VPU_ProductDifference(tmp0, shift2Z, shift3W, shift3Z, shift2W);
    RW_MATH_VPU_ProductDifference(tmp1, shift3Z, shift1W, shift1Z, shift3W);
    RW_MATH_VPU_ProductDifference(tmp2, shift1Z, shift2W, shift2Z, shift1W);

    RW_MATH_VPU_ProductSum3(productYZW, shift1Y, tmp0, shift2Y, tmp1, shift3Y, tmp2);
    RW_MATH_VPU_NegateYW(productYZW, productYZW);

    // Expansion along the first row
    RW_MATH_VPU_DotV4(od, ix, productYZW);
}

/**
  \brief Inverts the 4x4 matrix with rows ix, iy, iz, iw by the adjoint method: the cofactors,
         transposed, divided by the determinant.
  \param od              Receives the determinant in every element.
  \param ox, oy, oz, ow  Receive the rows of the inverse.
*/
// 0x82DEFD48
inline void _asmInverse(VectorIntrinsic &od,
                        VectorIntrinsic &ox,
                        VectorIntrinsic &oy,
                        VectorIntrinsic &oz,
                        VectorIntrinsic &ow,
                        VectorIntrinsicInParam ix,
                        VectorIntrinsicInParam iy,
                        VectorIntrinsicInParam iz,
                        VectorIntrinsicInParam iw)
{
    VectorIntrinsic shift1X, shift1Y, shift1Z, shift1W, shift2X, shift2Y, shift2Z, shift2W, shift3X, shift3Y, shift3Z, shift3W;

    // Every rotation of the input rows
    RW_MATH_VPU_SwizzleYZWX(shift1X, ix);
    RW_MATH_VPU_SwizzleYZWX(shift1Y, iy);
    RW_MATH_VPU_SwizzleYZWX(shift1Z, iz);
    RW_MATH_VPU_SwizzleYZWX(shift1W, iw);
    RW_MATH_VPU_SwizzleYZWX(shift2X, shift1X);
    RW_MATH_VPU_SwizzleYZWX(shift2Y, shift1Y);
    RW_MATH_VPU_SwizzleYZWX(shift2Z, shift1Z);
    RW_MATH_VPU_SwizzleYZWX(shift2W, shift1W);
    RW_MATH_VPU_SwizzleYZWX(shift3X, shift2X);
    RW_MATH_VPU_SwizzleYZWX(shift3Y, shift2Y);
    RW_MATH_VPU_SwizzleYZWX(shift3Z, shift2Z);
    RW_MATH_VPU_SwizzleYZWX(shift3W, shift2W);

    // Products of three adjacent rows: productYZW, productZWX, productWXY, productXYZ are the
    // x, y, z, w rows of the cofactor matrix.
    VectorIntrinsic productYZW, productZWX, productWXY, productXYZ;

    {
        VectorIntrinsic tmp0, tmp1, tmp2;
        RW_MATH_VPU_ProductDifference(tmp0, shift2Z, shift3W, shift3Z, shift2W);
        RW_MATH_VPU_ProductDifference(tmp1, shift3Z, shift1W, shift1Z, shift3W);
        RW_MATH_VPU_ProductDifference(tmp2, shift1Z, shift2W, shift2Z, shift1W);

        RW_MATH_VPU_ProductSum3(productYZW, shift1Y, tmp0, shift2Y, tmp1, shift3Y, tmp2);
        RW_MATH_VPU_NegateYW(productYZW, productYZW);
    }

    {
        VectorIntrinsic tmp0, tmp1, tmp2;
        RW_MATH_VPU_ProductDifference(tmp0, shift2W, shift3X, shift3W, shift2X);
        RW_MATH_VPU_ProductDifference(tmp1, shift3W, shift1X, shift1W, shift3X);
        RW_MATH_VPU_ProductDifference(tmp2, shift1W, shift2X, shift2W, shift1X);

        RW_MATH_VPU_ProductSum3(productZWX, shift1Z, tmp0, shift2Z, tmp1, shift3Z, tmp2);
        RW_MATH_VPU_NegateXZ(productZWX, productZWX);
    }

    {
        VectorIntrinsic tmp0, tmp1, tmp2;
        RW_MATH_VPU_ProductDifference(tmp0, shift2X, shift3Y, shift3X, shift2Y);
        RW_MATH_VPU_ProductDifference(tmp1, shift3X, shift1Y, shift1X, shift3Y);
        RW_MATH_VPU_ProductDifference(tmp2, shift1X, shift2Y, shift2X, shift1Y);

        RW_MATH_VPU_ProductSum3(productWXY, shift1W, tmp0, shift2W, tmp1, shift3W, tmp2);
        RW_MATH_VPU_NegateYW(productWXY, productWXY);
    }

    {
        VectorIntrinsic tmp0, tmp1, tmp2;
        RW_MATH_VPU_ProductDifference(tmp0, shift2Y, shift3Z, shift3Y, shift2Z);
        RW_MATH_VPU_ProductDifference(tmp1, shift3Y, shift1Z, shift1Y, shift3Z);
        RW_MATH_VPU_ProductDifference(tmp2, shift1Y, shift2Z, shift2Y, shift1Z);

        RW_MATH_VPU_ProductSum3(productXYZ, shift1X, tmp0, shift2X, tmp1, shift3X, tmp2);
        RW_MATH_VPU_NegateXZ(productXYZ, productXYZ);
    }

    // The determinant, by expansion along the first row
    RW_MATH_VPU_DotV4(od, ix, productYZW);

    // The adjoint (the transposed cofactors) divided by the determinant. od is a reference
    // parameter, so each division reads it from memory again.
    VectorIntrinsic x, y, z, w;
    RW_MATH_VPU_TransposeA4V4(x, y, z, w, productYZW, productZWX, productWXY, productXYZ);
    RW_MATH_VPU_Divide(ox, x, od);
    RW_MATH_VPU_Divide(oy, y, od);
    RW_MATH_VPU_Divide(oz, z, od);
    RW_MATH_VPU_Divide(ow, w, od);
}

// The fpu constants are vpu names too, as rwmath 1.02.00's vpu/constants.h makes them (this tree
// has no vpu/constants.h; these are the ones rw/math/fpu/constants.h defines, in the order of
// 1.02): code names them rw::math::vpu::MIN_FLOAT, or rw::math::MIN_FLOAT through the
// using-directive below.
using ::rw::math::fpu::MIN_FLOAT;
using ::rw::math::fpu::MAX_FLOAT;
using ::rw::math::fpu::SMALL_FLOAT;
using ::rw::math::fpu::DEGREES_TO_RADIANS;
using ::rw::math::fpu::RADIANS_TO_DEGREES;
using ::rw::math::fpu::PI;
using ::rw::math::fpu::TWO_PI;
using ::rw::math::fpu::HALF_PI;
using ::rw::math::fpu::QUARTER_PI;
using ::rw::math::fpu::SQRT_2;
using ::rw::math::fpu::SQRT_HALF;
using ::rw::math::fpu::ZERO_FLOAT;
using ::rw::math::fpu::VECTOR_MIN_SLERP_ANGLE;
using ::rw::math::fpu::MATRIX_MIN_SLERP_ANGLE;
using ::rw::math::fpu::QUATERNION_SLERP_DOT_TOLERANCE;
using ::rw::math::fpu::MINIMUM_RECIPROCAL;
using ::rw::math::fpu::EPSILON;

} // namespace vpu

// The vpu types, functions and constants are rw::math's too (rwmath 1.02.00's types_fwd.h and
// class headers have this using-directive): code names them rw::math::Abs, rw::math::Vector3.
using namespace ::rw::math::vpu;

} // namespace math
} // namespace rw

#endif // RW_MATH_VPU_DETAIL_VECTOR_INTRINSIC_OPERATION_INLINE_H
