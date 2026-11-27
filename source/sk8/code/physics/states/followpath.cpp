// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysState_FollowPath: moves the skateboard along a path without colliding it with the world geometry.
#include "followpath.h"

#include "physics/privatephysdata.h"
#include "physics/skateboard/physicsskateboard.h"
#include "physics/skeleton/physicsskeleton.h"
#include "physics/systems/physicsreckoning.h"
#include "scaffold/util/singletonholder.h"
#include "util/globalattributecollection.h"

namespace Sk8 {
namespace Physics {

/**
  \brief Nothing to set up when the state starts.
*/
// 0x82DBE940
void PhysState_FollowPath::Enter()
{
}

/**
  \brief Nothing to tear down when the state ends.
*/
// 0x82DBE948
void PhysState_FollowPath::Exit()
{
}

/**
  \brief Moves the board along the path, then updates the ground states (flat ground: the Y axis is the
         ground normal), the skeleton and the skateboard's physics error.
*/
// 0x82DC2A58
void PhysState_FollowPath::Update()
{
    GetSkateboard()->FollowPath_NoGeometry();
    GetReckoning()->UpdateGroundStates(rw::math::vpu::GetVector3_YAxis(), GetProcessedPhysIn()->mDynamicUpVector, GetProcessedPhysIn()->mDeckTransform.zAxis);
    GetSkeleton()->UpdateGroundSkateboard(GetProcessedPhysIn());
    GetSkateboard()->UpdatePhysicsError();
}

/**
  \brief Steers the board along the AI path when the AI input asks for an adjustment.
*/
// 0x82DCAB28
void PhysState_FollowPath::UpdatePostPhysics()
{
    if (GetProcessedPhysIn()->mAIPhysicsInput.mDoAIAdjust)
    {
        GetSkateboard()->UpdateAIPathFollowing(SingletonHolder<Sk8::GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<Sk8::GlobalAttributeCollection> >::Get().physics_ai_default);
    }
}

/**
  \brief Predicts the deck as the base state does.
  \return The predicted deck transform.
*/
// 0x82DC2AE8
rw::math::vpu::Matrix44Affine PhysState_FollowPath::PredictFutureOfDeck() const
{
    return PhysicsState::PredictFutureOfDeck();
}

} // namespace Physics
} // namespace Sk8
