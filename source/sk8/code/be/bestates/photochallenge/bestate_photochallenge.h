// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_PhotoChallenge: back-end state of the photo challenge.

#ifndef BE_BESTATES_PHOTOCHALLENGE_BESTATE_PHOTOCHALLENGE_H
#define BE_BESTATES_PHOTOCHALLENGE_BESTATE_PHOTOCHALLENGE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/be_unlockables.h"
#include "be/bestates/bestate.h"
#include "fe/fe_thumbnail.h"

namespace Sk8 {

/// Back-end state of the photo challenge: steps through the HUD photo states (mPhotoChallengeState) with an
/// introduction overlay and a screenshots overlay; a coverage photo can be selected and saved
/// (CoveragePhotoSelected, SaveCoveragePhotoCallback); PhotoDone sends cMsgHUDContinue.
class BackEndState_PhotoChallenge : public BackEndState
{
    FE::eSk8HUDPhotoState mPhotoChallengeState;
    int mPhotoIntroduceOverlayId;
    int mPhotoScreenShotsOverlayId;
    int mSelectedPhotoIndex;
    bool mPhotoCoverageActivated;

public:
    BackEndState_PhotoChallenge();

    virtual void OnEnter();

    virtual void OnUpdate(unsigned int dT);

    virtual void OnLeave();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    virtual void SetState(int state);

    void CoveragePhotoSelected();

    void PhotoDone();

protected:
    static void SaveCoveragePhotoCallback(int popupId, int index, void *pObject);

    void OnLeaveState(FE::eSk8HUDPhotoState state);

    void OnEnterState(FE::eSk8HUDPhotoState state);

private:
    void EnableActionOverlay(bool bEnable);

    void ClearIntroductionOverlay();

    void ClearScreenShotOverlay();

    BE::UnlockablesBackEnd::eUNLOCK_COVERAGETYPES GetPhotoChallengeCoverageType();
};

} // namespace Sk8

#endif // BE_BESTATES_PHOTOCHALLENGE_BESTATE_PHOTOCHALLENGE_H
