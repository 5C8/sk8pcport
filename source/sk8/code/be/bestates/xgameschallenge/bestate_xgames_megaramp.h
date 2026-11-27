// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_XGamesMegaramp: back-end state of the X Games Megaramp challenge HUD.

#ifndef BE_BESTATES_XGAMESCHALLENGE_BESTATE_XGAMES_MEGARAMP_H
#define BE_BESTATES_XGAMESCHALLENGE_BESTATE_XGAMES_MEGARAMP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"
#include "fe/fe_thumbnail.h"

namespace Sk8 {

/// Back-end state of the X Games Megaramp challenge HUD (mMegarampState is its FE::eSk8HUDMegarampState): OnEnter makes
/// megaramp the active mission type and hides the mini map, SetState switches the HUD to a megaramp state, OnLeave
/// gives the mini map and the trick display back, and ReceiveInput continues (cMsgHUDContinue) from the standings.
class BackEndState_XGamesMegaramp : public BackEndState
{
    FE::eSk8HUDMegarampState mMegarampState;

public:
    BackEndState_XGamesMegaramp();

    virtual ~BackEndState_XGamesMegaramp();

    virtual void OnEnter();

    virtual void OnLeave();

    virtual void OnUpdate(unsigned int dT);

    virtual void SetState(int state);

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);
};

} // namespace Sk8

#endif // BE_BESTATES_XGAMESCHALLENGE_BESTATE_XGAMES_MEGARAMP_H
