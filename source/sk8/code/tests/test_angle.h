// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Math::Angle unit test: construction, arithmetic, conversion from degrees, GetHeading and
/// InterpolateTo; and its EATest suite.

#ifndef TESTS_TEST_ANGLE_H
#define TESTS_TEST_ANGLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "support.h"
#include "rw/math/fpu/constants.h"
#include "rw/math/vpu/vector3.h"
#include "scaffold/core/math/angle.h"
#include "xcore/impl/print.h"

#include <math.h>
#include <xboxmath.h>

/// The Math::Angle test (no state).
class TestAngle
{
public:
    /// Prints angles built in several ways and checks GetHeading and InterpolateTo.
    // 0x8308DF38
#line 7
    void TestSimple()
    {
        Math::Angle a1;
        Math::Angle a2;

        // Default-constructed angles are 0.

        XCORE_SPAM("a1(%0.2f) a2(%0.2f)\n", static_cast<float>(a1), static_cast<float>(a2));

        a1 = -rw::math::fpu::HALF_PI;
        a2 = rw::math::fpu::HALF_PI;
        XCORE_SPAM("a1(%0.2f) a2(%0.2f)\n", static_cast<float>(a1), static_cast<float>(a2));

        // -90 + 90 degrees.
        a1 += a2;

        XCORE_SPAM("a1(%0.2f) a2(%0.2f)\n", static_cast<float>(a1), static_cast<float>(a2));

        Math::Angle a3;
        XCORE_SPAM("a1(%0.2f) a2(%0.2f) a3(%0.2f)\n", static_cast<float>(a1), static_cast<float>(a2), static_cast<float>(a3));

        a3 = a1 + a2;
        XCORE_SPAM("a1(%0.2f) a2(%0.2f) a3(%0.2f)\n", static_cast<float>(a1), static_cast<float>(a2), static_cast<float>(a3));

        if (a3 == a2)
        {
            XCORE_SPAM("a3 == a2!\n");
        }

        // 90 degrees, from an int and from a float (the PDB has two a4s: each one had a scope of
        // its own).

        {

            Math::Angle a4 = Math::Angle::Deg2Ang(90);
            XCORE_SPAM("a1(%0.2f) a2(%0.2f) a3(%0.2f) a4(%0.2f)\n", static_cast<float>(a1), static_cast<float>(a2), static_cast<float>(a3), static_cast<float>(a4));
        }

        {
            Math::Angle a4 = Math::Angle::Deg2Ang(90.0f);
            XCORE_SPAM("a1(%0.2f) a2(%0.2f) a3(%0.2f) a4(%0.2f)\n", static_cast<float>(a1), static_cast<float>(a2), static_cast<float>(a3), static_cast<float>(a4));
        }

        // The heading of the direction (sin a, 0, cos a) is a again: a in steps of PI / 16 from 0 to
        // 15 PI / 16 (half the circle).
        for (int i = 0; i < 16; ++i)
        {
            Math::Angle a5(static_cast<float>(i) * (rw::math::fpu::PI / 16.0f));
            Math::Angle a6 = Math::Angle::GetHeading(rw::math::vpu::Vector3(rw::math::vpu::Sin(a5.Radians()), rw::math::vpu::VecFloat(0.0f), rw::math::vpu::Cos(a5.Radians())));
            XCORE_SPAM("a5(%0.2f) a6(%0.2f)\n", static_cast<float>(a5), static_cast<float>(a6));

            TESTS_ASSERT_MSG(fabsf(a5.Radians() - a6.Radians()) < 0.00001f, "Error found in Sk8::Angle::GetHeading");
        }

        // Halfway from -135 to 135 degrees, the short way round, is 180 degrees (wrapped to -PI).




        Math::Angle a7(-3.0f * rw::math::fpu::QUARTER_PI);
        Math::Angle a8(3.0f * rw::math::fpu::QUARTER_PI);
        a7.InterpolateTo(a8, 0.5f);

        XCORE_SPAM("a7(%0.2f)\n", static_cast<float>(a7));

        const float error = fabsf(static_cast<float>(a7)) - rw::math::fpu::PI;
        TESTS_ASSERT_MSG(error < 0.00001f, "Error found in Sk8::Angle::InterpolateTo");

    }
};

#endif // TESTS_TEST_ANGLE_H
