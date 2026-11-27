// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The joint spy of the simulation (rw::physics::JointSpy), Xbox 360 version: the record of a
/// solved joint (linear and angular stress) kept for diagnostics.

#ifndef RW_PHYSICS_JOINTSPYMETHODS_H
#define RW_PHYSICS_JOINTSPYMETHODS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/resource/resourcetarget.h"
#include "rw/math/vpu/vector3.h"

namespace rw {
namespace physics {

class Joint;
class Simulation;

/**
The record the solver keeps of a joint for the spy (diagnostic) interface: the linear and angular
stress applied, the joint and its tag.
*/
class JointSpy
{
    rw::math::vpu::Vector3 m_lstress;
    rw::math::vpu::Vector3 m_astress;
    int m_joint;
    unsigned int m_tag;

    // Simulation::Spy*Jacobians fills the records through the private setters.
    friend class Simulation;

public:
    JointSpy();

    ~JointSpy();

    static rw::ResourceDescriptor GetResourceDescriptor();

    static unsigned int GetSize();

    static unsigned int GetAlignment();

    Joint *GetJoint(Simulation *) const;

    unsigned int GetTag() const;

    rw::math::vpu::Vector3 GetLinearStress() const;

    rw::math::vpu::Vector3 GetAngularStress() const;

private:
    // 0x834308B0
    void SetJoint(int jt)
    {
        m_joint = jt;
    }

    // 0x834308B8
    void SetTag(const unsigned int tag)
    {
        m_tag = tag;
    }

    // 0x834308C0
    void SetLinearStress(const rw::math::vpu::Vector3 &lmag)
    {
        m_lstress = lmag;
    }

    // 0x834308D0
    void SetAngularStress(const rw::math::vpu::Vector3 &amag)
    {
        m_astress = amag;
    }
};

} // namespace physics
} // namespace rw

#endif // RW_PHYSICS_JOINTSPYMETHODS_H
