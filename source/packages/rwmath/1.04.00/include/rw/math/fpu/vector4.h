// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Vector4Template: a four-element vector in plain FPU registers (instantiated for float and
/// unsigned char).
///
/// The generated file declared the class for double and defined the float and unsigned char
/// members as specializations; this is the one template, its members defined in the class as in
/// the reference (the PDB lines of the accessors are consecutive). In this version operator=
/// returns the vector by value (the mangled names of both instances say so).

#ifndef RW_MATH_FPU_VECTOR4_H
#define RW_MATH_FPU_VECTOR4_H

#if defined _MSC_VER
    #pragma once
#endif

#include "vector3.h"

#define GET_COMPONENT(i) \
    (&this->x)[i]

namespace rw {
namespace math {
namespace vpu {

class Vector4;

} // namespace vpu

namespace fpu {

/// A four-element vector (x, y, z, w) of T, computed with the FPU.
template <class T>
class Vector4Template
{
public:

    enum
    {
        IsAligned = 1,
    };

    typedef const Vector4Template &InParam;
    typedef T FloatType;
    typedef T FastFloatType;
    typedef Vector4Template &OutParam;
    typedef Vector4Template &InOutParam;

    // 0x82D0A208: Vector4Template<float>
    inline Vector4Template(const Vector4Template<float> &v)
    {
        this->x = static_cast<T>(v.x);
        this->y = static_cast<T>(v.y);
        this->z = static_cast<T>(v.z);
        this->w = static_cast<T>(v.w);
    }

    inline Vector4Template(const Vector4Template<double> &v)
    {
        this->x = static_cast<T>(v.x);
        this->y = static_cast<T>(v.y);
        this->z = static_cast<T>(v.z);
        this->w = static_cast<T>(v.w);
    }

    Vector4Template(const rw::math::vpu::Vector4 &v);

    inline Vector4Template(const Vector3Template<T> &v3, const T _w)
    {
        this->x = v3.x;
        this->y = v3.y;
        this->z = v3.z;
        this->w = _w;
    }

    /// All four elements equal to scalar.
    inline Vector4Template(T scalar)
    {
        this->x = scalar;
        this->y = scalar;
        this->z = scalar;
        this->w = scalar;
    }

    // 0x82EECE00: Vector4Template<float> (0x834577D8 <unsigned char>)
    inline Vector4Template(T _x, T _y, T _z, T _w)
    {
        this->x = _x;
        this->y = _y;
        this->z = _z;
        this->w = _w;
    }

    inline Vector4Template(const T *xyzw)
    {
        this->x = xyzw[0];
        this->y = xyzw[1];
        this->z = xyzw[2];
        this->w = xyzw[3];
    }

    // 0x83457780: Vector4Template<float> (0x834577F0 <unsigned char>)
    inline Vector4Template()
    {
    }

    // 0x82D13C30: Vector4Template<float> (0x834577F8 <unsigned char>)
    inline Vector4Template operator=(const Vector4Template<T> &v)
    {
        this->x = v.x;
        this->y = v.y;
        this->z = v.z;
        this->w = v.w;
        return *this;
    }

    // 0x82EECE20: Vector4Template<float> (0x83457840 <unsigned char>)
    inline void Set(T _x, T _y, T _z, T _w)
    {
        this->x = _x;
        this->y = _y;
        this->z = _z;
        this->w = _w;
    }

    inline void SetComponent(int i, T value) { GET_COMPONENT(i) = value; }

    inline void SetX(T _x) { this->x = _x; }
    inline void SetY(T _y) { this->y = _y; }
    inline void SetZ(T _z) { this->z = _z; }
    inline void SetW(T _w) { this->w = _w; }

    inline void SetZero() { Set(static_cast<T>(0.0f), static_cast<T>(0.0f), static_cast<T>(0.0f), static_cast<T>(0.0f)); }

    inline const T &GetX() const { return this->x; }
    inline const T &GetY() const { return this->y; }
    inline const T &GetZ() const { return this->z; }
    inline const T &GetW() const { return this->w; }
    inline T &GetX() { return this->x; }
    inline T &GetY() { return this->y; }
    inline T &GetZ() { return this->z; }
    inline T &GetW() { return this->w; }

    inline const T &X() const { return this->x; }    // 0x83457858: Vector4Template<unsigned char>
    inline const T &Y() const { return this->y; }    // 0x83457860: Vector4Template<unsigned char>
    inline const T &Z() const { return this->z; }    // 0x83457868: Vector4Template<unsigned char>
    inline const T &W() const { return this->w; }    // 0x83457870: Vector4Template<unsigned char>
    inline T &X() { return this->x; }                // 0x83457788: Vector4Template<float> (0x83457878 <unsigned char>)
    inline T &Y() { return this->y; }                // 0x83457790: Vector4Template<float> (0x83457880 <unsigned char>)
    inline T &Z() { return this->z; }                // 0x83457798: Vector4Template<float> (0x83457888 <unsigned char>)
    inline T &W() { return this->w; }                // 0x834577A0: Vector4Template<float> (0x83457890 <unsigned char>)

    inline T &GetComponent(int i) { return GET_COMPONENT(i); }
    inline const T &GetComponent(int i) const { return GET_COMPONENT(i); }
    inline T &operator[](int i) { return GET_COMPONENT(i); }
    inline const T &operator[](int i) const { return GET_COMPONENT(i); }

public:

    T x;
    T y;
    T z;
    T w;
};

typedef Vector4Template<float>  Vector4;
typedef Vector4Template<float>  Vector4_32;
typedef Vector4Template<double> Vector4_64;
typedef Vector4Template<float>  Vector4U_32;
typedef Vector4Template<double> Vector4U_64;

} // namespace fpu
} // namespace math

/**
  \brief Converts a vector to the target byte order: nothing to do in this native build (the
         float instance is a bare blr).
*/
// 0x837604E8: EndianSwap<float>
template <class T>
inline void EndianSwap(math::fpu::Vector4Template<T> &t)
{
}

} // namespace rw

#undef GET_COMPONENT

#endif // RW_MATH_FPU_VECTOR4_H
