// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_HowToPlaySubscreen: back end state of one sub-screen of the How to Play menu.

#ifndef BE_BESTATES_HOWTOPLAY_BESTATE_HOWTOPLAY_SUBSCREEN_H
#define BE_BESTATES_HOWTOPLAY_BESTATE_HOWTOPLAY_SUBSCREEN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"

namespace Sk8 {

/// Back end state of a How to Play sub-screen (56 bytes: BackEndState and the sub-screen index). OnEnter does nothing,
/// OnLeave closes the screen, ReceiveInput pops the state on key code 3 and returns false.
class BackEndState_HowToPlaySubscreen : public BackEndState
{
    int mSubscreenIndex;

public:
    virtual void OnEnter();

    virtual void OnLeave();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    void SetSubscreenIndex(int index);

    int GetSubscreenIndex() const;
};

} // namespace Sk8

#endif // BE_BESTATES_HOWTOPLAY_BESTATE_HOWTOPLAY_SUBSCREEN_H
