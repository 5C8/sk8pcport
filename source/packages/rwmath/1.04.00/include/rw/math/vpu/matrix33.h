// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::math::vpu::Matrix33: 3x3 matrix of three Vector3 rows (x, y and z axes), the VMX (vpu) flavour of the
/// RenderWare math library.

#ifndef RW_MATH_VPU_MATRIX33_H
#define RW_MATH_VPU_MATRIX33_H

#if defined _MSC_VER
    #pragma once
#endif

#include "vector3.h"

namespace rw {
namespace math {
namespace vpu {

/// 3x3 matrix stored as three Vector3 rows (x, y and z axes).
class Matrix33
{
public:
    /// Marks the matrix as 16-byte aligned (each row is a vector register).
    enum
    {
        IsAligned = 1,
    };

    typedef const Matrix33 &InParam;
    typedef Matrix33 &OutParam;
    typedef Matrix33 &InOutParam;
    Vector3 xAxis;
    Vector3 yAxis;
    Vector3 zAxis;

    Matrix33(const float m[9]);

    Matrix33(const float &m0, const float &m1, const float &m2, const float &m3, const float &m4, const float &m5, const float &m6, const float &m7, const float &m8);

    Matrix33(const __vector4 &row0, const __vector4 &row1, const __vector4 &row2);

    Matrix33(const Vector3 &row0, const Vector3 &row1, const Vector3 &row2);

#if !RW_MATH_VPU_IMPLICIT_COPY
    Matrix33(const Matrix33 &m);
#endif

    Matrix33();

    Matrix33 &operator=(const Matrix33 &m);

    void SetZero();

    void SetIdentity();

    void Set(const Vector3 &, const Vector3 &, const Vector3 &);

    void Set(float m0, float m1, float m2, float m3, float m4, float m5, float m6, float m7, float m8);

    const VecFloatRefIndex GetElem(int row, int column) const;

    VecFloatRefIndex GetElem(int row, int column);

    const VecFloatRefIndex GetElem(int) const;

    VecFloatRefIndex GetElem(int);

    const VecFloatRefIndex operator()(int row, int column) const;

    VecFloatRefIndex operator()(int row, int column);

    const Vector3 &GetRow(int i) const;

    Vector3 &GetRow(int i);

    const Vector3 &GetX() const;

    Vector3 &GetX();

    const Vector3 &GetY() const;

    Vector3 &GetY();

    const Vector3 &GetZ() const;

    Vector3 &GetZ();

    const Vector3 &XAxis() const;

    Vector3 &XAxis();

    const Vector3 &YAxis() const;

    Vector3 &YAxis();

    const Vector3 &ZAxis() const;

    Vector3 &ZAxis();

    const Vector3 &Right() const;

    Vector3 &Right();

    const Vector3 &Up() const;

    Vector3 &Up();

    const Vector3 &At() const;

    Vector3 &At();

    Vector3 GetXColumn() const;

    Vector3 GetYColumn() const;

    Vector3 GetZColumn() const;

    void SetXColumn(const Vector3 &);

    void SetYColumn(const Vector3 &);

    void SetZColumn(const Vector3 &);

    void SetElem(int, int, const VecFloatRefIndex &);

    void SetElem(int, int, float);

    void SetElem(int, int, const VecFloat &);

    void SetElem(int, const VecFloatRefIndex &);

    void SetElem(int, const VecFloat &);

    void SetElem(int, float);

    void SetRow(int i, const Vector3 &v);

    void SetX(const Vector3 &v);

    void SetY(const Vector3 &v);

    void SetZ(const Vector3 &v);

    // Member templates of the reference (the PDB member list leaves them out and the binary has
    // no instance of them; the PDB line numbers of rw/math/vpu/detail/matrix33_type_inline.h
    // leave room for their definitions).
    template <VectorAxis INDEX>
    void SetElem(int i, VecFloatRef<INDEX> f);

    template <VectorAxis INDEX>
    void SetElem(int row, int col, VecFloatRef<INDEX> f);
};

} // namespace vpu
} // namespace math
} // namespace rw

// The inline functions, included at the end as in the reference.
#include "rw/math/vpu/detail/matrix33_type_inline.h"

#endif // RW_MATH_VPU_MATRIX33_H
