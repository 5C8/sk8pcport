// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PadConfigManager: the Juice processor for the server's pad tools (pad monkey settings,
/// auto-script commands, front-end navigation recording).

#include "juicecore/juicecom.h"
#include "juicecore/juicecore.h"
#include "juicecore/juicemonkey.h"
#include "juicecore/juicepad.h"
#include "juicepad/juicepadconfigmanager.h"
#include "system/juicesystemmanager.h"
#include "juicecore/juicemgraccess.h"

namespace Juice {

PadConfigManager *(*PadConfigManager::Activate)() = PadConfigManager::InstanceFunction;

/// Fewest game frames between two auto-script commands sent to the server.
enum { kAutoScriptFrameInterval = 15 };

/**
  \brief Starts enabled and initialized, with auto-script and front-end recording off, and
         registers itself in JuiceMgrAccess.
*/
// 0x8370B858
PadConfigManager::PadConfigManager()
{
    mEnabled = true;
    mInitialized = true;
    mAutoScriptEnabled = false;
    mFeNavRecordEnabled = false;
    JuiceMgrAccess::pJuicePadConfigMgr = this;
}

/**
  \brief Returns the pad config manager, constructing it on first use.
*/
// 0x8370B8D8
PadConfigManager *PadConfigManager::InstanceFunction()
{
    static PadConfigManager padConfigManagerInstance;

    return &padConfigManagerInstance;
}

/**
  \brief Handles a message from the server.

  PAD_MONKEY_STATE_FROM_SERVER sets the JuiceMonkey mode (eMonkeyState),
  PAD_BUTTON_STATE_FROM_SERVER disables (0) or enables (1) a JuicePad button,
  PAD_FREQUENCY_VALUE_FROM_SERVER sets how often the monkey presses a button; the three
  ENABLE_DISABLE commands switch the pad monkey, auto-script and front-end recording on (1) or
  off (any other value).

  \param message  A Command of the pad config block.
*/
// 0x8370B948
void PadConfigManager::ProcessMessage(const int message)
{
    switch (message)
    {
        case PAD_MONKEY_STATE_FROM_SERVER:
        {
            int state = mCom->GetInt();
            JuiceMonkey::Instance()->SetMonkeyState(static_cast<eMonkeyState>(state));
            break;
        }

        case PAD_BUTTON_STATE_FROM_SERVER:
        {
            int buttonnum = mCom->GetInt();
            int val = mCom->GetInt();

            // Values other than 0 and 1 are ignored.
            if (val == 0)
                JuicePad::Instance()->DisableButton(static_cast<eJuiceButtonNames>(buttonnum));
            else if (val == 1)
                JuicePad::Instance()->EnableButton(static_cast<eJuiceButtonNames>(buttonnum));
            break;
        }

        case PAD_FREQUENCY_VALUE_FROM_SERVER:
        {
            int buttonnum = mCom->GetInt();
            int val = mCom->GetInt();
            JuiceMonkey::Instance()->SetButtonFrequency(static_cast<eJuiceButtonNames>(buttonnum), val);
            break;
        }

        case PAD_MONKEY_ENABLE_DISABLE:
        {
            int val = mCom->GetInt();

            if (val == 1)
                JuiceMonkey::Instance()->ActivatePadMonkey(0);
            else
                JuiceMonkey::Instance()->DeactivatePadMonkey();
            break;
        }

        case PAD_AUTO_SCRIPT_ENABLE_DISABLE:
        {
            int val = mCom->GetInt();

            if (val == 1)
                ActivateAutoScript(true);
            else
                ActivateAutoScript(false);
            break;
        }

        case PAD_FE_RECORD_ENABLE_DISABLE:
        {
            int val = mCom->GetInt();

            if (val == 1)
                ActivateFeRecord(true);
            else
                ActivateFeRecord(false);
            break;
        }
    }
}

/**
  \brief While auto-script is on, sends a command to the server (PAD_SCRIPT_COMMAND) with the
         milliseconds since the previous one. Commands of 0 or less, and commands less than
         kAutoScriptFrameInterval frames after the previous one, are dropped.
  \param command  The command.
*/
// 0x8370BBC0
void PadConfigManager::SendAutoScriptCommand(int command)
{
    if (mAutoScriptEnabled)
    {
        static unsigned int startTime;
        static int oldFrame;

        int curFrame = JuiceHook::Instance()->GetFrame();
        int frameDelta = curFrame - oldFrame;

        if (command > 0 && frameDelta >= kAutoScriptFrameInterval)
        {
            int timeDiff = SystemManager::Instance()->GetTimeElapsed(startTime);
            startTime = SystemManager::Instance()->GetCurrentSystemTime();
            oldFrame = curFrame;

            mCom->NewMsg(PAD_SCRIPT_COMMAND);
            mCom->PutInt(command);
            mCom->PutInt(timeDiff);
            mCom->EndMsg();
            mCom->Send();
        }
    }
}

/**
  \brief While front-end recording is on, sends the buttons pressed since the last call to the
         server (FE_BUTTON_PRESS_FROM_CONSOLE): the button mask, then the value of each pressed
         button, clearing each sent button from maxValues.
  \param maxValues  The pad state holding the strongest value of each button pressed so far.
*/
// 0x8370BCC0
void PadConfigManager::SendFeNavButtons(tJuicePad *maxValues)
{
    if (mFeNavRecordEnabled && maxValues->mButtons > 0)
    {
        mCom->NewMsg(FE_BUTTON_PRESS_FROM_CONSOLE);
        mCom->PutInt(maxValues->mButtons);

        // Button i (eJuiceButtonNames) is bit i - 1 of mButtons. The loop starts at 0, not at
        // JUICEPAD_DPADUP, as shipped: the first pass shifts by -1.
        for (int i = 0; i < LAST_BUTTON; ++i)
        {
            int mask = 1;
            int buttonHolder = maxValues->mButtons;
            buttonHolder >>= i - 1;
            buttonHolder &= mask;

            if (buttonHolder)
            {
                mCom->PutFloat(maxValues->mButtonVal[i]);
                maxValues->mButtonVal[i] = 0.0f;
                maxValues->mButtons &= ~(1 << (i - 1));
            }
        }

        mCom->EndMsg();
        mCom->Send();
    }
}

/**
  \brief Tells whether front-end navigation recording is on.
  \return  mFeNavRecordEnabled.
*/
// 0x8370BE18
bool PadConfigManager::IsFeNavRecording()
{
    return mFeNavRecordEnabled;
}

/**
  \brief Takes the communicator and asks the server for the pad monkey settings (PAD_MONKEY_INIT).
  \param communicator  The Juice communicator.
*/
// 0x8370BE28
void PadConfigManager::Initialize(cJuiceCom *communicator)
{
    Processor::Initialize(communicator);
    mCom = communicator;
    mCom->NewMsg(PAD_MONKEY_INIT);
    mCom->EndMsg();
    mCom->Send();
}

/**
  \brief Switches front-end navigation recording on or off.
  \param flag  true to record.
*/
// 0x8370BE90
void PadConfigManager::ActivateFeRecord(bool flag)
{
    mFeNavRecordEnabled = flag;
}

/**
  \brief Switches auto-script commands on or off.
  \param flag  true to send them.
*/
// 0x8370BEA8
void PadConfigManager::ActivateAutoScript(bool flag)
{
    mAutoScriptEnabled = flag;
}

/**
  \brief Does nothing (everything happens in ProcessMessage and the Send functions).
*/
// 0x8370BEC0
void PadConfigManager::Update()
{
}

/**
  \brief Puts the pad monkey back in MONKEY_RANDOM mode.
*/
// 0x8370BEC8
void PadConfigManager::Disable()
{
    JuiceMonkey::Instance()->SetMonkeyState(MONKEY_RANDOM);
}

} // namespace Juice
