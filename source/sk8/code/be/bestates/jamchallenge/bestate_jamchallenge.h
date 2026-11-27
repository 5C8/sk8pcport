// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BackEndState_JamChallenge: back end state of the jam challenge.

#ifndef BE_BESTATES_JAMCHALLENGE_BESTATE_JAMCHALLENGE_H
#define BE_BESTATES_JAMCHALLENGE_BESTATE_JAMCHALLENGE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"
#include "fe/fe_thumbnail.h"

namespace Sk8 {

/// Back end state of the jam challenge (eChallengeTypes_Jam): sets the active mission type, hides the mini map in a single
/// player game, switches between the jam HUD states (SetState, OnEnterState, OnLeaveState) and shows the round leaderboard
/// for a fixed time (2700 timer units) before choosing the leaderboard type.
class BackEndState_JamChallenge : public BackEndState
{
    FE::eSk8HUDJamState mJamState;

public:
    virtual void OnEnter();

    virtual void OnLeave();

    virtual void SetState(int state);

    virtual void OnUpdate(unsigned int dT);

protected:
    void OnLeaveState(FE::eSk8HUDJamState state);

    void OnEnterState(FE::eSk8HUDJamState state);
};

} // namespace Sk8

#endif // BE_BESTATES_JAMCHALLENGE_BESTATE_JAMCHALLENGE_H
