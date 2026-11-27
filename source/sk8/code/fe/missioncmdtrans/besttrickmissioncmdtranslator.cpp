// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::BestTrickMissionCmdTranslator: the best trick mission HUD's Apt command translator (rounds and time
/// left, from the best trick mission back end).

#include "besttrickmissioncmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/missions/be_besttrickmission.h"
#include "be/missions/be_missionmanager.h"

namespace Sk8 {
namespace FE {

AptNativeFunction *BestTrickMissionCmdTranslator::psMethod_GetCurrentRound;
AptNativeFunction *BestTrickMissionCmdTranslator::psMethod_GetMaxRounds;
AptNativeFunction *BestTrickMissionCmdTranslator::psMethod_GetTimeLeft;
AptNativeFunction *BestTrickMissionCmdTranslator::psMethod_GetForfeitTimeLeft;
AptNativeFunction *BestTrickMissionCmdTranslator::psMethod_GetTimeLeftInMinutes;

// 0x837F5940
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void BestTrickMissionCmdTranslator::Initialize()
{

    APT_REGISTER_METHOD(GetCurrentRound);
    APT_REGISTER_METHOD(GetMaxRounds);
    APT_REGISTER_METHOD(GetTimeLeft);
    APT_REGISTER_METHOD(GetTimeLeftInMinutes);
    APT_REGISTER_METHOD(GetForfeitTimeLeft);
}

// 0x837F5A68
/**
  \brief The current round of the best trick mission.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The round as an integer.
*/
AptValue *BestTrickMissionCmdTranslator::sMethod_GetCurrentRound(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateInteger(Sk8::BE::MissionBackEndManager::GetBestTrickMission()->GetCurrentRound());
}

// 0x837F5A98
/**
  \brief The number of rounds of the best trick mission.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
AptValue *BestTrickMissionCmdTranslator::sMethod_GetMaxRounds(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateInteger(Sk8::BE::MissionBackEndManager::GetBestTrickMission()->GetMaxRounds());
}

// 0x837F5AC8
/**
  \brief The time left in the current round, in seconds.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The time as an integer.
*/
AptValue *BestTrickMissionCmdTranslator::sMethod_GetTimeLeft(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateInteger(Sk8::BE::MissionBackEndManager::GetBestTrickMission()->GetTimeLeft());
}

// 0x837F5AF8
/**
  \brief The time left before the round is forfeited, in seconds.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The time as an integer.
*/
AptValue *BestTrickMissionCmdTranslator::sMethod_GetForfeitTimeLeft(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateInteger(Sk8::BE::MissionBackEndManager::GetBestTrickMission()->GetForfeitTimeLeft());
}

// 0x837F5B28
/**
  \brief The time left in the current round, in whole minutes.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The minutes as an integer.
*/
AptValue *BestTrickMissionCmdTranslator::sMethod_GetTimeLeftInMinutes(AptValue *pThis, int nParams)
{
    int timeLeft = Sk8::BE::MissionBackEndManager::GetBestTrickMission()->GetTimeLeft() / 60;

    return AptValueFactory::CreateInteger(timeLeft);
}

} // namespace FE
} // namespace Sk8
