// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::tTrajectory: a ballistic trajectory (start position, start velocity, gravity) and its queries.

#ifndef PHYSICS_PHYSTYPES_TRAJECTORY_H
#define PHYSICS_PHYSTYPES_TRAJECTORY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "phystypes.h"
#include "rw/math/vpu/vector3.h"
#include "rw/math/vpu/detail/vector3_operation_inline.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/print.h"

namespace Sk8 {
namespace Physics {

/**
  \brief A ballistic trajectory p(t) = p0 + v0 t + g t^2 / 2: start position m_p0, start velocity
         m_v0, constant acceleration (gravity, pointing down) m_g, and a time m_T (-1 while unset).
         Times are seconds from the start; a physics frame lasts kUpdateTime.
*/
struct tTrajectory
{
    typedef rw::math::vpu::Vector3 tVector;
    typedef rw::math::vpu::VecFloat tVecFloat;
private: SK8_MOD_offboard(friend struct ::Mods::OffBoard::Access;)  // MOD(offboard): private access for the mod (no members added)
    rw::math::vpu::Vector3 m_p0;
    rw::math::vpu::Vector3 m_v0;
    rw::math::vpu::Vector3 m_g;
    rw::math::vpu::VecFloat m_T;

public:
    // (#line: the member functions sit on the lines of the original header; the asserts and the
    // clamp warning report them.)
#line 24
    /// No trajectory yet: zero start position, velocity and gravity, and m_T unset (-1).
    // 0x827FDE20
    tTrajectory() { Reset(); }
    // 0x82D57E78
    void Reset()
    {
        m_p0 = rw::math::vpu::GetVector3_Zero();
        m_v0 = rw::math::vpu::GetVector3_Zero();
        m_g = rw::math::vpu::GetVector3_Zero();
        m_T = tVecFloat(-1.0f);
    }

    /**
      \brief The trajectory from p0 with the velocity v0 under the acceleration g, with the time t.
    */
    // 0x827FDE70
    tTrajectory(const tVector &p0, const tVector &v0, const tVector &g, tVecFloat t)
        : m_p0(p0), m_v0(v0), m_g(g), m_T(t) {}
    // 0x8280B188
    tTrajectory(const tTrajectory &copy) : m_p0(copy.m_p0), m_v0(copy.m_v0), m_g(copy.m_g), m_T(copy.m_T) {}

    /// Sets the trajectory: the start position p0, the start velocity v0, the acceleration g and
    /// the time t.
    // 0x82D11010
    void InitializeTrajectory(const tVector &p0, const tVector &v0, const tVector &g, tVecFloat t)
    {
        m_p0 = p0;
        m_v0 = v0;
        m_g = g;
        m_T = t;
    }

    /**
      \brief The highest point of the trajectory.
      \return  The apex, where the vertical velocity is 0, or the start position when the
               trajectory is already falling (or gravity does not pull it down); see
               _GetHeighestPosition.
    */
    // 0x82D28FE0
    tVector GetHeighestPosition() const
    {
        tVecFloat t_at_max;
        return _GetHeighestPosition(t_at_max);
    }

    /// The time of the highest point (0 when the trajectory is already falling).
    // 0x82DE65C0
    tVecFloat GetTimeToApex() const
    {
        return _GetTimeAtHighestPos();
    }

    /**
      \brief The highest point of the trajectory and its time.
      \param t_at_max_height  Receives the time of the highest point (0 when the trajectory is
                              already falling).
      \return                 The apex, or the start position when the trajectory is already
                              falling.
    */
    // 0x82DCB638
    tVector GetHeighestPosition(float &t_at_max_height) const
    {
        tVecFloat t_at_max;
        const tVector position = _GetHeighestPosition(t_at_max);
        t_at_max_height = t_at_max.GetFloat();
        return position;
    }

    /**
      \brief The position at a time.
      \param t  Seconds from the start.
      \return   p0 + v0 t + g t^2 / 2.
    */
    // 0x82D11050
    tVector GetPositionAtT(tVecFloat t) const
    {
        return m_p0 + m_v0 * t + tVecFloat(0.5f) * m_g * (t * t);
    }

    /**
      \brief The velocity at a time.

      The derivative of GetPositionAtT.
      \param t  Seconds from the start.
      \return   v0 + g t.
    */
    // 0x82DBEF70
    tVector GetVelocityAtT(tVecFloat t) const
    {
        return m_v0 + m_g * t;
    }

    /**
      \brief The velocity framesfromstart physics frames (of kUpdateTime) after the start.
      \return  GetVelocityAtT(framesfromstart * kUpdateTime).
    */
    // 0x82DBEF98
    tVector GetVelocityNFramesFromStart(int framesfromstart) const
    {
        return GetVelocityAtT(tVecFloat((float)framesfromstart * kUpdateTime));
    }

    /**
      \brief The position framesfromstart physics frames (of kUpdateTime) after the start.

      The start is frame 0; GetIndexAtTime gives the frame of a time.
      \return  GetPositionAtT(framesfromstart * kUpdateTime).
    */
    // 0x82DBEFF8
    tVector GetPositionNFramesFromStart(int framesfromstart) const
    {
        return GetPositionAtT(tVecFloat((float)framesfromstart * kUpdateTime));
    }

    /**
      \brief Changes the start velocity so that the position frametoadjust frames after the start
             moves by Adjustment.
      \param frametoadjust  The frame to move (nothing changes for 0 or less).
      \param Adjustment     How far that position moves.
      \param maxAdjustment  The largest velocity change; a larger one is scaled down to it, with a
                            warning.
    */
    // 0x82DD1038
    void AdjustTrajectory(int frametoadjust, const tVector &Adjustment, float maxAdjustment)
    {
        XCORE_ASSERT(maxAdjustment >= 0.0f);

        if (frametoadjust > 0)
        {
            // Moving the position at time t by Adjustment takes a start velocity change of
            // Adjustment / t.
            const tVecFloat adjustTime((float)frametoadjust * kUpdateTime);
            const tVector velocityChange = Adjustment / adjustTime;
            float scale = 1.0f;
            float adjustMagSquared = MagnitudeSquared(velocityChange);
            if (adjustMagSquared > maxAdjustment * maxAdjustment)
            {
                const float adjustMag = rw::math::vpu::Sqrt(adjustMagSquared);
                scale = maxAdjustment / adjustMag;
                XCORE_PRINT("Physics", "XXX Adjust reached clamp %f > %f\n", adjustMag, maxAdjustment);
            }

            m_v0 += velocityChange * scale;
        }
    }

    /**
      \brief The physics frame a time falls in (frame n: n to n + 1 frames after the start).
      \param t  Seconds from the start.
      \return   t / kUpdateTime, truncated.
    */
    // 0x82DCF990
    int GetIndexAtTime(float t) const
    {
        return (int)(t / kUpdateTime);
    }

    /**
      \brief Moves the start position by startPosAdjust, then changes the start velocity so that the
             position frametoadjust frames after the start moves by adjustment in all.
      \param startPosAdjust  How far the start position moves.
      \param frametoadjust   The frame to move (nothing changes for 0 or less).
      \param adjustment      How far that position moves in all.
      \param maxAdjustment   The largest velocity change (see the overload above); it limits the
                             second step only.
    */
    // 0x82DD1278
    void AdjustTrajectory(const tVector &startPosAdjust, int frametoadjust, const tVector &adjustment, float maxAdjustment)
    {
        if (frametoadjust > 0)
        {
            // The start move already moves every later position by startPosAdjust.
            m_p0 += startPosAdjust;
            const tVector newAdjust = adjustment - startPosAdjust;
            AdjustTrajectory(frametoadjust, newAdjust, maxAdjustment);
        }
    }

    /// The latest time the trajectory meets the plane through planePoint with the normal planeNormal,
    /// in time; false when it never does, or only touches it at or before the start.
    // 0x82DD5DC8
    bool CalcGreatestTimeToIntersectPlane(tVector planePoint, tVector planeNormal, tVecFloat &time) const
    {
        // The meeting points of the whole curve, before the start included.
        unsigned int numberIntersections;
        tVector point1;
        tVector point2;
        tVecFloat time1;
        tVecFloat time2;
        _TrajectoryPlaneIntersection(planePoint, planeNormal, numberIntersections, point1, point2, time1, time2);

        switch (numberIntersections)
        {
        case 0:
            // The trajectory never reaches the plane.
            return false;

        case 1:
            // It only touches the plane: that counts when it is after the start.
            time = time1;
            return time > 0.0f;

        case 2:
            // It crosses the plane twice: the later crossing.
            time = Max(time1, time2);
            return true;

        default:
            break;
        }

        // A quadratic has at most two roots.
        XCORE_ASSERT(0);
        return false;
    }

    /// The members, and the physics frame time kUpdateTime as a float and as a VecFloat.
    // 0x827FDEB0
    tVector Get_p0() const
    {
        return m_p0;
    }
    // 0x827FDEC0
    tVector Get_v0() const
    {
        return m_v0;
    }
    // 0x827FDED8
    tVector Get_G() const
    {
        return m_g;
    }
    // 0x827FDEF0
    tVecFloat Get_T() const
    {
        return m_T;
    }
    // 0x82D04E80
    float GetdT_float() const
    {
        return kUpdateTime;
    }
    // 0x82D110B0
    tVecFloat GetdT_VecFloat() const
    {
        return tVecFloat(kUpdateTime);
    }

    /**
      \brief The time step dT over which a straight chord of the trajectory strays from it by R:
             halfway through the step the chord is |g| dT^2 / 8 off, so dT = sqrt(-8 R / g.y).
      \param R  The largest distance between the chord and the trajectory.
    */
    // 0x82D29028
    tVecFloat Get_dTWithErrorR(tVecFloat R) const
    {
        XCORE_ASSERT(_Assert_GravityPointingDown());
        return Sqrt(tVecFloat(-8.0f) * R / Get_G().GetY());
    }

    /**
      \brief Asserts that gravity points straight down (no x or z part, y not above 0), as the apex
             and time step formulas take it.

      Called inside XCORE_ASSERT, so the checks go with the asserts.
      \return  true.
    */
    // 0x82D18608
    bool _Assert_GravityPointingDown() const
    {
        bool gravityDown = true;

        // Each assert reports the whole gravity vector.
        XCORE_ASSERT_MSG(Get_G().GetX() == 0.0f, "HeighestPosition: Gravity is assumed to be down (%0.3f, %0.3f, %0.3f)\n", m_g.GetX().GetFloat(), m_g.GetY().GetFloat(), m_g.GetZ().GetFloat());
        XCORE_ASSERT_MSG(Get_G().GetZ() == 0.0f, "HeighestPosition: Gravity is assumed to be down (%0.3f, %0.3f, %0.3f)\n", m_g.GetX().GetFloat(), m_g.GetY().GetFloat(), m_g.GetZ().GetFloat());
        XCORE_ASSERT_MSG(Get_G().GetY() <= 0.0f, "HeighestPosition: Gravity is assumed to be down (%0.3f, %0.3f, %0.3f)\n", m_g.GetX().GetFloat(), m_g.GetY().GetFloat(), m_g.GetZ().GetFloat());
        return gravityDown;
    }

private:
    /**
      \brief The points where the trajectory meets the plane through planePoint with the normal
             planeNormal.

      On the plane Dot(planeNormal, p(t) - planePoint) = 0, which for p(t) = p0 + v0 t + (g / 2) t^2
      is the quadratic a t^2 + b t + c = 0.
      \param numberIntersections  0 (never), 1 (touches the plane) or 2 (crosses it twice).
      \param point1, time1        The first root, (-b + sqrt(b^2 - 4ac)) / 2a, and its position.
      \param point2, time2        The second root, (-b - sqrt(b^2 - 4ac)) / 2a, and its position
                                  (only for 2).

      With gravity down and an upward planeNormal, a is negative and the first root is the earlier
      one.
    */
    // 0x82DD12E8
    void _TrajectoryPlaneIntersection(const tVector &planePoint, const tVector &planeNormal, unsigned int &numberIntersections,
                                      tVector &point1, tVector &point2, tVecFloat &time1, tVecFloat &time2) const
    {
        // The members are copied first: the outputs are written before the last use of them.
        const tVector p0 = m_p0;
        const tVector v0 = m_v0;
        const tVector halfG = m_g / 2.0f;

        // The coefficients of a t^2 + b t + c = 0: the acceleration, the start velocity and the
        // start position, each measured along planeNormal (c relative to the plane).
        const tVecFloat a = Dot(planeNormal, halfG);
        const tVecFloat b = Dot(planeNormal, v0);
        const tVecFloat c = Dot(planeNormal, p0) - Dot(planePoint, planeNormal);
        const tVecFloat discriminant = b * b - tVecFloat(4.0f) * a * c;

        if (discriminant < 0.0f)
        {
            // No real root: the trajectory never reaches the plane. The other outputs are not
            // written.
            numberIntersections = 0;
        }
        else if (discriminant > 0.0f)
        {
            // Two roots: the trajectory crosses the plane twice (one crossing may be before the
            // start).
            numberIntersections = 2;
            const tVecFloat t1 = (-b + Sqrt(discriminant)) / (tVecFloat(2.0f) * a);
            const tVecFloat t2 = (-b - Sqrt(discriminant)) / (tVecFloat(2.0f) * a);
            time1 = t1;
            time2 = t2;

            // p(t) = (g / 2) t^2 + v0 t + p0 at each root.
            point1 = halfG * t1 * t1 + v0 * t1 + p0;
            point2 = halfG * t2 * t2 + v0 * t2 + p0;
        }
        else
        {
            // A double root: the trajectory only touches the plane. point2 and time2 are not
            // written.
            numberIntersections = 1;
            const tVecFloat t = -b / (tVecFloat(2.0f) * a);
            time1 = t;
            point1 = halfG * t * t + v0 * t + p0;
        }
    }

    /**
      \brief The time of the highest point: the vertical velocity v0.y + g.y t is 0 at
             t = v0.y / -g.y.

      GetTimeToApex returns it; _GetHeighestPosition repeats the computation and also returns the
      position. Without downward gravity (g.y >= 0) a rising trajectory has no apex: 0 is returned
      as well.
      \return  That time, or 0 when the trajectory is already falling or gravity does not pull
               it down.
    */
    // 0x82DD5F08
    tVecFloat _GetTimeAtHighestPos() const
    {
        const tVecFloat zero(0.0f);
        const tVecFloat gravity = m_g.GetY() * -1.0f;
        const tVecFloat upSpeed = m_v0.GetY();

        XCORE_ASSERT(_Assert_GravityPointingDown());

        if (upSpeed < zero || gravity <= 0.0f)
        {
            return zero;
        }

        return upSpeed / gravity;
    }

    /// The highest point and its time (see _GetTimeAtHighestPos; the start and 0 when falling).
    // 0x82D188B0
    tVector _GetHeighestPosition(tVecFloat &t_at_max_height) const
    {
        XCORE_ASSERT(_Assert_GravityPointingDown());

        const tVecFloat zero(0.0f);
        const tVecFloat upSpeed = m_v0.GetY();
        const tVecFloat gravity = m_g.GetY() * -1.0f;
        if (upSpeed < zero || gravity <= 0.0f)
        {
            t_at_max_height = zero;
            return m_p0;
        }

        t_at_max_height = upSpeed / gravity;
        return GetPositionAtT(t_at_max_height);
    }
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_PHYSTYPES_TRAJECTORY_H
