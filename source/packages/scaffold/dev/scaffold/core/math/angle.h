// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Math::Angle: an angle in radians that is kept wrapped to [-PI, PI).

#ifndef SCAFFOLD_CORE_MATH_ANGLE_H
#define SCAFFOLD_CORE_MATH_ANGLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/fpu/constants.h"
#include "rw/math/vpu/detail/xbox2/trig_operation_inline.h"
#include "rw/math/vpu/matrix33.h"
#include "rw/math/vpu/matrix44affine.h"
#include "rw/math/vpu/vector3.h"
#include "scaffold/core/math/math.h"

#include <xboxmath.h>

namespace Math {

class Angle;

// Defined after the class; InterpolateTo uses them.
inline Angle operator+(const Angle &lhs, const Angle &rhs);
inline Angle operator-(const Angle &lhs, const Angle &rhs);
inline Angle operator-(const Angle &angle);
inline Angle operator*(const Angle &lhs, float rhs);

/// An angle in radians, kept wrapped to [-PI, PI): the constructors and the arithmetic operators
/// wrap every result (Normalize).
class Angle
{
    float mAngle;

public:
    // 0x82965BD8
    Angle(const Angle &rhs)
    : mAngle(rhs.mAngle)
    {
    }

    // 0x82975540
    Angle(const float fAngle)
    : mAngle(Normalize(fAngle))
    {
    }

    // 0x82965BC0
    Angle()
    : mAngle(0.0f)
    {
    }

    // 0x82965BE8
    Angle &operator=(const Angle &rhs)
    {
        mAngle = rhs.mAngle;
        return *this;
    }

    /// The angle of iDegrees degrees.
    // 0x8308D7F8
    static Angle Deg2Ang(int iDegrees)
    {
        return Angle(rw::math::vpu::DegToRad(rw::math::vpu::VecFloat(static_cast<float>(iDegrees))));
    }

    /// The angle of fDegrees degrees.
    // 0x8308D730
    static Angle Deg2Ang(float fDegrees)
    {
        return Angle(rw::math::vpu::DegToRad(rw::math::vpu::VecFloat(fDegrees)));
    }

    static bool IsZeroTo180(const Angle &);

    // 0x8308BD58
    bool operator==(const Angle &rhs) const
    {
        return mAngle == rhs.mAngle;
    }

    bool operator<(const Angle &rhs) const;

    // 0x82965C20
    bool operator>(const Angle &rhs) const
    {
        return mAngle > rhs.mAngle;
    }

    bool operator<=(const Angle &) const;

    // 0x82965C48
    bool operator>=(const Angle &rhs) const
    {
        return mAngle >= rhs.mAngle;
    }

    bool operator!=(const Angle &) const;

    // 0x829755B0
    Angle &operator+=(const Angle &rhs)
    {
        mAngle = rhs.mAngle + mAngle;
        mAngle = Normalize(mAngle);
        return *this;
    }

    // 0x82D74670
    Angle &operator-=(const Angle &rhs)
    {
        mAngle = mAngle - rhs.mAngle;
        mAngle = Normalize(mAngle);
        return *this;
    }

    // 0x82975630
    Angle &operator*=(float rhs)
    {
        mAngle = mAngle * rhs;
        mAngle = Normalize(mAngle);
        return *this;
    }

    // 0x82965C70
    operator float() const
    {
        return mAngle;
    }

    /// The angle in degrees.
    // 0x82965C80
    float Degrees() const
    {
        return rw::math::vpu::RadToDeg(rw::math::vpu::VecFloat(mAngle));
    }

    // 0x82965CE0
    float Radians() const
    {
        return mAngle;
    }

    /**
      \brief f wrapped to [-PI, PI): f less its whole turns (rounded towards 0), then one turn
             more or less.
    */
    // 0x82965CF0
    static float AngleNormalization(float f)
    {
        f -= static_cast<float>(static_cast<int>(f * (1.0f / rw::math::fpu::TWO_PI))) * rw::math::fpu::TWO_PI;
        if (f >= rw::math::fpu::PI)
        {
            return f - rw::math::fpu::TWO_PI;
        }
        if (f < -rw::math::fpu::PI)
        {
            return f + rw::math::fpu::TWO_PI;
        }
        return f;
    }

    /// f wrapped to [-PI, PI) (AngleNormalization only when it is outside).
    // 0x82965D78
    static float Normalize(float f)
    {
        if (f < -rw::math::fpu::PI || f >= rw::math::fpu::PI)
        {
            return AngleNormalization(f);
        }
        return f;
    }

    static Angle GetHeading(const rw::math::vpu::Matrix33 &);

    static Angle GetHeading(const rw::math::vpu::Matrix44Affine &);

    /**
      \brief The heading of a direction in the XZ plane (y ignored): 0 along +z, PI / 2 along +x,
             PI along -z, -PI / 2 (3 PI / 2 wrapped) along -x.
      \param vec  The direction; need not be a unit vector, must not be vertical.
    */
    // 0x8308D8E0
    static Angle GetHeading(const rw::math::vpu::Vector3 &vec)
    {
        Angle heading;

        // NormalizeXZ(vec) written out as the binary has it: the local built, then normalized in
        // place (only this form reproduces the binary's store of vecXZ before the normalization).
        rw::math::vpu::Vector3 vecXZ(vec.GetX(), 0.0f, vec.GetZ());
        vecXZ = rw::math::vpu::Normalize(vecXZ);

        // The quadrant gives a base angle; the arcsine of the component across that base axis
        // adds the angle within the quadrant. The components are compared as floats.
        float opp;
        if (static_cast<float>(vecXZ.GetX()) >= 0.0f)
        {
            if (static_cast<float>(vecXZ.GetZ()) >= 0.0f)
            {
                opp = vecXZ.GetX();
            }
            else
            {
                opp = -vecXZ.GetZ();
                heading = Angle(rw::math::fpu::HALF_PI);
            }
        }
        else
        {
            if (static_cast<float>(vecXZ.GetZ()) <= 0.0f)
            {
                opp = -vecXZ.GetX();
                heading = Angle(rw::math::fpu::PI);
            }
            else
            {
                opp = vecXZ.GetZ();
                heading = Angle(3.0f * rw::math::fpu::HALF_PI);
            }
        }

        // Clamped to [-1, 1] against rounding before the arcsine.
        opp = Fsel(-1.0f - opp, -1.0f, opp);
        opp = Fsel(1.0f - opp, opp, 1.0f);
        heading += Angle(rw::math::vpu::ASin(rw::math::vpu::VecFloat(opp)));
        return heading;
    }

    /**
      \brief Moves the angle by amount (0 to 1) of the way to target, the short way round.
      \return This angle.
    */
    // 0x829756A8
    Angle &InterpolateTo(const Angle &target, float amount)
    {
        *this += (target - *this) * amount;
        return *this;
    }
};

// 0x82965BF8
inline bool Angle::operator<(const Angle &rhs) const
{
    return mAngle < rhs.mAngle;
}

// 0x82975798
inline Angle operator+(const Angle &lhs, const Angle &rhs)
{
    return Angle(lhs.Radians() + rhs.Radians());
}

// 0x82975810
inline Angle operator-(const Angle &lhs, const Angle &rhs)
{
    return Angle(lhs.Radians() - rhs.Radians());
}

// 0x82975888
inline Angle operator-(const Angle &angle)
{
    return Angle(Angle::Normalize(-angle.Radians()));
}

// 0x82975928
inline Angle operator*(const Angle &lhs, float rhs)
{
    return Angle(lhs.Radians() * rhs);
}

} // namespace Math

#endif // SCAFFOLD_CORE_MATH_ANGLE_H
