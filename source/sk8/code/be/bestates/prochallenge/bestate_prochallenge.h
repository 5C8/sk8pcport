// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BackEndState_ProChallenge: back end state of the pro challenge.

#ifndef BE_BESTATES_PROCHALLENGE_BESTATE_PROCHALLENGE_H
#define BE_BESTATES_PROCHALLENGE_BESTATE_PROCHALLENGE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"
#include "fe/fe_thumbnail.h"

namespace Sk8 {

/// Back end state of the pro challenge (eChallengeTypes_Pro): OnEnter sets the active mission type and refreshes the
/// mini map; SetState leaves and enters the eSk8HUDProState states, which open the eChallengeHud_ProChallenge HUD, set
/// its screen state, record the win or loss in the active mission or push the sign up poster, challenge info and end
/// challenge options states; OnUpdate hides the HUD once the Failed state has lasted kbFEGMissionFailedTimeout;
/// ReceiveInput returns false.
class BackEndState_ProChallenge : public BackEndState
{
    FE::eSk8HUDProState mProChallengeState;

public:
    BackEndState_ProChallenge();

    virtual void OnEnter();

    virtual void OnUpdate(unsigned int dT);

    virtual void OnLeave();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    virtual void SetState(int state);

protected:
    void OnLeaveState(FE::eSk8HUDProState state);

    void OnEnterState(FE::eSk8HUDProState state);
};

} // namespace Sk8

#endif // BE_BESTATES_PROCHALLENGE_BESTATE_PROCHALLENGE_H
