// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Vector3Template: a three-element vector of floats or doubles in plain FPU registers.
///
/// The generated file declared the class for double and defined the float members as
/// specializations; this is the one template, its members defined in the class as in the
/// reference (the PDB lines of SetX/SetY/SetZ and of the accessors are consecutive).

#ifndef RW_MATH_FPU_VECTOR3_H
#define RW_MATH_FPU_VECTOR3_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/base/endianswap.h"

#define GET_COMPONENT(i) \
    (&this->x)[i]

namespace rw {
namespace math {
namespace vpu {

class Vector3;

} // namespace vpu

namespace fpu {

template <class T>
class Vector3Template
{
public:

    enum
    {
        IsAligned = 1,
    };

    typedef const Vector3Template &InParam;
    typedef T FloatType;
    typedef T FastFloatType;
    typedef Vector3Template &OutParam;
    typedef Vector3Template &InOutParam;

    // 0x82B7E058: Vector3Template<float>
    inline Vector3Template(const Vector3Template<float> &v)
    {
        this->x = static_cast<T>(v.x);
        this->y = static_cast<T>(v.y);
        this->z = static_cast<T>(v.z);
    }

    inline Vector3Template(const Vector3Template<double> &v)
    {
        this->x = static_cast<T>(v.x);
        this->y = static_cast<T>(v.y);
        this->z = static_cast<T>(v.z);
    }

    Vector3Template(const rw::math::vpu::Vector3 &v);

    /// All three elements equal to scalar.
    inline Vector3Template(T scalar)
    {
        this->x = scalar;
        this->y = scalar;
        this->z = scalar;
    }

    // 0x82A600B8: Vector3Template<float>
    inline Vector3Template(T _x, T _y, T _z)
    {
        this->x = _x;
        this->y = _y;
        this->z = _z;
    }

    inline Vector3Template(const T *xyz)
    {
        this->x = xyz[0];
        this->y = xyz[1];
        this->z = xyz[2];
    }

    // 0x8375F768: Vector3Template<float>
    inline Vector3Template()
    {
    }

    // 0x82D0DA90: Vector3Template<float>
    inline void Set(T _x, T _y, T _z) { this->x = _x; this->y = _y; this->z = _z; }

    inline void SetComponent(int i, T value) { GET_COMPONENT(i) = value; }

    inline void SetX(T _x) { this->x = _x; }    // 0x82D709E0: Vector3Template<float>
    inline void SetY(T _y) { this->y = _y; }    // 0x82D709F0: Vector3Template<float>
    inline void SetZ(T _z) { this->z = _z; }    // 0x82D70A00: Vector3Template<float>

    inline void SetZero() { Set(static_cast<T>(0.0f), static_cast<T>(0.0f), static_cast<T>(0.0f)); }

    inline const T &GetX() const { return this->x; }    // 0x82B7E080: Vector3Template<float>
    inline const T &GetY() const { return this->y; }
    inline const T &GetZ() const { return this->z; }    // 0x82B7E088: Vector3Template<float>
    inline T &GetX() { return this->x; }                // 0x82B7E098: Vector3Template<float>
    inline T &GetY() { return this->y; }                // 0x82B7E0A0: Vector3Template<float>
    inline T &GetZ() { return this->z; }                // 0x82B7E0B0: Vector3Template<float>

    inline const T &X() const { return this->x; }
    inline const T &Y() const { return this->y; }
    inline const T &Z() const { return this->z; }
    inline T &X() { return this->x; }                   // 0x82A600D0: Vector3Template<float>
    inline T &Y() { return this->y; }                   // 0x82A600D8: Vector3Template<float>
    inline T &Z() { return this->z; }                   // 0x82A600E8: Vector3Template<float>

    inline T &GetComponent(int i) { return GET_COMPONENT(i); }
    inline const T &GetComponent(int i) const { return GET_COMPONENT(i); }
    inline T &operator[](int i) { return GET_COMPONENT(i); }
    inline const T &operator[](int i) const { return GET_COMPONENT(i); }

public:

    T x;
    T y;
    T z;
};

typedef Vector3Template<float>  Vector3;
typedef Vector3Template<float>  Vector3_32;
typedef Vector3Template<double> Vector3_64;
typedef Vector3Template<float>  Vector3U_32;
typedef Vector3Template<double> Vector3U_64;

} // namespace fpu
} // namespace math

/**
  \brief Converts a vector to the target byte order: nothing to do in this native build (the
         float instance is a bare blr).
*/
// 0x83760198: EndianSwap<float>
template <class T>
inline void EndianSwap(math::fpu::Vector3Template<T> &t)
{
}

} // namespace rw

#undef GET_COMPONENT

#endif // RW_MATH_FPU_VECTOR3_H
