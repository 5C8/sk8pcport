// (c) Electronic Arts. All Rights Reserved.
/// \file
/// cLivingWorldCollisionBody: the physics body of a living world entity's collision model.
#include "livingworldcollisionbody.h"

#include "physics/icollidable.h"
#include "physics/physicsisland.h"
#include "physics/physicsutility.h"
#include "rw/physics/assembly.h"
#include "rw/physics/assemblydefinition.h"
#include "rw/physics/inertiautils.h"
#include "rw/physics/partdefinition.h"
#include "scaffold/singletons/thexallocator.h"

namespace Sk8 {
namespace LivingWorld {

/**
  \brief A "static" body owned by an entity; it stays in the world over a reset.
  \param entity  The owning entity.
*/
// 0x82B050E0
cLivingWorldCollisionBody::cLivingWorldCollisionBody(Sk8::Entity *entity)
    : Sk8::Physics::Body("static")
{
    RegisterOwnerEntity(entity);
    PersistOnReset();
}

/**
  \brief Builds the body's assembly from a collision assembly definition, after setting the parts' materials and masses.
  \param assemblyDef      The definition.
  \param collisionGroup   The collision group of the assembly.
  \param masses           The mass of each part.
  \param staticFriction   The parts' static friction.
  \param dynamicFriction  The parts' dynamic friction.
  \param restitution      The parts' restitution.
*/
// 0x82AEF9A0
void cLivingWorldCollisionBody::Create(rw::physics::AssemblyDefinition *assemblyDef, Sk8::Physics::CollisionGroup collisionGroup, eastl::fixed_vector<float,4,0,eastl::allocator> masses, float staticFriction, float dynamicFriction, float restitution)
{
    SetAssemblyDefinition(assemblyDef);
    SetMaterialProperties(staticFriction, dynamicFriction, restitution);
    SetMasses(masses);

    rw::physics::Assembly *assembly = Sk8::Physics::PhysicsUtility::CreateAssembly(TheXAllocator::Get().GetResourceAllocator(kMemCategory_Physics), GetAssemblyDefinition());
    SetAssembly(assembly);
    assembly->SetGroup(collisionGroup);
    SetDirty();
}

/**
  \brief Sets the friction and restitution of every part's material.
*/
// 0x82ACB940
void cLivingWorldCollisionBody::SetMaterialProperties(float staticFriction, float dynamicFriction, float restitution)
{
    rw::physics::AssemblyDefinition *assemblyDefinition = GetAssemblyDefinition();
    const unsigned int numParts = assemblyDefinition->GetNumParts();
    for (unsigned int i = 0; i < numParts; ++i)
    {
        rw::physics::Material &material = assemblyDefinition->PartDef(i).Material();
        material.SetFriction(staticFriction, dynamicFriction);
        material.SetRestitution(restitution);
    }
}

/**
  \brief Gives every part its mass (unit density).
  \param masses  The mass of each part, at least one per part.
*/
// 0x82AD8040
void cLivingWorldCollisionBody::SetMasses(eastl::fixed_vector<float,4,0,eastl::allocator> &masses)
{
    rw::physics::AssemblyDefinition *assemblyDefinition = GetAssemblyDefinition();
    const unsigned int numParts = assemblyDefinition->GetNumParts();
    for (unsigned int i = 0; i < numParts; ++i)
    {
        rw::physics::PartDefinition &partDef = assemblyDefinition->PartDef(i);
        rw::physics::ComputeMassProperties(partDef, masses[i], 1.0f, NULL);
    }
}

/**
  \brief Puts the parts at their transforms and adds the body to a physics island (unless it is in one), registering
         each part's rigid body for contact reports.
  \param physicsIsland   The island.
  \param partTransforms  The transforms of the parts, at least one per part.
  \param bodyState       The state the body is added in.
*/
// 0x82AD8108
void cLivingWorldCollisionBody::AddToWorld(Sk8::Physics::Island &physicsIsland, const eastl::fixed_vector<rw::math::vpu::Matrix44Affine,4,0,eastl::allocator> &partTransforms, rw::physics::BodyState bodyState)
{
    if (IsInWorld())
        return;

    rw::physics::Assembly *assembly = GetAssembly();
#line 82
    XCORE_ASSERT_MSG(assembly->GetNumParts() <= partTransforms.size(), "Number of transforms should be greater than or equal to the number of parts in the assembly\n");
    for (unsigned int i = 0; i < assembly->GetNumParts(); ++i)
        SetPosition(partTransforms[i], i);

    physicsIsland.AddBody(this, bodyState);
    for (unsigned int i = 0; i < assembly->GetNumParts(); ++i)
        physicsIsland.RegisterSpyTarget(assembly->Part(i).GetBody(), this, i);
}

/**
  \brief Takes the body out of its island.
*/
// 0x82ACB9E8
void cLivingWorldCollisionBody::RemoveFromWorld()
{
    if (IsInWorld())
        GetIsland()->RemoveBody(this);
}

/**
  \brief Hands the contacts to the entities hit: each other body's owner that is collidable is told, until one of them
         takes the contact.
  \param contactSpyList  The contacts of the body.
*/
// 0x82AD82E8
void cLivingWorldCollisionBody::GetContacts(const eastl::fixed_vector<Sk8::Physics::ContactInfo,16,1,eastl::allocator> &contactSpyList)
{
    typedef eastl::fixed_vector<Sk8::Physics::ContactInfo, 16, 1, eastl::allocator> tContactInfoVector;

    for (tContactInfoVector::const_iterator it = contactSpyList.begin(); it != contactSpyList.end(); ++it)
    {
        Sk8::Physics::ContactInfo contactInfo = *it;
        // A contact with a rigid body no game body spies (a static world body) has no pBodyOther
        // (Island::CreateContactSpyList); every other reader of ContactInfo tests it, as here.
        Sk8::Entity *pOtherEntity = contactInfo.pBodyOther != NULL ? contactInfo.pBodyOther->GetOwnerEntity() : NULL;
        if (pOtherEntity != NULL)
        {
            Sk8::ICollidable *pCollidable;
            if (pOtherEntity->QueryInterface(&pCollidable) && pCollidable->OnEntityCollision(contactInfo))
                break;
        }
    }
}

/**
  \brief The collision group of the assembly.
*/
// 0x82ACBA80
Sk8::Physics::CollisionGroup cLivingWorldCollisionBody::GetCollisionGroup()
{
    return (Sk8::Physics::CollisionGroup)GetAssembly()->GetGroup();
}

/**
  \brief Moves the assembly to another collision group.
*/
// 0x82ACBA90
void cLivingWorldCollisionBody::SetCollisionGroup(Sk8::Physics::CollisionGroup newCollisionGroup)
{
    GetAssembly()->SetGroup(newCollisionGroup);
    SetDirty();
}

} // namespace LivingWorld
} // namespace Sk8
