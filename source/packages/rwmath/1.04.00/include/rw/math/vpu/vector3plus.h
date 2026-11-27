// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Vector3Plus: a three-element vector with a fourth, user-defined element ("plus") in one
/// intrinsic vector register.

#ifndef RW_MATH_VPU_VECTOR3PLUS_H
#define RW_MATH_VPU_VECTOR3PLUS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/detail/vec_float_type_inline.h"

namespace rw {
namespace math {
namespace vpu {

class Vector3;

/// A Vector3 whose w element carries extra data (a radius, a weight, user data) instead of being
/// undefined.
class Vector3Plus
{
public:
    enum
    {
        IsAligned = 1,
    };

    typedef float FloatType;
    typedef VecFloat FastFloatType;
    typedef const Vector3Plus &InParam;
    typedef Vector3Plus &OutParam;
    typedef Vector3Plus &InOutParam;
    __vector4 mV;

    Vector3Plus(const VecFloatRefIndex &, const VecFloatRefIndex &, const VecFloatRefIndex &, const VecFloatRefIndex &);

    Vector3Plus(const VecFloat &, const VecFloat &, const VecFloat &, const VecFloat &);

    Vector3Plus(const __vector4 &v);

    Vector3Plus(const float *);

#if !RW_MATH_VPU_IMPLICIT_COPY
    Vector3Plus(const Vector3Plus &rhs);
#endif

    Vector3Plus(float, float, float, float);

    Vector3Plus();

    Vector3Plus &operator=(const __vector4 &v);

    Vector3Plus &operator=(const Vector3Plus &v);

    operator struct __vector4 &();

    operator const struct __vector4 &() const;

    void SetVector(const __vector4 &);

    const __vector4 &GetVector() const;

    __vector4 &GetVector();

    void Set(const VecFloatRefIndex &, const VecFloatRefIndex &, const VecFloatRefIndex &, const VecFloatRefIndex &);

    void Set(const VecFloat &, const VecFloat &, const VecFloat &, const VecFloat &);

    void Set(float, float, float, float);

    void SetComponent(int, const VecFloatRefIndex &);

    void SetComponent(int, const VecFloat &);

    void SetComponent(int i, float value);

    void SetX(const VecFloatRefIndex &);

    void SetX(const VecFloat &);

    void SetX(float);

    void SetY(const VecFloatRefIndex &);

    void SetY(const VecFloat &);

    void SetY(float);

    void SetZ(const VecFloatRefIndex &);

    void SetZ(const VecFloat &);

    void SetZ(float);

    void SetPlus(const VecFloatRefIndex &);

    void SetPlus(const VecFloat &plus);

    void SetPlus(float plus);

    void SetZero();

    const VecFloatRefIndex GetComponent(int) const;

    VecFloatRefIndex GetComponent(int);

    const VecFloatRefIndex operator[](int) const;

    VecFloatRefIndex operator[](int);

    void SetVector3(const Vector3 &);

    const Vector3 &GetVector3() const;

    VecFloatRef<VectorAxisX> GetX();

    const VecFloatRef<VectorAxisX> GetX() const;

    VecFloatRef<VectorAxisY> GetY();

    const VecFloatRef<VectorAxisY> GetY() const;

    VecFloatRef<VectorAxisZ> GetZ();

    const VecFloatRef<VectorAxisZ> GetZ() const;

    VecFloatRef<VectorAxisW> GetPlus();

    const VecFloatRef<VectorAxisW> GetPlus() const;

    VecFloatRef<VectorAxisX> X();

    const VecFloatRef<VectorAxisX> X() const;

    VecFloatRef<VectorAxisY> Y();

    const VecFloatRef<VectorAxisY> Y() const;

    VecFloatRef<VectorAxisZ> Z();

    const VecFloatRef<VectorAxisZ> Z() const;

    VecFloatRef<VectorAxisW> UserData();

    const VecFloatRef<VectorAxisW> UserData() const;

    // Member templates (the PDB member list leaves them out; SetPlus<VectorAxisX> is in the
    // binary, see rw/math/vpu/detail/vector3plus_type_inline.h).
    template <VectorAxis XSRC_INDEX, VectorAxis YSRC_INDEX, VectorAxis ZSRC_INDEX, VectorAxis WSRC_INDEX>
    Vector3Plus(VecFloatRef<XSRC_INDEX> x, VecFloatRef<YSRC_INDEX> y, VecFloatRef<ZSRC_INDEX> z, VecFloatRef<WSRC_INDEX> plus);

    template <VectorAxis XSRC_INDEX, VectorAxis YSRC_INDEX, VectorAxis ZSRC_INDEX, VectorAxis WSRC_INDEX>
    void Set(VecFloatRef<XSRC_INDEX> x, VecFloatRef<YSRC_INDEX> y, VecFloatRef<ZSRC_INDEX> z, VecFloatRef<WSRC_INDEX> plus);

    template <VectorAxis INDEX>
    void SetComponent(int i, VecFloatRef<INDEX> value);

    template <VectorAxis INDEX>
    void SetX(VecFloatRef<INDEX> x);

    template <VectorAxis INDEX>
    void SetY(VecFloatRef<INDEX> y);

    template <VectorAxis INDEX>
    void SetZ(VecFloatRef<INDEX> z);

    template <VectorAxis INDEX>
    void SetPlus(VecFloatRef<INDEX> plus);
};

} // namespace vpu
} // namespace math
} // namespace rw

// The inline functions, included at the end as in the reference.
#include "rw/math/vpu/detail/vector3plus_type_inline.h"

#endif // RW_MATH_VPU_VECTOR3PLUS_H
