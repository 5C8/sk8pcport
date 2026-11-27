// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::PhotoMissionCmdTranslator: the photo mission HUD's Apt command translator (title, current score, score
/// to beat and failure text, from the photo mission back end).

#include "photomissioncmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/missions/be_missionmanager.h"
#include "be/missions/be_photomission.h"

namespace Sk8 {
namespace FE {

AptNativeFunction *PhotoMissionCmdTranslator::psMethod_GetTitle;
AptNativeFunction *PhotoMissionCmdTranslator::psMethod_GetCurrentScore;
AptNativeFunction *PhotoMissionCmdTranslator::psMethod_GetScoreToBeat;
AptNativeFunction *PhotoMissionCmdTranslator::psMethod_GetFailedText;

// 0x837F4A08
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void PhotoMissionCmdTranslator::Initialize()
{

    APT_REGISTER_METHOD(GetTitle);
    APT_REGISTER_METHOD(GetCurrentScore);
    APT_REGISTER_METHOD(GetScoreToBeat);
    APT_REGISTER_METHOD(GetFailedText);

}

// 0x837F4AF8
/**
  \brief The photo mission's title.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The title as a string.
*/
AptValue *PhotoMissionCmdTranslator::sMethod_GetTitle(AptValue *pThis, int nParams)
{
    const char *pTitle = Sk8::BE::MissionBackEndManager::GetPhotoMission()->GetTitle();
    return AptValueFactory::CreateString(pTitle);
}

// 0x837F4B48
/**
  \brief The score of the player's photo so far.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The score as an integer.
*/
AptValue *PhotoMissionCmdTranslator::sMethod_GetCurrentScore(AptValue *pThis, int nParams)
{
    int MissionScore = Sk8::BE::MissionBackEndManager::GetPhotoMission()->GetCurrentScore();
    return AptValueFactory::CreateInteger(MissionScore);
}

// 0x837F4B80
/**
  \brief The score the photo has to beat.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The score as an integer.
*/
AptValue *PhotoMissionCmdTranslator::sMethod_GetScoreToBeat(AptValue *pThis, int nParams)
{

    return AptValueFactory::CreateInteger(Sk8::BE::MissionBackEndManager::GetPhotoMission()->GetScoreToBeat());
}

// 0x837F4BB0
/**
  \brief The text shown when the mission is failed.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The text as a string.
*/
AptValue *PhotoMissionCmdTranslator::sMethod_GetFailedText(AptValue *pThis, int nParams)
{
    const char *pFailedText = Sk8::BE::MissionBackEndManager::GetPhotoMission()->GetFailedText();
    return AptValueFactory::CreateString(pFailedText);
}

} // namespace FE
} // namespace Sk8
