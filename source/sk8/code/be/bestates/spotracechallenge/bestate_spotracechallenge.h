// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BackEndState_SpotRaceChallenge: back end state of the spot race challenge.

#ifndef BE_BESTATES_SPOTRACECHALLENGE_BESTATE_SPOTRACECHALLENGE_H
#define BE_BESTATES_SPOTRACECHALLENGE_BESTATE_SPOTRACECHALLENGE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"
#include "fe/fe_thumbnail.h"

namespace Sk8 {

/// Back end state of the spot race challenge (eChallengeTypes_SpotRace): OnEnter sets the active mission type,
/// re-enters the saved eSk8HUDSpotRaceState (Unknown after a leaderboard state) and shows the mini map; OnEnterState
/// sets the screen state of the eChallengeHud_SpotRaceChallenge HUD (countdown, active, leaderboards, hide, left area,
/// spot complete, time expiring); OnUpdate returns to the Active state 800 timer units after a completed spot
/// (MESSAGE_TIMEOUT is 800) and pushes the online leaderboard 2700 timer units after a round leaderboard; OnLeave hides
/// the HUD and the online timer and, in online missions, the spectator HUD.
class BackEndState_SpotRaceChallenge : public BackEndState
{
    static const unsigned int MESSAGE_TIMEOUT = 800;
    FE::eSk8HUDSpotRaceState mSpotRaceState;

public:
    BackEndState_SpotRaceChallenge();

    virtual void OnEnter();

    virtual void OnUpdate(unsigned int dT);

    virtual void OnLeave();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    virtual void SetState(int state);

protected:
    void OnLeaveState(FE::eSk8HUDSpotRaceState state);

    void OnEnterState(FE::eSk8HUDSpotRaceState state);
};

} // namespace Sk8

#endif // BE_BESTATES_SPOTRACECHALLENGE_BESTATE_SPOTRACECHALLENGE_H
