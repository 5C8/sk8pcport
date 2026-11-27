// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Physics::Body: a named rigid body assembly of the game's physics world, owned by an entity and kept in an island.

#ifndef PHYSICS_PHYSICSBODY_H
#define PHYSICS_PHYSICSBODY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "physdata.h"
#include "entity/Entity.h"
#include "physics/physicsutility.h"
namespace Sk8 {
namespace Debug {

class DebugOverlay;

} // namespace Debug

class Entity;

} // namespace Sk8

namespace rw {
namespace physics {

class AssemblyDefinition;

} // namespace physics
} // namespace rw

namespace xcore {

struct tRGBA;

} // namespace xcore

namespace Sk8 {
namespace Physics {

/// A body of the physics world: a named rw::physics assembly (and the definition it was built from),
/// the entity that owns it and the island that simulates it. Derived bodies (skater, skateboard,
/// vehicles, props) override the contact and phantom collision callbacks.
class Body
{
    typedef eastl::vector<bool,eastl::allocator> tDebugDrawVisibilityVector;
public:
    /// A phantom collision reported to OnPhantomCollision: the other body, the rigid bodies of both
    /// sides that touched and the intersection results.
    struct CollisionInfo
    {
        const Body *body;
        const rw::physics::RigidBody *theirBody;
        const rw::physics::RigidBody *ourBody;
        unsigned int hitCount;
        const rw::collision::PrimitivePairIntersectResult *hits;
    };

private:
    Util::FastString<30> mName;
    rw::physics::Assembly *mAssembly;
    rw::physics::AssemblyDefinition *mAssemblyDefinition;
    Sk8::Entity *mpOwner;
    Island *mIsland;
    unsigned int mID;
    bool mRemainOnReset;
    bool mOwnsVolume;
    bool mOwnsAssemblyDefinition;

public:
    // 0x82A65058
    Body(const char *name)
        : mName(name)
        , mAssembly(NULL)
        , mAssemblyDefinition(NULL)
        , mpOwner(NULL)
        , mIsland(NULL)
        , mID(0)
        , mRemainOnReset(false)
        , mOwnsVolume(true)
        , mOwnsAssemblyDefinition(true)
    {
    }

    virtual ~Body();

    // 0x82A640C8
    // A body without an owner is deterministic; an owned one when its entity takes part in the simulation.
    virtual bool IsDeterministic() const
    {
        return mpOwner != NULL ? mpOwner->GetFlags() & FLAG_Simulation : true;
    }

    rw::math::vpu::Matrix44Affine GetPosition(unsigned int partNumber) const;

    rw::math::vpu::Vector3 GetVelocity(unsigned int partNumber) const;

    rw::physics::BodyState GetState(unsigned int partNumber) const;

    void AddForce(const rw::math::vpu::Vector3 &force, rw::physics::InputSpace inputSpace, unsigned int partNumber);

    unsigned int GetID() const;

    // 0x82D04F48
    void SetID(unsigned int id)
    {
        mID = id;
    }

    // 0x82D39E68
    Util::FastString<30> GetName() const
    {
        return mName;
    }

    void SetVelocity(const rw::math::vpu::Vector3 &vel, unsigned int partNumber);

    void SetPosition(const rw::math::vpu::Vector3 &pos, unsigned int partNumber);

    void SetPosition(const rw::math::vpu::Matrix44Affine &pos, unsigned int partNumber);

    // 0x82A5F048
    void SetAssembly(rw::physics::Assembly *assembly)
    {
        mAssembly = assembly;
    }

    // 0x82A5F058
    void SetAssemblyDefinition(rw::physics::AssemblyDefinition *assemblyDef)
    {
        mAssemblyDefinition = assemblyDef;
    }

    void SetDirty();

    void SetLinearDrag(float linearDrag, int index);

    void SetAngularDrag(float angularDrag, int index);

    void DebugDraw(Sk8::Debug::DebugOverlay &overlay, const xcore::tRGBA &colour);

    void DebugDraw(Sk8::Debug::DebugOverlay &overlay, const xcore::tRGBA &colour, const eastl::vector<bool,eastl::allocator> &visibility);

    // 0x82A5F068
    rw::physics::Assembly *GetAssembly()
    {
        return mAssembly;
    }

    // 0x82A5F078
    const rw::physics::Assembly *GetAssembly() const
    {
        return mAssembly;
    }

    // 0x82A5F088
    rw::physics::AssemblyDefinition *GetAssemblyDefinition()
    {
        return mAssemblyDefinition;
    }

    // 0x82A5F098
    const rw::physics::AssemblyDefinition *GetAssemblyDefinition() const
    {
        return mAssemblyDefinition;
    }

    // 0x82D04F58
    bool IsRemovableOnReset() const
    {
        return !mRemainOnReset;
    }

    // 0x82D04F70
    void SetIsland(Island *island)
    {
        mIsland = island;
    }

    // 0x82AC7C28
    Island *GetIsland()
    {
        return mIsland;
    }

    // 0x82D6E9B0
    const Island *GetIsland() const
    {
        return mIsland;
    }

    void RemoveFromIsland();

    // 0x82AC7C38
    bool IsInWorld() const
    {
        return mIsland != NULL;
    }

    // 0x82AC7C58
    void PersistOnReset()
    {
        mRemainOnReset = true;
    }

    // 0x82A5F0A8
    void DontDeleteVolume()
    {
        mOwnsVolume = false;
    }

    // 0x82A5F0B8
    void DontDeleteAssemblyDefinition()
    {
        mOwnsAssemblyDefinition = false;
    }

    // 0x82AC7C68
    void RegisterOwnerEntity(Sk8::Entity *pOwner)
    {
        mpOwner = pOwner;
    }

    // 0x82AC7C78
    Sk8::Entity *GetOwnerEntity()
    {
        return mpOwner;
    }

    // 0x82A5F0C8
    const Sk8::Entity *GetOwnerEntity() const
    {
        return mpOwner;
    }

    // 0x82A64138
    virtual void GetContacts(const eastl::fixed_vector<ContactInfo,16,1,eastl::allocator> &contactSpyList)
    {
    }

    // 0x82A64140
    virtual void OnPhantomCollision(const Body::CollisionInfo &collision)
    {
    }

    // 0x82A659A0
    virtual bool FilterPhantomCollision(const Body *other)
    {
        return false;
    }

    // 0x82A64148
    virtual bool IsOnGround() const
    {
        return false;
    }
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_PHYSICSBODY_H
