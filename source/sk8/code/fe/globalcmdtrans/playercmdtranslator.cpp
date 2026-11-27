// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::PlayerCmdTranslator: the "Player" Apt command translator, which gives the Flash screens the number,
/// names, scores and controller indices of the current game's players.

#include "playercmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/be_players.h"

namespace Sk8 {
namespace FE {

AptNativeFunction *PlayerCmdTranslator::psMethod_GetNumPlayers;
AptNativeFunction *PlayerCmdTranslator::psMethod_GetPlayerName;
AptNativeFunction *PlayerCmdTranslator::psMethod_GetPlayerLongName;
AptNativeFunction *PlayerCmdTranslator::psMethod_GetPlayerScore;
AptNativeFunction *PlayerCmdTranslator::psMethod_GetPlayerControllerIndex;

// 0x837C14C0
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void PlayerCmdTranslator::Initialize()
{
    APT_REGISTER_METHOD(GetNumPlayers);

    APT_REGISTER_METHOD(GetPlayerName);
    APT_REGISTER_METHOD(GetPlayerLongName);
    APT_REGISTER_METHOD(GetPlayerScore);
    APT_REGISTER_METHOD(GetPlayerControllerIndex);
}

// 0x837C15E8
/**
  \brief The number of players in the current game.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The player count as an integer.
*/
AptValue *PlayerCmdTranslator::sMethod_GetNumPlayers(AptValue *pThis, int nParams)
{
    BE::PlayersBackEnd *playersBackEnd = (BE::PlayersBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS);

    return AptValueFactory::CreateInteger(playersBackEnd->GetNumPlayers());
}

// 0x837C1628
/**
  \brief A player's (short) name.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the player index.
  \return         The name as a string.
*/
AptValue *PlayerCmdTranslator::sMethod_GetPlayerName(AptValue *pThis, int nParams)
{
    int playerIdx = GetIntParam(0);

    BE::PlayersBackEnd *playersBackEnd = (BE::PlayersBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS);

    return AptValueFactory::CreateString(playersBackEnd->GetPlayerName(playerIdx));
}

// 0x837C1678
/**
  \brief A player's long name.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the player index.
  \return         The long name as a string.
*/
AptValue *PlayerCmdTranslator::sMethod_GetPlayerLongName(AptValue *pThis, int nParams)
{
    int playerIdx = GetIntParam(0);

    BE::PlayersBackEnd *playersBackEnd = (BE::PlayersBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS);

    return AptValueFactory::CreateString(playersBackEnd->GetPlayerLongName(playerIdx));
}

// 0x837C16C8
/**
  \brief A player's score.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the player index.
  \return         The score as an integer.
*/
AptValue *PlayerCmdTranslator::sMethod_GetPlayerScore(AptValue *pThis, int nParams)
{
    int playerIdx = GetIntParam(0);
    BE::PlayersBackEnd *playersBackEnd = (BE::PlayersBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS);

    return AptValueFactory::CreateInteger(playersBackEnd->GetPlayerScore(playerIdx));
}

// 0x837C1718
/**
  \brief The controller index of a player.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the player index.
  \return         The controller index as an integer.
*/
AptValue *PlayerCmdTranslator::sMethod_GetPlayerControllerIndex(AptValue *pThis, int nParams)
{
    int playerIndex = GetIntParam(0);

    BE::PlayersBackEnd *playerBackEnd = (BE::PlayersBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS);
    return AptValueFactory::CreateInteger(playerBackEnd->GetPlayerControllerIndex(playerIndex));
}

} // namespace FE
} // namespace Sk8
