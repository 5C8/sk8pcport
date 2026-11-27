// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BackEndState_FollowMeChallenge: back end state of the follow me challenge.

#ifndef BE_BESTATES_FOLLOWMECHALLENGE_BESTATE_FOLLOWMECHALLENGE_H
#define BE_BESTATES_FOLLOWMECHALLENGE_BESTATE_FOLLOWMECHALLENGE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"
#include "fe/fe_thumbnail.h"

namespace Sk8 {

/// Back end state of the follow me challenge (eChallengeTypes_Follow): OnEnter sets the active mission type and shows the
/// mini map, SetState switches between the HUD states (eSk8HUDFollowMeState); in the outro the menu choice leads to
/// another state depending on whether the challenge was successful (mbChallengeSuccessful), and the summary overlay
/// (loaded by SummaryOverlayLoaded, destroyed by ClearSummaryOverlay) shows success or failure.
class BackEndState_FollowMeChallenge : public BackEndState
{
    FE::eSk8HUDFollowMeState mFollowMeChallengeState;
    static bool mbChallengeSuccessful;
    bool mbPlayingNISI;
    int mFollowMeSummaryOverlayId;
    unsigned int mCurrentTimer;

public:
    BackEndState_FollowMeChallenge();

    virtual void OnEnter();

    virtual void OnUpdate(unsigned int dT);

    virtual void OnLeave();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    virtual void OnMenuSelect(int menuId, int index, const char *pItemText);

    virtual void SetState(int state);

protected:
    void OnLeaveState(FE::eSk8HUDFollowMeState state);

    void OnEnterState(FE::eSk8HUDFollowMeState state);

private:
    void ClearSummaryOverlay();

    static void SummaryOverlayLoaded(int screenId, void *pObject);
};

} // namespace Sk8

#endif // BE_BESTATES_FOLLOWMECHALLENGE_BESTATE_FOLLOWMECHALLENGE_H
