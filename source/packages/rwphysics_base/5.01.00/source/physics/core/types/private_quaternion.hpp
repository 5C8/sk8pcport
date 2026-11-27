// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The solver's quaternion types: Jacobian_RQD, the jacobian of a relative orientation, and
/// rw::physics::Quaternion, a quaternion of four floats with normalisation and integration.
///
/// The arithmetic is written with the rwmath vpu types in the forms that give the binary's code:
/// component proxies (X(), W()) assigned and read as in rwmath, and scalars converted through
/// VecFloat where the binary converts them.

#ifndef SOURCE_PHYSICS_CORE_TYPES_PRIVATE_QUATERNION_HPP
#define SOURCE_PHYSICS_CORE_TYPES_PRIVATE_QUATERNION_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/matrix33.h"
#include "rw/math/vpu/quaternion.h"
#include "rw/math/vpu/detail/matrix33_type_inline.h"
#include "rw/math/vpu/detail/quaternion_operation_inline.h"
#include "rw/math/vpu/detail/scalar_operation_inline.h"
#include "rw/math/vpu/detail/vector3_operation_inline.h"

namespace rw {
namespace physics {

/**
The jacobian of the relative orientation of two bodies with orientations qa and qb: four quaternion
rows, the derivatives of the relative quaternion with respect to the angular velocity axes (i, j, k)
and its real part (r). The w lane of each row holds that component of the relative quaternion
itself (the error the constraint corrects).
*/
class Jacobian_RQD
{
    rw::math::vpu::Quaternion Jwi;
    rw::math::vpu::Quaternion Jwj;
    rw::math::vpu::Quaternion Jwk;
    rw::math::vpu::Quaternion Jwr;

public:
    // 0x83430150
    Jacobian_RQD()
    {
    }

    // 0x83430158
    ~Jacobian_RQD()
    {
    }

    /**
    \brief Builds the jacobian rows from the orientations of the two bodies.
    \param qa  Orientation of the first body.
    \param qb  Orientation of the second body.
    */
    // 0x83433728
    void Create(const rw::math::vpu::Quaternion &qa, const rw::math::vpu::Quaternion &qb)
    {
        // Every product of a component of qa with a component of qb: x holds qa.x * qb, and so on.
        rw::math::vpu::Quaternion x = qb * qa.X();
        rw::math::vpu::Quaternion y = qb * qa.Y();
        rw::math::vpu::Quaternion z = qb * qa.Z();
        rw::math::vpu::Quaternion w = qb * qa.W();

        Jwi.X() = w.W() + x.X() - y.Y() - z.Z();
        Jwi.Y() = y.X() + x.Y() + w.Z() + z.W();
        Jwi.Z() = x.Z() + z.X() - w.Y() - y.W();
        Jwi.W() = w.X() - x.W() + z.Y() - y.Z();

        Jwj.X() = y.X() + x.Y() - w.Z() - z.W();
        Jwj.Y() = w.W() + y.Y() - z.Z() - x.X();
        Jwj.Z() = y.Z() + z.Y() + w.X() + x.W();
        Jwj.W() = w.Y() - y.W() + x.Z() - z.X();

        Jwk.X() = x.Z() + z.X() + y.W() + w.Y();
        Jwk.Y() = z.Y() + y.Z() - w.X() - x.W();
        Jwk.Z() = w.W() + z.Z() - x.X() - y.Y();
        Jwk.W() = w.Z() - z.W() + y.X() - x.Y();

        Jwr.X() = x.W() - w.X() + z.Y() - y.Z();
        Jwr.Y() = y.W() - w.Y() + x.Z() - z.X();
        Jwr.Z() = z.W() - w.Z() + y.X() - x.Y();
        Jwr.W() = w.W() + z.Z() + y.Y() + x.X();
    }

    /**
    \brief Returns the relative quaternion: the w lanes of the four rows.
    */
    // 0x83434A30
    rw::math::vpu::Quaternion GetRelativeQuaternion() const
    {
        return rw::math::vpu::Quaternion(Jwi.W(), Jwj.W(), Jwk.W(), Jwr.W());
    }

    // 0x83430160
    rw::math::vpu::Vector3 I_axis() const
    {
        return rw::math::vpu::Vector3(Jwi.GetVector());
    }

    // 0x83430170
    rw::math::vpu::Vector3 J_axis() const
    {
        return rw::math::vpu::Vector3(Jwj.GetVector());
    }

    // 0x83430180
    rw::math::vpu::Vector3 K_axis() const
    {
        return rw::math::vpu::Vector3(Jwk.GetVector());
    }

    rw::math::vpu::Vector3 R_axis() const;

    // 0x83434A78
    float I_error() const
    {
        return Jwi.W();
    }

    // 0x83434A90
    float J_error() const
    {
        return Jwj.W();
    }

    // 0x83434AA8
    float K_error() const
    {
        return Jwk.W();
    }

    float R_error() const;
};

/// A quaternion of four floats (i, j, k the vector part, r the real part), 16-byte aligned in use so
/// that it can be loaded as one vector.
class Quaternion
{
public:
    float i;
    float j;
    float k;
    float r;

    Quaternion();

    Quaternion(float, float, float, float);

    // 0x83430148
    ~Quaternion()
    {
    }

    rw::math::vpu::Matrix33 UnitQuaternionToMatrix() const;

    /**
    \brief Normalises the quaternion and returns the rotation matrix of the normalised quaternion.
    \return The rotation matrix (rows x, y, z).
    */
    // 0x83434678
    rw::math::vpu::Matrix33 NormaliseToMatrix()
    {
        rw::math::vpu::Vector3 squares(i * i, j * j, k * k);
        rw::math::vpu::Vector3 realTerms(r * i, r * j, r * k);
        rw::math::vpu::Vector3 mixedTerms(j * i, k * j, k * i);

        // s = 1 / |q|^2; the normalisation factor is its square root, the matrix terms scale by 2s.
        float s = 1.0f / (r * r + static_cast<float>(squares.Z()) + static_cast<float>(squares.Y()) + static_cast<float>(squares.X()));
        float invLength = rw::math::vpu::Sqrt(rw::math::vpu::VecFloat(s));
        s *= rw::math::vpu::VecFloat(2.0f);

        squares = squares * rw::math::vpu::VecFloat(s);
        realTerms = realTerms * rw::math::vpu::VecFloat(s);
        mixedTerms = mixedTerms * rw::math::vpu::VecFloat(s);

        i *= rw::math::vpu::VecFloat(invLength);
        j *= rw::math::vpu::VecFloat(invLength);
        k *= rw::math::vpu::VecFloat(invLength);
        r *= rw::math::vpu::VecFloat(invLength);

        rw::math::vpu::Vector3 zAxis(static_cast<float>(realTerms.Y()) + static_cast<float>(mixedTerms.Z()),
                                     static_cast<float>(mixedTerms.Y()) - static_cast<float>(realTerms.X()),
                                     1.0f - (static_cast<float>(squares.Y()) + static_cast<float>(squares.X())));
        rw::math::vpu::Vector3 yAxis(static_cast<float>(mixedTerms.X()) - static_cast<float>(realTerms.Z()),
                                     1.0f - (static_cast<float>(squares.Z()) + static_cast<float>(squares.X())),
                                     static_cast<float>(realTerms.X()) + static_cast<float>(mixedTerms.Y()));
        rw::math::vpu::Vector3 xAxis(1.0f - (static_cast<float>(squares.Z()) + static_cast<float>(squares.Y())),
                                     static_cast<float>(realTerms.Z()) + static_cast<float>(mixedTerms.X()),
                                     static_cast<float>(mixedTerms.Z()) - static_cast<float>(realTerms.Y()));
        return rw::math::vpu::Matrix33(xAxis, yAxis, zAxis);
    }

    /**
    \brief Integrates an angular velocity over one step: q += (omega, 0) * q / 2.
    \param omega  The angular velocity (times the step length).
    */
    // 0x834349A0
    void Rotate(const rw::math::vpu::Vector3 &omega)
    {
        const rw::math::vpu::Vector3 &v = reinterpret_cast<const rw::math::vpu::Vector3 &>(*this);
        float dot = rw::math::vpu::Dot(omega, v);
        rw::math::vpu::Vector3 tmp = omega * rw::math::vpu::VecFloat(r) + rw::math::vpu::Cross(omega, v);

        r -= dot * 0.5f;
        i += static_cast<float>(tmp.X()) * 0.5f;
        j += static_cast<float>(tmp.Y()) * 0.5f;
        k += static_cast<float>(tmp.Z()) * 0.5f;
    }
};

} // namespace physics
} // namespace rw

#endif // SOURCE_PHYSICS_CORE_TYPES_PRIVATE_QUATERNION_HPP
