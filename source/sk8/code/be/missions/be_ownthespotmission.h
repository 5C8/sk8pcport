// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::OwnTheSpotMissionBackEnd: mission back end of the Own The Spot challenge.

#ifndef BE_MISSIONS_BE_OWNTHESPOTMISSION_H
#define BE_MISSIONS_BE_OWNTHESPOTMISSION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be_basemission.h"

namespace Sk8 {
namespace BE {

/// Mission back end of the Own The Spot challenge: tracks whether the player is in the spot challenge zone,
/// the overlay state (intro, outro, abort), the first-time flag, the failure reason (wiped out, did not beat the
/// ABD goal, missed the spot, wrong trick), the current OTS spot id and the boundary state, and supplies the
/// race HUD values and titles for the mission.
class OwnTheSpotMissionBackEnd : public BaseMissionBackEnd
{
public:
    /// Overlay phase of the challenge.
    enum eOwnTheSpotOverlayState
    {
        eOwnTheSpotState_None = 0,
        eOwnTheSpotState_StartIntro = 1,
        eOwnTheSpotState_StartOutro = 2,
        eOwnTheSpotState_Abort = 3,
    };

    /// Why the spot challenge failed.
    enum eSpotMissionFailed
    {
        eSpotMissionFailed_Unknown = 0,
        eSpotMissionFailed_WipedOut = 1,
        eSpotMissionFailed_DidntBeatABD = 2,
        eSpotMissionFailed_MissedTheSpot = 3,
        eSpotMissionFailed_WrongTrick = 4,
        eSpotMissionFailed_Count = 5,
    };

private:
    bool mbInSpotChallengeZone;
    bool mbSpotChallengeFirstTime;
    OwnTheSpotMissionBackEnd::eSpotMissionFailed mSpotChallengeFailedState;
    OwnTheSpotMissionBackEnd::eOwnTheSpotOverlayState mSpotOverlayState;
    int mActivePlayerIndex;
    unsigned __int64 mCurrentOTS;
    int mCurrentBoundaryState;
    bool mSessionMarkerOverride;

public:
    OwnTheSpotMissionBackEnd();

    virtual ~OwnTheSpotMissionBackEnd();

    void Init();

    void Purge();

    void SetOwnTheSpotState(OwnTheSpotMissionBackEnd::eOwnTheSpotOverlayState);

    OwnTheSpotMissionBackEnd::eOwnTheSpotOverlayState GetOwnTheSpotState();

    void SetObjectiveValues(int intGoalABD);

    void SetFirstTime(bool bDone);

    bool GetFirstTime();

    void SetInZone(bool bInZone);

    bool GetInZone();

    void SetFailedResult(OwnTheSpotMissionBackEnd::eSpotMissionFailed state);

    OwnTheSpotMissionBackEnd::eSpotMissionFailed GetFailedResult();

    const char *GetFailedText();

    virtual const char *GetTitle();

    virtual bool GetIsTurnBased();

    virtual void OnLeaderboardRefresh();

    virtual bool GetLeaderboardDoRefreshOnButtonPress();

    virtual void SetLeaderboardType(eLeaderboardType leaderboardType);

    virtual const char *GetRaceHUDCurrentPlayerValue();

    virtual const char *GetRaceHUDPlayerValue(int playerIndex);

    virtual const char *GetRaceHUDLapField();

    void Reset();

    virtual void SetWinState(bool bEnable);

    unsigned __int64 GetCurrentOTS();

    void SetCurrentOTS(unsigned __int64);

    int GetBoundaryState();

    void SetBoundaryState(int intNewState);

    bool IsSessionMarkerOverrideSet();

    void SetSessionMarkerOverride(bool boolValue);

protected:
    virtual void GrabDataFromDatabase();
};

} // namespace BE
} // namespace Sk8

#endif // BE_MISSIONS_BE_OWNTHESPOTMISSION_H
