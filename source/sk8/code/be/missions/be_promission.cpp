// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::ProMissionBackEnd: the pro challenge mission back end (completion of the pro's objectives, the
/// current pro key, boundary state and session marker override).

#include "be_promission.h"

#include "be_missionmanager.h"
#include "challenge/sk8challengesystem.h"

namespace Sk8 {
namespace BE {

#line 14
// 0x838988F0
ProMissionBackEnd::ProMissionBackEnd() : BaseMissionBackEnd(Sk8::Challenge::eChallengeTypes_Pro)
{


    AddEndMissionOption(eSk8BEEndMissionOptions_Continue);
    AddEndMissionOption(eSk8BEEndMissionOptions_Retry);

    mCurrentPro = 0;
    mCurrentBoundaryState = 0;
    mSessionMarkerOverride = false;

    Reset();
}

// 0x83898978
ProMissionBackEnd::~ProMissionBackEnd()
{
}

// 0x838989B0
void ProMissionBackEnd::Reset()
{
    mObjectiveCount = 0;
    GetObjective(0).SetObjectiveCurrentValue(0);
}

// 0x838989F0
void ProMissionBackEnd::Restart()
{
    GrabDataFromDatabase();
}

// 0x83898A28
void ProMissionBackEnd::GrabDataFromDatabase()
{
    Reset();

    unsigned __int64 proKey = MissionBackEndManager::GetActiveMissionKey();

    ChallengeRuntime::cActivity *pProActivity = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetActivityManager().GetChallenge(proKey);
    XCORE_ASSERT(pProActivity);

    PrepareObjectives(pProActivity);
}
// 0x83898AC0
void ProMissionBackEnd::ResetObjectiveValues()
{
    for (int i = 0; i < 3; i++)
        boolProObjectives[i] = false;
}
// 0x83898B08
void ProMissionBackEnd::SetObjectiveValue(int intIndex, bool boolValue)
{
    boolProObjectives[intIndex] = boolValue;
    SetObjectiveComplete(intIndex, boolValue);
}
// 0x83898B58
bool ProMissionBackEnd::GetObjectiveValue(int intIndex)
{
    return boolProObjectives[intIndex];
}
// 0x83898B78
void ProMissionBackEnd::SetTrickObjectives(bool boolValue)
{
    MarkAllTrickObjectives(boolValue);
}
// 0x83898BA8
void ProMissionBackEnd::SetObjectiveValueWithNumbers(int intIndex, int intValue, int intGoalValue)
{
    // Reached the goal (or nothing to count).
    bool boolValue = intValue >= intGoalValue || intValue == 0;

    // Both branches make the same call in the binary (kept).
    if (boolValue)
        SetProSpotObjective(intIndex, intValue, intGoalValue);
    else
        SetProSpotObjective(intIndex, intValue, intGoalValue);
}


// 0x83898C48
unsigned __int64 ProMissionBackEnd::GetCurrentPro()
{
    return mCurrentPro;
}
// 0x83898C58
void ProMissionBackEnd::SetCurrentPro(unsigned __int64 newKey)
{
    mCurrentPro = newKey;
}
// 0x83898C70
int ProMissionBackEnd::GetBoundaryState()
{
    return mCurrentBoundaryState;
}
// 0x83898C80
void ProMissionBackEnd::SetBoundaryState(int intNewState)
{
    mCurrentBoundaryState = intNewState;
}
// 0x83898C98
bool ProMissionBackEnd::IsSessionMarkerOverrideSet()
{
    return mSessionMarkerOverride;
}
// 0x83898CA8
void ProMissionBackEnd::SetSessionMarkerOverride(bool boolValue)
{
    mSessionMarkerOverride = boolValue;
}

} // namespace BE
} // namespace Sk8
