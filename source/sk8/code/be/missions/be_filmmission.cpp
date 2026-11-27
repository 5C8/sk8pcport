// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::FilmMissionBackEnd: the film challenge mission back end (texts, failure reason, film
/// tutorial and the session marker a restart returns the player to).
#include "be_filmmission.h"

#include "be_missionmanager.h"
#include "challenge/sk8challengesystem.h"
#include "entity/actor.h"
#include "Localizer/localizer.hpp"
#include "main/flow/flowman.h"
#include "main/modules/gamemodule.h"
#include "main/sk8appman.h"
#include "rw/math/vpu/detail/matrix44affine_type_inline.h"

namespace Sk8 {
namespace BE {



// 0x8388FE78
FilmMissionBackEnd::FilmMissionBackEnd() : BaseMissionBackEnd(Sk8::Challenge::eChallengeTypes_Film)
{
    mbEndResult = false;
    mbInReplay = false;
    mFilmChallengeFailedState = eFilmMissionFailed_Unknown;
    mbTriggeredFilmTutorial = false;
    mObjectiveCount = 0;
    mTotalNumFilmMissions = 0;
    mSelectedFilmIndex = 0;
    mPointRequirement = 0;
    ResetMissionOptions();
    AddEndMissionOption(eSk8BEEndMissionOptions_Continue);
    AddEndMissionOption(eSk8BEEndMissionOptions_ViewReplay);
    AddEndMissionOption(eSk8BEEndMissionOptions_Retry);
}




// 0x8388FF50
FilmMissionBackEnd::~FilmMissionBackEnd()
{
}

// 0x8388FF88
void FilmMissionBackEnd::Init()
{
}

// 0x8388FF90
void FilmMissionBackEnd::Purge()
{
}

// 0x8388FF98
void FilmMissionBackEnd::SetSelectedFilmIndex(int selectedindex)
{
    mSelectedFilmIndex = selectedindex;
}

// 0x8388FFB0
int FilmMissionBackEnd::GetSelectedFilmIndex()
{
    return mSelectedFilmIndex;
}

// 0x8388FFC0
void FilmMissionBackEnd::SetFailedResult(FilmMissionBackEnd::eFilmMissionFailed state)
{
    mFilmChallengeFailedState = state;
}

// 0x8388FFD8
FilmMissionBackEnd::eFilmMissionFailed FilmMissionBackEnd::GetFailedResult()
{
    return mFilmChallengeFailedState;
}

// 0x8388FFE8
void FilmMissionBackEnd::SetFilmMissionKey(unsigned __int64 filmKey)
{
    mFilmMissionKey = filmKey;

    // The mission data comes from the new film challenge.
    GrabDataFromDatabase();
}

// 0x83890030
unsigned __int64 FilmMissionBackEnd::GetFilmMissionKey()
{
    return mFilmMissionKey;
}

// 0x83890040
const char *FilmMissionBackEnd::GetTitle()
{
    ChallengeRuntime::cActivity *pFilmActivity = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetActivityManager().GetChallenge(mFilmMissionKey);

    if (pFilmActivity)
        return pFilmActivity->Title();
    else
        return "#Bad Title";
}

// 0x838900C8
const char *FilmMissionBackEnd::GetDescription()
{
    ChallengeRuntime::cActivity *pFilmActivity = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetActivityManager().GetChallenge(mFilmMissionKey);

    if (pFilmActivity)
        return pFilmActivity->Description();
    else
        return "#Bad Title";
}

// 0x83890150
void FilmMissionBackEnd::Restart()
{
    GrabDataFromDatabase();
}


// 0x83890188
void FilmMissionBackEnd::SetTriggeredFilmTutorial(bool triggeredFilmTutorial)
{
    mbTriggeredFilmTutorial = triggeredFilmTutorial;
}

// 0x838901A0
bool FilmMissionBackEnd::GetTriggeredFilmTutorial()
{
    return mbTriggeredFilmTutorial;
}

// 0x838901B0
const char *FilmMissionBackEnd::GetFailedText()
{
    eFilmMissionFailed state = GetFailedResult();

    const char *pText = "#Unknown State";

    switch (state)
    {
    case eFilmMissionFailed_Unknown:
    case eFilmMissionFailed_LeftNoSkateZone:
        // Keep the placeholder (which enumerators this group named is not visible in the binary).
        break;

    case eFilmMissionFailed_Bailed:
        pText = "ID_MISSION_FILM_CHALLENGE_LOST_BAILED";
        break;

    case eFilmMissionFailed_NoLine:
    case eFilmMissionFailed_NotEnoughPoints:
        pText = "ID_CHALLENGE_COMMON_FAILED_TO_COMPLETE";
        break;
    }

    return pText;
}






// 0x83890240
const char *FilmMissionBackEnd::GetTutorialTitle()
{
    return "ID_MISSION_FILM_CHALLENGE_TUTORIAL_TITLE";
}

// 0x83890250
const char *FilmMissionBackEnd::GetTutorialDescription()
{
    // The description names the points needed and the film time, in seconds.
    unsigned int testHash = EA::Localizer::LocalizerManager::StringHash("ID_MISSION_FILM_CHALLENGE_TUTORIAL_DESCRIPTION");
    EA::Localizer::LocalizerManager::FormatString(mScratchBuffer, testHash, GetScoreToBeat(), (int)GetTotalTime());
    return mScratchBuffer;
}

// 0x838902C8
const char *FilmMissionBackEnd::GetTutorialOption1()
{
    return "ID_MISSION_FILM_CHALLENGE_TUTORIAL_OPTION_1";
}

// 0x838902D8
const char *FilmMissionBackEnd::GetTutorialOption2()
{
    return "ID_MISSION_FILM_CHALLENGE_TUTORIAL_OPTION_2";
}

// 0x838902E8
const char *FilmMissionBackEnd::GetTutorialHint()
{
    return "ID_MISSION_FILM_CHALLENGE_TUTORIAL_HINT";
}

// 0x838902F8
const char *FilmMissionBackEnd::GetTutorialOk()
{
    return "ID_COMMON_OK";
}

// 0x83890308
void FilmMissionBackEnd::GrabDataFromDatabase()
{
    Reset();

    ResetMissionOptions();
    AddEndMissionOption(eSk8BEEndMissionOptions_Continue);
    AddEndMissionOption(eSk8BEEndMissionOptions_ViewReplay);
    AddEndMissionOption(eSk8BEEndMissionOptions_Retry);

    mTotalNumFilmMissions = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetActivityManager().GetFilmManager().ResetFilmChallengeList();

    ChallengeRuntime::cActivity *pFilmActivity = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetActivityManager().GetChallenge(mFilmMissionKey);
    mTotalTime = pFilmActivity->TotalFilmTime();
    mPointRequirement = pFilmActivity->PointRequirement();

    SetInReplay(false);

    PrepareObjectives(pFilmActivity);
}

// 0x83890400
void FilmMissionBackEnd::SetInReplay(bool inReplay)
{
    mbInReplay = inReplay;
}

// 0x83890418
bool FilmMissionBackEnd::GetInReplay()
{
    return mbInReplay;
}

// 0x83890428
int FilmMissionBackEnd::GetTotalNumberOfFilmMissions()
{
    return mTotalNumFilmMissions;
}

// 0x83890438
void FilmMissionBackEnd::ReturnPlayerToSessionMarker(int playerID)
{
    const SkaterManager &skateManager = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetSkaterManager();
    for (unsigned int i = 0; i < skateManager.GetCount(); i++)
    {
        const Actor *actor = skateManager.GetActor(i);

        if (actor && actor->GetPlayerID() == playerID)
        {
            SK8App->GetFlowMan().SendMessage(new (kMemCategory_System, "Flow::Teleport", 0) Flow::StateMessage_TeleportToPosition(mSessionMarker, actor->GetFootForwardWithFakie()));
            break;
        }
    }
}

// 0x83890578
void FilmMissionBackEnd::CheckRemoveContinuteFromOptions()
{
    ChallengeRuntime::cActivity *pActivity = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetChallengeSys().GetActivityManager().GetChallenge(mFilmMissionKey);
    XCORE_ASSERT(pActivity);

    // Challenges that force a retry on failure, and lost ones, cannot be continued.
    if (pActivity->ForceRetryOnFailure())
    {
        ResetMissionOptions();
        AddEndMissionOption(eSk8BEEndMissionOptions_Retry);
        AddEndMissionOption(eSk8BEEndMissionOptions_ViewReplay);
        if (MissionBackEndManager::GetLogbookReplayFlag())
        {
            AddEndMissionOption(eSk8BEEndMissionOptions_Quit);
        }
    }
    else if (!GetWinState())
    {

        ResetMissionOptions();
        AddEndMissionOption(eSk8BEEndMissionOptions_Retry);
        AddEndMissionOption(eSk8BEEndMissionOptions_ViewReplay);
        AddEndMissionOption(eSk8BEEndMissionOptions_Quit);
    }
}

} // namespace BE
} // namespace Sk8
