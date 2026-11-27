// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::JamMissionCmdTranslator: the jam mission HUD's Apt command translator (rounds, time left and forfeit
/// time, from the jam mission back end).

#include "jammissioncmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/missions/be_jammission.h"
#include "be/missions/be_missionmanager.h"

namespace Sk8 {
namespace FE {

AptNativeFunction *JamMissionCmdTranslator::psMethod_GetCurrentRound;
AptNativeFunction *JamMissionCmdTranslator::psMethod_GetMaxRounds;
AptNativeFunction *JamMissionCmdTranslator::psMethod_GetTimeLeft;
AptNativeFunction *JamMissionCmdTranslator::psMethod_GetForfeitTimeLeft;
AptNativeFunction *JamMissionCmdTranslator::psMethod_GetTimeLeftInMinutes;

// 0x837F5B68
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void JamMissionCmdTranslator::Initialize()
{

    APT_REGISTER_METHOD(GetCurrentRound);
    APT_REGISTER_METHOD(GetMaxRounds);
    APT_REGISTER_METHOD(GetTimeLeft);
    APT_REGISTER_METHOD(GetTimeLeftInMinutes);
    APT_REGISTER_METHOD(GetForfeitTimeLeft);
}

// 0x837F5C90
/**
  \brief The jam round being played.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The round as an integer.
*/
AptValue *JamMissionCmdTranslator::sMethod_GetCurrentRound(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateInteger(Sk8::BE::MissionBackEndManager::GetJamMission()->GetCurrentRound());
}

// 0x837F5CC0
/**
  \brief The number of rounds in the jam.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The round count as an integer.
*/
AptValue *JamMissionCmdTranslator::sMethod_GetMaxRounds(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateInteger(Sk8::BE::MissionBackEndManager::GetJamMission()->GetMaxRounds());
}

// 0x837F5CF0
/**
  \brief The time left in the current round.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The time in seconds as an integer.
*/
AptValue *JamMissionCmdTranslator::sMethod_GetTimeLeft(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateInteger(Sk8::BE::MissionBackEndManager::GetJamMission()->GetTimeLeft());
}

// 0x837F5D20
/**
  \brief The time left before the player forfeits the round.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The time in seconds as an integer.
*/
AptValue *JamMissionCmdTranslator::sMethod_GetForfeitTimeLeft(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateInteger(Sk8::BE::MissionBackEndManager::GetJamMission()->GetForfeitTimeLeft());
}

// 0x837F5D50
/**
  \brief The time left in the current round in whole minutes.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The minutes as an integer.
*/
AptValue *JamMissionCmdTranslator::sMethod_GetTimeLeftInMinutes(AptValue *pThis, int nParams)
{
    int timeLeft = Sk8::BE::MissionBackEndManager::GetJamMission()->GetTimeLeft() / 60;

    return AptValueFactory::CreateInteger(timeLeft);
}

} // namespace FE
} // namespace Sk8
