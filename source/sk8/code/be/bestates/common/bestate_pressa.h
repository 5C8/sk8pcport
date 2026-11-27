// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BackEndState_PressA: back end state of the press A prompt of party play.

#ifndef BE_BESTATES_COMMON_BESTATE_PRESSA_H
#define BE_BESTATES_COMMON_BESTATE_PRESSA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"

namespace Sk8 {

/// Back end state of the "press A" prompt of party play (eSk8FEScreenState_PartyPlayPressA): when the controller of the
/// active player accepts (input keycode 2) it sends cMsgHUDComplete to the challenge system and pops the state.
class BackEndState_PressA : public BackEndState
{
public:
    BackEndState_PressA();

    virtual void OnEnter();

    virtual void OnLeave();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);
};

} // namespace Sk8

#endif // BE_BESTATES_COMMON_BESTATE_PRESSA_H
