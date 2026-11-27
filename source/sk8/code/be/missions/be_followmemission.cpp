// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::FollowMeMissionBackEnd: the follow-the-leader mission back end (distance to the leader
/// and the distance at which the mission fails).

#include "be_followmemission.h"

#include "be_missionmanager.h"
#include "challenge/sk8challengesystem.h"

namespace Sk8 {
namespace BE {

#line 11
// 0x838958B0
FollowMeMissionBackEnd::FollowMeMissionBackEnd() : BaseMissionBackEnd(Sk8::Challenge::eChallengeTypes_Follow)
{
    mDistance = 0.0f;
    mMinDistance = 1;
    mMaxDistance = 1;

    AddEndMissionOption(eSk8BEEndMissionOptions_Continue);
    AddEndMissionOption(eSk8BEEndMissionOptions_Retry);

    Init();

    Reset();
}
// 0x83895988
FollowMeMissionBackEnd::~FollowMeMissionBackEnd() { }

// 0x838959D8
const float FollowMeMissionBackEnd::GetDistance() const
{
    return mDistance;
}
// 0x838959E8
void FollowMeMissionBackEnd::Init()
{
    mDistance = 0.0f;
}
// 0x83895A08
void FollowMeMissionBackEnd::GrabDataFromDatabase()
{
    Reset();

    unsigned __int64 key = MissionBackEndManager::GetActiveMissionKey();

    ChallengeRuntime::cActivity *pFollowActivity = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetActivityManager().GetChallenge(key);
    XCORE_ASSERT(pFollowActivity);

    PrepareObjectives(pFollowActivity);
    mMaxDistance = pFollowActivity->FollowTheLeaderFailureDistance();
}
// 0x83895AB8
void FollowMeMissionBackEnd::GrabUpdatingDataFromDatabase()
{
}
// 0x83895AC0
const int FollowMeMissionBackEnd::GetMaxDistance() const
{
    return mMaxDistance;
}

} // namespace BE
} // namespace Sk8
