// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The drive spy of the simulation (rw::physics::DriveSpy), Xbox 360 version: the record of a
/// solved drive (linear and angular stress, distances to the key frame) kept for diagnostics.

#ifndef RW_PHYSICS_DRIVESPYMETHODS_H
#define RW_PHYSICS_DRIVESPYMETHODS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/resource/resourcetarget.h"
#include "rw/math/vpu/vector3.h"

namespace rw {
namespace physics {

class Drive;
class Simulation;

/**
The record the solver keeps of a drive for the spy (diagnostic) interface: the linear and angular
stress applied, the linear and angular distances to the drive's key frame, the drive and its tag.
*/
class DriveSpy
{
    rw::math::vpu::Vector3 m_lstress;
    rw::math::vpu::Vector3 m_astress;
    float m_lindst;
    float m_angdst;
    int m_drive;
    unsigned int m_tag;

    // Simulation::Spy*Jacobians fills the records through the private setters.
    friend class Simulation;

public:
    DriveSpy();

    ~DriveSpy();

    static rw::ResourceDescriptor GetResourceDescriptor();

    static unsigned int GetSize();

    static unsigned int GetAlignment();

    Drive *GetDrive(Simulation *) const;

    unsigned int GetTag() const;

    float GetLinearDistanceToKey() const;

    float GetAngularDistanceToKey() const;

    rw::math::vpu::Vector3 GetLinearStress() const;

    rw::math::vpu::Vector3 GetAngularStress() const;

private:
    // 0x834308E0
    void SetDrive(int jt)
    {
        m_drive = jt;
    }

    // 0x834308E8
    void SetTag(const unsigned int tag)
    {
        m_tag = tag;
    }

    // 0x834308F0
    void SetLinearDistanceToKey(const float ldst)
    {
        m_lindst = ldst;
    }

    // 0x834308F8
    void SetAngularDistanceToKey(const float adst)
    {
        m_angdst = adst;
    }

    // 0x83430900
    void SetLinearStress(const rw::math::vpu::Vector3 &lmag)
    {
        m_lstress = lmag;
    }

    // 0x83430910
    void SetAngularStress(const rw::math::vpu::Vector3 &amag)
    {
        m_astress = amag;
    }
};

} // namespace physics
} // namespace rw

#endif // RW_PHYSICS_DRIVESPYMETHODS_H
