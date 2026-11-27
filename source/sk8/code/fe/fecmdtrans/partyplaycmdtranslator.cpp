// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::PartyPlayCmdTranslator: the "FEPartyPlay" Apt command translator, which gives the party play setup
/// and turn screens the players, their skaters and controllers, and the chosen game and location from the party
/// play back-end state.

#include "partyplaycmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/main/bestate_partyplay.h"
#include "fe/fe.h"

namespace Sk8 {
namespace FE {

/// The front-end manager singleton (owner of the controller manager).
typedef SingletonHolder<FrontEndManager, DynamicMemorySingletonTypeTraits<FrontEndManager> > TheFrontEndManager;
/// The back-end state manager singleton (owner of the party play state).
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;

/// Localizer label (string hash) of the current-player text, formatted with the 1-based player number.
#define PARTYPLAY_CURRENT_PLAYER_LABEL 0xB673E233

AptNativeFunction *PartyPlayCmdTranslator::psMethod_GetCurrentPlayerString;
AptNativeFunction *PartyPlayCmdTranslator::psMethod_GetPlayerIndex;
AptNativeFunction *PartyPlayCmdTranslator::psMethod_GetPlayerCount;
AptNativeFunction *PartyPlayCmdTranslator::psMethod_GetSkaterIndex;
AptNativeFunction *PartyPlayCmdTranslator::psMethod_GetSkaterName;
AptNativeFunction *PartyPlayCmdTranslator::psMethod_GetPortraitFile;
AptNativeFunction *PartyPlayCmdTranslator::psMethod_GetGameFile;
AptNativeFunction *PartyPlayCmdTranslator::psMethod_GetGameName;
AptNativeFunction *PartyPlayCmdTranslator::psMethod_GetGameDescription;
AptNativeFunction *PartyPlayCmdTranslator::psMethod_GetLocationName;
AptNativeFunction *PartyPlayCmdTranslator::psMethod_GetLocationFile;
AptNativeFunction *PartyPlayCmdTranslator::psMethod_GetControllerIndex;
AptNativeFunction *PartyPlayCmdTranslator::psMethod_GetControllerStatus;
AptNativeFunction *PartyPlayCmdTranslator::psMethod_GetPlayerStatus;
AptNativeFunction *PartyPlayCmdTranslator::psMethod_GetPartyPlaySelection;

// 0x837DE060
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void PartyPlayCmdTranslator::Initialize()
{
    APT_REGISTER_METHOD(GetCurrentPlayerString);
    APT_REGISTER_METHOD(GetPlayerIndex);
    APT_REGISTER_METHOD(GetPlayerCount);
    APT_REGISTER_METHOD(GetSkaterIndex);
    APT_REGISTER_METHOD(GetSkaterName);
    APT_REGISTER_METHOD(GetPortraitFile);
    APT_REGISTER_METHOD(GetGameFile);
    APT_REGISTER_METHOD(GetGameName);
    APT_REGISTER_METHOD(GetGameDescription);
    APT_REGISTER_METHOD(GetLocationName);
    APT_REGISTER_METHOD(GetLocationFile);
    APT_REGISTER_METHOD(GetControllerIndex);
    APT_REGISTER_METHOD(GetControllerStatus);
    APT_REGISTER_METHOD(GetPlayerStatus);
    APT_REGISTER_METHOD(GetPartyPlaySelection);
}

// 0x837DE390
/**
  \brief The localized "Player n" text of the player whose turn it is.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The text as a string.
*/
AptValue *PartyPlayCmdTranslator::sMethod_GetCurrentPlayerString(AptValue *pThis, int nParams)
{
    BackEndState_PartyPlay *partyPlay = static_cast<BackEndState_PartyPlay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_PartyPlay));

    char text[64];
    EA::Localizer::LocalizerManager::FormatString(text, PARTYPLAY_CURRENT_PLAYER_LABEL, partyPlay->GetCurrentPlayer() + 1);
    return AptValueFactory::CreateString(text);
}

// 0x837DE3E8
/**
  \brief The index of the player whose turn it is.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The index as an integer.
*/
AptValue *PartyPlayCmdTranslator::sMethod_GetPlayerIndex(AptValue *pThis, int nParams)
{
    BackEndState_PartyPlay *partyPlay = static_cast<BackEndState_PartyPlay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_PartyPlay));
    return AptValueFactory::CreateInteger(partyPlay->GetCurrentPlayer());
}

// 0x837DE428
/**
  \brief The number of players in the party.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
AptValue *PartyPlayCmdTranslator::sMethod_GetPlayerCount(AptValue *pThis, int nParams)
{
    BackEndState_PartyPlay *partyPlay = static_cast<BackEndState_PartyPlay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_PartyPlay));
    return AptValueFactory::CreateInteger(partyPlay->GetPlayerCount());
}

// 0x837DE468
/**
  \brief The skater index of the current player.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The index as an integer.
*/
AptValue *PartyPlayCmdTranslator::sMethod_GetSkaterIndex(AptValue *pThis, int nParams)
{
    BackEndState_PartyPlay *partyPlay = static_cast<BackEndState_PartyPlay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_PartyPlay));
    return AptValueFactory::CreateInteger(partyPlay->GetSkaterIndex());
}

// 0x837DE4A8
/**
  \brief The name of the current player's skater.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The name as a string.
*/
AptValue *PartyPlayCmdTranslator::sMethod_GetSkaterName(AptValue *pThis, int nParams)
{
    BackEndState_PartyPlay *partyPlay = static_cast<BackEndState_PartyPlay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_PartyPlay));
    return AptValueFactory::CreateString(partyPlay->GetSkaterName());
}

// 0x837DE4E8
/**
  \brief The portrait image file of the current player's skater.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The file name as a string.
*/
AptValue *PartyPlayCmdTranslator::sMethod_GetPortraitFile(AptValue *pThis, int nParams)
{
    BackEndState_PartyPlay *partyPlay = static_cast<BackEndState_PartyPlay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_PartyPlay));
    return AptValueFactory::CreateString(partyPlay->GetPortraitFile());
}

// 0x837DE528
/**
  \brief The image file of the chosen party game.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The file name as a string.
*/
AptValue *PartyPlayCmdTranslator::sMethod_GetGameFile(AptValue *pThis, int nParams)
{
    BackEndState_PartyPlay *partyPlay = static_cast<BackEndState_PartyPlay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_PartyPlay));
    return AptValueFactory::CreateString(partyPlay->GetGameFile());
}

// 0x837DE568
/**
  \brief The name of the chosen party game.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The name as a string.
*/
AptValue *PartyPlayCmdTranslator::sMethod_GetGameName(AptValue *pThis, int nParams)
{
    BackEndState_PartyPlay *partyPlay = static_cast<BackEndState_PartyPlay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_PartyPlay));
    return AptValueFactory::CreateString(partyPlay->GetGameName());
}

// 0x837DE5A8
/**
  \brief The description of the chosen party game.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The description as a string.
*/
AptValue *PartyPlayCmdTranslator::sMethod_GetGameDescription(AptValue *pThis, int nParams)
{
    BackEndState_PartyPlay *partyPlay = static_cast<BackEndState_PartyPlay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_PartyPlay));
    return AptValueFactory::CreateString(partyPlay->GetGameDescription());
}

// 0x837DE5E8
/**
  \brief The name of the chosen location.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The name as a string.
*/
AptValue *PartyPlayCmdTranslator::sMethod_GetLocationName(AptValue *pThis, int nParams)
{
    BackEndState_PartyPlay *partyPlay = static_cast<BackEndState_PartyPlay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_PartyPlay));
    return AptValueFactory::CreateString(partyPlay->GetLocationName());
}

// 0x837DE628
/**
  \brief The image file of the chosen location.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The file name as a string.
*/
AptValue *PartyPlayCmdTranslator::sMethod_GetLocationFile(AptValue *pThis, int nParams)
{
    BackEndState_PartyPlay *partyPlay = static_cast<BackEndState_PartyPlay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_PartyPlay));
    return AptValueFactory::CreateString(partyPlay->GetLocationFile());
}

// 0x837DE668
/**
  \brief The controller (pad) a party player uses.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the player index.
  \return         The pad index as an integer.
*/
AptValue *PartyPlayCmdTranslator::sMethod_GetControllerIndex(AptValue *pThis, int nParams)
{
    int playerIndex = GetIntParam(0);

    BackEndState_PartyPlay *partyPlay = static_cast<BackEndState_PartyPlay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_PartyPlay));
    int padIndex = partyPlay->GetControllerIndex(playerIndex);
    return AptValueFactory::CreateInteger(padIndex);
}

// 0x837DE6C0
/**
  \brief Whether a controller is connected.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the pad index.
  \return         The status as a boolean.
*/
AptValue *PartyPlayCmdTranslator::sMethod_GetControllerStatus(AptValue *pThis, int nParams)
{
    int padIndex = GetIntParam(0);
    bool status = TheFrontEndManager::Get().GetControllerManager().GetControllerStatus(padIndex);

    return AptValueFactory::CreateBoolean(status);
}

// 0x837DE720
/**
  \brief The input icon a controller shows for a party player.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the pad index, param 1 the player index.
  \return         "ID_INPUT_P1".."ID_INPUT_P4" when that player exists and uses that controller, else "#".
*/
AptValue *PartyPlayCmdTranslator::sMethod_GetPlayerStatus(AptValue *pThis, int nParams)
{
    int controllerIndex = GetIntParam(0);
    int playerIndex = GetIntParam(1);
    BackEndState_PartyPlay *partyPlay = static_cast<BackEndState_PartyPlay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_PartyPlay));
    if (playerIndex < partyPlay->GetPlayerCount() && partyPlay->GetControllerIndex(playerIndex) == controllerIndex)
    {
        switch (playerIndex)
        {
            case 0:
                return AptValueFactory::CreateString("ID_INPUT_P1");
            case 1:
                return AptValueFactory::CreateString("ID_INPUT_P2");
            case 2:
                return AptValueFactory::CreateString("ID_INPUT_P3");
            case 3:
                return AptValueFactory::CreateString("ID_INPUT_P4");
            default:
                return AptValueFactory::CreateString("#");
        }

    }
    else
    {
        return AptValueFactory::CreateString("#");
    }
}

// 0x837DE838
/**
  \brief Where the party play setup flow resumes (normal, game selection or location selection).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The ePartyPlaySelection as an integer.
*/
AptValue *PartyPlayCmdTranslator::sMethod_GetPartyPlaySelection(AptValue *pThis, int nParams)
{
    BackEndState_PartyPlay *partyPlay = static_cast<BackEndState_PartyPlay *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_PartyPlay));
    return AptValueFactory::CreateInteger(partyPlay->GetFlow());
}

} // namespace FE
} // namespace Sk8
