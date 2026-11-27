// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SystemManager: the Juice manager of the system messages (connection and version handshake,
/// heartbeat and frame updates, pause, redirection, automation mode, console reset) and the
/// millisecond system clock the other managers time with.

#include "juicecore/juicecom.h"
#include "juicecore/juicecore.h"
#include "juicecore/juiceextension.h"
#include "system/juicesystemmanager.h"
#include "juicecore/juicedebugsystem.h"
#include "juicecore/juicemgraccess.h"

#include <string.h>
#include <xtl.h>
#include <xbdm.h>

namespace Juice {

/// Version of this JuiceConsole build, reported to the server in VERSION_INFO_CONSOLE.
#define JUICE_CONSOLE_VERSION "1.7.4"

/// Juice protocol version the console speaks (sent with the version info and with each CONNECTION).
enum { kJuiceProtocolVersion = 3 };

unsigned int SystemManager::mHeartBeatRate = DEFAULT_HEART_BEAT_RATE;
bool SystemManager::mHasSetFreq;
float SystemManager::mSystemFrequencyScaler;

/**
  \brief Creates the manager (not paused, user mode, reboots enabled for automation, frame update
         rate 30, no game session) and registers it in JuiceMgrAccess.
*/
// 0x837173F8
SystemManager::SystemManager()
    : mPause(false),
      mRecvHeartBeat(false),
      mInAutomationMode(0),
      mInScriptingMode(0),
      mAutomationCrashReboot(1),
      mAutomationDisconnectReboot(1),
      mRedirected(false),
      mFrameUpdateRate(30),
      mGameSessionID(-1),
      mElapsedTime(0),
      mTimeOut(INITIAL_HEART_BEAT_TIMEOUT)
{
    mStartTime = GetCurrentSystemTime();
    mInitialized = false;
    JuiceMgrAccess::pJuiceSystemMgr = this;
}

/**
  \brief Returns the system manager, constructing it on first use.
*/
// 0x837174E8
SystemManager *SystemManager::Instance()
{
    static SystemManager systemManagerInstance;
    return &systemManagerInstance;
}

/**
  \brief Starts the heartbeat interval and sends the server the console's version info and its
         SYSTEM_INIT message (title, build, MAC address, console name and type, time-outs and
         retry counts from the active extension).
  \param communicator  The communicator to the server.
*/
// 0x83717558
void SystemManager::Initialize(cJuiceCom *communicator)
{
    mHeartIntervalStart = GetCurrentSystemTime();
    mCom = communicator;
    mRedirected = false;

    const char *titleName = IExtension::ActiveExtension()->GetTitleName();
    const char *buildName = IExtension::ActiveExtension()->GetBuildName();
    const char *buildDate = IExtension::ActiveExtension()->GetBuildDate();
    const char *changeList = IExtension::ActiveExtension()->GetChangeList();
    const char *consoleName = IExtension::ActiveExtension()->GetConsoleName();
    const char *macAddress = mCom->GetMacAddress();
    const int initTimeOut = IExtension::ActiveExtension()->GetInitializationTimeOut();
    const int heartbeatTimeOut = IExtension::ActiveExtension()->GetHeartBeatTimeOut();
    const int initRetries = IExtension::ActiveExtension()->NetworkInitRetries();
    const int initConnectionRetries = IExtension::ActiveExtension()->InitialConnectionRetries();
    const char *consoleType = "XBOX360";

    mCom->NewMsg(VERSION_INFO_CONSOLE);
    mCom->PutString(JUICE_CONSOLE_VERSION);
    mCom->PutInt(kJuiceProtocolVersion);
    mCom->EndMsg();

    mCom->NewMsg(SYSTEM_INIT);
    mCom->PutString(titleName);
    mCom->PutString(buildName);
    mCom->PutString(buildDate);
    mCom->PutString(changeList);
    mCom->PutString(macAddress);
    mCom->PutString(consoleName);
    mCom->PutString(consoleType);
    mCom->PutInt(initTimeOut);
    mCom->PutInt(heartbeatTimeOut);
    mCom->PutInt(initRetries);
    mCom->PutInt(initConnectionRetries);
    mCom->EndMsg();
    mCom->Send();
}

/**
  \brief Handles a system message from the server (its arguments are read from mCom).
  \param message  The message id.
*/
// 0x83717818
void SystemManager::ProcessMessage(const int message)
{
    switch (message)
    {
        case SYSTEM_PAUSE_GAME:
            // Toggles the pause; the server gets the new state back.
            mElapsedTime = 0;
            mPause = !mPause;
            SendPauseAck(mPause);
            if (mPause)
                IExtension::ActiveExtension()->PauseGame();
            else
                IExtension::ActiveExtension()->UnPauseGame();
            break;

        case FRAME_UPDATE:
            mRecvHeartBeat = true;
            break;

        case SYSTEM_FILTER_COMMANDS:
            // What FilterCommands turns the commands filtered while paused into: ignored.
            break;

        case JUICE_DISABLE_SYSTEM:
        {
            // The server drops the console: the extension gets the reason and message, then
            // Juice disconnects and disables itself.
            char buff[512];
            int reason = mCom->GetInt();
            strcpy(buff, mCom->GetString());
            IExtension::ActiveExtension()->HandleServerDisconnectingConsole(static_cast<ConnectionRejection>(reason), buff);
            JuiceHook::Instance()->DisconnectJuice();
            JuiceHook::Instance()->DisableJuice();
            break;
        }

        case SYSTEM_AUTOMATION_MODE:
            mInAutomationMode = 1;
            break;

        case SYSTEM_SCRIPTING_MODE:
            mInScriptingMode = 1;
            break;

        case SYSTEM_USER_MODE:
            mInAutomationMode = 0;
            mInScriptingMode = 0;
            break;

        case SYSTEM_AUTOMATION_CRASH_REBOOT:
            if (mCom->GetInt() > 0)
                mAutomationCrashReboot = 1;
            else
                mAutomationCrashReboot = 0;
            break;

        case SYSTEM_AUTOMATION_DISCONNECT_REBOOT:
            if (mCom->GetInt() > 0)
                mAutomationDisconnectReboot = 1;
            else
                mAutomationDisconnectReboot = 0;
            break;

        case SYSTEM_MANAGER_INIT:
        {
            // The server's answer to the handshake: frame update rate and game session ID.
            int newRate = mCom->GetInt();
            mGameSessionID = mCom->GetInt();
            mFrameUpdateRate = newRate;
            mInitialized = true;
            break;
        }

        case SYSTEM_RESET:
            mCom->Disconnect();
            ResetConsole();
            break;

        case REDIRECT_CONNECTION:
        {
            // Reconnects to the server at the address and port the message gives.
            char newIP[256];
            strcpy(newIP, mCom->GetString());
            int newPort = mCom->GetInt();
            mCom->Disconnect();
            mCom->Connect(newIP, newPort);
            mRedirected = true;
            break;
        }

        default:
            // 244 is the line of this call in the original source (passed as __LINE__ there).
            DebugSystem::WarningOnMsg(244, __FUNCTION__, __FILE__, message, "Invalid command %d was sent to the System Manager.");
            break;
    }
}

/**
  \brief Waits (busy, on the system clock) for a time.
  \param dur  The time to wait in milliseconds.
*/
// 0x83717C40
void SystemManager::BlockingWait(int dur)
{
    unsigned int timeToWait = dur;
    unsigned int startTime = GetCurrentSystemTime();
    unsigned int timeDiff = 0;

    while (timeDiff < timeToWait)
        timeDiff += GetTimeElapsed(startTime);
}

/**
  \brief Sends the server a CONNECTION message through the communicator's own writer.
  \param gameSessionID  The game session to reconnect to, or negative for a first connection.
  \param juiceCom       The communicator.
*/
// 0x83717CA8
void SystemManager::RegisterWithServer(int gameSessionID, cJuiceCom *juiceCom)
{
    RegisterWithServer(gameSessionID, juiceCom, juiceCom);
}

/**
  \brief Sends the server a CONNECTION message (connection type, MAC address, protocol version)
         when the communicator is connected.
  \param gameSessionID  The game session to reconnect to, or negative for a first connection.
  \param juiceCom       The communicator that sends the message.
  \param writer         The writer the message is built in.
*/
// 0x83717CF8
void SystemManager::RegisterWithServer(int gameSessionID, cJuiceCom *juiceCom, JuiceMsgWriter *writer)
{
    if (juiceCom->IsConnected())
    {
        writer->ResetWriteBuffer();
        writer->NewMsg(CONNECTION);

        // A reconnect is an ONLINE_RECONNECT while JuiceHook holds the connection paused, else a
        // RECONNECT (ONLINE_RECONNECT + 1).
        bool recon = gameSessionID >= 0;
        int subtype = recon ? ONLINE_RECONNECT + !JuiceHook::Instance()->IsConnectionPaused() : INTIAL_CONNECT;

        writer->PutInt(subtype);
        writer->PutString(juiceCom->GetMacAddress());
        writer->PutInt(kJuiceProtocolVersion);
        writer->EndMsg();
        juiceCom->Send(writer);
    }
}

// 0x83717DF0
bool SystemManager::IsRedirecting()
{
    return mRedirected;
}

// 0x83717E00
int SystemManager::GetGameSessionID()
{
    return mGameSessionID;
}

// 0x83717E10
bool SystemManager::IsGamePaused()
{
    return mPause;
}

// 0x83717E20
int SystemManager::InAutomationMode()
{
    return mInAutomationMode;
}

// 0x83717E30
int SystemManager::InScriptingMode()
{
    return mInScriptingMode;
}

// 0x83717E40
int SystemManager::AutomationCrashReboot()
{
    return mAutomationCrashReboot;
}

// 0x83717E50
void SystemManager::SetAutomationCrashOption(int val)
{
    mAutomationCrashReboot = val;
}

// 0x83717E68
int SystemManager::AutomationDisconnectReboot()
{
    return mAutomationDisconnectReboot;
}

// 0x83717E78
void SystemManager::SetAutomationDisconnectOption(int val)
{
    mAutomationDisconnectReboot = val;
}

/**
  \brief While the game is paused, turns every command except the heartbeat, pause, RPC, game pad
         and screenshot ones into SYSTEM_FILTER_COMMANDS (which ProcessMessage ignores).
  \param cmd  The command id; replaced when filtered.
*/
// 0x83717E90
void SystemManager::FilterCommands(int &cmd)
{
    if (mPause)
    {
        switch (cmd)
        {
            case RPC_EXECUTE:
                break;
            case SYSTEM_PAUSE_GAME:
                break;
            case FRAME_UPDATE:
                break;
            case PAD_FREQUENCY_VALUE_FROM_SERVER:
                break;
            case PAD_MONKEY_STATE_FROM_SERVER:
                break;
            case PAD_BUTTON_STATE_FROM_SERVER:
                break;
            case PAD_AUTO_SCRIPT_INIT:
                break;
            case PAD_MONKEY_INIT:
                break;
            case PAD_MONKEY_ENABLE_DISABLE:
                break;
            case PAD_AUTO_SCRIPT_ENABLE_DISABLE:
                break;
            case JUICE_SCREENSHOT_DEBUGIP:
                break;
            case JUICE_TAKE_SCREENSHOT:
                break;
            case JUICE_SCREENSHOT_GET_EVENT_INFO:
                break;
            case NO_MESSAGE:
                break;
            default:
                cmd = SYSTEM_FILTER_COMMANDS;
        }
    }
}

/**
  \brief Sends the frame update when it is due (see Update).
*/
// 0x837183A8
void SystemManager::SendFrameUpdate()
{
    Update();
}

/**
  \brief Resets the console after the extension got ready for it: a title whose launch path starts
         with E (the development kit drive) is set as the title to boot and the console reboots;
         any other relaunches default.xex.
*/
// 0x837183E0
void SystemManager::ResetConsole()
{
    char diskName[256];
    _DM_XBE xbeInfo;

    DmGetXbeInfo(diskName, &xbeInfo);
    // LaunchPath is an array, so the NULL test always passes (the binary still makes it).
    if (xbeInfo.LaunchPath != NULL && xbeInfo.LaunchPath[0] != 'E' && xbeInfo.LaunchPath[0] != 'e')
    {
        IExtension::ActiveExtension()->GetReadyToReset();
        XLaunchNewImage("default.xex", 0);
    }
    else
    {
        IExtension::ActiveExtension()->GetReadyToReset();
        DmSetTitleEx(IExtension::ActiveExtension()->GetXboxPath(), IExtension::ActiveExtension()->GetConsoleTarget(), "", DMTITLE_UNPERSIST);
        DmReboot(DMBOOT_WAIT);
    }
}

/**
  \brief Sends the server a FRAME_UPDATE (the current frame) once per heartbeat interval.
*/
// 0x837184F8
void SystemManager::Update()
{
    mHeartIntervalDifference += GetTimeElapsed(mHeartIntervalStart);
    if (mHeartIntervalDifference > mHeartBeatRate)
    {
        mHeartIntervalDifference = 0;
        mCom->NewMsg(FRAME_UPDATE);
        mCom->PutInt(JuiceHook::Instance()->GetFrame());
        mCom->EndMsg();
        mCom->Send();
    }
}

// 0x837185B8
void SystemManager::Disable()
{
}

/**
  \brief Reads the performance counter frequency once and keeps the factor that turns counter
         ticks into milliseconds (only the low 32 bits of the frequency are used).
*/
// 0x837185C0
void SystemManager::SetFrequency()
{
    _LARGE_INTEGER freq;
    unsigned int system_freq;

    QueryPerformanceFrequency(&freq);
    system_freq = freq.LowPart;
    mSystemFrequencyScaler = 1.0f / (static_cast<float>(system_freq) / 1000.0f);
    mHasSetFreq = true;
}

/**
  \brief Sets how often Update sends a frame update.
  \param heartBeatRate  The interval in milliseconds.
*/
// 0x83718640
void SystemManager::SetHeartBeatRate(unsigned int heartBeatRate)
{
    mHeartBeatRate = heartBeatRate;
}

// 0x83718658
unsigned int SystemManager::GetHeartBeatRate()
{
    return mHeartBeatRate;
}

/**
  \brief The system clock in milliseconds, from the low 32 bits of the performance counter (so it
         wraps when they do).
*/
// 0x83718668
unsigned int SystemManager::GetCurrentSystemTime()
{
    _LARGE_INTEGER time;
    unsigned int current_time;

    if (!mHasSetFreq)
        SetFrequency();
    QueryPerformanceCounter(&time);
    current_time = time.LowPart;
    return static_cast<unsigned int>(current_time * mSystemFrequencyScaler);
}

/**
  \return  The low 32 bits of the performance counter.
*/
// 0x837186E8
unsigned int SystemManager::GetTick()
{
    _LARGE_INTEGER time;
    unsigned int current_time;

    QueryPerformanceCounter(&time);
    current_time = time.LowPart;
    return current_time;
}

/**
  \brief Milliseconds since a time, which becomes the current time.
  \param start_time  The time to measure from; set to the current system time.
  \return            The elapsed time, or 0 when the clock wrapped since start_time.
*/
// 0x83718718
unsigned int SystemManager::GetTimeElapsed(unsigned int &start_time)
{
    unsigned int end_time = GetCurrentSystemTime();
    unsigned int diff = 0;

    if (start_time <= end_time)
        diff = end_time - start_time;
    start_time = end_time;
    return diff;
}

/**
  \brief Tells the server the game's language.
  \param lang  The language.
*/
// 0x83718780
void SystemManager::SetLanguage(JuiceLanguage lang)
{
    mCom->NewMsg(SYSTEM_SET_LANGUAGE);
    mCom->PutInt(lang);
    mCom->EndMsg();
}

/**
  \brief Tells the server whether the game is paused now (SYSTEM_CONSOLE_PAUSE_STATE, 1 or 0).
  \param state  Whether it is paused.
*/
// 0x837187D0
void SystemManager::SendPauseAck(bool state)
{
    mCom->NewMsg(SYSTEM_CONSOLE_PAUSE_STATE);
    if (state)
        mCom->PutInt(1);
    else
        mCom->PutInt(0);
    mCom->EndMsg();
}

} // namespace Juice
