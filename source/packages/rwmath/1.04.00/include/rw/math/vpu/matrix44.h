// (c) Electronic Arts. All Rights Reserved.
/// \file
/// rw::math::vpu::Matrix44: a 4x4 matrix of four Vector4 rows, the VMX (vpu) flavour of the
/// RenderWare math library.

#ifndef RW_MATH_VPU_MATRIX44_H
#define RW_MATH_VPU_MATRIX44_H

#if defined _MSC_VER
    #pragma once
#endif

#include "vector4.h"
#include "rw/math/vpu/detail/vec_float_type_inline.h"

namespace rw {
namespace math {
namespace vpu {

class Matrix44Affine;

/// A 4x4 matrix stored as four Vector4 rows (x, y and z axes and the position w); 16-byte aligned.
class Matrix44
{
public:
    enum
    {
        IsAligned = 1,
    };

    typedef const Matrix44 &InParam;
    typedef Matrix44 &OutParam;
    typedef Matrix44 &InOutParam;
    Vector4 xAxis;
    Vector4 yAxis;
    Vector4 zAxis;
    Vector4 wAxis;

    Matrix44(const float *m);

    Matrix44(float m0, float m1, float m2, float m3, float m4, float m5, float m6, float m7, float m8, float m9, float m10, float m11, float m12, float m13, float m14, float m15);

    Matrix44(const __vector4 &row0, const __vector4 &row1, const __vector4 &row2, const __vector4 &row3);

    Matrix44(const Vector4 &row0, const Vector4 &row1, const Vector4 &row2, const Vector4 &row3);

    Matrix44(const Matrix44AffinePacked &m);

    Matrix44(const Matrix44Affine &m);

#if !RW_MATH_VPU_IMPLICIT_COPY
    Matrix44(const Matrix44 &m);
#endif

    Matrix44();

    Matrix44 &operator=(const Matrix44 &m);

    void SetZero();

    void SetIdentity();

    void Set(const Vector4 &row0, const Vector4 &row1, const Vector4 &row2, const Vector4 &row3);

    void Set(float m0, float m1, float m2, float m3, float m4, float m5, float m6, float m7, float m8, float m9, float m10, float m11, float m12, float m13, float m14, float m15);

    const VecFloatRefIndex GetElem(int row, int column) const;

    VecFloatRefIndex GetElem(int row, int column);

    const VecFloatRefIndex GetElem(int i) const;

    VecFloatRefIndex GetElem(int i);

    const VecFloatRefIndex operator()(int row, int column) const;

    VecFloatRefIndex operator()(int row, int column);

    const Vector4 &GetRow(int i) const;

    Vector4 &GetRow(int i);

    const Vector4 &GetX() const;

    Vector4 &GetX();

    const Vector4 &GetY() const;

    Vector4 &GetY();

    const Vector4 &GetZ() const;

    Vector4 &GetZ();

    const Vector4 &GetW() const;

    Vector4 &GetW();

    const Vector4 &XAxis() const;

    Vector4 &XAxis();

    const Vector4 &YAxis() const;

    Vector4 &YAxis();

    const Vector4 &ZAxis() const;

    Vector4 &ZAxis();

    const Vector4 &WAxis() const;

    Vector4 &WAxis();

    const Vector4 &Right() const;

    Vector4 &Right();

    const Vector4 &Up() const;

    Vector4 &Up();

    const Vector4 &At() const;

    Vector4 &At();

    const Vector4 &Pos() const;

    Vector4 &Pos();

    Vector4 GetXColumn() const;

    Vector4 GetYColumn() const;

    Vector4 GetZColumn() const;

    Vector4 GetWColumn() const;

    void SetXColumn(const Vector4 &v);

    void SetYColumn(const Vector4 &v);

    void SetZColumn(const Vector4 &v);

    void SetWColumn(const Vector4 &v);

    void SetElem(int row, int col, const VecFloatRefIndex &f);

    void SetElem(int row, int col, const VecFloat &f);

    void SetElem(int i, const VecFloatRefIndex &f);

    void SetElem(int i, const VecFloat &f);

    void SetRow(int i, const Vector4 &v);

    void SetX(const Vector4 &v);

    void SetY(const Vector4 &v);

    void SetZ(const Vector4 &v);

    void SetW(const Vector4 &v);

    // Member templates of the reference (the PDB member list leaves them out and the binary has
    // no instance of them; the PDB line numbers of rw/math/vpu/detail/matrix44_type_inline.h
    // leave room for their definitions).
    template <VectorAxis INDEX>
    void SetElem(int row, int col, VecFloatRef<INDEX> f);

    template <VectorAxis INDEX>
    void SetElem(int i, VecFloatRef<INDEX> f);
};

} // namespace vpu
} // namespace math
} // namespace rw

#endif // RW_MATH_VPU_MATRIX44_H
