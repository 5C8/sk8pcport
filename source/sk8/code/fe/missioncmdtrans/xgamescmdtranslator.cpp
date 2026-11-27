// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::XGamesCmdTranslator: the X Games events' HUD Apt command translator (standings table, players, rounds,
/// positions and the leaderboard menu selection, from the street skating / mega ramp mission back ends).

#include "xgamescmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/be_players.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/xgameschallenge/bestate_xgames_leaderboard.h"
#include "be/missions/be_megarampmission.h"
#include "be/missions/be_missionmanager.h"
#include "be/missions/be_streetskatingmission.h"

namespace Sk8 {
namespace FE {

/// The back-end state manager singleton (owner of the X Games leaderboard state).
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;

enum
{
    kNumStandingsColumns = 3,   ///< Cells in one row of the X Games standings table.
    kNumMegaRampPlayers = 6     ///< Skaters in a mega ramp event (street skating asks the players back end).
};

AptNativeFunction *XGamesCmdTranslator::psMethod_GetStandingsSlotTitle;
AptNativeFunction *XGamesCmdTranslator::psMethod_GetStandingsSlotValue;
AptNativeFunction *XGamesCmdTranslator::psMethod_GetStandingsRow;
AptNativeFunction *XGamesCmdTranslator::psMethod_GetNumPlayers;
AptNativeFunction *XGamesCmdTranslator::psMethod_GetCurrentRound;
AptNativeFunction *XGamesCmdTranslator::psMethod_GetPlayerName;
AptNativeFunction *XGamesCmdTranslator::psMethod_GetCurrentPlayerPosition;
AptNativeFunction *XGamesCmdTranslator::psMethod_GetForfeitTimeLeft;
AptNativeFunction *XGamesCmdTranslator::psMethod_GetLeaderboardSelectedOption;

// 0x837F7830
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void XGamesCmdTranslator::Initialize()
{
    APT_REGISTER_METHOD(GetStandingsSlotTitle);
    APT_REGISTER_METHOD(GetStandingsSlotValue);
    APT_REGISTER_METHOD(GetStandingsRow);

    APT_REGISTER_METHOD(GetNumPlayers);
    APT_REGISTER_METHOD(GetCurrentRound);
    APT_REGISTER_METHOD(GetPlayerName);
    APT_REGISTER_METHOD(GetCurrentPlayerPosition);

    APT_REGISTER_METHOD(GetForfeitTimeLeft);
    APT_REGISTER_METHOD(GetLeaderboardSelectedOption);
}

// 0x837F7A28
/**
  \brief The title of one summary slot of the active event's standings.
  \param pThis    Unused.
  \param nParams  One: the slot (parameter 0).
  \return         The title as a string.
*/
AptValue *XGamesCmdTranslator::sMethod_GetStandingsSlotTitle(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    const char *pText = Sk8::BE::MissionBackEndManager::GetActiveMission()->GetXGamesStandingsSlotTitle(index);
    return AptValueFactory::CreateString(pText);
}

// 0x837F7A88
/**
  \brief The value of one summary slot of the active event's standings.
  \param pThis    Unused.
  \param nParams  One: the slot (parameter 0).
  \return         The value as a string.
*/
AptValue *XGamesCmdTranslator::sMethod_GetStandingsSlotValue(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    const char *pValue = Sk8::BE::MissionBackEndManager::GetActiveMission()->GetXGamesStandingsSlotValue(index);
    return AptValueFactory::CreateString(pValue);
}

// 0x837F7AE8
/**
  \brief One row of the active event's standings table.
  \param pThis    Unused.
  \param nParams  One: the row (parameter 0).
  \return         An array of the row's cell texts.
*/
AptValue *XGamesCmdTranslator::sMethod_GetStandingsRow(AptValue *pThis, int nParams)
{
    int row = GetIntParam(0);
    AptValue *retval = NULL;
    AptValue **detailsArray = new (kMemCategory_FE, "Apt-Param", EA::Allocator::MEM_PERM) AptValue *[kNumStandingsColumns];

    for (int i = 0; i < kNumStandingsColumns; i++)
    {
        const char *pText = Sk8::BE::MissionBackEndManager::GetActiveMission()->GetXGamesStandingsCellText(row, i);
        detailsArray[i] = AptValueFactory::CreateString(pText);
    }
    retval = AptValueFactory::CreateArray(kNumStandingsColumns, detailsArray);
    delete[] detailsArray;
    return retval;
}

// 0x837F7BE0
/**
  \brief The number of skaters in the active X Games event.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
AptValue *XGamesCmdTranslator::sMethod_GetNumPlayers(AptValue *pThis, int nParams)
{

    Sk8::Challenge::eChallengeTypes challengeType = Sk8::BE::MissionBackEndManager::GetActiveMissionType();

    if (challengeType == Sk8::Challenge::eChallengeTypes_StreetSkating)
    {
        Sk8::BE::PlayersBackEnd *playersBE = static_cast<Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS));
        return AptValueFactory::CreateInteger(playersBE->GetNumPlayers());
    }
    else
    {
        return AptValueFactory::CreateInteger(kNumMegaRampPlayers);
    }
}

// 0x837F7C40
/**
  \brief The round the active event is in.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The round as an integer.
*/
AptValue *XGamesCmdTranslator::sMethod_GetCurrentRound(AptValue *pThis, int nParams)
{
    int round = Sk8::BE::MissionBackEndManager::GetActiveMission()->GetCurrentRound();

    return AptValueFactory::CreateInteger(round);
}

// 0x837F7C78
/**
  \brief A skater's full name: from the players back end in street skating, from the mega ramp event otherwise.
  \param pThis    Unused.
  \param nParams  One: the skater index (parameter 0).
  \return         The name as a string.
*/
AptValue *XGamesCmdTranslator::sMethod_GetPlayerName(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    Sk8::Challenge::eChallengeTypes challengeType = Sk8::BE::MissionBackEndManager::GetActiveMissionType();

    const Sk8::BE::PlayersBackEnd *playerBackEnd = static_cast<const Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS));

    if (challengeType == Sk8::Challenge::eChallengeTypes_StreetSkating)
    {
        return AptValueFactory::CreateString(playerBackEnd->GetPlayerLongName(index));
    }
    else
    {
        return AptValueFactory::CreateString(Sk8::BE::MissionBackEndManager::GetMegaRampMission()->GetPlayerLongName(index));
    }

}

// 0x837F7D00
/**
  \brief The local player's position: the round rank or the overall rank in street skating, the overall rank in the mega ramp.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The rank as an integer.
*/
AptValue *XGamesCmdTranslator::sMethod_GetCurrentPlayerPosition(AptValue *pThis, int nParams)
{
    int rank = 0;
    Sk8::Challenge::eChallengeTypes challengeType = Sk8::BE::MissionBackEndManager::GetActiveMissionType();

    if (challengeType == Sk8::Challenge::eChallengeTypes_StreetSkating)
    {
        if (Sk8::BE::MissionBackEndManager::GetActiveMission()->GetLeaderboardType() == Sk8::BE::eLeaderboardType_Round)
        {
            const Sk8::BE::PlayersBackEnd *playerBackEnd = static_cast<const Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS));
            rank = playerBackEnd->GetPlayerRank(0);
        }
        else
        {
            rank = Sk8::BE::MissionBackEndManager::GetStreetSkatingMission()->GetOverallRank(0);
        }
    }
    else
    {
        rank = Sk8::BE::MissionBackEndManager::GetMegaRampMission()->GetOverallRank(0);
    }
    return AptValueFactory::CreateInteger(rank);
}

// 0x837F7DB8
/**
  \brief The time left before the player forfeits the street skating round.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The time in seconds as an integer.
*/
AptValue *XGamesCmdTranslator::sMethod_GetForfeitTimeLeft(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateInteger(Sk8::BE::MissionBackEndManager::GetStreetSkatingMission()->GetForfeitTimeLeft());
}

// 0x837F7DE8
/**
  \brief The option selected in the X Games leaderboard menu.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The option index as an integer.
*/
AptValue *XGamesCmdTranslator::sMethod_GetLeaderboardSelectedOption(AptValue *pThis, int nParams)
{
    const Sk8::BackEndState_XGamesLeaderBoard *be_lb = static_cast<const Sk8::BackEndState_XGamesLeaderBoard *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_XGamesLeaderBoard));
    return AptValueFactory::CreateInteger(be_lb->GetSelectedOption());
}

} // namespace FE
} // namespace Sk8
