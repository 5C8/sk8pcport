// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Collision of a living world entity (pedestrians, vehicles): its world and skater collision bodies and the
/// recovery state after a collision.

#ifndef LIVINGWORLD_COLLISION_LIVINGWORLDCOLLISION_H
#define LIVINGWORLD_COLLISION_LIVINGWORLDCOLLISION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "livingworld/model/lwmodel.h"     // LWModel, eLOSimType (livingworld/datatypes.h)
#include "EASTL/fixed_vector.h"
#include "EASTL/intrusive_ptr.h"
#include "EASTL/vector.h"
#include "rw/math/vpu/matrix44affine.h"
#include "rw/math/vpu/vector3.h"
#include "entity/aigraph.h"
namespace Sk8 {
namespace Debug {

class DebugOverlay;

} // namespace Debug

class ILivingEntity;

namespace Physics {

class Island;

} // namespace Physics

namespace LivingWorld {

class cLivingWorldCollisionBody;

/// Collision of a living world entity: the model's world (high LOD) and skater collision bodies, added to and removed
/// from the physics island as the entity switches simulation level, the colliding and recovery flags, and debug
/// drawing. The base implementation has no body parts; the derived entity collisions override the part functions.
class cLivingWorldCollision
{
    typedef eastl::fixed_vector<rw::math::vpu::Matrix44Affine,4,0,eastl::allocator> tPartTransformsVector;
    typedef eastl::fixed_vector<float,4,0,eastl::allocator> tPartMassesVector;
    unsigned int NumRecoveryAttempts;
    bool RequiredToBeginColliding;
    bool ForcedToRecover;
    bool Colliding;
    bool CollidingWithSkater;
    eastl::intrusive_ptr<LWModel> LivingWorldModel;
    cLivingWorldCollisionBody *WorldCollisionBodyHiLOD;
    cLivingWorldCollisionBody *SkaterCollisionBody;

public:
    cLivingWorldCollision();

    virtual ~cLivingWorldCollision();

    unsigned int GetNumRecoveryAttempts() const
    {
        return NumRecoveryAttempts;
    }

    void SetNumRecoveryAttempts(unsigned int numRecoveryAttempts)
    {
        NumRecoveryAttempts = numRecoveryAttempts;
    }

    bool IsRequiredToBeginColliding() const
    {
        return RequiredToBeginColliding;
    }

    void SetRequiredToBeginColliding(bool beginColliding)
    {
        RequiredToBeginColliding = beginColliding;
    }

    bool IsForcedToRecover() const
    {
        return ForcedToRecover;
    }

    void ForceToRecover(bool forceRecover)
    {
        ForcedToRecover = forceRecover;
    }

    bool IsCollidingWithSkater() const
    {
        return CollidingWithSkater;
    }

    void SetCollidingWithSkater(bool collidingWithSkater)
    {
        CollidingWithSkater = collidingWithSkater;
    }

    bool IsColliding() const
    {
        return Colliding;
    }

    void SetColliding(bool colliding)
    {
        Colliding = colliding;
    }

    virtual bool IsWorldCollisionBodyPartColliding(int partIndex) const
    {
        return false;
    }

    virtual void SetWorldCollisionBodyPartColliding(int partIndex, bool colliding)
    {
    }

    virtual void SetAllWorldCollisionBodyPartsColliding(bool colliding)
    {
    }

    virtual bool IsSkaterCollisionBodyPartColliding(int partIndex) const
    {
        return false;
    }

    virtual void SetSkaterCollisionBodyPartColliding(int partIndex, bool colliding)
    {
    }

    virtual void SetAllSkaterCollisionBodyPartsColliding(bool colliding)
    {
    }

    virtual cLivingWorldCollisionBody *GetWorldCollisionBodyHiLOD()
    {
        return WorldCollisionBodyHiLOD;
    }

    virtual const cLivingWorldCollisionBody *GetWorldCollisionBodyHiLOD() const
    {
        return WorldCollisionBodyHiLOD;
    }

    virtual cLivingWorldCollisionBody *GetSkaterCollisionBody()
    {
        return SkaterCollisionBody;
    }

    virtual const cLivingWorldCollisionBody *GetSkaterCollisionBody() const
    {
        return SkaterCollisionBody;
    }

    virtual void SetWorldCollisionBodyHiLOD(cLivingWorldCollisionBody *worldCollisionBody)
    {
        WorldCollisionBodyHiLOD = worldCollisionBody;
    }

    virtual void SetSkaterCollisionBody(cLivingWorldCollisionBody *skaterCollisionBody)
    {
        SkaterCollisionBody = skaterCollisionBody;
    }

    void SetLivingWorldModel(LWModel *model)
    {
        LivingWorldModel = model;
    }

    const LWModel *GetLivingWorldModel() const
    {
        return LivingWorldModel.get();
    }

    virtual void InitCollisionBodies(Sk8::ILivingEntity *entity)
    {
    }

    virtual void AddWorldCollisionBodyToWorld(Sk8::Physics::Island &island, const eastl::fixed_vector<rw::math::vpu::Matrix44Affine,4,0,eastl::allocator> &partTransforms);

    virtual void AddSkaterCollisionBodyToWorld(Sk8::Physics::Island &island, const eastl::fixed_vector<rw::math::vpu::Matrix44Affine,4,0,eastl::allocator> &partTransforms);

    virtual void RemoveWorldCollisionBodyFromWorld();

    virtual void RemoveSkaterCollisionBodyFromWorld();

    virtual void UpdateCollisions(const float dT, Sk8::ILivingEntity *pEntity);

    virtual void UpdateWorldCollisionBody(float dT, const eastl::fixed_vector<rw::math::vpu::Matrix44Affine,4,0,eastl::allocator> &partTransforms);

    virtual void UpdateSkaterCollisionBody(float dT, const eastl::fixed_vector<rw::math::vpu::Matrix44Affine,4,0,eastl::allocator> &partTransforms);

    virtual rw::math::vpu::Vector3 GetCollisionBodyShiftAmount(const rw::math::vpu::Vector3 &upVector);

private:
    void UpdateCollisionBodyPartsFromTransform(float dT, cLivingWorldCollisionBody *collisionBody, const eastl::fixed_vector<rw::math::vpu::Matrix44Affine,4,0,eastl::allocator> &partTransforms);

public:
    virtual bool DoWorldCollisions()
    {
        return false;
    }

    virtual bool DoWorldCollisionsOnlyInHiFi()
    {
        return false;
    }

    virtual bool DoSkaterCollisions()
    {
        return false;
    }

    void CollisionDebugDraw(Sk8::Debug::DebugOverlay &debugOverlay);

private:
    virtual void FillWorldCollisionVisibility(eastl::vector<bool,eastl::allocator> &visibility)
    {
    }

    virtual void FillSkaterCollisionVisibility(eastl::vector<bool,eastl::allocator> &visibility)
    {
    }

    virtual void FillWorldCollisionMasses(eastl::fixed_vector<float,4,0,eastl::allocator> &masses)
    {
    }

    virtual void FillSkaterCollisionMasses(eastl::fixed_vector<float,4,0,eastl::allocator> &masses)
    {
    }

    void DebugDrawWorldCollisionBody(Sk8::Debug::DebugOverlay &debugOverlay);

    void DebugDrawSkaterCollisionBody(Sk8::Debug::DebugOverlay &debugOverlay);

public:
    bool OnLOSimFrameRateSwitch(eLOSimType fromType, eLOSimType toType, Sk8::Physics::Island &island, Sk8::ILivingEntity *pEntity);
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_COLLISION_LIVINGWORLDCOLLISION_H
