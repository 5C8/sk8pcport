// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The arithmetic and comparison operators of VecFloat, VecFloatRef<INDEX>, VecFloatRefIndex and
/// float, in every combination.
///
/// Written as the reference (RenderWare math vpu/detail/vec_float_operation_inline.h): the 1.04 file
/// has the same functions in the same order (its PDB line numbers are the reference's less four).
/// An element reference is splatted to all four elements first, so every operation works on whole
/// vectors; a comparison is true when it holds for all four elements (the CR6 field of the
/// record-form vector compare). Two forms of this version differ from the reference: a float operand
/// is written to a zeroed vector and splatted (RW_MATH_VPU_CreateVectorV1, not the lvlx load of
/// RW_MATH_VPU_CreateVectorV1_FromMemory), and float + - / VecFloat is computed on the FPU,
/// VecFloat(a op b.GetFloat()).

#ifndef RW_MATH_VPU_DETAIL_VEC_FLOAT_OPERATION_INLINE_H
#define RW_MATH_VPU_DETAIL_VEC_FLOAT_OPERATION_INLINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/detail/vec_float_type_inline.h"

namespace rw {
namespace math {
namespace vpu {

// 0x82881330: operator==<0,0> (0x82881368 <2,2>)
template<VectorAxis INDEX1, VectorAxis INDEX2>
inline bool operator==(VecFloatRef<INDEX1> a, VecFloatRef<INDEX2> b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX1);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX2);
    bool ret;
    RW_MATH_VPU_IsEqualV4(ret, aVF, bVF);
    return ret;
}

inline bool operator==(VecFloatRefIndex::InParam a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    bool ret;
    RW_MATH_VPU_IsEqualV4(ret, aVF, bVF);
    return ret;
}

// 0x82964688
inline bool operator==(VecFloat::InParam a, VecFloat::InParam b)
{
    bool ret;
    RW_MATH_VPU_IsEqualV4(ret, a.mV, b.mV);
    return ret;
}

template<VectorAxis INDEX>
inline bool operator==(VecFloat::InParam a, VecFloatRef<INDEX> b)
{
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX);
    bool ret;
    RW_MATH_VPU_IsEqualV4(ret, a.mV, bVF);
    return ret;
}

// 0x83433638: operator==<0>
template<VectorAxis INDEX>
inline bool operator==(VecFloatRef<INDEX> a, VecFloat::InParam b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX);
    bool ret;
    RW_MATH_VPU_IsEqualV4(ret, aVF, b.mV);
    return ret;
}

template<VectorAxis INDEX>
inline bool operator==(VecFloatRefIndex::InParam a, VecFloatRef<INDEX> b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX);
    bool ret;
    RW_MATH_VPU_IsEqualV4(ret, aVF, bVF);
    return ret;
}

template<VectorAxis INDEX>
inline bool operator==(VecFloatRef<INDEX> a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    bool ret;
    RW_MATH_VPU_IsEqualV4(ret, aVF, bVF);
    return ret;
}

inline bool operator==(VecFloat::InParam a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    bool ret;
    RW_MATH_VPU_IsEqualV4(ret, a.mV, bVF);
    return ret;
}

inline bool operator==(VecFloatRefIndex::InParam a, VecFloat::InParam b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    bool ret;
    RW_MATH_VPU_IsEqualV4(ret, aVF, b.mV);
    return ret;
}

template<VectorAxis INDEX>
inline bool operator==(const float& a, VecFloatRef<INDEX> b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_CreateVectorV1(aVF, a);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX);
    bool ret;
    RW_MATH_VPU_IsEqualV4(ret, aVF, bVF);
    return ret;
}

inline bool operator==(const float& a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_CreateVectorV1(aVF, a);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    bool ret;
    RW_MATH_VPU_IsEqualV4(ret, aVF, bVF);
    return ret;
}

inline bool operator==(const float& a, VecFloat::InParam b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_CreateVectorV1(aVF, a);
    bool ret;
    RW_MATH_VPU_IsEqualV4(ret, aVF, b.mV);
    return ret;
}

// 0x828C9B10: operator==<0> (0x828C9B68 <1>, 0x828C9BC0 <2>)
template<VectorAxis INDEX>
inline bool operator==(VecFloatRef<INDEX> a, const float& b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX);
    VectorIntrinsic bVF;
    RW_MATH_VPU_CreateVectorV1(bVF, b);
    bool ret;
    RW_MATH_VPU_IsEqualV4(ret, aVF, bVF);
    return ret;
}

inline bool operator==(VecFloatRefIndex::InParam a, const float& b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    VectorIntrinsic bVF;
    RW_MATH_VPU_CreateVectorV1(bVF, b);
    bool ret;
    RW_MATH_VPU_IsEqualV4(ret, aVF, bVF);
    return ret;
}

// 0x82AC8988
inline bool operator==(VecFloat::InParam a, const float& b)
{
    VectorIntrinsic bVF;
    RW_MATH_VPU_CreateVectorV1(bVF, b);
    bool ret;
    RW_MATH_VPU_IsEqualV4(ret, a.mV, bVF);
    return ret;
}

// operator!=

template<VectorAxis INDEX1, VectorAxis INDEX2>
inline bool operator!=(VecFloatRef<INDEX1> a, VecFloatRef<INDEX2> b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX1);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX2);
    bool ret;
    RW_MATH_VPU_IsEqualV4(ret, aVF, bVF);
    return !ret;
}

inline bool operator!=(VecFloatRefIndex::InParam a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    bool ret;
    RW_MATH_VPU_IsEqualV4(ret, aVF, bVF);
    return !ret;
}

// 0x829646A8
inline bool operator!=(VecFloat::InParam a, VecFloat::InParam b)
{
    bool ret;
    RW_MATH_VPU_IsEqualV4(ret, a.mV, b.mV);
    return !ret;
}

template<VectorAxis INDEX>
inline bool operator!=(VecFloat::InParam a, VecFloatRef<INDEX> b)
{
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX);
    bool ret;
    RW_MATH_VPU_IsEqualV4(ret, a.mV, bVF);
    return !ret;
}

template<VectorAxis INDEX>
inline bool operator!=(VecFloatRef<INDEX> a, VecFloat::InParam b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX);
    bool ret;
    RW_MATH_VPU_IsEqualV4(ret, aVF, b.mV);
    return !ret;
}

template<VectorAxis INDEX>
inline bool operator!=(VecFloatRefIndex::InParam a, VecFloatRef<INDEX> b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX);
    bool ret;
    RW_MATH_VPU_IsEqualV4(ret, aVF, bVF);
    return !ret;
}

template<VectorAxis INDEX>
inline bool operator!=(VecFloatRef<INDEX> a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    bool ret;
    RW_MATH_VPU_IsEqualV4(ret, aVF, bVF);
    return !ret;
}

inline bool operator!=(VecFloat::InParam a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    bool ret;
    RW_MATH_VPU_IsEqualV4(ret, a.mV, bVF);
    return !ret;
}

inline bool operator!=(VecFloatRefIndex::InParam a, VecFloat::InParam b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    bool ret;
    RW_MATH_VPU_IsEqualV4(ret, aVF, b.mV);
    return !ret;
}

template<VectorAxis INDEX>
inline bool operator!=(const float& a, VecFloatRef<INDEX> b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_CreateVectorV1(aVF, a);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX);
    bool ret;
    RW_MATH_VPU_IsEqualV4(ret, aVF, bVF);
    return !ret;
}

inline bool operator!=(const float& a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_CreateVectorV1(aVF, a);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    bool ret;
    RW_MATH_VPU_IsEqualV4(ret, aVF, bVF);
    return !ret;
}

inline bool operator!=(const float& a, VecFloat::InParam b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_CreateVectorV1(aVF, a);
    bool ret;
    RW_MATH_VPU_IsEqualV4(ret, aVF, b.mV);
    return !ret;
}

// 0x82BF09E8: operator!=<0> (0x82BF0A48 <1>, 0x82BF0AA8 <2>)
template<VectorAxis INDEX>
inline bool operator!=(VecFloatRef<INDEX> a, const float& b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX);
    VectorIntrinsic bVF;
    RW_MATH_VPU_CreateVectorV1(bVF, b);
    bool ret;
    RW_MATH_VPU_IsEqualV4(ret, aVF, bVF);
    return !ret;
}

// 0x834397A8
inline bool operator!=(VecFloatRefIndex::InParam a, const float& b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    VectorIntrinsic bVF;
    RW_MATH_VPU_CreateVectorV1(bVF, b);
    bool ret;
    RW_MATH_VPU_IsEqualV4(ret, aVF, bVF);
    return !ret;
}

// 0x82AC89D8
inline bool operator!=(VecFloat::InParam a, const float& b)
{
    VectorIntrinsic bVF;
    RW_MATH_VPU_CreateVectorV1(bVF, b);
    bool ret;
    RW_MATH_VPU_IsEqualV4(ret, a.mV, bVF);
    return !ret;
}

// operator >

// 0x827FD0F8: operator><0,0> (0x827FD130 <1,1>, 0x827FD168 <2,2>, 0x82D8D940 <0,1>,
// 0x82D8D978 <0,2>, 0x82D8DA98 <1,2>)
template<VectorAxis INDEX1, VectorAxis INDEX2>
inline bool operator>(VecFloatRef<INDEX1> a, VecFloatRef<INDEX2> b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX1);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX2);
    bool ret;
    RW_MATH_VPU_Scalar_IsGreater(ret, aVF, bVF);
    return ret;
}

// 0x82E477B8
inline bool operator>(VecFloatRefIndex::InParam a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    bool ret;
    RW_MATH_VPU_Scalar_IsGreater(ret, aVF, bVF);
    return ret;
}

// 0x827EF200
inline bool operator>(VecFloat::InParam a, VecFloat::InParam b)
{
    bool result;
    RW_MATH_VPU_Scalar_IsGreater(result, a.mV, b.mV);
    return result;
}

// 0x82D8D130: operator><1>
template<VectorAxis INDEX>
inline bool operator>(VecFloat::InParam a, VecFloatRef<INDEX> b)
{
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX);
    bool ret;
    RW_MATH_VPU_Scalar_IsGreater(ret, a.mV, bVF);
    return ret;
}

// 0x82965F70: operator><1> (0x82AC9A10 <0>, 0x82AC9A38 <2>)
template<VectorAxis INDEX>
inline bool operator>(VecFloatRef<INDEX> a, VecFloat::InParam b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX);
    bool ret;
    RW_MATH_VPU_Scalar_IsGreater(ret, aVF, b.mV);
    return ret;
}

template<VectorAxis INDEX>
inline bool operator>(VecFloatRefIndex::InParam a, VecFloatRef<INDEX> b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX);
    bool ret;
    RW_MATH_VPU_Scalar_IsGreater(ret, aVF, bVF);
    return ret;
}

template<VectorAxis INDEX>
inline bool operator>(VecFloatRef<INDEX> a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    bool ret;
    RW_MATH_VPU_Scalar_IsGreater(ret, aVF, bVF);
    return ret;
}

inline bool operator>(VecFloat::InParam a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    bool ret;
    RW_MATH_VPU_Scalar_IsGreater(ret, a.mV, bVF);
    return ret;
}

inline bool operator>(VecFloatRefIndex::InParam a, VecFloat::InParam b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    bool ret;
    RW_MATH_VPU_Scalar_IsGreater(ret, aVF, b.mV);
    return ret;
}

template<VectorAxis INDEX>
inline bool operator>(const float& a, VecFloatRef<INDEX> b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_CreateVectorV1(aVF, a);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX);
    bool ret;
    RW_MATH_VPU_Scalar_IsGreater(ret, aVF, bVF);
    return ret;
}

// 0x82AC8A30
inline bool operator>(const float& a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_CreateVectorV1(aVF, a);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    bool ret;
    RW_MATH_VPU_Scalar_IsGreater(ret, aVF, bVF);
    return ret;
}

// 0x82AC8AA0
inline bool operator>(const float& a, VecFloat::InParam b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_CreateVectorV1(aVF, a);
    bool ret;
    RW_MATH_VPU_Scalar_IsGreater(ret, aVF, b.mV);
    return ret;
}

// 0x8296E2F8: operator><1> (0x82DF3EC8 <0>, 0x82DF3F20 <2>, 0x82EEE648 <3>)
template<VectorAxis INDEX>
inline bool operator>(VecFloatRef<INDEX> a, const float& b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX);
    VectorIntrinsic bVF;
    RW_MATH_VPU_CreateVectorV1(bVF, b);
    bool ret;
    RW_MATH_VPU_Scalar_IsGreater(ret, aVF, bVF);
    return ret;
}

// 0x834167D0
inline bool operator>(VecFloatRefIndex::InParam a, const float& b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    VectorIntrinsic bVF;
    RW_MATH_VPU_CreateVectorV1(bVF, b);
    bool ret;
    RW_MATH_VPU_Scalar_IsGreater(ret, aVF, bVF);
    return ret;
}

// 0x827EF220
inline bool operator>(VecFloat::InParam a, const float& b)
{
    VectorIntrinsic bVF;
    RW_MATH_VPU_CreateVectorV1(bVF, b);
    bool ret;
    RW_MATH_VPU_Scalar_IsGreater(ret, a.mV, bVF);
    return ret;
}

// operator <

// 0x827FD050: operator<<0,0> (0x827FD088 <1,1>, 0x827FD0C0 <2,2>, 0x82AC9A60 <0,1>,
// 0x82AC9A98 <0,2>, 0x82AC9AD0 <1,2>, 0x82ACDF88 <2,1>)
template<VectorAxis INDEX1, VectorAxis INDEX2>
inline bool operator<(VecFloatRef<INDEX1> a, VecFloatRef<INDEX2> b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX1);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX2);
    bool ret;
    RW_MATH_VPU_Scalar_IsLess(ret, aVF, bVF);
    return ret;
}

// 0x82E47818
inline bool operator<(VecFloatRefIndex::InParam a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    bool ret;
    RW_MATH_VPU_Scalar_IsLess(ret, aVF, bVF);
    return ret;
}

// 0x827EF270
inline bool operator<(VecFloat::InParam a, VecFloat::InParam b)
{
    bool result;
    RW_MATH_VPU_Scalar_IsLess(result, a.mV, b.mV);
    return result;
}

template<VectorAxis INDEX>
inline bool operator<(VecFloat::InParam a, VecFloatRef<INDEX> b)
{
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX);
    bool ret;
    RW_MATH_VPU_Scalar_IsLess(ret, a.mV, bVF);
    return ret;
}

// 0x8296E3A8: operator<<1> (0x82DF40C8 <3>, 0x830A5400 <0>)
template<VectorAxis INDEX>
inline bool operator<(VecFloatRef<INDEX> a, VecFloat::InParam b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX);
    bool ret;
    RW_MATH_VPU_Scalar_IsLess(ret, aVF, b.mV);
    return ret;
}

template<VectorAxis INDEX>
inline bool operator<(VecFloatRefIndex::InParam a, VecFloatRef<INDEX> b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX);
    bool ret;
    RW_MATH_VPU_Scalar_IsLess(ret, aVF, bVF);
    return ret;
}

template<VectorAxis INDEX>
inline bool operator<(VecFloatRef<INDEX> a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    bool ret;
    RW_MATH_VPU_Scalar_IsLess(ret, aVF, bVF);
    return ret;
}

inline bool operator<(VecFloat::InParam a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    bool ret;
    RW_MATH_VPU_Scalar_IsLess(ret, a.mV, bVF);
    return ret;
}

inline bool operator<(VecFloatRefIndex::InParam a, VecFloat::InParam b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    bool ret;
    RW_MATH_VPU_Scalar_IsLess(ret, aVF, b.mV);
    return ret;
}

// 0x82A7DBA0: operator<<1> (0x82A7DED8 <0>)
template<VectorAxis INDEX>
inline bool operator<(const float& a, VecFloatRef<INDEX> b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_CreateVectorV1(aVF, a);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX);
    bool ret;
    RW_MATH_VPU_Scalar_IsLess(ret, aVF, bVF);
    return ret;
}

// 0x82AC8AF0
inline bool operator<(const float& a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_CreateVectorV1(aVF, a);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    bool ret;
    RW_MATH_VPU_Scalar_IsLess(ret, aVF, bVF);
    return ret;
}

// 0x829646D0
inline bool operator<(const float& a, VecFloat::InParam b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_CreateVectorV1(aVF, a);
    bool ret;
    RW_MATH_VPU_Scalar_IsLess(ret, aVF, b.mV);
    return ret;
}

// 0x8296E350: operator<<1> (0x82DF3F78 <0>, 0x82DF40F0 <2>, 0x82F4C008 <3>)
template<VectorAxis INDEX>
inline bool operator<(VecFloatRef<INDEX> a, const float& b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX);
    VectorIntrinsic bVF;
    RW_MATH_VPU_CreateVectorV1(bVF, b);
    bool ret;
    RW_MATH_VPU_Scalar_IsLess(ret, aVF, bVF);
    return ret;
}

inline bool operator<(VecFloatRefIndex::InParam a, const float& b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    VectorIntrinsic bVF;
    RW_MATH_VPU_CreateVectorV1(bVF, b);
    bool ret;
    RW_MATH_VPU_Scalar_IsLess(ret, aVF, bVF);
    return ret;
}

// 0x827EF290
inline bool operator<(VecFloat::InParam a, const float& b)
{
    VectorIntrinsic bVF;
    RW_MATH_VPU_CreateVectorV1(bVF, b);
    bool ret;
    RW_MATH_VPU_Scalar_IsLess(ret, a.mV, bVF);
    return ret;
}

// operator >=

template<VectorAxis INDEX1, VectorAxis INDEX2>
inline bool operator>=(VecFloatRef<INDEX1> a, VecFloatRef<INDEX2> b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX1);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX2);
    bool ret;
    RW_MATH_VPU_Scalar_IsGreaterEqual(ret, aVF, bVF);
    return ret;
}

inline bool operator>=(VecFloatRefIndex::InParam a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    bool ret;
    RW_MATH_VPU_Scalar_IsGreaterEqual(ret, aVF, bVF);
    return ret;
}

// 0x829072A8
inline bool operator>=(VecFloat::InParam a, VecFloat::InParam b)
{
    bool result;
    RW_MATH_VPU_Scalar_IsGreaterEqual(result, a.mV, b.mV);
    return result;
}

template<VectorAxis INDEX>
inline bool operator>=(VecFloat::InParam a, VecFloatRef<INDEX> b)
{
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX);
    bool ret;
    RW_MATH_VPU_Scalar_IsGreaterEqual(ret, a.mV, bVF);
    return ret;
}

// 0x829661A8: operator>=<0> (0x829661D0 <2>)
template<VectorAxis INDEX>
inline bool operator>=(VecFloatRef<INDEX> a, VecFloat::InParam b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX);
    bool ret;
    RW_MATH_VPU_Scalar_IsGreaterEqual(ret, aVF, b.mV);
    return ret;
}

template<VectorAxis INDEX>
inline bool operator>=(VecFloatRefIndex::InParam a, VecFloatRef<INDEX> b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX);
    bool ret;
    RW_MATH_VPU_Scalar_IsGreaterEqual(ret, aVF, bVF);
    return ret;
}

template<VectorAxis INDEX>
inline bool operator>=(VecFloatRef<INDEX> a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    bool ret;
    RW_MATH_VPU_Scalar_IsGreaterEqual(ret, aVF, bVF);
    return ret;
}

// 0x83416828
inline bool operator>=(VecFloat::InParam a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    bool ret;
    RW_MATH_VPU_Scalar_IsGreaterEqual(ret, a.mV, bVF);
    return ret;
}

inline bool operator>=(VecFloatRefIndex::InParam a, VecFloat::InParam b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    bool ret;
    RW_MATH_VPU_Scalar_IsGreaterEqual(ret, aVF, b.mV);
    return ret;
}

template<VectorAxis INDEX>
inline bool operator>=(const float& a, VecFloatRef<INDEX> b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_CreateVectorV1(aVF, a);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX);
    bool ret;
    RW_MATH_VPU_Scalar_IsGreaterEqual(ret, aVF, bVF);
    return ret;
}

inline bool operator>=(const float& a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_CreateVectorV1(aVF, a);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    bool ret;
    RW_MATH_VPU_Scalar_IsGreaterEqual(ret, aVF, bVF);
    return ret;
}

// 0x82B21E50
inline bool operator>=(const float& a, VecFloat::InParam b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_CreateVectorV1(aVF, a);
    bool ret;
    RW_MATH_VPU_Scalar_IsGreaterEqual(ret, aVF, b.mV);
    return ret;
}

// 0x82A1BE60: operator>=<3> (0x82EEDA68 <1>, 0x82EEE7D0 <0>, 0x82EEE828 <2>)
template<VectorAxis INDEX>
inline bool operator>=(VecFloatRef<INDEX> a, const float& b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX);
    VectorIntrinsic bVF;
    RW_MATH_VPU_CreateVectorV1(bVF, b);
    bool ret;
    RW_MATH_VPU_Scalar_IsGreaterEqual(ret, aVF, bVF);
    return ret;
}

inline bool operator>=(VecFloatRefIndex::InParam a, const float& b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    VectorIntrinsic bVF;
    RW_MATH_VPU_CreateVectorV1(bVF, b);
    bool ret;
    RW_MATH_VPU_Scalar_IsGreaterEqual(ret, aVF, bVF);
    return ret;
}

// 0x82AC8B60
inline bool operator>=(VecFloat::InParam a, const float& b)
{
    VectorIntrinsic bVF;
    RW_MATH_VPU_CreateVectorV1(bVF, b);
    bool ret;
    RW_MATH_VPU_Scalar_IsGreaterEqual(ret, a.mV, bVF);
    return ret;
}

// operator <=

template<VectorAxis INDEX1, VectorAxis INDEX2>
inline bool operator<=(VecFloatRef<INDEX1> a, VecFloatRef<INDEX2> b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX1);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX2);
    bool ret;
    RW_MATH_VPU_Scalar_IsLessEqual(ret, aVF, bVF);
    return ret;
}

inline bool operator<=(VecFloatRefIndex::InParam a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    bool ret;
    RW_MATH_VPU_Scalar_IsLessEqual(ret, aVF, bVF);
    return ret;
}

// 0x82AC8BB0
inline bool operator<=(VecFloat::InParam a, VecFloat::InParam b)
{
    bool result;
    RW_MATH_VPU_Scalar_IsLessEqual(result, a.mV, b.mV);
    return result;
}

template<VectorAxis INDEX>
inline bool operator<=(VecFloat::InParam a, VecFloatRef<INDEX> b)
{
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX);
    bool ret;
    RW_MATH_VPU_Scalar_IsLessEqual(ret, a.mV, bVF);
    return ret;
}

// 0x829661F8: operator<=<2> (0x82DF3B30 <0>, 0x82DF4148 <1>)
template<VectorAxis INDEX>
inline bool operator<=(VecFloatRef<INDEX> a, VecFloat::InParam b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX);
    bool ret;
    RW_MATH_VPU_Scalar_IsLessEqual(ret, aVF, b.mV);
    return ret;
}

template<VectorAxis INDEX>
inline bool operator<=(VecFloatRefIndex::InParam a, VecFloatRef<INDEX> b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX);
    bool ret;
    RW_MATH_VPU_Scalar_IsLessEqual(ret, aVF, bVF);
    return ret;
}

template<VectorAxis INDEX>
inline bool operator<=(VecFloatRef<INDEX> a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    bool ret;
    RW_MATH_VPU_Scalar_IsLessEqual(ret, aVF, bVF);
    return ret;
}

inline bool operator<=(VecFloat::InParam a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    bool ret;
    RW_MATH_VPU_Scalar_IsLessEqual(ret, a.mV, bVF);
    return ret;
}

inline bool operator<=(VecFloatRefIndex::InParam a, VecFloat::InParam b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    bool ret;
    RW_MATH_VPU_Scalar_IsLessEqual(ret, aVF, b.mV);
    return ret;
}

template<VectorAxis INDEX>
inline bool operator<=(const float& a, VecFloatRef<INDEX> b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_CreateVectorV1(aVF, a);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX);
    bool ret;
    RW_MATH_VPU_Scalar_IsLessEqual(ret, aVF, bVF);
    return ret;
}

inline bool operator<=(const float& a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_CreateVectorV1(aVF, a);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    bool ret;
    RW_MATH_VPU_Scalar_IsLessEqual(ret, aVF, bVF);
    return ret;
}

inline bool operator<=(const float& a, VecFloat::InParam b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_CreateVectorV1(aVF, a);
    bool ret;
    RW_MATH_VPU_Scalar_IsLessEqual(ret, aVF, b.mV);
    return ret;
}

// 0x82D0E4D0: operator<=<1> (0x83791478 <3>)
template<VectorAxis INDEX>
inline bool operator<=(VecFloatRef<INDEX> a, const float& b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX);
    VectorIntrinsic bVF;
    RW_MATH_VPU_CreateVectorV1(bVF, b);
    bool ret;
    RW_MATH_VPU_Scalar_IsLessEqual(ret, aVF, bVF);
    return ret;
}

inline bool operator<=(VecFloatRefIndex::InParam a, const float& b)
{
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    VectorIntrinsic bVF;
    RW_MATH_VPU_CreateVectorV1(bVF, b);
    bool ret;
    RW_MATH_VPU_Scalar_IsLessEqual(ret, aVF, bVF);
    return ret;
}

// 0x829E6D50
inline bool operator<=(VecFloat::InParam a, const float& b)
{
    VectorIntrinsic bVF;
    RW_MATH_VPU_CreateVectorV1(bVF, b);
    bool ret;
    RW_MATH_VPU_Scalar_IsLessEqual(ret, a.mV, bVF);
    return ret;
}

// operator -

// 0x827EF2E0
inline VecFloat operator - (VecFloat::InParam a)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Negate(ret, a.mV);
    return VecFloat(ret);
}

// 0x828463E8: operator-<0> (0x82966158 <1>, 0x82966180 <2>)
template<VectorAxis INDEX>
inline VecFloat operator - (VecFloatRef<INDEX> a)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX);
    RW_MATH_VPU_Negate(ret, aVF);
    return VecFloat(ret);
}

// 0x82964720
inline VecFloat operator - (VecFloatRefIndex::InParam a)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    RW_MATH_VPU_Negate(ret, aVF);
    return VecFloat(ret);
}

//----------------------------------------------------------------------------
// operator +=
//----------------------------------------------------------------------------
// 0x82964760
inline VecFloat& operator += (VecFloat& a, VecFloat::InParam b)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Add(ret, a.mV, b.mV);
    const_cast<VectorIntrinsic&>(a.mV) = ret;
    return a;
}

template<VectorAxis INDEX1>
inline VecFloat& operator += (VecFloat& a, VecFloatRef<INDEX1> b)
{
    VectorIntrinsic ret;
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX1);
    RW_MATH_VPU_Add(ret, a.mV, bVF);
    const_cast<VectorIntrinsic&>(a.mV) = ret;
    return a;
}

inline VecFloat& operator += (VecFloat& a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    RW_MATH_VPU_Add(ret, a.mV, bVF);
    const_cast<VectorIntrinsic&>(a.mV) = ret;
    return a;
}

// 0x82B21EA0
inline VecFloat& operator += (VecFloat& a, const float& b)
{
    VectorIntrinsic ret;
    VectorIntrinsic bVec;
    RW_MATH_VPU_CreateVectorV1(bVec, b);
    RW_MATH_VPU_Add(ret, a.mV, bVec);
    const_cast<VectorIntrinsic&>(a.mV) = ret;
    return a;
}

// 0x827EF300
inline float& operator += (float& a, VecFloat::InParam b)
{
    a += b.GetFloat();
    return a;
}

// 0x83064A10: operator+=<1>
template<VectorAxis INDEX1>
inline float& operator += (float& a, VecFloatRef<INDEX1> b)
{
    a += b.GetFloat();
    return a;
}

inline float& operator += (float& a, VecFloatRefIndex::InParam b)
{
    a += b.GetFloat();
    return a;
}

//----------------------------------------------------------------------------
// operator -=
//----------------------------------------------------------------------------
// 0x82AC8BD0
inline VecFloat& operator -= (VecFloat& a, VecFloat::InParam b)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Subtract(ret, a.mV, b.mV);
    const_cast<VectorIntrinsic&>(a.mV) = ret;
    return a;
}

template<VectorAxis INDEX1>
inline VecFloat& operator -= (VecFloat& a, VecFloatRef<INDEX1> b)
{
    VectorIntrinsic ret;
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX1);
    RW_MATH_VPU_Subtract(ret, a.mV, bVF);
    const_cast<VectorIntrinsic&>(a.mV) = ret;
    return a;
}

inline VecFloat& operator -= (VecFloat& a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    RW_MATH_VPU_Subtract(ret, a.mV, bVF);
    const_cast<VectorIntrinsic&>(a.mV) = ret;
    return a;
}

// 0x82B5B0B8
inline VecFloat& operator -= (VecFloat& a, const float& b)
{
    VectorIntrinsic ret;
    VectorIntrinsic bVec;
    RW_MATH_VPU_CreateVectorV1(bVec, b);
    RW_MATH_VPU_Subtract(ret, a.mV, bVec);
    const_cast<VectorIntrinsic&>(a.mV) = ret;
    return a;
}

// 0x82964780
inline float& operator -= (float& a, VecFloat::InParam b)
{
    a -= b.GetFloat();
    return a;
}

template<VectorAxis INDEX1>
inline float& operator -= (float& a, VecFloatRef<INDEX1> b)
{
    a -= b.GetFloat();
    return a;
}

inline float& operator -= (float& a, VecFloatRefIndex::InParam b)
{
    a -= b.GetFloat();
    return a;
}

//----------------------------------------------------------------------------
// operator *=
//----------------------------------------------------------------------------
// 0x82A3AE88
inline VecFloat& operator *= (VecFloat& a, VecFloat::InParam b)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Mult(ret, a.mV, b.mV);
    const_cast<VectorIntrinsic&>(a.mV) = ret;
    return a;
}

template<VectorAxis INDEX1>
inline VecFloat& operator *= (VecFloat& a, VecFloatRef<INDEX1> b)
{
    VectorIntrinsic ret;
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX1);
    RW_MATH_VPU_Mult(ret, a.mV, bVF);
    const_cast<VectorIntrinsic&>(a.mV) = ret;
    return a;
}

inline VecFloat& operator *= (VecFloat& a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    RW_MATH_VPU_Mult(ret, a.mV, bVF);
    const_cast<VectorIntrinsic&>(a.mV) = ret;
    return a;
}

// 0x82AC8BF0
inline VecFloat& operator *= (VecFloat& a, const float& b)
{
    VectorIntrinsic ret;
    VectorIntrinsic bVec;
    RW_MATH_VPU_CreateVectorV1(bVec, b);
    RW_MATH_VPU_Mult(ret, a.mV, bVec);
    const_cast<VectorIntrinsic&>(a.mV) = ret;
    return a;
}

// 0x83410790
inline float& operator *= (float& a, VecFloat::InParam b)
{
    a *= b.GetFloat();
    return a;
}

// 0x82EEE710: operator*=<0>
template<VectorAxis INDEX1>
inline float& operator *= (float& a, VecFloatRef<INDEX1> b)
{
    a *= b.GetFloat();
    return a;
}

// 0x82D6EFD0
inline float& operator *= (float& a, VecFloatRefIndex::InParam b)
{
    a *= b.GetFloat();
    return a;
}

//----------------------------------------------------------------------------
// operator /=
//----------------------------------------------------------------------------
// 0x829647A8
inline VecFloat& operator /= (VecFloat& a, VecFloat::InParam b)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Divide(ret, a.mV, b.mV);
    const_cast<VectorIntrinsic&>(a.mV) = ret;
    return a;
}

template<VectorAxis INDEX1>
inline VecFloat& operator /= (VecFloat& a, VecFloatRef<INDEX1> b)
{
    VectorIntrinsic ret;
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX1);
    RW_MATH_VPU_Divide(ret, a.mV, bVF);
    const_cast<VectorIntrinsic&>(a.mV) = ret;
    return a;
}

inline VecFloat& operator /= (VecFloat& a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    RW_MATH_VPU_Divide(ret, a.mV, bVF);
    const_cast<VectorIntrinsic&>(a.mV) = ret;
    return a;
}

inline VecFloat& operator /= (VecFloat& a, const float& b)
{
    VectorIntrinsic ret;
    VectorIntrinsic bVec;
    RW_MATH_VPU_CreateVectorV1(bVec, b);
    RW_MATH_VPU_Divide(ret, a.mV, bVec);
    const_cast<VectorIntrinsic&>(a.mV) = ret;
    return a;
}

inline float& operator /= (float& a, VecFloat::InParam b)
{
    a /= b.GetFloat();
    return a;
}

template<VectorAxis INDEX1>
inline float& operator /= (float& a, VecFloatRef<INDEX1> b)
{
    a /= b.GetFloat();
    return a;
}

inline float& operator /= (float& a, VecFloatRefIndex::InParam b)
{
    a /= b.GetFloat();
    return a;
}

//----------------------------------------------------------------------------
// operator +
//----------------------------------------------------------------------------
// 0x829647F0
inline VecFloat operator + (VecFloat::InParam a, VecFloat::InParam b)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Add(ret, a.mV, b.mV);
    return VecFloat(ret);
}

// 0x82D0A260: operator+<2> (0x82D8D9B0 <0>, 0x82D8DAD0 <1>, 0x82EE5CE0 <3>)
template<VectorAxis INDEX1>
inline VecFloat operator + (VecFloat::InParam a, VecFloatRef<INDEX1> b)
{
    VectorIntrinsic ret;
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX1);
    RW_MATH_VPU_Add(ret, a.mV, bVF);
    return VecFloat(ret);
}

// 0x83732A90
inline VecFloat operator + (VecFloat::InParam a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    RW_MATH_VPU_Add(ret, a.mV, bVF);
    return VecFloat(ret);
}

// 0x82880D58
inline VecFloat operator + (VecFloat::InParam a, const float& b)
{
    VectorIntrinsic bVec;
    RW_MATH_VPU_CreateVectorV1(bVec, b);
    VectorIntrinsic ret;
    RW_MATH_VPU_Add(ret, a.mV, bVec);
    return VecFloat(ret);
}

// 0x82ACEA40: operator+<1> (0x82B7E920 <2>, 0x82B7E948 <0>)
template<VectorAxis INDEX1>
inline VecFloat operator + (VecFloatRef<INDEX1> a, VecFloat::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX1);
    RW_MATH_VPU_Add(ret, aVF, b.mV);
    return VecFloat(ret);
}

// 0x82A1D950: operator+<0,0> (0x82A1D980 <1,1>, 0x82A1D9B0 <2,2>, 0x82A1D9E0 <3,3>,
// 0x82D0AC20 <0,1>, 0x82D8D9D8 <1,0>, 0x82D8DA08 <2,0>, 0x82D8DA38 <0,2>, 0x82D8DA68 <1,2>,
// 0x82D8DAF8 <2,1>, 0x83433468 <3,0>, 0x834334D8 <3,1>, 0x83433528 <3,2>)
template<VectorAxis INDEX1, VectorAxis INDEX2>
inline VecFloat operator + (VecFloatRef<INDEX1> a, VecFloatRef<INDEX2> b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX1);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX2);
    RW_MATH_VPU_Add(ret, aVF, bVF);
    return VecFloat(ret);
}

template<VectorAxis INDEX1>
inline VecFloat operator + (VecFloatRef<INDEX1> a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX1);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    RW_MATH_VPU_Add(ret, aVF, bVF);
    return VecFloat(ret);
}

// 0x82883278: operator+<2> (0x828832C8 <0>, 0x8296E3D0 <1>)
template<VectorAxis INDEX1>
inline VecFloat operator + (VecFloatRef<INDEX1> a, const float& b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX1);
    VectorIntrinsic bVec;
    RW_MATH_VPU_CreateVectorV1(bVec, b);
    RW_MATH_VPU_Add(ret, aVF, bVec);
    return VecFloat(ret);
}

inline VecFloat operator + (VecFloatRefIndex::InParam a, VecFloat::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    RW_MATH_VPU_Add(ret, aVF, b.mV);
    return VecFloat(ret);
}

template<VectorAxis INDEX1>
inline VecFloat operator + (VecFloatRefIndex::InParam a, VecFloatRef<INDEX1> b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX1);
    RW_MATH_VPU_Add(ret, aVF, bVF);
    return VecFloat(ret);
}

// 0x83732AC0
inline VecFloat operator + (VecFloatRefIndex::InParam a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    RW_MATH_VPU_Add(ret, aVF, bVF);
    return VecFloat(ret);
}

// 0x82AC8C38
inline VecFloat operator + (VecFloatRefIndex::InParam a, const float& b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    VectorIntrinsic bVec;
    RW_MATH_VPU_CreateVectorV1(bVec, b);
    RW_MATH_VPU_Add(ret, aVF, bVec);
    return VecFloat(ret);
}

// 0x82A19808
inline VecFloat operator + (const float& a, VecFloat::InParam b)
{
    return VecFloat(a + b.GetFloat());
}

// 0x82A1C5F8: operator+<1> (0x82A23C88 <0>)
template<VectorAxis INDEX1>
inline VecFloat operator + (const float& a, VecFloatRef<INDEX1> b)
{
    return VecFloat(a + b.GetFloat());
}

inline VecFloat operator + (const float& a, VecFloatRefIndex::InParam b)
{
    return VecFloat(a + b.GetFloat());
}

//----------------------------------------------------------------------------
// operator -
//----------------------------------------------------------------------------
// 0x827EF328
inline VecFloat operator - (VecFloat::InParam a, VecFloat::InParam b)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Subtract(ret, a.mV, b.mV);
    return VecFloat(ret);
}

// 0x83433388: operator-<1> (0x834333A8 <2>, 0x834333C8 <0>, 0x83433490 <3>)
template<VectorAxis INDEX1>
inline VecFloat operator - (VecFloat::InParam a, VecFloatRef<INDEX1> b)
{
    VectorIntrinsic ret;
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX1);
    RW_MATH_VPU_Subtract(ret, a.mV, bVF);
    return VecFloat(ret);
}

inline VecFloat operator - (VecFloat::InParam a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    RW_MATH_VPU_Subtract(ret, a.mV, bVF);
    return VecFloat(ret);
}

// 0x82964810
inline VecFloat operator - (VecFloat::InParam a, const float& b)
{
    VectorIntrinsic bVec;
    RW_MATH_VPU_CreateVectorV1(bVec, b);
    VectorIntrinsic ret;
    RW_MATH_VPU_Subtract(ret, a.mV, bVec);
    return VecFloat(ret);
}

// 0x82D0E298: operator-<2> (0x82D0E310 <0>, 0x82D0E338 <1>)
template<VectorAxis INDEX1>
inline VecFloat operator - (VecFloatRef<INDEX1> a, VecFloat::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX1);
    RW_MATH_VPU_Subtract(ret, aVF, b.mV);
    return VecFloat(ret);
}

// 0x827F47E0: operator-<0,0> (0x827F4810 <1,1>, 0x827F4840 <2,2>, 0x82A1DA10 <3,3>,
// 0x82D8DB28 <2,1>, 0x82D8DB58 <0,2>, 0x82D8DB88 <1,0>, 0x834334B0 <0,3>, 0x83433500 <1,3>,
// 0x83433550 <2,3>, 0x83433578 <3,0>, 0x834335A0 <3,1>, 0x834335C8 <3,2>)
template<VectorAxis INDEX1, VectorAxis INDEX2>
inline VecFloat operator - (VecFloatRef<INDEX1> a, VecFloatRef<INDEX2> b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX1);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX2);
    RW_MATH_VPU_Subtract(ret, aVF, bVF);
    return VecFloat(ret);
}

template<VectorAxis INDEX1>
inline VecFloat operator - (VecFloatRef<INDEX1> a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX1);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    RW_MATH_VPU_Subtract(ret, aVF, bVF);
    return VecFloat(ret);
}

// 0x82A1B680: operator-<1> (0x82D0E248 <2>, 0x82D0E2C0 <0>)
template<VectorAxis INDEX1>
inline VecFloat operator - (VecFloatRef<INDEX1> a, const float& b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX1);
    VectorIntrinsic bVec;
    RW_MATH_VPU_CreateVectorV1(bVec, b);
    RW_MATH_VPU_Subtract(ret, aVF, bVec);
    return VecFloat(ret);
}

inline VecFloat operator - (VecFloatRefIndex::InParam a, VecFloat::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    RW_MATH_VPU_Subtract(ret, aVF, b.mV);
    return VecFloat(ret);
}

template<VectorAxis INDEX1>
inline VecFloat operator - (VecFloatRefIndex::InParam a, VecFloatRef<INDEX1> b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX1);
    RW_MATH_VPU_Subtract(ret, aVF, bVF);
    return VecFloat(ret);
}

// 0x83439808
inline VecFloat operator - (VecFloatRefIndex::InParam a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    RW_MATH_VPU_Subtract(ret, aVF, bVF);
    return VecFloat(ret);
}

// 0x82AC8CA0
inline VecFloat operator - (VecFloatRefIndex::InParam a, const float& b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    VectorIntrinsic bVec;
    RW_MATH_VPU_CreateVectorV1(bVec, b);
    RW_MATH_VPU_Subtract(ret, aVF, bVec);
    return VecFloat(ret);
}

// 0x829E6DA0
inline VecFloat operator - (const float& a, VecFloat::InParam b)
{
    return VecFloat(a - b.GetFloat());
}

// 0x82DD0CE8: operator-<1> (0x82EEE740 <3>, 0x83434548 <0>)
template<VectorAxis INDEX1>
inline VecFloat operator - (const float& a, VecFloatRef<INDEX1> b)
{
    return VecFloat(a - b.GetFloat());
}

inline VecFloat operator - (const float& a, VecFloatRefIndex::InParam b)
{
    return VecFloat(a - b.GetFloat());
}

//----------------------------------------------------------------------------
// operator *
//----------------------------------------------------------------------------
// 0x827EF348
inline VecFloat operator * (VecFloat::InParam a, VecFloat::InParam b)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Mult(ret, a.mV, b.mV);
    return VecFloat(ret);
}

// 0x82AC9B58: operator*<2> (0x82E8CA28 <0>, 0x82E8CA50 <1>, 0x837913C0 <3>)
template<VectorAxis INDEX1>
inline VecFloat operator * (VecFloat::InParam a, VecFloatRef<INDEX1> b)
{
    VectorIntrinsic ret;
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX1);
    RW_MATH_VPU_Mult(ret, a.mV, bVF);
    return VecFloat(ret);
}

// 0x82DF00B8
inline VecFloat operator * (VecFloat::InParam a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    RW_MATH_VPU_Mult(ret, a.mV, bVF);
    return VecFloat(ret);
}

// 0x829072E8
inline VecFloat operator * (VecFloat::InParam a, const float& b)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_MultFloat(ret, a.mV, b);
    return VecFloat(ret);
}

// 0x82966050: operator*<0> (0x829660C0 <1>, 0x82966130 <2>)
template<VectorAxis INDEX1>
inline VecFloat operator * (VecFloatRef<INDEX1> a, VecFloat::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX1);
    RW_MATH_VPU_Mult(ret, aVF, b.mV);
    return VecFloat(ret);
}

// 0x8290CCA8: operator*<0,1> (0x8290CCD8 <1,0>, 0x82A6A550 <0,0>, 0x82A6A580 <1,1>,
// 0x82AC9BB0 <2,2>, 0x82D0B038 <0,2>, 0x82D0B100 <1,2>, 0x82D0B130 <2,1>, 0x82D0B160 <2,0>,
// 0x82E8E538 <1,3>, 0x838440F0 <3,3>, an unoptimized (/Od) copy)
template<VectorAxis INDEX1, VectorAxis INDEX2>
inline VecFloat operator * (VecFloatRef<INDEX1> a, VecFloatRef<INDEX2> b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX1);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX2);
    RW_MATH_VPU_Mult(ret, aVF, bVF);
    return VecFloat(ret);
}

// 0x82966008: operator*<0> (0x82966078 <1>, 0x829660E8 <2>)
template<VectorAxis INDEX1>
inline VecFloat operator * (VecFloatRef<INDEX1> a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX1);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    RW_MATH_VPU_Mult(ret, aVF, bVF);
    return VecFloat(ret);
}

// 0x82965FB8: operator*<0> (0x82A1D860 <1>, 0x82A1D8B0 <2>, 0x82A1D900 <3>)
template<VectorAxis INDEX1>
inline VecFloat operator * (VecFloatRef<INDEX1> a, const float& b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX1);
    RW_MATH_VPU_MultFloat(ret, aVF, b);
    return VecFloat(ret);
}

inline VecFloat operator * (VecFloatRefIndex::InParam a, VecFloat::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    RW_MATH_VPU_Mult(ret, aVF, b.mV);
    return VecFloat(ret);
}

template<VectorAxis INDEX1>
inline VecFloat operator * (VecFloatRefIndex::InParam a, VecFloatRef<INDEX1> b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX1);
    RW_MATH_VPU_Mult(ret, aVF, bVF);
    return VecFloat(ret);
}

// 0x82964858
inline VecFloat operator * (VecFloatRefIndex::InParam a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    RW_MATH_VPU_Mult(ret, aVF, bVF);
    return VecFloat(ret);
}

// 0x82D6F010
inline VecFloat operator * (VecFloatRefIndex::InParam a, const float& b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    RW_MATH_VPU_MultFloat(ret, aVF, b);
    return VecFloat(ret);
}

// 0x82907330
inline VecFloat operator * (const float& a, VecFloat::InParam b)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_MultFloat(ret, b.mV, a);
    return VecFloat(ret);
}

// 0x82AC9B08: operator*<1> (0x82D56498 <2>, 0x82EE5C40 <0>, 0x82EE5C90 <3>)
template<VectorAxis INDEX1>
inline VecFloat operator * (const float& a, VecFloatRef<INDEX1> b)
{
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX1);
    VectorIntrinsic ret;
    RW_MATH_VPU_MultFloat(ret, bVF, a);
    return VecFloat(ret);
}

// 0x82D6F078
inline VecFloat operator * (const float& a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    VectorIntrinsic ret;
    RW_MATH_VPU_MultFloat(ret, bVF, a);
    return VecFloat(ret);
}

//----------------------------------------------------------------------------
// operator /
//----------------------------------------------------------------------------
// 0x827EF368
inline VecFloat operator / (VecFloat::InParam a, VecFloat::InParam b)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Divide(ret, a.mV, b.mV);
    return VecFloat(ret);
}

// 0x82F4BFB8: operator/<3> (0x83412E88 <0>, 0x83412EC8 <1>, 0x83412F08 <2>)
template<VectorAxis INDEX1>
inline VecFloat operator / (VecFloat::InParam a, VecFloatRef<INDEX1> b)
{
    VectorIntrinsic ret;
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX1);
    RW_MATH_VPU_Divide(ret, a.mV, bVF);
    return VecFloat(ret);
}

// 0x83439850
inline VecFloat operator / (VecFloat::InParam a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    RW_MATH_VPU_Divide(ret, a.mV, bVF);
    return VecFloat(ret);
}

// 0x827EF3B0
inline VecFloat operator / (VecFloat::InParam a, const float& b)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_DivideFloat(ret, a.mV, b);
    return VecFloat(ret);
}

// 0x82D0E420: operator/<1> (0x8373A1D0 <0>)
template<VectorAxis INDEX1>
inline VecFloat operator / (VecFloatRef<INDEX1> a, VecFloat::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX1);
    RW_MATH_VPU_Divide(ret, aVF, b.mV);
    return VecFloat(ret);
}

template<VectorAxis INDEX1, VectorAxis INDEX2>
inline VecFloat operator / (VecFloatRef<INDEX1> a, VecFloatRef<INDEX2> b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX1);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX2);
    RW_MATH_VPU_Divide(ret, aVF, bVF);
    return VecFloat(ret);
}

template<VectorAxis INDEX1>
inline VecFloat operator / (VecFloatRef<INDEX1> a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX1);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    RW_MATH_VPU_Divide(ret, aVF, bVF);
    return VecFloat(ret);
}

// 0x82D0E360: operator/<0> (0x82D0E3C0 <1>, 0x82D0E470 <2>)
template<VectorAxis INDEX1>
inline VecFloat operator / (VecFloatRef<INDEX1> a, const float& b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX1);
    RW_MATH_VPU_DivideFloat(ret, aVF, b);
    return VecFloat(ret);
}

inline VecFloat operator / (VecFloatRefIndex::InParam a, VecFloat::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    RW_MATH_VPU_Divide(ret, aVF, b.mV);
    return VecFloat(ret);
}

template<VectorAxis INDEX1>
inline VecFloat operator / (VecFloatRefIndex::InParam a, VecFloatRef<INDEX1> b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX1);
    RW_MATH_VPU_Divide(ret, aVF, bVF);
    return VecFloat(ret);
}

inline VecFloat operator / (VecFloatRefIndex::InParam a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    RW_MATH_VPU_Divide(ret, aVF, bVF);
    return VecFloat(ret);
}

inline VecFloat operator / (VecFloatRefIndex::InParam a, const float& b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    RW_MATH_VPU_DivideFloat(ret, aVF, b);
    return VecFloat(ret);
}

// 0x82A19848
inline VecFloat operator / (const float& a, VecFloat::InParam b)
{
    return VecFloat(a / b.GetFloat());
}

// 0x82A70D10: operator/<0> (0x82A70D58 <1>, 0x82EEE788 <3>)
template<VectorAxis INDEX1>
inline VecFloat operator / (const float& a, VecFloatRef<INDEX1> b)
{
    return VecFloat(a / b.GetFloat());
}

inline VecFloat operator / (const float& a, VecFloatRefIndex::InParam b)
{
    return VecFloat(a / b.GetFloat());
}

} // namespace vpu
} // namespace math
} // namespace rw

#endif // RW_MATH_VPU_DETAIL_VEC_FLOAT_OPERATION_INLINE_H
