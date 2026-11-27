// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Body: a named rw::physics assembly the game simulates in an island (position, velocity, forces, drag).
#include "physicsbody.h"

#include "debug/debugoverlay.h"
#include "physics/physicsisland.h"
#include "rw/physics/assembly.h"
#include "rw/physics/assemblydefinition.h"
#include "rw/physics/inertia.h"
#include "rw/physics/part.h"
#include "rw/physics/rigidbodymethods.h"
#include "rw/physics/world.h"
#include "scaffold/singletons/thexallocator.h"
#include <EASTL/set.h>

namespace Sk8 {
namespace Physics {

/// Frees the assembly, and the assembly definition and its volumes when the body owns them.
// 0x82D36980
Body::~Body()
{
    XCORE_ASSERT(mIsland == NULL);

    rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Physics);

    XCORE_ASSERT(mAssembly);
    allocator.Free(rw::Resource(mAssembly));

    if (mAssemblyDefinition != NULL && mOwnsAssemblyDefinition)
    {
        const unsigned int numParts = mAssemblyDefinition->GetNumParts();

        // Parts may share a volume: collect each one once, so each is freed once.
        eastl::set<rw::collision::Volume *> volumes;
        if (mOwnsVolume)
        {
            for (unsigned int partIndex = 0; partIndex < numParts; ++partIndex)
            {
                volumes.insert(mAssemblyDefinition->PartDef(partIndex).GetVolume());
            }
        }

        allocator.Free(rw::Resource(mAssemblyDefinition));

        if (mOwnsVolume)
        {
            for (eastl::set<rw::collision::Volume *>::iterator it = volumes.begin(); it != volumes.end(); ++it)
            {
                allocator.Free(rw::Resource(*it));
            }
        }
    }
}

/**
  \brief Tells the island's world the assembly moved, so its collision data is rebuilt.
*/
// 0x82D04FF0
void Body::SetDirty()
{
    if (mIsland != NULL)
    {
        mIsland->GetRWPhysicsWorld()->SetAssemblyDirty(*mAssembly, 1);
    }
}

/**
  \brief Removes the body from its island, if it is in one.
*/
// 0x82D42810
void Body::RemoveFromIsland()
{
    if (mIsland != NULL)
    {
        mIsland->RemoveBody(this);
    }
}

// 0x82D116C0
rw::math::vpu::Matrix44Affine Body::GetPosition(unsigned int partNumber) const
{
    return mAssembly->Part(partNumber).GetTransform();
}

/// Gets the linear velocity of one part.
// 0x82D11720
rw::math::vpu::Vector3 Body::GetVelocity(unsigned int partNumber) const
{
    const rw::physics::RigidBody *rigidBody = mAssembly->Part(partNumber).GetBody();
    if (rigidBody != NULL)
    {
        return rigidBody->GetVelocity();
    }
    return rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
}

/// Moves one part to a position, keeping its orientation (wakes it when it is in an island).
// 0x82D36C50
void Body::SetPosition(const rw::math::vpu::Vector3 &pos, unsigned int partNumber)
{
    rw::math::vpu::Matrix44Affine mtx = mAssembly->Part(partNumber).GetTransform();
    mtx.wAxis = pos;
    if (mIsland != NULL)
    {
        mAssembly->Part(partNumber).Activate();
    }
    mAssembly->Part(partNumber).SetTransform(mtx);
}

/// Sets the transform of one part (wakes it when it is in an island).
// 0x82D2DE88
void Body::SetPosition(const rw::math::vpu::Matrix44Affine &pos, unsigned int partNumber)
{
    if (mIsland != NULL)
    {
        mAssembly->Part(partNumber).Activate();
    }
    mAssembly->Part(partNumber).SetTransform(pos);
}

/// Sets the linear velocity of one part (wakes it when it is in an island).
// 0x82D117E8
void Body::SetVelocity(const rw::math::vpu::Vector3 &vel, unsigned int partNumber)
{
    if (mIsland != NULL)
    {
        mAssembly->Part(partNumber).Activate();
    }
    rw::physics::RigidBody *rigidBody = mAssembly->Part(partNumber).GetBody();
    if (rigidBody != NULL)
    {
        rigidBody->SetVelocity(vel);
    }
}

/// Gets the simulation state of one part.
// 0x82D118A0
rw::physics::BodyState Body::GetState(unsigned int partNumber) const
{
    const rw::physics::RigidBody *rigidBody = mAssembly->Part(partNumber).GetBody();
    if (rigidBody != NULL)
    {
        return static_cast<rw::physics::BodyState>(rigidBody->GetState() & rw::physics::STATE_FILTER);
    }
    return rw::physics::BS_FORCE_ENUM_SIZE;
}

/// Draws the collision volume of every part.
// 0x82D11908
void Body::DebugDraw(Sk8::Debug::DebugOverlay &overlay, const xcore::tRGBA &colour)
{
    if (mAssembly != NULL)
    {
        for (unsigned int partIndex = 0; partIndex < mAssembly->GetNumParts(); ++partIndex)
        {
            const rw::physics::Part &part = mAssembly->Part(partIndex);
            const rw::collision::Volume *volume = part.GetVolume();
            if (volume != NULL)
            {
                overlay.DrawPhysicsVolume(part.GetTransform(), *volume, colour, colour, 1);
            }
        }
    }
}

/// Draws the collision volume of every part the visibility vector selects.
// 0x82D119E0
void Body::DebugDraw(Sk8::Debug::DebugOverlay &overlay, const xcore::tRGBA &colour, const eastl::vector<bool,eastl::allocator> &visibility)
{
    if (mAssembly != NULL)
    {
        for (unsigned int partIndex = 0; partIndex < mAssembly->GetNumParts(); ++partIndex)
        {
            if (visibility[partIndex] == true)
            {
                const rw::physics::Part &part = mAssembly->Part(partIndex);
                const rw::collision::Volume *volume = part.GetVolume();
                if (volume != NULL)
                {
                    overlay.DrawPhysicsVolume(part.GetTransform(), *volume, colour, colour, 1);
                }
            }
        }
    }
}

/**
  \brief Adds a force to one part for the next step (wakes it when it is in an island).
  \param force       The force.
  \param inputSpace  The space it is given in.
  \param partNumber  The part.
*/
// 0x82D2DEF0
void Body::AddForce(const rw::math::vpu::Vector3 &force, rw::physics::InputSpace inputSpace, unsigned int partNumber)
{
    if (mIsland != NULL)
    {
        mAssembly->Part(partNumber).Activate();
    }
    mAssembly->Part(partNumber).GetBody()->AddForce(force, inputSpace);
}

/**
  \brief Sets the linear drag of one part, or of every part.
  \param linearDrag  The drag.
  \param index       The part, -1 for all.
*/
// 0x82D11B00
void Body::SetLinearDrag(float linearDrag, int index)
{
    XCORE_ASSERT(index < (static_cast<int>(mAssembly->GetNumParts())));
    if (index == -1)
    {
        const unsigned int numParts = mAssembly->GetNumParts();
        for (unsigned int partIndex = 0; partIndex < numParts; ++partIndex)
        {
            mAssembly->Part(partIndex).GetBody()->GetInertia()->SetLinearDrag(linearDrag);
        }
    }
    else
    {
        mAssembly->Part(index).GetBody()->GetInertia()->SetLinearDrag(linearDrag);
    }
}

/**
  \brief Sets the angular drag of one part, or of every part.
  \param angularDrag  The drag.
  \param index        The part, -1 for all.
  \note               The parts must have bodies (be in the simulation); index is
                      asserted to be below the part count.
*/
// 0x82D11BF0
void Body::SetAngularDrag(float angularDrag, int index)
{
    XCORE_ASSERT(index < (static_cast<int>(mAssembly->GetNumParts())));
    if (index == -1)
    {
        const unsigned int numParts = mAssembly->GetNumParts();
        for (unsigned int partIndex = 0; partIndex < numParts; ++partIndex)
        {
            mAssembly->Part(partIndex).GetBody()->GetInertia()->SetAngularDrag(angularDrag);
        }
    }
    else
    {
        mAssembly->Part(index).GetBody()->GetInertia()->SetAngularDrag(angularDrag);
    }
}

} // namespace Physics
} // namespace Sk8
