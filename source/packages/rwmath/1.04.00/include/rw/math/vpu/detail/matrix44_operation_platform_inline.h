// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The VMX implementations of the rw::math::vpu::Matrix44 operations: scale/translation and
/// diagonal matrices, the determinant, vector and matrix products, transpose and inverse, the
/// rotation matrices, translation, QueryRotate, SLerp, SLerpByAngle and the 3x3
/// orthonormalization.
///
/// Written as the reference (RenderWare math vpu/detail/matrix44_operation_platform_inline.h); the
/// PDB line numbers of this version are those of rwmath 1.02.00's file, whose forms it has where
/// it differs from the later reference: Transpose fills a Matrix44 in place, QueryRotate sets the
/// axis elements one by one and uses 0.5 and 2 as VecFloat(float), SLerp tests lrParam <= 0 (the
/// angle between the z axes) before lrParam >= 1, and SLerpByAngle zeroes the angle with a float.
/// The functions without a copy in the binary are written as that file too.

#ifndef RW_MATH_VPU_DETAIL_MATRIX44_OPERATION_PLATFORM_INLINE_H
#define RW_MATH_VPU_DETAIL_MATRIX44_OPERATION_PLATFORM_INLINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/fpu/constants.h"
#include "rw/math/vpu/vector3.h"
#include "rw/math/vpu/vector4.h"
#include "rw/math/vpu/matrix44.h"
#include "rw/math/vpu/matrix44affine.h"
#include "rw/math/vpu/detail/vector_intrinsic_operation_inline.h"
#include "rw/math/vpu/detail/constants_operation_inline.h"
#include "rw/math/vpu/detail/vec_float_operation_inline.h"
#include "rw/math/vpu/detail/scalar_operation_inline.h"
#include "rw/math/vpu/detail/xbox2/trig_operation_inline.h"
#include "rw/math/vpu/detail/vector3_operation_inline.h"
#include "rw/math/vpu/detail/vector4_operation_inline.h"
#include "rw/math/vpu/detail/matrix44_type_inline.h"

namespace rw {
namespace math {
namespace vpu {

// Defined in matrix44_operation_inline.h, which includes this file first.
inline Vector3 QueryRotateDegenerateUnitAxis(const Matrix44 &matrix);
inline Matrix44 &operator*=(Matrix44 &m, const VecFloat &a);

/**
  \brief The matrix that scales by scale, then translates by trans.
*/
inline Matrix44 Matrix44FromScaleTranslation(const Vector3 &scale, const Vector3 &trans)
{
    // scale.X(), zero, zero, zero,
    // zero, scale.Y(), zero, zero,
    // zero, zero, scale.Z(), zero,
    // trans.X(), trans.Y(), trans.Z(), one
    VectorIntrinsic zero = RW_MATH_VPU_GetZero_R();
    VectorIntrinsic row0 = zero;
    VectorIntrinsic row1 = zero;
    VectorIntrinsic row2 = zero;
    VectorIntrinsic row3 = trans.mV;

    row0 = _asmSwizzleStore<VectorAxisX, VectorAxisX>(row0, scale.mV);
    row1 = _asmSwizzleStore<VectorAxisY, VectorAxisY>(row1, scale.mV);
    row2 = _asmSwizzleStore<VectorAxisZ, VectorAxisZ>(row2, scale.mV);
    row3 = _asmSwizzleStore<VectorAxisW, VectorAxisW>(row3, RW_MATH_VPU_GetOne_R());

    return Matrix44(Vector4(row0), Vector4(row1), Vector4(row2), Vector4(row3));
}

/**
  \brief The diagonal matrix with a in all four diagonal elements.
*/
inline Matrix44 Matrix44FromDiagonal(const VecFloat &a)
{
    // a, 0, 0, 0,
    // 0, a, 0, 0,
    // 0, 0, a, 0,
    // 0, 0, 0, a
    VectorIntrinsic zero = RW_MATH_VPU_GetZero_R();
    VectorIntrinsic row0 = zero;
    VectorIntrinsic row1 = zero;
    VectorIntrinsic row2 = zero;
    VectorIntrinsic row3 = zero;

    row0 = _asmSwizzleStore<VectorAxisX, VectorAxisX>(row0, a.mV);
    row1 = _asmSwizzleStore<VectorAxisY, VectorAxisX>(row1, a.mV);
    row2 = _asmSwizzleStore<VectorAxisZ, VectorAxisX>(row2, a.mV);
    row3 = _asmSwizzleStore<VectorAxisW, VectorAxisX>(row3, a.mV);

    return Matrix44(Vector4(row0), Vector4(row1), Vector4(row2), Vector4(row3));
}

inline VecFloat Determinant(const Matrix44 &m)
{
    VectorIntrinsic d;
    _asmDeterminant(d, m.xAxis.mV, m.yAxis.mV, m.zAxis.mV, m.wAxis.mV);
    return VecFloat(d);
}

/**
  \brief The row vector v times m: v.x * row 0 + v.y * row 1 + v.z * row 2 + v.w * row 3.
*/
// 0x82A69B80
inline Vector4 Mult(const Vector4 &v, const Matrix44 &m)
{
    VectorIntrinsic x, y, z, w, result;

    RW_MATH_VPU_Splat_I(x, v.mV, VectorAxisX);
    RW_MATH_VPU_Splat_I(y, v.mV, VectorAxisY);
    RW_MATH_VPU_Splat_I(z, v.mV, VectorAxisZ);
    RW_MATH_VPU_Splat_I(w, v.mV, VectorAxisW);

    RW_MATH_VPU_Mult(result, m.xAxis.mV, x);
    RW_MATH_VPU_MultAdd(result, m.yAxis.mV, y, result);
    RW_MATH_VPU_MultAdd(result, m.zAxis.mV, z, result);
    RW_MATH_VPU_MultAdd(result, m.wAxis.mV, w, result);

    return Vector4(result);
}

/**
  \brief The matrix product m * b (each row of m transformed by b).
*/
// 0x82A69BE0
inline Matrix44 Mult(const Matrix44 &m, const Matrix44 &b)
{
    return Matrix44(
        Mult(m.xAxis, b),
        Mult(m.yAxis, b),
        Mult(m.zAxis, b),
        Mult(m.wAxis, b)
        );
}

/**
  \brief The product of an affine matrix and b, the affine matrix's last column taken as
         (0, 0, 0, 1).
*/
inline Matrix44 Mult(const Matrix44Affine &m, const Matrix44 &b)
{
    VectorIntrinsic vs[4], temp[4], result[4];

    RW_MATH_VPU_Splat_I(vs[0], m.xAxis.mV, VectorAxisX);
    RW_MATH_VPU_Splat_I(vs[1], m.yAxis.mV, VectorAxisX);
    RW_MATH_VPU_Splat_I(vs[2], m.zAxis.mV, VectorAxisX);
    RW_MATH_VPU_Splat_I(vs[3], m.wAxis.mV, VectorAxisX);

    RW_MATH_VPU_Mult(temp[0], vs[0], b.xAxis.mV);
    RW_MATH_VPU_Mult(temp[1], vs[1], b.xAxis.mV);
    RW_MATH_VPU_Mult(temp[2], vs[2], b.xAxis.mV);
    RW_MATH_VPU_MultAdd(temp[3], vs[3], b.xAxis.mV, b.wAxis.mV);

    RW_MATH_VPU_Splat_I(vs[0], m.xAxis.mV, VectorAxisY);
    RW_MATH_VPU_Splat_I(vs[1], m.yAxis.mV, VectorAxisY);
    RW_MATH_VPU_Splat_I(vs[2], m.zAxis.mV, VectorAxisY);
    RW_MATH_VPU_Splat_I(vs[3], m.wAxis.mV, VectorAxisY);

    RW_MATH_VPU_MultAdd(temp[0], vs[0], b.yAxis.mV, temp[0]);
    RW_MATH_VPU_MultAdd(temp[1], vs[1], b.yAxis.mV, temp[1]);
    RW_MATH_VPU_MultAdd(temp[2], vs[2], b.yAxis.mV, temp[2]);
    RW_MATH_VPU_MultAdd(temp[3], vs[3], b.yAxis.mV, temp[3]);

    RW_MATH_VPU_Splat_I(vs[0], m.xAxis.mV, VectorAxisZ);
    RW_MATH_VPU_Splat_I(vs[1], m.yAxis.mV, VectorAxisZ);
    RW_MATH_VPU_Splat_I(vs[2], m.zAxis.mV, VectorAxisZ);
    RW_MATH_VPU_Splat_I(vs[3], m.wAxis.mV, VectorAxisZ);

    RW_MATH_VPU_MultAdd(result[0], vs[0], b.zAxis.mV, temp[0]);
    RW_MATH_VPU_MultAdd(result[1], vs[1], b.zAxis.mV, temp[1]);
    RW_MATH_VPU_MultAdd(result[2], vs[2], b.zAxis.mV, temp[2]);
    RW_MATH_VPU_MultAdd(result[3], vs[3], b.zAxis.mV, temp[3]);

    return Matrix44(result[0], result[1], result[2], result[3]);
}

// 0x82A1A300
inline Matrix44 Transpose(const Matrix44 &m)
{
    Matrix44 r;
    RW_MATH_VPU_TransposeA4V4(r.xAxis.mV, r.yAxis.mV, r.zAxis.mV, r.wAxis.mV,
                              m.xAxis.mV, m.yAxis.mV, m.zAxis.mV, m.wAxis.mV);
    return r;
}

/**
  \brief The inverse of m.
  \param determinant  Receives the determinant of m.
*/
// 0x82DF04D8
inline Matrix44 Inverse(const Matrix44 &m, VecFloat &determinant)
{
    Matrix44 r;
    _asmInverse(determinant.mV, r.xAxis.mV, r.yAxis.mV, r.zAxis.mV, r.wAxis.mV, m.xAxis.mV, m.yAxis.mV, m.zAxis.mV, m.wAxis.mV);

    return r;
}

/**
  \brief The rotation by angle (radians) about the unit vector axis, without translation.
*/
// 0x82E90600
inline Matrix44 Matrix44FromAxisRotationAngle(const Vector3 &axis, const VecFloat &angle)
{
    VecFloat s, c;

    SinCos(angle, s, c);
    VecFloat t = GetVecFloat_One() - c;
    VecFloat tx = t * axis.X();
    VecFloat ty = t * axis.Y();
    VecFloat tz = t * axis.Z();
    VecFloat sx = s * axis.X();
    VecFloat sy = s * axis.Y();
    VecFloat sz = s * axis.Z();

    const VecFloat zero(RW_MATH_VPU_GetZero_R());
    const VecFloat one(RW_MATH_VPU_GetOne_R());
    return Matrix44(
        tx * axis.X() + c,
        tx * axis.Y() + sz,
        tx * axis.Z() - sy,
        zero,

        ty * axis.X() - sz,
        ty * axis.Y() + c,
        ty * axis.Z() + sx,
        zero,

        tz * axis.X() + sy,
        tz * axis.Y() - sx,
        tz * axis.Z() + c,
        zero,

        zero,
        zero,
        zero,
        one
        );
}

inline Matrix44 Matrix44FromXRotationAngle(const VecFloat &angle)
{
    VecFloat s, c;
    SinCos(angle, s, c);
    const VecFloat zero(RW_MATH_VPU_GetZero_R());
    const VecFloat one(RW_MATH_VPU_GetOne_R());
    return Matrix44(
        one, zero, zero, zero,
        zero, c, s, zero,
        zero, -s, c, zero,
        zero, zero, zero, one
        );
}

inline Matrix44 Matrix44FromYRotationAngle(const VecFloat &angle)
{
    VecFloat s, c;
    SinCos(angle, s, c);
    const VecFloat zero(RW_MATH_VPU_GetZero_R());
    const VecFloat one(RW_MATH_VPU_GetOne_R());
    return Matrix44(
        c, zero, -s, zero,
        zero, one, zero, zero,
        s, zero, c, zero,
        zero, zero, zero, one);
}

inline Matrix44 Matrix44FromZRotationAngle(const VecFloat &angle)
{
    VecFloat s, c;
    SinCos(angle, s, c);
    const VecFloat zero(RW_MATH_VPU_GetZero_R());
    const VecFloat one(RW_MATH_VPU_GetOne_R());
    return Matrix44(
        c, s, zero, zero,
        -s, c, zero, zero,
        zero, zero, one, zero,
        zero, zero, zero, one);
}

/**
  \brief Inverts the upper left 3x3 matrix and leaves all other matrix entries unchanged.
  \param determinant  Receives the determinant of the 3x3 part.
*/
inline Matrix44 Inverse3x3(const Matrix44 &m, VecFloat &determinant)
{
    Matrix44 r;

    RW_MATH_VPU_InverseA3V3(determinant.mV, r.xAxis.mV, r.yAxis.mV, r.zAxis.mV, m.xAxis.mV, m.yAxis.mV, m.zAxis.mV);

    RW_MATH_VPU_SwizzleStore_I_I(r.xAxis.mV, r.xAxis.mV, VectorAxisW, m.xAxis.mV, VectorAxisW);
    RW_MATH_VPU_SwizzleStore_I_I(r.yAxis.mV, r.yAxis.mV, VectorAxisW, m.yAxis.mV, VectorAxisW);
    RW_MATH_VPU_SwizzleStore_I_I(r.zAxis.mV, r.zAxis.mV, VectorAxisW, m.zAxis.mV, VectorAxisW);
    r.wAxis.mV = m.wAxis.mV;

    return r;
}

/**
  \brief m with its upper left 3x3 transposed; the other elements are kept.
*/
inline Matrix44 Matrix44TransposeRotationalComponent(const Matrix44 &m)
{
    Matrix44 r;
    RW_MATH_VPU_TransposeA3V3(r.xAxis.mV, r.yAxis.mV, r.zAxis.mV, m.xAxis.mV, m.yAxis.mV, m.zAxis.mV);

    RW_MATH_VPU_SwizzleStore_I_I(r.xAxis.mV, r.xAxis.mV, VectorAxisW, m.xAxis.mV, VectorAxisW);
    RW_MATH_VPU_SwizzleStore_I_I(r.yAxis.mV, r.yAxis.mV, VectorAxisW, m.yAxis.mV, VectorAxisW);
    RW_MATH_VPU_SwizzleStore_I_I(r.zAxis.mV, r.zAxis.mV, VectorAxisW, m.zAxis.mV, VectorAxisW);
    r.wAxis.mV = m.wAxis.mV;

    return r;
}

/**
  \brief m translated by trans in its own frame: trans is rotated by m's upper 3x3 and added to
         its position row.
*/
// 0x82DF7380
inline Matrix44 Matrix44Translate(const Matrix44 &m, const Vector3 &trans)
{
    // multiply translations by current matrix
    Vector4 translationVector(
        (trans.X() * m.GetElem(0)) + (trans.Y() * m.GetElem(4)) + (trans.Z() * m.GetElem(8)),
        (trans.X() * m.GetElem(1)) + (trans.Y() * m.GetElem(5)) + (trans.Z() * m.GetElem(9)),
        (trans.X() * m.GetElem(2)) + (trans.Y() * m.GetElem(6)) + (trans.Z() * m.GetElem(10)),
        GetVecFloat_Zero()
        );

    // and translate current matrix by rotated translation
    return Matrix44(
        m.GetRow(0),
        m.GetRow(1),
        m.GetRow(2),
        m.GetRow(3) + translationVector
        );
}

/**
  \brief The rotation of a matrix as an axis, an angle and a center: the matrix rotates about the
         line through center along unitAxis.
  \param matrix    The matrix (its upper 3x3 a rotation).
  \param unitAxis  Receives the unit axis of the rotation.
  \param angle     Receives the angle, in radians.
  \param center    Receives the point of the axis nearest the origin.
*/
// 0x82E93690
inline void QueryRotate(const Matrix44 &matrix, Vector3 &unitAxis, VecFloat &angle, Vector3 &center)
{
    // The antisymmetric part of the rotation is 2sin(angle) * axis, its trace 1 + 2cos(angle).
    Vector3 twoSinThetaAxis;
    VecFloat twoCosTheta = matrix.xAxis.X() + matrix.yAxis.Y() + matrix.zAxis.Z() - GetVecFloat_One();
    twoSinThetaAxis.X() = matrix.yAxis.Z() - matrix.zAxis.Y();
    twoSinThetaAxis.Y() = matrix.zAxis.X() - matrix.xAxis.Z();
    twoSinThetaAxis.Z() = matrix.xAxis.Y() - matrix.yAxis.X();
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

    Vector3 axisXpos = Cross(unitAxis, GetXYZ(matrix.wAxis));
    center = Cross(axisXpos, unitAxis) * VecFloat(0.5f);
    center += axisXpos * (VecFloat(0.5f) * twoSinTheta / (VecFloat(2.0f) - twoCosTheta));
}

/**
  \brief Interpolates between two transforms: the rotation about the axis between them (a plain
         lerp of the rows when the angle is small) and the translation linearly.
  \param lFrom     The transform at 0.
  \param lTo       The transform at 1.
  \param lrParam   The interpolation parameter.
  \param lprAngle  Receives the angle still to rotate from the result to lTo.
  \return          The interpolated transform.
*/
// 0x82E939F0
inline Matrix44 SLerp(const Matrix44 &lFrom, const Matrix44 &lTo, const VecFloat &lrParam, VecFloat &lprAngle)
{
    Matrix44 lReturnmatrix;
    Matrix44 lScratch;
    Vector3 axis;
    Vector3 lCentre;
    VecFloat lrAngle;

    // Do we need to interpolate?
    if (lrParam <= GetVecFloat_Zero())
    {
        lprAngle = AngleBetweenVectors(GetXYZ(lFrom.zAxis), GetXYZ(lTo.zAxis));
        return lFrom;
    }
    else if (lrParam >= GetVecFloat_One())
    {
        lprAngle = GetVecFloat_Zero();
        return lTo;
    }

    // Interpolate - lerp or slerp? (the transpose is the inverse of the orthonormal lFrom)
    lScratch = Mult(Transpose(lFrom), lTo);

    QueryRotate(lScratch, axis, lrAngle, lCentre);

    // Lerp? (faster than slerp)
    if (lrAngle < VecFloat(fpu::MATRIX_MIN_SLERP_ANGLE))
    {
        // Get lerp matrix
        Matrix44 lLerpmat;

        lLerpmat.xAxis = lTo.xAxis - lFrom.xAxis;
        lLerpmat.yAxis = lTo.yAxis - lFrom.yAxis;
        lLerpmat.zAxis = lTo.zAxis - lFrom.zAxis;
        lLerpmat.wAxis = lTo.wAxis - lFrom.wAxis;

        // Do lerp
        lLerpmat *= lrParam;

        lReturnmatrix.xAxis = Normalize(lFrom.xAxis + lLerpmat.xAxis);
        lReturnmatrix.yAxis = Normalize(lFrom.yAxis + lLerpmat.yAxis);
        lReturnmatrix.zAxis = Normalize(lFrom.zAxis + lLerpmat.zAxis);
        lReturnmatrix.wAxis = lFrom.wAxis + lLerpmat.wAxis;
    }
    else
    {
        // SLerp
        Matrix44 lRotatematrix;

        Vector4 lStartPos = lFrom.wAxis;
        Vector4 lEndPos = lTo.wAxis;

        // Remove the translation for now
        lReturnmatrix = lFrom;
        lReturnmatrix.wAxis = GetVector4_WAxis();

        // Rotate the new matrix
        lRotatematrix = Matrix44FromAxisRotationAngle(axis, (lrAngle * lrParam));
        lReturnmatrix = Mult(lReturnmatrix, lRotatematrix);

        // Do linear interpolation on position
        lReturnmatrix.wAxis = (lEndPos - lStartPos) * lrParam + lStartPos;
    }

    lprAngle = lrAngle - (lrAngle * lrParam);
    return lReturnmatrix;
}

/**
  \brief Rotates lFrom towards lTo about the axis between them by at most lrMaxAngle, keeping
         lFrom's translation.
  \param lprAngle  Receives the angle still to rotate from the result to lTo.
*/
inline Matrix44 SLerpByAngle(const Matrix44 &lFrom, const Matrix44 &lTo, const VecFloat &lrMaxAngle, VecFloat &lprAngle)
{
    Matrix44 lReturnmatrix;
    Matrix44 lRotatematrix;
    Vector3 axis;
    Vector3 lCentre;
    VecFloat lrAngle;
    VecFloat lrDeltaAngle;

    // Get axis and angle between From and To
    Matrix44 lScratch = Transpose(lFrom);
    lScratch = Mult(lScratch, lTo);

    QueryRotate(lScratch, axis, lrAngle, lCentre);
    // (the tolerance is IsZero's default argument in the operation header)
    if (IsZero(axis, VecFloat(fpu::EPSILON)))
    {
        lprAngle = 0.0f;
        return lTo;
    }

    // Copy from and remove translation
    Vector4 lPosBackup = lFrom.wAxis;
    lReturnmatrix = lFrom;
    lReturnmatrix.wAxis = GetVector4_WAxis();

    // Rotate about axis by no more than maximum specified angle
    lrDeltaAngle = Min(lrAngle, lrMaxAngle);

    lRotatematrix = Matrix44FromAxisRotationAngle(axis, lrDeltaAngle);
    lReturnmatrix = Mult(lReturnmatrix, lRotatematrix);

    // Put back original translation
    lReturnmatrix.wAxis = lPosBackup;

    lprAngle = lrAngle - lrDeltaAngle;

    return lReturnmatrix;
}

/**
  \brief Orthonormalizes the upper 3x3 of a matrix, keeping its translation; the last column
         becomes (0, 0, 0, 1).

  The rows are normalized; then the two rows closest to orthogonal (or, when a row has zero
  length, the two others) are kept and the third is rebuilt from their cross product, the second
  of them from the cross product of the third and the first.
*/
inline Matrix44 OrthoNormalize3x3(const Matrix44 &matrix)
{
    Vector3 *vpU, *vpV, *vpW;

    Vector3 right = Normalize(GetXYZ(matrix.xAxis));
    Vector3 up = Normalize(GetXYZ(matrix.yAxis));
    Vector3 at = Normalize(GetXYZ(matrix.zAxis));
    const Vector4 &pos = matrix.wAxis;

    Vector3 vInner(Magnitude(GetXYZ(matrix.xAxis)),
                   Magnitude(GetXYZ(matrix.yAxis)),
                   Magnitude(GetXYZ(matrix.zAxis)));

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
    Matrix44 result(
        right.mV,
        up.mV,
        at.mV,
        pos.mV
        );

    // Set the last column to [0,0,0,1]
    result.xAxis.W() = 0.0f;
    result.yAxis.W() = 0.0f;
    result.zAxis.W() = 0.0f;
    result.wAxis.W() = 1.0f;
    return result;
}

} // namespace vpu
} // namespace math
} // namespace rw

#endif // RW_MATH_VPU_DETAIL_MATRIX44_OPERATION_PLATFORM_INLINE_H
