// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Xbox 360 simulation: memory layout and initialization (reaction forces, rigid body, joint
/// and drive stacks with their list anchors), the workspace of the jacobian stacks, the update (batch
/// compilers, solver pipeline, integration, spies) and the adding, removing, freezing and activating
/// of rigid bodies, joints and drives.
///
/// RenderWare Physics 5.01 (no reference source covers the Xbox 360 solver). The #line directives
/// give the asserts and messages the line numbers the binary passes.

#include "rw/core/debug/debug.h"
#include "rw/math/fpu/constants.h"
#include "rw/math/vpu/matrix33.h"
#include "rw/physics/drivedynamics.h"
#include "rw/physics/driveframes.h"
#include "rw/physics/drivemethods.h"
#include "rw/physics/inertia.h"
#include "rw/physics/jointframes.h"
#include "rw/physics/jointlimits.h"
#include "rw/physics/jointmethods.h"
#include "rw/physics/rigidbodymethods.h"
#include "rw/physics/simulation.h"
#include "rw/physics/simulationworkspace.h"
#include "private_contactjacobian.hpp"
#include "private_drivejacobian.hpp"
#include "private_jointjacobian.hpp"
#include "private_reactionforces.hpp"

namespace rw {
namespace physics {

/// The number of rigid body list anchors (free, static, frozen and active) and of joint and drive
/// list anchors (free and active) at the start of their stacks.
enum
{
    kRigidBodyAnchors = 4,
    kJointAnchors = 2,
    kDriveAnchors = 2
};

/// The solver pipelines SimulationUpdate chooses from: a bit for each kind of constraint present.
enum
{
    kPipelineContacts = 1,
    kPipelineJoints = 2,
    kPipelineDrives = 4
};

/**
  \brief Gets the size and alignment of a simulation's memory: the Simulation, then the reaction
  forces of every body, the rigid bodies, joints and drives with their list anchors.
  \param max_bodies  The maximum number of rigid bodies.
  \param max_joints  The maximum number of joints.
  \param max_drives  The maximum number of drives.
*/
// 0x83436B50
rw::ResourceDescriptor Simulation::GetResourceDescriptor(const unsigned int max_bodies, const unsigned int max_joints, const unsigned int max_drives)
{
    rw::ResourceDescriptor RFResDesc = ReactionForces::GetResourceDescriptor();
    rw::ResourceDescriptor RBResDesc = RigidBody::GetResourceDescriptor();
    rw::ResourceDescriptor JTResDesc = Joint::GetResourceDescriptor();
    rw::ResourceDescriptor DRResDesc = Drive::GetResourceDescriptor();

    // The stacks follow each other, so each must need no more alignment than the one before.
    const unsigned int alignment = RFResDesc.GetAlignment();
#line 91
    rwASSERT(RFResDesc.GetAlignment() >= RBResDesc.GetAlignment());
    rwASSERT(RBResDesc.GetAlignment() >= JTResDesc.GetAlignment());
    rwASSERT(JTResDesc.GetAlignment() >= DRResDesc.GetAlignment());

    return rw::ResourceDescriptor(((sizeof(Simulation) + alignment - 1) & ~(alignment - 1))
                                  + (max_drives + kDriveAnchors) * DRResDesc.GetSize()
                                  + (max_joints + kJointAnchors) * JTResDesc.GetSize()
                                  + (max_bodies + kRigidBodyAnchors) * RBResDesc.GetSize()
                                  + RFResDesc.GetSize() * max_bodies,
                                  alignment);
}

/**
  \brief Initializes a simulation in the given memory: the reaction forces (cleared), the rigid
  bodies (all in the free list, each with its reaction forces), the joints and drives (all in their
  free lists), the empty static, frozen and active lists, and the default parameters.
  \param resource    The memory (sized by GetResourceDescriptor).
  \param max_bodies  The maximum number of rigid bodies.
  \param max_joints  The maximum number of joints.
  \param max_drives  The maximum number of drives.
  \return The simulation.
*/
// 0x83436CE8
Simulation *Simulation::Initialize(const rw::Resource &resource, const unsigned int max_bodies, const unsigned int max_joints, const unsigned int max_drives)
{
#line 132
    rwASSERTM(resource, ("Invalid ressource in the simulation initialisation process"));

    rw::ResourceDescriptor SIResDesc = GetResourceDescriptor(max_bodies, max_joints, max_drives);
    rw::ResourceDescriptor RFResDesc = ReactionForces::GetResourceDescriptor();
    rw::ResourceDescriptor RBResDesc = RigidBody::GetResourceDescriptor();
    rw::ResourceDescriptor JTResDesc = Joint::GetResourceDescriptor();
    rw::ResourceDescriptor DRResDesc = Drive::GetResourceDescriptor();

    Simulation *stasis = reinterpret_cast<Simulation *>(resource.GetMemoryResource());

    // The memory layout.
    const unsigned int alignment = SIResDesc.GetAlignment();
    ReactionForces *const reactionForces = reinterpret_cast<ReactionForces *>(reinterpret_cast<unsigned int>(stasis) + ((sizeof(Simulation) + alignment - 1) & ~(alignment - 1)));
    const unsigned int body_adr = reinterpret_cast<unsigned int>(reactionForces) + RFResDesc.GetSize() * max_bodies;
    const unsigned int joint_adr = body_adr + (max_bodies + kRigidBodyAnchors) * RBResDesc.GetSize();
    const unsigned int drive_adr = joint_adr + (max_joints + kJointAnchors) * JTResDesc.GetSize();

    stasis->m_RF_Max = max_bodies;
    stasis->m_RF_Stack = reactionForces;
    for (unsigned int i = 0; i < max_bodies; ++i)
    {
        reactionForces[i].Reset();
    }

    // The rigid bodies: the four anchors, then the bodies.
    stasis->m_FreeRB_Anchor = reinterpret_cast<RigidBody *>(body_adr);
    stasis->m_FreeRB_Count = max_bodies;
    stasis->m_StaticRB_Count = 0;
    stasis->m_FrozenRB_Count = 0;
    stasis->m_ActiveRB_Count = 0;
    stasis->m_StaticRB_Anchor = stasis->m_FreeRB_Anchor + 1;
    stasis->m_FrozenRB_Anchor = stasis->m_FreeRB_Anchor + 2;
    stasis->m_ActiveRB_Anchor = stasis->m_FreeRB_Anchor + 3;
    stasis->m_RB_Stack = stasis->m_ActiveRB_Anchor + 1;

    stasis->m_StaticRB_Anchor->SetRight(stasis->m_StaticRB_Anchor);
    stasis->m_StaticRB_Anchor->SetLeft(stasis->m_StaticRB_Anchor);
    stasis->m_FrozenRB_Anchor->SetRight(stasis->m_FrozenRB_Anchor);
    stasis->m_FrozenRB_Anchor->SetLeft(stasis->m_FrozenRB_Anchor);
    stasis->m_ActiveRB_Anchor->SetRight(stasis->m_ActiveRB_Anchor);
    stasis->m_ActiveRB_Anchor->SetLeft(stasis->m_ActiveRB_Anchor);

    // All bodies in the free list, each with its reaction forces.
    if (max_bodies != 0)
    {
        RigidBody *body = stasis->m_RB_Stack;
        RigidBody *left = stasis->m_FreeRB_Anchor;
        unsigned int i;
        for (i = 0; i < max_bodies - 1; ++i)
        {
            body->SetReactionForcesId(reinterpret_cast<unsigned int>(&reactionForces[i]));
            body->SetState(FREE_BODY);
            body->SetLeft(left);
            body->m_stasis = stasis;
            left = body;
            ++body;
            left->SetRight(body);
        }
        body->SetState(FREE_BODY);
        body->SetReactionForcesId(reinterpret_cast<unsigned int>(&reactionForces[i]));
        body->SetLeft(left);
        body->m_stasis = stasis;
        body->SetRight(stasis->m_FreeRB_Anchor);
        stasis->m_FreeRB_Anchor->SetRight(stasis->m_RB_Stack);
        stasis->m_FreeRB_Anchor->m_left = body->OffsetFromAddress();
    }
    else
    {
        stasis->m_FreeRB_Anchor->SetRight(stasis->m_FreeRB_Anchor);
        stasis->m_FreeRB_Anchor->SetLeft(stasis->m_FreeRB_Anchor);
    }

    // The joints: the two anchors, then the joints, all in the free list.
    stasis->m_FreeJT_Anchor = reinterpret_cast<Joint *>(joint_adr);
    stasis->m_FreeJT_Count = max_joints;
    stasis->m_ActiveJT_Count = 0;
    stasis->m_ActiveJT_Anchor = stasis->m_FreeJT_Anchor + 1;
    stasis->m_JT_Stack = stasis->m_ActiveJT_Anchor + 1;
    stasis->m_ActiveJT_Anchor->SetRight(stasis->m_ActiveJT_Anchor);
    stasis->m_ActiveJT_Anchor->SetLeft(stasis->m_ActiveJT_Anchor);
    if (max_joints != 0)
    {
        Joint *joint = stasis->m_JT_Stack;
        Joint *left = stasis->m_FreeJT_Anchor;
        for (unsigned int i = 0; i < max_joints - 1; ++i)
        {
            joint->SetLeft(left);
            left = joint;
            ++joint;
            left->SetRight(joint);
        }
        joint->SetLeft(left);
        joint->SetRight(stasis->m_FreeJT_Anchor);
        stasis->m_FreeJT_Anchor->SetRight(stasis->m_JT_Stack);
        stasis->m_FreeJT_Anchor->m_left = joint->OffsetFromAddress();
    }
    else
    {
        stasis->m_FreeJT_Anchor->SetRight(stasis->m_FreeJT_Anchor);
        stasis->m_FreeJT_Anchor->SetLeft(stasis->m_FreeJT_Anchor);
    }

    // The drives, as the joints.
    stasis->m_FreeDR_Anchor = reinterpret_cast<Drive *>(drive_adr);
    stasis->m_FreeDR_Count = max_drives;
    stasis->m_ActiveDR_Count = 0;
    stasis->m_ActiveDR_Anchor = stasis->m_FreeDR_Anchor + 1;
    stasis->m_DR_Stack = stasis->m_ActiveDR_Anchor + 1;
    stasis->m_ActiveDR_Anchor->SetRight(stasis->m_ActiveDR_Anchor);
    stasis->m_ActiveDR_Anchor->SetLeft(stasis->m_ActiveDR_Anchor);
    if (max_drives != 0)
    {
        Drive *drive = stasis->m_DR_Stack;
        Drive *left = stasis->m_FreeDR_Anchor;
        for (unsigned int i = 0; i < max_drives - 1; ++i)
        {
            drive->SetLeft(left);
            left = drive;
            ++drive;
            left->SetRight(drive);
        }
        drive->SetLeft(left);
        drive->SetRight(stasis->m_FreeDR_Anchor);
        stasis->m_FreeDR_Anchor->SetRight(stasis->m_DR_Stack);
        stasis->m_FreeDR_Anchor->m_left = drive->OffsetFromAddress();
    }
    else
    {
        stasis->m_FreeDR_Anchor->SetRight(stasis->m_FreeDR_Anchor);
        stasis->m_FreeDR_Anchor->SetLeft(stasis->m_FreeDR_Anchor);
    }

    stasis->ResetParameters();
    return stasis;
}

/**
  \brief Gives the simulation its workspace: the joint, drive and contact jacobian stacks, one
  after the other, and empties them.
  \param data          The workspace (sized by SimulationWorkspace::GetResourceDescriptor).
  \param max_joints    The number of joint jacobians the workspace holds.
  \param max_drives    The number of drive jacobians.
  \param max_contacts  The number of contact jacobians.
  \return 1 (success).
*/
// 0x83437940
unsigned int Simulation::SetWorkspace(const SimulationWorkspace *data, const unsigned int max_joints, const unsigned int max_drives, const unsigned int max_contacts)
{
#line 284
    rwASSERTM(data, ("Invalid Workspace in simulation setup"));
#line 287
    rwASSERTM(max_joints >= (m_FreeJT_Count + m_ActiveJT_Count), ("The maximum amount of joints set in the workspace %i is less than %i set in simulation reference", max_joints, m_FreeJT_Count + m_ActiveJT_Count));
#line 290
    rwASSERTM(max_drives >= (m_FreeDR_Count + m_ActiveDR_Count), ("The maximum amount of drives set in the workspace %i is less than %i set in simulation reference", max_drives, m_FreeDR_Count + m_ActiveDR_Count));

    rw::ResourceDescriptor JJResDesc = JointJacobian::GetResourceDescriptor();
    rw::ResourceDescriptor DRResDesc = DriveJacobian::GetResourceDescriptor();
    rw::ResourceDescriptor CJResDesc = ContactJacobian::GetResourceDescriptor();

    m_JJ_Stack = const_cast<SimulationWorkspace *>(data);
    m_JT_Max = max_joints;
    m_JT_Count = 0;
    m_JT_Stride = JJResDesc.GetSize();
    m_JS_Count = 0;

    m_DR_Max = max_drives;
    m_DR_Stride = DRResDesc.GetSize();
    m_DR_Count = 0;
    m_DS_Count = 0;
    m_DJ_Stack = static_cast<char *>(m_JJ_Stack) + JJResDesc.GetSize() * max_joints;

    m_CT_Max = max_contacts;
    m_CT_Count = 0;
    m_CS_Count = 0;
    m_CJ_Stack = static_cast<char *>(m_DJ_Stack) + DRResDesc.GetSize() * max_drives;
    return 1;
}

/**
  \brief Runs one step of the simulation: builds the contact, joint and drive jacobians, solves
  them with the pipeline for the kinds present (Horus for several), integrates the bodies and
  writes the spy records asked for.
  \return 0 when no body is active (nothing done), else 1.
*/
// 0x83438938
unsigned int Simulation::SimulationUpdate()
{
    if (m_ActiveRB_Count == 0)
    {
        return 0;
    }

    ContactBatchBuild();
    JointBatchBuild();
    DriveBatchBuild();

    unsigned int pipeline = 0;
    if (m_CT_Count != 0)
    {
        pipeline |= kPipelineContacts;
    }
    if (m_JT_Count != 0)
    {
        pipeline |= kPipelineJoints;
    }
    if (m_DR_Count != 0)
    {
        pipeline |= kPipelineDrives;
    }

    switch (pipeline)
    {
    case 0:
        break;
    case kPipelineContacts:
        Anubis_Pipeline();
        break;
    case kPipelineJoints:
        Osiris_Pipeline();
        break;
    case kPipelineDrives:
        Isis_Pipeline();
        break;
    default:
        Horus_Pipeline();
        break;
    }

    BatchIntegrator();

    if (m_SpyFlag != SPY_NOTHING)
    {
        if (m_JT_Count != 0 && (m_SpyFlag & SPY_JOINTS) != 0)
        {
            SpyJointJacobians();
        }
        if (m_DR_Count != 0 && (m_SpyFlag & SPY_DRIVES) != 0)
        {
            SpyDriveJacobians();
        }
        if (m_CT_Count != 0 && (m_SpyFlag & SPY_CONTACTS) != 0)
        {
            SpyContactJacobians();
        }
    }

    return 1;
}

/**
  \brief Takes a rigid body from the free list and puts it in the list of its state: static at the
  transform, or frozen or active (dynamic, at rest) with the inertia.
  \param m      The transform.
  \param ine    The inertia (unused for a static body).
  \param state  STATIC_BODY, FROZEN_BODY or (anything else) an active body.
  \return The body, or NULL (with a message) when all bodies are in use.
*/
// 0x83438AB0
RigidBody *Simulation::AddRigidBody(const rw::math::vpu::Matrix44Affine &m, Inertia *ine, const BodyState state)
{
    if (m_FreeRB_Count == 0)
    {
#line 418
        rwMESSAGE(("The maximum amount of %i rigid bodies can't be exceeded", m_RF_Max));
        return NULL;
    }

    RigidBody *body = m_FreeRB_Anchor->GetRight();
    --m_FreeRB_Count;

    switch (state)
    {
    case STATIC_BODY:
        body->SetCoolDown(m_CoolDown);
        body->Move(m_StaticRB_Anchor);
        body->SetStatic(m);
        ++m_StaticRB_Count;
        break;
    case FROZEN_BODY:
        body->SetState(FROZEN_BODY);
        body->SetCoolDown(m_CoolDown);
        body->Move(m_FrozenRB_Anchor);
        body->SetDynamic(m, ine);
        ++m_FrozenRB_Count;
        break;
    default:
        body->SetCoolDown(0);
        body->SetState(ACTIVE_BODY);
        body->Move(m_ActiveRB_Anchor);
        body->SetDynamic(m, ine);
        ++m_ActiveRB_Count;
        break;
    }

    return body;
}

/**
  \brief Puts a rigid body back in the free list.
  \param body  The body (static, frozen or active).
*/
// 0x83432D78
void Simulation::RemoveRigidBody(RigidBody *body)
{
#line 473
    rwASSERTM(body, ("Invalid rigid body submitted to removal from simulation"));
    body->Move(m_FreeRB_Anchor);

    switch (body->GetState() & STATE_FILTER)
    {
    case STATIC_BODY:
        --m_StaticRB_Count;
        break;
    case FROZEN_BODY:
        --m_FrozenRB_Count;
        break;
    default:
        --m_ActiveRB_Count;
        break;
    }

    body->SetState(FREE_BODY);
    ++m_FreeRB_Count;
}

/**
  \brief Moves a frozen rigid body to the active list; it keeps its spy flag and its cool-down
  restarts one step below the simulation's.
  \param body  The frozen body.
*/
// 0x83432EE0
void Simulation::ActivateRigidBody(RigidBody *body)
{
#line 510
    rwASSERTM(body, ("Invalid rigid body submitted to activation in simulation"));
#line 512
    rwASSERTM((body->GetState() & STATE_FILTER) == FROZEN_BODY, ("The activation can only be applied to a frozen rigid body"));
    body->Move(m_ActiveRB_Anchor);
    body->SetState(static_cast<BodyState>((body->GetState() & SPY_BODY) | ACTIVE_BODY));
    body->SetCoolDown(m_CoolDown - 1);
    --m_FrozenRB_Count;
    ++m_ActiveRB_Count;
}

/**
  \brief Moves an active rigid body to the frozen list; it keeps its spy flag and its cool-down
  is the simulation's.
  \param body  The active body.
*/
// 0x83433078
void Simulation::FreezeRigidBody(RigidBody *body)
{
#line 543
    rwASSERTM(body, ("Invalid rigid body submitted to freezing in simulation"));
#line 545
    rwASSERTM((body->GetState() & STATE_FILTER) == ACTIVE_BODY, ("The freezing can only be applied to an active rigid body"));
    body->Move(m_FrozenRB_Anchor);
    body->SetState(static_cast<BodyState>((body->GetState() & SPY_BODY) | FROZEN_BODY));
    body->SetCoolDown(m_CoolDown);
    --m_ActiveRB_Count;
    ++m_FrozenRB_Count;
}

/**
  \brief Takes a joint from the free list, puts it in the active list and sets it up.
  \param pa  The parent rigid body.
  \param ch  The child rigid body.
  \param sk  The joint frames.
  \param jl  The joint limits.
  \return The joint, or NULL (with a message) when all joints are in use.
*/
// 0x83434148
Joint *Simulation::AddJoint(RigidBody *pa, RigidBody *ch, JointFrames *sk, JointLimits *jl)
{
#line 581
    rwASSERTM(sk, ("Invalid joint frames in joint initialization"));
    rwASSERTM(jl, ("Invalid joint limits in joint initialization"));
    rwASSERTM(pa, ("Invalid parent rigid body in joint initialization"));
    rwASSERTM(ch, ("Invalid child rigid body in joint initialization"));

    if (m_FreeJT_Count == 0)
    {
#line 587
        rwMESSAGE(("The maximum amount of %i joints can't be exceeded", m_JT_Max));
        return NULL;
    }

    Joint *joint = m_FreeJT_Anchor->GetRight();
    joint->Move(m_ActiveJT_Anchor);
    joint->Initialize(pa, ch, sk, jl);
    --m_FreeJT_Count;
    ++m_ActiveJT_Count;
    return joint;
}

/**
  \brief Puts a joint back in the free list.
  \param joint  The active joint.
*/
// 0x83433210
void Simulation::RemoveJoint(Joint *joint)
{
#line 620
    rwASSERTM(joint, ("Invalid joint submitted to the simulation removal process"));
    joint->Move(m_FreeJT_Anchor);
    --m_ActiveJT_Count;
    ++m_FreeJT_Count;
}

/**
  \brief Takes a drive from the free list, puts it in the active list and sets it up.
  \param pa  The parent rigid body.
  \param ch  The child rigid body.
  \param sk  The drive frames.
  \param dd  The drive dynamics.
  \return The drive, or NULL (with a message) when all drives are in use.
*/
// 0x83434348
Drive *Simulation::AddDrive(RigidBody *pa, RigidBody *ch, DriveFrames *sk, DriveDynamics *dd)
{
#line 654
    rwASSERTM(sk, ("Invalid contraint frames in drive initialization"));
    rwASSERTM(dd, ("Invalid drive dynamics in drive initialization"));
    rwASSERTM(pa, ("Invalid parent rigid body in drive initialization"));
    rwASSERTM(ch, ("Invalid child rigid body in drive initialization"));

    if (m_FreeDR_Count == 0)
    {
#line 660
        rwMESSAGE(("The maximum amount of %i drive can't be exceeded", m_DR_Max));
        return NULL;
    }

    Drive *drive = m_FreeDR_Anchor->GetRight();
    drive->Move(m_ActiveDR_Anchor);
    drive->Initialize(pa, ch, sk, dd);
    --m_FreeDR_Count;
    ++m_ActiveDR_Count;
    return drive;
}

/**
  \brief Puts a drive back in the free list.
  \param drive  The active drive.
*/
// 0x834332C0
void Simulation::RemoveDrive(Drive *drive)
{
#line 693
    rwASSERTM(drive, ("Invalid drive submitted to the simulation removal process"));
    drive->Move(m_FreeDR_Anchor);
    --m_ActiveDR_Count;
    ++m_FreeDR_Count;
}

} // namespace physics
} // namespace rw
