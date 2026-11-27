// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::SkateMissionCmdTranslator: the S.K.A.T.E. mission HUD's Apt command translator (players, scores,
/// leader, the trick to match and the "already been done" (ABD) trick list, from the skate mission back end).

#include "skatemissioncmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/missions/be_missionmanager.h"
#include "be/missions/be_skatemission.h"

namespace Sk8 {
namespace FE {

AptNativeFunction *SkateMissionCmdTranslator::psMethod_GetTitle;
AptNativeFunction *SkateMissionCmdTranslator::psMethod_GetNumPlayers;
AptNativeFunction *SkateMissionCmdTranslator::psMethod_GetPlayerName;
AptNativeFunction *SkateMissionCmdTranslator::psMethod_GetPlayerScore;
AptNativeFunction *SkateMissionCmdTranslator::psMethod_GetPlayerLeader;
AptNativeFunction *SkateMissionCmdTranslator::psMethod_GetActivePlayerIndex;
AptNativeFunction *SkateMissionCmdTranslator::psMethod_GetTrickDisplayIndex;
AptNativeFunction *SkateMissionCmdTranslator::psMethod_GetTrickLanded;
AptNativeFunction *SkateMissionCmdTranslator::psMethod_IsTrickMirrored;
AptNativeFunction *SkateMissionCmdTranslator::psMethod_DidTrickSucceed;
AptNativeFunction *SkateMissionCmdTranslator::psMethod_GetNumABDs;
AptNativeFunction *SkateMissionCmdTranslator::psMethod_GetABDTrick;
AptNativeFunction *SkateMissionCmdTranslator::psMethod_GetNumTricksInABD;
AptNativeFunction *SkateMissionCmdTranslator::psMethod_GetABDIndex;

// 0x837F70A8
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void SkateMissionCmdTranslator::Initialize()
{

    APT_REGISTER_METHOD(GetTitle);
    APT_REGISTER_METHOD(GetNumPlayers);
    APT_REGISTER_METHOD(GetPlayerName);
    APT_REGISTER_METHOD(GetPlayerScore);
    APT_REGISTER_METHOD(GetPlayerLeader);
    APT_REGISTER_METHOD(GetActivePlayerIndex);

    APT_REGISTER_METHOD(GetTrickDisplayIndex);
    APT_REGISTER_METHOD(GetTrickLanded);
    APT_REGISTER_METHOD(IsTrickMirrored);


    APT_REGISTER_METHOD(DidTrickSucceed);

    APT_REGISTER_METHOD(GetNumABDs);
    APT_REGISTER_METHOD(GetABDTrick);
    APT_REGISTER_METHOD(GetNumTricksInABD);

    APT_REGISTER_METHOD(GetABDIndex);
}

// 0x837F73A0
/**
  \brief The skate mission's title.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The title as a string.
*/
AptValue *SkateMissionCmdTranslator::sMethod_GetTitle(AptValue *pThis, int nParams)
{
    const char *pTitle = Sk8::BE::MissionBackEndManager::GetSkateMission()->GetTitle();
    return AptValueFactory::CreateString(pTitle);
}

// 0x837F73F0
/**
  \brief The number of players in the game of S.K.A.T.E.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
AptValue *SkateMissionCmdTranslator::sMethod_GetNumPlayers(AptValue *pThis, int nParams)
{
    int NumPlayers = Sk8::BE::MissionBackEndManager::GetSkateMission()->GetNumPlayers();
    return AptValueFactory::CreateInteger(NumPlayers);
}

// 0x837F7428
/**
  \brief A player's name.
  \param pThis    Unused.
  \param nParams  One: the player index (parameter 0).
  \return         The name as a string.
*/
AptValue *SkateMissionCmdTranslator::sMethod_GetPlayerName(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    const char *pName = Sk8::BE::MissionBackEndManager::GetSkateMission()->GetPlayerName(index);
    return AptValueFactory::CreateString(pName);
}

// 0x837F7480
/**
  \brief A player's score (letters collected).
  \param pThis    Unused.
  \param nParams  One: the player index (parameter 0).
  \return         The score as an integer.
*/
AptValue *SkateMissionCmdTranslator::sMethod_GetPlayerScore(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    int score = Sk8::BE::MissionBackEndManager::GetSkateMission()->GetPlayerScore(index);
    return AptValueFactory::CreateInteger(score);
}

// 0x837F74D8
/**
  \brief The index of the player in the lead.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The player index as an integer.
*/
AptValue *SkateMissionCmdTranslator::sMethod_GetPlayerLeader(AptValue *pThis, int nParams)
{
    int index = Sk8::BE::MissionBackEndManager::GetSkateMission()->GetPlayerLeader();
    return AptValueFactory::CreateInteger(index);
}

// 0x837F7510
/**
  \brief The index of the player whose turn it is.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The player index as an integer.
*/
AptValue *SkateMissionCmdTranslator::sMethod_GetActivePlayerIndex(AptValue *pThis, int nParams)
{
    int index = Sk8::BE::MissionBackEndManager::GetSkateMission()->GetActivePlayerIndex();
    return AptValueFactory::CreateInteger(index);
}

// 0x837F7548
/**
  \brief The trick to display: the last trick landed.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The trick number as an integer.
*/
AptValue *SkateMissionCmdTranslator::sMethod_GetTrickDisplayIndex(AptValue *pThis, int nParams)
{
    int trickNumber = Sk8::BE::MissionBackEndManager::GetSkateMission()->GetLastTrickLanded();
    return AptValueFactory::CreateInteger(trickNumber);
}

// 0x837F7588
/**
  \brief The text of the trick being set or matched.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The trick text as a string.
*/
AptValue *SkateMissionCmdTranslator::sMethod_GetTrickLanded(AptValue *pThis, int nParams)
{
    const char *pTrickTest = Sk8::BE::MissionBackEndManager::GetSkateMission()->GetCurrentTrickText();
    return AptValueFactory::CreateString(pTrickTest);
}

// 0x837F75C0
/**
  \brief Whether the trick was done switch (mirrored).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
AptValue *SkateMissionCmdTranslator::sMethod_IsTrickMirrored(AptValue *pThis, int nParams)
{
    bool bSwitched = Sk8::BE::MissionBackEndManager::GetSkateMission()->IsTrickMirrored();
    return AptValueFactory::CreateBoolean(bSwitched);
}

// 0x837F75F8
/**
  \brief Whether the current scratch-pad pattern item was matched.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
AptValue *SkateMissionCmdTranslator::sMethod_DidTrickSucceed(AptValue *pThis, int nParams)
{
    int trickNumber = Sk8::BE::MissionBackEndManager::GetSkateMission()->GetScratchPadPatternIndex();
    bool trickMatched = Sk8::BE::MissionBackEndManager::GetSkateMission()->GetScratchPadPatternItemStatus(trickNumber);
    return AptValueFactory::CreateBoolean(trickMatched);
}

// 0x837F7658
/**
  \brief The number of tricks already done (ABD) in this game, which may not be set again.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
AptValue *SkateMissionCmdTranslator::sMethod_GetNumABDs(AptValue *pThis, int nParams)
{
    int numABDs = Sk8::BE::MissionBackEndManager::GetSkateMission()->GetAlreadyBeenDoneNum();
    return AptValueFactory::CreateInteger(numABDs);
}

// 0x837F7698
/**
  \brief The text of one trick of an already-done sequence.
  \param pThis    Unused.
  \param nParams  Two: the ABD sequence (parameter 0) and the trick's index in it (parameter 1).
  \return         The trick text as a string.
*/
AptValue *SkateMissionCmdTranslator::sMethod_GetABDTrick(AptValue *pThis, int nParams)
{
    int sequence = GetIntParam(0);
    int index = GetIntParam(1);

    const char *pTrickText = Sk8::BE::MissionBackEndManager::GetSkateMission()->GetABDTrickText(sequence, index);
    return AptValueFactory::CreateString(pTrickText);
}

// 0x837F7708
/**
  \brief The number of tricks in an already-done sequence.
  \param pThis    Unused.
  \param nParams  One: the ABD sequence (parameter 0).
  \return         The count as an integer.
*/
AptValue *SkateMissionCmdTranslator::sMethod_GetNumTricksInABD(AptValue *pThis, int nParams)
{
    int sequence = GetIntParam(0);
    int numtricks = Sk8::BE::MissionBackEndManager::GetSkateMission()->GetNumTricksInABD(sequence);
    return AptValueFactory::CreateInteger(numtricks);
}

// 0x837F7760
/**
  \brief Finds the last trick landed (trick and spin count) in the already-done list.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The ABD index as an integer, or -1 when the trick was not done before.
*/
AptValue *SkateMissionCmdTranslator::sMethod_GetABDIndex(AptValue *pThis, int nParams)
{
    int trickNumber = Sk8::BE::MissionBackEndManager::GetSkateMission()->GetLastTrickLanded();
    int spinCount = Sk8::BE::MissionBackEndManager::GetSkateMission()->GetLastSpinCount();
    int numABDs = Sk8::BE::MissionBackEndManager::GetSkateMission()->GetAlreadyBeenDoneNum();

    for (int i = 0; i < numABDs; i++)
    {
        if (trickNumber == Sk8::BE::MissionBackEndManager::GetSkateMission()->GetABDTrick(i) && Sk8::BE::MissionBackEndManager::GetSkateMission()->GetABDTrickSpinCount(i) == spinCount)
        {
            return AptValueFactory::CreateInteger(i);
        }
    }
    return AptValueFactory::CreateInteger(-1);
}

} // namespace FE
} // namespace Sk8
