// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The contact spy of the simulation (rw::physics::ContactSpy), Xbox 360 version: the record of a
/// solved contact (frame, normal and friction stress) kept for diagnostics.
///
/// On this platform a body link value (m_bodyA, m_bodyB) is the address of the rigid body; the
/// simulation parameter of GetBodyA/GetBodyB is unused.

#ifndef RW_PHYSICS_CONTACTSPYMETHODS_H
#define RW_PHYSICS_CONTACTSPYMETHODS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/resource/resourcetarget.h"
#include "rw/math/vpu/matrix44affine.h"

namespace rw {
namespace physics {

class RigidBody;
class Simulation;

/**
The record the solver keeps of a contact for the spy (diagnostic) interface: the contact frame,
the normal and friction stress applied, the two bodies and the contact's tag.
*/
class ContactSpy
{
    rw::math::vpu::Matrix44Affine m_frame;
    rw::math::vpu::Vector3 m_nimp;
    rw::math::vpu::Vector3 m_fric;
    int m_bodyA;
    int m_bodyB;
    unsigned int m_tag;

    // Simulation::Spy*Jacobians fills the records through the private setters.
    friend class Simulation;

public:
    ContactSpy();

    ~ContactSpy();

    static rw::ResourceDescriptor GetResourceDescriptor();

    // 0x82D12C30
    RigidBody *GetBodyA(Simulation *) const
    {
        return reinterpret_cast<RigidBody *>(m_bodyA);
    }

    // 0x82D12C40
    RigidBody *GetBodyB(Simulation *) const
    {
        return reinterpret_cast<RigidBody *>(m_bodyB);
    }

    // 0x82D07088
    unsigned int GetTag() const
    {
        return m_tag;
    }

    // 0x82D07098
    rw::math::vpu::Vector3 GetNormalStress() const
    {
        return m_nimp;
    }

    // 0x82D8D7E0
    rw::math::vpu::Vector3 GetFrictionStress() const
    {
        return m_fric;
    }

    // 0x82D070B0
    rw::math::vpu::Matrix44Affine GetFrame() const
    {
        return m_frame;
    }

private:
    // 0x83430848
    void SetBodyA(int ba)
    {
        m_bodyA = ba;
    }

    // 0x83430850
    void SetBodyB(int bb)
    {
        m_bodyB = bb;
    }

    // 0x83430858
    void SetTag(const unsigned int tag)
    {
        m_tag = tag;
    }

    // 0x83430860
    void SetNormalStress(const rw::math::vpu::Vector3 &csd)
    {
        m_nimp = csd;
    }

    // 0x83430870
    void SetFrictionStress(const rw::math::vpu::Vector3 &fsd)
    {
        m_fric = fsd;
    }

    // 0x83430880
    void SetFrame(const rw::math::vpu::Matrix44Affine &m)
    {
        m_frame = m;
    }
};

} // namespace physics
} // namespace rw

#endif // RW_PHYSICS_CONTACTSPYMETHODS_H
