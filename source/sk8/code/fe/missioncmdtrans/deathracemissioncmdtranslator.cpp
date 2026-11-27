// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::DeathRaceMissionCmdTranslator: the death race HUD's Apt command translator (race setup, lap and race
/// times, gates, penalties and the racers' standings, from the death race back end and the challenge status).

#include "deathracemissioncmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/missions/be_deathracemission.h"
#include "be/missions/be_missionmanager.h"
#include "challenge/online/challengeonlinemanager.h"
#include "challenge/sk8challengesystem.h"
#include "Localizer/localizer.hpp"

/// The simulation singleton (owner of the challenge system and its status).
typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > TheSimulation;

namespace Sk8 {
namespace FE {

AptNativeFunction *DeathRaceMissionCmdTranslator::psMethod_GetTitle;
AptNativeFunction *DeathRaceMissionCmdTranslator::psMethod_GetDescription;
AptNativeFunction *DeathRaceMissionCmdTranslator::psMethod_IsPlayerFinished;
AptNativeFunction *DeathRaceMissionCmdTranslator::psMethod_GetInitialSetupRaceData;
AptNativeFunction *DeathRaceMissionCmdTranslator::psMethod_GetLapTime;
AptNativeFunction *DeathRaceMissionCmdTranslator::psMethod_GetRaceTime;
AptNativeFunction *DeathRaceMissionCmdTranslator::psMethod_GetPlayerPosition;
AptNativeFunction *DeathRaceMissionCmdTranslator::psMethod_GetRaceData;
AptNativeFunction *DeathRaceMissionCmdTranslator::psMethod_GetGatesMissedAllowed;
AptNativeFunction *DeathRaceMissionCmdTranslator::psMethod_GetPenaltyTime;
AptNativeFunction *DeathRaceMissionCmdTranslator::psMethod_GetGatesMissed;
AptNativeFunction *DeathRaceMissionCmdTranslator::psMethod_GetTotalGates;
AptNativeFunction *DeathRaceMissionCmdTranslator::psMethod_GetExpiringTime;
AptNativeFunction *DeathRaceMissionCmdTranslator::psMethod_GetIsDNF;
AptNativeFunction *DeathRaceMissionCmdTranslator::psMethod_IsDeathRace;
AptNativeFunction *DeathRaceMissionCmdTranslator::psMethod_GetCurrentGate;

// 0x837F4E58
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void DeathRaceMissionCmdTranslator::Initialize()
{
    APT_REGISTER_METHOD(GetTitle);
    APT_REGISTER_METHOD(GetDescription);
    APT_REGISTER_METHOD(GetInitialSetupRaceData);
    APT_REGISTER_METHOD(GetRaceData);
    APT_REGISTER_METHOD(GetLapTime);
    APT_REGISTER_METHOD(GetRaceTime);
    APT_REGISTER_METHOD(GetPlayerPosition);
    APT_REGISTER_METHOD(GetGatesMissedAllowed);
    APT_REGISTER_METHOD(GetTotalGates);
    APT_REGISTER_METHOD(GetGatesMissed);
    APT_REGISTER_METHOD(GetCurrentGate);
    APT_REGISTER_METHOD(IsPlayerFinished);
    APT_REGISTER_METHOD(GetPenaltyTime);
    APT_REGISTER_METHOD(GetExpiringTime);
    APT_REGISTER_METHOD(GetIsDNF);

    APT_REGISTER_METHOD(IsDeathRace);
}

// 0x837F51B8
/**
  \brief The death race's title.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The title as a string.
*/
AptValue *DeathRaceMissionCmdTranslator::sMethod_GetTitle(AptValue *pThis, int nParams)
{
    const char *pTitle = Sk8::BE::MissionBackEndManager::GetDeathRaceMission()->GetTitle();
    return AptValueFactory::CreateString(pTitle);
}

// 0x837F5208
/**
  \brief The death race's description.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The description as a string.
*/
AptValue *DeathRaceMissionCmdTranslator::sMethod_GetDescription(AptValue *pThis, int nParams)
{
    const char *pTitle = Sk8::BE::MissionBackEndManager::GetDeathRaceMission()->GetDescription();
    return AptValueFactory::CreateString(pTitle);
}

// 0x837F5258
/**
  \brief Whether the racer at a rank has finished.
  \param pThis    Unused.
  \param nParams  Unused; parameter 0 is the rank.
  \return         A boolean.
*/
AptValue *DeathRaceMissionCmdTranslator::sMethod_IsPlayerFinished(AptValue *pThis, int nParams)
{
    Sk8::Challenge::cChallengeStatus &cs = TheSimulation::Get().GetChallengeSys().GetChallengeStatus();
    int pos = GetIntParam(0);
    return AptValueFactory::CreateBoolean(cs.GetSkaterInfoByRank(pos).GetIsFinished());
}

// 0x837F52B0
/**
  \brief Reads the race from the database and gives its setup.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         An array of three integers: number of laps, number of gates, number of skaters.
*/
AptValue *DeathRaceMissionCmdTranslator::sMethod_GetInitialSetupRaceData(AptValue *pThis, int nParams)
{
    Sk8::BE::DeathRaceMissionBackEnd *raceBE = Sk8::BE::MissionBackEndManager::GetDeathRaceMission();
    raceBE->GrabDataFromDatabase();

    AptValue *retval = NULL;
    const int detailsItems = 3;
    AptValue *detailsArray[detailsItems];

    detailsArray[0] = AptValueFactory::CreateInteger(raceBE->GetTotalLaps());
    detailsArray[1] = AptValueFactory::CreateInteger(raceBE->GetTotalGates());
    detailsArray[2] = AptValueFactory::CreateInteger(raceBE->GetNumberOfSkaters());

    retval = AptValueFactory::CreateArray(detailsItems, detailsArray);

    return retval;
}

// 0x837F5348
/**
  \brief The player's current lap time.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The localized time as a string.
*/
AptValue *DeathRaceMissionCmdTranslator::sMethod_GetLapTime(AptValue *pThis, int nParams)
{
    char timeStrToLocalize[128];

    LocalizeTime(timeStrToLocalize, Sk8::BE::MissionBackEndManager::GetDeathRaceMission()->GetPlayerLapTime());

    return AptValueFactory::CreateString(timeStrToLocalize);
}

// 0x837F5388
/**
  \brief The total race time.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The localized time as a string.
*/
AptValue *DeathRaceMissionCmdTranslator::sMethod_GetRaceTime(AptValue *pThis, int nParams)
{
    char timeStrToLocalize[128];

    LocalizeTime(timeStrToLocalize, Sk8::BE::MissionBackEndManager::GetDeathRaceMission()->GetTotalRaceTime());

    return AptValueFactory::CreateString(timeStrToLocalize);
}

// 0x837F53C8
/**
  \brief The player's position in the race.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The position as an integer.
*/
AptValue *DeathRaceMissionCmdTranslator::sMethod_GetPlayerPosition(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateInteger(Sk8::BE::MissionBackEndManager::GetDeathRaceMission()->GetPlayerPosition());
}

// 0x837F53F8
/**
  \brief Unused by the game: always undefined.
  \param pThis    Unused.
  \param nParams  Unused.
*/
AptValue *DeathRaceMissionCmdTranslator::sMethod_GetRaceData(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateUndefined();

}

// 0x837F5420
/**
  \brief How many gates a racer may miss.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
AptValue *DeathRaceMissionCmdTranslator::sMethod_GetGatesMissedAllowed(AptValue *pThis, int nParams)
{
    const Sk8::Challenge::cChallengeStatus &cs = TheSimulation::Get().GetChallengeSys().GetChallengeStatus();


    return AptValueFactory::CreateInteger(cs.GetMaxAllowedGateMissing());
}

// 0x837F5468
/**
  \brief The penalty time of the racer at a rank, as localized text.
  \param pThis    Unused.
  \param nParams  Unused; parameter 0 is the rank.
  \return         The text as a string.
*/
#line 115
AptValue *DeathRaceMissionCmdTranslator::sMethod_GetPenaltyTime(AptValue *pThis, int nParams)
{
    Sk8::Challenge::cChallengeStatus &cs = TheSimulation::Get().GetChallengeSys().GetChallengeStatus();
    int pos = GetIntParam(0);

    char localizedString[512];


    unsigned int loc_id = 0xB0EFD81C;

    int penTime = static_cast<int>(cs.GetSkaterInfoByRank(pos).GetPenaltyTime());

    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(false);
    unsigned int length = EA::Localizer::LocalizerManager::FormatString(localizedString, loc_id, penTime);

    XCORE_ASSERT_MSG(length <= 511, "Length of localized cannot exceed 511 characters.");

    return AptValueFactory::CreateString(localizedString);
}

// 0x837F5538
/**
  \brief How many gates the local player has missed.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
AptValue *DeathRaceMissionCmdTranslator::sMethod_GetGatesMissed(AptValue *pThis, int nParams)
{
    Sk8::Challenge::cChallengeStatus &cs = TheSimulation::Get().GetChallengeSys().GetChallengeStatus();

    return AptValueFactory::CreateInteger(cs.GetSkaterInfo(cs.GetLocalPlayerID()).GetWayPointMissed());
}

// 0x837F5590
/**
  \brief The number of gates to pass: every lap's gates, or for a one-lap race all but the start gate.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
AptValue *DeathRaceMissionCmdTranslator::sMethod_GetTotalGates(AptValue *pThis, int nParams)
{
    Sk8::Challenge::cChallengeStatus &cs = TheSimulation::Get().GetChallengeSys().GetChallengeStatus();

    const int numLaps = cs.GetNumLaps();

    if (numLaps > 1)
        return AptValueFactory::CreateInteger(cs.GetNumWayPoints() * numLaps);
    else
        return AptValueFactory::CreateInteger(cs.GetNumWayPoints() - 1);
}

// 0x837F5610
/**
  \brief The challenge's time left, in seconds.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The time as an integer.
*/
AptValue *DeathRaceMissionCmdTranslator::sMethod_GetExpiringTime(AptValue *pThis, int nParams)
{
    Sk8::Challenge::cChallengeStatus &cs = TheSimulation::Get().GetChallengeSys().GetChallengeStatus();

    return AptValueFactory::CreateInteger(static_cast<int>(cs.GetExpiringTime()));
}

// 0x837F5668
/**
  \brief Whether the racer at a rank did not finish.
  \param pThis    Unused.
  \param nParams  Unused; parameter 0 is the rank.
  \return         A boolean.
*/
AptValue *DeathRaceMissionCmdTranslator::sMethod_GetIsDNF(AptValue *pThis, int nParams)
{
    Sk8::Challenge::cChallengeStatus &cs = TheSimulation::Get().GetChallengeSys().GetChallengeStatus();
    int pos = GetIntParam(0);

    return AptValueFactory::CreateBoolean(cs.GetSkaterInfoByRank(pos).GetIsDNF());
}

// 0x837F56C0
/**
  \brief Whether the active mission is a death race.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
AptValue *DeathRaceMissionCmdTranslator::sMethod_IsDeathRace(AptValue *pThis, int nParams)
{
    if (Sk8::BE::MissionBackEndManager::GetActiveMissionType() == Sk8::Challenge::eChallengeTypes_DeathRace)
        return AptValueFactory::CreateBoolean(true);

    return AptValueFactory::CreateBoolean(false);
}

// 0x837F5708
/**
  \brief The local player's gate count: the last gate passed, plus the gates of the completed laps in a race of
         several laps.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The gate number as an integer.
*/
AptValue *DeathRaceMissionCmdTranslator::sMethod_GetCurrentGate(AptValue *pThis, int nParams)
{
    Sk8::Challenge::cChallengeStatus &cs = TheSimulation::Get().GetChallengeSys().GetChallengeStatus();

    const int index = Sk8::Challenge::ChallengeOnlineManager::GetLocalPlayerIndex();
    const int numLaps = cs.GetNumLaps();
    const int lapsCompleted = cs.GetSkaterInfo(index).GetLapsCompleted();
    int currentGate = cs.GetSkaterInfo(index).GetLastWayPoint();

    if (numLaps > 1)
    {
        currentGate += lapsCompleted * cs.GetNumWayPoints();
    }

    return AptValueFactory::CreateInteger(currentGate);
}

// 0x837F57B0
/**
  \brief Formats a time as localized hours, minutes, seconds and hundredths.
  \param localizedTimeStr  Output buffer.
  \param time              The time in seconds (negative counts as 0).
*/
void DeathRaceMissionCmdTranslator::LocalizeTime(char *localizedTimeStr, float time)
{
    if (time < 0.0f)
    {
        time = 0.0f;
    }

    int hours = static_cast<int>(time / 3600.0f);
    int minutes = static_cast<int>(time / 60.0f - hours * 60);
    int seconds = static_cast<int>(time - hours * 60 * 60 - minutes * 60);
    // The "milliseconds" are hundredths of a second.
    int milliseconds = static_cast<int>((time - static_cast<int>(time)) * 100.0f);

    EA::Localizer::LocalizerManager::FormatTime(localizedTimeStr, hours, minutes, seconds, milliseconds, false, 0);
}

} // namespace FE
} // namespace Sk8
