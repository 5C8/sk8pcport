// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BackEndState_HowToPlay: back end state of the how to play menu.

#ifndef BE_BESTATES_HOWTOPLAY_BESTATE_HOWTOPLAY_H
#define BE_BESTATES_HOWTOPLAY_BESTATE_HOWTOPLAY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"

namespace Sk8 {

/// Back end state of the how to play menu (eSk8FEScreenState_HowToPlayMenu): input keycode 3 pops the state and a menu
/// selection is handed to the how to play subscreen state.
class BackEndState_HowToPlay : public BackEndState
{
public:
    virtual void OnEnter();

    virtual void OnLeave();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    virtual void OnMenuSelect(int menuId, int index, const char *pItemText);
};

} // namespace Sk8

#endif // BE_BESTATES_HOWTOPLAY_BESTATE_HOWTOPLAY_H
