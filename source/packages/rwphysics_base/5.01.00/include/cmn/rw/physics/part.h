// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Part, the run-time object of a simple rigid body, and its inline methods.
///
/// RenderWare Physics 5.01: the methods follow the reference (rwphysics_parts 6.08, part.h and
/// rwppart.cpp) where this version matches. Here the transforms, AddToSimulation and
/// RemoveFromSimulation are still inline and work on the RigidBody the simulation allocates. The
/// #line directives give the asserts the line numbers the binary passes (their places in the
/// original header).

#ifndef RW_PHYSICS_PART_H
#define RW_PHYSICS_PART_H

#if defined _MSC_VER
    #pragma once
#endif

#include "simulation.h"
#include "rw/math/vpu/detail/quaternion_operation_inline.h"
#include "rw/math/vpu/detail/xbox2/matrix44affine_operation_platform_inline.h"
#include "rw/math/vpu/detail/matrix44affine_operation_inline.h"
#include "rw/physics/rigidbodymethods.h"
#include "rw/core/debug/debug.h"
#include "rw/core/resource/resourcetarget.h"

#include <time.h>

/**
The memory alignment requirements for the Part object.
*/
#define RWPPARTALIGNMENT 16

namespace rw {

class Resource;

namespace core {
namespace arena {

class ArenaIterator;
struct SizeAndAlignment;

} // namespace arena
} // namespace core

namespace collision {

class Volume;

} // namespace collision

namespace physics {

class Inertia;
class Material;
class PartDefinition;
class RigidBody;

/**
High-level representation of a simple rigid body.

The Part holds the one volume that describes its shape, its inertia and material, and its transform.
Its RigidBody is allocated in the simulation when the part is added to it (AddToSimulation); the
optional inverse body LTM places the body frame (center of mass, principal axes of inertia) relative
to the part frame.
*/
class Part
{
protected:
    rw::math::vpu::Matrix44Affine m_partTM;
    const rw::collision::Volume *m_volume;
    const rw::math::vpu::Matrix44Affine *m_inverseBodyLTM;
    const rw::physics::Inertia *m_inertia;
    RigidBody *m_body;
    const rw::physics::Material *m_material;
    unsigned int m_worldIndex;
    unsigned int m_staticBody;
    void *m_userData;

public:
    Part();

    /**
      \brief Get the resource requirements for a Part.
      \return  The resource descriptor (size and alignment of a Part).
    */
    // 0x8342EF30
    static rw::ResourceDescriptor GetResourceDescriptor()
    {
        return rw::ResourceDescriptor(sizeof(Part), RWPPARTALIGNMENT);
    }

    static Part *Initialize(const rw::Resource &resource, const rw::physics::Inertia *inertia, const rw::collision::Volume *volume, const rw::physics::Material *material, unsigned int staticBody);

    static Part *Initialize(const rw::Resource &resource, const PartDefinition &def);

    void Release();

    // 0x82A5FB38
    RigidBody *GetBody() const
    {
        return m_body;
    }

    void SetBody(RigidBody *);

    /**
      \brief Freeze the body of the part, unless it is frozen already.

      A frozen body is not moved by the simulation update; the simulation activates it again when an
      active body hits it.
      \note The part must have a body (be added to the simulation).
    */
    // 0x8342D330
    void Freeze()
    {
#line 235
        rwASSERTM(m_body, ("This part is not added to simulation."));
        if ((m_body->GetState() & STATE_FILTER) != FROZEN_BODY)
        {
            m_body->GetSimulation()->FreezeRigidBody(m_body);
        }
    }

    /**
      \brief Activate the body of the part if it is frozen, and reset its cool-down count.
      \note The part must have a body (be added to the simulation).
    */
    // 0x82AC9910
    void Activate()
    {
#line 263
        rwASSERTM(m_body, ("This part is not added to simulation."));
        if ((m_body->GetState() & STATE_FILTER) == FROZEN_BODY)
        {
            m_body->GetSimulation()->ActivateRigidBody(m_body);
        }
        m_body->SetCoolDown(0);
    }

    // 0x82A5FB48
    const rw::collision::Volume *GetVolume() const
    {
        return m_volume;
    }

    void SetVolume(const rw::collision::Volume *);

    /**
      \brief Access the part collision volume.
      \return  A const reference to the volume (it may be shared by other parts).
    */
    // 0x82D07A70
    const rw::collision::Volume &Volume() const
    {
#line 337
        rwASSERT(m_volume);
        return *m_volume;
    }

    const rw::physics::Inertia *GetInertia() const;

    void SetInertia(const rw::physics::Inertia *);

    const rw::physics::Inertia &Inertia() const;

    // 0x82D07B10
    const rw::physics::Material *GetMaterial() const
    {
        return m_material;
    }

    // 0x82D705C8
    void SetMaterial(const rw::physics::Material *material)
    {
        m_material = material;
    }

    /**
      \brief Access the part material properties (friction and restitution).
      \return  A const reference to the material.
    */
    // 0x82D07B20
    const rw::physics::Material &Material() const
    {
#line 461
        rwASSERT(m_material);
        return *m_material;
    }

    // 0x83439BD0
    const rw::math::vpu::Matrix44Affine *GetInverseBodyLTM() const
    {
        return m_inverseBodyLTM;
    }

    void SetInverseBodyLTM(const rw::math::vpu::Matrix44Affine *);

    /**
      \brief Get the rigid body transform of the part: the position of its center of mass and the
             orientation of its principal axes of inertia, in world space.

      With a body, this is the transform of the body; otherwise the body LTM (the inverse of the
      inverse body LTM) applied before the part transform.
      \return  The rigid body transform.
    */
    // 0x82D705D8
    rw::math::vpu::Matrix44Affine GetBodyTransform() const
    {
        if (m_body)
        {
            return m_body->GetTransform();
        }
        if (m_inverseBodyLTM)
        {
            return rw::math::vpu::InverseOfMatrixWithOrthonormal3x3(*m_inverseBodyLTM) * m_partTM;
        }
        return m_partTM;
    }

    /**
      \brief Get the part transform: the position and orientation of the part in world space.

      With a body, this is the inverse body LTM applied before the body transform.
      \return  The part transform.
    */
    // 0x82A5FB58
    rw::math::vpu::Matrix44Affine GetTransform() const
    {
        if (m_body)
        {
            if (m_inverseBodyLTM)
            {
                return *m_inverseBodyLTM * m_body->GetTransform();
            }
            return m_body->GetTransform();
        }
        return m_partTM;
    }

    /**
      \brief Set the part transform, and the body transform (body LTM times part transform) when
             the part has a body.
      \param tm  The new part transform.
    */
    // 0x82A635A8
    void SetTransform(const rw::math::vpu::Matrix44Affine &tm)
    {
        if (m_body)
        {
            if (m_inverseBodyLTM)
            {
                m_body->SetTransform(rw::math::vpu::InverseOfMatrixWithOrthonormal3x3(*m_inverseBodyLTM) * tm);
            }
            else
            {
                m_body->SetTransform(tm);
            }
        }
        // The part keeps its own copy too, with or without a body.
        m_partTM = tm;
    }

    rw::math::vpu::Vector3 GetPosition() const;

    void SetPosition(const rw::math::vpu::Vector3 &);

    rw::math::vpu::Matrix33 GetOrientation() const;

    void SetOrientation(const rw::math::vpu::Matrix33 &);

    rw::math::vpu::Quaternion GetQuaternion() const;

    void SetQuaternion(const rw::math::vpu::Quaternion &);

    rw::math::vpu::QuatPos GetQuatPos() const;

    void SetQuatPos(const rw::math::vpu::QuatPos &);

    /**
      \brief Add the part to a simulation: allocate its rigid body there, at the body transform.
      \param stasis  The simulation.
      \param state   The state of the new body; a part authored as static is added as a static body
                     even when an active one is asked for.
      \return        Whether the simulation could allocate the body.
    */
    // 0x8342DCE0
    unsigned int AddToSimulation(Simulation *stasis, const BodyState state)
    {
#line 792
        rwASSERT(stasis);
        rwASSERT(m_volume);
        rwASSERTM(m_inertia != 0 || state == STATIC_BODY,
                  ("The inertia of a non-static part must not be NULL."));

        BodyState bodyState = state;
        if (state == ACTIVE_BODY && m_staticBody)
        {
            bodyState = STATIC_BODY;
        }

        rw::physics::Inertia *inertia = const_cast<rw::physics::Inertia *>(m_inertia);
        if (m_inverseBodyLTM)
        {
            m_body = stasis->AddRigidBody(rw::math::vpu::InverseOfMatrixWithOrthonormal3x3(*m_inverseBodyLTM) * m_partTM,
                                          inertia, bodyState);
        }
        else
        {
            m_body = stasis->AddRigidBody(m_partTM, inertia, bodyState);
        }
        return m_body != NULL;
    }

    /**
      \brief Remove the part from the simulation and free its rigid body.
      \note  The part transform is first set from the body (applying the inverse body LTM, if any).
      \param stasis  The simulation the part was added to.
    */
    // 0x8342D3E0
    void RemoveFromSimulation(Simulation *stasis)
    {
#line 838
        rwASSERT(m_body);
        rwASSERT(stasis);
        m_partTM = GetTransform();
        stasis->RemoveRigidBody(m_body);
        m_body = NULL;
    }

    // 0x82D07BC0
    unsigned int GetWorldIndex() const
    {
        return m_worldIndex;
    }

    // 0x83440870
    void SetWorldIndex(unsigned int index)
    {
        m_worldIndex = index;
    }

    void SetUserData(void *);

    void *GetUserData() const;

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *offset, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);
};

rw::math::vpu::VecFloat ComputePadding(const RigidBody *bodya, const RigidBody *bodyb, const rw::collision::Volume *voluma, const rw::collision::Volume *volumb, const float &minPadding);

rw::math::vpu::VecFloat ComputePaddingForPart(const Part &part, const float &minPadding);

} // namespace physics
} // namespace rw

#endif // RW_PHYSICS_PART_H
