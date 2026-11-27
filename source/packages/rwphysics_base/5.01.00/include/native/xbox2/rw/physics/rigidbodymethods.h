// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The rigid body of the simulation (rw::physics::RigidBody), Xbox 360 version: state packed in
/// VMX vector slots, with inline accessors and the impulse, force and displacement inputs.
///
/// Each fpu Vector3 member is followed by a 32-bit member, so the pair fills one aligned 16-byte
/// vector slot (m_com and m_Id, m_dsp and m_right, ...). The vector members are read and written
/// as whole slots; writes go through rwp_Select_X1Y1Z1W0 so that the word member is kept. The
/// #line directives give the asserts the line numbers the binary passes (their places in the
/// original header).

#ifndef RW_PHYSICS_RIGIDBODYMETHODS_H
#define RW_PHYSICS_RIGIDBODYMETHODS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/debug/debug.h"
#include "rw/core/resource/resourcetarget.h"
#include "rw/math/fpu/constants.h"
#include "rw/math/fpu/vector3_operation.h"
#include "rw/math/vpu/detail/matrix44affine_type_inline.h"
#include "rw/math/vpu/detail/quaternion_operation_inline.h"
#include "rw/math/vpu/detail/quatpos_type_inline.h"
#include "rw/math/vpu/detail/vector3_operation_inline.h"
#include "rw/math/vpu/matrix33.h"
#include "rw/math/vpu/matrix44affine.h"
#include "rw/math/vpu/quaternion.h"
#include "rw/math/vpu/quatpos.h"
#include "rw/physics/driveframes.h"     // rwp_Swizzle_Z0X0Y0W0, rwp_Swizzle_Y0Z0X0W0
#include "rw/physics/inertia.h"
#include "rw/physics/simulation.h"

/// The permute controls (vperm) taking (a.z, b.z, b.x, a.w) and (a.y, b.y, b.z, a.w), the third and
/// second rows of the world inverse inertia from m_Ifull (a) and m_Isplt (b), are defined in
/// xenonconstants.h with every other rwp_ constant (fin6).
#include "rw/physics/xenonconstants.h"     // rwp_Swizzle_Z0Z1X1W0
                                            // rwp_Swizzle_Y0Y1Z1W0

/// The 16-byte vector slot of a vector member and the word member that follows it.
#define RWP_SLOT(member) (*(__vector4 *)&(member))

/// An rwp_ select or permute constant as a vector.
#define RWP_VECTOR_CONSTANT(constant) (*(const __vector4 *)(constant))

/// Alignment of a rigid body (its vector slots).
#define RWPRIGIDBODYALIGNMENT 16

namespace rw {
namespace physics {

class Inertia;

/**
A rigid body of the simulation: orientation (quaternion and the body axes m_ri, m_up, m_at),
centre of mass, linear and angular displacement per time step, the force and torque displacement
accumulators, and the world-space inverse inertia derived from the body's Inertia. Bodies are kept
in doubly linked lists (m_right, m_left) by state (free, static, frozen, active).
*/
class RigidBody
{
    rw::math::vpu::Quaternion m_qt;
    rw::math::fpu::Vector3Template<float> m_com;
    unsigned int m_Id;
    rw::math::fpu::Vector3Template<float> m_dsp;
    int m_right;
    rw::math::fpu::Vector3Template<float> m_omega;
    int m_left;
    rw::math::fpu::Vector3Template<float> m_ri;
    Simulation *m_stasis;
    rw::math::fpu::Vector3Template<float> m_up;
    Inertia *m_inertia;
    rw::math::fpu::Vector3Template<float> m_at;
    unsigned int m_tag;
    rw::math::fpu::Vector3Template<float> m_Ifull;
    float m_invm;
    rw::math::fpu::Vector3Template<float> m_Isplt;
    BodyState m_state;
    rw::math::fpu::Vector3Template<float> m_force;
    float m_kine;
    rw::math::fpu::Vector3Template<float> m_torque;
    unsigned int m_cool;

    // The contact code reads the packed state directly and the simulation calls the private
    // members (the binary's ContactGenerator::AddIntersectionToSimulation, Contact methods and
    // Simulation::SetWorkspace do).
    friend class Contact;
    friend class ContactGenerator;
    friend class Simulation;

public:
    RigidBody();

    ~RigidBody();

    /**
      \brief Gets the resource descriptor of a rigid body.
    */
    // 0x83434B68
    static rw::ResourceDescriptor GetResourceDescriptor()
    {
        return rw::ResourceDescriptor(sizeof(RigidBody), RWPRIGIDBODYALIGNMENT);
    }

    /**
      \brief Gets a rigid body from its link value (on this platform the link is the address).
      \param off  The link value.
    */
    // 0x82D07618
    static RigidBody *AddressFromOffset(Simulation *, const int off)
    {
        return reinterpret_cast<RigidBody *>(off);
    }

    /**
      \brief Gets the link value of this body (its address).
    */
    // 0x834309D8
    int OffsetFromAddress() const
    {
        return reinterpret_cast<int>(this);
    }

    /**
      \brief Recomputes the world-space inverse inertia and the inverse mass from the inertia and
      the body axes.

      The world inverse inertia R diag(invt) R^T (R's columns being m_ri, m_up and m_at) is
      symmetric: its first row is kept in m_Ifull (Ixx, Ixy, Ixz) and the other distinct elements
      in m_Isplt (Izz, Iyy, Iyz).
    */
    // 0x82A63018
    __forceinline void InertiaUpdate()
    {
        const rw::math::vpu::Vector3 inverseInertia = m_inertia->GetInverseInertia();
        const __vector4 right = rw::math::vpu::Vector3(m_ri).mV;
        const __vector4 up = rw::math::vpu::Vector3(m_up).mV;
        const __vector4 at = rw::math::vpu::Vector3(m_at).mV;

        // Each axis scaled by its principal inverse inertia.
        const __vector4 rightScaled = __vmulfp(right, __vspltw(inverseInertia.mV, 0));
        const __vector4 upScaled = __vmulfp(up, __vspltw(inverseInertia.mV, 1));
        const __vector4 atScaled = __vmulfp(at, __vspltw(inverseInertia.mV, 2));

        const __vector4 row0 = __vmaddfp(atScaled, rw::math::vpu::VecFloat(m_at.x).mV,
                                         __vmaddfp(rightScaled, rw::math::vpu::VecFloat(m_ri.x).mV,
                                                   __vmulfp(upScaled, rw::math::vpu::VecFloat(m_up.x).mV)));
        m_Ifull = rw::math::fpu::Vector3(rw::math::vpu::Vector3(row0));

        // Izz, Iyy and Iyz. The term orders give the binary's multiply-add grouping for Iyy and Iyz;
        // for Izz the compiler fuses up + (at + ri) where the binary has ri + (at + up) (no order
        // of this form reproduces all three).
        m_Isplt = rw::math::fpu::Vector3(
            m_up.z * upScaled.z + m_ri.z * rightScaled.z + m_at.z * atScaled.z,
            m_ri.y * rightScaled.y + m_at.y * atScaled.y + m_up.y * upScaled.y,
            m_up.y * upScaled.z + m_ri.y * rightScaled.z + m_at.y * atScaled.z);
        m_invm = m_inertia->GetInverseMass();
    }

    // 0x82D07628
    float GetInverseMass() const
    {
        return m_invm;
    }

    /**
      \brief Gets the world-space inverse inertia as a matrix (rows built from m_Ifull and
      m_Isplt).
    */
    // 0x82D07638
    rw::math::vpu::Matrix33 GetWorldSpaceInverseInertia() const
    {
        const __vector4 &firstRow = RWP_SLOT(m_Ifull);
        const __vector4 &otherElements = RWP_SLOT(m_Isplt);

        rw::math::vpu::Matrix33 inverseInertia;
        inverseInertia.xAxis.mV = firstRow;
        inverseInertia.yAxis.mV = __vperm(firstRow, otherElements, RWP_VECTOR_CONSTANT(rwp_Swizzle_Y0Y1Z1W0));
        inverseInertia.zAxis.mV = __vperm(firstRow, otherElements, RWP_VECTOR_CONSTANT(rwp_Swizzle_Z0Z1X1W0));
        return inverseInertia;
    }

    /**
      \brief Gets the position of the centre of mass.
    */
    // 0x82A5F9E8
    rw::math::vpu::Vector3 GetPosition() const
    {
        return rw::math::vpu::Vector3(RWP_SLOT(m_com));
    }

    /**
      \brief Gets the linear displacement over one time step.
    */
    // 0x82B239D8
    rw::math::vpu::Vector3 GetDisplacement() const
    {
        return rw::math::vpu::Vector3(RWP_SLOT(m_dsp));
    }

    /**
      \brief Gets the linear velocity (the displacement times the simulation frequency).
    */
    // 0x82B239F0
    rw::math::vpu::Vector3 GetVelocity() const
    {
        return rw::math::vpu::Vector3(RWP_SLOT(m_dsp)) * rw::math::vpu::VecFloat(m_stasis->GetFrequency());
    }

    /**
      \brief Gets the angular displacement over one time step.
    */
    // 0x82B23A28
    rw::math::vpu::Vector3 GetAngularDisplacement() const
    {
        return rw::math::vpu::Vector3(RWP_SLOT(m_omega));
    }

    /**
      \brief Gets the angular velocity (the angular displacement times the simulation frequency).
    */
    // 0x82B23A40
    rw::math::vpu::Vector3 GetAngularVelocity() const
    {
        return rw::math::vpu::Vector3(RWP_SLOT(m_omega)) * rw::math::vpu::VecFloat(m_stasis->GetFrequency());
    }

    // 0x82D076A0
    rw::math::vpu::Quaternion GetQuaternion() const
    {
        return m_qt;
    }

    /**
      \brief Gets the orientation as a matrix whose rows are the body axes.
    */
    // 0x82D076B0
    rw::math::vpu::Matrix33 GetOrientation() const
    {
        // The three axis slots are consecutive, laid out as a Matrix33.
        return *reinterpret_cast<const rw::math::vpu::Matrix33 *>(&m_ri);
    }

    // 0x82D076E8
    rw::math::vpu::QuatPos GetQuatPos() const
    {
        return rw::math::vpu::QuatPos(m_qt, rw::math::vpu::Vector3(RWP_SLOT(m_com)));
    }

    /**
      \brief Gets the transform: the body axes as rows and the centre of mass as the position.
    */
    // 0x82A5FA00
    rw::math::vpu::Matrix44Affine GetTransform() const
    {
        return rw::math::vpu::Matrix44Affine(reinterpret_cast<const rw::math::vpu::Vector3 &>(m_ri),
                                             reinterpret_cast<const rw::math::vpu::Vector3 &>(m_up),
                                             reinterpret_cast<const rw::math::vpu::Vector3 &>(m_at),
                                             GetPosition());
    }

    /**
      \brief Gets the displacement over one time step of a point of the body.
      \param p  The point, relative to the centre of mass, in world space.
      \return   The linear displacement plus the angular displacement cross p.
    */
    // 0x82D70418
    rw::math::vpu::Vector3 GetLocalDisplacement(const rw::math::vpu::Vector3 &p) const
    {
        const __vector4 swizzleZXY = RWP_VECTOR_CONSTANT(rwp_Swizzle_Z0X0Y0W0);
        const __vector4 swizzleYZX = RWP_VECTOR_CONSTANT(rwp_Swizzle_Y0Z0X0W0);
        const __vector4 &omega = RWP_SLOT(m_omega);

        // m_dsp + omega x p, as omega.yzx * p.zxy - (omega.zxy * p.yzx - m_dsp).
        const __vector4 partial = __vnmsubfp(__vperm(p.mV, p.mV, swizzleYZX), __vperm(omega, omega, swizzleZXY), RWP_SLOT(m_dsp));
        return rw::math::vpu::Vector3(__vmaddfp(__vperm(p.mV, p.mV, swizzleZXY), __vperm(omega, omega, swizzleYZX), partial));
    }

    rw::math::vpu::Vector3 GetLocalVelocity(const rw::math::vpu::Vector3 &) const;

    /**
      \brief Gets the linear displacement accumulated from the forces and impulses of this step.
    */
    // 0x82D07708
    rw::math::vpu::Vector3 GetForceDisplacement() const
    {
        return rw::math::vpu::Vector3(RWP_SLOT(m_force));
    }

    /**
      \brief Gets the angular displacement accumulated from the torques and impulses of this step.
    */
    // 0x82D07720
    rw::math::vpu::Vector3 GetTorqueDisplacement() const
    {
        return rw::math::vpu::Vector3(RWP_SLOT(m_torque));
    }

    /**
      \brief Gets the accumulated displacement of a point of the body.
      \param p  The point, relative to the centre of mass, in world space.
      \return   The force displacement plus the torque displacement cross p.
    */
    // 0x82D70478
    rw::math::vpu::Vector3 GetLocalForceDisplacement(const rw::math::vpu::Vector3 &p) const
    {
        const __vector4 swizzleZXY = RWP_VECTOR_CONSTANT(rwp_Swizzle_Z0X0Y0W0);
        const __vector4 swizzleYZX = RWP_VECTOR_CONSTANT(rwp_Swizzle_Y0Z0X0W0);
        const __vector4 &torque = RWP_SLOT(m_torque);

        // m_force + torque x p, as above.
        const __vector4 partial = __vnmsubfp(__vperm(p.mV, p.mV, swizzleYZX), __vperm(torque, torque, swizzleZXY), RWP_SLOT(m_force));
        return rw::math::vpu::Vector3(__vmaddfp(__vperm(p.mV, p.mV, swizzleZXY), __vperm(torque, torque, swizzleYZX), partial));
    }

    // 0x82D07738
    Inertia *GetInertia() const
    {
        return m_inertia;
    }

    // 0x82D07748
    float GetKineticEnergy() const
    {
        return m_kine;
    }

    // 0x82D07758
    unsigned int GetCoolDown() const
    {
        return m_cool;
    }

    // 0x82D07768
    unsigned int GetTag() const
    {
        return m_tag;
    }

    // 0x82AC9558
    BodyState GetState() const
    {
        return m_state;
    }

    /**
      \brief Sets the position of the centre of mass.
    */
    // 0x82A5FA50
    void SetPosition(const rw::math::vpu::Vector3 &p)
    {
        RWP_SLOT(m_com) = __vsel(RWP_SLOT(m_com), p.mV, RWP_VECTOR_CONSTANT(rwp_Select_X1Y1Z1W0));
    }

    /**
      \brief Sets the linear displacement over one time step.
    */
    // 0x82AC9568
    void SetDisplacement(const rw::math::vpu::Vector3 &d)
    {
        RWP_SLOT(m_dsp) = __vsel(RWP_SLOT(m_dsp), d.mV, RWP_VECTOR_CONSTANT(rwp_Select_X1Y1Z1W0));
    }

    /**
      \brief Sets the linear velocity (stored as the displacement over one time step).
    */
    // 0x82AC9598
    void SetVelocity(const rw::math::vpu::Vector3 &v)
    {
        const rw::math::vpu::Vector3 displacement = v * rw::math::vpu::VecFloat(m_stasis->GetTimeStep());
        RWP_SLOT(m_dsp) = __vsel(RWP_SLOT(m_dsp), displacement.mV, RWP_VECTOR_CONSTANT(rwp_Select_X1Y1Z1W0));
    }

    /**
      \brief Sets the angular displacement over one time step.
    */
    // 0x82AC95E8
    void SetAngularDisplacement(const rw::math::vpu::Vector3 &v)
    {
        RWP_SLOT(m_omega) = __vsel(RWP_SLOT(m_omega), v.mV, RWP_VECTOR_CONSTANT(rwp_Select_X1Y1Z1W0));
    }

    /**
      \brief Sets the angular velocity (stored as the angular displacement over one time step).
    */
    // 0x82AC9618
    void SetAngularVelocity(const rw::math::vpu::Vector3 &v)
    {
        const rw::math::vpu::Vector3 displacement = v * rw::math::vpu::VecFloat(m_stasis->GetTimeStep());
        RWP_SLOT(m_omega) = __vsel(RWP_SLOT(m_omega), displacement.mV, RWP_VECTOR_CONSTANT(rwp_Select_X1Y1Z1W0));
    }

    void SetTransform(const rw::math::vpu::QuatPos &);

    /**
      \brief Sets the transform: the body axes and the centre of mass from the matrix rows, the
      quaternion from its rotation, and the world inverse inertia when the body has an inertia.
    */
    // 0x82A63270
    __forceinline void SetTransform(const rw::math::vpu::Matrix44Affine &m)
    {
        RWP_SLOT(m_ri) = __vsel(RWP_SLOT(m_ri), m.xAxis.mV, RWP_VECTOR_CONSTANT(rwp_Select_X1Y1Z1W0));
        RWP_SLOT(m_up) = __vsel(RWP_SLOT(m_up), m.yAxis.mV, RWP_VECTOR_CONSTANT(rwp_Select_X1Y1Z1W0));
        RWP_SLOT(m_at) = __vsel(RWP_SLOT(m_at), m.zAxis.mV, RWP_VECTOR_CONSTANT(rwp_Select_X1Y1Z1W0));
        RWP_SLOT(m_com) = __vsel(RWP_SLOT(m_com), m.wAxis.mV, RWP_VECTOR_CONSTANT(rwp_Select_X1Y1Z1W0));
        m_qt = rw::math::vpu::QuaternionFromMatrix44Affine(m, rw::math::vpu::VecFloat(rw::math::fpu::ZERO_FLOAT));

        if (m_inertia != NULL)
        {
            InertiaUpdate();
        }
    }

    void SetInertia(Inertia *);

    // 0x82AC9668
    void SetCoolDown(const unsigned int cd)
    {
        m_cool = cd;
    }

    // 0x83440868
    void SetTag(const unsigned int tag)
    {
        m_tag = tag;
    }

    /**
      \brief Switches spying of the body on or off (the SPY_BODY flag of the state).
      \param on_off  Non-zero to spy the body.
    */
    // 0x82D07778
    void SetSpy(const unsigned int on_off)
    {
        if (on_off != 0)
        {
            m_state = static_cast<BodyState>(m_state | SPY_BODY);
        }
        else
        {
            m_state = static_cast<BodyState>(m_state & STATE_FILTER);
        }
    }

    /**
      \brief Starts a new step's accumulators: the force displacement is the gravity displacement,
      the torque displacement zero.
    */
    // 0x82D704D8
    __forceinline void ResetForces()
    {
        RWP_SLOT(m_force) = __vsel(RWP_SLOT(m_force), m_stasis->GetDisplacementThroughGravity().mV, RWP_VECTOR_CONSTANT(rwp_Select_X1Y1Z1W0));
        RWP_SLOT(m_torque) = __vsel(RWP_SLOT(m_torque), __vspltisb(0), RWP_VECTOR_CONSTANT(rwp_Select_X1Y1Z1W0));
    }

    void AddDisplacement(const rw::math::vpu::Vector3 &, const InputSpace);

    /**
      \brief Adds a linear impulse: its displacement over one time step goes to the force
      displacement.
      \param li   The impulse.
      \param spc  The space li is given in (body space: along the body axes).
    */
    // 0x82D2A108
    __forceinline void AddImpulse(const rw::math::vpu::Vector3 &li, const InputSpace spc)
    {
#line 1114
        rwASSERTM((m_state & STATE_FILTER) == ACTIVE_BODY, ("Linear impulse can't be querried on non active rigid body"));
        const float scale = m_stasis->GetTimeStep();

        if (spc == WORLD_SPACE)
        {
            m_force += rw::math::fpu::Vector3(li * rw::math::vpu::VecFloat(scale));
        }
        else
        {
            const rw::math::fpu::Vector3 local(li);
            m_force += (m_ri * local.x + m_up * local.y + m_at * local.z) * scale;
        }

        m_cool = 0;
    }

    /**
      \brief Adds a force: applied over one time step, as the impulse force * time step * inverse
      mass.
      \param lf   The force.
      \param spc  The space lf is given in.
    */
    // 0x82D2A348
    void AddForce(const rw::math::vpu::Vector3 &lf, const InputSpace spc)
    {
#line 1153
        rwASSERTM((m_state & STATE_FILTER) == ACTIVE_BODY, ("Force can't be querried on non active rigid body"));
        AddImpulse(lf * rw::math::vpu::VecFloat(m_stasis->GetTimeStep() * m_invm), spc);
    }

    /**
      \brief Adds an angular displacement to the torque displacement.
      \param ad   The angular displacement.
      \param spc  The space ad is given in.
    */
    // 0x82D801E0
    void AddAngularDisplacement(const rw::math::vpu::Vector3 &ad, const InputSpace spc)
    {
#line 1185
        rwASSERTM((m_state & STATE_FILTER) == ACTIVE_BODY, ("Angular displacement can't be querried on non active rigid body"));

        if (spc == WORLD_SPACE)
        {
            m_torque += rw::math::fpu::Vector3(ad);
        }
        else
        {
            const rw::math::fpu::Vector3 local(ad);
            m_torque += m_ri * local.x + m_up * local.y + m_at * local.z;
        }

        m_cool = 0;
    }

    /**
      \brief Adds an angular impulse to the torque displacement.
      \param ai   The angular impulse.
      \param spc  The space ai is given in: in world space it goes through the world inverse
                  inertia, in body space through the principal inverse inertia before being turned
                  into world space.
    */
    // 0x82D74730
    void AddAngularImpulse(const rw::math::vpu::Vector3 &ai, const InputSpace spc)
    {
#line 1225
        rwASSERTM((m_state & STATE_FILTER) == ACTIVE_BODY, ("Angular impulse can't be querried on non active rigid body"));
        const float dt = m_stasis->GetTimeStep();

        if (spc == WORLD_SPACE)
        {
            // Row by row through the world inverse inertia, (Ixx Ixy Ixz), (Ixy Iyy Iyz) and
            // (Ixz Iyz Izz). The time step scales the accumulated torque displacement too. ai is
            // read again for each row (it may alias m_torque), and the terms are in the order that
            // gives the binary's multiply-add grouping.
            m_torque.x = (m_Ifull.x * rw::math::fpu::Vector3(ai).x + m_Ifull.z * rw::math::fpu::Vector3(ai).z + m_Ifull.y * rw::math::fpu::Vector3(ai).y + m_torque.x) * dt;
            m_torque.y = (m_Isplt.y * rw::math::fpu::Vector3(ai).y + m_Ifull.y * rw::math::fpu::Vector3(ai).x + m_Isplt.z * rw::math::fpu::Vector3(ai).z + m_torque.y) * dt;
            m_cool = 0;
            m_torque.z = (m_Ifull.z * rw::math::fpu::Vector3(ai).x + m_Isplt.z * rw::math::fpu::Vector3(ai).y + m_Isplt.x * rw::math::fpu::Vector3(ai).z + m_torque.z) * dt;
        }
        else
        {
            const __vector4 angular = (ai * m_inertia->GetInverseInertia() * dt).mV;
            m_torque += m_ri * angular.x + m_up * angular.y + m_at * angular.z;
            m_cool = 0;
        }
    }

    void AddTorque(const rw::math::vpu::Vector3 &, const InputSpace);

    void AddLocalDisplacement(const rw::math::vpu::Vector3 &, const InputSpace, const rw::math::vpu::Vector3 &, const InputSpace);

    /**
      \brief Adds an impulse applied at a point of the body: the impulse to the force
      displacement, its moment through the world inverse inertia to the torque displacement.
      \param li    The impulse.
      \param dspc  The space li is given in.
      \param pos   The point, relative to the centre of mass.
      \param pspc  The space pos is given in.
    */
    // 0x82D803E8
    __forceinline void AddLocalImpulse(const rw::math::vpu::Vector3 &li, const InputSpace dspc, const rw::math::vpu::Vector3 &pos, const InputSpace pspc)
    {
#line 1360
        rwASSERTM((m_state & STATE_FILTER) == ACTIVE_BODY, ("Local impulse can't be querried on non active rigid body"));

        rw::math::vpu::Vector3 impulse = li;
        if (dspc != WORLD_SPACE)
        {
            const rw::math::fpu::Vector3 local(li);
            impulse = rw::math::vpu::Vector3(m_ri * local.x + m_up * local.y + m_at * local.z);
        }

        rw::math::vpu::Vector3 position = pos;
        if (pspc != WORLD_SPACE)
        {
            const rw::math::fpu::Vector3 local(pos);
            position = rw::math::vpu::Vector3(m_ri * local.x + m_up * local.y + m_at * local.z);
        }

        const float scale = m_stasis->GetTimeStep();
        m_force += rw::math::fpu::Vector3(impulse * rw::math::vpu::VecFloat(scale));

        // The angular impulse (pos x impulse) over the time step, through the world inverse inertia
        // (terms in the order that gives the binary's multiply-add grouping).
        const __vector4 angular = (rw::math::vpu::Cross(position, impulse) * rw::math::vpu::VecFloat(scale)).mV;
        m_cool = 0;
        m_torque.x += m_Ifull.x * angular.x + m_Ifull.z * angular.z + m_Ifull.y * angular.y;
        m_torque.y += m_Ifull.y * angular.x + m_Isplt.y * angular.y + m_Isplt.z * angular.z;
        m_torque.z += m_Ifull.z * angular.x + m_Isplt.z * angular.y + m_Isplt.x * angular.z;
    }

    /**
      \brief Adds a force applied at a point of the body, over one time step (as the impulse
      force * time step * inverse mass).
      \param lf    The force.
      \param dspc  The space lf is given in.
      \param pos   The point, relative to the centre of mass.
      \param pspc  The space pos is given in.
    */
    // 0x82D807F0
    void AddLocalForce(const rw::math::vpu::Vector3 &lf, const InputSpace dspc, const rw::math::vpu::Vector3 &pos, const InputSpace pspc)
    {
#line 1419
        rwASSERTM((m_state & STATE_FILTER) == ACTIVE_BODY, ("Local force can't be querried on non active rigid body"));
        AddLocalImpulse(lf * rw::math::vpu::VecFloat(m_stasis->GetTimeStep() * m_invm), dspc, pos, pspc);
    }

    // 0x82AC9678
    Simulation *GetSimulation() const
    {
        return m_stasis;
    }

    // 0x834309E0
    RigidBody *GetRight() const
    {
        return reinterpret_cast<RigidBody *>(m_right);
    }

    // 0x834309E8
    RigidBody *GetLeft() const
    {
        return reinterpret_cast<RigidBody *>(m_left);
    }

    // 0x82D077A8
    unsigned int GetReactionForcesId() const
    {
        return m_Id;
    }

private:
    // 0x834309F0
    void SetSimulation(Simulation *stasis)
    {
#line 1560
        rwASSERTM(stasis, ("Corrupted parent simulation in rigid body data"));
        m_stasis = stasis;
    }

    // 0x83430A90
    __forceinline void SetRight(RigidBody *ri)
    {
#line 1589
        rwASSERTM(ri, ("Corrupted right link submitted to the rigid body chaining process"));
        m_right = reinterpret_cast<int>(ri);
    }

    // 0x83430B30
    __forceinline void SetLeft(RigidBody *le)
    {
#line 1618
        rwASSERTM(le, ("Corrupted left link submitted to the rigid body chaining process"));
        m_left = reinterpret_cast<int>(le);
    }

    /**
      \brief Moves the body from its list to the list of src, linking it in just before src.
      \param src  The anchor of the destination list.
    */
    // 0x83430BD0
    __forceinline void Move(RigidBody *src)
    {
#line 1647
        rwASSERTM(src, ("Corrupted rigid body anchor submitted to the list migration process"));

        // Unlink from the current list.
        GetRight()->m_left = m_left;
        GetLeft()->m_right = m_right;

        // Link in between src's left neighbour and src. One chained assignment, as in the binary:
        // src->m_left takes the value read back from the neighbour's m_right (a clrlwi).
        m_right = reinterpret_cast<int>(src);
        m_left = src->m_left;
        src->m_left = src->GetLeft()->m_right = OffsetFromAddress();
    }

    /**
      \brief Makes the body static at the given transform: no inertia, no displacement.
    */
    // 0x83437B10
    __forceinline void SetStatic(const rw::math::vpu::Matrix44Affine &m)
    {
        m_state = STATIC_BODY;
        m_inertia = NULL;
        SetTransform(m);

        const __vector4 zero = __vspltisb(0);
        RWP_SLOT(m_dsp) = __vsel(RWP_SLOT(m_dsp), zero, RWP_VECTOR_CONSTANT(rwp_Select_X1Y1Z1W0));
        RWP_SLOT(m_omega) = __vsel(RWP_SLOT(m_omega), zero, RWP_VECTOR_CONSTANT(rwp_Select_X1Y1Z1W0));

        // The accumulators are cleared from the displacement slots, so their word members take
        // m_right and m_left; m_kine is reset just after, m_cool keeps m_left (as in the binary).
        RWP_SLOT(m_force) = __vsel(RWP_SLOT(m_dsp), zero, RWP_VECTOR_CONSTANT(rwp_Select_X1Y1Z1W0));
        m_kine = 0.0f;
        RWP_SLOT(m_torque) = __vsel(RWP_SLOT(m_omega), zero, RWP_VECTOR_CONSTANT(rwp_Select_X1Y1Z1W0));
    }

    /**
      \brief Makes the body dynamic at the given transform with the given inertia, at rest.
      \param m    The transform.
      \param ine  The inertia.
    */
    // 0x83437E20
    __forceinline void SetDynamic(const rw::math::vpu::Matrix44Affine &m, Inertia *ine)
    {
#line 1716
        rwASSERTM(ine, ("Corrupted Inertia in dynamic rigid body setup"));
        m_inertia = ine;
        SetTransform(m);

        const __vector4 zero = __vspltisb(0);
        RWP_SLOT(m_dsp) = __vsel(RWP_SLOT(m_dsp), zero, RWP_VECTOR_CONSTANT(rwp_Select_X1Y1Z1W0));
        RWP_SLOT(m_omega) = __vsel(RWP_SLOT(m_omega), zero, RWP_VECTOR_CONSTANT(rwp_Select_X1Y1Z1W0));
        m_kine = rw::math::fpu::MAX_FLOAT;
        ResetForces();
    }

    // 0x83430CA0
    void SetState(const BodyState state)
    {
        m_state = state;
    }

    // 0x83430CA8
    void SetReactionForcesId(const unsigned int id)
    {
        m_Id = id;
    }

    void DynamicUpdate();
};

} // namespace physics
} // namespace rw

#endif // RW_PHYSICS_RIGIDBODYMETHODS_H
