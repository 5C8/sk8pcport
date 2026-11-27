// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::PhotoMissionBackEnd: the photo mission back end (failure reason, current photo key, boundary state
/// and the end-of-mission options).

#include "be_photomission.h"

#include "be_missionmanager.h"
#include "challenge/progressionmanager.h"
#include "challenge/sk8challengesystem.h"
#include "fe/fe.h"

namespace Sk8 {
namespace BE {

#line 13
// 0x83890690
PhotoMissionBackEnd::PhotoMissionBackEnd() : BaseMissionBackEnd(Sk8::Challenge::eChallengeTypes_Photo)
{
    mPhotoMissionFailedState = ePhotoMissionFailed_Unknown;


    AddEndMissionOption(eSk8BEEndMissionOptions_Continue);
    AddEndMissionOption(eSk8BEEndMissionOptions_ViewPhotos);
    AddEndMissionOption(eSk8BEEndMissionOptions_Retry);

    mCurrentPhoto = 0;
    mCurrentBoundaryState = 0;
    mSessionMarkerOverride = false;

    Reset();
}

// 0x83890730
PhotoMissionBackEnd::~PhotoMissionBackEnd()
{
}

// 0x83890768
void PhotoMissionBackEnd::Init()
{
}

// 0x83890770
void PhotoMissionBackEnd::Purge()
{
}

// 0x83890778
void PhotoMissionBackEnd::Reset()
{
    mObjectiveCount = 0;
    GetObjective(0).SetObjectiveCurrentValue(0);
}

// 0x838907B8
void PhotoMissionBackEnd::Restart()
{
    GrabDataFromDatabase();
}

// 0x838907F0
void PhotoMissionBackEnd::SetFailedResult(PhotoMissionBackEnd::ePhotoMissionFailed state)
{
    mPhotoMissionFailedState = state;
}

// 0x83890808
PhotoMissionBackEnd::ePhotoMissionFailed PhotoMissionBackEnd::GetFailedResult()
{
    return mPhotoMissionFailedState;
}
/// The localizer label of the failure reason.
// 0x83890818
const char *PhotoMissionBackEnd::GetFailedText()
{
    PhotoMissionBackEnd::ePhotoMissionFailed state = GetFailedResult();

    const char *pText = "#Unknown State";

    switch (state)
    {
        case ePhotoMissionFailed_Bailed:
        {
            pText = "ID_MISSION_PHOTO_CHALLENGE_FAILED_BAILED";
        }
        break;

        // Every missed goal shows the common text.
        case ePhotoMissionFailed_DidntGrindRail:
        case ePhotoMissionFailed_DidntClearWishbone:
        case ePhotoMissionFailed_NotEnoughPoints:
        {
            pText = "ID_CHALLENGE_COMMON_FAILED_TO_COMPLETE";
        }
        break;

        default:
            break;
    }

    return pText;
}
// 0x838908A0
void PhotoMissionBackEnd::GrabDataFromDatabase()
{
    Reset();


    unsigned __int64 photoKey = MissionBackEndManager::GetActiveMissionKey();

    ChallengeRuntime::cActivity *pPhotoActivity = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetActivityManager().GetChallenge(photoKey);
    XCORE_ASSERT(pPhotoActivity);



    PrepareObjectives(pPhotoActivity);


    ResetMissionOptions();
}
// 0x83890940
unsigned __int64 PhotoMissionBackEnd::GetCurrentPhoto()
{
    return mCurrentPhoto;
}
// 0x83890950
void PhotoMissionBackEnd::SetCurrentPhoto(unsigned __int64 newKey)
{
    mCurrentPhoto = newKey;
}
// 0x83890968
int PhotoMissionBackEnd::GetBoundaryState()
{
    return mCurrentBoundaryState;
}
// 0x83890978
void PhotoMissionBackEnd::SetBoundaryState(int intNewState)
{
    mCurrentBoundaryState = intNewState;
}
// 0x83890990
bool PhotoMissionBackEnd::IsSessionMarkerOverrideSet()
{
    return mSessionMarkerOverride;
}
// 0x838909A0
void PhotoMissionBackEnd::SetSessionMarkerOverride(bool boolValue)
{
    mSessionMarkerOverride = boolValue;
}
// 0x838909B8
void PhotoMissionBackEnd::SetWinState(bool bEnable)
{
    mbWinState = bEnable;

    ResetMissionOptions();
    if (bEnable)
    {
        unsigned __int64 photoKey = MissionBackEndManager::GetActiveMissionKey();

        // A coverage moment shot for the first time: view the photos (the demo's in the downloadable demo).
        if (SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().IsChallengeCoverageMoment(photoKey) && !SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> >::Get().IsChallengeCompleted(photoKey))
        {
            if (!kbEnableDownloadableDEMO)
                AddEndMissionOption(eSk8BEEndMissionOptions_ViewPhotos);
            else
                AddEndMissionOption(eSk8BEEndMissionOptions_ViewDemoPhotos);

            AddEndMissionOption(eSk8BEEndMissionOptions_Retry);
        }
        else
        {
            AddEndMissionOption(eSk8BEEndMissionOptions_Continue);
            AddEndMissionOption(eSk8BEEndMissionOptions_ViewDemoPhotos);
            AddEndMissionOption(eSk8BEEndMissionOptions_Retry);
        }
    }
    else
    {
        AddEndMissionOption(eSk8BEEndMissionOptions_Retry);
        AddEndMissionOption(eSk8BEEndMissionOptions_ViewReplay);
        AddEndMissionOption(eSk8BEEndMissionOptions_Quit);
    }
}

} // namespace BE
} // namespace Sk8
