// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::GrindMaterialsManager: switches the skateboard between its grind and normal physics materials.
#include "grindmaterials.h"

#include "physicstrajectoryselector.h"
#include "physics/collision/grindcollision.h"
#include "physics/privatephysdata.h"
#include "physics/skateboard/physicsskateboard.h"

namespace Sk8 {
namespace Physics {

/**
  \brief Constructor.
  \param processedPhysIn     The processed physics input.
  \param skateboard          The skateboard whose materials are switched.
  \param grindCollision      The grind collision (its nearby grind primitives).
  \param trajectorySelector  The trajectory selector (whether it targets a grind).
*/
// 0x82DCFD40
#line 27
GrindMaterialsManager::GrindMaterialsManager(ProcessedPhysIn *processedPhysIn, Skateboard *skateboard, GrindCollision *grindCollision, TrajectorySelector *trajectorySelector)
: mProcessedPhysIn(processedPhysIn),
  mSkateboard(skateboard),
  mGrindCollision(grindCollision),
  mTrajectorySelector(trajectorySelector),
  mWasTargetingGrind(false)
{
}

/**
  \brief Gives the skateboard its grind materials in the air near grinds, while grinding, and on the ground right
         after the trajectory selector targeted a grind; its normal materials otherwise. Nothing changes during a
         wipeout on the ground.
*/
// 0x82DCFD68
#line 32
void GrindMaterialsManager::Update()
{
    const ePhysicsState physicsState = mProcessedPhysIn->mPhysicsState;
    if (physicsState != PHYSICS_STATE_WIPEOUT_GROUND)
    {
        const ePhysicsCategory physicsCategory = mProcessedPhysIn->mPhysicsCategory;
        bool inAirNearGrinds = mGrindCollision->GetNearbyPrimitives().mNumResults > 0
                                     && (physicsState == PHYSICS_STATE_KNOWN_AIR || physicsState == PHYSICS_STATE_PHYSICS_AIR);
        bool isGrinding = physicsCategory == PHYSICS_CATEGORY_GRIND || physicsState == PHYSICS_STATE_NONSPECIFIC;
        bool landedTargetingGrind = physicsCategory == PHYSICS_CATEGORY_GROUND && mWasTargetingGrind;
        bool useGrindMaterials = inAirNearGrinds || isGrinding || landedTargetingGrind;
        mWasTargetingGrind = physicsState == PHYSICS_STATE_KNOWN_AIR && mTrajectorySelector->IsTargetingGrind();

        if (useGrindMaterials)
        {
            mSkateboard->SetMaterialsForGrind();
        }
        else
        {
            mSkateboard->RestoreMaterialsFromGrind();
        }
    }
}

} // namespace Physics
} // namespace Sk8
