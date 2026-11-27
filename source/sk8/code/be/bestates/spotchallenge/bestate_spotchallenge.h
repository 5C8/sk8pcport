// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_SpotChallenge: back-end state of the spot challenge.

#ifndef BE_BESTATES_SPOTCHALLENGE_BESTATE_SPOTCHALLENGE_H
#define BE_BESTATES_SPOTCHALLENGE_BESTATE_SPOTCHALLENGE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"
#include "fe/fe_thumbnail.h"

namespace Sk8 {

/// Back-end state of the spot challenge: steps through the HUD spot states (mSpotChallengeState) with a spot
/// magazine overlay and a spot owned overlay; the static accessors read and write the console variable
/// kbShowNewSpotFoundScreen.
class BackEndState_SpotChallenge : public BackEndState
{
    FE::eSk8HUDSpotState mSpotChallengeState;
    bool mbActionOverlayUp;
    int mSpotMagazineOverlayId;
    int mSpotOwnedOverlayId;
    bool mbDoneAnySpotBefore;

public:
    BackEndState_SpotChallenge();

    static void SetShowNewSpotFoundScreenConfVar(bool newValue);

    static bool GetShowNewSpotFoundScreenConfVar();

    virtual void OnEnter();

    virtual void OnUpdate(unsigned int dT);

    virtual void OnLeave();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    virtual void SetState(int state);

protected:
    void OnLeaveState(FE::eSk8HUDSpotState state);

    void OnEnterState(FE::eSk8HUDSpotState state);

private:
    void EnableActionOverlay(bool bEnable);

    bool UseMultiplayerHUD();

    void ClearMagazineOverlay();

    void ClearSpotOwnedOverlay();
};

} // namespace Sk8

#endif // BE_BESTATES_SPOTCHALLENGE_BESTATE_SPOTCHALLENGE_H
