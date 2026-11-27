// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BackEndState_ChallengeInfo: back end state of the challenge info screen.

#ifndef BE_BESTATES_COMMON_BESTATE_CHALLENGEINFO_H
#define BE_BESTATES_COMMON_BESTATE_CHALLENGEINFO_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"

namespace Sk8 {

/// Back end state of the challenge info screen (eSk8FEScreenState_ChallengeInfo): accepting (input keycode 2) sends
/// cMsgHUDComplete to the challenge system and pops the state.
class BackEndState_ChallengeInfo : public BackEndState
{
public:
    virtual void OnEnter();

    virtual void OnLeave();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);
};

} // namespace Sk8

#endif // BE_BESTATES_COMMON_BESTATE_CHALLENGEINFO_H
