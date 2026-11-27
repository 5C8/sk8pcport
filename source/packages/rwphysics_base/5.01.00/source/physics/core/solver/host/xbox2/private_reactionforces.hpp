// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ReactionForces, the Xbox 360 solver's per-body record of the constraint response, and its
/// accessors.
///
/// RenderWare Physics 5.01 (no reference source covers this header).

#ifndef SOURCE_PHYSICS_CORE_SOLVER_HOST_XBOX2_PRIVATE_REACTIONFORCES_HPP
#define SOURCE_PHYSICS_CORE_SOLVER_HOST_XBOX2_PRIVATE_REACTIONFORCES_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/resource/resourcetarget.h"
#include "rw/math/vpu/vector3.h"

/// Alignment of a ReactionForces record.
#define RWPREACTIONFORCESALIGNMENT 64

namespace rw {
namespace physics {

/// The response the solver computes for one rigid body (the body's reaction forces id selects
/// it): the linear and angular displacement (m_plin, m_pang) and correction (m_vlin, m_vang),
/// kept as raw vectors. 64 bytes.
class ReactionForces
{
public:
    __vector4 m_plin;
    __vector4 m_vlin;
    __vector4 m_pang;
    __vector4 m_vang;

    ReactionForces();

    ~ReactionForces();

    /**
      \brief Gets the size and alignment of a ReactionForces.
    */
    // 0x83434AC0
    static rw::ResourceDescriptor GetResourceDescriptor()
    {
        return rw::ResourceDescriptor(sizeof(ReactionForces), RWPREACTIONFORCESALIGNMENT);
    }

    // 0x83430190
    rw::math::vpu::Vector3 GetLinearDisplacement() const
    {
        return rw::math::vpu::Vector3(m_plin);
    }

    // 0x834301A0
    rw::math::vpu::Vector3 GetLinearCorrection() const
    {
        return rw::math::vpu::Vector3(m_vlin);
    }

    // 0x834301B0
    rw::math::vpu::Vector3 GetAngularDisplacement() const
    {
        return rw::math::vpu::Vector3(m_pang);
    }

    // 0x834301C0
    rw::math::vpu::Vector3 GetAngularCorrection() const
    {
        return rw::math::vpu::Vector3(m_vang);
    }

    void SetLinearDisplacement(const rw::math::vpu::Vector3 &);

    void SetLinearCorrection(const rw::math::vpu::Vector3 &);

    void SetAngularDisplacement(const rw::math::vpu::Vector3 &);

    void SetAngularCorrection(const rw::math::vpu::Vector3 &);

    /**
      \brief Clears the displacements and corrections.
    */
    // 0x834301D0
    void Reset()
    {
        const __vector4 zero = __vspltisb(0);
        m_vang = zero;
        m_pang = zero;
        m_vlin = zero;
        m_plin = zero;
    }
};

} // namespace physics
} // namespace rw

#endif // SOURCE_PHYSICS_CORE_SOLVER_HOST_XBOX2_PRIVATE_REACTIONFORCES_HPP
