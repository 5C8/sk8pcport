// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Operations on rw::math::vpu::QuatPos: validity, concatenation, transforming a point, and the
/// conversions to and from 4x4 and affine matrices (VMX code).
///
/// Written as the reference (RenderWare math 1.02 vpu/detail/quatpos_operation_inline.h; the PDB
/// lines of this version are the reference's). Left out: operator==/!=, IsSimilar and
/// QuatPosGetMatrix44AffineRowX/Y/Z, whose Quaternion counterparts (operator==, IsSimilar,
/// QuaternionGetMatrix44AffineRowX/Y/Z) are not in this tree's quaternion_operation_inline.h.
/// The reference's default epsilon of QuaternionFromMatrix44 (declared in vpu/quaternion_operation.h,
/// not in this tree) is passed explicitly.

#ifndef RW_MATH_VPU_DETAIL_QUATPOS_OPERATION_INLINE_H
#define RW_MATH_VPU_DETAIL_QUATPOS_OPERATION_INLINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/fpu/constants.h"
#include "rw/math/vpu/quatpos.h"
#include "rw/math/vpu/maskscalar.h"
#include "rw/math/vpu/matrix44.h"
#include "rw/math/vpu/matrix44affine.h"
#include "rw/math/vpu/detail/vector3_operation_inline.h"
#include "rw/math/vpu/detail/vector4_operation_inline.h"
#include "rw/math/vpu/detail/quaternion_operation_inline.h"
#include "rw/math/vpu/detail/matrix44_operation_inline.h"
#include "rw/math/vpu/detail/matrix44affine_type_inline.h"

namespace rw {
namespace math {
namespace vpu {

/**
  \brief True when the rotation and the translation hold no NaN.
*/
inline bool IsValid(const QuatPos &q)
{
    return IsValid(q.quat) && IsValid(q.pos);
}

/**
  \brief point rotated by q, then translated.
*/
inline Vector3 TransformPoint(const Vector3 &point, const QuatPos &q)
{
    return TransformVector(point, q.quat) + q.pos;
}

/**
  \brief The concatenation of two transforms: the rotations multiplied, b's translation
         transformed by a.
*/
inline QuatPos Mult(const QuatPos &a, const QuatPos &b)
{
    return QuatPos(
        Mult(a.quat, b.quat),
        TransformPoint(b.pos, a)
    );
}

/**
  \brief The transform of a rigid 4x4 matrix: the quaternion of its rotation rows, its w row as
         the translation.
*/
// 0x82DF0968
inline QuatPos QuatPosFromMatrix44(const Matrix44 &mat)
{
    return QuatPos(
        QuaternionFromMatrix44(mat, VecFloat(fpu::ZERO_FLOAT)),
        GetXYZ(mat.wAxis)
    );
}

// 0x82DF0A00
inline Matrix44 Matrix44FromQuatPos(const QuatPos &qp)
{
    return Matrix44FromQuaternionTranslation(qp.quat, qp.pos);
}

/**
  \brief The transform of an affine matrix (laid out as the first rows of a Matrix44).
*/
// 0x82DF0A48
inline QuatPos QuatPosFromMatrix44Affine(const Matrix44Affine &m)
{
    return QuatPosFromMatrix44(*reinterpret_cast<const Matrix44 *>(&m));
}

inline Matrix44Affine Matrix44AffineFromQuatPos(const QuatPos &qp)
{
    return Matrix44Affine(qp.quat, qp.pos);
}

/**
  \brief A pure rotation about a unit axis.
*/
inline QuatPos QuatPosFromAxisRotationAngle(const Vector3 &axis, const VecFloat &lrAngleInRadians)
{
    return QuatPos(
        QuaternionFromAxisRotationAngle(axis, lrAngleInRadians),
        Vector3(0.0f, 0.0f, 0.0f)
    );
}

/**
  \brief trueValue where the mask is set, falseValue elsewhere (rotation and translation alike).
*/
inline QuatPos Select(const MaskScalar &mask, const QuatPos &trueValue, const QuatPos &falseValue)
{
    VectorIntrinsic quat, pos;
    RW_MATH_VPU_Select(quat, falseValue.quat.mV, trueValue.quat.mV, mask.mV);
    RW_MATH_VPU_Select(pos, falseValue.pos.mV, trueValue.pos.mV, mask.mV);
    return QuatPos(quat, pos);
}

} // namespace vpu
} // namespace math
} // namespace rw

#endif // RW_MATH_VPU_DETAIL_QUATPOS_OPERATION_INLINE_H
