// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Vector2: a two-element vector in an intrinsic vector register (z and w undefined).

#ifndef RW_MATH_VPU_VECTOR2_H
#define RW_MATH_VPU_VECTOR2_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/base/endianswap.h"
#include "rw/math/vpu/detail/vec_float_type_inline.h"

namespace rw {
namespace math {
namespace vpu {

/// A two-element float vector (x, y) held in one VMX register, the vpu flavour of the RenderWare
/// math library.
class Vector2
{
public:
    enum
    {
        IsAligned = 1,
    };

    typedef float FloatType;
    typedef VecFloat FastFloatType;
    typedef const Vector2 &InParam;
    typedef Vector2 &OutParam;
    typedef Vector2 &InOutParam;
    __vector4 mV;

    Vector2(const VecFloatRefIndex &x, const VecFloatRefIndex &y);

    Vector2(const VecFloat &x, const VecFloat &y);

    Vector2(const __vector4 &v);

    Vector2(const float xy[2]);

    Vector2(float x, float y);

    Vector2(const VecFloat &scalar);

#if !RW_MATH_VPU_IMPLICIT_COPY
    Vector2(const Vector2 &rhs);
#endif

    Vector2();

    Vector2 &operator=(const __vector4 &v);

    Vector2 &operator=(const Vector2 &v);

    operator struct __vector4 &();

    operator const struct __vector4 &() const;

    const __vector4 &GetVector() const;

    __vector4 &GetVector();

    void SetVector(const __vector4 &);

    void Set(const VecFloatRefIndex &, const VecFloatRefIndex &);

    void Set(const VecFloat &x, const VecFloat &y);

    void Set(float x, float y);

    void SetComponent(int, const VecFloatRefIndex &);

    void SetComponent(int, const VecFloat &);

    void SetComponent(int i, float value);

    void SetX(const VecFloatRefIndex &);

    void SetX(const VecFloat &x);

    void SetX(float x);

    void SetY(const VecFloatRefIndex &);

    void SetY(const VecFloat &y);

    void SetY(float y);

    void SetZero();

    const VecFloatRefIndex GetComponent(int) const;

    VecFloatRefIndex GetComponent(int);

    const VecFloatRefIndex operator[](int i) const;

    VecFloatRefIndex operator[](int i);

    VecFloatRef<VectorAxisX> GetX();

    const VecFloatRef<VectorAxisX> GetX() const;

    VecFloatRef<VectorAxisY> GetY();

    const VecFloatRef<VectorAxisY> GetY() const;

    VecFloatRef<VectorAxisX> X();

    const VecFloatRef<VectorAxisX> X() const;

    VecFloatRef<VectorAxisY> Y();

    const VecFloatRef<VectorAxisY> Y() const;

    // Member templates (the PDB member list leaves them out; the constructor, SetX and SetY have
    // instances in the binary, see rw/math/vpu/detail/vector2_type_inline.h).
    template <VectorAxis XSRC_INDEX, VectorAxis YSRC_INDEX>
    Vector2(VecFloatRef<XSRC_INDEX> x, VecFloatRef<YSRC_INDEX> y);

    template <VectorAxis XSRC_INDEX, VectorAxis YSRC_INDEX>
    void Set(VecFloatRef<XSRC_INDEX> x, VecFloatRef<YSRC_INDEX> y);

    template <VectorAxis INDEX>
    void SetComponent(int i, VecFloatRef<INDEX> value);

    template <VectorAxis INDEX>
    void SetX(VecFloatRef<INDEX> x);

    template <VectorAxis INDEX>
    void SetY(VecFloatRef<INDEX> y);
};

} // namespace vpu
} // namespace math

/**
  \brief Converts a vector to the target byte order: nothing to do in this native build (a bare
         blr in the binary).
*/
// 0x83762578
inline void EndianSwap(math::vpu::Vector2 &t)
{
}

} // namespace rw

// The inline functions, included at the end as in the reference.
#include "rw/math/vpu/detail/vector2_type_inline.h"

#endif // RW_MATH_VPU_VECTOR2_H
