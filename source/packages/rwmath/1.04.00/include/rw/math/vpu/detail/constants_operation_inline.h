// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The constant values of the vpu types: VecFloat -2 to 2, the zero, one and axis vectors, the
/// identity and zero matrices, and the identity, zero and one quaternions and QuatPos.
///
/// Written as the reference (RenderWare math vpu/detail/constants_operation_inline.h) without its
/// mask constants (GetMaskScalar_True and the others), which this version does not have: from
/// GetVecFloat_NegativeOne on, the PDB line numbers are the reference's less 68, apart from the
/// Matrix44AffinePacked identity, three lines longer in 1.04 (its return written over four lines as
/// the zero one). The axis vectors are loaded from the detail::gIVector to gLVector constants; the
/// small numbers are made in the vector unit (vspltisw, vcfsx).

#ifndef RW_MATH_VPU_DETAIL_CONSTANTS_OPERATION_INLINE_H
#define RW_MATH_VPU_DETAIL_CONSTANTS_OPERATION_INLINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/vector2.h"
#include "rw/math/vpu/vector3.h"
#include "rw/math/vpu/vector4.h"
#include "rw/math/vpu/quaternion.h"
#include "rw/math/vpu/quatpos.h"
#include "rw/math/vpu/matrix33.h"
#include "rw/math/vpu/matrix44.h"
#include "rw/math/vpu/matrix44affine.h"
#include "rw/math/vpu/matrix44affinepacked.h"

namespace rw {
namespace math {
namespace vpu {

//
// VecFloat Constants
//
inline VecFloat GetVecFloat_NegativeTwo()
{
    return VecFloat(RW_MATH_VPU_GetNegTwo_R());
}

// 0x83428D80
inline VecFloat GetVecFloat_NegativeOne()
{
    return VecFloat(RW_MATH_VPU_GetNegOne_R());
}

inline VecFloat GetVecFloat_NegativeHalf()
{
    return VecFloat(RW_MATH_VPU_GetNegHalf_R());
}

/**
  \brief -0.0 (only the sign bit set).
*/
inline VecFloat GetVecFloat_NegativeZero()
{
    VectorIntrinsic result;
    RW_MATH_VPU_GetSignMaskXYZW(result);
    return VecFloat(result);
}

// 0x82AC9108
inline VecFloat GetVecFloat_Zero()
{
    return VecFloat(RW_MATH_VPU_GetZero_R());
}

// 0x82B22488
inline VecFloat GetVecFloat_Half()
{
    return VecFloat(RW_MATH_VPU_GetHalf_R());
}

// 0x827EF6B8
inline VecFloat GetVecFloat_One()
{
    return VecFloat(RW_MATH_VPU_GetOne_R());
}

// 0x82B224A0
inline VecFloat GetVecFloat_Two()
{
    return VecFloat(RW_MATH_VPU_GetTwo_R());
}

//
// Vector2 Constants
//
inline Vector2 GetVector2_Zero()
{
    return Vector2(RW_MATH_VPU_GetZero_R());
}

inline Vector2 GetVector2_One()
{
    return Vector2(RW_MATH_VPU_GetOne_R());
}

// 0x82A7C370
inline Vector2 GetVector2_XAxis()
{
    return Vector2(RW_MATH_VPU_GetI_R());
}

// 0x82A7C390
inline Vector2 GetVector2_YAxis()
{
    return Vector2(RW_MATH_VPU_GetJ_R());
}

//
// Vector3 Constants
//
// 0x827A71D0
inline Vector3 GetVector3_Zero()
{
    return Vector3(RW_MATH_VPU_GetZero_R());
}

// 0x828423A0
inline Vector3 GetVector3_One()
{
    return Vector3(RW_MATH_VPU_GetOne_R());
}

// 0x82AC9118
inline Vector3 GetVector3_XAxis()
{
    return Vector3(RW_MATH_VPU_GetI_R());
}

// 0x827EF6D0
inline Vector3 GetVector3_YAxis()
{
    return Vector3(RW_MATH_VPU_GetJ_R());
}

// 0x827EF6F0
inline Vector3 GetVector3_ZAxis()
{
    return Vector3(RW_MATH_VPU_GetK_R());
}

//
// Vector4 Constants
//
// 0x828423B8
inline Vector4 GetVector4_Zero()
{
    return Vector4(RW_MATH_VPU_GetZero_R());
}

// 0x82AC9138
inline Vector4 GetVector4_One()
{
    return Vector4(RW_MATH_VPU_GetOne_R());
}

/**
  \brief The origin as a point: (0, 0, 0, 1).
*/
inline Vector4 GetVector4_Origin()
{
    return Vector4(RW_MATH_VPU_GetL_R());
}

// 0x834449F8
inline Vector4 GetVector4_XAxis()
{
    return Vector4(RW_MATH_VPU_GetI_R());
}

// 0x83444A10
inline Vector4 GetVector4_YAxis()
{
    return Vector4(RW_MATH_VPU_GetJ_R());
}

// 0x83444A28
inline Vector4 GetVector4_ZAxis()
{
    return Vector4(RW_MATH_VPU_GetK_R());
}

// 0x82E8C630
inline Vector4 GetVector4_WAxis()
{
    return Vector4(RW_MATH_VPU_GetL_R());
}

//
// Matrix33 Constants
//
// 0x82964F38
inline Matrix33 GetMatrix33_Identity()
{
    return Matrix33(RW_MATH_VPU_GetI_R(), RW_MATH_VPU_GetJ_R(), RW_MATH_VPU_GetK_R());
}

inline Matrix33 GetMatrix33_Zero()
{
    return Matrix33(RW_MATH_VPU_GetZero_R(), RW_MATH_VPU_GetZero_R(), RW_MATH_VPU_GetZero_R());
}

//
// Matrix44 Constants
//
// 0x82A19900
inline Matrix44 GetMatrix44_Identity()
{
    return Matrix44(RW_MATH_VPU_GetI_R(), RW_MATH_VPU_GetJ_R(), RW_MATH_VPU_GetK_R(), RW_MATH_VPU_GetL_R());
}

// 0x834399A0
inline Matrix44 GetMatrix44_Zero()
{
    return Matrix44(RW_MATH_VPU_GetZero_R(), RW_MATH_VPU_GetZero_R(), RW_MATH_VPU_GetZero_R(), RW_MATH_VPU_GetZero_R());
}

//
// Matrix44Affine Constants
//
// 0x827EF710
inline Matrix44Affine GetMatrix44Affine_Identity()
{
    return Matrix44Affine(RW_MATH_VPU_GetI_R(), RW_MATH_VPU_GetJ_R(), RW_MATH_VPU_GetK_R(), RW_MATH_VPU_GetZero_R());
}

// 0x82A94120
inline Matrix44Affine GetMatrix44Affine_Zero()
{
    return Matrix44Affine(RW_MATH_VPU_GetZero_R(), RW_MATH_VPU_GetZero_R(), RW_MATH_VPU_GetZero_R(), RW_MATH_VPU_GetZero_R());
}

//
// Matrix44AffinePacked Constants
//
inline Matrix44AffinePacked GetMatrix44AffinePacked_Identity()
{
    return Matrix44AffinePacked( RW_MATH_VPU_GetI_R(),
                                 RW_MATH_VPU_GetJ_R(),
                                 RW_MATH_VPU_GetK_R(),
                                 RW_MATH_VPU_GetZero_R() );
}

inline Matrix44AffinePacked GetMatrix44AffinePacked_Zero()
{
    return Matrix44AffinePacked( RW_MATH_VPU_GetZero_R(),
                                 RW_MATH_VPU_GetZero_R(),
                                 RW_MATH_VPU_GetZero_R(),
                                 RW_MATH_VPU_GetZero_R() );
}

//
// Quaternion Constants
//
// 0x828423C8
inline Quaternion GetQuaternion_Identity()
{
    return Quaternion(RW_MATH_VPU_GetL_R());
}

// 0x827EF770
inline Quaternion GetQuaternion_Zero()
{
    return Quaternion(RW_MATH_VPU_GetZero_R());
}

inline Quaternion GetQuaternion_One()
{
    return Quaternion(RW_MATH_VPU_GetOne_R());
}

/**
  \brief The identity transform: the identity rotation and no translation.
*/
inline QuatPos GetQuatPos_Identity()
{
    return QuatPos(RW_MATH_VPU_GetL_R(), RW_MATH_VPU_GetZero_R());
}

inline QuatPos GetQuatPos_Zero()
{
    return QuatPos(RW_MATH_VPU_GetZero_R(), RW_MATH_VPU_GetZero_R());
}

} // namespace vpu
} // namespace math
} // namespace rw

#endif // RW_MATH_VPU_DETAIL_CONSTANTS_OPERATION_INLINE_H
