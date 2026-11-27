// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JuicePad: the pad input Juice injects into the game (server and script button presses, held
/// script presses, release detection for front-end navigation recording).

#include "juicecore/juiceextension.h"
#include "juicecore/juicemonkey.h"
#include "juicecore/juicepad.h"
#include "juicecore/juiceutil.h"
#include "juicepad/juicepadconfigmanager.h"
#include "system/juicesystemmanager.h"
#include "juicecore/juicemgraccess.h"

namespace Juice {

/// Size of each per-button table in tJuicePad (indexed by eJuiceButtonNames, which starts at 1).
enum { kButtonTableSize = 32 };

/**
  \brief Clears the three pads and takes the button range of the active extension.
*/
// 0x83715CB0
JuicePad::JuicePad()
{
    mScriptButtonDelta = 0;
    mTimeElapsed = 0;
    mLastUpdateTime = SystemManager::Instance()->GetCurrentSystemTime();
    masterJuicePad.mButtons = 0;
    mPreviousJuicePad.mButtons = 0;
    mCurrentlyPressed.mButtons = 0;
    mMaxButtonValue = IExtension::ActiveExtension()->GetButtonValueRange();

    for (int i = 0; i < kButtonTableSize; i++)
    {
        masterJuicePad.mScriptButtonHoldTable[i] = 0;
        masterJuicePad.mScriptButtonHoldValueTable[i] = 0.0f;
        masterJuicePad.mButtonVal[i] = 0.0f;
        mPreviousJuicePad.mButtonVal[i] = 0.0f;
        mCurrentlyPressed.mButtonVal[i] = 0.0f;
    }
}

/**
  \brief Returns the pad, constructing it on first use.
*/
// 0x83715E28
JuicePad *JuicePad::Instance()
{
    static JuicePad JP;

    return &JP;
}

/**
  \brief Presses a button on the master pad, unless it is disabled.
  \param button  The button.
  \param args    Its value, in the extension's button range.
*/
// 0x83715E90
void JuicePad::SetButton(eJuiceButtonNames button, float args)
{
    if (IsButtonDisabled(button) == 0)
    {
        masterJuicePad.mButtons |= 1 << (button - 1);
        masterJuicePad.mButtonVal[button] = args;
    }
}

/**
  \brief Presses a button from a script and keeps it held for a while, unless it is disabled.
  \param button      The button.
  \param args        Its value on the 0-255 analog scale; scaled to the extension's button range.
  \param durationMs  How long to hold it, in ms; 0 or less holds it for mScriptButtonDelta.
*/
// 0x83715F08
void JuicePad::SetScriptButton(eJuiceButtonNames button, float args, int durationMs)
{
    if (IsButtonDisabled(button) == 0)
    {
        masterJuicePad.mButtons |= 1 << (button - 1);
        // 255.0f is JUICE_MAX_ANALOG's value, written as a literal (the binary does not load the
        // constant).
        float zoomedValue = (mMaxButtonValue / 255.0f) * args;
        masterJuicePad.mButtonVal[button] = zoomedValue;
        masterJuicePad.mScriptButtonHoldTable[button] = (durationMs > 0) ? durationMs : mScriptButtonDelta;
        masterJuicePad.mScriptButtonHoldValueTable[button] = zoomedValue;
    }
}

/**
  \brief Sets how long script presses without their own duration are held.
  \param delta  The hold time in ms.
*/
// 0x83716000
void JuicePad::SetScriptButtonDelta(int delta)
{
    mScriptButtonDelta = delta;
}

/**
  \brief Ends every held script press.
*/
// 0x83716018
void JuicePad::StopScriptButtonDelta()
{
    for (int i = 0; i < kButtonTableSize; i++)
    {
        masterJuicePad.mScriptButtonHoldTable[i] = 0;
    }
}

/**
  \brief Returns the value of a button on the master pad.
  \param button  The button.
  \return        Its value.
*/
// 0x83716060
float JuicePad::GetButtonValue(eJuiceButtonNames button)
{
    return masterJuicePad.mButtonVal[button];
}

/**
  \brief Lets SetButton and SetScriptButton press a button again.
  \param button  The button.
*/
// 0x83716080
void JuicePad::EnableButton(eJuiceButtonNames button)
{
    unsigned int disabledMask = 1 << (button - 1);
    mDisabledButtons &= ~disabledMask;
}

/**
  \brief Makes SetButton and SetScriptButton ignore a button.
  \param button  The button.
*/
// 0x837160C0
void JuicePad::DisableButton(eJuiceButtonNames button)
{
    unsigned int disabledMask = 1 << (button - 1);
    mDisabledButtons |= disabledMask;
}

/**
  \brief Checks whether a button is disabled.
  \param button  The button.
  \return        1 if it is disabled, else 0.
*/
// 0x837160F8
int JuicePad::IsButtonDisabled(eJuiceButtonNames button)
{
    int mask = 1;
    int buttonMask = mDisabledButtons;
    buttonMask >>= button - 1;
    buttonMask &= mask;
    return buttonMask;
}

/**
  \brief Checks whether a button is pressed on the master pad.
  \param button  The button.
  \return        1 if it is pressed, else 0.
*/
// 0x83716140
int JuicePad::IsButtonPressed(eJuiceButtonNames button)
{
    int mask = 1;
    int buttonHolder = masterJuicePad.mButtons;
    buttonHolder >>= button - 1;
    buttonHolder &= mask;
    return buttonHolder;
}

/**
  \brief Checks whether any button is pressed on the master pad.
  \return  1 if one is, else 0.
*/
// 0x83716188
int JuicePad::DidInputHappen()
{
    if (masterJuicePad.mButtons == 0)
    {
        return 0;
    }
    else
    {
        return 1;
    }
}

/**
  \brief Returns the master pad, the one IExtension::UpdatePad hands to the game.
*/
// 0x837161B0
tJuicePad *JuicePad::GetMasterPad()
{
    return &masterJuicePad;
}

/**
  \brief Releases every button of the master pad (held script presses stay).
*/
// 0x837161C0
void JuicePad::ResetButtons()
{
    masterJuicePad.mButtons = 0;
    for (int i = 0; i < kButtonTableSize; i++)
    {
        masterJuicePad.mButtonVal[i] = 0.0f;
    }
}

/**
  \brief Presses the buttons of a mask at full value (an empty mask changes nothing).
  \param mask  The buttons, bit button - 1 each.
*/
// 0x83716220
void JuicePad::SetButtonMask(unsigned int mask)
{
    if (mask > 0)
    {
        masterJuicePad.mButtons = mask;
        // Starts at 0, which is no button (IsButtonPressed shifts by -1 for it).
        for (int i = 0; i < LAST_BUTTON; i++)
        {
            if (IsButtonPressed((eJuiceButtonNames)i) == 1)
            {
                masterJuicePad.mButtonVal[i] = mMaxButtonValue;
            }
        }
    }
}

/**
  \brief Presses the buttons of a mask at full value from a script, held for a while; ends the
         held presses of the other buttons (an empty mask changes nothing).
  \param buttonMask  The buttons, bit button - 1 each.
  \param durationMs  How long to hold them, in ms; 0 or less holds them for mScriptButtonDelta.
*/
// 0x837162B8
void JuicePad::SetScriptButtonMask(unsigned int buttonMask, int durationMs)
{
    if (buttonMask > 0)
    {
        masterJuicePad.mButtons = buttonMask;
        for (int i = 0; i < LAST_BUTTON; i++)
        {
            if (IsButtonPressed((eJuiceButtonNames)i) == 1)
            {
                // The hold value is not set here: while held, UpdateJuicePad restores whatever
                // the last SetScriptButton of this button left in mScriptButtonHoldValueTable
                // (0 if there was none).
                masterJuicePad.mScriptButtonHoldTable[i] = (durationMs > 0) ? durationMs : mScriptButtonDelta;
                masterJuicePad.mButtonVal[i] = mMaxButtonValue;
            }
            else
            {
                masterJuicePad.mScriptButtonHoldTable[i] = 0;
            }
        }
    }
}

/**
  \brief Per-frame update: runs the monkey, reports the pressed buttons to the pad config manager,
         re-presses the held script buttons and counts their hold time down, and collects the
         released buttons while front-end navigation is being recorded.
*/
// 0x837163A8
void JuicePad::UpdateJuicePad()
{
    JuiceMonkey::Instance()->CheckMonkey();

    if (JuiceMgrAccess::pJuicePadConfigMgr != NULL)
    {
        JuiceMgrAccess::pJuicePadConfigMgr->SendAutoScriptCommand(masterJuicePad.mButtons);
    }

    mTimeElapsed = SystemManager::Instance()->GetTimeElapsed(mLastUpdateTime);
    mLastUpdateTime = SystemManager::Instance()->GetCurrentSystemTime();

    for (int i = JUICEPAD_DPADUP; i < LAST_BUTTON; i++)
    {
        if (masterJuicePad.mScriptButtonHoldTable[i] > 0)
        {
            masterJuicePad.mButtonVal[i] = masterJuicePad.mScriptButtonHoldValueTable[i];
            masterJuicePad.mButtons |= 1 << (i - 1);
            masterJuicePad.mScriptButtonHoldTable[i] -= mTimeElapsed;
        }
    }

    if (JuiceMgrAccess::pJuicePadConfigMgr != NULL)
    {
        if (JuiceMgrAccess::pJuicePadConfigMgr->IsFeNavRecording())
        {
            JuicePad::Instance()->SetReleasedButtonsMask();
        }

        JuiceMgrAccess::pJuicePadConfigMgr->SendFeNavButtons(&mCurrentlyPressed);
    }
}

/**
  \brief Keeps this frame's master pad as the previous one, and the largest value of each button
         in mCurrentlyPressed.
*/
// 0x83716590
void JuicePad::SaveLastInput()
{
    mPreviousJuicePad.mButtons = masterJuicePad.mButtons;
    for (int i = 0; i < LAST_BUTTON; i++)
    {
        float current = masterJuicePad.mButtonVal[i];
        if (Util::Abs(mCurrentlyPressed.mButtonVal[i]) < Util::Abs(current))
        {
            mCurrentlyPressed.mButtonVal[i] = current;
        }
        mPreviousJuicePad.mButtonVal[i] = current;
    }
}

/**
  \brief Checks whether a button was just released: its value moved back toward the extension's
         base value and is now within the release threshold of it.
  \param button  The button.
  \return        1 if it was released, else 0.
*/
// 0x83716668
int JuicePad::IsButtonReleased(eJuiceButtonNames button)
{
    // Both are read once, for the first button asked about, and then used for every button.
    static float threshold = IExtension::ActiveExtension()->GetButtonReleaseThreshold(button);
    static float baseline = IExtension::ActiveExtension()->GetButtonBaseValue(button);

    float previous = mPreviousJuicePad.mButtonVal[button];
    float current = masterJuicePad.mButtonVal[button];

    if (previous < baseline)
    {
        // Below the base value: released when moving back up to near it.
        if ((current > previous) && (Util::Abs(baseline - current) <= threshold))
        {
            return 1;
        }
    }
    else if (previous > baseline)
    {
        // Above the base value: released when moving back down to near it.
        if ((current < previous) && (Util::Abs(current - baseline) <= threshold))
        {
            return 1;
        }
    }

    return 0;
}

/**
  \brief Adds the buttons released this frame to mCurrentlyPressed's mask.
*/
// 0x83716848
void JuicePad::SetReleasedButtonsMask()
{
    for (int i = 0; i < LAST_BUTTON; i++)
    {
        if (IsButtonReleased((eJuiceButtonNames)i) != 0)
        {
            mCurrentlyPressed.mButtons |= 1 << (i - 1);
        }
    }
}

/**
  \brief Returns one of the four scripting game pads.
  \param padNum  The pad; out-of-range numbers give the last pad.
  \return        The pad.
*/
// 0x837168C8
tGamePad *JuicePad::GetGamePad(eJuicePadNum padNum)
{
    if (padNum < LAST_PAD)
    {
        return &mGamePads[padNum];
    }
    else
    {
        return &mGamePads[JUICEPAD4];
    }
}

} // namespace Juice
