// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BackEndState_SkateChallenge: back end state of the SKATE challenge.

#ifndef BE_BESTATES_SKATECHALLENGE_BESTATE_SKATECHALLENGE_H
#define BE_BESTATES_SKATECHALLENGE_BESTATE_SKATECHALLENGE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"
#include "fe/fe_thumbnail.h"

namespace Sk8 {

/// Back end state of the SKATE challenge (eChallengeTypes_SKATE): OnEnter sets the active mission type and hides the
/// mini map (single player) and the trick display, OnLeave hides the HUD and restores both; SetState leaves and enters
/// the eSk8HUDSkateState states, which open the eChallengeHud_SkateChallenge HUD and set its screen state for the
/// round, leader and follower stages; in the Leaderboard state OnUpdate waits 2700 timer units and then pushes the
/// final or online leaderboard (online and party play missions only); ReceiveInput returns false and OnLeaveState is
/// empty.
class BackEndState_SkateChallenge : public BackEndState
{
    FE::eSk8HUDSkateState mSkateChallengeState;

public:
    BackEndState_SkateChallenge();

    virtual void OnEnter();

    virtual void OnUpdate(unsigned int dT);

    virtual void OnLeave();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    virtual void SetState(int state);

protected:
    void OnLeaveState(FE::eSk8HUDSkateState state);

    void OnEnterState(FE::eSk8HUDSkateState state);
};

} // namespace Sk8

#endif // BE_BESTATES_SKATECHALLENGE_BESTATE_SKATECHALLENGE_H
