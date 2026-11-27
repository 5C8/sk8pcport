// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The joint limits: how far a joint may move linearly (prismatic limits) and angularly (swing and
/// twist limits). The #line directives give the asserts the line numbers the binary passes.

#ifndef RW_PHYSICS_JOINTLIMITS_H
#define RW_PHYSICS_JOINTLIMITS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "contactgenerator.h"    // SwingType, TwistType
#include "rw/core/debug/debug.h"
#include "rw/core/resource/resourcetarget.h"
#include "rw/math/vpu/scalar.h"
#include "rw/math/vpu/vector3.h"
#include "rw/math/vpu/detail/xbox2/trig_operation_inline.h"

#include <xboxmath.h>

/// Alignment of joint limits (they hold vectors).
#define RWPJOINTLIMITSALIGNMENT 16

/// Smallest swing limit angle, in radians.
#define RWP_JOINTLIMITS_MIN_SWING_ANGLE 0.01f

namespace rw {
namespace physics {

/// The limits of a joint: the prismatic position and displacement limits, the twist and swing
/// displacement limits, and the swing and twist limit angles with their types. The cosines of the
/// two angles are kept with them (m_swingc, m_twistc) for the solver.
class JointLimits
{
    rw::math::vpu::Vector3 m_pprism;
    rw::math::vpu::Vector3 m_vprism;
    float m_vtwist;
    float m_vswing;
    float m_swinga;
    float m_twista;
    float m_swingc;
    float m_twistc;
    SwingType m_swingf;
    TwistType m_twistf;

public:
    /**
      \brief Constructs locked limits: no displacement, zero angles (cosines 1).
    */
    // 0x82D6FD88
    JointLimits()
    : m_pprism(rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f)),
      m_vprism(rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f)),
      m_vtwist(0.0f),
      m_vswing(0.0f),
      m_swinga(0.0f),
      m_twista(0.0f),
      m_swingc(1.0f),
      m_twistc(1.0f),
      m_swingf(SWING_LOCKED),
      m_twistf(TWIST_LOCKED)
    {
    }

    // 0x82D6FD80
    ~JointLimits()
    {
    }

    /**
      \brief Gets the resource requirements of joint limits.
    */
    // 0x8342EE50
    static rw::ResourceDescriptor GetResourceDescriptor()
    {
        return rw::ResourceDescriptor(sizeof(JointLimits), RWPJOINTLIMITSALIGNMENT);
    }

    // 0x8342DCD8
    void EndianSwap()
    {
    }

    // 0x83430220
    rw::math::vpu::Vector3 GetPositionLimit() const
    {
        return m_pprism;
    }

    // 0x83430230
    rw::math::vpu::Vector3 GetDisplacementLimit() const
    {
        return m_vprism;
    }

    // 0x83430240
    SwingType GetSwingType() const
    {
        return m_swingf;
    }

    // 0x83430248
    TwistType GetTwistType() const
    {
        return m_twistf;
    }

    const float &GetSwingAngle() const;

    const float &GetTwistAngle() const;

    /**
      \brief Gets the cosine of the swing limit angle.
    */
    // 0x83430250
    const float &GetSwingLimit() const
    {
        return m_swingc;
    }

    /**
      \brief Gets the cosine of the twist limit angle.
    */
    // 0x83430258
    const float &GetTwistLimit() const
    {
        return m_twistc;
    }

    /**
      \brief Gets the angular displacement limits: (twist, swing, swing).
    */
    // 0x83430260
    rw::math::vpu::Vector3 GetAngularDisplacementLimit() const
    {
        return rw::math::vpu::Vector3(m_vtwist, m_vswing, m_vswing);
    }

    // 0x82D6FE28
    void SetSwingType(const SwingType s)
    {
        m_swingf = s;
    }

    // 0x82D6FE38
    void SetTwistType(const TwistType t)
    {
        m_twistf = t;
    }

    /**
      \brief Sets the swing limit angle and its cosine.
      \param sa  The angle in radians, at least RWP_JOINTLIMITS_MIN_SWING_ANGLE.
    */
    // 0x82D8D700
    void SetSwingAngle(const float sa)
    {
#line 674
        rwASSERT(sa >= RWP_JOINTLIMITS_MIN_SWING_ANGLE);
        m_swinga = sa;
        m_swingc = rw::math::vpu::Cos(rw::math::vpu::VecFloat(sa));
    }

    /**
      \brief Sets the twist limit angle and its cosine.
      \param ta  The angle in radians.
    */
    // 0x82D6FE48
    void SetTwistAngle(const float ta)
    {
        m_twista = ta;
        m_twistc = rw::math::vpu::Cos(rw::math::vpu::VecFloat(ta));
    }

    // 0x82D6FEB0
    void SetPositionLimit(const rw::math::vpu::Vector3 &p)
    {
        m_pprism = p;
    }

    // 0x82D6FEC0
    void SetDisplacementLimit(const rw::math::vpu::Vector3 &d)
    {
        m_vprism = d;
    }

    /**
      \brief Sets the twist displacement limit.
      \param tl  The limit, not negative.
    */
    // 0x82D6FED8
    void SetTwistDisplacementLimit(const float tl)
    {
#line 781
        rwASSERTM(tl >= 0.0f, ("Twist displacement limit in joint limits must be greater or equal to zero"));
        m_vtwist = tl;
    }

    /**
      \brief Sets the swing displacement limit.
      \param sl  The limit, not negative.
    */
    // 0x82D6FFA8
    void SetSwingDisplacementLimit(const float sl)
    {
#line 808
        rwASSERTM(sl >= 0.0f, ("Swing displacement limit in joint limits must be greater or equal to zero"));
        m_vswing = sl;
    }
};

} // namespace physics
} // namespace rw

#endif // RW_PHYSICS_JOINTLIMITS_H
