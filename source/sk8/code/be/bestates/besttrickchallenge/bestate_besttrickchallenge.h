// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BackEndState_BestTrickChallenge: back end state of the best trick challenge.

#ifndef BE_BESTATES_BESTTRICKCHALLENGE_BESTATE_BESTTRICKCHALLENGE_H
#define BE_BESTATES_BESTTRICKCHALLENGE_BESTATE_BESTTRICKCHALLENGE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"
#include "fe/fe_thumbnail.h"

namespace Sk8 {

/// Back end state of the best trick challenge: sets the active mission type, hides the mini map in a single player game,
/// switches between the best trick HUD states (SetState leaves the old state and enters the new one) and shows the round
/// leaderboard for a fixed time (2700 timer units) before choosing the leaderboard type (round, final or online) and moving on.
class BackEndState_BestTrickChallenge : public BackEndState
{
    FE::eSk8HUDBestTrickState mBestTrickState;

public:
    BackEndState_BestTrickChallenge();

    virtual void OnEnter();

    virtual void OnLeave();

    virtual void OnUpdate(unsigned int dT);

    virtual void SetState(int state);

protected:
    void OnLeaveState(FE::eSk8HUDBestTrickState state);

    void OnEnterState(FE::eSk8HUDBestTrickState state);
};

} // namespace Sk8

#endif // BE_BESTATES_BESTTRICKCHALLENGE_BESTATE_BESTTRICKCHALLENGE_H
