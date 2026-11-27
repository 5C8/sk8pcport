// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BackEndState_DemoChallenge: back end state of the demo challenge.

#ifndef BE_BESTATES_DEMOCHALLENGE_BESTATE_DEMOCHALLENGE_H
#define BE_BESTATES_DEMOCHALLENGE_BESTATE_DEMOCHALLENGE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"
#include "fe/fe_thumbnail.h"

namespace Sk8 {

/// Back end state of the demo challenge (eChallengeTypes_Demo): OnEnter sets the active mission type and hides the mini
/// map, SetState switches between the demo HUD states (eSk8HUDDemoState) and EnableActionOverlay turns the action overlay
/// of the HUD on and off; OnUpdate does nothing.
class BackEndState_DemoChallenge : public BackEndState
{
    bool mbEnableActionOverlay;
    FE::eSk8HUDDemoState mDemoState;

public:
    BackEndState_DemoChallenge();

    virtual void OnEnter();

    virtual void OnLeave();

    virtual void OnUpdate(unsigned int dT);

    virtual void SetState(int state);

private:
    void EnableActionOverlay(bool bEnable);
};

} // namespace Sk8

#endif // BE_BESTATES_DEMOCHALLENGE_BESTATE_DEMOCHALLENGE_H
