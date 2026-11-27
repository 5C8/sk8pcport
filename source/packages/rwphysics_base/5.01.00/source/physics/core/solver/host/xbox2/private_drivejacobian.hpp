// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DriveJacobian, the Xbox 360 solver's per-drive constraint data, and its accessors.
///
/// RenderWare Physics 5.01 (no reference source covers this header). Each fpu Vector3 member and
/// the word after it share one 16-byte slot; the vector getters read the slots as __vector4
/// (RWP_SLOT, as in rw/physics/rigidbodymethods.h).

#ifndef SOURCE_PHYSICS_CORE_SOLVER_HOST_XBOX2_PRIVATE_DRIVEJACOBIAN_HPP
#define SOURCE_PHYSICS_CORE_SOLVER_HOST_XBOX2_PRIVATE_DRIVEJACOBIAN_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/resource/resourcetarget.h"
#include "rw/math/vpu/matrix33.h"

#ifndef RWP_SLOT
/// The 16-byte slot of an fpu Vector3 member and the word after it, as a vector.
#define RWP_SLOT(member) (*(__vector4 *)&(member))
#endif

/// Alignment of a drive jacobian (its vector slots).
#define RWPDRIVEJACOBIANALIGNMENT 16

namespace rw {
namespace physics {

class Drive;

/// The solver data of a Drive (a motorized constraint between two rigid bodies):
/// the lever arms and ids of both bodies, the impulses, limits and offsets, and the constraint and
/// inverse inertia matrices (stored by rows, with scalars in the fourth words). 384 bytes;
/// everything is private.
class DriveJacobian
{
    rw::math::fpu::Vector3Template<float> m_ra;
    unsigned int m_ia;
    rw::math::fpu::Vector3Template<float> m_rb;
    unsigned int m_ib;
    rw::math::fpu::Vector3Template<float> m_Pos_Imp;
    float m_lindyn;
    rw::math::fpu::Vector3Template<float> m_Ang_Imp;
    float m_angdyn;
    rw::math::fpu::Vector3Template<float> m_LT_ri;
    unsigned int m_nb;
    rw::math::fpu::Vector3Template<float> m_TT_ri;
    float m_pad0;
    rw::math::fpu::Vector3Template<float> m_LT_up;
    float m_Pos_Lim_X;
    rw::math::fpu::Vector3Template<float> m_TT_up;
    float m_Pos_Lim_Y;
    rw::math::fpu::Vector3Template<float> m_LT_at;
    float m_Ang_Lim_X;
    rw::math::fpu::Vector3Template<float> m_TT_at;
    float m_Ang_Lim_Y;
    rw::math::fpu::Vector3Template<float> m_Pos_Off;
    float m_Pos_Lim_Z;
    rw::math::fpu::Vector3Template<float> m_Ang_Off;
    float m_Ang_Lim_Z;
    rw::math::fpu::Vector3Template<float> m_L_ri;
    int m_drive;
    rw::math::fpu::Vector3Template<float> m_IRAL_ri;
    float m_IBT_ri_X;
    rw::math::fpu::Vector3Template<float> m_IAT_ri;
    float m_IBT_ri_Y;
    rw::math::fpu::Vector3Template<float> m_IRBL_ri;
    float m_IBT_ri_Z;
    rw::math::fpu::Vector3Template<float> m_L_up;
    float m_ima;
    rw::math::fpu::Vector3Template<float> m_IRAL_up;
    float m_IBT_up_X;
    rw::math::fpu::Vector3Template<float> m_IAT_up;
    float m_IBT_up_Y;
    rw::math::fpu::Vector3Template<float> m_IRBL_up;
    float m_IBT_up_Z;
    rw::math::fpu::Vector3Template<float> m_L_at;
    float m_imb;
    rw::math::fpu::Vector3Template<float> m_IRAL_at;
    float m_IBT_at_X;
    rw::math::fpu::Vector3Template<float> m_IAT_at;
    float m_IBT_at_Y;
    rw::math::fpu::Vector3Template<float> m_IRBL_at;
    float m_IBT_at_Z;

    // The solver (the batch compilers, pipelines and spies of Simulation) reads and writes
    // the jacobians directly.
    friend class Simulation;
    friend class SimulationWorkspace;   // GetResourceDescriptor sizes the jacobian stacks

    DriveJacobian();

    ~DriveJacobian();

    /**
      \brief Gets the size and alignment of a DriveJacobian.
    */
    // 0x83434BD8
    static rw::ResourceDescriptor GetResourceDescriptor()
    {
        return rw::ResourceDescriptor(sizeof(DriveJacobian), RWPDRIVEJACOBIANALIGNMENT);
    }

    void SetPosImp(const rw::math::vpu::Vector3 &);

    void SetAngImp(const rw::math::vpu::Vector3 &);

    // 0x83430E48
    int GetDrive() const
    {
        return m_drive;
    }

    // 0x83430E50
    rw::math::vpu::Vector3 GetPosImp() const
    {
        return rw::math::vpu::Vector3(RWP_SLOT(m_Pos_Imp));
    }

    // 0x83430E60
    rw::math::vpu::Vector3 GetAngImp() const
    {
        return rw::math::vpu::Vector3(RWP_SLOT(m_Ang_Imp));
    }

    rw::math::vpu::Vector3 GetRadiusA() const;

    rw::math::vpu::Vector3 GetRadiusB() const;

    rw::math::vpu::Vector3 GetPosMax() const;

    rw::math::vpu::Vector3 GetPosOffset() const;

    rw::math::vpu::Vector3 GetAngMax() const;

    rw::math::vpu::Vector3 GetAngOffset() const;

    unsigned int GetIdA() const;

    unsigned int GetIdB() const;

    // 0x83430E70
    unsigned int GetFlag() const
    {
        return m_nb;
    }

    rw::math::vpu::Matrix33 GetLinCT() const;

    rw::math::vpu::Matrix33 GetAngCT() const;

    /**
      \return The matrix with the rows m_L_ri, m_L_up and m_L_at.
    */
    // 0x83430E78
    rw::math::vpu::Matrix33 GetMatC() const
    {
        rw::math::vpu::Matrix33 result;
        result.xAxis.mV = RWP_SLOT(m_L_ri);
        result.yAxis.mV = RWP_SLOT(m_L_up);
        result.zAxis.mV = RWP_SLOT(m_L_at);
        return result;
    }

    // 0x83430EA8
    float GetImA() const
    {
        return m_ima;
    }

    // 0x83430EB0
    float GetImB() const
    {
        return m_imb;
    }

    /**
      \return The matrix with the rows m_IRAL_ri, m_IRAL_up and m_IRAL_at.
    */
    // 0x83430EB8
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
    // 0x83430EE8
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
    // 0x83430F18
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
    // 0x83430F48
    rw::math::vpu::Matrix33 GetMatIBT() const
    {
        return rw::math::vpu::Matrix33(rw::math::vpu::Vector3(m_IBT_ri_X, m_IBT_ri_Y, m_IBT_ri_Z),
                                       rw::math::vpu::Vector3(m_IBT_up_X, m_IBT_up_Y, m_IBT_up_Z),
                                       rw::math::vpu::Vector3(m_IBT_at_X, m_IBT_at_Y, m_IBT_at_Z));
    }

    void Build(const Drive &drv, const float t_step);
};

} // namespace physics
} // namespace rw

#endif // SOURCE_PHYSICS_CORE_SOLVER_HOST_XBOX2_PRIVATE_DRIVEJACOBIAN_HPP
