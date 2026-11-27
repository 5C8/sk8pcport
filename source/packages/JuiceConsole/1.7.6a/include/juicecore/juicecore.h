// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JuiceHook: the game's entry point into the Juice console, the link between a console and the
/// Juice server (QA logging, coverage, replay capture and playback, scripting, remote files,
/// thread and memory monitoring).

#ifndef JUICECORE_JUICECORE_H
#define JUICECORE_JUICECORE_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stdarg.h>

namespace Juice {

class cJuiceCom;
class JuiceMutex;
struct tJuiceRemoteFileInfo;

/**
  \brief The Juice hook: connects the console to the Juice server and passes the game's calls on
         to the Juice managers.

  There is one hook, reached through Instance(). The managers (Processor subclasses: system,
  monitoring, logging, coverage, replay, RPC, online, error, pad, thread, remote file, screenshot,
  FE, memory metrics, job monitor) each own a block of 100 message IDs, and mProcessors[id / 100]
  gets message id. A call that needs a manager does nothing (or returns 0) while that manager does
  not exist or, for most calls, while the hook is not connected.
*/
class JuiceHook
{
public:
    /// The hook: InternalInstanceFunc (the hook of this module) until PreInitialize switches it
    /// to ExternalInstanceFunc.
    static JuiceHook *(*Instance)();

    /// \return  Nonzero while the hook is connected to the server.
    const int IsConnected();

    void SetConnected(int connected);

    /// \return  The number of frames FrameUpdate has counted.
    // 0x8371B898
    const int GetFrame() const { return mFrame; }

    /// \return  The communicator (made by the first Connect).
    // 0x8371BB08
    cJuiceCom *GetJuiceCom() const { return mJuiceCom; }

    /// Disconnects, stops the update thread, disables every manager and forgets them.
    void DisableJuice();

    /// Disconnects the communicator; the hook is no longer connected.
    void DisconnectJuice();

    /// Runs the pad input the game sampled through the Juice pad (scripted and monkey input,
    /// replay) and back, by way of the extension.
    void UpdatePad(void *input);

    /// As UpdatePad(input), for pad padnum (an eJuicePadNum).
    void UpdatePad(void *input, int padnum);

    /// \return  The game session ID the server gave (0 while not connected).
    int JuiceSessionID();

    /// \return  Nonzero while JuicePause (or JuicePauseTeardownISP) holds the connection.
    int IsConnectionPaused();

    /// Does nothing on this platform.
    void ResetConsole();

    /// Notes that the console is being reset.
    void ActivateReset();

    /**
      \brief Connects to the server (the extension's server, then its backup server, each tried
             its number of initial connection attempts), registers with it, initializes every
             manager and waits (up to the extension's initialization time-out) until all of them
             have finished initializing.
    */
    void Connect();

    /// Flushes every manager, then sends what the communicator holds.
    void FlushAll();

    /// JuiceUpdate, then counts the frame.
    void FrameUpdate();

    /// Coverage: asset category/name was hit once. Coverage calls are not sent while a replay
    /// plays back.
    void AssetHit(const char *category, const char *name);

    /// Coverage: asset category/name was hit hits times.
    void AssetHit(const char *category, const char *name, int hits);

    /// Coverage: version version of asset category/name was hit hits times.
    void AssetHit(const char *category, const char *name, const char *version, int hits);

    /// Coverage: game statistic category/name has value val at level (a GameLevel).
    void LogStat(const int level, const char *category, const char *name, const int val);

    void LogStat(const int level, const char *category, const char *name, const char *val);

    void LogStat(const int level, const char *category, const char *name, const float val);

    /// Coverage: the cycle of level (a GameLevel) moves on.
    void AdvanceCycle(const int level);

    /// Coverage: the cycle of level (a GameLevel) starts over.
    void ResetCycle(const int level);

    /// Tells the system manager the game's language (a JuiceLanguage).
    void SetLanguage(int lang);

    /// Coverage: a game event with its outcome, stamped with the extension's game time.
    void GameEvent(const char *category, const char *event, const char *outcomeString, int intValue, float floatResult, const char *stringResult, const char *imageName, const char *coordinates);

    /// Coverage: a tracked game object.
    void GameTracker(const char *trackerObject, const char *additionalInfo, const char *imageName, const char *coordinates);

    /// Sends string to the server's log.
    void LogText(const char *string);

    /// Formats a log line (printf style) and sends it to the server's log.
    void LogPrintf(const char *format, ...);

    /// Formats a log line (at most 767 characters) and sends it to the server's log.
    void LogVarArgList(const char *format, va_list arglist);

    /// Installs the Juice unhandled-exception filter (once).
    void InitTrapHandler();

    /// Error manager: reports a failed assertion.
    void AssertLog(int lineNumber, const char *functionName, const char *fileName, const char *condition, const char *message);

    /// Error manager: reports an exception (the exception information the filter got).
    void ExceptionLog(void *exceptionInfo);

    /// Error manager: reports a crash of type errorType with count call stack entries.
    void ErrorLog(char *errorType, unsigned int count, unsigned int *stackValues);

    /// Error manager: reports function funcName at funcAddress.
    void VerifyFunction(int funcAddress, const char *funcName);

    /**
      \brief Replay: while capturing, records data on channel (a ReplayChannel); while playing
             back, replaces data with the recorded value. fileName/lineNumber say where the
             value comes from (for desync reports).
      \return  data.
    */
    int ReplayData(int &data, const int channel, const char *fileName, int lineNumber);

    unsigned int ReplayData(unsigned int &data, const int channel, const char *fileName, int lineNumber);

    short ReplayData(short &data, const int channel, const char *fileName, int lineNumber);

    unsigned short ReplayData(unsigned short &data, const int channel, const char *fileName, int lineNumber);

    char ReplayData(char &data, const int channel, const char *fileName, int lineNumber);

    unsigned char ReplayData(unsigned char &data, const int channel, const char *fileName, int lineNumber);

    float ReplayData(float &data, const int channel, const char *fileName, int lineNumber);

    double ReplayData(double &data, const int channel, const char *fileName, int lineNumber);

    /// Replay: resumes the playback SuspendReplay stopped.
    void ResumeReplay();

    /// Replay: suspends playback.
    void SuspendReplay();

    /// Replay: stops capturing (while recording is enabled).
    void SuspendCapture();

    /// Replay: starts capturing again (while recording is enabled).
    void ResumeCapture();

    const int Replay_IsReplaying();

    const int Replay_IsCapturing();

    /// \return  Nonzero when the next recorded entry is on channel_num.
    const int Replay_CheckNextEntry(const int channel_num);

    /// Replay: reads the next data_size_bytes recorded bytes of channel into data.
    void Replay_GetData(void *data, const int data_size_bytes, const int channel);

    /// Replay: \return the next recorded value (data_size bits) of channel_num.
    const unsigned int Replay_GetData(int data_size, const int channel_num);

    /// Replay: records data (data_size bits) on channel_num.
    void Replay_AddData(int data, int data_size, const int channel_num);

    /// Replay: records data_size_bytes bytes from data on channel_num.
    void Replay_AddData(const void *data, int data_size_bytes, const int channel_num);

    /// ReplayData for a string. \return string.
    char *Replay_AddOrGetData(char *string, const int channel_num, const char *fileName, int lineNumber);

    unsigned short *Replay_AddOrGetData(unsigned short *string, const int channel_num, const char *fileName, int lineNumber);

    /// ReplayData for length bytes at data. \return data.
    char *Replay_AddOrGetBytes(char *data, int length, const int channel_num, const char *fileName, int lineNumber);

    /// \return  How many low bytes (1 to 4) hold var.
    unsigned int CalculateUsedBytes(unsigned int var);

    /**
      \brief Replay: keeps file loading in step with the recording. While capturing, records
             whether the file had loaded; while playing back, returns what the recording says and,
             when the file had loaded then, waits for it to load now.
      \return  Whether the file counts as loaded.
    */
    const int LoadSync(int hasFileLoaded, void *fileHandle, const char *fileName, int lineNumber);

    /// JuiceResume after JuicePauseTeardownISP: brings the com layer back up first.
    void JuiceResumeBringUpISP();

    /// JuicePause that also tears down the com layer.
    void JuicePauseTeardownISP();

    /// Reconnects the connection JuicePause paused and registers with the server again.
    void JuiceResume();

    /// Tells the server the connection pauses (JUICE_CONN_PAUSE) and disconnects.
    void JuicePause();

    /**
      \brief Hands every received message to its manager and updates the managers. While the
             server holds the game paused it keeps reading (and checking threads for hangs).
    */
    void JuiceUpdate();

    void ThreadMonitor();

    void ThreadInfoUpdate();

    /// Thread manager: registers the calling thread.
    void ThreadRegister();

    /// Thread manager: releases the calling thread.
    void ThreadRelease();

    /// Thread manager: the calling thread passed checkpoint type.
    void ThreadCheckPoint(char *type);

    /// \return  The ID of the update thread (CreateUpdateThread).
    unsigned int SpawnUpdateThread();

    /// Thread manager: activity of game thread gameID (after any delay or monkey yield the server
    /// asked for).
    void GameActivityEvent(unsigned int gameID);

    void SetHangTimeout(unsigned int timeOut);

    void SetHangTimeout(unsigned int threadID, unsigned int timeOut);

    int ThreadGameRegister(unsigned int threadID);

    void SetThreadName(unsigned int dwThreadID, char *szThreadName);

    /// RPC manager: asynchronous script events.
    void RegisterAsyncEvent(char *eventName, char *eventScript);

    void UnregisterAsyncEvent(char *eventName);

    void TriggerAsyncEvent(char *eventName, char *eventParam);

    void SetScriptButtonDelta(int delta);

    void StopScriptButtonDelta();

    /// \return  Nonzero while the server runs the console in scripting mode.
    const int InScriptingMode();

    /// \return  Nonzero while the server runs the console in automation mode.
    const int InAutomationMode();

    /// Whether to reboot after a crash in automation mode.
    void AutomationCrashRebootOption(int option);

    /// Whether to reboot after a disconnection in automation mode.
    void AutomationDisconnectRebootOption(int option);

    /// Online play manager: an online session and the games played in it.
    void BeginOnlineSession(char *serverID, int port, char *serverIP, char *playerName, char *userServerData, char *userSessionData);

    void EndOnlineSession();

    void BeginOnlineGame(int onlineGameID, int onlineGameType);

    void EndOnlineGame();

    void SetOnlineGameStatus(char *gameStatus);

    /// Resets the console when automating with the crash reboot option on.
    void RebootWhenAutomating();

    /// Resets the console when automating with the disconnect reboot option on.
    void DisconnectRebootWhenAutomating();

    /// \return  The system time (0 without a system manager).
    unsigned int GetCurrentSystemTime();

    /// \return  The time since start_time, which moves on to now (0 without a system manager).
    unsigned int GetTimeElapsed(unsigned int &start_time);

    /// Remote files (files on the server's machine): opens name (mode a JuiceFileMode, type a
    /// JuiceFileType). \return the file's handle (0 while not connected).
    int RemoteFileOpen(char *name, int mode, int type);

    void RemoteFileWrite(int handle, int length, char *data);

    void RemoteFileFlush(int handle);

    void RemoteFileFlushAll();

    /// Reads length bytes from offset into data. \return A JuiceFileStatus (UNKNOWN while not
    /// connected).
    int RemoteFileRead(int handle, int length, char *data, int offset);

    /// \return  Nonzero when the first connection to the server succeeded.
    int InitialConnectionSucceded();

    void RemoteFileClose(int handle);

    /// \return  The state of file handle (UNKNOWN, UNKNOWN_MODE, INVALID while not connected).
    tJuiceRemoteFileInfo RemoteFileUpdate(int result, int handle);

    void TakeScreenshot(char *fileName);

    void FinishScreenshot();

    /// \return  The number of frames FrameUpdate has counted.
    int GetFrameNumber();

    /// FE manager: the value of an attribute of the current front-end screen.
    void FeSetAttributeValue(char *attribute, char *value);

    /// Sends value as decimal text.
    void FeSetAttributeValue(char *attribute, int value);

    /// Sends value as "true" or "false".
    void FeSetAttributeValue(char *attribute, bool value);

    /// FE manager: the current front-end screen.
    void FeSetContext(char *category, char *name);

    /// Starts the memory metrics manager on buffer buff of size bytes.
    void InitMemoryMonitor(char *buff, unsigned int size, unsigned int maxSendSize, unsigned int callstackDepth, const char *moduleName, unsigned int preferredLoadAddress);

    void ChangeMemoryMonitorBuffer(char *buff, unsigned int size, unsigned int maxSendSize);

    /// Memory metrics: memory spaces, their heaps and the allocations in them.
    void DefineRamSpace(const char *memSpaceName, unsigned int address, unsigned int size);

    void DefineHeap(const char *memSpaceName, const char *heapName, unsigned int address);

    void RemoveHeap(const char *memSpaceName, unsigned int address);

    void ClearHeap(const char *memSpaceName, unsigned int address);

    void Alloc(const char *memSpaceName, const char *userTag, unsigned int address, unsigned int requestedSize, unsigned int allocatedSize, unsigned int alingmnet);

    void AllocInfo(const char *memSpaceName, unsigned int address, const char *info);

    void Free(const char *memSpaceName, unsigned int address);

    void SetLabel(const char *label);

    /// Sets the level of channel in group. \return 0 when either is out of range, else 1.
    int SetChannel(const int group, const int channel, const int level);

    /// \return  The level of channel in group, -1 when either is out of range.
    int CheckChannel(const int group, const int channel);

    /// The hook of this module. The first call also creates the error, logging, system, remote
    /// file and screenshot managers, then the others: the extension's choice when there is an
    /// extension, the standard set otherwise.
    static JuiceHook *InternalInstanceFunc();

    /// The hook PreInitialize was given.
    static JuiceHook *ExternalInstanceFunc();

    /// Uses another module's hook, extension and network objects from now on.
    static void PreInitialize(void *hook, void *extension, void *network);

    static const int kTotalProcessors = 15;     ///< Number of managers (mProcessors).
    static int mJuiceChannels[16][32];          ///< Channel levels: [group][channel], 1 at start.

    /// Not supported on this platform: prints a message.
    void JobManager();

    /// Not supported on this platform: prints a message. \return 0.
    unsigned int JobSubmit(unsigned int jobAddr, const char *jobName, unsigned int jobType, unsigned int jobPriority, unsigned int jobDependencies, unsigned int jobDependents);

    /// Runs the extension's screenshot worker.
    void TakeScreenshotWorker();

    /// Turns DebugSystem printing on or off.
    static void SetEnableDebugPrint(bool enablePrint);

private:
    // 0x8371BFF0
    virtual ~JuiceHook() { }

    JuiceHook();

    JuiceHook(const JuiceHook &);       // not copyable (never defined)

    JuiceHook *operator=(JuiceHook);    // not assignable (never defined)

    /// \return  Nonzero when every manager has finished initializing.
    int AllInitialized();

    /// Sets every channel level to 1.
    void InitializeChannels();

    /**
      \brief Creates the update thread (JuiceUpdateThreadFunc) once, with the extension's
             priority and hardware thread.
      \return  Its thread ID; 0 when it exists already or could not be created.
    */
    unsigned int CreateUpdateThread();

    int mEnabled;                       ///< Juice is on (cleared by a failed Connect, JuicePause, DisableJuice).
    int mFrame;                         ///< Frames counted by FrameUpdate.
    int mInitialConnectionSucceeded;
    int mPaused;                        ///< The connection is paused (JuicePause).
    int mTrapInit;                      ///< The exception filter is installed.
    int mHookConnected;                 ///< Connected and initialized: the calls pass through.
    bool mConsoleIsResetting;           ///< Set by ActivateReset.
    bool mHasCreatedUpdateThread;
    cJuiceCom *mJuiceCom;               ///< The communicator (Connect's).
    void *mProcessors[kTotalProcessors];    ///< The managers, by message ID / 100.
    JuiceMutex *mpMutex;                ///< Held by JuiceUpdate.
};

/// The update thread: FrameUpdate and hang checks every Juice cycle until Juice is disabled.
unsigned long __stdcall JuiceUpdateThreadFunc(void *lpParam);

} // namespace Juice

#endif // JUICECORE_JUICECORE_H
