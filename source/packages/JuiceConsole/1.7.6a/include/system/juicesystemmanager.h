// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SystemManager: the Juice manager of the console's connection state (heartbeat, pause,
/// automation and scripting modes, registration with the server).

#ifndef SYSTEM_JUICESYSTEMMANAGER_H
#define SYSTEM_JUICESYSTEMMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "juicecore/juiceprocessor.h"
#include "juice/inireader.h"

namespace Juice {

class JuiceMsgWriter;
class cJuiceCom;

/**
  \brief The singleton manager of the system messages: the server's heartbeat, pausing the game,
         redirection to another server, automation/scripting mode and its reboot options, the
         game session ID and frame update rate the server assigns.

  Note on the order of the RegisterWithServer overloads: the compiler groups the overloads of a
  virtual function in the vtable where the first one is declared, last declared first. The
  declarations are in the source order that gives the shipped vtable (0x823EE848: slot 20 the
  overload with the writer, slot 21 the one without).
*/
class SystemManager : public Processor
{
public:
    static const unsigned int MIN_HEART_BEAT_RATE = 10;
private:
    bool mPause;
    bool mRecvHeartBeat;
    int mInAutomationMode;
    int mInScriptingMode;
    int mAutomationCrashReboot;
    int mAutomationDisconnectReboot;
    bool mRedirected;
    unsigned int mHeartIntervalStart;
    unsigned int mHeartIntervalDifference;
    int mFrameUpdateRate;
    int mGameSessionID;
    static float mSystemFrequencyScaler;
    static bool mHasSetFreq;
    unsigned int mElapsedTime;
    unsigned int mTimeOut;
    unsigned int mStartTime;
    static const unsigned int INITIAL_HEART_BEAT_TIMEOUT = 60000;
    static const unsigned int DEFAULT_HEART_BEAT_RATE = 1000;
    static unsigned int mHeartBeatRate;

public:
    static SystemManager *Instance();

    virtual void Initialize(cJuiceCom *communicator);

    virtual void ProcessMessage(const int message);

    virtual void Update();

    virtual void Disable();

    static void SetFrequency();

    static void SetHeartBeatRate(unsigned int heartBeatRate);

    static unsigned int GetHeartBeatRate();

    static unsigned int GetCurrentSystemTime();

    static unsigned int GetTimeElapsed(unsigned int &start_time);

    static unsigned int GetTick();

    virtual bool IsGamePaused();

    virtual int InAutomationMode();

    virtual int InScriptingMode();

    virtual int AutomationCrashReboot();

    virtual void SetAutomationCrashOption(int val);

    virtual int AutomationDisconnectReboot();

    virtual void SetAutomationDisconnectOption(int val);

    virtual void FilterCommands(int &cmd);

    virtual void SendFrameUpdate();

    virtual void ResetConsole();

    virtual int GetGameSessionID();

    virtual void BlockingWait(int dur);

    virtual bool IsRedirecting();

    /// Sets whether the console has been redirected to another server.
    // 0x8371C1D8
    virtual void setRedirecting(bool val)
    {
        mRedirected = val;
    }

    virtual void RegisterWithServer(int gameSessionID, cJuiceCom *juiceCom);

    virtual void RegisterWithServer(int gameSessionID, cJuiceCom *juiceCom, JuiceMsgWriter *writer);

    virtual void SetLanguage(JuiceLanguage lang);

private:
    void SendPauseAck(bool state);

    SystemManager();

    // 0x8371C238
    virtual ~SystemManager()
    {
    }
};

} // namespace Juice

#endif // SYSTEM_JUICESYSTEMMANAGER_H
