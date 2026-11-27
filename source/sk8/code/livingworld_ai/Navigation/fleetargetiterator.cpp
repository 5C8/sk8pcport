// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::FleeTargetIterator: a navigation target that takes a pedestrian out of the local
/// skater's way, to the side of the skater's path the pedestrian is on and ahead along it.

#include "fleetargetiterator.h"

#include "entity/actor.h"
#include "entity/SkaterManager.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_skeleton.h"
#include "physics/output/data/physout_systemreckoning.h"
#include "sim/sim.h"

namespace Sk8 {
namespace LivingWorld {

using rw::math::vpu::Vector3;
using rw::math::vpu::VecFloat;

// 0x82B8F408
FleeTargetIterator::FleeTargetIterator()
    : mTarget(0.0f, 0.0f, 0.0f)
{
}

// 0x82B7C690
FleeTargetIterator::~FleeTargetIterator()
{
}

// 0x82B7C6A8
rw::math::vpu::Vector3 FleeTargetIterator::GetTarget() const
{
    return mTarget;
}

/**
  \brief Moves the target 10 to the side of the local skater's heading the pedestrian is on, plus
         10 times the heading ahead.
  \param currentPosition  The pedestrian's position.
  \param deltaTime        Frame time (unused).
*/
// 0x82BB1FD8
void FleeTargetIterator::IncrementTarget(const rw::math::vpu::Vector3 &currentPosition, float deltaTime)
{
    static float maxSpeed = 1.8f;

    const Actor *skater = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetSkaterManager().GetLocal();
    const Vector3 skaterHeading = skater->GetPhysOut()->GetSystemReckoning()->GetHeadingVector();
    const Vector3 pos = skater->GetPhysOut()->GetSkeleton()->GetSkeletonHipsPos();

    // The plane through the skater's hips that contains the heading and the vertical.
    const Vector3 interimTarget = Normalize(Cross(skaterHeading, Vector3(0.0f, -1.0f, 0.0f)) * maxSpeed);
    const Vector3 planeNormal = Normalize(interimTarget);
    const VecFloat fleeDistance(10.0f);
    const Vector3 fleeOffset = interimTarget * fleeDistance;
    const VecFloat planeDistance = planeNormal.X() * pos.X() + planeNormal.Y() * pos.Y() + planeNormal.Z() * pos.Z();

    Vector3 target;
    if (Dot(currentPosition, planeNormal) - planeDistance > 0.0f)
        target = currentPosition + fleeOffset;
    else
        target = currentPosition - fleeOffset;

    mTarget = MultAdd(skaterHeading, fleeDistance, target);
}

// 0x82B7C6C0
bool FleeTargetIterator::CanProceedToTarget() const
{
    return true;
}

} // namespace LivingWorld
} // namespace Sk8
