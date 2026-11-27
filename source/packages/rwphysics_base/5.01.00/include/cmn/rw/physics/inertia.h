// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The inertia of a rigid body: inverse mass and inertia tensor, motion limits and drag. The #line
/// directives give the asserts the line numbers the binary passes.

#ifndef RW_PHYSICS_INERTIA_H
#define RW_PHYSICS_INERTIA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/debug/debug.h"
#include "rw/math/fpu/constants.h"
#include "rw/core/resource/resourcetarget.h"
#include "rw/math/vpu/vector3.h"

namespace rw {
namespace physics {

/// The inertia of a rigid body: the diagonal inverse inertia tensor (m_invt) and inverse mass, the
/// spherical inertia (the largest principal inertia), the largest linear and angular displacement
/// per step and the linear and angular drag coefficients (0 to 1).
class Inertia
{
    rw::math::vpu::Vector3 m_invt;
    float m_invm;
    float m_spherical;
    float m_dsp_max;
    float m_omg_max;
    float m_lin_drag;
    float m_ang_drag;

public:
    /**
      \brief Constructs a unit inertia: unit mass and tensor, unlimited linear displacement, an
             angular displacement of at most 1 per step, no drag.
    */
    // 0x83439B40
    Inertia()
    : m_invt(rw::math::vpu::Vector3(1.0f, 1.0f, 1.0f)),
      m_invm(1.0f),
      m_spherical(1.0f),
      m_dsp_max(rw::math::fpu::MAX_FLOAT),
      m_omg_max(1.0f),
      m_lin_drag(0.0f),
      m_ang_drag(0.0f)
    {
    }

    // 0x83439B98
    ~Inertia()
    {
    }

    static rw::ResourceDescriptor GetResourceDescriptor();

    // 0x8343BC80
    void EndianSwap()
    {
    }

    // 0x82A5F9C8
    rw::math::vpu::Vector3 GetInverseInertia() const
    {
        return m_invt;
    }

    // 0x834301F8
    const float &GetSphericalInertia() const
    {
        return m_spherical;
    }

    // 0x82A5F9D8
    const float &GetInverseMass() const
    {
        return m_invm;
    }

    // 0x83430200
    const float &GetMaxLinearDisplacement() const
    {
        return m_dsp_max;
    }

    // 0x83430208
    const float &GetMaxAngularDisplacement() const
    {
        return m_omg_max;
    }

    // 0x83430210
    const float &GetLinearDrag() const
    {
        return m_lin_drag;
    }

    // 0x83430218
    const float &GetAngularDrag() const
    {
        return m_ang_drag;
    }

    /**
      \brief Sets the diagonal inverse inertia tensor and the spherical inertia derived from it.
      \param it  The inverse inertia about x, y and z; no element negative.
    */
    // 0x82D1E3C0
    void SetInverseInertia(const rw::math::vpu::Vector3 &it)
    {
#line 479
        rwASSERTM((static_cast<float>(it.X()) >= 0.0f) && (static_cast<float>(it.Y()) >= 0.0f) && (static_cast<float>(it.Z()) >= 0.0f), ("Invalid inverse inertia tensor in inertia setup"));
        m_invt = it;

        // The spherical inertia is the inverse of the smallest inverse inertia term.
        m_spherical = (static_cast<float>(it.X()) < static_cast<float>(it.Y())) ? static_cast<float>(it.X()) : static_cast<float>(it.Y());
        m_spherical = 1.0f / ((m_spherical < static_cast<float>(it.Z())) ? m_spherical : static_cast<float>(it.Z()));
    }

    /**
      \brief Sets the inverse mass.
      \param invm  The inverse mass, not negative (0 for an immovable body).
    */
    // 0x82D8D608
    void SetInverseMass(const float invm)
    {
#line 509
        rwASSERTM(invm >= 0.0f, ("Invalid inverse mass in Inertia setup, inverse mass must be greater or equal to zero"));
        m_invm = invm;
    }

    void SetMaxLinearDisplacement(const float);

    /**
      \brief Sets the largest angular displacement per step.
      \param adsp  The displacement, not negative.
    */
    // 0x82D6FA20
    void SetMaxAngularDisplacement(const float adsp)
    {
#line 563
        rwASSERTM(adsp >= 0.0f, ("Maximum angular displacement must be greater or equal to zero"));
        m_omg_max = adsp;
    }

    /**
      \brief Sets the linear drag coefficient.
      \param ld  The coefficient, from 0 to 1.
    */
    // 0x82D06830
    void SetLinearDrag(const float ld)
    {
#line 590
        rwASSERTM(ld >= 0.0f, ("The linear drag force coefficient must be greater or equal to zero"));
        rwASSERTM(ld <= 1.0f, ("The linear drag force coefficient must be lower or equal to one"));
        m_lin_drag = ld;
    }

    /**
      \brief Sets the angular drag coefficient.
      \param ad  The coefficient, from 0 to 1.
    */
    // 0x82D06958
    void SetAngularDrag(const float ad)
    {
#line 618
        rwASSERTM(ad >= 0.0f, ("The angular drag force coefficient must be greater or equal to zero"));
        rwASSERTM(ad <= 1.0f, ("The angular drag force coefficient must be lower or equal to one"));
        m_ang_drag = ad;
    }
};

} // namespace physics
} // namespace rw

#endif // RW_PHYSICS_INERTIA_H
