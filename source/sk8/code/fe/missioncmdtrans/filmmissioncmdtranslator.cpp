// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::FilmMissionCmdTranslator: the film mission HUD's Apt command translator (filming time and progress,
/// failure and tutorial texts, film selection and point requirement, from the film mission back end).

#include "filmmissioncmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/missions/be_filmmission.h"
#include "be/missions/be_missionmanager.h"

namespace Sk8 {
namespace FE {

AptNativeFunction *FilmMissionCmdTranslator::psMethod_GetCurrentTime;
AptNativeFunction *FilmMissionCmdTranslator::psMethod_GetTotalTime;
AptNativeFunction *FilmMissionCmdTranslator::psMethod_GetPercentageComplete;
AptNativeFunction *FilmMissionCmdTranslator::psMethod_GetFailedText;
AptNativeFunction *FilmMissionCmdTranslator::psMethod_GetTutorialTitle;
AptNativeFunction *FilmMissionCmdTranslator::psMethod_GetTutorialDescription;
AptNativeFunction *FilmMissionCmdTranslator::psMethod_GetTutorialOption1;
AptNativeFunction *FilmMissionCmdTranslator::psMethod_GetTutorialOption2;
AptNativeFunction *FilmMissionCmdTranslator::psMethod_GetTutorialHint;
AptNativeFunction *FilmMissionCmdTranslator::psMethod_GetTutorialOk;
AptNativeFunction *FilmMissionCmdTranslator::psMethod_GetSelectedFilmIndex;
AptNativeFunction *FilmMissionCmdTranslator::psMethod_GetTotalNumberFilmMissions;
AptNativeFunction *FilmMissionCmdTranslator::psMethod_GetPointRequirement;

// 0x837F43F8
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void FilmMissionCmdTranslator::Initialize()
{

    APT_REGISTER_METHOD(GetCurrentTime);
    APT_REGISTER_METHOD(GetTotalTime);
    APT_REGISTER_METHOD(GetPercentageComplete);
    APT_REGISTER_METHOD(GetPercentageComplete); // registered twice in the binary
    APT_REGISTER_METHOD(GetFailedText);

    APT_REGISTER_METHOD(GetSelectedFilmIndex);
    APT_REGISTER_METHOD(GetTotalNumberFilmMissions);
    APT_REGISTER_METHOD(GetPointRequirement);


    APT_REGISTER_METHOD(GetTutorialTitle);
    APT_REGISTER_METHOD(GetTutorialDescription);
    APT_REGISTER_METHOD(GetTutorialOption1);
    APT_REGISTER_METHOD(GetTutorialOption2);
    APT_REGISTER_METHOD(GetTutorialHint);
    APT_REGISTER_METHOD(GetTutorialOk);
}

// 0x837F46F0
/**
  \brief The time filmed so far.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The time, truncated to an integer.
*/
AptValue *FilmMissionCmdTranslator::sMethod_GetCurrentTime(AptValue *pThis, int nParams)
{
    int MissionTime = static_cast<int>(Sk8::BE::MissionBackEndManager::GetFilmMission()->GetTickCount());
    return AptValueFactory::CreateInteger(MissionTime);
}

// 0x837F4738
/**
  \brief The total time the film mission runs.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The time, truncated to an integer.
*/
AptValue *FilmMissionCmdTranslator::sMethod_GetTotalTime(AptValue *pThis, int nParams)
{
    int MissionTime = static_cast<int>(Sk8::BE::MissionBackEndManager::GetFilmMission()->GetTotalTime());
    return AptValueFactory::CreateInteger(MissionTime);
}

// 0x837F4780
/**
  \brief How much of the film mission's time has passed.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The percentage (0-100), truncated to an integer.
*/
AptValue *FilmMissionCmdTranslator::sMethod_GetPercentageComplete(AptValue *pThis, int nParams)
{
    int result = static_cast<int>(100.0f * (Sk8::BE::MissionBackEndManager::GetFilmMission()->GetTickCount()
                                            / Sk8::BE::MissionBackEndManager::GetFilmMission()->GetTotalTime()));
    return AptValueFactory::CreateInteger(result);
}

// 0x837F47F0
/**
  \brief The text shown when the film mission is failed.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The text as a string.
*/
AptValue *FilmMissionCmdTranslator::sMethod_GetFailedText(AptValue *pThis, int nParams)
{
    const char *pFailedText = Sk8::BE::MissionBackEndManager::GetFilmMission()->GetFailedText();
    return AptValueFactory::CreateString(pFailedText);
}

// 0x837F4828
/**
  \brief The film tutorial's title.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The text as a string.
*/
AptValue *FilmMissionCmdTranslator::sMethod_GetTutorialTitle(AptValue *pThis, int nParams)
{
    const char *pText = Sk8::BE::MissionBackEndManager::GetFilmMission()->GetTutorialTitle();
    return AptValueFactory::CreateString(pText);
}

// 0x837F4860
/**
  \brief The film tutorial's description.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The text as a string.
*/
AptValue *FilmMissionCmdTranslator::sMethod_GetTutorialDescription(AptValue *pThis, int nParams)
{
    const char *pText = Sk8::BE::MissionBackEndManager::GetFilmMission()->GetTutorialDescription();
    return AptValueFactory::CreateString(pText);
}

// 0x837F4898
/**
  \brief The film tutorial's first option.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The text as a string.
*/
AptValue *FilmMissionCmdTranslator::sMethod_GetTutorialOption1(AptValue *pThis, int nParams)
{
    const char *pText = Sk8::BE::MissionBackEndManager::GetFilmMission()->GetTutorialOption1();
    return AptValueFactory::CreateString(pText);
}

// 0x837F48D0
/**
  \brief The film tutorial's second option.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The text as a string.
*/
AptValue *FilmMissionCmdTranslator::sMethod_GetTutorialOption2(AptValue *pThis, int nParams)
{
    const char *pText = Sk8::BE::MissionBackEndManager::GetFilmMission()->GetTutorialOption2();
    return AptValueFactory::CreateString(pText);
}

// 0x837F4908
/**
  \brief The film tutorial's hint.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The text as a string.
*/
AptValue *FilmMissionCmdTranslator::sMethod_GetTutorialHint(AptValue *pThis, int nParams)
{
    const char *pText = Sk8::BE::MissionBackEndManager::GetFilmMission()->GetTutorialHint();
    return AptValueFactory::CreateString(pText);
}

// 0x837F4940
/**
  \brief The film tutorial's confirm button text.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The text as a string.
*/
AptValue *FilmMissionCmdTranslator::sMethod_GetTutorialOk(AptValue *pThis, int nParams)
{
    const char *pText = Sk8::BE::MissionBackEndManager::GetFilmMission()->GetTutorialOk();
    return AptValueFactory::CreateString(pText);
}

// 0x837F4978
/**
  \brief The index of the film mission selected.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The index as an integer.
*/
AptValue *FilmMissionCmdTranslator::sMethod_GetSelectedFilmIndex(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateInteger(Sk8::BE::MissionBackEndManager::GetFilmMission()->GetSelectedFilmIndex());
}

// 0x837F49A8
/**
  \brief The number of film missions.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
AptValue *FilmMissionCmdTranslator::sMethod_GetTotalNumberFilmMissions(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateInteger(Sk8::BE::MissionBackEndManager::GetFilmMission()->GetTotalNumberOfFilmMissions());
}

// 0x837F49D8
/**
  \brief The points the film mission requires.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The points as an integer.
*/
AptValue *FilmMissionCmdTranslator::sMethod_GetPointRequirement(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateInteger(Sk8::BE::MissionBackEndManager::GetFilmMission()->GetPointRequirement());
}

} // namespace FE
} // namespace Sk8
