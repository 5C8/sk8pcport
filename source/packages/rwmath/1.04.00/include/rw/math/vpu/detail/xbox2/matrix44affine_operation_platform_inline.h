// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The Xbox 360 (VMX) implementations of the rw::math::vpu::Matrix44Affine operations: vector and
/// point transforms, products, the transpose, rotation matrices, QueryRotate, SLerp and the 3x3
/// orthonormalization.

#ifndef RW_MATH_VPU_DETAIL_XBOX2_MATRIX44AFFINE_OPERATION_PLATFORM_INLINE_H
#define RW_MATH_VPU_DETAIL_XBOX2_MATRIX44AFFINE_OPERATION_PLATFORM_INLINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/detail/matrix44_operation_inline.h"
#include "rw/math/fpu/constants.h"
#include "rw/math/vpu/matrix44affine.h"
#include "rw/math/vpu/vector4.h"
#include "rw/math/vpu/detail/constants_operation_inline.h"
#include "rw/math/vpu/detail/vec_float_operation_inline.h"
#include "rw/math/vpu/detail/xbox2/scalar_operation_platform_inline.h"
#include "rw/math/vpu/detail/xbox2/trig_operation_inline.h"
#include "rw/math/vpu/detail/vector3_operation_inline.h"
#include "rw/math/vpu/detail/xbox2/matrix33_operation_platform_inline.h"
#include "rw/math/vpu/detail/matrix44affine_type_inline.h"

#include <xboxmath.h>

namespace rw {
namespace math {
namespace vpu {

class Matrix33;

// Defined in matrix44affine_operation_inline.h, which includes this file.
Vector3 QueryRotateDegenerateUnitAxis(const Matrix44Affine &matrix);

/**
  \brief Transforms a direction by a matrix (the translation row is not applied).
  \param vec     The direction.
  \param matrix  The transform.
  \return        vec * the upper 3x3 of matrix.
*/
// 0x82AC9320
inline Vector3 TransformVector(const Vector3 &vec, const Matrix44Affine &matrix)
{
    VectorIntrinsic tmp = vec.mV;
    VectorIntrinsic xSplat, ySplat, zSplat, result;

    RW_MATH_VPU_Splat_I(xSplat, tmp, 0);
    RW_MATH_VPU_Splat_I(ySplat, tmp, 1);
    RW_MATH_VPU_Splat_I(zSplat, tmp, 2);

    RW_MATH_VPU_Mult(result, matrix.xAxis.mV, xSplat);
    RW_MATH_VPU_MultAdd(result, matrix.yAxis.mV, ySplat, result);
    RW_MATH_VPU_MultAdd(result, matrix.zAxis.mV, zSplat, result);

    return Vector3(result);
}

/**
  \brief Transforms a point by a matrix (translation included).
  \param pt      The point.
  \param matrix  The transform.
  \return        pt * matrix.
*/
// 0x82965680
inline Vector3 TransformPoint(const Vector3 &pt, const Matrix44Affine &matrix)
{
    VectorIntrinsic tmp = pt.mV;
    VectorIntrinsic xSplat, ySplat, zSplat, result;

    RW_MATH_VPU_Splat_I(xSplat, tmp, 0);
    RW_MATH_VPU_Splat_I(ySplat, tmp, 1);
    RW_MATH_VPU_Splat_I(zSplat, tmp, 2);

    RW_MATH_VPU_MultAdd(result, matrix.xAxis.mV, xSplat, matrix.wAxis.mV);
    RW_MATH_VPU_MultAdd(result, matrix.yAxis.mV, ySplat, result);
    RW_MATH_VPU_MultAdd(result, matrix.zAxis.mV, zSplat, result);

    return Vector3(result);
}

/**
  \brief Transforms a row vector by an affine matrix.
  \param v  The vector; its w scales the matrix's w (translation) row.
  \param m  The matrix.
  \return   v * m, with v's own w.
*/
// 0x82A71378
inline Vector4 Mult(const Vector4 &v, const Matrix44Affine &m)
{
    VectorIntrinsic tmp = v.mV;
    VectorIntrinsic splatX, splatY, splatZ, splatW;
    RW_MATH_VPU_Splat_I(splatX, tmp, 0);
    RW_MATH_VPU_Splat_I(splatY, tmp, 1);
    RW_MATH_VPU_Splat_I(splatZ, tmp, 2);
    RW_MATH_VPU_Splat_I(splatW, tmp, 3);

    // The first product too is a multiply-add (onto zero).
    VectorIntrinsic result;
    RW_MATH_VPU_MultAdd(result, m.xAxis.mV, splatX, _asmGetZero());
    RW_MATH_VPU_MultAdd(result, m.yAxis.mV, splatY, result);
    RW_MATH_VPU_MultAdd(result, m.zAxis.mV, splatZ, result);
    RW_MATH_VPU_MultAdd(result, m.wAxis.mV, splatW, result);

    // The matrix is affine: the w of the result is the w of v.
    VectorIntrinsic ret;
    RW_MATH_VPU_SwizzleStore_I_I(ret, result, VectorAxisW, tmp, VectorAxisW);
    return Vector4(ret);
}

/**
  \brief The product of two affine matrices: the transform m followed by b.
*/
// 0x829656D0
inline Matrix44Affine Mult(const Matrix44Affine &m, const Matrix44Affine &b)
{
    VectorIntrinsic sp0, sp1, sp2, sp3;
    VectorIntrinsic ma0, ma1, ma2, ma3;
    VectorIntrinsic bx = b.xAxis.mV;
    VectorIntrinsic by = b.yAxis.mV;
    VectorIntrinsic bz = b.zAxis.mV;

    RW_MATH_VPU_Splat_I(sp0, m.xAxis.mV, 0);
    RW_MATH_VPU_Splat_I(sp1, m.yAxis.mV, 0);
    RW_MATH_VPU_Splat_I(sp2, m.zAxis.mV, 0);
    RW_MATH_VPU_Splat_I(sp3, m.wAxis.mV, 0);

    RW_MATH_VPU_Mult(ma0, sp0, bx);
    RW_MATH_VPU_Mult(ma1, sp1, bx);
    RW_MATH_VPU_Mult(ma2, sp2, bx);
    RW_MATH_VPU_MultAdd(ma3, sp3, bx, b.wAxis.mV);

    RW_MATH_VPU_Splat_I(sp0, m.xAxis.mV, 1);
    RW_MATH_VPU_Splat_I(sp1, m.yAxis.mV, 1);
    RW_MATH_VPU_Splat_I(sp2, m.zAxis.mV, 1);
    RW_MATH_VPU_Splat_I(sp3, m.wAxis.mV, 1);

    RW_MATH_VPU_MultAdd(ma0, sp0, by, ma0);
    RW_MATH_VPU_MultAdd(ma1, sp1, by, ma1);
    RW_MATH_VPU_MultAdd(ma2, sp2, by, ma2);
    RW_MATH_VPU_MultAdd(ma3, sp3, by, ma3);

    RW_MATH_VPU_Splat_I(sp0, m.xAxis.mV, 2);
    RW_MATH_VPU_Splat_I(sp1, m.yAxis.mV, 2);
    RW_MATH_VPU_Splat_I(sp2, m.zAxis.mV, 2);
    RW_MATH_VPU_Splat_I(sp3, m.wAxis.mV, 2);

    RW_MATH_VPU_MultAdd(sp0, sp0, bz, ma0);
    RW_MATH_VPU_MultAdd(sp1, sp1, bz, ma1);
    RW_MATH_VPU_MultAdd(sp2, sp2, bz, ma2);
    RW_MATH_VPU_MultAdd(sp3, sp3, bz, ma3);

    return Matrix44Affine(
        Vector3(sp0),
        Vector3(sp1),
        Vector3(sp2),
        Vector3(sp3));
}

/**
  \brief The transpose of the upper 3x3 of a matrix, with a zero translation row (the inverse of
         an orthonormal rotation).
*/
// 0x82AC9368
inline Matrix44Affine Transpose(const Matrix44Affine &m)
{
    VectorIntrinsic x, y, z;
    {
        // The 4x4 transpose of the rows, the fourth result row left out.
        VectorIntrinsic temp0 = __vmrghw(m.xAxis.mV, m.zAxis.mV);
        VectorIntrinsic temp1 = __vmrghw(m.yAxis.mV, m.wAxis.mV);
        VectorIntrinsic temp2 = __vmrglw(m.xAxis.mV, m.zAxis.mV);
        VectorIntrinsic temp3 = __vmrglw(m.yAxis.mV, m.wAxis.mV);
        x = __vmrghw(temp0, temp1);
        y = __vmrglw(temp0, temp1);
        z = __vmrghw(temp2, temp3);
    }
    return Matrix44Affine(x, y, z, _asmGetZero());
}

/**
  \brief The rotation matrix about an axis.
  \param axis   The unit axis.
  \param angle  The angle, in radians.
*/
// 0x82AD6B08
inline Matrix44Affine Matrix44AffineFromAxisRotationAngle(const Vector3 &axis, const VecFloat &angle)
{
    XMMATRIX rotation = XMMatrixRotationAxis(axis.mV, angle.GetFloat());
    return Matrix44Affine(rotation.r[0], rotation.r[1], rotation.r[2], rotation.r[3]);
}

/**
  \brief The inverse of a matrix whose upper 3x3 is orthonormal: the transposed rotation and the
         negated translation rotated by it.
*/
// 0x82A5F800
inline Matrix44Affine InverseOfMatrixWithOrthonormal3x3(const Matrix44Affine &in)
{
    VectorIntrinsic zero = _asmGetZero();

    VectorIntrinsic negatePos = RW_MATH_VPU_Subtract_R(zero, in.wAxis.mV);

    VectorIntrinsic tempT[4];
    tempT[2] = RWMATH_VPU_DETAIL_VecMergeH(in.xAxis.mV, in.zAxis.mV);
    tempT[3] = RWMATH_VPU_DETAIL_VecMergeH(in.yAxis.mV, zero);
    tempT[0] = RWMATH_VPU_DETAIL_VecMergeL(in.xAxis.mV, in.zAxis.mV);
    tempT[1] = RWMATH_VPU_DETAIL_VecMergeL(in.yAxis.mV, zero);

    VectorIntrinsic transposedTransform[4];
    transposedTransform[0] = (VectorIntrinsic)RWMATH_VPU_DETAIL_VecMergeH(tempT[2], tempT[3]);
    transposedTransform[1] = (VectorIntrinsic)RWMATH_VPU_DETAIL_VecMergeL(tempT[2], tempT[3]);
    transposedTransform[2] = (VectorIntrinsic)RWMATH_VPU_DETAIL_VecMergeH(tempT[0], tempT[1]);

    VectorIntrinsic X, Y, Z;
    RW_MATH_VPU_Splat_I(X, negatePos, 0);
    RW_MATH_VPU_Splat_I(Y, negatePos, 1);
    RW_MATH_VPU_Splat_I(Z, negatePos, 2);

    RW_MATH_VPU_Mult(transposedTransform[3], Z, transposedTransform[2]);
    RW_MATH_VPU_MultAdd(transposedTransform[3], Y, transposedTransform[1], transposedTransform[3]);
    RW_MATH_VPU_MultAdd(transposedTransform[3], X, transposedTransform[0], transposedTransform[3]);
    return Matrix44Affine(transposedTransform[0], transposedTransform[1], transposedTransform[2], transposedTransform[3]);
}

/**
  \brief The rotation matrix about the x axis.
  \param angle  The angle, in radians.
*/
// 0x82B28988
inline Matrix44Affine Matrix44AffineFromXRotationAngle(const VecFloat &angle)
{
    XMMATRIX rotation = XMMatrixRotationX(angle.GetFloat());
    return Matrix44Affine(rotation.r[0], rotation.r[1], rotation.r[2], rotation.r[3]);
}

/**
  \brief The rotation matrix about the y axis.
  \param angle  The angle, in radians.
*/
// 0x82B28A28
inline Matrix44Affine Matrix44AffineFromYRotationAngle(const VecFloat &angle)
{
    XMMATRIX rotation = XMMatrixRotationY(angle.GetFloat());
    return Matrix44Affine(rotation.r[0], rotation.r[1], rotation.r[2], rotation.r[3]);
}

/**
  \brief The rotation matrix about the z axis.
  \param angle  The angle, in radians.
*/
// 0x82D12AC8
inline Matrix44Affine Matrix44AffineFromZRotationAngle(const VecFloat &angle)
{
    XMMATRIX rotation = XMMatrixRotationZ(angle.GetFloat());
    return Matrix44Affine(rotation.r[0], rotation.r[1], rotation.r[2], rotation.r[3]);
}

/**
  \brief The rotation of a matrix as an axis, an angle and a center: the matrix rotates about the
         line through center along unitAxis.
  \param matrix    The matrix (its upper 3x3 a rotation).
  \param unitAxis  Receives the unit axis of the rotation.
  \param angle     Receives the angle, in radians.
  \param center    Receives the point of the axis nearest the origin.
*/
// 0x82D9E968
inline void QueryRotate(const Matrix44Affine &matrix, Vector3 &unitAxis, VecFloat &angle, Vector3 &center)
{
    // The antisymmetric part of the rotation is 2sin(angle) * axis, its trace 1 + 2cos(angle).
    Vector3 twoSinThetaAxis;
    twoSinThetaAxis.X() = matrix.yAxis.Z() - matrix.zAxis.Y();
    twoSinThetaAxis.Y() = matrix.zAxis.X() - matrix.xAxis.Z();
    twoSinThetaAxis.Z() = matrix.xAxis.Y() - matrix.yAxis.X();
    VecFloat twoCosTheta = matrix.xAxis.X() + matrix.yAxis.Y() + matrix.zAxis.Z() - GetVecFloat_One();
    VecFloat twoSinTheta = Magnitude(twoSinThetaAxis);
    if (twoSinTheta > GetVecFloat_Zero())
    {
        const VecFloat lrRecipLength = GetVecFloat_One() / twoSinTheta;
        unitAxis = twoSinThetaAxis * lrRecipLength;
    }
    else
    {
        unitAxis = Vector3(0.0f, 0.0f, 0.0f);
    }
    angle = ATan2(twoSinTheta, twoCosTheta);

    // A rotation by pi has no antisymmetric part: take the axis from the symmetric part.
    if ((twoSinTheta <= VecFloat(fpu::MINIMUM_RECIPROCAL)) && (twoCosTheta <= GetVecFloat_Zero()))
    {
        unitAxis = QueryRotateDegenerateUnitAxis(matrix);
    }

    Vector3 axisXpos = Cross(unitAxis, matrix.wAxis);
    center = Cross(axisXpos, unitAxis) * VecFloat(0.5f);
    center += axisXpos * (VecFloat(0.5f) * twoSinTheta / (VecFloat(2.0f) - twoCosTheta));
}

/**
  \brief Interpolates between two rigid transforms: the rotation about the axis between them
         (a plain lerp of the rows when the angle is small) and the translation linearly.
  \param lFrom     The transform at 0.
  \param lTo       The transform at 1.
  \param lrParam   The interpolation parameter.
  \param lprAngle  Receives the angle still to rotate from the result to lTo.
  \return          The interpolated transform.
*/
// 0x82D9ECC8
inline Matrix44Affine SLerp(const Matrix44Affine &lFrom, const Matrix44Affine &lTo, const VecFloat &lrParam, VecFloat &lprAngle)
{
    // Do we need to interpolate?
    if (lrParam <= GetVecFloat_Zero())
    {
        lprAngle = AngleBetweenVectors(lFrom.zAxis, lTo.zAxis);
        return lFrom;
    }

    if (lrParam >= GetVecFloat_One())
    {
        lprAngle = GetVecFloat_Zero();
        return lTo;
    }

    Matrix44Affine lReturnmatrix;
    Matrix44Affine lScratch;
    Vector3 axis;
    Vector3 lCentre;
    VecFloat lrAngle;

    // Interpolate - lerp or slerp? (the transpose is the inverse of the orthonormal lFrom)
    lScratch = Mult(Transpose(lFrom), lTo);

    QueryRotate(lScratch, axis, lrAngle, lCentre);

    // Lerp? (faster than slerp)
    if (lrAngle < VecFloat(fpu::MATRIX_MIN_SLERP_ANGLE))
    {
        // Get lerp matrix
        Matrix44Affine lLerpmat;

        lLerpmat.xAxis = lTo.xAxis - lFrom.xAxis;
        lLerpmat.yAxis = lTo.yAxis - lFrom.yAxis;
        lLerpmat.zAxis = lTo.zAxis - lFrom.zAxis;
        lLerpmat.wAxis = lTo.wAxis - lFrom.wAxis;

        // Do lerp
        lLerpmat.xAxis = lLerpmat.xAxis * lrParam;
        lLerpmat.yAxis = lLerpmat.yAxis * lrParam;
        lLerpmat.zAxis = lLerpmat.zAxis * lrParam;
        lLerpmat.wAxis = lLerpmat.wAxis * lrParam;

        lReturnmatrix.xAxis = Normalize(lFrom.xAxis + lLerpmat.xAxis);
        lReturnmatrix.yAxis = Normalize(lFrom.yAxis + lLerpmat.yAxis);
        lReturnmatrix.zAxis = Normalize(lFrom.zAxis + lLerpmat.zAxis);
        lReturnmatrix.wAxis = lFrom.wAxis + lLerpmat.wAxis;
    }
    else
    {
        // SLerp
        Matrix44Affine lRotatematrix;

        Vector3 lStartPos = lFrom.wAxis;
        Vector3 lEndPos = lTo.wAxis;

        // Remove the translation for now
        lReturnmatrix = lFrom;
        lReturnmatrix.wAxis = GetVector3_Zero();

        // Rotate the new matrix
        lRotatematrix = Matrix44AffineFromAxisRotationAngle(axis, lrAngle * lrParam);
        lReturnmatrix = Mult(lReturnmatrix, lRotatematrix);

        // Do linear interpolation on position
        lReturnmatrix.wAxis = (lEndPos - lStartPos) * lrParam + lStartPos;
    }

    lprAngle = lrAngle - (lrAngle * lrParam);
    return lReturnmatrix;
}

/**
  \brief Orthonormalizes the upper 3x3 of a matrix, keeping its translation.

  The rows are normalized; then the two rows closest to orthogonal (or, when a row has zero
  length, the two others) are kept and the third is rebuilt from their cross product, the second
  of them from the cross product of the third and the first.

  \param matrix  The matrix.
  \return        The matrix with an orthonormal upper 3x3.
*/
// 0x82B28AC8
inline Matrix44Affine OrthoNormalize3x3(const Matrix44Affine &matrix)
{
    Vector3 *vpU, *vpV, *vpW;

    Vector3 right      = Normalize(matrix.xAxis);
    Vector3 up         = Normalize(matrix.yAxis);
    Vector3 at         = Normalize(matrix.zAxis);
    const Vector3 &pos = matrix.wAxis;

    Vector3 vInner(Magnitude(matrix.xAxis),
                   Magnitude(matrix.yAxis),
                   Magnitude(matrix.zAxis));

    if (vInner.X() > GetVecFloat_Zero())
    {
        if (vInner.Y() > GetVecFloat_Zero())
        {
            if (vInner.Z() > GetVecFloat_Zero())
            {
                Vector3 vOuter(Abs(Dot(up, at)), Abs(Dot(at, right)), Abs(Dot(right, up)));
                if (vOuter.X() < vOuter.Y())
                {
                    if (vOuter.X() < vOuter.Z())
                    {
                        vpU = &up;
                        vpV = &at;
                        vpW = &right;
                    }
                    else
                    {
                        vpU = &right;
                        vpV = &up;
                        vpW = &at;
                    }
                }
                else
                {
                    if (vOuter.Y() < vOuter.Z())
                    {
                        vpU = &at;
                        vpV = &right;
                        vpW = &up;
                    }
                    else
                    {
                        vpU = &right;
                        vpV = &up;
                        vpW = &at;
                    }
                }
            }
            else
            {
                vpU = &right;
                vpV = &up;
                vpW = &at;
            }
        }
        else
        {
            vpU = &at;
            vpV = &right;
            vpW = &up;
        }
    }
    else
    {
        vpU = &up;
        vpV = &at;
        vpW = &right;
    }
    *vpW = Normalize(Cross(*vpU, *vpV));
    *vpV = Normalize(Cross(*vpW, *vpU));
    Matrix44Affine result(
        right.mV,
        up.mV,
        at.mV,
        pos.mV);
    return result;
}

} // namespace vpu
} // namespace math
} // namespace rw

#endif // RW_MATH_VPU_DETAIL_XBOX2_MATRIX44AFFINE_OPERATION_PLATFORM_INLINE_H
