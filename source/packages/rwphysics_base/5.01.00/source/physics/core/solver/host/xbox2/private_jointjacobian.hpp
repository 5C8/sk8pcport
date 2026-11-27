// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JointJacobian, the Xbox 360 solver's per-joint constraint data, and its accessors.
///
/// RenderWare Physics 5.01 (no reference source covers this header). Each fpu Vector3 member and
/// the word after it share one 16-byte slot; the vector getters read the slots as __vector4
/// (RWP_SLOT, as in rw/physics/rigidbodymethods.h).

#ifndef SOURCE_PHYSICS_CORE_SOLVER_HOST_XBOX2_PRIVATE_JOINTJACOBIAN_HPP
#define SOURCE_PHYSICS_CORE_SOLVER_HOST_XBOX2_PRIVATE_JOINTJACOBIAN_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/resource/resourcetarget.h"
#include "rw/math/vpu/matrix33.h"

#ifndef RWP_SLOT
/// The 16-byte slot of an fpu Vector3 member and the word after it, as a vector.
#define RWP_SLOT(member) (*(__vector4 *)&(member))
#endif

/// Alignment of a joint jacobian: one 128-byte cache line.
#define RWPJOINTJACOBIANALIGNMENT 128

namespace rw {
namespace physics {

class Joint;

/// The solver data of a Joint (a constraint between two rigid bodies with linear and angular
/// limits): the lever arms and ids of both bodies, the impulses, limits and offsets, and the
/// constraint and inverse inertia matrices (stored by rows, with scalars in the fourth words).
/// 384 bytes; everything is private.
class JointJacobian
{
    rw::math::fpu::Vector3Template<float> m_ra;
    unsigned int m_ia;
    rw::math::fpu::Vector3Template<float> m_rb;
    unsigned int m_ib;
    rw::math::fpu::Vector3Template<float> m_Pos_Imp;
    float m_pad1;
    rw::math::fpu::Vector3Template<float> m_Ang_Imp;
    float m_pad2;
    rw::math::fpu::Vector3Template<float> m_LT_ri;
    unsigned int m_nb;
    rw::math::fpu::Vector3Template<float> m_TT_ri;
    float m_pad0;
    rw::math::fpu::Vector3Template<float> m_LT_up;
    float m_Ang_X_Max;
    rw::math::fpu::Vector3Template<float> m_TT_up;
    float m_Ang_Y_Max;
    rw::math::fpu::Vector3Template<float> m_LT_at;
    float m_Ang_X_Min;
    rw::math::fpu::Vector3Template<float> m_TT_at;
    float m_Ang_Y_Min;
    rw::math::fpu::Vector3Template<float> m_Pos_Max;
    float m_Ang_Z_Max;
    rw::math::fpu::Vector3Template<float> m_Pos_Min;
    float m_Ang_Z_Min;
    rw::math::fpu::Vector3Template<float> m_L_ri;
    int m_joint;
    rw::math::fpu::Vector3Template<float> m_IRAL_ri;
    float m_IBT_X_ri;
    rw::math::fpu::Vector3Template<float> m_IAT_ri;
    float m_IBT_Y_ri;
    rw::math::fpu::Vector3Template<float> m_IRBL_ri;
    float m_IBT_Z_ri;
    rw::math::fpu::Vector3Template<float> m_L_up;
    float m_ima;
    rw::math::fpu::Vector3Template<float> m_IRAL_up;
    float m_IBT_X_up;
    rw::math::fpu::Vector3Template<float> m_IAT_up;
    float m_IBT_Y_up;
    rw::math::fpu::Vector3Template<float> m_IRBL_up;
    float m_IBT_Z_up;
    rw::math::fpu::Vector3Template<float> m_L_at;
    float m_imb;
    rw::math::fpu::Vector3Template<float> m_IRAL_at;
    float m_IBT_X_at;
    rw::math::fpu::Vector3Template<float> m_IAT_at;
    float m_IBT_Y_at;
    rw::math::fpu::Vector3Template<float> m_IRBL_at;
    float m_IBT_Z_at;

    // The solver (the batch compilers, pipelines and spies of Simulation) reads and writes
    // the jacobians directly.
    friend class Simulation;
    friend class SimulationWorkspace;   // GetResourceDescriptor sizes the jacobian stacks

    JointJacobian();

    ~JointJacobian();

    /**
      \brief Gets the size and alignment of a JointJacobian.
    */
    // 0x83434BA0
    static rw::ResourceDescriptor GetResourceDescriptor()
    {
        return rw::ResourceDescriptor(sizeof(JointJacobian), RWPJOINTJACOBIANALIGNMENT);
    }

    void SetPosImp(const rw::math::vpu::Vector3 &);

    void SetAngImp(const rw::math::vpu::Vector3 &);

    // 0x83430CB0
    int GetJoint() const
    {
        return m_joint;
    }

    // 0x83430CB8
    rw::math::vpu::Vector3 GetPosImp() const
    {
        return rw::math::vpu::Vector3(RWP_SLOT(m_Pos_Imp));
    }

    // 0x83430CC8
    rw::math::vpu::Vector3 GetAngImp() const
    {
        return rw::math::vpu::Vector3(RWP_SLOT(m_Ang_Imp));
    }

    rw::math::vpu::Vector3 GetRadiusA() const;

    rw::math::vpu::Vector3 GetRadiusB() const;

    rw::math::vpu::Vector3 GetPosMax() const;

    rw::math::vpu::Vector3 GetPosMin() const;

    rw::math::vpu::Vector3 GetAngMax() const;

    rw::math::vpu::Vector3 GetAngMin() const;

    unsigned int GetIdA() const;

    unsigned int GetIdB() const;

    // 0x83430CD8
    unsigned int GetFlag() const
    {
        return m_nb;
    }

    rw::math::vpu::Matrix33 GetLinCT() const;

    rw::math::vpu::Matrix33 GetAngCT() const;

    /**
      \return The matrix with the rows m_L_ri, m_L_up and m_L_at.
    */
    // 0x83430CE0
    rw::math::vpu::Matrix33 GetMatC() const
    {
        rw::math::vpu::Matrix33 result;
        result.xAxis.mV = RWP_SLOT(m_L_ri);
        result.yAxis.mV = RWP_SLOT(m_L_up);
        result.zAxis.mV = RWP_SLOT(m_L_at);
        return result;
    }

    // 0x83430D10
    float GetImA() const
    {
        return m_ima;
    }

    // 0x83430D18
    float GetImB() const
    {
        return m_imb;
    }

    /**
      \return The matrix with the rows m_IRAL_ri, m_IRAL_up and m_IRAL_at.
    */
    // 0x83430D20
    rw::math::vpu::Matrix33 GetMatIRAC() const
    {
        rw::math::vpu::Matrix33 result;
        result.xAxis.mV = RWP_SLOT(m_IRAL_ri);
        result.yAxis.mV = RWP_SLOT(m_IRAL_up);
        result.zAxis.mV = RWP_SLOT(m_IRAL_at);
        return result;
    }

    /**
      \return The matrix with the rows m_IAT_ri, m_IAT_up and m_IAT_at.
    */
    // 0x83430D50
    rw::math::vpu::Matrix33 GetMatIAT() const
    {
        rw::math::vpu::Matrix33 result;
        result.xAxis.mV = RWP_SLOT(m_IAT_ri);
        result.yAxis.mV = RWP_SLOT(m_IAT_up);
        result.zAxis.mV = RWP_SLOT(m_IAT_at);
        return result;
    }

    /**
      \return The matrix with the rows m_IRBL_ri, m_IRBL_up and m_IRBL_at.
    */
    // 0x83430D80
    rw::math::vpu::Matrix33 GetMatIRBC() const
    {
        rw::math::vpu::Matrix33 result;
        result.xAxis.mV = RWP_SLOT(m_IRBL_ri);
        result.yAxis.mV = RWP_SLOT(m_IRBL_up);
        result.zAxis.mV = RWP_SLOT(m_IRBL_at);
        return result;
    }

    /**
      \return The matrix of the nine IBT scalars kept in the fourth words of the IRAL, IAT and IRBL
              slots, row by row (fourth elements zero).
    */
    // 0x83430DB0
    rw::math::vpu::Matrix33 GetMatIBT() const
    {
        return rw::math::vpu::Matrix33(rw::math::vpu::Vector3(m_IBT_X_ri, m_IBT_Y_ri, m_IBT_Z_ri),
                                       rw::math::vpu::Vector3(m_IBT_X_up, m_IBT_Y_up, m_IBT_Z_up),
                                       rw::math::vpu::Vector3(m_IBT_X_at, m_IBT_Y_at, m_IBT_Z_at));
    }

    void Build(const Joint &jtx);
};

} // namespace physics
} // namespace rw

#endif // SOURCE_PHYSICS_CORE_SOLVER_HOST_XBOX2_PRIVATE_JOINTJACOBIAN_HPP
