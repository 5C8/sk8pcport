// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JuiceMonkey: the pad monkey, which presses Juice pad buttons at random (or in button order)
/// for automated testing.

#include "juicecore/juicecore.h"
#include "juicecore/juicemonkey.h"
#include "juicecore/juicepad.h"
#include "juicecore/juicerandom.h"
#include "system/juicesystemmanager.h"

/// Values the monkey gives Juice pad buttons: a full press or stick deflection, the stick's
/// center and its other extreme.
#define MONKEY_VALUE_MAX     255.0f
#define MONKEY_VALUE_CENTER  127.5f
#define MONKEY_VALUE_MIN     0.0f

namespace Juice {

enum
{
    kDefaultFrequency = 100,    ///< mFrequency of every button at start.

    /// A button is pressed when GetRandom() % kFrequencyRange <= its frequency * kFrequencyScale,
    /// so a frequency is the chance per update in 1/100000 (100: 0.1%).
    kFrequencyRange = 1000000,
    kFrequencyScale = 10,

    kCoinFlipRange = 100,       ///< A stick direction is chosen by GetRandom() % kCoinFlipRange
    kCoinFlipThreshold = 50,    ///< being above kCoinFlipThreshold.

    kSequentialFrameGap = 30    ///< Frames between two presses in sequential mode.
};

JuiceMonkey *(*JuiceMonkey::Instance)() = JuiceMonkey::InstanceFunction;

/**
  \brief Returns the monkey, constructing it on first use.
*/
// 0x83713550
JuiceMonkey *JuiceMonkey::InstanceFunction()
{
    static JuiceMonkey JM;

    return &JM;
}

/**
  \brief Starts disabled in random mode, seeds the random generator with the current time and
         gives every button the default frequency.
*/
// 0x837135B8
JuiceMonkey::JuiceMonkey()
    : mMonkeyState(MONKEY_RANDOM),
      mEnabled(false)
{
    JuiceRandom::Instance()->SetSeed(SystemManager::Instance()->GetCurrentSystemTime());

    for (int i = 0; i < LAST_BUTTON; i++)
        mFrequency[i] = kDefaultFrequency;
}

/**
  \brief Sets how often the monkey presses a button.
  \param button     The button.
  \param frequency  Its chance per update in 1/100000 (0: never).
*/
// 0x83713658
void JuiceMonkey::SetButtonFrequency(eJuiceButtonNames button, unsigned int frequency)
{
    mFrequency[button] = frequency;
}

/**
  \brief Sequential mode: presses the buttons one after the other, at least kSequentialFrameGap
         frames apart, each press drawn with the button's frequency; buttons with frequency 0
         are skipped.
*/
// 0x83713680
void JuiceMonkey::Sequential()
{
    static int frameNum = 0;
    static int buttonNum = 0;

    if (JuiceRandom::Instance()->GetRandom() % kFrequencyRange <= kFrequencyScale * mFrequency[buttonNum])
    {
        int gameFrame = JuiceHook::Instance()->GetFrameNumber();

        if (gameFrame > frameNum + kSequentialFrameGap)
        {
            JuicePad::Instance()->SetButton(static_cast<eJuiceButtonNames>(buttonNum++), MONKEY_VALUE_MAX);

            if (buttonNum >= LAST_BUTTON)
                buttonNum = 0;

            frameNum = gameFrame;
        }
    }

    if (mFrequency[buttonNum] == 0)
        buttonNum++;
}

/**
  \brief Random mode: presses each button with its frequency.

  A stick is pushed to a random edge: either up/down to one extreme with the other axis centered,
  or the other way round. Other buttons are pressed fully.
*/
// 0x837137F8
void JuiceMonkey::Random()
{
    for (int i = 0; i < LAST_BUTTON; i++)
    {
        if (JuiceRandom::Instance()->GetRandom() % kFrequencyRange <= kFrequencyScale * mFrequency[i] && mFrequency[i] != 0)
        {
            if (i == JUICEPAD_LEFTANALOG_UPDOWN || i == JUICEPAD_LEFTANALOG_LEFTRIGHT)
            {
                if (JuiceRandom::Instance()->GetRandom() % kCoinFlipRange > kCoinFlipThreshold)
                {
                    if (JuiceRandom::Instance()->GetRandom() % kCoinFlipRange > kCoinFlipThreshold)
                    {
                        JuicePad::Instance()->SetButton(JUICEPAD_LEFTANALOG_UPDOWN, MONKEY_VALUE_MAX);
                        JuicePad::Instance()->SetButton(JUICEPAD_LEFTANALOG_LEFTRIGHT, MONKEY_VALUE_CENTER);
                    }
                    else
                    {
                        JuicePad::Instance()->SetButton(JUICEPAD_LEFTANALOG_UPDOWN, MONKEY_VALUE_MIN);
                        JuicePad::Instance()->SetButton(JUICEPAD_LEFTANALOG_LEFTRIGHT, MONKEY_VALUE_CENTER);
                    }
                }
                else
                {
                    if (JuiceRandom::Instance()->GetRandom() % kCoinFlipRange > kCoinFlipThreshold)
                    {
                        JuicePad::Instance()->SetButton(JUICEPAD_LEFTANALOG_UPDOWN, MONKEY_VALUE_CENTER);
                        JuicePad::Instance()->SetButton(JUICEPAD_LEFTANALOG_LEFTRIGHT, MONKEY_VALUE_MAX);
                    }
                    else
                    {
                        JuicePad::Instance()->SetButton(JUICEPAD_LEFTANALOG_UPDOWN, MONKEY_VALUE_CENTER);
                        JuicePad::Instance()->SetButton(JUICEPAD_LEFTANALOG_LEFTRIGHT, MONKEY_VALUE_MIN);
                    }
                }
            }
            else if (i == JUICEPAD_RIGHTANALOG_UPDOWN || i == JUICEPAD_RIGHTANALOG_LEFTRIGHT)
            {
                if (JuiceRandom::Instance()->GetRandom() % kCoinFlipRange > kCoinFlipThreshold)
                {
                    if (JuiceRandom::Instance()->GetRandom() % kCoinFlipRange > kCoinFlipThreshold)
                    {
                        JuicePad::Instance()->SetButton(JUICEPAD_RIGHTANALOG_UPDOWN, MONKEY_VALUE_MAX);
                        JuicePad::Instance()->SetButton(JUICEPAD_RIGHTANALOG_LEFTRIGHT, MONKEY_VALUE_CENTER);
                    }
                    else
                    {
                        JuicePad::Instance()->SetButton(JUICEPAD_RIGHTANALOG_UPDOWN, MONKEY_VALUE_MIN);
                        JuicePad::Instance()->SetButton(JUICEPAD_RIGHTANALOG_LEFTRIGHT, MONKEY_VALUE_CENTER);
                    }
                }
                else
                {
                    if (JuiceRandom::Instance()->GetRandom() % kCoinFlipRange > kCoinFlipThreshold)
                    {
                        JuicePad::Instance()->SetButton(JUICEPAD_RIGHTANALOG_UPDOWN, MONKEY_VALUE_CENTER);
                        JuicePad::Instance()->SetButton(JUICEPAD_RIGHTANALOG_LEFTRIGHT, MONKEY_VALUE_MAX);
                    }
                    else
                    {
                        JuicePad::Instance()->SetButton(JUICEPAD_RIGHTANALOG_UPDOWN, MONKEY_VALUE_CENTER);
                        JuicePad::Instance()->SetButton(JUICEPAD_RIGHTANALOG_LEFTRIGHT, MONKEY_VALUE_MIN);
                    }
                }
            }
            else
            {
                JuicePad::Instance()->SetButton(static_cast<eJuiceButtonNames>(i), MONKEY_VALUE_MAX);
            }
        }
    }
}

/**
  \brief Presses the monkey's buttons for this update, while it is enabled.
*/
// 0x83713BA0
void JuiceMonkey::CheckMonkey()
{
    if (mEnabled)
    {
        if (mMonkeyState == MONKEY_RANDOM)
            Random();
        else if (mMonkeyState == MONKEY_SEQUENTIAL)
            Sequential();
    }
}

/**
  \brief Enables the monkey.
  \param randSeed  Seed for the random generator; 0 keeps the current sequence.
*/
// 0x83713C08
void JuiceMonkey::ActivatePadMonkey(unsigned int randSeed)
{
    if (randSeed > 0)
        JuiceRandom::Instance()->SetSeed(randSeed);

    mEnabled = true;
}

/**
  \brief Disables the monkey.
*/
// 0x83713C60
void JuiceMonkey::DeactivatePadMonkey()
{
    mEnabled = false;
}

/**
  \brief Sets how the monkey picks its buttons.
  \param state  Random or sequential.
*/
// 0x83713C78
void JuiceMonkey::SetMonkeyState(eMonkeyState state)
{
    mMonkeyState = state;
}

} // namespace Juice
