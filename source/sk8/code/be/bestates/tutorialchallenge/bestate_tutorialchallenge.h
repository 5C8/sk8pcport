// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BackEndState_TutorialChallenge: back end state of the tutorial challenge.

#ifndef BE_BESTATES_TUTORIALCHALLENGE_BESTATE_TUTORIALCHALLENGE_H
#define BE_BESTATES_TUTORIALCHALLENGE_BESTATE_TUTORIALCHALLENGE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"
#include "fe/fe_thumbnail.h"

namespace Sk8 {

/// Back end state of the tutorial challenge (eChallengeTypes_Tutorial): OnEnter hides the mini map and sets the active
/// mission type; SetState and OnEnterState drive the eSk8HUDTutorialState states on the eChallengeHud_TutorialChallenge
/// HUD (controller, objectives, timer and distance meter displays, direction indicator, sign up poster, complete
/// overlay and retry dialog); OnUpdate counts mCompleteMsgTimer in the Congratulations and TutorialComplete states
/// (2700 timer units, then the CompleteOverlay state), the Failed state (750) and the MarkObjectivesComplete state
/// (1000), the last two send cMsgHUDComplete; OnLeave hides the HUD; ReceiveInput returns false, OnLeaveState and
/// EnableActionOverlay are empty.
class BackEndState_TutorialChallenge : public BackEndState
{
    FE::eSk8HUDTutorialState mTutorialChallengeState;
    unsigned int mCompleteMsgTimer;

public:
    BackEndState_TutorialChallenge();

    virtual void OnEnter();

    virtual void OnUpdate(unsigned int dT);

    virtual void OnLeave();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    virtual void SetState(int state);

protected:
    void OnLeaveState(FE::eSk8HUDTutorialState state);

    void OnEnterState(FE::eSk8HUDTutorialState state);

private:
    void SetupTrickDisplay();

    void EnableActionOverlay(bool bEnable);
};

} // namespace Sk8

#endif // BE_BESTATES_TUTORIALCHALLENGE_BESTATE_TUTORIALCHALLENGE_H
