// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::TutorialMissionCmdTranslator: the tutorial mission HUD's Apt command translator (controller sequence and
/// gesture prompts, title, result texts, timer) and the "101" help overlay's header/description string IDs.

#include "tutorialmissioncmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/missions/be_missionmanager.h"
#include "be/missions/be_tutorialmission.h"
#include "command/commanddata.h"
#include "fe/fe.h"

namespace Sk8 {
namespace FE {

char TutorialMissionCmdTranslator::mTextBuffer[256];
AptNativeFunction *TutorialMissionCmdTranslator::psMethod_GetControllerSequenceString;
AptNativeFunction *TutorialMissionCmdTranslator::psMethod_ControllerSequenceComplete;
AptNativeFunction *TutorialMissionCmdTranslator::psMethod_GetControllerGestureString;
AptNativeFunction *TutorialMissionCmdTranslator::psMethod_GetTitle;
AptNativeFunction *TutorialMissionCmdTranslator::psMethod_GetFailedDescription;
AptNativeFunction *TutorialMissionCmdTranslator::psMethod_GetSuccessDescription;
AptNativeFunction *TutorialMissionCmdTranslator::psMethod_GetCurrentTime;
AptNativeFunction *TutorialMissionCmdTranslator::psMethod_GetPercentageComplete;
AptNativeFunction *TutorialMissionCmdTranslator::psMethod_Get101Header;
AptNativeFunction *TutorialMissionCmdTranslator::psMethod_Get101Desc;

// 0x837F5FA0
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void TutorialMissionCmdTranslator::Initialize()
{

    APT_REGISTER_METHOD(GetControllerSequenceString);
    APT_REGISTER_METHOD(ControllerSequenceComplete);
    APT_REGISTER_METHOD(GetControllerGestureString);

    APT_REGISTER_METHOD(GetTitle);
    APT_REGISTER_METHOD(GetFailedDescription);
    APT_REGISTER_METHOD(GetSuccessDescription);


    APT_REGISTER_METHOD(GetCurrentTime);


    APT_REGISTER_METHOD(GetPercentageComplete);

    APT_REGISTER_METHOD(Get101Header);
    APT_REGISTER_METHOD(Get101Desc);
}

// 0x837F61C8
/**
  \brief The controller input sequence the tutorial step asks for.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The sequence as a string.
*/
AptValue *TutorialMissionCmdTranslator::sMethod_GetControllerSequenceString(AptValue *pThis, int nParams)
{
    const char *pSequence = Sk8::BE::MissionBackEndManager::GetTutorialMission()->GetControllerSequenceString();
    return AptValueFactory::CreateString(pSequence);
}

// 0x837F6200
/**
  \brief Called by the movie when the player finished the sequence; nothing to do here.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         undefined.
*/
AptValue *TutorialMissionCmdTranslator::sMethod_ControllerSequenceComplete(AptValue *pThis, int nParams)
{
    // Nothing to report back: the back end tracks the sequence itself.
    return AptValueFactory::CreateUndefined();
}

// 0x837F6228
/**
  \brief The controller gesture (stick motion) the tutorial step asks for.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The gesture as a string.
*/
AptValue *TutorialMissionCmdTranslator::sMethod_GetControllerGestureString(AptValue *pThis, int nParams)
{
    const char *pGesture = Sk8::BE::MissionBackEndManager::GetTutorialMission()->GetControllerGestureString();
    return AptValueFactory::CreateString(pGesture);
}

// 0x837F6260
/**
  \brief The tutorial mission's title.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The title as a string.
*/
AptValue *TutorialMissionCmdTranslator::sMethod_GetTitle(AptValue *pThis, int nParams)
{
    const char *pTitle = Sk8::BE::MissionBackEndManager::GetTutorialMission()->GetTitle();
    return AptValueFactory::CreateString(pTitle);
}

// 0x837F62B0
/**
  \brief The text shown when the tutorial step is failed.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The text as a string.
*/
AptValue *TutorialMissionCmdTranslator::sMethod_GetFailedDescription(AptValue *pThis, int nParams)
{
    const char *pFailedText = Sk8::BE::MissionBackEndManager::GetTutorialMission()->GetFailedDescription();
    return AptValueFactory::CreateString(pFailedText);
}

// 0x837F62E8
/**
  \brief The text shown when the tutorial step is passed.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The text as a string.
*/
AptValue *TutorialMissionCmdTranslator::sMethod_GetSuccessDescription(AptValue *pThis, int nParams)
{
    const char *pSuccessText = Sk8::BE::MissionBackEndManager::GetTutorialMission()->GetSuccessDescription();
    return AptValueFactory::CreateString(pSuccessText);
}

// 0x837F6320
/**
  \brief The time the active mission has been running.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The time as a float; 0 when no mission is active.
*/
AptValue *TutorialMissionCmdTranslator::sMethod_GetCurrentTime(AptValue *pThis, int nParams)
{
    if (Sk8::BE::MissionBackEndManager::IsMissionInactive())
        return AptValueFactory::CreateFloat(0.0f);

    float time = Sk8::BE::MissionBackEndManager::GetActiveMission()->GetTickCount();
    return AptValueFactory::CreateFloat(time);
}

// 0x837F6380
/**
  \brief The tutorial's completion percentage: a fixed stand-in value in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         75 as an integer.
*/
AptValue *TutorialMissionCmdTranslator::sMethod_GetPercentageComplete(AptValue *pThis, int nParams)
{
    // Never hooked up to the back end: always reports 75%.
    return AptValueFactory::CreateInteger(75);
}

// 0x837F63B0
/**
  \brief Copies the string ID of a "101" help overlay's header into the shared text buffer.
  \param pThis    Unused.
  \param nParams  One: the overlay (eChallenge101, parameter 0).
  \return         The buffer as a string; empty for an unknown overlay.
*/
AptValue *TutorialMissionCmdTranslator::sMethod_Get101Header(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    switch (index)
    {
    case eChallenge101_NewPersonalBest: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_NEW_PERSONAL_BEST_TITLE"); break;
    case eChallenge101_NewTrick: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_NEW_TRICK_TITLE"); break;
    case eChallenge101_NewSpot: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_NEW_SPOT_FOUND_TITLE"); break;
    case eChallenge101_NewChallenge:
        if (kbEnableDownloadableDEMO)
        {
            rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_DEMO_TUTORIAL_COMPLETED_TITLE");
        }
        else
        {
            rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_NEW_CHALLENGE_COMPLETED_TITLE");
        }
        break;
    case eChallenge101_SequenceScoring: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_SEQUENCE_SCORING_TITLE"); break;
    case eChallenge101_FilmMenu: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_FILM_MENU_TITLE"); break;
    case eChallenge101_TrainStation: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_TRAIN_STATION_TITLE"); break;
    case eChallenge101_Coverage: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_COVERAGE_TITLE"); break;
    case eChallenge101_ChallengePools: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_CHALLENGE_POOL_TITLE"); break;
    case eChallenge101_SponsorshipChallenge: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_SPONSORSHIP_TITLE"); break;
    case eChallenge101_PickSponsor: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_PICK_SPONSOR_TITLE"); break;
    case eChallenge101_ChangeSponsor: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_CHANGE_SPONSOR_TITLE"); break;
    case eChallenge101_SponsorPicked: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_SPONSOR_PICKED_TITLE"); break;
    case eChallenge101_XGamesOpportunity: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_XGAMES_TITLE"); break;
    case eChallenge101_SessionMarker: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_SESSIONMARKER_TITLE"); break;
    case eChallenge101_RepeatedTrick: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_REPEATED_TRICK_TITLE"); break;
    case eChallenge101_ThrasherFilm: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_THRASHER_FILM_TITLE"); break;
    case eChallenge101_ReplayingPastChallenges: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_PAST_CHALLENGES_TITLE"); break;
    case eChallenge101_SecurityGuards: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_SECURITY_GUARDS_TITLE"); break;
    case eChallenge101_1stBeatenOTS: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_1ST_OTS_TITLE"); break;
    case eChallenge101_ShoeSponsor: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_SHOE_SPONSOR_TITLE"); break;
    case eChallenge101_WheelSponsor: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_WHEEL_SPONSOR_TITLE"); break;
    case eChallenge101_TruckSponsor: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_TRUCK_SPONSOR_TITLE"); break;
    case eChallenge101_SecondBoardSponsor: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_2ND_BOARD_SPONSOR_TITLE"); break;
    case eChallenge101_DEMOComplete: rw::core::stdc::StringCopy(mTextBuffer, "ID_DEMO_COMPLETED_TITLE"); break;
    case eChallenge101_MegaCompound: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_MEGACOMPOUND_TITLE"); break;
    case eChallenge101_ProModelBoard: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_PROMODELBOARD_TITLE"); break;
    case eChallenge101_XGamesStreetSkate: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_XGAMESSTREET_TITLE"); break;
    case eChallenge101_XGamesMegaRamp: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_XGAMESMEGARAMP_TITLE"); break;
    case eChallenge101_XGamesComplete: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_XGAMESCOMPLETE_TITLE"); break;
    case eChallenge101_GameComplete: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_GAMECOMPLETE_TITLE"); break;
    case eChallenge101_SkateProLadderOpen: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_SKATEPROLADDEROPEN_TITLE"); break;
    case eChallenge101_SkateProLadderMoreAvailable: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_SKATEPROLADDERMORE_TITLE"); break;
    case eChallenge101_SkateProLadderNoMoreAvailable: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_SKATEPROLADDERNONEAVAIL_TITLE"); break;
    case eChallenge101_SkateProLadderComplete: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_SKATEPROLADDERCOMPLETE_TITLE"); break;
    default: mTextBuffer[0] = '\0'; break;
    }

    return AptValueFactory::CreateString(mTextBuffer);
}

// 0x837F6830
/**
  \brief Copies the string ID of a "101" help overlay's description into the shared text buffer.
  \param pThis    Unused.
  \param nParams  One: the overlay (eChallenge101, parameter 0).
  \return         The buffer as a string; empty for an unknown overlay.
*/
AptValue *TutorialMissionCmdTranslator::sMethod_Get101Desc(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    switch (index)
    {
    case eChallenge101_NewPersonalBest: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_NEW_PERSONAL_BEST_DESC"); break;
    case eChallenge101_NewTrick: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_NEW_TRICK_DESC"); break;
    case eChallenge101_NewSpot: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_NEW_SPOT_FOUND_DESC"); break;
    case eChallenge101_NewChallenge:
        if (kbEnableDownloadableDEMO)
        {
            rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_DEMO_TUTORIAL_COMPLETED_DESC");
        }
        else
        {
            rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_NEW_CHALLENGE_COMPLETED_DESC");
        }
        break;
    case eChallenge101_SequenceScoring: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_SEQUENCE_SCORING_DESC"); break;
    case eChallenge101_FilmMenu: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_FILM_MENU_DESC"); break;
    case eChallenge101_TrainStation: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_TRAIN_STATION_DESC"); break;
    case eChallenge101_Coverage: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_COVERAGE_DESC"); break;
    case eChallenge101_ChallengePools: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_CHALLENGE_POOL_DESC"); break;
    case eChallenge101_SponsorshipChallenge: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_SPONSORSHIP_DESC"); break;
    case eChallenge101_PickSponsor: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_PICK_SPONSOR_DESC"); break;
    case eChallenge101_ChangeSponsor: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_CHANGE_SPONSOR_DESC"); break;
    case eChallenge101_SponsorPicked: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_SPONSOR_PICKED_DESC"); break;
    case eChallenge101_XGamesOpportunity: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_XGAMES_DESC"); break;
    case eChallenge101_SessionMarker: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_SESSIONMARKER_DESC_360"); break;
    case eChallenge101_RepeatedTrick: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_REPEATED_TRICK_DESC"); break;
    case eChallenge101_ThrasherFilm: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_THRASHER_FILM_DESC"); break;
    case eChallenge101_ReplayingPastChallenges: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_PAST_CHALLENGES_DESC"); break;
    case eChallenge101_SecurityGuards: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_SECURITY_GUARDS_DESC"); break;
    case eChallenge101_1stBeatenOTS: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_1ST_OTS_DESC"); break;
    case eChallenge101_ShoeSponsor: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_SHOE_SPONSOR_DESC"); break;
    case eChallenge101_WheelSponsor: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_WHEEL_SPONSOR_DESC"); break;
    case eChallenge101_TruckSponsor: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_TRUCK_SPONSOR_DESC"); break;
    case eChallenge101_SecondBoardSponsor: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_2ND_BOARD_SPONSOR_DESC"); break;
    case eChallenge101_DEMOComplete: rw::core::stdc::StringCopy(mTextBuffer, "ID_DEMO_COMPLETED_MESSAGE"); break;
    case eChallenge101_MegaCompound: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_MEGACOMPOUND_DESC"); break;
    case eChallenge101_ProModelBoard: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_PROMODELBOARD_DESC"); break;
    case eChallenge101_XGamesStreetSkate: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_XGAMESSTREET_DESC"); break;
    case eChallenge101_XGamesMegaRamp: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_XGAMESMEGARAMP_DESC"); break;
    case eChallenge101_XGamesComplete: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_XGAMESCOMPLETE_DESC"); break;
    case eChallenge101_GameComplete: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_GAMECOMPLETE_DESC"); break;
    case eChallenge101_SkateProLadderOpen: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_SKATEPROLADDEROPEN_DESC"); break;
    case eChallenge101_SkateProLadderMoreAvailable: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_SKATEPROLADDERMORE_DESC"); break;
    case eChallenge101_SkateProLadderNoMoreAvailable: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_SKATEPROLADDERNONEAVAIL_DESC"); break;
    case eChallenge101_SkateProLadderComplete: rw::core::stdc::StringCopy(mTextBuffer, "ID_SKATE_101_SKATEPROLADDERCOMPLETE_DESC"); break;
    default: mTextBuffer[0] = '\0'; break;
    }

    return AptValueFactory::CreateString(mTextBuffer);
}

} // namespace FE
} // namespace Sk8
