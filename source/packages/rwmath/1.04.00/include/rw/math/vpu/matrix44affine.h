// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::math::vpu::Matrix44Affine: affine transform of four Vector3 rows (x, y and z axes and the position w),
/// the VMX (vpu) flavour of the RenderWare math library.

#ifndef RW_MATH_VPU_MATRIX44AFFINE_H
#define RW_MATH_VPU_MATRIX44AFFINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "vector3.h"

namespace rw {
namespace math {
namespace vpu {

class Matrix44;
class Quaternion;
class Vector4;

/// 4x3 affine transform stored as four Vector3 rows (x, y and z axes and the position w).
class Matrix44Affine
{
public:
    /// Marks the matrix as 16-byte aligned (each row is a vector register).
    enum
    {
        IsAligned = 1,
    };

    typedef const Matrix44Affine &InParam;
    typedef Matrix44Affine &OutParam;
    typedef Matrix44Affine &InOutParam;
    Vector3 xAxis;
    Vector3 yAxis;
    Vector3 zAxis;
    Vector3 wAxis;

    Matrix44Affine(const Matrix44AffinePacked &);

    Matrix44Affine(const Quaternion &q, const Vector3 &pos);

    Matrix44Affine(const float *);

    Matrix44Affine(float m0, float m1, float m2, float m3, float m4, float m5, float m6, float m7, float m8, float m9, float m10, float m11);

    Matrix44Affine(const __vector4 &row0, const __vector4 &row1, const __vector4 &row2, const __vector4 &row3);

    Matrix44Affine(const Vector3 &row0, const Vector3 &row1, const Vector3 &row2, const Vector3 &row3);

#if !RW_MATH_VPU_IMPLICIT_COPY
    Matrix44Affine(const Matrix44Affine &m);
#endif

    Matrix44Affine(const Matrix44 &m);

    Matrix44Affine();

    Matrix44Affine &operator=(const Matrix44Affine &m);

    void SetZero();

    void SetIdentity();

    void Set(const Vector3 &row0, const Vector3 &row1, const Vector3 &row2, const Vector3 &row3);

    void Set(float m0, float m1, float m2, float m3, float m4, float m5, float m6, float m7, float m8, float m9, float m10, float m11);

    void SetElem(int, int, const VecFloatRefIndex &);

    void SetElem(int row, int col, const VecFloat &f);

    void SetElem(int i, const VecFloat &f);

    void SetElem(int, const VecFloatRefIndex &);

    void SetRow(int i, const Vector3 &v);

    void SetX(const Vector3 &v);

    void SetY(const Vector3 &v);

    void SetZ(const Vector3 &v);

    void SetW(const Vector3 &v);

    const VecFloatRefIndex GetElem(int, int) const;

    VecFloatRefIndex GetElem(int row, int col);

    const VecFloatRefIndex GetElem(int i) const;

    VecFloatRefIndex GetElem(int i);

    const VecFloatRefIndex operator()(int, int) const;

    VecFloatRefIndex operator()(int, int);

    const Vector3 &GetRow(int i) const;

    Vector3 &GetRow(int i);

    const Vector3 &GetX() const;

    Vector3 &GetX();

    const Vector3 &GetY() const;

    Vector3 &GetY();

    const Vector3 &GetZ() const;

    Vector3 &GetZ();

    const Vector3 &GetW() const;

    Vector3 &GetW();

    const Vector3 &XAxis() const;

    Vector3 &XAxis();

    const Vector3 &YAxis() const;

    Vector3 &YAxis();

    const Vector3 &ZAxis() const;

    Vector3 &ZAxis();

    const Vector3 &WAxis() const;

    Vector3 &WAxis();

    const Vector3 &Right() const;

    Vector3 &Right();

    const Vector3 &Up() const;

    Vector3 &Up();

    const Vector3 &At() const;

    Vector3 &At();

    const Vector3 &Pos() const;

    Vector3 &Pos();

    Vector4 GetXColumn() const;

    Vector4 GetYColumn() const;

    Vector4 GetZColumn() const;

    void SetXColumn(const Vector4 &);

    void SetYColumn(const Vector4 &);

    void SetZColumn(const Vector4 &);
};

} // namespace vpu
} // namespace math
} // namespace rw

// The inline functions, included at the end as in the reference.
#include "rw/math/vpu/detail/matrix44affine_type_inline.h"

#endif // RW_MATH_VPU_MATRIX44AFFINE_H
