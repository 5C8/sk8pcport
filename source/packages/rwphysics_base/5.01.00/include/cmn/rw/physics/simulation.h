// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The rigid body simulation: the body, joint, drive and contact stacks, the solver parameters
/// and the solver pipelines (rw::physics::Simulation).
///
/// The #line directives give the asserts the line numbers the binary passes (their places in the
/// original header).

#ifndef RW_PHYSICS_SIMULATION_H
#define RW_PHYSICS_SIMULATION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "contactgenerator.h"
#include "rw/core/debug/debug.h"
#include "rw/core/resource/resourcetarget.h"
#include "rw/math/vpu/vector3.h"
#include "rw/math/vpu/matrix44affine.h"
#include "rw/math/vpu/detail/vector3_operation_inline.h"

namespace rw {
namespace physics {

class Contact;
class ContactSpy;
class Drive;
class DriveDynamics;
class DriveFrames;
class DriveSpy;
class Inertia;
class Joint;
class JointFrames;
class JointLimits;
class JointSpy;
class RigidBody;
class SimulationWorkspace;

} // namespace physics
} // namespace rw

/// The select mask (vsel) taking x, y and z from the second operand and w from the first is
/// defined in xenonconstants.h with every other rwp_ constant (fin6).
#include "rw/physics/xenonconstants.h"     // rwp_Select_X1Y1Z1W0

namespace rw {
namespace physics {

/// Sizes of the records on the contact jacobian stack (m_CJ_Stack): sizeof(Contact) and, when
/// contacts are spied, sizeof(ContactSpy). Contact and ContactSpy are defined in the native
/// contactmethods.h and contactspymethods.h, which include this header.
enum
{
    kContactSize = 256,
    kContactSpySize = 112
};

/**
The rigid body simulation. It owns the stacks of rigid bodies, joints and drives (each kept in free,
static, frozen and active lists through anchors), the jacobian and reaction force stacks the solver
pipelines work on, and the solver parameters: gravity, time step, cool down, freezing energy and
iteration count.
*/
class Simulation
{
    RigidBody *m_RB_Stack;
    Joint *m_JT_Stack;
    Drive *m_DR_Stack;
    void *m_RF_Stack;
    void *m_CJ_Stack;
    void *m_JJ_Stack;
    void *m_DJ_Stack;
    RigidBody *m_FreeRB_Anchor;
    RigidBody *m_StaticRB_Anchor;
    RigidBody *m_FrozenRB_Anchor;
    RigidBody *m_ActiveRB_Anchor;
    Joint *m_FreeJT_Anchor;
    Joint *m_ActiveJT_Anchor;
    Drive *m_FreeDR_Anchor;
    Drive *m_ActiveDR_Anchor;
    unsigned int m_FreeRB_Count;
    unsigned int m_StaticRB_Count;
    unsigned int m_FrozenRB_Count;
    unsigned int m_ActiveRB_Count;
    unsigned int m_FreeJT_Count;
    unsigned int m_ActiveJT_Count;
    unsigned int m_FreeDR_Count;
    unsigned int m_ActiveDR_Count;
    unsigned int m_JT_Stride;
    unsigned int m_DR_Stride;
    unsigned int m_CT_Count;
    unsigned int m_CS_Count;
    unsigned int m_JT_Count;
    unsigned int m_JS_Count;
    unsigned int m_DR_Count;
    unsigned int m_DS_Count;
    unsigned int m_CT_Max;
    unsigned int m_JT_Max;
    unsigned int m_DR_Max;
    unsigned int m_RF_Max;
    rw::math::vpu::Vector3 m_Gravity;
    rw::math::vpu::Vector3 m_Gdsp;
    float m_TimeStep;
    float m_Frequency;
    float m_Padding;
    unsigned int m_CoolDown;
    float m_MinEnergy;
    float m_Precision;
    unsigned int m_MaxIteration;
    SpyingFlag m_SpyFlag;

public:
    // 0x83430920
    Simulation()
    {
    }

    ~Simulation();

    static rw::ResourceDescriptor GetResourceDescriptor(const unsigned int max_bodies, const unsigned int max_joints, const unsigned int max_drives);

    static Simulation *Initialize(const rw::Resource &resource, const unsigned int max_bodies, const unsigned int max_joints, const unsigned int max_drives);

    unsigned int SetWorkspace(const SimulationWorkspace *data, const unsigned int max_joints, const unsigned int max_drives, const unsigned int max_contacts);

    /**
      \brief Empties the contact stack (contacts and contact spies).
    */
    // 0x82D07110
    void ResetContactStack()
    {
        m_CT_Count = 0;
        m_CS_Count = 0;
    }

    /**
      \brief Sets the default solver parameters: gravity (0, -600, 0), 60 Hz time step, cool down 30,
      freezing energy 0.025, 50 iterations, no spying.
    */
    // 0x83430928
    void ResetParameters()
    {
        m_Gravity = rw::math::vpu::Vector3(0.0f, -600.0f, 0.0f);
        m_CoolDown = 30;
        m_Frequency = 60.0f;
        m_MaxIteration = 50;
        m_MinEnergy = 0.025f;
        m_TimeStep = 1.0f / m_Frequency;
        // The time step squared, taken from the frequency (1 / 3600; m_TimeStep * m_TimeStep would
        // round differently).
        m_Gdsp = m_Gravity * rw::math::vpu::VecFloat(1.0f / (m_Frequency * m_Frequency));
        m_SpyFlag = SPY_NOTHING;
    }

    /**
      \brief Releases the simulation. It does not free the memory the simulation was initialized
      with, so there is nothing to do.
      \return 1 (success).
    */
    // 0x83440858
    unsigned int Release()
    {
        return 1;
    }

    unsigned int SimulationUpdate();

    rw::math::vpu::Vector3 GetGravity() const;

    /**
      \brief Gets the displacement gravity causes in one time step (gravity * time step squared).
    */
    // 0x82D70400
    rw::math::vpu::Vector3 GetDisplacementThroughGravity() const
    {
        return m_Gdsp;
    }

    // 0x82AC9548
    float GetTimeStep() const
    {
        return m_TimeStep;
    }

    // 0x82B239C8
    float GetFrequency() const
    {
        return m_Frequency;
    }

    float GetPadding() const;

    // 0x834309C8
    unsigned int GetCoolDown() const
    {
        return m_CoolDown;
    }

    // 0x834309D0
    float GetFreezingEnergy() const
    {
        return m_MinEnergy;
    }

    unsigned int GetMaxIteration() const;

    // 0x82D07128
    SpyingFlag GetSpyingMode() const
    {
        return m_SpyFlag;
    }

    /**
      \brief Sets the gravity and updates the displacement it causes in one time step.
      \param grav  The gravity acceleration.
    */
    // 0x82D07138
    void SetGravity(const rw::math::vpu::Vector3 &grav)
    {
        m_Gravity = grav;
        m_Gdsp = m_Gravity * rw::math::vpu::VecFloat(m_TimeStep * m_TimeStep);
    }

    /**
      \brief Sets the time step, the frequency (its inverse) and the displacement gravity causes in
      one time step.
      \param t  The time step, greater than 0.
    */
    // 0x82D07180
    void SetTimeStep(const float t)
    {
#line 1120
        rwASSERTM(t > 0.0f, ("Invalid time step in simulation"));
        m_TimeStep = t;
        m_Frequency = 1.0f / t;
        m_Gdsp = m_Gravity * rw::math::vpu::VecFloat(t * t);
    }

    void SetPadding(const float);

    void SetCoolDown(const unsigned int);

    /**
      \brief Sets the kinetic energy below which a body starts cooling down to be frozen.
      \param eng  The energy threshold, greater than 0.
    */
    // 0x82D07298
    void SetFreezingEnergy(const float eng)
    {
#line 1204
        rwASSERTM(eng > 0.0f, ("Invalid freezing energy threshold in simulation"));
        m_MinEnergy = eng;
    }

    /**
      \brief Sets the maximum number of solver iterations.
      \param iter  The iteration count, greater than 0.
    */
    // 0x82D07368
    void SetMaxIteration(const unsigned int iter)
    {
#line 1231
        rwASSERTM(iter > 0, ("Invalid number of iterations in simulation"));
        m_MaxIteration = iter;
    }

    // 0x82D07430
    void SetSpyingMode(const SpyingFlag flag)
    {
        m_SpyFlag = flag;
    }

    // 0x82D070F0
    Drive *GetActiveDriveAnchor() const
    {
        return m_ActiveDR_Anchor;
    }

    // 0x82D07100
    Joint *GetActiveJointAnchor() const
    {
        return m_ActiveJT_Anchor;
    }

    unsigned int GetMaxRigidBody() const;

    unsigned int GetMaxJoint() const;

    unsigned int GetMaxDrive() const;

    unsigned int GetMaxContact() const;

    unsigned int GetFreeBodyCount() const;

    // 0x82D07440
    unsigned int GetActiveBodyCount() const
    {
        return m_ActiveRB_Count;
    }

    unsigned int GetFrozenBodyCount() const;

    unsigned int GetStaticBodyCount() const;

    unsigned int GetFreeJointCount() const;

    // 0x82D07450
    unsigned int GetActiveJointCount() const
    {
        return m_ActiveJT_Count;
    }

    unsigned int GetFreeDriveCount() const;

    // 0x82D07460
    unsigned int GetActiveDriveCount() const
    {
        return m_ActiveDR_Count;
    }

    // 0x82D07470
    unsigned int GetContactCount() const
    {
        return m_CT_Count;
    }

    // 0x82D07480
    unsigned int GetContactSpyCount() const
    {
        return m_CS_Count;
    }

    unsigned int GetJointSpyCount() const;

    unsigned int GetDriveSpyCount() const;

    /**
      \brief Takes the next free contact from the contact stack.
      \return The contact, or NULL when the stack is full.
    */
    // 0x82D07490
    Contact *GetFreeContact()
    {
        if (m_CT_Count == m_CT_Max)
        {
            return NULL;
        }

        Contact *contact = reinterpret_cast<Contact *>(static_cast<char *>(m_CJ_Stack) + m_CT_Count * kContactSize);
        m_CT_Count++;
        return contact;
    }

    /**
      \brief Takes a run of consecutive free contacts from the contact stack.
      \param numContacts  Number of contacts wanted.
      \return             The first contact of the run, or NULL when the stack has not enough room.
    */
    // 0x82D074D8
    Contact *GetFreeContactBatch(const unsigned int numContacts)
    {
        if (m_CT_Count + numContacts > m_CT_Max)
        {
            return NULL;
        }

        Contact *contacts = reinterpret_cast<Contact *>(static_cast<char *>(m_CJ_Stack) + m_CT_Count * kContactSize);
        m_CT_Count += numContacts;
        return contacts;
    }

    /**
      \brief Gets a contact of the contact stack.
      \param id  Index of the contact, below the stack size.
    */
    // 0x82D07520
    Contact *GetContact(const unsigned int id) const
    {
#line 1752
        rwASSERT(id < m_CT_Max);
        return reinterpret_cast<Contact *>(static_cast<char *>(m_CJ_Stack) + id * kContactSize);
    }

    /**
      \brief Gets a contact spy record; when contacts are spied the contact stack holds these.
      \param id  Index of the record.
      \return    The record, or NULL when there are no contact spies.
    */
    // 0x82D075D8
    ContactSpy *GetContactSpy(const unsigned int id) const
    {
        if (m_CS_Count == 0)
        {
            return NULL;
        }

        return reinterpret_cast<ContactSpy *>(static_cast<char *>(m_CJ_Stack) + id * kContactSpySize);
    }

    JointSpy *GetJointSpy(const unsigned int) const;

    DriveSpy *GetDriveSpy(const unsigned int) const;

    // 0x82D07608
    const RigidBody *GetBodyArray() const
    {
        return m_RB_Stack;
    }

    // 0x83440860
    const RigidBody *GetActiveBodyAnchor() const
    {
        return m_ActiveRB_Anchor;
    }

    RigidBody *AddRigidBody(const rw::math::vpu::Matrix44Affine &m, Inertia *ine, const BodyState state);

    void RemoveRigidBody(RigidBody *body);

    void FreezeRigidBody(RigidBody *body);

    void ActivateRigidBody(RigidBody *body);

    Joint *AddJoint(RigidBody *pa, RigidBody *ch, JointFrames *sk, JointLimits *jl);

    void RemoveJoint(Joint *joint);

    Drive *AddDrive(RigidBody *pa, RigidBody *ch, DriveFrames *sk, DriveDynamics *dd);

    void RemoveDrive(Drive *drive);

    void *GetReactionForces() const;

    void BatchIntegrator();

    void SpyContactJacobians();

    void SpyJointJacobians();

    void SpyDriveJacobians();

    void ContactBatchBuild();

    void JointBatchBuild();

    void DriveBatchBuild();

    void Anubis_Pipeline();

    void Osiris_Pipeline();

    void Isis_Pipeline();

    void Horus_Pipeline();
};

} // namespace physics
} // namespace rw

#endif // RW_PHYSICS_SIMULATION_H
