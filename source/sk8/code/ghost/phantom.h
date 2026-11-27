// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Phantom: the physics stand-ins (skeleton, skateboard) of a ghost skater.

#ifndef GHOST_PHANTOM_H
#define GHOST_PHANTOM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "physics/physicsbody.h"
#include "rw/physics/assemblydefinition.h"
#include "util/Inventory.h"
#include "physics/output/data/physout_skateboardmotion.h"
namespace Sk8 {

class Ghost;

/// A physics body standing in for part of a ghost's skater (its skeleton or skateboard): it follows
/// the simulated actor's body and reports the collisions of other bodies with it to the ghost.
class Phantom : public Physics::Body
{
protected:
    Inventory::Ref<rw::physics::AssemblyDefinition> mDefinition;
private:
    Ghost *mGhost;

public:
    Phantom(Ghost *ghost, const char *name);

    virtual ~Phantom();

    // 0x82A5F0F8
    Ghost *GetGhost() const
    {
        return mGhost;
    }

    void Init();

    void Update();

    virtual void InitDefinition() = 0;

    virtual const Physics::Body *GetPhantomBody() = 0;

    virtual void UpdateFromSimulation() = 0;

    virtual bool FilterPhantomCollision(const Physics::Body *other);
};

/// The phantom of the ghost skater's skeleton (ragdoll parts).
class PhantomSkeleton : public Phantom
{
public:
    // 0x82A662D0
    PhantomSkeleton(Ghost *ghost)
    : Phantom(ghost, "PhantomSkeleton")
    {
    }

protected:
    virtual void OnPhantomCollision(const Physics::Body::CollisionInfo &collision);

    virtual void UpdateFromSimulation();

    virtual void InitDefinition();

    virtual const Physics::Body *GetPhantomBody();
};

/// The phantom of the ghost skater's skateboard.
class PhantomSkateboard : public Phantom
{
public:
    // 0x82A663B8
    PhantomSkateboard(Ghost *ghost)
    : Phantom(ghost, "PhantomSkateboard")
    {
    }

protected:
    virtual void OnPhantomCollision(const Physics::Body::CollisionInfo &collision);

    virtual void UpdateFromSimulation();

    virtual void InitDefinition();

    virtual const Physics::Body *GetPhantomBody();
};

} // namespace Sk8

#endif // GHOST_PHANTOM_H
