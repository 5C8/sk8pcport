// glue/ob_physicsstate.cpp - the mod's PhysicsState base (glue/ob_physicsstate.h).

#include "glue/port_prelude.h"
#include "glue/ob_views.h"

namespace Sk8 {
namespace OB {
namespace Physics {

// sk83 PhysicsState ctor (decomp iphysicsstate.cpp): the Skate 1 base gets the Skate 1 objects behind the views.
PhysicsState::PhysicsState(ProcessedPhysIn *input, Skateboard *skateboard, Skeleton *skeleton, const PhysicsSystems &physicsSystems)
    : ::Sk8::Physics::PhysicsState(S1Of(input), physicsSystems.mReckoning, S1Of(skateboard), S1Of(skeleton),
                                   S1Of(physicsSystems.mWipeout), physicsSystems.mTrajectorySelector),
      mSkateboardOB(skateboard),
      mSkeletonOB(skeleton),
      mWipeoutOB(physicsSystems.mWipeout),
      mProcessedPhysInOB(input),
      mReckoningS1(physicsSystems.mReckoning),
      mTrajectorySelectorS1(physicsSystems.mTrajectorySelector),
      mSkeletonController(physicsSystems.mSkeletonController)
{
}

// sk83 PhysicsState::GetPhysicsCategory: the mod's states are category 800 (OFFBOARD), the rest is Skate 1's.
ePhysicsCategory PhysicsState::GetPhysicsCategory(const ePhysicsState s)
{
    if (s >= 800 && s <= 803)
        return PHYSICS_CATEGORY_OFFBOARD;
    return ::Sk8::Physics::PhysicsState::GetPhysicsCategory(s);
}

} // namespace Physics
} // namespace OB
} // namespace Sk8
