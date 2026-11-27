// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Challenge::ActorSeparationDistanceModule: distance between two challenge actors.

#include "actorseparationdistancemodule.h"

#include "ai/skater/aiskatermanager.h"

namespace Sk8 {
namespace Challenge {

// 0x829E7B68
ActorSeparationDistanceModule::ActorSeparationDistanceModule()
{
}

/**
  \brief Measures the distance between two skaters.
  \param actorOneID  The first skater's ID.
  \param actorTwoID  The second skater's ID.
  \return            The distance, -1 when one of the skaters does not exist.
*/
// 0x829F1AD8
float ActorSeparationDistanceModule::GetActorSeparationDistance(int actorOneID, int actorTwoID)
{
    return SingletonHolder<Sk8::AI::AISkaterManager, DynamicMemorySingletonTypeTraits<Sk8::AI::AISkaterManager> >::Get().GetDistanceBetweenSkaters(actorOneID, actorTwoID);
}

} // namespace Challenge
} // namespace Sk8
