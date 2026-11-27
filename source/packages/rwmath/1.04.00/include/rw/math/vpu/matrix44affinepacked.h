// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Matrix44AffinePacked: an affine 4x4 matrix stored as three rows of four floats.
///
/// No code of this class is in the binary, so the generator put its declaration into
/// detail/vec_float_type_inline.h, where it cannot be defined: it holds Vector4s by value, and
/// vector4.h includes vec_float_type_inline.h before it defines Vector4. This is the class's own
/// header in RenderWare math; vec_float_type_inline.h keeps a forward declaration. The declaration
/// is the generator's.

#ifndef RW_MATH_VPU_MATRIX44AFFINE_PACKED_H
#define RW_MATH_VPU_MATRIX44AFFINE_PACKED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/detail/vec_float_type_inline.h"
#include "rw/math/vpu/vector4.h"

namespace rw {
namespace math {
namespace vpu {

class Matrix44;
class Matrix44Affine;
class Vector3;

class Matrix44AffinePacked
{
public:
    enum
    {
        IsAligned = 1,
    };

    typedef const Matrix44AffinePacked &InParam;
    typedef Matrix44AffinePacked &OutParam;
    typedef Matrix44AffinePacked &InOutParam;
    Vector4 xAxis;
    Vector4 yAxis;
    Vector4 zAxis;

    Matrix44AffinePacked(float, float, float, float, float, float, float, float, float, float, float, float);

    Matrix44AffinePacked(const float *);

    Matrix44AffinePacked(const Vector3 &, const Vector3 &, const Vector3 &, const Vector3 &);

    Matrix44AffinePacked(const Matrix44 &);

    Matrix44AffinePacked(const Matrix44Affine &);

    Matrix44AffinePacked();

    void SetZero();

    void Set(const Vector3 &, const Vector3 &, const Vector3 &, const Vector3 &);

    void Set(float, float, float, float, float, float, float, float, float, float, float, float);

    const VecFloatRefIndex GetElem(int, int) const;

    VecFloatRefIndex GetElem(int, int);

    const VecFloatRefIndex GetElem(int) const;

    VecFloatRefIndex GetElem(int);

    const VecFloatRefIndex operator()(int, int) const;

    VecFloatRefIndex operator()(int, int);

    void SetElem(int, int, const VecFloatRefIndex &);

    void SetElem(int, int, const VecFloat &);

    void SetElem(int, const VecFloat &);

    void SetElem(int, const VecFloatRefIndex &);
};

} // namespace vpu
} // namespace math
} // namespace rw

#endif // RW_MATH_VPU_MATRIX44AFFINE_PACKED_H
