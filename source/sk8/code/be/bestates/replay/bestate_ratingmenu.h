// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BackEndState_RatingMenu: back end state of the replay rating bar.

#ifndef BE_BESTATES_REPLAY_BESTATE_RATINGMENU_H
#define BE_BESTATES_REPLAY_BESTATE_RATINGMENU_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"

namespace Sk8 {

/// Back end state of the replay rating bar overlay (eSk8FEScreenState_ReplayRatingBarOverlay): OnEnter opens the screen
/// and locks photo switching in the replay state, OnLeave closes it and unlocks the switching; ReceiveInput returns
/// false and ExitConfirm and its callback are empty.
class BackEndState_RatingMenu : public BackEndState
{
public:
    virtual void OnEnter();

    virtual void OnLeave();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

protected:
    virtual void ExitConfirm();

    static void ExitConfirmCallback(int popupId, int index, void *pObject);
};

} // namespace Sk8

#endif // BE_BESTATES_REPLAY_BESTATE_RATINGMENU_H
