// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Vector3: a three-element vector in an intrinsic vector register (w undefined), and the
/// conversion of the FPU Vector3Template from it.

#ifndef RW_MATH_VPU_VECTOR3_H
#define RW_MATH_VPU_VECTOR3_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/fpu/vector3.h"
#include "rw/math/vpu/detail/vec_float_type_inline.h"

namespace rw {
namespace math {
namespace vpu {

class Vector3
{
public:
    enum
    {
        IsAligned = 1,
    };

    typedef float FloatType;
    typedef VecFloat FastFloatType;
    typedef const Vector3 &InParam;
    typedef Vector3 &OutParam;
    typedef Vector3 &InOutParam;
    __vector4 mV;

    Vector3(const VecFloatRefIndex &x, const VecFloatRefIndex &y, const VecFloatRefIndex &z);

    Vector3(const VecFloat &x, const VecFloat &y, const VecFloat &z);

    Vector3(const __vector4 &v);

    Vector3(const float xyz[3]);

    Vector3(float x, float y, float z);

    Vector3(const VecFloat &scalar);

#if !RW_MATH_VPU_IMPLICIT_COPY
    Vector3(const Vector3 &rhs);
#endif

    Vector3();

    Vector3 &operator=(const __vector4 &v);

    Vector3 &operator=(const Vector3 &v);

    operator struct __vector4 &();

    operator const struct __vector4 &() const;

    void SetVector(const __vector4 &);

    const __vector4 &GetVector() const;

    __vector4 &GetVector();

    void Set(const VecFloatRefIndex &, const VecFloatRefIndex &, const VecFloatRefIndex &);

    void Set(const VecFloat &x, const VecFloat &y, const VecFloat &z);

    void Set(float x, float y, float z);

    void SetComponent(int, const VecFloatRefIndex &);

    void SetComponent(int i, const VecFloat &value);

    void SetComponent(int i, float value);

    void SetX(const VecFloatRefIndex &);

    void SetX(const VecFloat &x);

    void SetX(float x);

    void SetY(const VecFloatRefIndex &);

    void SetY(const VecFloat &y);

    void SetY(float y);

    void SetZ(const VecFloatRefIndex &);

    void SetZ(const VecFloat &z);

    void SetZ(float z);

    void SetZero();

    const VecFloatRefIndex GetComponent(int i) const;

    VecFloatRefIndex GetComponent(int i);

    const VecFloatRefIndex operator[](int i) const;

    VecFloatRefIndex operator[](int i);

    VecFloatRef<VectorAxisX> GetX();

    const VecFloatRef<VectorAxisX> GetX() const;

    VecFloatRef<VectorAxisY> GetY();

    const VecFloatRef<VectorAxisY> GetY() const;

    VecFloatRef<VectorAxisZ> GetZ();

    const VecFloatRef<VectorAxisZ> GetZ() const;

    VecFloatRef<VectorAxisX> X();

    const VecFloatRef<VectorAxisX> X() const;

    VecFloatRef<VectorAxisY> Y();

    const VecFloatRef<VectorAxisY> Y() const;

    VecFloatRef<VectorAxisZ> Z();

    const VecFloatRef<VectorAxisZ> Z() const;

    // Member templates (the PDB member list leaves them out; their instances are in the binary,
    // see rw/math/vpu/detail/vector3_type_inline.h).
    template <class T>
    explicit Vector3(const fpu::Vector3Template<T> &v);

    template <VectorAxis XSRC_INDEX, VectorAxis YSRC_INDEX, VectorAxis ZSRC_INDEX>
    Vector3(VecFloatRef<XSRC_INDEX> x, VecFloatRef<YSRC_INDEX> y, VecFloatRef<ZSRC_INDEX> z);

    template <VectorAxis XSRC_INDEX, VectorAxis YSRC_INDEX, VectorAxis ZSRC_INDEX>
    void Set(VecFloatRef<XSRC_INDEX> x, VecFloatRef<YSRC_INDEX> y, VecFloatRef<ZSRC_INDEX> z);

    template <VectorAxis INDEX>
    void SetComponent(int i, VecFloatRef<INDEX> value);

    template <VectorAxis INDEX>
    void SetX(VecFloatRef<INDEX> x);

    template <VectorAxis INDEX>
    void SetY(VecFloatRef<INDEX> y);

    template <VectorAxis INDEX>
    void SetZ(VecFloatRef<INDEX> z);
};

} // namespace vpu

namespace fpu {

/**
  \brief The x, y, z of a vpu Vector3, read element by element (each read stores the vector to
         memory and loads the float back).
*/
// 0x82A61B10: Vector3Template<float>
template <class T>
inline Vector3Template<T>::Vector3Template(const rw::math::vpu::Vector3 &v)
{
    this->x = static_cast<T>(v.X().GetFloat());
    this->y = static_cast<T>(v.Y().GetFloat());
    this->z = static_cast<T>(v.Z().GetFloat());
}

} // namespace fpu
} // namespace math
} // namespace rw

// The inline functions, included at the end as in the reference.
#include "rw/math/vpu/detail/vector3_type_inline.h"

#endif // RW_MATH_VPU_VECTOR3_H
