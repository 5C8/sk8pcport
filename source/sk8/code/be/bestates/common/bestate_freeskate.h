// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BackEndState_FreeSkate: back end state of free skating.

#ifndef BE_BESTATES_COMMON_BESTATE_FREESKATE_H
#define BE_BESTATES_COMMON_BESTATE_FREESKATE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"
#include "challenge/challengestatus.h"
#include "fe/fe_thumbnail.h"

namespace Sk8 {

/// Back end state of free skating (and the lobby of the challenges): sets the active mission type (online free skate in a
/// network game, none otherwise), shows the trick display in an offline game, refreshes the mini map, follows the general
/// HUD state (eSk8HUDGeneralState: SetState, OnEnterState, OnLeaveState; the incoming call overlay times out after
/// kbFEIncomingCallsoverlayTimeout) and shows or hides the HUD of a challenge type in the lobby (ShowLobbyHUD, HideLobbyHUD).
class BackEndState_FreeSkate : public BackEndState
{
    FE::eSk8HUDGeneralState mGeneralChallengeState;

public:
    BackEndState_FreeSkate();

    virtual void OnEnter();

    virtual void OnLeave();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    virtual void SetState(int state);

    virtual void OnUpdate(unsigned int dT);

protected:
    void OnLeaveState(FE::eSk8HUDGeneralState state);

    void OnEnterState(FE::eSk8HUDGeneralState state);

    void ShowLobbyHUD(Challenge::eChallengeTypes eventType);

    void HideLobbyHUD(Challenge::eChallengeTypes eventType);
};

} // namespace Sk8

#endif // BE_BESTATES_COMMON_BESTATE_FREESKATE_H
