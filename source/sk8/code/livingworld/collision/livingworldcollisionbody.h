// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::cLivingWorldCollisionBody: the physics body of a living world entity's collision.

#ifndef LIVINGWORLD_COLLISION_LIVINGWORLDCOLLISIONBODY_H
#define LIVINGWORLD_COLLISION_LIVINGWORLDCOLLISIONBODY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "physics/physicsbody.h"
#include "livingworld/collision/livingworldcollision.h"
namespace Sk8 {

class Entity;

namespace LivingWorld {

/// A physics body made from an LWModel collision assembly (up to 4 parts, each with its own mass and transform) for a
/// living world entity, in one collision group, with its material properties and contact reporting.
class cLivingWorldCollisionBody : public Sk8::Physics::Body
{
    typedef eastl::fixed_vector<rw::math::vpu::Matrix44Affine,4,0,eastl::allocator> tCollisionPartsTransformVector;
    typedef eastl::fixed_vector<float,4,0,eastl::allocator> tCollisionPartsMassVector;

public:
    cLivingWorldCollisionBody(Sk8::Entity *entity);

    virtual ~cLivingWorldCollisionBody()
    {
    }

    virtual void Create(rw::physics::AssemblyDefinition *assemblyDef, Sk8::Physics::CollisionGroup collisionGroup, eastl::fixed_vector<float,4,0,eastl::allocator> masses, float staticFriction, float dynamicFriction, float restitution);

    virtual void SetMaterialProperties(float staticFriction, float dynamicFriction, float restitution);

    virtual void SetMasses(eastl::fixed_vector<float,4,0,eastl::allocator> &masses);

    virtual void AddToWorld(Sk8::Physics::Island &physicsIsland, const eastl::fixed_vector<rw::math::vpu::Matrix44Affine,4,0,eastl::allocator> &partTransforms, rw::physics::BodyState bodyState);

    virtual void RemoveFromWorld();

    virtual void GetContacts(const eastl::fixed_vector<Sk8::Physics::ContactInfo,16,1,eastl::allocator> &contactSpyList);

    Sk8::Physics::CollisionGroup GetCollisionGroup();

    void SetCollisionGroup(Sk8::Physics::CollisionGroup newCollisionGroup);
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_COLLISION_LIVINGWORLDCOLLISIONBODY_H
