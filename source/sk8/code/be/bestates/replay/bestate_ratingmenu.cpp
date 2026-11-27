// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_RatingMenu: back end state of the replay rating bar overlay.

#include "bestate_ratingmenu.h"

#include "bestate_replay.h"
#include "be/bestates/bestate_manager.h"

namespace Sk8 {

// 0x838BF3F8
/**
  \brief Opens the rating bar overlay; the replay state may not switch photos while it is up.
*/
void BackEndState_RatingMenu::OnEnter()
{
    OpenScreen(FE::eSk8FEScreenState_ReplayRatingBarOverlay, NULL);
    BackEndState_Replay *replay = (BackEndState_Replay *)SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().GetBackEndState(FE::eSk8HUDState_Replay);
    replay->LockPhotoSwitching();
}

// 0x838BF450
/**
  \brief Closes the overlay and lets the replay state switch photos again.
*/
void BackEndState_RatingMenu::OnLeave()
{
    CloseScreen(false);
    BackEndState_Replay *replay = (BackEndState_Replay *)SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().GetBackEndState(FE::eSk8HUDState_Replay);
    replay->UnlockPhotoSwitching();
}

// 0x838BF4A8
bool BackEndState_RatingMenu::ReceiveInput(int ScreenId, int keycode, int controller)
{
    return false;
}

// 0x838BF4C0
void BackEndState_RatingMenu::ExitConfirm()
{
}

// 0x838BF4C8
void BackEndState_RatingMenu::ExitConfirmCallback(int popupId, int index, void *pObject)
{
}

} // namespace Sk8
