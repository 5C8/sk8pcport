// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Euler angles of a direction: heading about y, pitch from the y component, and roll as given.

#ifndef SCAFFOLD_CORE_MATH_EULER_H
#define SCAFFOLD_CORE_MATH_EULER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "angle.h"

#include <xboxmath.h>

namespace Math {

/// angle wrapped to [-PI, PI).
// 0x829759A0
inline float NormalizeAngleMinusPiToPi(const float angle)
{
    if (angle < -rw::math::fpu::PI || angle >= rw::math::fpu::PI)
    {
        return Angle::AngleNormalization(angle);
    }
    return angle;
}

/**
  \brief The Euler angles of a unit direction: x the pitch (arcsine of vec.y), y the heading in the
         XZ plane (as Angle::GetHeading: 0 along +z, PI / 2 along +x), z roll.
  \return The zero vector when vec is (nearly) vertical (XZ length not above 1.0e-4).
*/
// 0x829884A8
inline rw::math::vpu::Vector3 EulerXYZFromNormalizedVector(const rw::math::vpu::Vector3 &vec, const float roll)
{
    rw::math::vpu::Vector3 euler(0.0f, 0.0f, 0.0f);
    rw::math::vpu::Vector3 vecXZ(vec.GetX(), 0.0f, vec.GetZ());
    const rw::math::vpu::VecFloat lengthXZ = rw::math::vpu::Magnitude(vecXZ);

    if (lengthXZ > rw::math::vpu::VecFloat(0.0001f))
    {
        const rw::math::vpu::VecFloat minusOne(-1.0f);
        const rw::math::vpu::VecFloat one(1.0f);
        const rw::math::vpu::VecFloat zero(0.0f);
        vecXZ = vecXZ / lengthXZ;

        // The quadrant gives a base angle; the arcsine of the component across that base axis
        // adds the angle within the quadrant.
        float baseAngle = 0.0f;
        rw::math::vpu::VecFloat opp = zero;     // every branch sets it; the binary stores the zero
        if (vecXZ.GetX() >= zero)
        {
            if (vecXZ.GetZ() >= zero)
            {
                opp = vecXZ.GetX();
            }
            else
            {
                opp = -vecXZ.GetZ();
                baseAngle = rw::math::fpu::HALF_PI;
            }
        }
        else
        {
            if (vecXZ.GetZ() <= zero)
            {
                opp = -vecXZ.GetX();
                baseAngle = rw::math::fpu::PI;
            }
            else
            {
                opp = vecXZ.GetZ();
                baseAngle = 3.0f * rw::math::fpu::HALF_PI;
            }
        }

        euler.SetY(NormalizeAngleMinusPiToPi(static_cast<float>(rw::math::vpu::ASin(rw::math::vpu::Clamp(opp, minusOne, one))) + baseAngle));
        euler.SetX(rw::math::vpu::ASin(rw::math::vpu::Clamp(vec.GetY(), minusOne, one)));
        euler.SetZ(roll);
    }
    return euler;
}

/// The heading of a unit direction (the y of EulerXYZFromNormalizedVector).
// 0x82988850
inline float GetHeadingFromVector(const rw::math::vpu::Vector3 &vec)
{
    return EulerXYZFromNormalizedVector(vec, 0.0f).GetY();
}

} // namespace Math

#endif // SCAFFOLD_CORE_MATH_EULER_H
