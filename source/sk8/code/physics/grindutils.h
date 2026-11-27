// (c) Electronic Arts. All Rights Reserved.

/// \file
/// GrindUtils: vector helpers the grind physics share (rail direction, normal and skew, approach angles, dead zone).

#ifndef PHYSICS_GRINDUTILS_H
#define PHYSICS_GRINDUTILS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "physics/physdata.h"
#include "rw/math/fpu/scalar.h"
#include "rw/math/vpu/detail/constants_operation_inline.h"
#include "rw/math/vpu/detail/vector3_operation_inline.h"
#include "xcore/impl/assert.h"
#include "physics/phystuneincludes.h"
// The original's Math::Abs (the assert below names it); rwmath's Abs is the same fabs.
namespace Math {

using rw::math::fpu::Abs;

} // namespace Math

namespace Sk8 {
namespace Physics {

struct GrindPrimitive;

/// Static vector helpers of the grind physics (all inline).
class GrindUtils
{
public:
    // (#line: the members sit on the lines of the original header, where the asserts report them.)

    /**
      \brief The unit direction of a grind primitive, from its start point to its end point.
      \param primitive  The primitive (its points must differ).
      \return           The direction.
    */
    // 0x82DC0A30
#line 25
    static rw::math::vpu::Vector3 CalcNormalizedGrindDir(const GrindPrimitive &primitive)
    {
        const rw::math::vpu::Vector3 dir = primitive.mEndPoint - primitive.mStartPoint;
        const float len = rw::math::vpu::Magnitude(dir);
#line 28
        XCORE_ASSERT(len > 0.f);
        return dir / len;
    }

    /**
      \brief The skew of a grind: the cross product of the grind normal and the grind direction.
      \param grindNormal  The grind normal.
      \param grindDir     The grind direction.
      \return             grindNormal x grindDir.
    */
    // 0x82D49970
#line 37
    static rw::math::vpu::Vector3 CalcGrindSkew(const rw::math::vpu::Vector3 &grindNormal, rw::math::vpu::Vector3 grindDir)
    {
        return rw::math::vpu::Cross(grindNormal, grindDir);
    }

    static rw::math::vpu::Vector3 CalcUpmostNormal(const GrindPrimitive &);

    /**
      \brief The unit normal of a grind direction that points most upwards: (Y x grindDir) x grindDir, made to point
             up; the X axis when the direction is vertical.
      \param grindDir  The unit grind direction.
      \return          The normal.
    */
    // 0x82DC5FD8
#line 46
    static rw::math::vpu::Vector3 CalcUpmostNormal(const rw::math::vpu::Vector3 &grindDir)
    {
        const rw::math::vpu::Vector3 side = rw::math::vpu::Cross(rw::math::vpu::GetVector3_YAxis(), grindDir);
        const rw::math::vpu::Vector3 normal = rw::math::vpu::Cross(side, grindDir);
        float len = rw::math::vpu::Magnitude(normal);
        rw::math::vpu::Vector3 upmostNormal;
        if (len > 0.0f)
        {
            if (normal.GetY() < 0.0f)
            {
                len = -len;
            }
            upmostNormal = normal / len;
        }
        else
        {
            upmostNormal = rw::math::vpu::GetVector3_XAxis();
        }
        return upmostNormal;
    }

    /**
      \brief The vertical part of the approach to a grind: the Y of the unit deck velocity across the grind direction.
      \param grindDir  The unit grind direction.
      \param deckVel   The deck's velocity.
      \return          That Y, 0 when the velocity runs (almost) along the grind.
    */
    // 0x82DDBDD8
#line 64
    static float CalcVerticalApproach(const rw::math::vpu::Vector3 &grindDir, const rw::math::vpu::Vector3 &deckVel)
    {
        const rw::math::vpu::Vector3 across = deckVel - grindDir * rw::math::vpu::Dot(deckVel, grindDir);
        const float len = rw::math::vpu::Magnitude(across);
        if (len > 0.001f)
        {
            const rw::math::vpu::Vector3 approachDir = across / len;
            return approachDir.GetY();
        }
        return 0.0f;
    }

    /**
      \brief The sine of the slope the deck approaches a primitive at: the Y of the unit deck velocity across the
             primitive's tangent.
      \param primitiveTangent  The unit tangent of the primitive.
      \param deckVel           The deck's velocity.
      \return                  That Y, 0 when the velocity runs (almost) along the tangent.
    */
    // 0x82DDBEE8
#line 83
    static float CalcApproachSlopeSine(const rw::math::vpu::Vector3 &primitiveTangent, const rw::math::vpu::Vector3 &deckVel)
    {
        const rw::math::vpu::Vector3 across = deckVel - primitiveTangent * rw::math::vpu::Dot(deckVel, primitiveTangent);
        const float len = rw::math::vpu::Magnitude(across);
        if (len > 0.01f)
        {
            const rw::math::vpu::Vector3 approachDir = across / len;
            return approachDir.GetY();
        }
        return 0.0f;
    }

    /**
      \brief Applies a dead zone to a control value: 0 inside [-deadZone, deadZone], rescaled to reach +-1 outside.
      \param control   The control value, in [-1, 1].
      \param deadZone  The dead zone, in [0, 1].
      \return          The adjusted value.
    */
    // 0x82DD2AC0
#line 104
    static float AdjustControlForDeadZone(const float control, const float deadZone)
    {
#line 105
        XCORE_ASSERT(Math::Abs( control ) <= 1.f && deadZone >= 0.f && deadZone <= 1.f);
        if (control > deadZone)
        {
            return (control - deadZone) / (1.0f - deadZone);
        }
        if (control < -deadZone)
        {
            return (control + deadZone) / (1.0f - deadZone);
        }
        return 0.0f;
    }
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_GRINDUTILS_H
