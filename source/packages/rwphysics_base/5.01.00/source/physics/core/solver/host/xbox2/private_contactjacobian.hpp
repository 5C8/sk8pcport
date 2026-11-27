// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ContactJacobian, the Xbox 360 solver's per-contact constraint data, and its accessors.
///
/// RenderWare Physics 5.01 (no reference source covers this header). Each fpu Vector3 member and
/// the word after it share one 16-byte slot; the vector getters read the slots as __vector4
/// (RWP_SLOT, as in rw/physics/rigidbodymethods.h).

#ifndef SOURCE_PHYSICS_CORE_SOLVER_HOST_XBOX2_PRIVATE_CONTACTJACOBIAN_HPP
#define SOURCE_PHYSICS_CORE_SOLVER_HOST_XBOX2_PRIVATE_CONTACTJACOBIAN_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/resource/resourcetarget.h"
#include "rw/math/vpu/matrix33.h"

#ifndef RWP_SLOT
/// The 16-byte slot of an fpu Vector3 member and the word after it, as a vector.
#define RWP_SLOT(member) (*(__vector4 *)&(member))
#endif

/// Alignment of a contact jacobian: one 128-byte cache line.
#define RWPCONTACTJACOBIANALIGNMENT 128

namespace rw {
namespace physics {

class Simulation;

/// The 16-byte slots of a contact stack entry: the Contact layout the contact generator writes
/// (words of the slots in brackets) and the ContactJacobian layout that ContactBatchBuild and
/// ContactJacobian::Build leave (both convert an entry in place).
enum
{
    // Contact (input).
    kContactPositionA = 0,          // m_posA [m_bodyA]
    kContactPositionB = 1,          // m_posB [m_bodyB]
    kContactNormal = 2,             // m_ri [m_res]
    kContactUp = 3,                 // m_up [m_mus]
    kContactAt = 4,                 // m_at [m_mud]
    kContactDisplacement = 5,       // m_dsp [m_tag]
    kContactComA = 6,               // m_pad: body A's m_com [reaction forces id]
    kContactComB = 7,
    kContactInertiaFullA = 8,       // body A's m_Ifull [m_invm]
    kContactInertiaFullB = 9,
    kContactInertiaSplitA = 10,     // body A's m_Isplt [m_state]
    kContactInertiaSplitB = 11,
    kContactForceA = 12,            // body A's m_force
    kContactForceB = 13,
    kContactTorqueA = 14,           // body A's m_torque
    kContactTorqueB = 15,

    // ContactJacobian (output).
    kJacobianRadiusA = 0,           // m_ra [m_ia]
    kJacobianRadiusB = 1,           // m_rb [m_ib]
    kJacobianFrameRi = 2,           // m_CT_ri [m_nb]
    kJacobianFrameUp = 3,           // m_CT_up [m_mus]
    kJacobianFrameAt = 4,           // m_CT_at [m_mud]
    kJacobianImpulse = 5,           // m_Pos_Imp [m_Pst_Imp]
    kJacobianLimit = 6,             // m_Pos_Lim [m_dist]
    kJacobianConstraintRi = 7,      // m_C_ri [m_bodya]
    kJacobianIRACRi = 8,            // m_IRAC_ri [m_ima]
    kJacobianIRBCRi = 9,            // m_IRBC_ri [m_imb]
    kJacobianConstraintUp = 10,     // m_C_up [m_bodyb]
    kJacobianIRACUp = 11,
    kJacobianIRBCUp = 12,
    kJacobianConstraintAt = 13,     // m_C_at [m_tag]
    kJacobianIRACAt = 14,
    kJacobianIRBCAt = 15,

    kContactSlots = 16              // one contact: 256 bytes, two cache lines
};

/// The solver data of a contact between two rigid bodies: the lever arms and ids of both bodies,
/// the contact frame (m_CT rows) with the static and dynamic friction coefficients, the impulses,
/// limit and separation distance, and the constraint and inverse inertia matrices (stored by rows,
/// with scalars in the fourth words). 256 bytes; everything is private.
class ContactJacobian
{
    rw::math::fpu::Vector3Template<float> m_ra;
    unsigned int m_ia;
    rw::math::fpu::Vector3Template<float> m_rb;
    unsigned int m_ib;
    rw::math::fpu::Vector3Template<float> m_CT_ri;
    unsigned int m_nb;
    rw::math::fpu::Vector3Template<float> m_CT_up;
    float m_mus;
    rw::math::fpu::Vector3Template<float> m_CT_at;
    float m_mud;
    rw::math::fpu::Vector3Template<float> m_Pos_Imp;
    float m_Pst_Imp;
    rw::math::fpu::Vector3Template<float> m_Pos_Lim;
    float m_dist;
    rw::math::fpu::Vector3Template<float> m_C_ri;
    int m_bodya;
    rw::math::fpu::Vector3Template<float> m_IRAC_ri;
    float m_ima;
    rw::math::fpu::Vector3Template<float> m_IRBC_ri;
    float m_imb;
    rw::math::fpu::Vector3Template<float> m_C_up;
    int m_bodyb;
    rw::math::fpu::Vector3Template<float> m_IRAC_up;
    float m_pad0;
    rw::math::fpu::Vector3Template<float> m_IRBC_up;
    float m_pad1;
    rw::math::fpu::Vector3Template<float> m_C_at;
    unsigned int m_tag;
    rw::math::fpu::Vector3Template<float> m_IRAC_at;
    float m_pad2;
    rw::math::fpu::Vector3Template<float> m_IRBC_at;
    float m_pad3;

    // The solver (the batch compilers, pipelines and spies of Simulation) reads and writes
    // the jacobians directly.
    friend class Simulation;
    friend class SimulationWorkspace;   // GetResourceDescriptor sizes the jacobian stacks

    ContactJacobian();

    ~ContactJacobian();

    /**
      \brief Gets the size and alignment of a ContactJacobian.
    */
    // 0x83434C10
    static rw::ResourceDescriptor GetResourceDescriptor()
    {
        return rw::ResourceDescriptor(sizeof(ContactJacobian), RWPCONTACTJACOBIANALIGNMENT);
    }

    void SetPosImp(const rw::math::vpu::Vector3 &);

    void SetPstImp(const float);

    // 0x83430FE0
    int GetBodyA() const
    {
        return m_bodya;
    }

    // 0x83430FE8
    int GetBodyB() const
    {
        return m_bodyb;
    }

    // 0x83430FF0
    unsigned int GetTag() const
    {
        return m_tag;
    }

    // 0x83430FF8
    const rw::math::vpu::Vector3 GetPosImp() const
    {
        return rw::math::vpu::Vector3(RWP_SLOT(m_Pos_Imp));
    }

    const float GetPstImp() const;

    const rw::math::vpu::Vector3 GetPosLimit() const;

    const float GetPstLimit() const;

    // 0x83431008
    const rw::math::vpu::Vector3 GetRadiusA() const
    {
        return rw::math::vpu::Vector3(RWP_SLOT(m_ra));
    }

    // 0x83431018
    const rw::math::vpu::Vector3 GetRadiusB() const
    {
        return rw::math::vpu::Vector3(RWP_SLOT(m_rb));
    }

    const unsigned int GetIdA() const;

    const unsigned int GetIdB() const;

    // 0x83431028
    const unsigned int GetFlag() const
    {
        return m_nb;
    }

    const rw::math::vpu::Matrix33 GetMatCT() const;

    const float GetMuS() const;

    const float GetMuD() const;

    /**
      \return The matrix with the rows m_C_ri, m_C_up and m_C_at.
    */
    // 0x83431030
    const rw::math::vpu::Matrix33 GetMatC() const
    {
        rw::math::vpu::Matrix33 result;
        result.xAxis.mV = RWP_SLOT(m_C_ri);
        result.yAxis.mV = RWP_SLOT(m_C_up);
        result.zAxis.mV = RWP_SLOT(m_C_at);
        return result;
    }

    // 0x83431060
    const float GetImA() const
    {
        return m_ima;
    }

    // 0x83431068
    const float GetImB() const
    {
        return m_imb;
    }

    const rw::math::vpu::Matrix33 GetMatIRAC() const;

    const rw::math::vpu::Matrix33 GetMatIRBC() const;

    void Build(Simulation *);
};

} // namespace physics
} // namespace rw

#endif // SOURCE_PHYSICS_CORE_SOLVER_HOST_XBOX2_PRIVATE_CONTACTJACOBIAN_HPP
