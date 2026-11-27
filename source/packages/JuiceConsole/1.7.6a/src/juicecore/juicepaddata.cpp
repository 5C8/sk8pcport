// (c) Electronic Arts. All Rights Reserved.

/// \file
/// tGamePad: the buttons Juice scripting presses on one game pad, each optionally held for a
/// wait time.

#include "juicecore/juicepaddata.h"

#include "system/juicesystemmanager.h"

namespace Juice {

/**
  \brief Starts with no button pressed.
*/
// 0x83716908
tGamePad::tGamePad()
{
    Initialize();
}

/**
  \brief Releases every button and clears the hold times (mPadUsed is left as it is).
*/
// 0x83716938
void tGamePad::Initialize()
{
    mButtons = 0;
    for (int i = 0; i < LAST_BUTTON; i++)
    {
        mButtonValues[i] = 0;
        mButtonHoldWait[i] = 0;
        mButtonHoldStart[i] = 0;
        mButtonHoldCountDown[i] = 0;
    }
}

/**
  \brief Returns the value of a button.
  \param button  The button.
  \return        Its value.
*/
// 0x837169D8
const short tGamePad::GetButton(eJuiceButtonNames button)
{
    return mButtonValues[button];
}

/**
  \brief Presses a button and keeps it held for a while (see ResetPad).
  \param button  The button.
  \param value   Its value.
  \param wait    How long to hold it, in ms; 0 or less releases it at the next ResetPad.
*/
// 0x837169F8
void tGamePad::SetButton(eJuiceButtonNames button, const short value, const int wait)
{
    mButtonValues[button] = value;
    mButtonHoldWait[button] = wait;
    mButtonHoldStart[button] = SystemManager::Instance()->GetCurrentSystemTime();
    mButtons |= 1 << (button - 1);
}

/**
  \brief Presses a button until the next ResetPad.
  \param button  The button.
  \param value   Its value.
*/
// 0x83716A98
void tGamePad::SetButton(eJuiceButtonNames button, const short value)
{
    mButtonValues[button] = value;
    mButtons |= 1 << (button - 1);
}

/**
  \brief Returns whether the pad is in use (set through PadUsed).
*/
// 0x83716AE8
const int tGamePad::IsPadUsed()
{
    return mPadUsed;
}

/**
  \brief Marks the pad as used or not.
  \param isPadUsed  Nonzero if the pad is in use.
*/
// 0x83716AF8
void tGamePad::PadUsed(int isPadUsed)
{
    mPadUsed = isPadUsed;
}

/**
  \brief Returns the pressed buttons, bit button - 1 each.
*/
// 0x83716B10
unsigned int tGamePad::GetButtonMask()
{
    return mButtons;
}

/**
  \brief Presses the buttons of a mask in addition to the pressed ones (values are not set).
  \param mask  The buttons, bit button - 1 each.
*/
// 0x83716B20
void tGamePad::SetButtonMask(unsigned int mask)
{
    mButtons |= mask;
}

/**
  \brief Counts the hold time of the pressed buttons and releases those whose wait is over (or
         that have no wait).
*/
// 0x83716B48
void tGamePad::ResetPad()
{
    for (int i = 0; i < LAST_BUTTON; i++)
    {
        if (mButtonValues[i] > 0)
        {
            mButtonHoldCountDown[i] += SystemManager::Instance()->GetTimeElapsed(mButtonHoldStart[i]);
        }

        if ((mButtonHoldWait[i] <= 0) || (mButtonHoldCountDown[i] >= mButtonHoldWait[i]))
        {
            mButtonValues[i] = 0;
            // Shipped bug: button i is bit i - 1 of the mask (see SetButton), so this clears the
            // bit of the next button and leaves button i's own bit set.
            mButtons &= ~(1 << i);
            mButtonHoldWait[i] = 0;
            mButtonHoldCountDown[i] = 0;
            mButtonHoldStart[i] = 0;
        }
    }
}

} // namespace Juice
