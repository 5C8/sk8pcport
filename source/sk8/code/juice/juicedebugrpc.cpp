// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The "Debug" Juice script commands: crash, exception, assert and hang tests, test calls of the Juice
/// hook (async events, stats, game events, online sessions) and of the JuiceD hook manager calls, and
/// the remote file interface.

#include "juicedebugrpc.h"

#include "inireader.h"
#include "juicehookmanager.h"
#include "error/juiceerrormanager.h"
#include "juicecore/juicecore.h"
#include "scaffold/util/singletonholder.h"
#include "threading/juicethreadmanager.h"
// Juice::DebugSystem (WinPrint, Break); this JuiceConsole keeps the header with its sources.
#include "juicecore/juicedebugsystem.h"

#include <string.h>
#include <xtl.h>

typedef SingletonHolder<Juice::HookManager::JuiceHookManager, DynamicMemorySingletonTypeTraits<Juice::HookManager::JuiceHookManager> > JuiceHookManagerSingleton;

namespace Juice {
namespace Scripting {

/// Registers each command under its name, with the help text the server shows for it.
// 0x82AA5488
void Debug::AutoRegister()
{
    Register(this, &Debug::Hang, "Hang", "void; 0");
    Register(this, &Debug::InstantCrash, "InstantCrash", "void; 0");
    Register(this, &Debug::OutOfMemory, "OutOfMemory", "void; 0");
    Register(this, &Debug::LeakMemory, "LeakMemory", "void; 0");
    Register(this, &Debug::StackOverFlow, "StackOverFlow", "void; 0");
    Register(this, &Debug::ExceptionAccessViolationRead, "ExceptionAccessViolationRead", "void; 0");
    Register(this, &Debug::ExceptionAccessViolationWrite, "ExceptionAccessViolationWrite", "void; 0");
    Register(this, &Debug::ExceptionBreakpoint, "ExceptionBreakpoint", "void; 0");
    Register(this, &Debug::ExceptionDataTypeMisalignmentRead, "ExceptionDataTypeMisalignmentRead", "void; 0");
    Register(this, &Debug::ExceptionDataTypeMisalignmentWrite, "ExceptionDataTypeMisalignmentWrite", "void; 0");
    Register(this, &Debug::ExceptionArrayBoundsExceeded, "ExceptionArrayBoundsExceeded", "void; 0");
    Register(this, &Debug::ExceptionIntOverflow, "ExceptionIntOverflow", "void; 0");
    Register(this, &Debug::ExceptionIntDivideByZero, "ExceptionIntDivideByZero", "void; 0");
    Register(this, &Debug::ExceptionFltDenormalOperand, "ExceptionFltDenormalOperand", "void; 0");
    Register(this, &Debug::ExceptionFltDivideByZero, "ExceptionFltDivideByZero", "void; 0");
    Register(this, &Debug::ExceptionFltOverflow, "ExceptionFltOverflow", "void; 0");
    Register(this, &Debug::InstantAssert, "InstantAssert", "void; 0");
    Register(this, &Debug::InstantJuiceError, "InstantJuiceError", "void; 0");
    Register(this, &Debug::TestRegisterAsyncEvent, "TestRegisterAsyncEvent", "string eventName, string handlerScript; boolStatus");
    Register(this, &Debug::TestUnregisterAsyncEvent, "TestUnregisterAsyncEvent", "string eventName; boolStatus");
    Register(this, &Debug::TestTriggerAsyncEvent, "TestTriggerAsyncEvent", "string eventName, string parameter; boolStatus (parameter can be empty string");
    Register(this, &Debug::TestTtyLogNullstring, "TestTtyLogNullstring", "void; 0");
    Register(this, &Debug::TestSendInt, "TestSendInt", "int intValue; IntValue (Test sending integer values)");
    Register(this, &Debug::TestSendFloat, "TestSendFloat", "float floatValue; FloatValue (Test sending float values)");
    Register(this, &Debug::TestSendString, "TestSendString", "string stringValue; StringValue (Test sending string values)");
    Register(this, &Debug::TestEvent, "TestEvent", "string eventCategory, string event, string outcomeString, int intValue, float floatResult, string stringResult, string imageName, string coordinates; boolStatus");
    Register(this, &Debug::TestLogStat, "TestLogStat", "string name, int value; boolStatus");
    Register(this, &Debug::TestLogGameStat, "TestLogGameStat", "int statLevel, string category, string name, int value; boolStatus");
    Register(this, &Debug::TestLogGlobalStat, "TestLogGlobalStat", "int statLevel, string category, string name, int value; boolStatus");
    Register(this, &Debug::TestAdvanceGameCycle, "TestAdvanceGameCycle", "int statLevel; boolStatus");
    Register(this, &Debug::TestAdvanceGlobalCycle, "TestAdvanceGlobalCycle", "int statLevel; boolStatus");
    Register(this, &Debug::TestResetStatCycle, "TestResetStatCycle", "int statLevel; boolStatus");
    Register(this, &Debug::TestAdvanceStatLevel, "TestAdvanceStatLevel", "void; 0");
    Register(this, &Debug::HugeAssertMessage, "HugeAssertMessage", "void; 0");
    Register(this, &Debug::LargeAssertMessage, "LargeAssertMessage", "void; 0");
    Register(this, &Debug::Create360Thread, "Create360Thread", "int priority, int cpu, int sleepTime; boolStatus");
    Register(this, &Debug::TestBeginOnlineSession, "TestBeginOnlineSession", "string serverName, int serverPort, string serverIP, string persona, string userServerData, string userSessionData; boolStatus");
    Register(this, &Debug::TestEndOnlineSession, "TestEndOnlineSession", "void; 0");
    Register(this, &Debug::TestBeginOnlineGame, "TestBeginOnlineGame", "int onlineGameID, int gameType; boolStatus (gameType range from 0-2)");
    Register(this, &Debug::TestEndOnlineGame, "TestEndOnlineGame", "void; 0");
    Register(this, &Debug::TestSetOnlineGameStatus, "TestSetOnlineGameStatus", "string status; boolStatus");
    Register(this, &Debug::FlushData, "FlushData", "void; 0");
    Register(this, &Debug::TestJuiceDPrintf, "TestJuiceDPrintf", "int channel, int level, string message; boolStatus");
    Register(this, &Debug::TestJuiceDLogText, "TestJuiceDLogText", "int channel, int level, string message; boolStatus");
    Register(this, &Debug::TestJuiceDLogGameStat, "TestJuiceDLogGameStat", "int channel, int level, int statLevel string category, string name, int value; boolStatus");
    Register(this, &Debug::TestJuiceDLogGlobalStat, "TestJuiceDLogGlobalStat", "int channel, int level, int statLevel, string category, string name, int value; boolStatus");
    Register(this, &Debug::TestJuiceDAssetCoverage, "TestJuiceDAssetCoverage", "int channel, int level, string category, string name; boolStatus");
    Register(this, &Debug::TestJuiceDAssetCoverateSet, "TestJuiceDAssetCoverateSet", "int channel, int level, string category, string name, int hits; boolStatus");
    Register(this, &Debug::TestJuiceDAssetDefine, "TestJuiceDAssetDefine", "int channel, int level, string category, string name; boolStatus");
    Register(this, &Debug::TestJuiceDEvent, "TestJuiceDEvent", "int channel, int level, string category, string event, string outcomeString, int intValue, float floatResult, string stringResult, string imageName, string coordincates; boolStatus");
    Register(this, &Debug::TestJuiceDTracker, "TestJuiceDTracker", "int channel, int level, string trackedObject, string addtionalInfo, string imageName, string coordinates; boolStatus");
    Register(this, &Debug::TestJuiceDLogAssert, "TestJuiceDLogAssert", "int channel, int level, int lineNumber, string funcName, string fileName, string condition, string message; boolStatus");
    Register(this, &Debug::FileOpen, "FileOpen", "string fileName, int fileMode, int fileType; FileHandle (Mode: 0=Read, 1=Write, 2=Overwrite, 3=Unknown; Type: 0=Data, 1=Text, 2=Invalid)");
    Register(this, &Debug::FileClose, "FileClose", "int fileHandle; boolStatus");
    Register(this, &Debug::FileWrite, "FileWrite", "int fileHandle, string data; boolStatus");
    Register(this, &Debug::FileRead, "FileRead", "int fileHandle, int lenght, int offset; boolStatus");
    Register(this, &Debug::FileFlush, "FileFlush", "int fileHandle; boolStatus");
    Register(this, &Debug::FileFlushAll, "FileFlushAll", "void; 0");
    Register(this, &Debug::GetFileStatus, "GetFileStatus", "int fileHandle; FileStatus (0=Opened, -1=EOF, -2=InvalidHandle, -3=InvalidArgs, -4=Unknown)");
    Register(this, &Debug::GetFileSize, "GetFileSize", "int fileHandle; FileSize");
    Register(this, &Debug::GetFileMode, "GetFileMode", "int fileHandle; FileMode (0=Read, 1=Write, 2=Overwrite, 3=Unknown)");
    Register(this, &Debug::GetFileType, "GetFileType", "int fileHandle; FileType (0=Data, 1=Text, 2=Invalid)");
}

/// Registers the commands with the Juice server.
// 0x82AA60F0
Debug::Debug()
{
    AutoRegister();
}

/**
  \brief Opens a file on the Juice server's machine.
  \param args  The file name, the mode (0 read, 1 write, 2 overwrite) and the type (0 data, 1 text).
  \return      The file handle, or 0 when an argument is missing.
*/
// 0x82A911F8
const int Debug::FileOpen(VarArgs &args)
{
    char fileName[1024];
    int fileMode;
    int fileType;
    if (!args.GetString(fileName, sizeof(fileName)) || !args.GetInt(fileMode) || !args.GetInt(fileType))
        return 0;

    return JuiceHook::Instance()->RemoteFileOpen(fileName, fileMode, fileType);
}

/**
  \brief Closes a remote file.
  \param args  The file handle.
  \return      1, or 0 when the argument is missing.
*/
// 0x82A912B0
const int Debug::FileClose(VarArgs &args)
{
    int handle;
    if (args.GetInt(handle))
    {
        JuiceHook::Instance()->RemoteFileClose(handle);
        return 1;
    }
    return 0;
}

/**
  \brief Writes a string to a remote file.
  \param args  The file handle and the string (up to 2047 characters).
  \return      The length written, or 0 when an argument is missing.
*/
// 0x82A91340
const int Debug::FileWrite(VarArgs &args)
{
    int handle;
    char data[2048];
    if (!args.GetInt(handle) || !args.GetString(data, sizeof(data)))
        return 0;

    const int length = strlen(data);
    JuiceHook::Instance()->RemoteFileWrite(handle, length, data);
    return length;
}

/**
  \brief Reads from a remote file and prints what was read.
  \param args  The file handle, the length and the offset.
  \return      The length asked for (0 when an argument is missing before it).
*/
// 0x82A91408
const int Debug::FileRead(VarArgs &args)
{
    int handle;
    int length = 0;
    int offset;
    char data[2048];
    memset(data, 0, sizeof(data));

    if (args.GetInt(handle) && args.GetInt(length) && args.GetInt(offset))
    {
        JuiceHook::Instance()->RemoteFileRead(handle, length, data, offset);
        DebugSystem::WinPrint("JUICE FILE READ: \n%s\n", data);
    }

    return length;
}

/**
  \brief Flushes a remote file.
  \param args  The file handle.
  \return      1, or 0 when the argument is missing.
*/
// 0x82A914F0
const int Debug::FileFlush(VarArgs &args)
{
    int handle;
    if (args.GetInt(handle))
    {
        JuiceHook::Instance()->RemoteFileFlush(handle);
        return 1;
    }
    return 0;
}

// 0x82A91580
const int Debug::FileFlushAll(VarArgs &formal)
{
    JuiceHook::Instance()->RemoteFileFlushAll();
    return 1;
}

/**
  \brief The status of a remote file.
  \param args  The file handle.
  \return      Its JuiceFileStatus, or 0 when the argument is missing.
*/
// 0x82A915C8
const int Debug::GetFileStatus(VarArgs &args)
{
    int handle;
    if (args.GetInt(handle))
        return JuiceHook::Instance()->RemoteFileUpdate(handle, 0).mRemoteFileStatus;
    return 0;
}

/**
  \brief The size of a remote file.
  \param args  The file handle.
  \return      Its size, or 0 when the argument is missing.
*/
// 0x82A91668
const int Debug::GetFileSize(VarArgs &args)
{
    int handle;
    if (args.GetInt(handle))
        return JuiceHook::Instance()->RemoteFileUpdate(handle, 0).mRemoteFileSize;
    return 0;
}

/**
  \brief The mode of a remote file.
  \param args  The file handle.
  \return      Its JuiceFileMode, or 0 when the argument is missing.
*/
// 0x82A91708
const int Debug::GetFileMode(VarArgs &args)
{
    int handle;
    if (args.GetInt(handle))
        return JuiceHook::Instance()->RemoteFileUpdate(handle, 0).mRemoteFileMode;
    return 0;
}

/**
  \brief The type of a remote file.
  \param args  The file handle.
  \return      Its JuiceFileType, or 0 when the argument is missing.
*/
// 0x82A917A8
const int Debug::GetFileType(VarArgs &args)
{
    int handle;
    if (args.GetInt(handle))
        return JuiceHook::Instance()->RemoteFileUpdate(handle, 0).mRemoteFileType;
    return 0;
}

/**
  \brief Starts an online session on the Juice hook.
  \param args  The server name and port, the server IP, the player name, and the user server and
               session data.
  \return      1, or 0 when an argument is missing.
*/
// 0x82A91848
const int Debug::TestBeginOnlineSession(VarArgs &args)
{
    char server[256];
    int port = 0;
    char serverIP[256];
    char playerName[256];
    char userServerData[256];
    char userSessionData[256];
    if (!args.GetString(server, sizeof(server)) || !args.GetInt(port) || !args.GetString(serverIP, sizeof(serverIP))
        || !args.GetString(playerName, sizeof(playerName)) || !args.GetString(userServerData, sizeof(userServerData))
        || !args.GetString(userSessionData, sizeof(userSessionData)))
    {
        return 0;
    }

    JuiceHook::Instance()->BeginOnlineSession(server, port, serverIP, playerName, userServerData, userSessionData);
    return 1;
}

// 0x82A91988
const int Debug::TestEndOnlineSession(VarArgs &formal)
{
    JuiceHook::Instance()->EndOnlineSession();
    return 1;
}

/**
  \brief Starts an online game on the Juice hook.
  \param args  The game id and the game type (0 to 2; anything else is taken as 0).
  \return      1, or 0 when an argument is missing.
*/
// 0x82A919D0
const int Debug::TestBeginOnlineGame(VarArgs &args)
{
    int gameID = 0;
    int gameType;
    if (!args.GetInt(gameID) || !args.GetInt(gameType))
        return 0;

    if (gameType < 0 || gameType > 2)
        gameType = 0;

    JuiceHook::Instance()->BeginOnlineGame(gameID, gameType);
    return 1;
}

// 0x82A91AA8
const int Debug::TestEndOnlineGame(VarArgs &formal)
{
    JuiceHook::Instance()->EndOnlineGame();
    return 1;
}

/**
  \brief Sets the status of the online game.
  \param args  The status.
  \return      1, or 0 when the argument is missing.
*/
// 0x82A91AF0
const int Debug::TestSetOnlineGameStatus(VarArgs &args)
{
    char status[256];
    if (args.GetString(status, sizeof(status)))
    {
        JuiceHook::Instance()->SetOnlineGameStatus(status);
        return 1;
    }
    return 0;
}

// 0x82A91B88
const char *Debug::GetNamespaceName() const
{
    return "Debug";
}

/// Crashes by writing through a null pointer.
// 0x82A91B98
const int Debug::InstantCrash(VarArgs &formal)
{
    volatile int *nullPointer = NULL;
    *nullPointer = 0;
    return *nullPointer;
}

/// Logs an assert whose function, file, condition and message are each a 255 character string.
// 0x82A91BB0
const int Debug::LargeAssertMessage(VarArgs &formal)
{
    char rediculesString[256];
    memset(rediculesString, 'a', sizeof(rediculesString));
    rediculesString[sizeof(rediculesString) - 1] = '\0';

    JuiceHook::Instance()->AssertLog(0, rediculesString, rediculesString, rediculesString, rediculesString);
    return 0;
}

/**
  \brief The thread Create360Thread starts: names itself, then runs forever.
  \param lpParam  The time to sleep per pass in milliseconds; when it is negative the thread spins.
  \return         Never returns.
*/
// 0x82A91C38
unsigned long __stdcall Debug::JuiceDebugThreadFunc(void *lpParam)
{
    DebugSystem::WinPrint("Starting Juice Debug Thread\n");
    JuiceHook::Instance()->SetThreadName(GetCurrentThreadId(), "JuiceDebugThread");

    const int sleepTime = (int)(intptr_t)lpParam;
    for (;;)
    {
        if (sleepTime >= 0)
            Sleep(sleepTime);
    }
}

/**
  \brief Starts a test thread (JuiceDebugThreadFunc).
  \param args  The thread priority, the hardware thread to run it on and its sleep time per pass.
  \return      The thread id, or 0 when the thread could not be created.
*/
// 0x82A91CA8
const int Debug::Create360Thread(VarArgs &args)
{
    int result = 0;
    int priority;
    int cpu;
    int sleepTime;
    args.GetInt(priority);
    args.GetInt(cpu);
    args.GetInt(sleepTime);

    unsigned long dwThreadId;
    HANDLE thread = CreateThread(NULL, 1, JuiceDebugThreadFunc, (void *)(intptr_t)sleepTime, CREATE_SUSPENDED, &dwThreadId);
    if (thread == NULL)
    {
        DebugSystem::WinPrint("JuiceDebug: Create Thread failed.\r\n");
    }
    else
    {
        DebugSystem::WinPrint("JuiceDebug: Create Thread succeeded.\r\n");
        SetThreadPriority(thread, priority);
        XSetThreadProcessor(thread, cpu);
        ResumeThread(thread);
        CloseHandle(thread);
        result = dwThreadId;
    }

    return result;
}

/// Logs an assert whose function, file, condition and message are each a 4095 character string.
// 0x82A91DB0
const int Debug::HugeAssertMessage(VarArgs &formal)
{
    char rediculesString[4096];
    memset(rediculesString, 'a', sizeof(rediculesString));
    rediculesString[sizeof(rediculesString) - 1] = '\0';

    JuiceHook::Instance()->AssertLog(0, rediculesString, rediculesString, rediculesString, rediculesString);
    return 0;
}

/// Allocates until memory runs out (2 KB blocks, then single bytes), then reads through the null
/// pointer of the failed allocation.
// 0x82A91E38
const int Debug::OutOfMemory(VarArgs &formal)
{
    char *memory;
    while ((memory = new char[2048]) != NULL)
    {
    }
    while ((memory = new char[1]) != NULL)
    {
    }

    return *memory;
}

/// Recurses until the stack overflows.
// 0x82A91E90
const int Debug::StackOverFlow(VarArgs &args)
{
    StackOverFlow(args);
    return 1;
}

/**
  \brief Allocates memory that is never freed.
  \param args  The number of bytes.
  \return      The first (uninitialized) byte.
*/
// 0x82A91EC0
const int Debug::LeakMemory(VarArgs &args)
{
    int amount = 0;
    args.GetInt(amount);

    char *leak = new char[amount];
    return *leak;
}

// 0x82A91F10
const int Debug::ExceptionAccessViolationRead(VarArgs &formal)
{
    int *nullPointer = NULL;
    return *nullPointer;
}

// 0x82A91F20
const int Debug::ExceptionAccessViolationWrite(VarArgs &formal)
{
    volatile int *nullPointer = NULL;
    *nullPointer = 32;
    return *nullPointer;
}

// 0x82A91F40
const int Debug::ExceptionBreakpoint(VarArgs &formal)
{
    DebugSystem::Break();
    return 0;
}

/// Reads an int from an odd address.
// 0x82A91F70
const int Debug::ExceptionDataTypeMisalignmentRead(VarArgs &formal)
{
    char alingedData[4096];
    memset(alingedData, 1, sizeof(alingedData));
    return *(int *)(alingedData + 1);
}

/// Writes ints to odd addresses.
// 0x82A91FB8
const int Debug::ExceptionDataTypeMisalignmentWrite(VarArgs &formal)
{
    char alingedData[4096];
    memset(alingedData, 1, sizeof(alingedData));

    int *misaligned = (int *)(alingedData + 1);
    for (int i = 0; i < 1023; ++i)
        misaligned[i] = i;

    return *misaligned;
}

/**
  \brief Reads past the end of an array.
  \param args  Their count picks the index the compiler cannot know: 63 for 1000 arguments, else 64.
  \return      The byte read.
*/
// 0x82A92028
const int Debug::ExceptionArrayBoundsExceeded(VarArgs &args)
{
    char data[32];
    memset(data, 1, sizeof(data));

    int index = 64;
    if (args.GetNumberOfRemainingArgs() == 1000)
        index = 63;

    return data[index];
}

/// Squares an int 2000 times.
// 0x82A920B0
const int Debug::ExceptionIntOverflow(VarArgs &formal)
{
    int value = 9999999;
    for (int i = 0; i < 2000; ++i)
        value *= value;

    DebugSystem::WinPrint("Large Int %d", value);
    return value;
}

/**
  \brief Divides an int by zero.
  \param arg  With any argument the divisor is 1 instead.
  \return     5 when there was an argument.
*/
// 0x82A9AE98
const int Debug::ExceptionIntDivideByZero(VarArgs &arg)
{
    int bottom = 1;
    if (arg.GetNumberOfRemainingArgs() == 0)
        bottom = 0;

    return divide(5, bottom);
}

/// Multiplies a float down into the denormal range.
// 0x82A92120
const float Debug::ExceptionFltDenormalOperand(VarArgs &formal)
{
    float value = 0.00000001f;
    for (int i = 0; i < 2000; ++i)
        value *= 0.0000001f;

    DebugSystem::WinPrint("Small Float %f", value);
    return value;
}

/**
  \brief Divides a float by zero.
  \param arg  With any argument the divisor is 1 instead.
  \return     5 when there was an argument.
*/
// 0x82A9AF20
const float Debug::ExceptionFltDivideByZero(VarArgs &arg)
{
    float bottom = 1.0f;
    if (arg.GetNumberOfRemainingArgs() == 0)
        bottom = 0.0f;

    return divide(5.0f, bottom);
}

// 0x82A921D0
const float Debug::divide(float top, float bottom)
{
    return top / bottom;
}

// 0x82A921E0
const int Debug::divide(int top, int bottom)
{
    return top / bottom;
}

/// Squares a float 2000 times.
// 0x82A92208
const float Debug::ExceptionFltOverflow(VarArgs &formal)
{
    float value = 9999999.0f;
    for (int i = 0; i < 2000; ++i)
        value *= value;

    DebugSystem::WinPrint("Large Float %f", value);
    return value;
}

// 0x82A922A8
const int Debug::Hang(VarArgs &formal)
{
    ThreadManager::Instance()->InflictHang();
    return 0;
}

// 0x82A922F8
const int Debug::InstantJuiceError(VarArgs &formal)
{
    ErrorManager::InstanceFunction()->LogJuiceSystemError("Intentional Juice system error triggered by a test RPC");
    return 0;
}

// 0x82A92348
const int Debug::InstantAssert(VarArgs &formal)
{
    JuiceHook::Instance()->AssertLog(1, "InstantAssert", "JuiceDefaultScripting.cpp", "false", "triggered by rpc");
    return 0;
}

/**
  \brief Registers a script to run on an async event.
  \param args  The event name and the script.
  \return      1, or 0 when an argument is missing.
*/
// 0x82A923B8
const int Debug::TestRegisterAsyncEvent(VarArgs &args)
{
    char eventName[256];
    char eventScript[256];
    if (!args.GetString(eventName, sizeof(eventName)) || !args.GetString(eventScript, sizeof(eventScript)))
        return 0;

    RegisterAsyncEvent(eventName, eventScript);
    return 1;
}

/**
  \brief Unregisters an async event.
  \param args  The event name.
  \return      1, or 0 when the argument is missing.
*/
// 0x82A92458
const int Debug::TestUnregisterAsyncEvent(VarArgs &args)
{
    char eventName[256];
    if (args.GetString(eventName, sizeof(eventName)))
    {
        UnregisterAsyncEvent(eventName);
        return 1;
    }
    return 0;
}

/**
  \brief Sends an async event.
  \param args  The event name and its parameter (may be empty).
  \return      1, or 0 when an argument is missing.
*/
// 0x82A924C8
const int Debug::TestTriggerAsyncEvent(VarArgs &args)
{
    char eventName[256];
    char eventParam[256];
    if (!args.GetString(eventName, sizeof(eventName)) || !args.GetString(eventParam, sizeof(eventParam)))
        return 0;

    SendAsyncEvent(eventName, eventParam);
    return 1;
}

// 0x82A92568
const int Debug::TestTtyLogNullstring(VarArgs &formal)
{
    JuiceHook::Instance()->LogText(NULL);
    return 1;
}

/**
  \brief Echoes an int back to the server.
  \param args  The value.
  \return      The value, or 0 when the argument is missing.
*/
// 0x82A925B0
const int Debug::TestSendInt(VarArgs &args)
{
    int intValue;
    if (args.GetInt(intValue))
        return intValue;
    return 0;
}

/**
  \brief Echoes a float back to the server.
  \param args  The value.
  \return      The value, or 0 when the argument is missing.
*/
// 0x82A925F8
const float Debug::TestSendFloat(VarArgs &args)
{
    float floatValue;
    if (args.GetFloat(floatValue))
        return floatValue;
    return 0.0f;
}

/**
  \brief Echoes a string back to the server.
  \param args  The string.
  \return      The string (kept until the next call), or "failed" when the argument is missing.
*/
// 0x82A92658
const char *Debug::TestSendString(VarArgs &args)
{
    static char stringValue[256];
    if (args.GetString(stringValue, sizeof(stringValue)))
        return stringValue;
    return "failed";
}

/**
  \brief Sends a game event through the Juice hook.
  \param args  The category, event, outcome string, int value, float result, string result, image
               name and coordinates.
  \return      1, or 0 when an argument is missing.
*/
// 0x82A926D8
const int Debug::TestEvent(VarArgs &args)
{
    char category[256];
    char event[256];
    char outcomeString[256];
    int intValue;
    float floatResult;
    char stringResult[256];
    char imageName[256];
    char coordinates[256];
    if (!args.GetString(category, sizeof(category)) || !args.GetString(event, sizeof(event))
        || !args.GetString(outcomeString, sizeof(outcomeString)) || !args.GetInt(intValue) || !args.GetFloat(floatResult)
        || !args.GetString(stringResult, sizeof(stringResult)) || !args.GetString(imageName, sizeof(imageName))
        || !args.GetString(coordinates, sizeof(coordinates)))
    {
        return 0;
    }

    JuiceHook::Instance()->GameEvent(category, event, outcomeString, intValue, floatResult, stringResult, imageName, coordinates);
    return 1;
}

/**
  \brief Logs a stat of the "Unknown" category at level 4.
  \param args  The stat name and value.
  \return      1, or 0 when an argument is missing.
*/
// 0x82A92868
const int Debug::TestLogStat(VarArgs &args)
{
    char name[256];
    int value;
    if (!args.GetString(name, sizeof(name)) || !args.GetInt(value))
        return 0;

    JuiceHook::Instance()->LogStat(LEVEL4, "Unknown", name, value);
    return 1;
}

/**
  \brief Logs a game stat.
  \param args  The level (1 to 9), the category, the name and the value.
  \return      1 (an invalid level is logged as an assert), or 0 when an argument is missing.
*/
// 0x82A92918
const int Debug::TestLogGameStat(VarArgs &args)
#line 668
{
    int level;
    char category[256];
    char name[256];
    int value;
    if (!args.GetInt(level) || !args.GetString(category, sizeof(category)) || !args.GetString(name, sizeof(name)) || !args.GetInt(value))
        return 0;

    switch (level)
    {
    case LEVEL1:
        JuiceHook::Instance()->LogStat(LEVEL1, category, name, value);
        break;
    case LEVEL2:
        JuiceHook::Instance()->LogStat(LEVEL2, category, name, value);
        break;
    case LEVEL3:
        JuiceHook::Instance()->LogStat(LEVEL3, category, name, value);
        break;
    case LEVEL4:
        JuiceHook::Instance()->LogStat(LEVEL4, category, name, value);
        break;
    case LEVEL5:
        JuiceHook::Instance()->LogStat(LEVEL5, category, name, value);
        break;
    case LEVEL6:
        JuiceHook::Instance()->LogStat(LEVEL6, category, name, value);
        break;
    case LEVEL7:
        JuiceHook::Instance()->LogStat(LEVEL7, category, name, value);
        break;
    case LEVEL8:
        JuiceHook::Instance()->LogStat(LEVEL8, category, name, value);
        break;
    case LEVEL9:
        JuiceHook::Instance()->LogStat(LEVEL9, category, name, value);
        break;
    default:
        JuiceHook::Instance()->AssertLog(__LINE__, "TestLogGameStat", __FILE__, "Invalid Level", "Error");
        break;
    }
    return 1;
}

/**
  \brief Logs a global stat (the same call as a game stat).
  \param args  The level (1 to 9), the category, the name and the value.
  \return      1 (an invalid level is logged as an assert), or 0 when an argument is missing.
*/
// 0x82A92D08
const int Debug::TestLogGlobalStat(VarArgs &args)
#line 716
{
    int level;
    char category[256];
    char name[256];
    int value;
    if (!args.GetInt(level) || !args.GetString(category, sizeof(category)) || !args.GetString(name, sizeof(name)) || !args.GetInt(value))
        return 0;

    switch (level)
    {
    case LEVEL1:
        JuiceHook::Instance()->LogStat(LEVEL1, category, name, value);
        break;
    case LEVEL2:
        JuiceHook::Instance()->LogStat(LEVEL2, category, name, value);
        break;
    case LEVEL3:
        JuiceHook::Instance()->LogStat(LEVEL3, category, name, value);
        break;
    case LEVEL4:
        JuiceHook::Instance()->LogStat(LEVEL4, category, name, value);
        break;
    case LEVEL5:
        JuiceHook::Instance()->LogStat(LEVEL5, category, name, value);
        break;
    case LEVEL6:
        JuiceHook::Instance()->LogStat(LEVEL6, category, name, value);
        break;
    case LEVEL7:
        JuiceHook::Instance()->LogStat(LEVEL7, category, name, value);
        break;
    case LEVEL8:
        JuiceHook::Instance()->LogStat(LEVEL8, category, name, value);
        break;
    case LEVEL9:
        JuiceHook::Instance()->LogStat(LEVEL9, category, name, value);
        break;
    default:
        JuiceHook::Instance()->AssertLog(__LINE__, "TestLogGlobalStat", __FILE__, "Invalid Level", "Error");
        break;
    }
    return 1;
}

/**
  \brief Moves the stat cycle of a level on.
  \param args  The level (1 to 9).
  \return      1 (an invalid level is logged as an assert), or 0 when the argument is missing.
*/
// 0x82A930F8
const int Debug::TestAdvanceGameCycle(VarArgs &args)
#line 764
{
    int level;
    if (args.GetInt(level))
    {
        switch (level)
        {
        case LEVEL1:
            JuiceHook::Instance()->AdvanceCycle(LEVEL1);
            break;
        case LEVEL2:
            JuiceHook::Instance()->AdvanceCycle(LEVEL2);
            break;
        case LEVEL3:
            JuiceHook::Instance()->AdvanceCycle(LEVEL3);
            break;
        case LEVEL4:
            JuiceHook::Instance()->AdvanceCycle(LEVEL4);
            break;
        case LEVEL5:
            JuiceHook::Instance()->AdvanceCycle(LEVEL5);
            break;
        case LEVEL6:
            JuiceHook::Instance()->AdvanceCycle(LEVEL6);
            break;
        case LEVEL7:
            JuiceHook::Instance()->AdvanceCycle(LEVEL7);
            break;
        case LEVEL8:
            JuiceHook::Instance()->AdvanceCycle(LEVEL8);
            break;
        case LEVEL9:
            JuiceHook::Instance()->AdvanceCycle(LEVEL9);
            break;
        default:
            // The function name as shipped (copied from TestAdvanceGlobalCycle).
            JuiceHook::Instance()->AssertLog(__LINE__, "TestAdvanceGlobalCycle", __FILE__, "Invalid Level", "Error");
            break;
        }
        return 1;
    }
    return 0;
}

// 0x82A93380
const int Debug::TestAdvanceStatLevel(VarArgs &formal)
{
    JuiceHook::Instance()->AdvanceCycle(LEVEL4);
    return 1;
}

/**
  \brief Moves the stat cycle of a level on (the same call as TestAdvanceGameCycle).
  \param args  The level (1 to 9).
  \return      1 (an invalid level is logged as an assert), or 0 when the argument is missing.
*/
// 0x82A933C8
const int Debug::TestAdvanceGlobalCycle(VarArgs &args)
#line 816
{
    int level;
    if (args.GetInt(level))
    {
        // The cycle calls take the level as a GameLevel constant.
        switch (level)
        {
        case LEVEL1:
            JuiceHook::Instance()->AdvanceCycle(LEVEL1);
            break;
        case LEVEL2:
            JuiceHook::Instance()->AdvanceCycle(LEVEL2);
            break;
        case LEVEL3:
            JuiceHook::Instance()->AdvanceCycle(LEVEL3);
            break;
        case LEVEL4:
            JuiceHook::Instance()->AdvanceCycle(LEVEL4);
            break;
        case LEVEL5:
            JuiceHook::Instance()->AdvanceCycle(LEVEL5);
            break;
        case LEVEL6:
            JuiceHook::Instance()->AdvanceCycle(LEVEL6);
            break;
        case LEVEL7:
            JuiceHook::Instance()->AdvanceCycle(LEVEL7);
            break;
        case LEVEL8:
            JuiceHook::Instance()->AdvanceCycle(LEVEL8);
            break;
        case LEVEL9:
            JuiceHook::Instance()->AdvanceCycle(LEVEL9);
            break;
        default:
            JuiceHook::Instance()->AssertLog(__LINE__, "TestAdvanceGlobalCycle", __FILE__, "Invalid Level", "Error");
            break;
        }
        return 1;
    }
    return 0;
}

/**
  \brief Starts the stat cycle of a level over.
  \param args  The level (1 to 9).
  \return      1 (an invalid level is logged as an assert), or 0 when the argument is missing.
*/
// 0x82A93650
const int Debug::TestResetStatCycle(VarArgs &args)
#line 862
{
    int level;
    if (args.GetInt(level))
    {
        switch (level)
        {
        case LEVEL1:
            JuiceHook::Instance()->ResetCycle(LEVEL1);
            break;
        case LEVEL2:
            JuiceHook::Instance()->ResetCycle(LEVEL2);
            break;
        case LEVEL3:
            JuiceHook::Instance()->ResetCycle(LEVEL3);
            break;
        case LEVEL4:
            JuiceHook::Instance()->ResetCycle(LEVEL4);
            break;
        case LEVEL5:
            JuiceHook::Instance()->ResetCycle(LEVEL5);
            break;
        case LEVEL6:
            JuiceHook::Instance()->ResetCycle(LEVEL6);
            break;
        case LEVEL7:
            JuiceHook::Instance()->ResetCycle(LEVEL7);
            break;
        case LEVEL8:
            JuiceHook::Instance()->ResetCycle(LEVEL8);
            break;
        case LEVEL9:
            JuiceHook::Instance()->ResetCycle(LEVEL9);
            break;
        default:
            // The function name as shipped (copied from TestAdvanceGlobalCycle).
            JuiceHook::Instance()->AssertLog(__LINE__, "TestAdvanceGlobalCycle", __FILE__, "Invalid Level", "Error");
            break;
        }
        return 1;
    }
    return 0;
}

// 0x82A938D8
const int Debug::FlushData(VarArgs &formal)
{
    JuiceHook::Instance()->FlushAll();
    return 0;
}

/**
  \brief Calls the JuiceD printf of the hook manager (an empty function in this build).
  \param args  The channel, the level and the message.
  \return      1, or 0 when an argument is missing.
*/
// 0x82A9E148
const int Debug::TestJuiceDPrintf(VarArgs &args)
{
    int channel = 0;
    int level = 0;
    char msg[256];
    if (!args.GetInt(channel) || !args.GetInt(level) || !args.GetString(msg, sizeof(msg)))
        return 0;

    JuiceHookManagerSingleton::Get().JuiceDynamicPrintf(static_cast<HookManager::JuiceChannels::eJuiceChannel>(channel), static_cast<HookManager::JuiceLevels::eJuiceLevel>(level), msg);
    return 1;
}

/**
  \brief Logs a text through the hook manager (log text group).
  \param args  A group (read but not used: the text goes to kLOGTEXT), the channel, the level and the
               message.
  \return      1, or 0 when an argument is missing.
*/
// 0x82A9E208
const int Debug::TestJuiceDLogText(VarArgs &args)
{
    int group = 0;
    int channel = 0;
    int level = 0;
    char msg[256];
    if (!args.GetInt(group) || !args.GetInt(channel) || !args.GetInt(level) || !args.GetString(msg, sizeof(msg)))
        return 0;

    JuiceHookManagerSingleton::Get().JuiceDynamicLogText(static_cast<HookManager::JuiceChannels::eJuiceChannel>(channel), static_cast<HookManager::JuiceLevels::eJuiceLevel>(level), msg, HookManager::JuiceGroups::kLOGTEXT);
    return 1;
}

/**
  \brief Logs a game stat through the hook manager.
  \param args  The channel, the level, the stat level, the category, the name and the value.
  \return      1, or 0 when an argument is missing.
*/
// 0x82A9E2F0
const int Debug::TestJuiceDLogGameStat(VarArgs &args)
{
    int channel = 0;
    int level = 0;
    int statLevel = 0;
    char category[256];
    char name[256];
    int value = 0;
    if (!args.GetInt(channel) || !args.GetInt(level) || !args.GetInt(statLevel) || !args.GetString(category, sizeof(category))
        || !args.GetString(name, sizeof(name)) || !args.GetInt(value))
    {
        return 0;
    }

    JuiceHookManagerSingleton::Get().JuiceDynamicLogGameStat(static_cast<HookManager::JuiceChannels::eJuiceChannel>(channel), static_cast<HookManager::JuiceLevels::eJuiceLevel>(level), static_cast<GameLevel>(statLevel), category, name, value, HookManager::JuiceGroups::kSTATS);
    return 1;
}

/**
  \brief Logs a global stat through the hook manager.
  \param args  The channel, the level, the stat level, the category, the name and the value.
  \return      1, or 0 when an argument is missing.
*/
// 0x82A9E430
const int Debug::TestJuiceDLogGlobalStat(VarArgs &args)
{
    int channel = 0;
    int level = 0;
    int statLevel = 0;
    char category[256];
    char name[256];
    int value = 0;
    if (!args.GetInt(channel) || !args.GetInt(level) || !args.GetInt(statLevel) || !args.GetString(category, sizeof(category))
        || !args.GetString(name, sizeof(name)) || !args.GetInt(value))
    {
        return 0;
    }

    JuiceHookManagerSingleton::Get().JuiceDynamicLogGlobalStat(static_cast<HookManager::JuiceChannels::eJuiceChannel>(channel), static_cast<HookManager::JuiceLevels::eJuiceLevel>(level), category, name, value, static_cast<GameLevel>(statLevel), HookManager::JuiceGroups::kGLOBALSTATS);
    return 1;
}

/**
  \brief Logs asset coverage through the hook manager.
  \param args  The channel, the level, the category and the name.
  \return      1, or 0 when an argument is missing.
*/
// 0x82A9E570
const int Debug::TestJuiceDAssetCoverage(VarArgs &args)
{
    int channel = 0;
    int level = 0;
    char category[256];
    char name[256];
    if (!args.GetInt(channel) || !args.GetInt(level) || !args.GetString(category, sizeof(category)) || !args.GetString(name, sizeof(name)))
        return 0;

    JuiceHookManagerSingleton::Get().JuiceDynamicAsset(static_cast<HookManager::JuiceChannels::eJuiceChannel>(channel), static_cast<HookManager::JuiceLevels::eJuiceLevel>(level), category, name, HookManager::JuiceGroups::kASSET_COVERAGE);
    return 1;
}

/**
  \brief Logs asset coverage with a hit count through the hook manager.
  \param args  The channel, the level, the category, the name and the hit count.
  \return      1, or 0 when an argument is missing.
*/
// 0x82A9E660
const int Debug::TestJuiceDAssetCoverateSet(VarArgs &args)
{
    int channel = 0;
    int level = 0;
    char category[256];
    char name[256];
    int hits = 0;
    if (!args.GetInt(channel) || !args.GetInt(level) || !args.GetString(category, sizeof(category)) || !args.GetString(name, sizeof(name))
        || !args.GetInt(hits))
    {
        return 0;
    }

    JuiceHookManagerSingleton::Get().JuiceDynamicAssetMultiSet(static_cast<HookManager::JuiceChannels::eJuiceChannel>(channel), static_cast<HookManager::JuiceLevels::eJuiceLevel>(level), category, name, hits, HookManager::JuiceGroups::kASSET_SET);
    return 1;
}

/**
  \brief Logs an asset definition through the hook manager.
  \param args  The channel, the level, the category and the name.
  \return      1, or 0 when an argument is missing.
*/
// 0x82A9E778
const int Debug::TestJuiceDAssetDefine(VarArgs &args)
{
    int channel = 0;
    int level = 0;
    char category[256];
    char name[256];
    if (!args.GetInt(channel) || !args.GetInt(level) || !args.GetString(category, sizeof(category)) || !args.GetString(name, sizeof(name)))
        return 0;

    JuiceHookManagerSingleton::Get().JuiceDynamicAssetDefine(static_cast<HookManager::JuiceChannels::eJuiceChannel>(channel), static_cast<HookManager::JuiceLevels::eJuiceLevel>(level), category, name, HookManager::JuiceGroups::kASSET_DEFINE);
    return 1;
}

/**
  \brief Logs a game event through the hook manager.
  \param args  The channel, the level, the category, the event, the outcome string, the int value,
               the float result, the string result, the image name and the coordinates.
  \return      1, or 0 when an argument is missing.
*/
// 0x82A9E868
const int Debug::TestJuiceDEvent(VarArgs &args)
{
    int channel = 0;
    int level = 0;
    char category[256];
    char event[256];
    char outcomeString[256];
    int intValue;
    float floatResult;
    char stringResult[256];
    char imageName[256];
    char coordinates[256];
    if (!args.GetInt(channel) || !args.GetInt(level) || !args.GetString(category, sizeof(category)) || !args.GetString(event, sizeof(event))
        || !args.GetString(outcomeString, sizeof(outcomeString)) || !args.GetInt(intValue) || !args.GetFloat(floatResult)
        || !args.GetString(stringResult, sizeof(stringResult)) || !args.GetString(imageName, sizeof(imageName))
        || !args.GetString(coordinates, sizeof(coordinates)))
    {
        return 0;
    }

    JuiceHookManagerSingleton::Get().JuiceDynamicEvent(static_cast<HookManager::JuiceChannels::eJuiceChannel>(channel), static_cast<HookManager::JuiceLevels::eJuiceLevel>(level), category, event, outcomeString, intValue, floatResult, stringResult, imageName, coordinates, HookManager::JuiceGroups::kEVENTS);
    return 1;
}

/**
  \brief Logs a visualization tracker entry through the hook manager.
  \param args  The channel, the level, the tracked object, additional information, the image name
               and the coordinates.
  \return      1, or 0 when an argument is missing.
*/
// 0x82A9EA50
const int Debug::TestJuiceDTracker(VarArgs &args)
{
    int channel = 0;
    int level = 0;
    char trackObj[256];
    char info[256];
    char imageName[256];
    char coordinates[256];
    if (!args.GetInt(channel) || !args.GetInt(level) || !args.GetString(trackObj, sizeof(trackObj)) || !args.GetString(info, sizeof(info))
        || !args.GetString(imageName, sizeof(imageName)) || !args.GetString(coordinates, sizeof(coordinates)))
    {
        return 0;
    }

    JuiceHookManagerSingleton::Get().JuiceDynamicVisualizationTracker(static_cast<HookManager::JuiceChannels::eJuiceChannel>(channel), static_cast<HookManager::JuiceLevels::eJuiceLevel>(level), trackObj, info, imageName, coordinates, HookManager::JuiceGroups::kTRACKER);
    return 1;
}

/**
  \brief Logs an assert through the hook manager.
  \param args  A group (read but not used: the assert goes to kASSERTS), the channel, the level, the
               line number, the function name, the file name, the condition and the message.
  \return      1, or 0 when an argument is missing.
*/
// 0x82A9EB90
const int Debug::TestJuiceDLogAssert(VarArgs &args)
{
    int group = 0;
    int channel = 0;
    int level = 0;
    int funcLine = 0;
    char funcName[256];
    char fileName[256];
    char condition[256];
    char message[256];
    if (!args.GetInt(group) || !args.GetInt(channel) || !args.GetInt(level) || !args.GetInt(funcLine)
        || !args.GetString(funcName, sizeof(funcName)) || !args.GetString(fileName, sizeof(fileName))
        || !args.GetString(condition, sizeof(condition)) || !args.GetString(message, sizeof(message)))
    {
        return 0;
    }

    JuiceHookManagerSingleton::Get().JuiceDynamicLogAssert(static_cast<HookManager::JuiceChannels::eJuiceChannel>(channel), static_cast<HookManager::JuiceLevels::eJuiceLevel>(level), funcLine, funcName, fileName, condition, message, HookManager::JuiceGroups::kASSERTS);
    return 1;
}

} // namespace Scripting
} // namespace Juice
