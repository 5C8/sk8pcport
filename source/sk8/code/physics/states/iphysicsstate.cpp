// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysicsState: the base of the skater physics states (construction, deck prediction, state categories).
#include "iphysicsstate.h"

#include "physics/privatephysdata.h"
#include "physics/skateboard/physicsskateboard.h"
#include "physics/skeleton/physicsskeleton.h"
#include "physics/systems/physicsreckoning.h"
#include "physics/systems/physicstrajectoryselector.h"
#include "physics/systems/physicswipeout.h"

namespace Sk8 {
namespace Physics {

/**
  \brief Creates a state working on the given shared physics parts.
  \param input               The processed physics input.
  \param reckoning           The reckoning.
  \param skateboard          The skateboard.
  \param skeleton            The skeleton.
  \param wipeout             The wipeout detection.
  \param trajectorySelector  The trajectory selector.
*/
// 0x82DBDE28
PhysicsState::PhysicsState(ProcessedPhysIn *input, Reckoning *reckoning, Skateboard *skateboard, Skeleton *skeleton, Wipeout *wipeout, TrajectorySelector *trajectorySelector)
    : mSkateboard(skateboard)
    , mSkeleton(skeleton)
    , mWipeout(wipeout)
    , mProcessedPhysIn(input)
    , mReckoning(reckoning)
    , mTrajectorySelector(trajectorySelector)
{
}

/**
  \brief Predicts where the deck will be after this step: its transform moved by its velocity.
  \return The predicted deck transform.
*/
// 0x82DBF0B0
rw::math::vpu::Matrix44Affine PhysicsState::PredictFutureOfDeck() const
{
    rw::math::vpu::Matrix44Affine prediction = GetSkateboard()->GetTransform();
    prediction.wAxis += GetSkateboard()->GetDeckVelocity() * GetProcessedPhysIn()->mTimeDelta;
    return prediction;
}

/**
  \brief The category (ground, air, wipeout, grind, other) of a state: the states are numbered by category in
         hundreds.
  \param state  The state.
  \return       Its category.
*/
// 0x82DBDE60
#line 56
ePhysicsCategory PhysicsState::GetPhysicsCategory(const ePhysicsState state)
{ SK8_MOD_offboard(if (Mods::OffBoard::IsModState(state)) return static_cast<ePhysicsCategory>(Mods::OffBoard::kCategory);)  // MOD(offboard):
    // Each category starts at its own hundred of state numbers (ePhysicsCategory).
    XCORE_ASSERT((state > PHYSICS_STATE_INVALID - 1) && (state < PHYSICS_STATE_UPPER_LIMIT));

    if (state >= PHYSICS_CATEGORY_OTHER)
    {
        return PHYSICS_CATEGORY_OTHER;
    }
    if (state >= PHYSICS_CATEGORY_GRIND)
    {
        return PHYSICS_CATEGORY_GRIND;
    }
    if (state >= PHYSICS_CATEGORY_WIPEOUT)
    {
        return PHYSICS_CATEGORY_WIPEOUT;
    }
    if (state >= PHYSICS_CATEGORY_AIR)
    {
        return PHYSICS_CATEGORY_AIR;
    }
    if (state >= PHYSICS_CATEGORY_GROUND)
    {
        return PHYSICS_CATEGORY_GROUND;
    }
    return PHYSICS_CATEGORY_INVALID;
}

} // namespace Physics
} // namespace Sk8
