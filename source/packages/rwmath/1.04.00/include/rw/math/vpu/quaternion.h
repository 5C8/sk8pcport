// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::math::vpu::Quaternion: rotation quaternion held in a VMX register.

#ifndef RW_MATH_VPU_QUATERNION_H
#define RW_MATH_VPU_QUATERNION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/detail/vec_float_type_inline.h"

namespace rw {
namespace math {
namespace vpu {

/// Rotation as a unit quaternion (x, y, z, w) held in one VMX register, the vpu flavour of the
/// RenderWare math library.
class Quaternion
{
public:
    /// Marks the quaternion as 16-byte aligned (a vector register).
    enum
    {
        IsAligned = 1,
    };

    typedef const Quaternion &InParam;
    typedef Quaternion &OutParam;
    typedef Quaternion &InOutParam;
    __vector4 mV;

    Quaternion(const VecFloatRefIndex &, const VecFloatRefIndex &, const VecFloatRefIndex &, const VecFloatRefIndex &);

    Quaternion(const VecFloat &x, const VecFloat &y, const VecFloat &z, const VecFloat &w);

    Quaternion(const __vector4 &v);

    Quaternion(const float *);

    Quaternion(float x, float y, float z, float w);

#if !RW_MATH_VPU_IMPLICIT_COPY
    Quaternion(const Quaternion &rhs);
#endif

    Quaternion();

    Quaternion &operator=(const __vector4 &);

    Quaternion &operator=(const Quaternion &q);

    operator struct __vector4 &();

    operator const struct __vector4 &() const;

    void SetVector(const __vector4 &);

    const __vector4 &GetVector() const;

    __vector4 &GetVector();

    void Set(const VecFloatRefIndex &, const VecFloatRefIndex &, const VecFloatRefIndex &, const VecFloatRefIndex &);

    void Set(const VecFloat &x, const VecFloat &y, const VecFloat &z, const VecFloat &w);

    void Set(float x, float y, float z, float w);

    void SetComponent(int, const VecFloatRefIndex &);

    void SetComponent(int, const VecFloat &);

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

    void SetW(const VecFloat &w);

    void SetW(float w);

    void SetZero();

    void SetIdentity();

    const VecFloatRefIndex GetComponent(int) const;

    VecFloatRefIndex GetComponent(int);

    const VecFloatRefIndex operator[](int i) const;

    VecFloatRefIndex operator[](int);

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

    // Member templates (the PDB member list leaves them out; the binary has an instance of the
    // constructor, see rw/math/vpu/detail/quaternion_type_inline.h).
    template <VectorAxis XSRC_INDEX, VectorAxis YSRC_INDEX, VectorAxis ZSRC_INDEX, VectorAxis WSRC_INDEX>
    Quaternion(VecFloatRef<XSRC_INDEX> x, VecFloatRef<YSRC_INDEX> y, VecFloatRef<ZSRC_INDEX> z, VecFloatRef<WSRC_INDEX> w);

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
} // namespace math
} // namespace rw

// The inline functions, included at the end as in the reference.
#include "rw/math/vpu/detail/quaternion_type_inline.h"

#endif // RW_MATH_VPU_QUATERNION_H
