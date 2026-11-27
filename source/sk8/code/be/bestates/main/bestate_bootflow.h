// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_BootFlow: back-end state of the boot flow (legal screens, press start).

#ifndef BE_BESTATES_MAIN_BESTATE_BOOTFLOW_H
#define BE_BESTATES_MAIN_BESTATE_BOOTFLOW_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"

namespace Sk8 {

/// Back-end state of the boot flow: the legal screens, then the press start screen (with its demo timeout).
class BackEndState_BootFlow : public BackEndState
{
public:
    /// Boot flow step.
    enum eBootStates
    {
        eBootStates_Legal = 0,
        eBootStates_PressStart = 1,
    };

private:
    bool mPressStartDone;
    unsigned int mDemoTimeout;
    BackEndState_BootFlow::eBootStates mState;
    bool mFirstPressStartScreen;
    int mLegalTimer;
    bool mOkToPressStart;

public:
    // 0x838EACE0
    BackEndState_BootFlow()
    : mPressStartDone(false),
      mFirstPressStartScreen(true),
      mLegalTimer(0),
      mOkToPressStart(false)
    {
    }

    virtual void SetState(int state);

    // 0x82C20998
    bool PressStartCleared() const
    {
        return mPressStartDone;
    }

    void ClearInfoText();

    virtual void OnIntroDone();

    virtual void OnEnter();

    virtual void OnLeave();

    virtual void OnUpdate(unsigned int dT);

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);
};

} // namespace Sk8

#endif // BE_BESTATES_MAIN_BESTATE_BOOTFLOW_H
