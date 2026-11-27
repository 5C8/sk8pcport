// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::MissionCmdTranslator: the "Mission" Apt command translator.

#ifndef FE_GLOBALCMDTRANS_MISSIONCMDTRANSLATOR_H
#define FE_GLOBALCMDTRANS_MISSIONCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions for mission (challenge) screens and HUDs: titles, rewards, objectives, players and positions,
/// sign-up and end-of-mission options, race/timer HUD texts and icons.
class MissionCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GetNumberOfMissions;
    static AptNativeFunction *psMethod_GetEventCash;
    static AptNativeFunction *psMethod_GetSponsorCash;
    static AptNativeFunction *psMethod_GetChallengeTypeName;
    static AptNativeFunction *psMethod_GetChallengeTypeNameFromType;
    static AptNativeFunction *psMethod_GetChallengeType;
    static AptNativeFunction *psMethod_GetTitle;
    static AptNativeFunction *psMethod_GetDescription;
    static AptNativeFunction *psMethod_GetLocation;
    static AptNativeFunction *psMethod_GetCurrentScore;
    static AptNativeFunction *psMethod_GetCurrentTime;
    static AptNativeFunction *psMethod_GetObjectiveTitle;
    static AptNativeFunction *psMethod_GetObjectiveResult;
    static AptNativeFunction *psMethod_GetObjectiveStatus;
    static AptNativeFunction *psMethod_GetObjectiveCount;
    static AptNativeFunction *psMethod_GetObjectiveType;
    static AptNativeFunction *psMethod_GetNumberOfPlayers;
    static AptNativeFunction *psMethod_GetCurrentPlayerPosition;
    static AptNativeFunction *psMethod_GetActivePlayerIndex;
    static AptNativeFunction *psMethod_GetOnlineFreeskatePositions;
    static AptNativeFunction *psMethod_GetIsTurnBased;
    static AptNativeFunction *psMethod_GetLocalPlayerIndex;
    static AptNativeFunction *psMethod_GetPlayersData;
    static AptNativeFunction *psMethod_GetIsOnlineMission;
    static AptNativeFunction *psMethod_GetIsLocalPlayerObserver;
    static AptNativeFunction *psMethod_GetIsRankedMission;
    static AptNativeFunction *psMethod_GetIsPartyPlayMission;
    static AptNativeFunction *psMethod_GetNumEndMissionOptions;
    static AptNativeFunction *psMethod_GetEndMissionOptionText;
    static AptNativeFunction *psMethod_GetNumSignUpOptions;
    static AptNativeFunction *psMethod_GetSignUpOption;
    static AptNativeFunction *psMethod_GetSignupMissionType;
    static AptNativeFunction *psMethod_GetSignupMissionPath;
    static AptNativeFunction *psMethod_GetRaceHUDTitle;
    static AptNativeFunction *psMethod_GetRaceHUDStyle;
    static AptNativeFunction *psMethod_GetRaceHUDCurrentPlayerValue;
    static AptNativeFunction *psMethod_GetRaceHUDLapField;
    static AptNativeFunction *psMethod_GetTimerHUDText;
    static AptNativeFunction *psMethod_GetDistanceHUDText;
    static AptNativeFunction *psMethod_GetSpotRaceObjective;
    static AptNativeFunction *psMethod_GetOldSpotRaceObjective;
    static AptNativeFunction *psMethod_UpdateRaceHUDMissionData;
    static AptNativeFunction *psMethod_GetWinState;
    static AptNativeFunction *psMethod_GetIconString;
    static AptNativeFunction *psMethod_GetChallengeIconString;
    static AptNativeFunction *psMethod_GetViewingPlayerName;
    static AptNativeFunction *psMethod_GetTeleportOverlayTitle;
    static AptNativeFunction *psMethod_GetTeleportOverlayIconString;
    static AptNativeFunction *psMethod_GetIsMissionInactive;

    MissionCmdTranslator()
    : AptBaseCmdTranslator("Mission")
    {
    }

    virtual ~MissionCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_GetNumberOfMissions(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetEventCash(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetSponsorCash(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetChallengeTypeName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetChallengeTypeNameFromType(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetChallengeType(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTitle(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetDescription(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLocation(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCurrentScore(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCurrentTime(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetObjectiveTitle(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetObjectiveResult(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetObjectiveStatus(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetObjectiveCount(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetObjectiveType(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetNumberOfPlayers(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCurrentPlayerPosition(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetActivePlayerIndex(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetOnlineFreeskatePositions(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetIsTurnBased(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLocalPlayerIndex(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetPlayersData(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetIsOnlineMission(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetIsLocalPlayerObserver(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetIsRankedMission(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetIsPartyPlayMission(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetNumEndMissionOptions(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetEndMissionOptionText(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetNumSignUpOptions(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetSignUpOption(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetSignupMissionType(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetSignupMissionPath(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetRaceHUDTitle(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetRaceHUDStyle(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetRaceHUDCurrentPlayerValue(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetRaceHUDLapField(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTimerHUDText(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetDistanceHUDText(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetSpotRaceObjective(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetOldSpotRaceObjective(AptValue *pThis, int nParams);

    static AptValue *sMethod_UpdateRaceHUDMissionData(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetWinState(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetIconString(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetChallengeIconString(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetViewingPlayerName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTeleportOverlayTitle(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTeleportOverlayIconString(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetIsMissionInactive(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_GLOBALCMDTRANS_MISSIONCMDTRANSLATOR_H
