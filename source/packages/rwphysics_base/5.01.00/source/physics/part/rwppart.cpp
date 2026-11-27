// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Part: initialization from a part definition or from its parts, the arena callbacks that unfix,
/// refix and fix up its pointers, and the collision padding estimates of bodies and parts.
///
/// Written as the reference (rwphysics_parts 6.08.04 rwppart.cpp) where this version matches.
/// The #line directives put the assertions on the lines of the original source (they pass
/// __LINE__).

#include "rw/collision/volume.h"
#include "rw/core/arena/arena.h"
#include "rw/physics/part.h"
#include "rw/physics/partdefinition.h"
#include "rw/physics/rigidbodymethods.h"

using namespace rw::math::vpu;

namespace rw {
namespace physics {

/**
  \brief Initializes a part from a part definition.
  \param resource  The memory the part is initialized into.
  \param def       The part definition.
  \return          The initialized part.
*/
// 0x8343EFD8
Part *Part::Initialize(const rw::Resource &resource, const PartDefinition &def)
{
#line 31
    rwASSERT(resource);

    // Call the basic initialization
    Part *part = Part::Initialize(resource,
                                  &def.Inertia(),
                                  def.GetVolume(),
                                  &def.Material(),
                                  def.IsStaticBody());

    // Set the ptr
    part->m_inverseBodyLTM = def.GetInverseBodyLTM();
    return part;
}

/**
  \brief Initializes a part: no body, an identity part transform.
  \param resource    The memory the part is initialized into.
  \param inertia     The inertia.
  \param volume      The volume.
  \param material    The material.
  \param staticBody  Whether the part is static.
  \return            The initialized part.
*/
// 0x8343BF78
Part *Part::Initialize(const rw::Resource &resource, const rw::physics::Inertia *inertia, const rw::collision::Volume *volume, const rw::physics::Material *material, unsigned int staticBody)
{
#line 63
    rwASSERT(resource);
    rwASSERT(volume);
    rwASSERT(material);

    Part *part = static_cast<Part *>(resource.GetMemoryResource());
    part->m_volume = volume;
    part->m_inertia = inertia;
    part->m_material = material;
    part->m_inverseBodyLTM = NULL;
    part->m_body = NULL;
    part->m_partTM = GetMatrix44Affine_Identity();
    part->m_worldIndex = 0;
    part->m_staticBody = staticBody;
    return part;
}

/**
  \brief Arena unfix callback: replaces the pointers of a part with the arena ids of the objects.
  \param ptr     The part.
  \param offset  The unfix context.
  \return        The unfix context.
*/
// 0x8343F0B8
rw::core::arena::SizeAndAlignment *Part::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
#line 86
    rwASSERT((ptr != NULL) && (offset != NULL));
    Part *part = static_cast<Part *>(ptr);
    offset->iterator->m_arena->ReplaceObjectWithId(part->m_volume);
    offset->iterator->m_arena->ReplaceObjectWithId(part->m_inverseBodyLTM);
    offset->iterator->m_arena->ReplaceObjectWithId(part->m_inertia);
    offset->iterator->m_arena->ReplaceObjectWithId(part->m_body);
    offset->iterator->m_arena->ReplaceObjectWithId(part->m_material);
    return offset;
}

/**
  \brief Arena refix callback: replaces the ids in an unfixed part with the objects' addresses
         again.
  \param ptr       The part.
  \param offset    The refix offset.
  \param iterator  The arena iterator.
*/
// 0x8343F1A8
void Part::Refix(void *ptr, void *offset, rw::core::arena::ArenaIterator *iterator)
{
#line 118
    rwASSERT((ptr != NULL) && (offset != NULL));
    Part *part = static_cast<Part *>(ptr);
    iterator->m_arena->ReplaceIdWithObject(part->m_volume);
    iterator->m_arena->ReplaceIdWithObject(part->m_inverseBodyLTM);
    iterator->m_arena->ReplaceIdWithObject(part->m_inertia);
    iterator->m_arena->ReplaceIdWithObject(part->m_body);
    iterator->m_arena->ReplaceIdWithObject(part->m_material);
}

/**
  \brief Arena fixup callback: replaces the ids in a loaded part with the objects' addresses.
  \param ptr       The part.
  \param iterator  The arena iterator.
  \return          1.
*/
// 0x8343F278
unsigned int Part::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
#line 145
    rwASSERT(ptr != NULL);
    Part *part = static_cast<Part *>(ptr);
    iterator->m_arena->ReplaceIdWithObject(part->m_volume);
    iterator->m_arena->ReplaceIdWithObject(part->m_inverseBodyLTM);
    iterator->m_arena->ReplaceIdWithObject(part->m_inertia);
    iterator->m_arena->ReplaceIdWithObject(part->m_body);
    iterator->m_arena->ReplaceIdWithObject(part->m_material);
    return 1;
}

/**
  \internal
  \brief Get the sum of the absolute value of the elements of a vector3.
*/
// 0x8343C108
inline VecFloat SumAbsVec(const Vector3 &v)
{
    Vector3 a = Abs(v);
    return a.X() + a.Y() + a.Z();
}

/**
  \internal
  \brief Get the displacement of the body over the step and its angular displacement times the
         bounding radius (each limited by the body's maximum displacements).
  \param body    The body, or NULL.
  \param volume  The volume of the body's part.
  \param linVel  Receives the linear displacement estimate (zero for no active body).
  \param angVel  Receives the angular displacement estimate (zero for no active body).
*/
// 0x8343C138
inline void GetBodyVelocityDataNew(const RigidBody *body, const rw::collision::Volume *volume, VecFloat &linVel, VecFloat &angVel)
{
    if (body != NULL && (body->GetState() & STATE_FILTER) == ACTIVE_BODY && body->GetInertia() != NULL)
    {
        VecFloat maxLinear(body->GetInertia()->GetMaxLinearDisplacement());
        VecFloat maxAngular(body->GetInertia()->GetMaxAngularDisplacement());
        VecFloat v1, v2, v3;
        v1 = SumAbsVec(body->GetDisplacement() + body->GetForceDisplacement());
        v2 = SumAbsVec(body->GetAngularDisplacement() + body->GetTorqueDisplacement());
        v3 = SumAbsVec(volume->GetBBoxDiag());
        linVel = Min(v1, maxLinear);
        VecFloat w = Min(v2, maxAngular);
        angVel = Min(w, GetVecFloat_One()) * v3 * GetVecFloat_Half();
    }
    else
    {
        linVel = GetVecFloat_Zero();
        angVel = GetVecFloat_Zero();
    }
}

/**
  \internal
  \brief Conservative estimate of the padding needed to handle the displacement due to
         velocities and forces (gravity etc) on the bodies of a collision pair.
  \param bodya       The first body of the pair, or NULL.
  \param bodyb       The second body of the pair, or NULL.
  \param voluma      The first body's volume.
  \param volumb      The second body's volume.
  \param minPadding  The smallest padding.
  \return            The padding distance.
*/
// 0x8343C288
VecFloat ComputePadding(const RigidBody *bodya, const RigidBody *bodyb, const rw::collision::Volume *voluma, const rw::collision::Volume *volumb, const float &minPadding)
{
    VecFloat va, vb, wa, wb;
    VecFloat minPaddingVec(minPadding);
    GetBodyVelocityDataNew(bodya, voluma, va, wa);
    GetBodyVelocityDataNew(bodyb, volumb, vb, wb);
    return Max(va + vb, wa + wb, minPaddingVec);
}

/**
  \brief Conservative estimate of the padding needed to handle the displacement due to
         velocities and forces (gravity etc) on the part.
  \param part        The part.
  \param minPadding  The smallest padding.
  \return            The padding distance.
*/
// 0x8343C320
VecFloat ComputePaddingForPart(const Part &part, const float &minPadding)
{
    VecFloat v, w;
    VecFloat minPaddingVec(minPadding);
    GetBodyVelocityDataNew(part.GetBody(), part.GetVolume(), v, w);
    return Max(v, w, minPaddingVec);
}

} // namespace physics
} // namespace rw
