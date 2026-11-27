// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Challenge::ChallengeRealTimeStatsManager: real-time statistics of a running challenge.

#include "challengerealtimestatsmanager.h"

#include "ai/skater/aiskatermanager.h"
#include "be/missions/be_followmemission.h"
#include "be/missions/be_missionmanager.h"

namespace Sk8 {
namespace Challenge {

/**
  \brief While switched on, hands the separation distance of the two chosen actors to the follow-me
         mission.
*/
// 0x829F7068
void ChallengeRealTimeStatsManager::Update()
{
    if (mContinuouslyGetSeparationDistance)
    {
        const float distance = mActorDistanceSeparationModule.GetActorSeparationDistance(mDistanceActorOneID, mDistanceActorTwoID);

        // -1 means one of the actors does not exist: keep the last distance
        if (distance > -0.01f)
            Sk8::BE::MissionBackEndManager::GetFollowMeMission()->SetDistance(distance);
    }
}

} // namespace Challenge
} // namespace Sk8
