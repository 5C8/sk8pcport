// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::OwnTheSpotMissionCmdTranslator: the own-the-spot mission HUD's Apt command translator (active player,
/// score to beat, failure text and round, from the own-the-spot mission back end and the challenge status).

#include "ownthespotmissioncmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/be_players.h"
#include "be/missions/be_missionmanager.h"
#include "be/missions/be_ownthespotmission.h"
#include "challenge/sk8challengesystem.h"
#include "sim/sim.h"

namespace Sk8 {
namespace FE {

AptNativeFunction *OwnTheSpotMissionCmdTranslator::psMethod_GetActivePlayerName;
AptNativeFunction *OwnTheSpotMissionCmdTranslator::psMethod_GetActivePlayerIndex;
AptNativeFunction *OwnTheSpotMissionCmdTranslator::psMethod_GetScoreToBeat;
AptNativeFunction *OwnTheSpotMissionCmdTranslator::psMethod_GetFailedText;
AptNativeFunction *OwnTheSpotMissionCmdTranslator::psMethod_GetCurrentRound;

// 0x837F4BE8
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void OwnTheSpotMissionCmdTranslator::Initialize()
{

    APT_REGISTER_METHOD(GetActivePlayerName);
    APT_REGISTER_METHOD(GetActivePlayerIndex);
    APT_REGISTER_METHOD(GetFailedText);
    APT_REGISTER_METHOD(GetScoreToBeat);
    APT_REGISTER_METHOD(GetCurrentRound);
}

// 0x837F4D10
/**
  \brief The name of the player whose turn it is.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The name as a string.
*/
AptValue *OwnTheSpotMissionCmdTranslator::sMethod_GetActivePlayerName(AptValue *pThis, int nParams)
{
    int index = Sk8::BE::MissionBackEndManager::GetOwnTheSpotMission()->GetActivePlayerIndex();

    Sk8::BE::PlayersBackEnd *playerBackEnd = static_cast<Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS));
    const char *name = playerBackEnd->GetPlayerName(index);

    return AptValueFactory::CreateString(name);
}

// 0x837F4D68
/**
  \brief The index of the player whose turn it is.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The player index as an integer.
*/
AptValue *OwnTheSpotMissionCmdTranslator::sMethod_GetActivePlayerIndex(AptValue *pThis, int nParams)
{
    int index = Sk8::BE::MissionBackEndManager::GetOwnTheSpotMission()->GetActivePlayerIndex();
    return AptValueFactory::CreateInteger(index);
}

// 0x837F4DA0
/**
  \brief The score the active player has to beat to own the spot.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The score as an integer.
*/
AptValue *OwnTheSpotMissionCmdTranslator::sMethod_GetScoreToBeat(AptValue *pThis, int nParams)
{
    int MissionScore = Sk8::BE::MissionBackEndManager::GetOwnTheSpotMission()->GetScoreToBeat();
    return AptValueFactory::CreateInteger(MissionScore);
}

// 0x837F4DD8
/**
  \brief The text shown when the mission is failed.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The text as a string.
*/
AptValue *OwnTheSpotMissionCmdTranslator::sMethod_GetFailedText(AptValue *pThis, int nParams)
{
    const char *pFailedText = Sk8::BE::MissionBackEndManager::GetOwnTheSpotMission()->GetFailedText();
    return AptValueFactory::CreateString(pFailedText);
}

// 0x837F4E10
/**
  \brief The current round, from the challenge system's status.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The round as an integer.
*/
AptValue *OwnTheSpotMissionCmdTranslator::sMethod_GetCurrentRound(AptValue *pThis, int nParams)
{
    int round = TheSimulation::Get().GetChallengeSys().GetChallengeStatus().GetCurrentRound();
    return AptValueFactory::CreateInteger(round);
}

} // namespace FE
} // namespace Sk8
