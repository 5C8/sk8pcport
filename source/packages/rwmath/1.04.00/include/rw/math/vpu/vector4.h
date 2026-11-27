// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::math::vpu::Vector4: four-component float vector held in a VMX register.

#ifndef RW_MATH_VPU_VECTOR4_H
#define RW_MATH_VPU_VECTOR4_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/detail/vec_float_type_inline.h"
#include "rw/math/fpu/vector4.h"

namespace rw {
namespace math {
namespace vpu {

class Vector3;

/// Four-component float vector held in one VMX register (x, y, z, w), the vpu flavour of the
/// RenderWare math library.
class Vector4
{
public:
    /// Marks the vector as 16-byte aligned (a vector register).
    enum
    {
        IsAligned = 1,
    };

    typedef float FloatType;
    typedef VecFloat FastFloatType;
    typedef const Vector4 &InParam;
    typedef Vector4 &OutParam;
    typedef Vector4 &InOutParam;
    __vector4 mV;

    Vector4(const Vector3 &v3, const float w);

    Vector4(const Vector3 &v3, const VecFloat &w);

    Vector4(const Vector3 &, const VecFloatRefIndex &);

    Vector4(const Vector3 &, const VecFloatRefW &);

    Vector4(const VecFloatRefIndex &, const VecFloatRefIndex &, const VecFloatRefIndex &, const VecFloatRefIndex &);

    Vector4(const VecFloat &x, const VecFloat &y, const VecFloat &z, const VecFloat &w);

    Vector4(float x, float y, float z, float w);

    Vector4(const __vector4 &v);

    Vector4(const float *);

    Vector4(const VecFloat &);

#if !RW_MATH_VPU_IMPLICIT_COPY
    Vector4(const Vector4 &rhs);
#endif

    Vector4();

    Vector4 &operator=(const __vector4 &v);

    Vector4 &operator=(const Vector4 &v);

    operator struct __vector4 &();

    operator const struct __vector4 &() const;

    const __vector4 &GetVector() const;

    __vector4 &GetVector();

    void SetVector(const __vector4 &v);

    void Set(const VecFloatRefIndex &, const VecFloatRefIndex &, const VecFloatRefIndex &, const VecFloatRefIndex &);

    void Set(const VecFloat &x, const VecFloat &y, const VecFloat &z, const VecFloat &w);

    void Set(float x, float y, float z, float w);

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

    void SetW(const VecFloatRefIndex &);

    void SetW(const VecFloat &);

    void SetW(float w);

    void SetZero();

    const VecFloatRefIndex GetComponent(int i) const;

    VecFloatRefIndex GetComponent(int i);

    const VecFloatRefIndex operator[](int i) const;

    VecFloatRefIndex operator[](int i);

    VecFloatRefX GetX();

    const VecFloatRefX GetX() const;

    VecFloatRefY GetY();

    const VecFloatRefY GetY() const;

    VecFloatRefZ GetZ();

    const VecFloatRefZ GetZ() const;

    VecFloatRefW GetW();

    const VecFloatRefW GetW() const;

    VecFloatRefX X();

    const VecFloatRefX X() const;

    VecFloatRefY Y();

    const VecFloatRefY Y() const;

    VecFloatRefZ Z();

    const VecFloatRefZ Z() const;

    VecFloatRefW W();

    const VecFloatRefW W() const;

    // Member templates (the PDB member list leaves them out; their instances are in the binary,
    // see rw/math/vpu/detail/vector4_type_inline.h).
    template <class T>
    explicit Vector4(const fpu::Vector4Template<T> &v);

    template <VectorAxis XSRC_INDEX, VectorAxis YSRC_INDEX, VectorAxis ZSRC_INDEX, VectorAxis WSRC_INDEX>
    Vector4(VecFloatRef<XSRC_INDEX> x, VecFloatRef<YSRC_INDEX> y, VecFloatRef<ZSRC_INDEX> z, VecFloatRef<WSRC_INDEX> w);

    template <VectorAxis XSRC_INDEX, VectorAxis YSRC_INDEX, VectorAxis ZSRC_INDEX, VectorAxis WSRC_INDEX>
    void Set(VecFloatRef<XSRC_INDEX> x, VecFloatRef<YSRC_INDEX> y, VecFloatRef<ZSRC_INDEX> z, VecFloatRef<WSRC_INDEX> w);

    template <VectorAxis INDEX>
    void SetComponent(int i, VecFloatRef<INDEX> value);

    template <VectorAxis INDEX>
    void SetX(VecFloatRef<INDEX> x);

    template <VectorAxis INDEX>
    void SetY(VecFloatRef<INDEX> y);

    template <VectorAxis INDEX>
    void SetZ(VecFloatRef<INDEX> z);

    template <VectorAxis INDEX>
    void SetW(VecFloatRef<INDEX> w);
};

} // namespace vpu

namespace fpu {

/**
  \brief The x, y, z, w of a vpu Vector4, read element by element.
*/
template <class T>
inline Vector4Template<T>::Vector4Template(const rw::math::vpu::Vector4 &v)
{
    this->x = static_cast<T>(v.X().GetFloat());
    this->y = static_cast<T>(v.Y().GetFloat());
    this->z = static_cast<T>(v.Z().GetFloat());
    this->w = static_cast<T>(v.W().GetFloat());
}

} // namespace fpu
} // namespace math
} // namespace rw

// The inline functions, included at the end as in the reference.
#include "rw/math/vpu/detail/vector4_type_inline.h"

#endif // RW_MATH_VPU_VECTOR4_H
