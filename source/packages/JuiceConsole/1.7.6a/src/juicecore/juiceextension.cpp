// (c) Electronic Arts. All Rights Reserved.

/// \file
/// IExtension: the default implementations of the game's Juice extension (connection settings,
/// pad input through the Juice pad and replay, crash wait, title path, manager creation and
/// screenshot details).

#include "coverage/juicecoverage.h"
#include "fe/juicefemanager.h"
#include "juicecore/juicecore.h"
#include "juicecore/juiceextension.h"
#include "juicecore/juicepad.h"
#include "juicepad/juicepadconfigmanager.h"
#include "monitoring/juicemonitoring.h"
#include "online/juiceonlineplaymgr.h"
#include "replay/juicereplaymanager.h"
#include "screenshot/juicescreenshotmgr.h"
#include "scripting/juicerpcmanager.h"
#include "system/juicesystemmanager.h"
#include "juicecore/juicemgraccess.h"

#include <string.h>
#include <xbdm.h>

namespace Juice {

IExtension *IExtension::sCurrentExtension;

/**
  \brief Makes this extension the active one.
*/
// 0x83712D28
IExtension::IExtension()
{
    IExtension::sCurrentExtension = this;
}

/**
  \brief Returns how many times JuiceHook tries the initial connection.
*/
// 0x83712D58
const int IExtension::GetInitialConnectionAttempts()
{
    return 3;
}

/**
  \brief Returns how many times cJuiceCom::Connect polls for the connection to come up.
*/
// 0x83712D68
const int IExtension::InitialConnectionRetries()
{
    return 700000;
}

} // namespace Juice

/**
  \brief Tests whether a button is set in a replayed button mask.
  \param buttonNum  The button (an eJuiceButtonNames; bit buttonNum - 1 of the mask).
  \param butMask    The button mask.
  \return           1 when the button's bit is set, otherwise 0.
*/
// 0x83712D78
int ShouldWeUseThisButton(int buttonNum, int butMask)
{
    int mask = 1;

    butMask >>= buttonNum - 1;
    butMask &= mask;
    return butMask;
}

namespace Juice {

/**
  \brief Runs the game's input of the master pad through the Juice pad and back.

  The game's input is converted into the master Juice pad, which adds scripted and monkey input.
  While a replay runs, the button mask and the value of every button set in the replayed mask
  come from (or go to) the replay's joystick channel. While FE navigation is being recorded, the
  input is saved; then the Juice pad is converted back into the game's input and its buttons are
  reset.

  \param input  The game's pad input.
*/
// 0x83712DB8
void IExtension::UpdatePad(void *input)
{
    tJuicePad *juicePad = JuicePad::Instance()->GetMasterPad();

    IExtension::ActiveExtension()->GamePadToJuicePad(input, juicePad);
    JuicePad::Instance()->UpdateJuicePad();

    if (JuiceMgrAccess::pJuiceReplayMgr && JuiceMgrAccess::pJuiceReplayMgr->IsReplayEnabled())
    {
        unsigned int replayMask = 0;
        unsigned int buttonMask = juicePad->mButtons;

        // The live buttons stay pressed on top of the replayed ones; only the values of the
        // buttons the replay has pressed are replayed.
        juicePad->mButtons = JuiceHook::Instance()->ReplayData(juicePad->mButtons, REPLAY_CHANNEL_JOYEVENTS, "", 0);
        replayMask = juicePad->mButtons;
        juicePad->mButtons |= buttonMask;

        for (int i = JUICEPAD_DPADUP; i < LAST_BUTTON; i++)
        {
            if (ShouldWeUseThisButton(i, replayMask) == 1)
                juicePad->mButtonVal[i] = JuiceHook::Instance()->ReplayData(juicePad->mButtonVal[i], REPLAY_CHANNEL_JOYEVENTS, "", 0);
        }
    }

    if (JuiceMgrAccess::pJuicePadConfigMgr && JuiceMgrAccess::pJuicePadConfigMgr->IsFeNavRecording())
        JuicePad::Instance()->SaveLastInput();

    IExtension::ActiveExtension()->JuicePadToGamePad(juicePad, input);
    JuicePad::Instance()->ResetButtons();
}

/**
  \brief Runs the game's input of pad padNum through its Juice pad and back (as UpdatePad for the
         master pad, on the pad's tGamePad).
  \param input   The game's pad input.
  \param padNum  The pad.
*/
// 0x83712FF8
void IExtension::UpdatePad(void *input, eJuicePadNum padNum)
{
    IExtension::ActiveExtension()->GamePadToJuicePad(input, padNum);
    tGamePad *gamePad = JuicePad::Instance()->GetGamePad(padNum);

    if (JuiceMgrAccess::pJuiceReplayMgr && JuiceMgrAccess::pJuiceReplayMgr->IsReplayEnabled())
    {
        unsigned int replayButtons;
        unsigned int replayMask = 0;
        unsigned int buttonMask = gamePad->GetButtonMask();

        replayButtons = buttonMask;
        replayButtons = JuiceHook::Instance()->ReplayData(replayButtons, REPLAY_CHANNEL_JOYEVENTS, "", 0);
        replayMask = replayButtons;
        replayButtons |= buttonMask;
        gamePad->SetButtonMask(replayButtons);

        for (int i = JUICEPAD_DPADUP; i < LAST_BUTTON; i++)
        {
            if (ShouldWeUseThisButton(i, replayMask) == 1)
            {
                short buttonVal = gamePad->GetButton(static_cast<eJuiceButtonNames>(i));

                buttonVal = JuiceHook::Instance()->ReplayData(buttonVal, REPLAY_CHANNEL_JOYEVENTS, "", 0);
                gamePad->SetButton(static_cast<eJuiceButtonNames>(i), buttonVal);
            }
        }
    }

    if (JuiceMgrAccess::pJuicePadConfigMgr && JuiceMgrAccess::pJuicePadConfigMgr->IsFeNavRecording())
        JuicePad::Instance()->SaveLastInput();

    IExtension::ActiveExtension()->JuicePadToGamePad(input, padNum);
    gamePad->ResetPad();
}

/**
  \brief Called last on a crash: waits 3 seconds (giving the crash report time to go out).
*/
// 0x83713240
void IExtension::CrashComplete()
{
    unsigned int timeToWait = 3000;
    unsigned int startTime = SystemManager::Instance()->GetCurrentSystemTime();
    unsigned int timeDiff = 0;

    for (;;)
    {
        timeDiff += SystemManager::Instance()->GetTimeElapsed(startTime);
        if (timeDiff > timeToWait)
            break;
    }
}

/**
  \brief Returns the folder the running title was launched from.

  Only a title launched from the development kit's drive E: has one. The folder is taken from
  the launch path once; each call appends it to the returned buffer again.

  \return  The folder, with its trailing backslash; NULL when the title was not launched from E:.
*/
// 0x837132B0
const char *IExtension::GetXboxPath()
{
    char diskName[256];
    DM_XBE xbeInfo;

    DmGetXbeInfo(diskName, &xbeInfo);

    if (xbeInfo.LaunchPath && (xbeInfo.LaunchPath[0] == 'E' || xbeInfo.LaunchPath[0] == 'e'))
    {
        static char path[256];
        static char *exePath = strrchr(xbeInfo.LaunchPath, '\\') + 1;

        strncat(path, xbeInfo.LaunchPath, exePath - xbeInfo.LaunchPath);
        return path;
    }

    return NULL;
}

/**
  \brief Creates the coverage, monitoring, online play, replay, RPC, pad configuration and FE
         managers.
*/
// 0x83713388
void IExtension::JuiceMgrInitialization()
{
    CoverageManager::Activate();
    MonitorManager::Activate();
    JuiceOnlinePlayMgr::Activate();
    ReplayManager::Instance();
    RemoteProcedureManager::Instance();
    PadConfigManager::Activate();
    FEManager::Instance();
}

/**
  \brief Takes a screenshot the server asked for: by default tells the screenshot manager that
         screenshots are unavailable.
*/
// 0x83713428
void IExtension::JuiceScreenshot(char *)
{
    JuiceScreenshotMgr::Instance()->ScreenshotUnavailable();
}

/**
  \brief Returns whether a failed send makes cJuiceCom reconnect (not by default).
*/
// 0x83713470
const int IExtension::GetReconnectOnSendError()
{
    return 0;
}

/**
  \brief Returns whether a receive time-out makes cJuiceCom reconnect (not by default: the
         connection is dropped).
*/
// 0x83713480
const int IExtension::GetReconnectOnReceiveTimeOut()
{
    return 0;
}

/**
  \brief Returns how many times cJuiceCom::AttemptReconnect tries to reconnect.
*/
// 0x83713490
const int IExtension::GetReconnectRetries()
{
    return 20;
}

/**
  \brief Returns the priority of the Juice update thread.
*/
// 0x837134A0
const int IExtension::GetJuiceThreadPriority()
{
    return 0;
}

/**
  \brief Leaves no active extension.
*/
// 0x837134B0
IExtension::~IExtension()
{
    IExtension::sCurrentExtension = NULL;
}

/**
  \brief Returns the event a screenshot is taken for ("ScreenShotEvent" by default).
*/
// 0x837134D8
char *IExtension::JuiceScreenshotEventName()
{
    char *name = "ScreenShotEvent";

    return name;
}

/**
  \brief Returns the outcome of the screenshot's event (empty by default).
*/
// 0x837134F0
char *IExtension::JuiceScreenshotEventOutcome()
{
    char *outcome = "";

    return outcome;
}

/**
  \brief Returns the screenshot's image name (empty by default).
*/
// 0x83713508
char *IExtension::JuiceScreenshotImageName()
{
    char *name = "";

    return name;
}

/**
  \brief Returns where the screenshot was taken (empty by default).
*/
// 0x83713520
char *IExtension::JuiceScreenshotCoordinate()
{
    char *coord = "";

    return coord;
}

/**
  \brief Returns the screenshots' image format.
*/
// 0x83713538
const char *IExtension::JuiceScreenshotImageType()
{
    return "TGA";
}

/**
  \brief Does the screenshot work on the Juice thread: nothing by default.
*/
// 0x83713548
void IExtension::JuiceScreenshotWorker()
{
}

} // namespace Juice
