// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JuicePad: the pad input Juice injects into the game (remote presses and timed script presses),
/// and tGamePad, the button state of one game pad.

#ifndef JUICECORE_JUICEPAD_H
#define JUICECORE_JUICEPAD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "juice/inireader.h"

namespace Juice {

/**
  \brief One game pad's buttons as Juice sets them: the pressed mask (bit button - 1), a value
         per button and, for timed presses, how long each one stays held (its code is in
         src\juicecore\juicepaddata.cpp).
*/
struct tGamePad
{
private:
    unsigned int mButtons;
    short mButtonValues[32];
    int mButtonHoldWait[32];
    unsigned int mButtonHoldCountDown[32];
    unsigned int mButtonHoldStart[32];
    int mPadUsed;

public:
    const short GetButton(eJuiceButtonNames button);

    void SetButton(eJuiceButtonNames button, const short value);

    void SetButton(eJuiceButtonNames button, const short value, const int wait);

    const int IsPadUsed();

    void PadUsed(int isPadUsed);

    unsigned int GetButtonMask();

    void SetButtonMask(unsigned int mask);

    void ResetPad();

    void Initialize();

    tGamePad();
};

/**
  \brief The singleton holding the pad input Juice injects: masterJuicePad (server and script
         presses, a script press held for its duration), the presses and releases since the last
         update, and four tGamePads for the per-pad scripting commands. IExtension::UpdatePad
         hands the master pad, or one tGamePad, to the game's pad.
*/
class JuicePad
{
    tJuicePad masterJuicePad;
    tJuicePad mPreviousJuicePad;
    tJuicePad mCurrentlyPressed;
    tGamePad mGamePads[4];
    float mButtonValue;
    unsigned int mDisabledButtons;
    unsigned int mTimeElapsed;
    unsigned int mLastUpdateTime;
    int mScriptButtonDelta;
    float mMaxButtonValue;

public:
    static JuicePad *Instance();

    void SetButton(eJuiceButtonNames button, float args);

    void SetScriptButton(eJuiceButtonNames button, float args, int durationMs);

    void SetScriptButtonDelta(int delta);

    void StopScriptButtonDelta();

    float GetButtonValue(eJuiceButtonNames button);

    void EnableButton(eJuiceButtonNames button);

    void DisableButton(eJuiceButtonNames button);

    int IsButtonDisabled(eJuiceButtonNames button);

    int IsButtonPressed(eJuiceButtonNames button);

    int IsButtonReleased(eJuiceButtonNames button);

    int DidInputHappen();

    tJuicePad *GetMasterPad();

    void ResetButtons();

    void UpdateJuicePad();

    void SetButtonMask(unsigned int mask);

    void SetScriptButtonMask(unsigned int buttonMask, int durationMs);

    void SaveLastInput();

    void SetReleasedButtonsMask();

    tGamePad *GetGamePad(eJuicePadNum padNum);

private:
    JuicePad();
};

} // namespace Juice

#endif // JUICECORE_JUICEPAD_H
