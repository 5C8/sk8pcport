// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Xbox 360 (VMX128) support for the vector intrinsics: the permute-control helpers, the
/// RW_MATH_VPU_* operation macros the vpu code is written in, and the vector-creation helpers.
///
/// Restored from the RenderWare math reference (vpu/detail/xbox2/vector_intrinsic_operation_macros.h
/// and vpu/detail/xbox2/vmx_macros.h) as far as this version uses it; in this version
/// _asmCreatePermuteInt32 is a function (the binary has it), where later versions made it a macro.
///
/// The macros take the result as their first parameter. Their names carry the vector size (V2, V3,
/// V4, default V4), the number of input vectors (A1..A4, default A1), I when a parameter must be an
/// immediate (compile-time constant) and R when the macro is an expression with a value.
/// They name ::rw::math::vpu::VectorIntrinsic, VectorAxis and the detail constants, which
/// rw/math/vpu/detail/vector_intrinsic_operation_inline.h declares before it uses them.

#ifndef RW_MATH_VPU_DETAIL_XBOX2_VECTOR_INTRINSIC_OPERATION_MACROS_H
#define RW_MATH_VPU_DETAIL_XBOX2_VECTOR_INTRINSIC_OPERATION_MACROS_H

#if defined _MSC_VER
    #pragma once
#endif

#include <vectorintrinsics.h>
#include <stddef.h>     // NULL

/// Four 32-bit integers, aligned like a __vector4 (a permute control vector).
typedef __declspec(align(16)) unsigned int __vector4i[4];

namespace rw {
namespace math {
namespace vpu {
namespace detail {

/// Where a permute takes each element from: X0..W0 the first source vector, X1..W1 the second.
enum VectorPermSource
{
    X0,
    Y0,
    Z0,
    W0,
    X1,
    Y1,
    Z1,
    W1
};

/// The vperm control word that selects a whole 32-bit element: its four byte indices.
enum Vector4IntrinsicPermute_xbox2
{
    Vector4IntrinsicPermute_X0 = 0x00010203,    // bytes (i * 4) + 0 .. (i * 4) + 3, most significant first
    Vector4IntrinsicPermute_Y0 = 0x04050607,
    Vector4IntrinsicPermute_Z0 = 0x08090a0b,
    Vector4IntrinsicPermute_W0 = 0x0c0d0e0f,
    Vector4IntrinsicPermute_X1 = 0x10111213,
    Vector4IntrinsicPermute_Y1 = 0x14151617,
    Vector4IntrinsicPermute_Z1 = 0x18191a1b,
    Vector4IntrinsicPermute_W1 = 0x1c1d1e1f
};

/**
  \brief The permute control word that takes element index.
  \param index  The source element.
  \return       Its control word: index * 0x04040404 + 0x00010203.
*/
// 0x827A5000
inline Vector4IntrinsicPermute_xbox2 _asmCreatePermuteInt32(VectorPermSource index)
{
    return Vector4IntrinsicPermute_xbox2((((index * 4) + 0) << 24) +
                                         (((index * 4) + 1) << 16) +
                                         (((index * 4) + 2) <<  8) +
                                          ((index * 4) + 3));
}

/// A permute control vector, as integers to build it and as a vector to use it.
union vector4i_vector4_union
{
    __vector4i vector4i;
    __vector4  vector4;
};

/// The permute control vector that builds (xsrc, ysrc, zsrc, wsrc) from two source vectors.
template <VectorPermSource xsrc, VectorPermSource ysrc, VectorPermSource zsrc, VectorPermSource wsrc>
struct VectorPermuteConstant
{
    static const vector4i_vector4_union value;
};

template <VectorPermSource xsrc, VectorPermSource ysrc, VectorPermSource zsrc, VectorPermSource wsrc>
const vector4i_vector4_union VectorPermuteConstant<xsrc, ysrc, zsrc, wsrc>::value =
{
    (((xsrc * 4) + 0) << 24) + (((xsrc * 4) + 1) << 16) + (((xsrc * 4) + 2) << 8) + ((xsrc * 4) + 3),
    (((ysrc * 4) + 0) << 24) + (((ysrc * 4) + 1) << 16) + (((ysrc * 4) + 2) << 8) + ((ysrc * 4) + 3),
    (((zsrc * 4) + 0) << 24) + (((zsrc * 4) + 1) << 16) + (((zsrc * 4) + 2) << 8) + ((zsrc * 4) + 3),
    (((wsrc * 4) + 0) << 24) + (((wsrc * 4) + 1) << 16) + (((wsrc * 4) + 2) << 8) + ((wsrc * 4) + 3)
};

} // namespace detail

//----------------------------------------------------------------------------
// VMX instruction macros (xbox2/vmx_macros.h in the reference)
//----------------------------------------------------------------------------
#define RW_MATH_VPU_Or_R(a1, a2) \
    __vor((a1), (a2))

#define RW_MATH_VPU_And_R(a1, a2) \
    __vand((a1), (a2))

#define RW_MATH_VPU_And_Rc(a1, a2) \
    __vandc((a1), (a2))

#define RW_MATH_VPU_Xor_R(a1, a2) \
    __vxor((a1), (a2))

#define RW_MATH_VPU_Not_R(a1, a2) \
    __vnor((a1), (a2))

#define RW_MATH_VPU_Select_R(a1, a2, a3) \
    __vsel((a1), (a2), (a3))

#define RWMATH_VPU_DETAIL_VecAllEq(a1, a2) \
    RWMATH_COMPARE_ALL_TRUE(::rw::math::vpu::RWMATH_VPU_VMX128_Vector4Equal(a1, a2))

#define RWMATH_VPU_DETAIL_VecAnyGT(a1, a2) \
    RWMATH_COMPARE_ANY_TRUE(::rw::math::vpu::RWMATH_VPU_VMX128_Vector4Greater(a1, a2))

#define RWMATH_VPU_DETAIL_VecMadd(a1, a2, a3) \
    __vmaddfp((a1), (a2), (a3))

#define RWMATH_VPU_DETAIL_VecNmsub(a1, a2, a3) \
    __vnmsubfp((a1), (a2), (a3))

#define RWMATH_VPU_DETAIL_VecLvsl(a1, a2) \
    __lvsl((const void *)(a2), (a1))

#define RWMATH_VPU_DETAIL_VecRe(a1) \
    __vrefp((a1))

#define RWMATH_VPU_DETAIL_VecSqrtRe(a1) \
    __vrsqrtefp((a1))

#define RWMATH_VPU_DETAIL_VecSplat(a1, a2) \
    __vspltw((a1), (a2))

#define RWMATH_VPU_DETAIL_VecSplatS32(a1) \
    __vspltisw((a1))

#define RWMATH_VPU_DETAIL_VecSld(a1, a2, a3) \
    __vsldoi((a1), (a2), (a3))

#define RWMATH_VPU_DETAIL_VecVcfsx(a1, a2) \
    __vcfsx((a1), (a2))

#define RWMATH_VPU_DETAIL_VecPerm(a1, a2, a3) \
    __vperm((a1), (a2), (a3))

#define RWMATH_VPU_DETAIL_VecMin(a1, a2) \
    __vminfp((a1), (a2))

#define RWMATH_VPU_DETAIL_VecMax(a1, a2) \
    __vmaxfp((a1), (a2))

#define RWMATH_VPU_DETAIL_VecMergeH(a1, a2) \
    __vmrghw((a1), (a2))

#define RWMATH_VPU_DETAIL_VecMergeL(a1, a2) \
    __vmrglw((a1), (a2))

#define RWMATH_VPU_DETAIL_VecSlw(a1, a2) \
    __vslw((a1), (a2))

#define RWMATH_VPU_DETAIL_VecCtsxs(a1, exp) \
    __vctsxs((a1), (exp))

#define RWMATH_VPU_DETAIL_VecStvewx(vec, offset, addr) \
    __stvewx((vec), (void *)(addr), (offset))

/// VMX128 only: insert the elements of a2 rotated left by rotateLeft words into a1 where writeMask
/// has a bit (8 = x, 4 = y, 2 = z, 1 = w).
#define RWMATH_VPU_DETAIL_VecRlimi(a1, a2, writeMask, rotateLeft) \
    __vrlimi((a1), (a2), (writeMask), (rotateLeft))

#define RWMATH_VPU_DETAIL_VecMul(a1, a2) \
    __vmulfp((a1), (a2))

#define RWMATH_VPU_DETAIL_VecCmpEq(a1, a2) \
    __vcmpeqfp((a1), (a2))

#define RWMATH_VPU_DETAIL_VecCmpGT(a1, a2) \
    __vcmpgtfp((a1), (a2))

#define RWMATH_VPU_DETAIL_VecCmpEqUnsignedWord(a1, a2) \
    __vcmpequw((a1), (a2))

#define RWMATH_VPU_DETAIL_VecZero() \
    RWMATH_VPU_DETAIL_VecSplatS32(0)

//----------------------------------------------------------------------------
// Comparisons through the CR6 field the record forms (vcmp*fp.) set
//----------------------------------------------------------------------------
#define RWMATH_CRMASK_CR6TRUE  0x80     ///< CR6 bit: the comparison held for all four elements
#define RWMATH_CRMASK_CR6FALSE 0x20     ///< CR6 bit: the comparison held for no element

#define RWMATH_COMPARE_ALL_TRUE(X) (((X) & RWMATH_CRMASK_CR6TRUE) == RWMATH_CRMASK_CR6TRUE)
#define RWMATH_COMPARE_ANY_TRUE(X) (((X) & RWMATH_CRMASK_CR6FALSE) != RWMATH_CRMASK_CR6FALSE)

/**
  \brief Compares v1 and v2 for equality element by element.
  \return The CR6 field of the comparison (see RWMATH_COMPARE_ALL_TRUE / RWMATH_COMPARE_ANY_TRUE).
*/
__forceinline unsigned int RWMATH_VPU_VMX128_Vector4Equal(__vector4 v1, __vector4 v2)
{
    unsigned int result;
    __vcmpeqfpR(v1, v2, &result);
    return result;
}

/**
  \brief Compares v1 > v2 element by element.
  \return The CR6 field of the comparison (see RWMATH_COMPARE_ALL_TRUE / RWMATH_COMPARE_ANY_TRUE).
*/
__forceinline unsigned int RWMATH_VPU_VMX128_Vector4Greater(__vector4 v1, __vector4 v2)
{
    unsigned int result;
    __vcmpgtfpR(v1, v2, &result);
    return result;
}

/**
  \brief Compares v1 >= v2 element by element.
  \return The CR6 field of the comparison (see RWMATH_COMPARE_ALL_TRUE / RWMATH_COMPARE_ANY_TRUE).
*/
__forceinline unsigned int RWMATH_VPU_VMX128_Vector4GreaterEqual(__vector4 v1, __vector4 v2)
{
    unsigned int result;
    __vcmpgefpR(v1, v2, &result);
    return result;
}

//----------------------------------------------------------------------------
// Helper macros
//----------------------------------------------------------------------------
/// The __vpermwi control that puts source elements x, y, z, w into result elements 0..3 (two bits
/// each, element 0 in the top bits).
#define RWMATH_VPU_DETAIL_CreatePermuteImmediateControl(x, y, z, w) \
    ((((unsigned int)(x) << 6) | ((unsigned int)(y) << 4) | ((unsigned int)(z) << 2) | ((unsigned int)(w) << 0)) & 0xFF)

#define RWMATH_VPU_DETAIL_GetVectorPermuteConstantI(X_INDEX, Y_INDEX, Z_INDEX, W_INDEX) \
        (::rw::math::vpu::detail::VectorPermuteConstant< X_INDEX, Y_INDEX, Z_INDEX, W_INDEX >::value.vector4)

/// The permute control that stores element SRC of the second vector into element DEST of the first.
#define RWMATH_VPU_DETAIL_GetSwizzleControlV(DEST, SRC) \
        ::rw::math::vpu::detail::gSwizzleStoreConstants[(((DEST) * 4 /* 4 = Number of choices for SRC */) + (SRC))]

/// (x, y, z, x): w compares like x, so a four-element comparison tests x, y, z only.
#define RWMATH_VPU_DETAIL_DuplicateXtoW_R(in_vec) \
        /* writeMask = w, rotateLeft = 1 */ \
        (RWMATH_VPU_DETAIL_VecRlimi(in_vec, in_vec, 1, 1))

/// (x, y, x, y): a four-element comparison tests x, y only.
#define RWMATH_VPU_DETAIL_DuplicateXYtoZW_R(in_vec) \
        /* writeMask = z | w, rotateLeft = 2 */ \
        (RWMATH_VPU_DETAIL_VecRlimi(in_vec, in_vec, 3, 2))

//----------------------------------------------------------------------------
// Creating vectors
//----------------------------------------------------------------------------

/// ret = the mask of boolValue in every element (all bits set for true, clear for false), from
/// detail::gBooleanConstants.
#define RW_MATH_VPU_CreateVectorMaskFromBool(ret, boolValue) \
    { \
        ret = ::rw::math::vpu::detail::gBooleanConstants[ boolValue ? 1 : 0 ]; \
    }

/// ret = (*fPtr, *fPtr, *fPtr, *fPtr), loaded straight from memory.
#define RW_MATH_VPU_CreateVectorV1_FromMemory(ret, fPtr) \
    { \
        ret = RWMATH_VPU_DETAIL_VecSplat(__lvlx((fPtr), 0), 0); \
    } \

/// ret = (f0, f0, f0, f0): f0 is written to the first word of a zeroed vector, which is splatted.
#define RW_MATH_VPU_CreateVectorV1(ret, f0) \
    { \
        ::rw::math::vpu::VectorIntrinsic RW_MATH_VPU_CreateVectorV1_v = { f0 }; \
        ret = RWMATH_VPU_DETAIL_VecSplat(RW_MATH_VPU_CreateVectorV1_v, 0); \
    } \

#define RW_MATH_VPU_CreateVectorFromScalar_R(f0) \
    ::rw::math::vpu::detail::macro_impl_asmCreateVector(f0)

/// ret = (f0, f1, 0, 0), written to memory element by element (this version zeroes z and w; later
/// versions repeat f0 there).
#define RW_MATH_VPU_CreateVectorV2(ret, f0, f1) \
    { \
        ::rw::math::vpu::VectorIntrinsic vi_temp = { f0, f1 }; \
        ret = vi_temp; \
    } \

/// ret = (f0, f1, f2, 0), written to memory element by element (this version zeroes w; later
/// versions repeat f0 there).
#define RW_MATH_VPU_CreateVectorV3(ret, f0, f1, f2) \
    { \
        ::rw::math::vpu::VectorIntrinsic vi_temp = { f0, f1, f2 }; \
        ret = vi_temp; \
    } \

/// ret = (f0, f1, f2, f3), written to memory element by element.
#define RW_MATH_VPU_CreateVectorV4(ret, f0, f1, f2, f3) \
    { \
        ::rw::math::vpu::VectorIntrinsic vi_temp = { f0, f1, f2, f3 }; \
        ret = vi_temp; \
    } \

/// ret = (v.x, v.y, v.z, 0): the w element cleared by a mask (detail::gXYZMask).
#define RW_MATH_VPU_SetWToZero(ret, v) \
    ret = RW_MATH_VPU_And_R(v, ::rw::math::vpu::detail::gXYZMask);

/// The vector at address (16-byte aligned).
#define RW_MATH_VPU_LoadFromAlignedFloatPointer(address) \
    __lvx(address, 0)

//----------------------------------------------------------------------------
// _asmSwizzleStore(): ret = vec_dest with element vec_dest_index replaced by
// element vec_src_index of vec_src.  V = index known at run time (a vperm with
// a control from gSwizzleStoreConstants), I = immediate (one vrlimi128).
//----------------------------------------------------------------------------
#define RW_MATH_VPU_SwizzleStore_V_V(ret, vec_dest, vec_dest_index, vec_src, vec_src_index) \
    ret = (::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecPerm(vec_dest, vec_src, RWMATH_VPU_DETAIL_GetSwizzleControlV(vec_dest_index, vec_src_index)); \

#define RW_MATH_VPU_SwizzleStore_I_I(ret, vec_dest, vec_dest_index_immediate, vec_src, vec_src_index_immediate) \
    { \
        /* writeMask = 1 << (3 - dest), rotateLeft = (4 + src - dest) % 4 */ \
        ret = RWMATH_VPU_DETAIL_VecRlimi(vec_dest, vec_src, (1 << (3-vec_dest_index_immediate)), ((4 + vec_src_index_immediate - vec_dest_index_immediate) % 4) ); \
    } \

#define RW_MATH_VPU_SwizzleStore_I_V(ret, vec_dest, vec_dest_index_immediate, vec_src, vec_src_index) \
    { \
        ret = (::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecPerm(vec_dest, vec_src, RWMATH_VPU_DETAIL_GetSwizzleControlV(vec_dest_index_immediate, vec_src_index)); \
    } \

#define RW_MATH_VPU_SwizzleStore_V_I(ret, vec_dest, vec_dest_index, vec_src, vec_src_index_immediate) \
    { \
        ret = (::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecPerm(vec_dest, vec_src, RWMATH_VPU_DETAIL_GetSwizzleControlV(vec_dest_index, vec_src_index_immediate)); \
    } \

/// ret = (y, z, w, x)
#define RW_MATH_VPU_SwizzleYZWX(ret, in_vec) \
    ret = ((::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecPerm(in_vec, in_vec, RWMATH_VPU_DETAIL_GetVectorPermuteConstantI(::rw::math::vpu::detail::Y0, ::rw::math::vpu::detail::Z0, ::rw::math::vpu::detail::W0, ::rw::math::vpu::detail::X0) )); \

//----------------------------------------------------------------------------
// _asmCreateVectorAxis(): ret = (in_vec0[in_index0], in_vec1[in_index1], ...)
//----------------------------------------------------------------------------
#define RW_MATH_VPU_CreateVectorAxisA1_I(ret, in_vec0, in_index0_immediate) \
    ret = (::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecSplat( in_vec0, (in_index0_immediate) );

#define RW_MATH_VPU_CreateVectorAxisA2_I(ret, in_vec0, in_index0_immediate, in_vec1, in_index1_immediate) \
    { \
        ret = (::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecPerm( in_vec0, in_vec1, RWMATH_VPU_DETAIL_GetVectorPermuteConstantI((::rw::math::vpu::detail::VectorPermSource)in_index0_immediate, (::rw::math::vpu::detail::VectorPermSource)((int)(in_index1_immediate)+4), ::rw::math::vpu::detail::X0, ::rw::math::vpu::detail::X0) ); \
    } \

#define RW_MATH_VPU_CreateVectorAxisA3_I(ret, in_vec0, in_index0_immediate, in_vec1, in_index1_immediate, in_vec2, in_index2_immediate) \
    { \
        /* the permute puts the first two elements in place, */ \
        ::rw::math::vpu::VectorIntrinsic perm_result = (::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecPerm( in_vec0, in_vec1, RWMATH_VPU_DETAIL_GetVectorPermuteConstantI((::rw::math::vpu::detail::VectorPermSource)in_index0_immediate, (::rw::math::vpu::detail::VectorPermSource)((int)in_index1_immediate+4), ::rw::math::vpu::detail::X0, ::rw::math::vpu::detail::X0) ); \
        /* the third is stored into z */ \
        RW_MATH_VPU_SwizzleStore_I_I( ret, perm_result, VectorAxisZ, in_vec2, in_index2_immediate ); \
    } \

#define RW_MATH_VPU_CreateVectorAxisA4_I(ret, in_vec0, in_index0_immediate, in_vec1, in_index1_immediate, in_vec2, in_index2_immediate, in_vec3, in_index3_immediate) \
    { \
        /* the first two elements go to z, w of one vector, */ \
        ::rw::math::vpu::VectorIntrinsic create_vector_axis_temp0 = (::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecPerm( in_vec0, in_vec1, RWMATH_VPU_DETAIL_GetVectorPermuteConstantI(::rw::math::vpu::detail::X0, ::rw::math::vpu::detail::X0, (::rw::math::vpu::detail::VectorPermSource)in_index0_immediate, (::rw::math::vpu::detail::VectorPermSource)(in_index1_immediate+4)) ); \
        /* the last two to x, y of another, */ \
        ::rw::math::vpu::VectorIntrinsic create_vector_axis_temp1 = (::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecPerm( in_vec2, in_vec3, RWMATH_VPU_DETAIL_GetVectorPermuteConstantI((::rw::math::vpu::detail::VectorPermSource)in_index2_immediate, (::rw::math::vpu::detail::VectorPermSource)(in_index3_immediate+4), ::rw::math::vpu::detail::X0, ::rw::math::vpu::detail::X0) ); \
        /* and a shift by two words joins them (cheaper than a permute) */ \
        ret = RWMATH_VPU_DETAIL_VecSld( create_vector_axis_temp0, create_vector_axis_temp1, sizeof(float)*2 ); \
    } \

//----------------------------------------------------------------------------
// Constants
//----------------------------------------------------------------------------
#define RW_MATH_VPU_GetZero(ret) \
    ret = (::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecSplatS32(0); \

#define RW_MATH_VPU_GetZero_R() \
    ((::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecSplatS32(0))

/// ret = all bits set in every element (a true mask).
#define RW_MATH_VPU_GetTrue(ret) \
    ret = RWMATH_VPU_DETAIL_VecSplatS32(-1)

#define RW_MATH_VPU_GetTrue_R() \
    RWMATH_VPU_DETAIL_VecSplatS32(-1)

/// ret = a true mask in every element when any of x, y, z of the mask a is set: the most
/// significant byte of each element is gathered into every word, then compared with zero.
#define RW_MATH_VPU_CompAnyTrueV3( ret, a ) \
    { \
        ::rw::math::vpu::VectorIntrinsic anytrueGatheredBytes = (::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecPerm((a), (a), ::rw::math::vpu::detail::gGatherMostSignificantBytesV3); \
        ret = RWMATH_VPU_DETAIL_VecCmpEqUnsignedWord(anytrueGatheredBytes, RW_MATH_VPU_GetZero_R() ); \
        RW_MATH_VPU_Not( ret, ret ); \
    }

/// ret = a true mask in every element when all of x, y, z of the mask a are set.
#define RW_MATH_VPU_CompAllTrueV3( ret, a ) \
    { \
        ::rw::math::vpu::VectorIntrinsic anytrueGatheredBytes = (::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecPerm((a), (a), ::rw::math::vpu::detail::gGatherMostSignificantBytesV3); \
        ret = RWMATH_VPU_DETAIL_VecCmpEqUnsignedWord(anytrueGatheredBytes, RW_MATH_VPU_GetTrue_R() ); \
    }

/// ret = a true mask in every element when any element of the mask a is set.
#define RW_MATH_VPU_CompAnyTrueV4( ret, a ) \
    { \
        ::rw::math::vpu::VectorIntrinsic anytrueGatheredBytes = (::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecPerm((a), (a), ::rw::math::vpu::detail::gGatherMostSignificantBytesV4); \
        ret = RWMATH_VPU_DETAIL_VecCmpEqUnsignedWord(anytrueGatheredBytes, RW_MATH_VPU_GetZero_R() ); \
        RW_MATH_VPU_Not( ret, ret ); \
    }

/// ret = a true mask in every element when all elements of the mask a are set.
#define RW_MATH_VPU_CompAllTrueV4( ret, a ) \
    { \
        ::rw::math::vpu::VectorIntrinsic anytrueGatheredBytes = (::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecPerm((a), (a), ::rw::math::vpu::detail::gGatherMostSignificantBytesV4); \
        ret = RWMATH_VPU_DETAIL_VecCmpEqUnsignedWord(anytrueGatheredBytes, RW_MATH_VPU_GetTrue_R() ); \
    }

/// ret = 0.5 in every element (1 converted with a scale of 2^-1).
#define RW_MATH_VPU_GetHalf(ret) \
    ret = RWMATH_VPU_DETAIL_VecVcfsx(RWMATH_VPU_DETAIL_VecSplatS32(1), 1); \

/// -0.5 in every element, as an expression.
#define RW_MATH_VPU_GetNegHalf_R() \
    (RWMATH_VPU_DETAIL_VecVcfsx(RWMATH_VPU_DETAIL_VecSplatS32(-1), 1))

/// ret = -1.0 in every element.
#define RW_MATH_VPU_GetNegOne(ret) \
    ret = (::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecVcfsx(RWMATH_VPU_DETAIL_VecSplatS32(-1), 0);

#define RW_MATH_VPU_GetNegOne_R() \
    ((::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecVcfsx(RWMATH_VPU_DETAIL_VecSplatS32(-1), 0))

/// ret = 2.0 in every element.
#define RW_MATH_VPU_GetTwo(ret) \
    ret = ((::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecVcfsx(RWMATH_VPU_DETAIL_VecSplatS32(2), 0));

#define RW_MATH_VPU_GetTwo_R() \
    ((::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecVcfsx(RWMATH_VPU_DETAIL_VecSplatS32(2), 0))

#define RW_MATH_VPU_GetNegTwo_R() \
    ((::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecVcfsx(RWMATH_VPU_DETAIL_VecSplatS32(-2), 0))

/// The unit axis vectors (1, 0, 0, 0) to (0, 0, 0, 1), loaded from the detail::gIVector to
/// gLVector constants.
#define RW_MATH_VPU_GetI(ret) \
    { \
        ret = ::rw::math::vpu::detail::gIVector; \
    } \

#define RW_MATH_VPU_GetI_R() \
    (::rw::math::vpu::detail::gIVector)

#define RW_MATH_VPU_GetJ(ret) \
    { \
        ret = ::rw::math::vpu::detail::gJVector; \
    } \

#define RW_MATH_VPU_GetJ_R() \
    (::rw::math::vpu::detail::gJVector)

#define RW_MATH_VPU_GetK(ret) \
    { \
        ret = ::rw::math::vpu::detail::gKVector; \
    } \

#define RW_MATH_VPU_GetK_R() \
    (::rw::math::vpu::detail::gKVector)

#define RW_MATH_VPU_GetL(ret) \
    { \
        ret = ::rw::math::vpu::detail::gLVector; \
    } \

#define RW_MATH_VPU_GetL_R() \
    (::rw::math::vpu::detail::gLVector)

#define RW_MATH_VPU_GetOne(ret) \
    ret = (::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecVcfsx(RWMATH_VPU_DETAIL_VecSplatS32(1), 0); \

/// ret = 0.5 in every element (1 converted with a scale of 2^-1).
#define RW_MATH_VPU_GetHalves(ret) \
    { \
        ret = RWMATH_VPU_DETAIL_VecVcfsx(RWMATH_VPU_DETAIL_VecSplatS32(1), 1); \
    } \

/// ret = sqrt(2) in every element (detail::gSqrt2s).
#define RW_MATH_VPU_GetSqrt2s(ret) \
    { \
        ret = ::rw::math::vpu::detail::gSqrt2s; \
    } \

/// 0.5 in every element, as an expression.
#define RW_MATH_VPU_GetHalf_R() \
    (RWMATH_VPU_DETAIL_VecVcfsx(RWMATH_VPU_DETAIL_VecSplatS32(1), 1))

/// 1.0 in every element, as an expression.
#define RW_MATH_VPU_GetOne_R() \
    ((::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecVcfsx(RWMATH_VPU_DETAIL_VecSplatS32(1), 0))

/// ret = the sign bit in every element (-1 shifted left by 31).
#define RW_MATH_VPU_GetSignMaskXYZW(ret) \
    ret = RWMATH_VPU_DETAIL_VecSplatS32(static_cast<signed char>(-1)); \
    ret = RWMATH_VPU_DETAIL_VecSlw(ret, ret); \

/// ret = the sign bit in x, y and z, zero in w.
#define RW_MATH_VPU_GetSignMaskXYZ(ret) \
    ret = RWMATH_VPU_DETAIL_VecSplatS32(static_cast<signed char>(-1)); \
    ret = RWMATH_VPU_DETAIL_VecSlw(ret, ret); \
    RW_MATH_VPU_SwizzleStore_I_I(ret, ret, VectorAxisW, RWMATH_VPU_DETAIL_VecSplatS32(0), VectorAxisX); \

/// ret = the sign bit in x and z, zero in y and w.
#define RW_MATH_VPU_GetSignMaskXZ(ret) \
    { \
        ::rw::math::vpu::VectorIntrinsic _asmGetSignMaskXZ_zero = RWMATH_VPU_DETAIL_VecSplatS32(0); \
        ret = RWMATH_VPU_DETAIL_VecSplatS32(static_cast<signed char>(-1)); \
        ret = RWMATH_VPU_DETAIL_VecSlw(ret, ret); \
        RW_MATH_VPU_SwizzleStore_I_I(ret, ret, VectorAxisY, _asmGetSignMaskXZ_zero, VectorAxisY); \
        RW_MATH_VPU_SwizzleStore_I_I(ret, ret, VectorAxisW, _asmGetSignMaskXZ_zero, VectorAxisW); \
    } \

/// ret = the sign bit in y and w, zero in x and z.
#define RW_MATH_VPU_GetSignMaskYW(ret) \
    { \
        ::rw::math::vpu::VectorIntrinsic _asmGetSignMaskYW_zero = RWMATH_VPU_DETAIL_VecSplatS32(0); \
        ret = RWMATH_VPU_DETAIL_VecSplatS32(static_cast<signed char>(-1)); \
        ret = RWMATH_VPU_DETAIL_VecSlw(ret, ret); \
        RW_MATH_VPU_SwizzleStore_I_I(ret, ret, VectorAxisX, _asmGetSignMaskYW_zero, VectorAxisX); \
        RW_MATH_VPU_SwizzleStore_I_I(ret, ret, VectorAxisZ, _asmGetSignMaskYW_zero, VectorAxisZ); \
    } \

//----------------------------------------------------------------------------
// Element access
//----------------------------------------------------------------------------

/// ret = in_vec[in_index_immediate], read from a copy of the vector in memory (this version
/// stores the vector to a temporary and loads the float from it, the binary shows it).
#define RW_MATH_VPU_GetFloatAxis_I(ret, in_vec, in_index_immediate) \
    { \
        ::rw::math::vpu::detail::VectorIntrinsicUnion getFloatAxisTemp; \
        getFloatAxisTemp.vector = (in_vec); \
        ret = getFloatAxisTemp.scalarFloat[in_index_immediate]; \
    } \

/// ret = (in_vec0[i], in_vec0[i], in_vec0[i], in_vec0[i]) for an immediate i.
#define RW_MATH_VPU_Splat_I(ret, in_vec0, in_index_immediate) \
    { \
        ret = (::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecSplat( in_vec0, (int)(in_index_immediate) ); \
    } \

/// ret = (in_vec0[i], in_vec0[i], in_vec0[i], in_vec0[i]) for an index known at run time: lvsl of
/// 4 * i gives the bytes 4i, 4i+1, ..., whose first word, splatted, is the permute control.
#define RW_MATH_VPU_Splat(ret, in_vec0, in_index) \
    { \
        ::rw::math::vpu::VectorIntrinsic permConstant = (::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecSplat( RWMATH_VPU_DETAIL_VecLvsl( 4*(int)(in_index), NULL ), 0 ); \
        ret = (::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecPerm(in_vec0, in_vec0, permConstant); \
    } \

//----------------------------------------------------------------------------
// Arithmetic
//----------------------------------------------------------------------------
#define RW_MATH_VPU_Mult(ret, in_vec0, in_vec1) \
    ret = RWMATH_VPU_DETAIL_VecMul( in_vec0, in_vec1 ); \

/// ret = the largest integers not greater than a1 (round toward minus infinity)
#define RW_MATH_VPU_Floor(ret, a1) \
    ret = __vrfim((a1))

/// ret = a1 rounded toward zero (the fractions truncated)
#define RW_MATH_VPU_RoundToZero(ret, a1) \
    ret = __vrfiz((a1))

/// ret = in_vec * in_float (the float splatted through memory, RW_MATH_VPU_CreateVectorV1)
#define RW_MATH_VPU_MultFloat(ret, in_vec, in_float) \
    { \
        ::rw::math::vpu::VectorIntrinsic floatVec; \
        RW_MATH_VPU_CreateVectorV1( floatVec, in_float ); \
        RW_MATH_VPU_Mult( ret, in_vec, floatVec ); \
    } \

/// ret = in_vec0 * in_vec1 + in_vec2
#define RW_MATH_VPU_MultAdd(ret, in_vec0, in_vec1, in_vec2) \
    ret = RWMATH_VPU_DETAIL_VecMadd( in_vec0, in_vec1, in_vec2 );

/// ret = in_vec2 - in_vec0 * in_vec1 (a negative multiply-subtract)
#define RW_MATH_VPU_MultSubNeg(ret, in_vec0, in_vec1, in_vec2) \
    ret = RWMATH_VPU_DETAIL_VecNmsub(in_vec0, in_vec1, in_vec2)

#define RW_MATH_VPU_Add(ret, in_vec0, in_vec1) \
    ret = RW_MATH_VPU_Add_R( in_vec0, in_vec1 )

#define RW_MATH_VPU_Add_R(in_vec0, in_vec1) \
    __vaddfp( in_vec0, in_vec1 )

#define RW_MATH_VPU_Subtract(ret, in_vec0, in_vec1) \
    ret = RW_MATH_VPU_Subtract_R( in_vec0, in_vec1 );

#define RW_MATH_VPU_Subtract_R(in_vec0, in_vec1) \
    __vsubfp( in_vec0, in_vec1 )

#define RW_MATH_VPU_Xor(ret, in_vec0, in_vec1) \
    ret = RW_MATH_VPU_Xor_R(in_vec0, in_vec1)

/// ret = ~in_vec (all bits inverted, a vnor of the vector with itself)
#define RW_MATH_VPU_Not(ret, in_vec) \
    ret = RW_MATH_VPU_Not_R(in_vec, in_vec);

#define RW_MATH_VPU_And(ret, in_vec0, in_vec1) \
    ret = RW_MATH_VPU_And_R(in_vec0, in_vec1);

#define RW_MATH_VPU_Or(ret, in_vec0, in_vec1) \
    ret = RW_MATH_VPU_Or_R(in_vec0, in_vec1);

/// ret = -in_vec (the sign bits flipped)
#define RW_MATH_VPU_Negate(ret, in_vec) \
    { \
        ::rw::math::vpu::VectorIntrinsic signMask; \
        RW_MATH_VPU_GetSignMaskXYZW(signMask); \
        ret = RW_MATH_VPU_Xor_R(in_vec, signMask); \
    }

#define RW_MATH_VPU_NegateXZ(ret, in_vec) \
    { \
        ::rw::math::vpu::VectorIntrinsic _asmNegateXZ_mask; \
        RW_MATH_VPU_GetSignMaskXZ(_asmNegateXZ_mask); \
        RW_MATH_VPU_Xor(ret, in_vec, _asmNegateXZ_mask); \
    } \

#define RW_MATH_VPU_NegateYW(ret, in_vec) \
    { \
        ::rw::math::vpu::VectorIntrinsic _asmNegateYW_mask; \
        RW_MATH_VPU_GetSignMaskYW(_asmNegateYW_mask); \
        RW_MATH_VPU_Xor(ret, in_vec, _asmNegateYW_mask); \
    } \

/// ret = v0 * v1 - v2 * v3 (the first product through a multiply-add with zero, the second
/// subtracted by a negative multiply-subtract).
#define RW_MATH_VPU_ProductDifference(ret, v0, v1, v2, v3) \
    ret = RWMATH_VPU_DETAIL_VecNmsub(v2, v3, RWMATH_VPU_DETAIL_VecMadd(v0, v1, RWMATH_VPU_DETAIL_VecSplatS32(0))); \

/// ret = v0 * v1 + v2 * v3 + v4 * v5
#define RW_MATH_VPU_ProductSum3(ret, v0, v1, v2, v3, v4, v5) \
    RW_MATH_VPU_Mult   (ret, v0, v1); \
    RW_MATH_VPU_MultAdd(ret, v2, v3, ret); \
    RW_MATH_VPU_MultAdd(ret, v4, v5, ret); \

#define RW_MATH_VPU_ReciprocalEstimate(ret, in_vec) \
    ret = RWMATH_VPU_DETAIL_VecRe( in_vec );

/*
   1 / v by Newton-Raphson: with f(x) = v - 1 / x, whose root is 1 / v, the iteration
   x' = x - f(x) / f'(x) becomes x' = 2x - v * x^2 = x + x * (1 - v * x).
   ReciprocalFast refines the hardware estimate once, Reciprocal twice.
*/
#define RW_MATH_VPU_ReciprocalFast(ret, in_vec) \
    { \
        ::rw::math::vpu::VectorIntrinsic estimate, vOne; \
        RW_MATH_VPU_ReciprocalEstimate( estimate,  in_vec ); \
        RW_MATH_VPU_GetOne( vOne ) ; \
        ret = RWMATH_VPU_DETAIL_VecMadd(estimate, RWMATH_VPU_DETAIL_VecNmsub(estimate, in_vec, vOne), estimate); \
    } \

#define RW_MATH_VPU_Reciprocal(ret, in_vec) \
    { \
        ::rw::math::vpu::VectorIntrinsic secondEstimate; \
        /* Do two iteration of Newton-Raphson estimation */ \
        RW_MATH_VPU_ReciprocalFast( secondEstimate,  in_vec ); \
        ::rw::math::vpu::VectorIntrinsic vOne; \
        RW_MATH_VPU_GetOne( vOne ) ; \
        ret = RWMATH_VPU_DETAIL_VecMadd(secondEstimate, RWMATH_VPU_DETAIL_VecNmsub(secondEstimate, in_vec, vOne), secondEstimate); \
    } \

#define RW_MATH_VPU_ReciprocalSquareRootEstimate(ret, in_vec) \
    ret = RWMATH_VPU_DETAIL_VecSqrtRe(in_vec);

/*
   1 / sqrt(v) by Newton-Raphson: x' = x + x / 2 * (1 - v * x^2).
   ReciprocalSquareRootFast refines the hardware estimate once, ReciprocalSquareRoot twice.
*/
#define RW_MATH_VPU_ReciprocalSquareRootFast(ret, in_vec) \
    { \
        ::rw::math::vpu::VectorIntrinsic estimate; \
        /* Do one iteration of Newton-Raphson estimation */ \
        RW_MATH_VPU_ReciprocalSquareRootEstimate( estimate, in_vec ); \
        ::rw::math::vpu::VectorIntrinsic vOne, vHalf; \
        RW_MATH_VPU_GetOne( vOne ); \
        RW_MATH_VPU_GetHalf( vHalf ); \
        ret = RWMATH_VPU_DETAIL_VecMadd( \
                                          RWMATH_VPU_DETAIL_VecMul( estimate, vHalf ), \
                                          RWMATH_VPU_DETAIL_VecNmsub( in_vec, RWMATH_VPU_DETAIL_VecMul(estimate,estimate), vOne), \
                                           estimate \
                                          ); \
    } \

#define RW_MATH_VPU_ReciprocalSquareRoot(ret, in_vec) \
    { \
        /* Do two iterations of Newton-Raphson estimation */ \
        ::rw::math::vpu::VectorIntrinsic secondEstimate; \
        RW_MATH_VPU_ReciprocalSquareRootFast( secondEstimate, in_vec ); \
        ::rw::math::vpu::VectorIntrinsic vOne, vHalf; \
        RW_MATH_VPU_GetOne( vOne ); \
        RW_MATH_VPU_GetHalf( vHalf ); \
        ret = RWMATH_VPU_DETAIL_VecMadd( \
                                          RWMATH_VPU_DETAIL_VecMul( secondEstimate, vHalf ), \
                                          RWMATH_VPU_DETAIL_VecNmsub( in_vec, RWMATH_VPU_DETAIL_VecMul(secondEstimate,secondEstimate), vOne), \
                                           secondEstimate \
                                          ); \
    } \

// It is difficult to compute the square root directly in VMX, so these compute x * x^(-1/2). That
// is undefined for x = 0, so a comparison selects 0 where x = 0.
#define RW_MATH_VPU_SquareRoot(ret, in_vec) \
    { \
        const ::rw::math::vpu::VectorIntrinsic sq_zero = RWMATH_VPU_DETAIL_VecZero(); \
        const ::rw::math::vpu::VectorIntrinsic isZeroMask = (::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecCmpEq( sq_zero, in_vec ); \
        ::rw::math::vpu::VectorIntrinsic recipSqrt; \
        RW_MATH_VPU_ReciprocalSquareRoot( recipSqrt, in_vec ); \
        ::rw::math::vpu::VectorIntrinsic sq_result = RWMATH_VPU_DETAIL_VecMul(in_vec, recipSqrt ); \
        ret = RW_MATH_VPU_Select_R( sq_result, sq_zero, isZeroMask ); \
    }

#define RW_MATH_VPU_SquareRootFast(ret, in_vec) \
    { \
        const ::rw::math::vpu::VectorIntrinsic sq_zero = RW_MATH_VPU_GetZero_R(); \
        ::rw::math::vpu::VectorIntrinsic isZeroMask; \
        RW_MATH_VPU_IsEqual( isZeroMask, sq_zero, in_vec ); \
        ::rw::math::vpu::VectorIntrinsic recipSqrt; \
        RW_MATH_VPU_ReciprocalSquareRootFast( recipSqrt, in_vec ); \
        ::rw::math::vpu::VectorIntrinsic sq_result; \
        RW_MATH_VPU_Mult( sq_result, in_vec, recipSqrt ); \
        ret = RW_MATH_VPU_Select_R( sq_result, sq_zero, isZeroMask ); \
    }

/// ret = in_vec0 / in_vec1 (the reciprocal of in_vec1 times in_vec0)
#define RW_MATH_VPU_Divide(ret, in_vec0, in_vec1) \
    { \
        ::rw::math::vpu::VectorIntrinsic reciprocal; \
        RW_MATH_VPU_Reciprocal( reciprocal, in_vec1 ); \
        ret = RWMATH_VPU_DETAIL_VecMul( reciprocal, in_vec0 ); \
    } \

/// ret = in_vec / in_float (the reciprocal taken on the FPU, then splatted through memory)
#define RW_MATH_VPU_DivideFloat(ret, in_vec, in_float) \
    { \
        ::rw::math::vpu::VectorIntrinsic reciprocal; \
        float floatRecip = 1.0f/(in_float); \
        RW_MATH_VPU_CreateVectorV1( reciprocal, floatRecip ); \
        ret = RWMATH_VPU_DETAIL_VecMul( reciprocal, in_vec ); \
    } \

/// ret = in_vec0 / in_vec_scale[in_index_immediate]
#define RW_MATH_VPU_DivideAxisA1_I(ret, in_vec0, in_vec_scale, in_index_immediate) \
    { \
        ::rw::math::vpu::VectorIntrinsic splattedAxis = (::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecSplat( in_vec_scale, in_index_immediate ); \
        RW_MATH_VPU_Divide( ret, in_vec0, splattedAxis ); \
    } \

/// ret0..2 = in_vec0..2 / in_vec_scale[in_index_immediate] (one reciprocal for all three)
#define RW_MATH_VPU_DivideAxisA3_I(ret0, ret1, ret2, in_vec0, in_vec1, in_vec2, in_vec_scale, in_index_immediate) \
    { \
        ::rw::math::vpu::VectorIntrinsic splattedAxis = (::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecSplat( in_vec_scale, in_index_immediate ); \
        ::rw::math::vpu::VectorIntrinsic reciprocal; \
        RW_MATH_VPU_Reciprocal( reciprocal, splattedAxis ); \
        ret0 = RWMATH_VPU_DETAIL_VecMul( in_vec0, reciprocal ); \
        ret1 = RWMATH_VPU_DETAIL_VecMul( in_vec1, reciprocal ); \
        ret2 = RWMATH_VPU_DETAIL_VecMul( in_vec2, reciprocal ); \
    } \

/// ret = in_vec0 * in_vec_scale[in_index_immediate]
#define RW_MATH_VPU_MultAxisA1_I(ret, in_vec0, in_vec_scale, in_index_immediate) \
    { \
        ::rw::math::vpu::VectorIntrinsic splattedAxis = (::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecSplat( in_vec_scale, in_index_immediate ); \
        ret = RWMATH_VPU_DETAIL_VecMul( in_vec0, splattedAxis ); \
    } \

/// ret = the smaller of in_vec0 and in_vec1 in each element
#define RW_MATH_VPU_Min(ret, in_vec0, in_vec1) \
    ret = RWMATH_VPU_DETAIL_VecMin( in_vec0, in_vec1 );

/// ret = the larger of in_vec0 and in_vec1 in each element
#define RW_MATH_VPU_Max(ret, in_vec0, in_vec1) \
    ret = RWMATH_VPU_DETAIL_VecMax( in_vec0, in_vec1 );

//----------------------------------------------------------------------------
// Comparisons
//----------------------------------------------------------------------------
/// ret = the elements of a where c is clear, of b where c is set (bit by bit)
#define RW_MATH_VPU_Select(ret, a, b, c) \
    ret = RW_MATH_VPU_Select_R(a, b, c)

// The element masks (all bits set where the comparison holds).
#define RW_MATH_VPU_IsGreater(ret, a, b) \
    ret = __vcmpgtfp(a, b);

#define RW_MATH_VPU_IsGreaterEqual(ret, a, b) \
    ret = __vcmpgefp(a, b);

#define RW_MATH_VPU_IsEqual(ret, a, b) \
    ret = __vcmpeqfp(a, b);

// The scalar comparisons assume that all elements of the vectors are identical: true when the
// comparison holds for all four.
#define RW_MATH_VPU_Scalar_IsEqual(result, a, b) \
    result = RWMATH_COMPARE_ALL_TRUE(RWMATH_VPU_VMX128_Vector4Equal(a, b))

#define RW_MATH_VPU_Scalar_IsGreater(result, a, b) \
    result = RWMATH_COMPARE_ALL_TRUE(RWMATH_VPU_VMX128_Vector4Greater(a, b))

#define RW_MATH_VPU_Scalar_IsGreaterEqual(result, a, b) \
    result = RWMATH_COMPARE_ALL_TRUE(RWMATH_VPU_VMX128_Vector4GreaterEqual(a, b))

#define RW_MATH_VPU_Scalar_IsLess(result, a, b) \
    result = RWMATH_COMPARE_ALL_TRUE(RWMATH_VPU_VMX128_Vector4Greater(b, a))

#define RW_MATH_VPU_Scalar_IsLessEqual(result, a, b) \
    result = RWMATH_COMPARE_ALL_TRUE(RWMATH_VPU_VMX128_Vector4GreaterEqual(b, a))

/// The mask of the elements where a > b.
#define RW_MATH_VPU_IsGreater_R(a, b) \
    __vcmpgtfp(a, b)

/// The mask of the elements where a1 >= a2 (xbox2/vmx_macros.h in the reference).
#define RW_MATH_VPU_IsGreaterEqual_R(a1, a2) \
    __vcmpgefp((a1), (a2))

#define RW_MATH_VPU_IsEqualV2(ret, in_vec0, in_vec1) \
    ::rw::math::vpu::VectorIntrinsic v0comp = RWMATH_VPU_DETAIL_DuplicateXYtoZW_R(in_vec0); \
    ::rw::math::vpu::VectorIntrinsic v1comp = RWMATH_VPU_DETAIL_DuplicateXYtoZW_R(in_vec1); \
    ret = RWMATH_VPU_DETAIL_VecAllEq( v0comp, v1comp );

#define RW_MATH_VPU_IsEqualV3(ret, in_vec0, in_vec1) \
    ::rw::math::vpu::VectorIntrinsic v0comp = RWMATH_VPU_DETAIL_DuplicateXtoW_R(in_vec0); \
    ::rw::math::vpu::VectorIntrinsic v1comp = RWMATH_VPU_DETAIL_DuplicateXtoW_R(in_vec1); \
    ret = RWMATH_VPU_DETAIL_VecAllEq( v0comp, v1comp );

#define RW_MATH_VPU_IsEqualV4(ret, in_vec0, in_vec1) \
    ret = RWMATH_VPU_DETAIL_VecAllEq( in_vec0, in_vec1 );

/// ret = |in_vec| (the sign bits cleared)
#define RW_MATH_VPU_Abs(ret, in_vec) \
    { \
        const ::rw::math::vpu::VectorIntrinsic mask = (::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecSplatS32(static_cast<signed char>(-1)); \
        const ::rw::math::vpu::VectorIntrinsic signBitMask = (::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecSlw( mask, mask ); \
        ret = (::rw::math::vpu::VectorIntrinsic)RW_MATH_VPU_And_Rc( in_vec, signBitMask ); \
    } \

/// ret = no element of |in_vec| (x, y) is greater than in_tolerance
#define RW_MATH_VPU_IsZeroA1V2(ret, in_vec, in_tolerance) \
    { \
        ::rw::math::vpu::VectorIntrinsic comparisonValue; \
        RW_MATH_VPU_Abs( comparisonValue, in_vec ); \
        comparisonValue = RWMATH_VPU_DETAIL_DuplicateXYtoZW_R(comparisonValue); \
        ret = ( !RWMATH_VPU_DETAIL_VecAnyGT( comparisonValue, in_tolerance ) ); \
    } \

/// ret = no element of |in_vec| (x, y, z) is greater than in_tolerance
#define RW_MATH_VPU_IsZeroA1V3(ret, in_vec, in_tolerance) \
    { \
        ::rw::math::vpu::VectorIntrinsic comparisonValue; \
        RW_MATH_VPU_Abs( comparisonValue, in_vec ); \
        comparisonValue = RWMATH_VPU_DETAIL_DuplicateXtoW_R(comparisonValue); \
        ret = ( !RWMATH_VPU_DETAIL_VecAnyGT( comparisonValue, in_tolerance ) ); \
    } \

/// ret = no element of |in_vec| is greater than in_tolerance
#define RW_MATH_VPU_IsZeroA1V4(ret, in_vec, in_tolerance) \
    { \
        ::rw::math::vpu::VectorIntrinsic comparisonValue; \
        RW_MATH_VPU_Abs( comparisonValue, in_vec ); \
        ret = ( !RWMATH_VPU_DETAIL_VecAnyGT( comparisonValue, in_tolerance ) ); \
    } \

#define RW_MATH_VPU_IsZeroA3V3(ret, in_vec0, in_vec1, in_vec2, in_tolerance) \
    { \
        ::rw::math::vpu::VectorIntrinsic comparisonValue0, comparisonValue1, comparisonValue2; \
        RW_MATH_VPU_Abs( comparisonValue0, in_vec0 ); \
        RW_MATH_VPU_Abs( comparisonValue1, in_vec1 ); \
        RW_MATH_VPU_Abs( comparisonValue2, in_vec2 ); \
        comparisonValue0 = RWMATH_VPU_DETAIL_DuplicateXtoW_R(comparisonValue0); \
        comparisonValue1 = RWMATH_VPU_DETAIL_DuplicateXtoW_R(comparisonValue1); \
        comparisonValue2 = RWMATH_VPU_DETAIL_DuplicateXtoW_R(comparisonValue2); \
        int any_greater_than =  RWMATH_VPU_DETAIL_VecAnyGT( comparisonValue0, in_tolerance ) | \
                                RWMATH_VPU_DETAIL_VecAnyGT( comparisonValue1, in_tolerance ) | \
                                RWMATH_VPU_DETAIL_VecAnyGT( comparisonValue2, in_tolerance ); \
        ret = (!any_greater_than); \
    } \

#define RW_MATH_VPU_IsZeroA4V3(ret, in_vec0, in_vec1, in_vec2, in_vec3, in_tolerance) \
    { \
        ::rw::math::vpu::VectorIntrinsic comparisonValue0, comparisonValue1, comparisonValue2, comparisonValue3; \
        RW_MATH_VPU_Abs( comparisonValue0, in_vec0 ); \
        RW_MATH_VPU_Abs( comparisonValue1, in_vec1 ); \
        RW_MATH_VPU_Abs( comparisonValue2, in_vec2 ); \
        RW_MATH_VPU_Abs( comparisonValue3, in_vec3 ); \
        comparisonValue0 = RWMATH_VPU_DETAIL_DuplicateXtoW_R(comparisonValue0); \
        comparisonValue1 = RWMATH_VPU_DETAIL_DuplicateXtoW_R(comparisonValue1); \
        comparisonValue2 = RWMATH_VPU_DETAIL_DuplicateXtoW_R(comparisonValue2); \
        comparisonValue3 = RWMATH_VPU_DETAIL_DuplicateXtoW_R(comparisonValue3); \
        int any_greater_than =  RWMATH_VPU_DETAIL_VecAnyGT( comparisonValue0, in_tolerance ) | \
                                RWMATH_VPU_DETAIL_VecAnyGT( comparisonValue1, in_tolerance ) | \
                                RWMATH_VPU_DETAIL_VecAnyGT( comparisonValue2, in_tolerance ) | \
                                RWMATH_VPU_DETAIL_VecAnyGT( comparisonValue3, in_tolerance ); \
        ret = (!any_greater_than); \
    } \

#define RW_MATH_VPU_IsZeroA4V4(ret, in_vec0, in_vec1, in_vec2, in_vec3, in_tolerance) \
    { \
        ::rw::math::vpu::VectorIntrinsic comparisonValue0, comparisonValue1, comparisonValue2, comparisonValue3; \
        RW_MATH_VPU_Abs( comparisonValue0, in_vec0 ); \
        RW_MATH_VPU_Abs( comparisonValue1, in_vec1 ); \
        RW_MATH_VPU_Abs( comparisonValue2, in_vec2 ); \
        RW_MATH_VPU_Abs( comparisonValue3, in_vec3 ); \
        int any_greater_than =  RWMATH_VPU_DETAIL_VecAnyGT( comparisonValue0, in_tolerance ) | \
                                RWMATH_VPU_DETAIL_VecAnyGT( comparisonValue1, in_tolerance ) | \
                                RWMATH_VPU_DETAIL_VecAnyGT( comparisonValue2, in_tolerance ) | \
                                RWMATH_VPU_DETAIL_VecAnyGT( comparisonValue3, in_tolerance ); \
        ret = (!any_greater_than); \
    } \

/// ret = |in_vec0 - in_vec1| is within in_tolerance in x, y
#define RW_MATH_VPU_IsSimilarA1V2(ret, in_vec0, in_vec1, in_tolerance) \
    { \
        ::rw::math::vpu::VectorIntrinsic difference = RW_MATH_VPU_Subtract_R( in_vec0, in_vec1 ); \
        RW_MATH_VPU_IsZeroA1V2( ret, difference, in_tolerance ); \
    } \

/// ret = |in_vec0 - in_vec1| is within in_tolerance in x, y, z
#define RW_MATH_VPU_IsSimilarA1V3(ret, in_vec0, in_vec1, in_tolerance) \
    { \
        ::rw::math::vpu::VectorIntrinsic difference = RW_MATH_VPU_Subtract_R( in_vec0, in_vec1 ); \
        RW_MATH_VPU_IsZeroA1V3( ret, difference, in_tolerance ); \
    } \

/// ret = |in_vec0 - in_vec1| is within in_tolerance in every element
#define RW_MATH_VPU_IsSimilarA1V4(ret, in_vec0, in_vec1, in_tolerance) \
    { \
        ::rw::math::vpu::VectorIntrinsic difference = RW_MATH_VPU_Subtract_R( in_vec0, in_vec1 ); \
        RW_MATH_VPU_IsZeroA1V4( ret, difference, in_tolerance ); \
    } \

#define RW_MATH_VPU_IsSimilarA3V3(ret, in_vec0_x, in_vec0_y, in_vec0_z, in_vec1_x, in_vec1_y, in_vec1_z, in_tolerance) \
    { \
        ::rw::math::vpu::VectorIntrinsic difference0 = RW_MATH_VPU_Subtract_R( in_vec0_x, in_vec1_x ); \
        ::rw::math::vpu::VectorIntrinsic difference1 = RW_MATH_VPU_Subtract_R( in_vec0_y, in_vec1_y ); \
        ::rw::math::vpu::VectorIntrinsic difference2 = RW_MATH_VPU_Subtract_R( in_vec0_z, in_vec1_z ); \
        RW_MATH_VPU_IsZeroA3V3( ret, difference0, difference1, difference2, in_tolerance ); \
    } \

#define RW_MATH_VPU_IsSimilarA4V3(ret, in_vec0_x, in_vec0_y, in_vec0_z, in_vec0_w, in_vec1_x, in_vec1_y, in_vec1_z, in_vec1_w, in_tolerance) \
    { \
        ::rw::math::vpu::VectorIntrinsic difference0 = RW_MATH_VPU_Subtract_R( in_vec0_x, in_vec1_x ); \
        ::rw::math::vpu::VectorIntrinsic difference1 = RW_MATH_VPU_Subtract_R( in_vec0_y, in_vec1_y ); \
        ::rw::math::vpu::VectorIntrinsic difference2 = RW_MATH_VPU_Subtract_R( in_vec0_z, in_vec1_z ); \
        ::rw::math::vpu::VectorIntrinsic difference3 = RW_MATH_VPU_Subtract_R( in_vec0_w, in_vec1_w ); \
        RW_MATH_VPU_IsZeroA4V3( ret, difference0, difference1, difference2, difference3, in_tolerance ); \
    } \

#define RW_MATH_VPU_IsSimilarA4V4(ret, in_vec0_x, in_vec0_y, in_vec0_z, in_vec0_w, in_vec1_x, in_vec1_y, in_vec1_z, in_vec1_w, in_tolerance) \
    { \
        ::rw::math::vpu::VectorIntrinsic difference0 = RW_MATH_VPU_Subtract_R( in_vec0_x, in_vec1_x ); \
        ::rw::math::vpu::VectorIntrinsic difference1 = RW_MATH_VPU_Subtract_R( in_vec0_y, in_vec1_y ); \
        ::rw::math::vpu::VectorIntrinsic difference2 = RW_MATH_VPU_Subtract_R( in_vec0_z, in_vec1_z ); \
        ::rw::math::vpu::VectorIntrinsic difference3 = RW_MATH_VPU_Subtract_R( in_vec0_w, in_vec1_w ); \
        RW_MATH_VPU_IsZeroA4V4( ret, difference0, difference1, difference2, difference3, in_tolerance ); \
    } \

//----------------------------------------------------------------------------
// Dot products
//----------------------------------------------------------------------------
#define RW_MATH_VPU_DotV2(ret, in_vec0, in_vec1) \
    { \
        ::rw::math::vpu::VectorIntrinsic product = RWMATH_VPU_DETAIL_VecMul(in_vec0, in_vec1); \
        ::rw::math::vpu::VectorIntrinsic x_product = (::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecSplat(product, 0); \
        ::rw::math::vpu::VectorIntrinsic y_product = (::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecSplat(product, 1); \
        ret = RW_MATH_VPU_Add_R( x_product, y_product ); \
    } \

#define RW_MATH_VPU_DotV3(ret, in_vec0, in_vec1) \
    { \
        ret = __vmsum3fp(in_vec0, in_vec1); \
    } \

#define RW_MATH_VPU_DotV4(ret, in_vec0, in_vec1) \
    { \
        ret = __vmsum4fp(in_vec0, in_vec1); \
    } \

/// ret = sqrt(in_vec0 . in_vec1) in every element (the length of in_vec0 when both are the same)
#define RW_MATH_VPU_SquareRootDotV4(ret, in_vec0, in_vec1) \
    { \
        ::rw::math::vpu::VectorIntrinsic dotproduct; \
        RW_MATH_VPU_DotV4( dotproduct, in_vec0, in_vec1 ); \
        RW_MATH_VPU_SquareRoot( ret, dotproduct ); \
    }

/// ret = 1 / sqrt(in_vec0 . in_vec1) in every element
#define RW_MATH_VPU_ReciprocalSquareRootDotV4(ret, in_vec0, in_vec1) \
    { \
        ::rw::math::vpu::VectorIntrinsic dotproduct; \
        RW_MATH_VPU_DotV4( dotproduct, in_vec0, in_vec1 ); \
        RW_MATH_VPU_ReciprocalSquareRoot( ret, dotproduct ); \
    } \

#define RW_MATH_VPU_ReciprocalSquareRootEstimateDotV4(ret, in_vec0, in_vec1) \
    { \
        ::rw::math::vpu::VectorIntrinsic dotproduct; \
        RW_MATH_VPU_DotV4( dotproduct, in_vec0, in_vec1 ); \
        RW_MATH_VPU_ReciprocalSquareRootEstimate( ret, dotproduct ); \
    } \

#define RW_MATH_VPU_ReciprocalSquareRootFastDotV4(ret, in_vec0, in_vec1) \
    { \
        ::rw::math::vpu::VectorIntrinsic dotproduct; \
        RW_MATH_VPU_DotV4( dotproduct, in_vec0, in_vec1 ); \
        RW_MATH_VPU_ReciprocalSquareRootFast( ret, dotproduct ); \
    } \

/// ret = in_vec scaled to unit length (all four elements)
#define RW_MATH_VPU_NormalizeV4(ret, in_vec) \
    { \
        ::rw::math::vpu::VectorIntrinsic temp_normalizev4_one_over_rqrt_dot; \
        RW_MATH_VPU_ReciprocalSquareRootDotV4(temp_normalizev4_one_over_rqrt_dot, in_vec, in_vec); \
        RW_MATH_VPU_Mult(ret, in_vec, temp_normalizev4_one_over_rqrt_dot); \
    } \

#define RW_MATH_VPU_NormalizeEstimateV4(ret, in_vec) \
    { \
        ::rw::math::vpu::VectorIntrinsic temp_one_over_rqrt_dot; \
        RW_MATH_VPU_ReciprocalSquareRootEstimateDotV4(temp_one_over_rqrt_dot, in_vec, in_vec); \
        RW_MATH_VPU_Mult(ret, in_vec, temp_one_over_rqrt_dot); \
    } \

#define RW_MATH_VPU_NormalizeFastV4(ret, in_vec) \
    { \
        ::rw::math::vpu::VectorIntrinsic temp_one_over_rqrt_dot; \
        RW_MATH_VPU_ReciprocalSquareRootFastDotV4(temp_one_over_rqrt_dot, in_vec, in_vec); \
        RW_MATH_VPU_Mult(ret, in_vec, temp_one_over_rqrt_dot); \
    } \

/// ret = sqrt(in_vec0 . in_vec1) over x, y, z, in every element
#define RW_MATH_VPU_SquareRootDotV3(ret, in_vec0, in_vec1) \
    { \
        ::rw::math::vpu::VectorIntrinsic dotproduct; \
        RW_MATH_VPU_DotV3( dotproduct, in_vec0, in_vec1 ); \
        RW_MATH_VPU_SquareRoot( ret, dotproduct ); \
    }

/// ret = 1 / sqrt(in_vec0 . in_vec1) over x, y, z: the estimate refined twice, once, or not at all
#define RW_MATH_VPU_ReciprocalSquareRootDotV3(ret, in_vec0, in_vec1) \
    { \
        ::rw::math::vpu::VectorIntrinsic dotproduct; \
        RW_MATH_VPU_DotV3( dotproduct, in_vec0, in_vec1 ); \
        RW_MATH_VPU_ReciprocalSquareRoot( ret, dotproduct ); \
    } \

#define RW_MATH_VPU_ReciprocalSquareRootFastDotV3(ret, in_vec0, in_vec1) \
    { \
        ::rw::math::vpu::VectorIntrinsic dotproduct; \
        RW_MATH_VPU_DotV3( dotproduct, in_vec0, in_vec1 ); \
        RW_MATH_VPU_ReciprocalSquareRootFast( ret, dotproduct ); \
    } \

#define RW_MATH_VPU_ReciprocalSquareRootEstimateDotV3(ret, in_vec0, in_vec1) \
    { \
        ::rw::math::vpu::VectorIntrinsic dotproduct; \
        RW_MATH_VPU_DotV3( dotproduct, in_vec0, in_vec1 ); \
        RW_MATH_VPU_ReciprocalSquareRootEstimate( ret, dotproduct ); \
    } \

/// ret = in_vec scaled to unit length over x, y, z (as precise as the reciprocal square root used)
#define RW_MATH_VPU_NormalizeV3(ret, in_vec) \
    { \
        ::rw::math::vpu::VectorIntrinsic temp_one_over_rqrt_dot; \
        RW_MATH_VPU_ReciprocalSquareRootDotV3(temp_one_over_rqrt_dot, in_vec, in_vec); \
        RW_MATH_VPU_Mult(ret, in_vec, temp_one_over_rqrt_dot); \
    } \

#define RW_MATH_VPU_NormalizeFastV3(ret, in_vec) \
    { \
        ::rw::math::vpu::VectorIntrinsic temp_one_over_rqrt_dot; \
        RW_MATH_VPU_ReciprocalSquareRootFastDotV3(temp_one_over_rqrt_dot, in_vec, in_vec); \
        RW_MATH_VPU_Mult(ret, in_vec, temp_one_over_rqrt_dot); \
    } \

#define RW_MATH_VPU_NormalizeEstimateV3(ret, in_vec) \
    { \
        ::rw::math::vpu::VectorIntrinsic temp_one_over_rqrt_dot; \
        RW_MATH_VPU_ReciprocalSquareRootEstimateDotV3(temp_one_over_rqrt_dot, in_vec, in_vec); \
        RW_MATH_VPU_Mult(ret, in_vec, temp_one_over_rqrt_dot); \
    } \

/// ret = sqrt(in_vec0 . in_vec1) over x, y, in every element
#define RW_MATH_VPU_SquareRootDotV2(ret, in_vec0, in_vec1) \
    { \
        ::rw::math::vpu::VectorIntrinsic dotproduct; \
        RW_MATH_VPU_DotV2( dotproduct, in_vec0, in_vec1 ); \
        RW_MATH_VPU_SquareRoot( ret, dotproduct ); \
    }

/// ret = 1 / sqrt(in_vec0 . in_vec1) over x, y: the estimate refined twice, once, or not at all
#define RW_MATH_VPU_ReciprocalSquareRootDotV2(ret, in_vec0, in_vec1) \
    { \
        ::rw::math::vpu::VectorIntrinsic dotproduct; \
        RW_MATH_VPU_DotV2( dotproduct, in_vec0, in_vec1 ); \
        RW_MATH_VPU_ReciprocalSquareRoot( ret, dotproduct ); \
    } \

#define RW_MATH_VPU_ReciprocalSquareRootFastDotV2(ret, in_vec0, in_vec1) \
    { \
        ::rw::math::vpu::VectorIntrinsic dotproduct; \
        RW_MATH_VPU_DotV2( dotproduct, in_vec0, in_vec1 ); \
        RW_MATH_VPU_ReciprocalSquareRootFast( ret, dotproduct ); \
    } \

#define RW_MATH_VPU_ReciprocalSquareRootEstimateDotV2(ret, in_vec0, in_vec1) \
    { \
        ::rw::math::vpu::VectorIntrinsic dotproduct; \
        RW_MATH_VPU_DotV2( dotproduct, in_vec0, in_vec1 ); \
        RW_MATH_VPU_ReciprocalSquareRootEstimate( ret, dotproduct ); \
    } \

/// ret = in_vec scaled to unit length over x, y (as precise as the reciprocal square root used)
#define RW_MATH_VPU_NormalizeV2(ret, in_vec) \
    { \
        ::rw::math::vpu::VectorIntrinsic temp_one_over_rqrt_dot; \
        RW_MATH_VPU_ReciprocalSquareRootDotV2(temp_one_over_rqrt_dot, in_vec, in_vec); \
        RW_MATH_VPU_Mult(ret, in_vec, temp_one_over_rqrt_dot); \
    } \

#define RW_MATH_VPU_NormalizeFastV2(ret, in_vec) \
    { \
        ::rw::math::vpu::VectorIntrinsic temp_one_over_rqrt_dot; \
        RW_MATH_VPU_ReciprocalSquareRootFastDotV2(temp_one_over_rqrt_dot, in_vec, in_vec); \
        RW_MATH_VPU_Mult(ret, in_vec, temp_one_over_rqrt_dot); \
    } \

#define RW_MATH_VPU_NormalizeEstimateV2(ret, in_vec) \
    { \
        ::rw::math::vpu::VectorIntrinsic temp_one_over_rqrt_dot; \
        RW_MATH_VPU_ReciprocalSquareRootEstimateDotV2(temp_one_over_rqrt_dot, in_vec, in_vec); \
        RW_MATH_VPU_Mult(ret, in_vec, temp_one_over_rqrt_dot); \
    } \

// NOTE the last several lines in this macro will zero the magnitude (ret_mag) if in_vec is zero
// (done elementwise)
#define RW_MATH_VPU_NormalizeWithMagnitudeV2(ret, ret_mag, in_vec) \
    { \
        ::rw::math::vpu::VectorIntrinsic temp_dot; \
        RW_MATH_VPU_DotV2(temp_dot, in_vec, in_vec); \
        ::rw::math::vpu::VectorIntrinsic one_over_rqrt; \
        RW_MATH_VPU_ReciprocalSquareRoot(one_over_rqrt, temp_dot); \
        ::rw::math::vpu::VectorIntrinsic result_mag; \
        RW_MATH_VPU_Mult(result_mag, temp_dot, one_over_rqrt); \
        RW_MATH_VPU_Mult(ret, in_vec, one_over_rqrt); \
        ::rw::math::vpu::VectorIntrinsic n_zero; \
        RW_MATH_VPU_GetZero(n_zero); \
        ::rw::math::vpu::VectorIntrinsic input_is_zero; \
        RW_MATH_VPU_IsEqual(input_is_zero, temp_dot, n_zero); \
        RW_MATH_VPU_Select(ret_mag, result_mag, n_zero, input_is_zero); \
    } \

// NOTE the last several lines in this macro will zero the magnitude (ret_mag) if in_vec is zero
// (done elementwise)
#define RW_MATH_VPU_NormalizeWithMagnitudeV3(ret, ret_mag, in_vec) \
    { \
        ::rw::math::vpu::VectorIntrinsic temp_dot; \
        RW_MATH_VPU_DotV3(temp_dot, in_vec, in_vec); \
        ::rw::math::vpu::VectorIntrinsic one_over_rqrt; \
        RW_MATH_VPU_ReciprocalSquareRoot(one_over_rqrt, temp_dot); \
        ::rw::math::vpu::VectorIntrinsic result_mag; \
        RW_MATH_VPU_Mult(result_mag, temp_dot, one_over_rqrt); \
        RW_MATH_VPU_Mult(ret, in_vec, one_over_rqrt); \
        ::rw::math::vpu::VectorIntrinsic n_zero; \
        RW_MATH_VPU_GetZero(n_zero); \
        ::rw::math::vpu::VectorIntrinsic input_is_zero; \
        RW_MATH_VPU_IsEqual(input_is_zero, temp_dot, n_zero); \
        RW_MATH_VPU_Select(ret_mag, result_mag, n_zero, input_is_zero); \
    } \

// NOTE the last several lines in this macro will zero the magnitude (ret_mag) if in_vec is zero
// (done elementwise)
#define RW_MATH_VPU_NormalizeWithMagnitudeV4(ret, ret_mag, in_vec) \
    { \
        ::rw::math::vpu::VectorIntrinsic temp_dot; \
        RW_MATH_VPU_DotV4(temp_dot, in_vec, in_vec); \
        ::rw::math::vpu::VectorIntrinsic one_over_rqrt; \
        RW_MATH_VPU_ReciprocalSquareRoot(one_over_rqrt, temp_dot); \
        ::rw::math::vpu::VectorIntrinsic result_mag; \
        RW_MATH_VPU_Mult(result_mag, temp_dot, one_over_rqrt); \
        RW_MATH_VPU_Mult(ret, in_vec, one_over_rqrt); \
        ::rw::math::vpu::VectorIntrinsic n_zero; \
        RW_MATH_VPU_GetZero(n_zero); \
        ::rw::math::vpu::VectorIntrinsic input_is_zero; \
        RW_MATH_VPU_IsEqual(input_is_zero, temp_dot, n_zero); \
        RW_MATH_VPU_Select(ret_mag, result_mag, n_zero, input_is_zero); \
    } \

/// ret = in_vec0 + (in_vec1 - in_vec0) * in_t
#define RW_MATH_VPU_Lerp(ret, in_vec0, in_vec1, in_t) \
    { \
        ::rw::math::vpu::VectorIntrinsic temp_lerp_v; \
        RW_MATH_VPU_Subtract(temp_lerp_v, in_vec1, in_vec0); \
        RW_MATH_VPU_MultAdd(ret, temp_lerp_v, in_t, in_vec0); \
    } \

//----------------------------------------------------------------------------
// _asmCross(): ret = in_vec0 x in_vec1 (x, y, z), as (a * b.yzx - a.yzx * b).yzx: three
// permutes, a multiply and a negative multiply-subtract
//----------------------------------------------------------------------------
#define RW_MATH_VPU_CrossV3(ret, in_vec0, in_vec1) \
    { \
        ::rw::math::vpu::VectorIntrinsic crossV2 = (::rw::math::vpu::VectorIntrinsic)__vpermwi(in_vec1, RWMATH_VPU_DETAIL_CreatePermuteImmediateControl(VectorAxisY, VectorAxisZ, VectorAxisX, VectorAxisW)); \
        ::rw::math::vpu::VectorIntrinsic crossV1 = (::rw::math::vpu::VectorIntrinsic)__vpermwi(in_vec0, RWMATH_VPU_DETAIL_CreatePermuteImmediateControl(VectorAxisY, VectorAxisZ, VectorAxisX, VectorAxisW)); \
        ::rw::math::vpu::VectorIntrinsic crossV3 = RWMATH_VPU_DETAIL_VecMul(in_vec0, crossV2); \
        crossV3 = RWMATH_VPU_DETAIL_VecNmsub(crossV1, in_vec1, crossV3); \
        ret = (::rw::math::vpu::VectorIntrinsic)__vpermwi(crossV3, RWMATH_VPU_DETAIL_CreatePermuteImmediateControl(VectorAxisY, VectorAxisZ, VectorAxisX, VectorAxisW)); \
    }

//----------------------------------------------------------------------------
// Transpose: the rows in_x..in_w become the columns of ret_x..ret_w
//----------------------------------------------------------------------------
#define RW_MATH_VPU_TransposeA4V4(ret_x, ret_y, ret_z, ret_w, in_x, in_y, in_z, in_w) \
    { \
        ::rw::math::vpu::VectorIntrinsic temp0 = RWMATH_VPU_DETAIL_VecMergeH(in_x, in_z); \
        ::rw::math::vpu::VectorIntrinsic temp1 = RWMATH_VPU_DETAIL_VecMergeH(in_y, in_w); \
        ::rw::math::vpu::VectorIntrinsic temp2 = RWMATH_VPU_DETAIL_VecMergeL(in_x, in_z); \
        ::rw::math::vpu::VectorIntrinsic temp3 = RWMATH_VPU_DETAIL_VecMergeL(in_y, in_w); \
        ret_x = (::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecMergeH(temp0, temp1); \
        ret_y = (::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecMergeL(temp0, temp1); \
        ret_z = (::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecMergeH(temp2, temp3); \
        ret_w = (::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecMergeL(temp2, temp3); \
    }

/// The 3x3 transpose: in_y is merged with itself where the 4x4 form has the w row.
#define RW_MATH_VPU_TransposeA3V3(ret_x, ret_y, ret_z, in_x, in_y, in_z) \
    { \
        ::rw::math::vpu::VectorIntrinsic temp0 = RWMATH_VPU_DETAIL_VecMergeH(in_x, in_z); \
        ::rw::math::vpu::VectorIntrinsic temp1 = RWMATH_VPU_DETAIL_VecMergeH(in_y, in_y/*dummy arg*/); \
        ::rw::math::vpu::VectorIntrinsic temp2 = RWMATH_VPU_DETAIL_VecMergeL(in_x, in_z); \
        ::rw::math::vpu::VectorIntrinsic temp3 = RWMATH_VPU_DETAIL_VecMergeL(in_y, in_y/*dummy arg*/); \
        ret_x = (::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecMergeH(temp0, temp1); \
        ret_y = (::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecMergeL(temp0, temp1); \
        ret_z = (::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecMergeH(temp2, temp3); \
    } \

//----------------------------------------------------------------------------
// InverseA3V3: ret_x..ret_z = the inverse of the 3x3 matrix with rows in_x..in_z, ret_d = its
// determinant: the cross products of the row pairs (the cofactors), transposed and divided by the
// determinant, x . (y x z)
//----------------------------------------------------------------------------
#define RW_MATH_VPU_InverseA3V3(ret_d, ret_x, ret_y, ret_z, in_x, in_y, in_z) \
    { \
        ::rw::math::vpu::VectorIntrinsic temp_inverse_crossYZ; \
        ::rw::math::vpu::VectorIntrinsic temp_inverse_crossZX; \
        ::rw::math::vpu::VectorIntrinsic temp_inverse_crossXY; \
        RW_MATH_VPU_CrossV3(temp_inverse_crossYZ, in_y, in_z); \
        RW_MATH_VPU_CrossV3(temp_inverse_crossZX, in_z, in_x); \
        RW_MATH_VPU_CrossV3(temp_inverse_crossXY, in_x, in_y); \
        RW_MATH_VPU_DotV3(ret_d, in_x, temp_inverse_crossYZ); \
        ::rw::math::vpu::VectorIntrinsic temp_inverse_x; \
        ::rw::math::vpu::VectorIntrinsic temp_inverse_y; \
        ::rw::math::vpu::VectorIntrinsic temp_inverse_z; \
        RW_MATH_VPU_TransposeA3V3(temp_inverse_x, temp_inverse_y, temp_inverse_z, temp_inverse_crossYZ, temp_inverse_crossZX, temp_inverse_crossXY); \
        RW_MATH_VPU_DivideAxisA3_I(ret_x, ret_y, ret_z, temp_inverse_x, temp_inverse_y, temp_inverse_z, ret_d, VectorAxisX); \
    } \

/// ret = the x elements of the rows in_x, in_y, in_z: (in_x.x, in_y.x, in_z.x, in_y.y)
#define RW_MATH_VPU_ExtractXElementsAsVectorA3V3(ret, in_x, in_y, in_z) \
    { \
        ::rw::math::vpu::VectorIntrinsic temp0 = RWMATH_VPU_DETAIL_VecMergeH(in_x, in_z); \
        ret = (::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecMergeH(temp0, in_y); \
    } \

/// ret = the y elements of the rows in_x, in_y, in_z: (in_x.y, in_y.y, in_z.y, in_y.y)
#define RW_MATH_VPU_ExtractYElementsAsVectorA3V3(ret, in_x, in_y, in_z) \
    { \
        ::rw::math::vpu::VectorIntrinsic temp0 = RWMATH_VPU_DETAIL_VecMergeH(in_x, in_z); \
        ::rw::math::vpu::VectorIntrinsic temp1 = RWMATH_VPU_DETAIL_VecMergeH(in_y, in_y); \
        ret = (::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecMergeL(temp0, temp1); \
    } \

/// ret = the z elements of the rows in_x, in_y, in_z: (in_x.z, in_y.z, in_z.z, in_y.z)
#define RW_MATH_VPU_ExtractZElementsAsVectorA3V3(ret, in_x, in_y, in_z) \
    { \
        ::rw::math::vpu::VectorIntrinsic temp2 = RWMATH_VPU_DETAIL_VecMergeL(in_x, in_z); \
        ::rw::math::vpu::VectorIntrinsic temp3 = RWMATH_VPU_DETAIL_VecMergeL(in_y, in_y); \
        ret = (::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecMergeH(temp2, temp3); \
    } \

/// ret = the x elements of the rows in_x, in_y, in_z, in_w (column 0 of the 4x4 matrix)
#define RW_MATH_VPU_ExtractXElementsAsVectorA4V4(ret, in_x, in_y, in_z, in_w) \
    { \
        ::rw::math::vpu::VectorIntrinsic temp0 = RWMATH_VPU_DETAIL_VecMergeH(in_x, in_z); \
        ::rw::math::vpu::VectorIntrinsic temp1 = RWMATH_VPU_DETAIL_VecMergeH(in_y, in_w); \
        ret = (::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecMergeH(temp0, temp1); \
    } \

/// ret = the y elements of the rows in_x, in_y, in_z, in_w (column 1)
#define RW_MATH_VPU_ExtractYElementsAsVectorA4V4(ret, in_x, in_y, in_z, in_w) \
    { \
        ::rw::math::vpu::VectorIntrinsic temp0 = RWMATH_VPU_DETAIL_VecMergeH(in_x, in_z); \
        ::rw::math::vpu::VectorIntrinsic temp1 = RWMATH_VPU_DETAIL_VecMergeH(in_y, in_w); \
        ret = (::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecMergeL(temp0, temp1); \
    } \

/// ret = the z elements of the rows in_x, in_y, in_z, in_w (column 2)
#define RW_MATH_VPU_ExtractZElementsAsVectorA4V4(ret, in_x, in_y, in_z, in_w) \
    { \
        ::rw::math::vpu::VectorIntrinsic temp2 = RWMATH_VPU_DETAIL_VecMergeL(in_x, in_z); \
        ::rw::math::vpu::VectorIntrinsic temp3 = RWMATH_VPU_DETAIL_VecMergeL(in_y, in_w); \
        ret = (::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecMergeH(temp2, temp3); \
    } \

/// ret = the w elements of the rows in_x, in_y, in_z, in_w (column 3)
#define RW_MATH_VPU_ExtractWElementsAsVectorA4V4(ret, in_x, in_y, in_z, in_w) \
    { \
        ::rw::math::vpu::VectorIntrinsic temp2 = RWMATH_VPU_DETAIL_VecMergeL(in_x, in_z); \
        ::rw::math::vpu::VectorIntrinsic temp3 = RWMATH_VPU_DETAIL_VecMergeL(in_y, in_w); \
        ret = (::rw::math::vpu::VectorIntrinsic)RWMATH_VPU_DETAIL_VecMergeL(temp2, temp3); \
    } \

//----------------------------------------------------------------------------
// MatrixFromQuaternion: ret_x..ret_z = the rows of the rotation of the unit quaternion in_q.
// With q scaled by sqrt(2) the products of its elements are the 2 * qi * qj terms of the matrix:
// the diagonal is 1 - 2(qj^2 + qk^2), the other elements 2(qi qj -/+ w qk).
//----------------------------------------------------------------------------
#define RW_MATH_VPU_MatrixFromQuaternion(ret_x, ret_y, ret_z, in_q) \
    { \
        ::rw::math::vpu::VectorIntrinsic sqrt2s; \
        RW_MATH_VPU_GetSqrt2s(sqrt2s); \
        ::rw::math::vpu::VectorIntrinsic scaled_q = RWMATH_VPU_DETAIL_VecMul(sqrt2s, in_q); \
        ::rw::math::vpu::VectorIntrinsic halves; \
        RW_MATH_VPU_GetHalves(halves); \
        ::rw::math::vpu::VectorIntrinsic neg_qq = RWMATH_VPU_DETAIL_VecNmsub(scaled_q, scaled_q, halves); \
        ::rw::math::vpu::VectorIntrinsic scaled_q_yzx = __vpermwi(scaled_q, RWMATH_VPU_DETAIL_CreatePermuteImmediateControl(VectorAxisY, VectorAxisZ, VectorAxisX, VectorAxisX)); \
        ::rw::math::vpu::VectorIntrinsic xy_yz_zx = RWMATH_VPU_DETAIL_VecMul(scaled_q, scaled_q_yzx); \
        ::rw::math::vpu::VectorIntrinsic scaled_q_zxy = __vpermwi(scaled_q, RWMATH_VPU_DETAIL_CreatePermuteImmediateControl(VectorAxisZ, VectorAxisX, VectorAxisY, VectorAxisX)); \
        ::rw::math::vpu::VectorIntrinsic scaled_q_w; \
        RW_MATH_VPU_Splat_I(scaled_q_w, scaled_q, VectorAxisW); \
        ::rw::math::vpu::VectorIntrinsic wz_wx_wy = RWMATH_VPU_DETAIL_VecMul(scaled_q_w, scaled_q_zxy); \
        /* addVec = (xy + wz, yz + wx, zx + wy), subVec = (xy - wz, yz - wx, zx - wy) */ \
        ::rw::math::vpu::VectorIntrinsic addVec = RW_MATH_VPU_Add_R(xy_yz_zx, wz_wx_wy); \
        ::rw::math::vpu::VectorIntrinsic subVec = RW_MATH_VPU_Subtract_R(xy_yz_zx, wz_wx_wy); \
        /* diagonalValues = (neg_xx + neg_yy, neg_yy + neg_zz, neg_zz + neg_xx) */ \
        ::rw::math::vpu::VectorIntrinsic neg_yy_zz_xx = __vpermwi(neg_qq, RWMATH_VPU_DETAIL_CreatePermuteImmediateControl(VectorAxisY, VectorAxisZ, VectorAxisX, VectorAxisX)); \
        ::rw::math::vpu::VectorIntrinsic diagonalValues = RW_MATH_VPU_Add_R(neg_qq, neg_yy_zz_xx); \
        RW_MATH_VPU_CreateVectorAxisA3_I(ret_x, /*(neg_yy+neg_zz)*/ diagonalValues, VectorAxisY, /*(xy+wz)*/ addVec, VectorAxisX, /*(zx-wy)*/ subVec, VectorAxisZ); \
        RW_MATH_VPU_CreateVectorAxisA3_I(ret_y, /*(xy-wz)*/ subVec, VectorAxisX, /*(neg_zz+neg_xx)*/ diagonalValues, VectorAxisZ, /*(yz+wx)*/ addVec, VectorAxisY); \
        RW_MATH_VPU_CreateVectorAxisA3_I(ret_z, /*(zx+wy)*/ addVec, VectorAxisZ, /*(yz-wx)*/ subVec, VectorAxisY, /*(neg_xx+neg_yy)*/ diagonalValues, VectorAxisX); \
    }

namespace detail {

/**
  \brief A vector with f0 in every element (RW_MATH_VPU_CreateVectorV1 as a function: f0 goes
         through memory, stored in the first word of a zero-initialized vector that is loaded and
         splatted; the aggregate initializer clears the other words with integer stores, as the
         binary does).
*/
// 0x827EEBB8
inline __vector4 macro_impl_asmCreateVector(float f0)
{
    __vector4 RW_MATH_VPU_CreateVectorV1_v = { f0 };
    return __vspltw(RW_MATH_VPU_CreateVectorV1_v, 0);
}

} // namespace detail
} // namespace vpu
} // namespace math
} // namespace rw

#endif // RW_MATH_VPU_DETAIL_XBOX2_VECTOR_INTRINSIC_OPERATION_MACROS_H
