// (c) Electronic Arts. All Rights Reserved.

/// \file
/// IExtension: what the game supplies to the Juice console (its details, pad conversion,
/// pausing, screenshots, the choice of managers).

#ifndef JUICECORE_JUICEEXTENSION_H
#define JUICECORE_JUICEEXTENSION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "juice/inireader.h"

namespace Juice {

class JuiceHook;

/**
  \brief The game's side of Juice. The game derives its extension from this (SkateJuiceExtension);
         the extension constructed last is the active one (ActiveExtension).

  The defaults below are what the console uses where the game does not override them.

  Note on the order of the overloaded functions: the compiler groups the overloads of a virtual
  function in the vtable where the first one is declared, last declared first. The declarations
  are in the source order that gives the shipped vtable (GamePadToJuicePad(void *, eJuicePadNum)
  in slot 11 before the pure GamePadToJuicePad(void *, tJuicePad *), UpdatePad(void *,
  eJuicePadNum) in slot 41 before UpdatePad(void *)).
*/
class IExtension
{
public:
    /// Called after every JuiceUpdate.
    virtual void PostJuiceUpdate() = 0;

    /// Details the system manager sends to the server.
    virtual const char *GetTitleName() = 0;

    virtual const char *GetBuildName() = 0;

    virtual const char *GetChangeList() = 0;

    /// The title a console reset relaunches (with GetXboxPath).
    virtual const char *GetConsoleTarget() = 0;

    /// The executable, for the error manager's map file offsets (with PreferedLoadAddress).
    virtual const char *GetXboxExeName() = 0;

    /// The Juice server.
    virtual const char *GetServerIP() = 0;

    virtual const char *GetConsoleName() = 0;

    virtual const int GetServerPort() = 0;

    /// Called before the console resets.
    virtual const int GetReadyToReset() = 0;

    /// Called while JuiceHook::LoadSync waits for a file to load.
    virtual void FileSyncUpdate() = 0;

    /// Copies the game's input of the master pad into the Juice pad.
    virtual void GamePadToJuicePad(void *gameInput, tJuicePad *juiceInput) = 0;

    /// Copies the Juice pad back into the game's input.
    virtual void JuicePadToGamePad(tJuicePad *juiceInput, void *gameInput) = 0;

    /// \return  Nonzero once the file fileHandle has loaded (JuiceHook::LoadSync).
    virtual const int HasFileLoaded(const void *fileHandle) = 0;

    /// Creates the game's scripting extension, once connected.
    // 0x8371C018
    virtual void InstantiateScriptExt() { }

    /// Called by JuiceHook::TakeScreenshotWorker (nothing by default).
    virtual void JuiceScreenshotWorker();

    /// \return  The directory the title was launched from when that is on drive E:, else NULL.
    virtual const char *GetXboxPath();

    /// \return  The build date (the date this was compiled: the shipped build says "Oct 10 2007").
    // 0x82A95530
    virtual const char *GetBuildDate() { return "Oct 10 2007"; }

    /// \return  Milliseconds JuiceHook::Connect waits for the managers to initialize.
    // 0x8371C020
    virtual const unsigned int GetInitializationTimeOut() { return 30000; }

    /// \return  Milliseconds without data from the server before the connection is given up.
    // 0x82A95540
    virtual const unsigned int GetHeartBeatTimeOut() { return 20000; }

    /// The server tried after GetServerIP:GetServerPort.
    // 0x82A95550
    virtual const char *GetBackupServerIP() { return "127.0.0.1"; }

    // 0x82A95560
    virtual const int GetBackupServerPort() { return 0; }

    // 0x8371C030
    virtual const int NetworkInitRetries() { return 17000; }

    /// \return  How many times JuiceHook::Connect tries each server (3).
    virtual const int GetInitialConnectionAttempts();

    /// \return  How many times cJuiceCom::Connect checks for the connection (700000).
    virtual const int InitialConnectionRetries();

    /// Milliseconds between those checks.
    // 0x8371C040
    virtual const int WaitBetweenInitialConnectionRretries() { return 100; }

    // 0x8371C050
    virtual const int WaitBetweenNetworkInitRetries() { return 100; }

    /// Lets other threads run for dur milliseconds (nothing by default).
    // 0x8371C060
    virtual void ThreadYield(int dur) { }

    /// Front-end state for scripts.
    // 0x82A95570
    virtual const char *GetScreenName() { return "null"; }

    // 0x82A95580
    virtual const char *GetPopupName() { return "null"; }

    // 0x82A95590
    virtual const char *GetPopupCheck() { return "false"; }

    // 0x82A955A0
    virtual const char *GetCursorPos() { return "null"; }

    /// \return  The game time coverage events are stamped with.
    // 0x8371C070
    virtual float GetGameTime() { return 0.0f; }

    /// \return  1 when JuiceHook::Connect may connect.
    // 0x82A955B0
    virtual const int IsOkToConnect() { return 1; }

    /// Called by the replay manager when a segment playback ends, to reset the game's pads.
    // 0x82A955C0
    virtual void ResetGamePad() { }

    /// Called by the error manager on a crash, once the call stacks are sent.
    // 0x82A955C8
    virtual void CrashEvent() { }

    /// Called last on a crash; by default waits 3 seconds.
    virtual void CrashComplete();

    /// \return  The address the executable is linked to load at.
    // 0x8371C088
    virtual unsigned int PreferedLoadAddress() { return 0x400000; }

    /// \return  Milliseconds after which a thread counts as hung.
    // 0x82A955D0
    virtual const int HangTimeoutLength() { return 20000; }

    /// Runs the game's input of the master pad through the Juice pad (scripted and monkey
    /// input, replay) and back.
    virtual void UpdatePad(void *input);

    /// Copies the game's input of pad padNum into its Juice pad (nothing by default).
    // 0x82A955E0
    virtual void GamePadToJuicePad(void * /*input*/, eJuicePadNum /*padNum*/) { }

    /// Copies the Juice pad of pad padNum back into the game's input (nothing by default).
    // 0x82A955E8
    virtual void JuicePadToGamePad(void * /*input*/, eJuicePadNum /*padNum*/) { }

    /// UpdatePad for pad padNum.
    virtual void UpdatePad(void *input, eJuicePadNum padNum);

    /// Takes the screenshot name the server asked for (JUICE_TAKE_SCREENSHOT); by default tells
    /// the screenshot manager that screenshots are unavailable.
    virtual void JuiceScreenshot(char *name);

    /// \return  How many entries channel may record in a row before each further one yields
    ///          the thread (0: no limit).
    // 0x82A955F0
    virtual int NumberOfRepeatedReplayEntries(int channel) { return 0; }

    /// The priority of the Juice update thread.
    virtual const int GetJuiceThreadPriority();

    /// The hardware thread of the Juice update thread.
    // 0x82A95600
    virtual int GetJuiceUpdateProcessor() { return 0; }

    /// Pauses the game while the connection is re-established.
    // 0x82A95610
    virtual void PauseGame() { }

    // 0x82A95618
    virtual void UnPauseGame() { }

    // 0x82A95620
    virtual const int JuiceUseSimPrint() { return 0; }

    /// Creates the managers other than error, logging, system, remote file and screenshot (by
    /// default coverage, monitoring, online play, replay, RPC, pad configuration and FE).
    virtual void JuiceMgrInitialization();

    /// Details of the event a screenshot is taken for.
    virtual char *JuiceScreenshotEventName();

    virtual char *JuiceScreenshotEventOutcome();

    // 0x82A95630
    virtual int JuiceScreenshotIntValue() { return 0; }

    // 0x82A95640
    virtual float JuiceScreenshotFloatResult() { return 0.0f; }

    virtual char *JuiceScreenshotImageName();

    virtual char *JuiceScreenshotCoordinate();

    /// \return  The screenshots' image format ("TGA").
    virtual const char *JuiceScreenshotImageType();

    /// \return  The value of button at rest.
    // 0x82A95650
    virtual float GetButtonBaseValue(int button) { return 0.0f; }

    /// \return  The largest value of an analog button.
    // 0x8371C098
    virtual float GetButtonValueRange() { return 255.0f; }

    /// \return  The value below which button counts as released.
    // 0x82A95660
    virtual float GetButtonReleaseThreshold(int button) { return 50.0f; }

    /// The server changed an attribute of the current front-end screen.
    // 0x82A95670
    virtual void HandleFeAttributeChange(char * /*attribute*/, char * /*value*/) { }

    /// The server changed the front-end context.
    // 0x82A95678
    virtual void HandleFeContextChange(char * /*category*/, char * /*name*/) { }

    /// Front-end navigation starts.
    // 0x82A95680
    virtual void FeNavInit() { }

    /// The server refused or dropped the console, for the reason given.
    // 0x82A95688
    virtual void HandleServerDisconnectingConsole(ConnectionRejection /*reason*/, char * /*message*/) { }

    /// \return  Nonzero to reconnect when a send fails (0).
    virtual const int GetReconnectOnSendError();

    /// \return  Nonzero to reconnect after the heartbeat time-out instead of dropping Juice (0).
    virtual const int GetReconnectOnReceiveTimeOut();

    /// \return  How many reconnections cJuiceCom::AttemptReconnect tries (20).
    virtual const int GetReconnectRetries();

    /// \return  The active extension (NULL when there is none).
    // 0x8371B928
    static IExtension *ActiveExtension() { return IExtension::sCurrentExtension; }

protected:
    /// Becomes the active extension.
    IExtension();

    /// Leaves no active extension.
    virtual ~IExtension();

private:
    friend class JuiceHook;     // JuiceHook::PreInitialize sets sCurrentExtension

    static IExtension *sCurrentExtension;
};

} // namespace Juice

#endif // JUICECORE_JUICEEXTENSION_H
