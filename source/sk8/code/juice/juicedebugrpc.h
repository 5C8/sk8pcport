// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Juice::Scripting::Debug: the Debug namespace of the Juice scripting commands.

#ifndef JUICE_JUICEDEBUGRPC_H
#define JUICE_JUICEDEBUGRPC_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scripting/juicescripting.h"
#include "juicecore/juiceconfig.h"

namespace Juice {
namespace Scripting {

/// The "Debug" namespace of the Juice scripting commands (4 bytes, vtable only; the constructor calls AutoRegister):
/// test commands for crashes and exceptions (instant crash, out of memory, leaks, stack overflow, access violations,
/// misalignment, integer and float exceptions), assert messages, hangs and threads, async events, TTY and stat logging,
/// online session and game status, the JuiceD logging calls and a file interface (open, close, write, read, flush,
/// status, size, mode, type).
class Debug : public ICommands
{
public:
    Debug();

    virtual const char *GetNamespaceName() const;

    void AutoRegister();

    const int InstantCrash(VarArgs &formal);

    const int OutOfMemory(VarArgs &formal);

    const int LeakMemory(VarArgs &args);

    const int StackOverFlow(VarArgs &args);

    const int ExceptionAccessViolationRead(VarArgs &formal);

    const int ExceptionAccessViolationWrite(VarArgs &formal);

    const int ExceptionBreakpoint(VarArgs &formal);

    const int ExceptionDataTypeMisalignmentRead(VarArgs &formal);

    const int ExceptionDataTypeMisalignmentWrite(VarArgs &formal);

    const int ExceptionArrayBoundsExceeded(VarArgs &args);

    const int ExceptionIntOverflow(VarArgs &formal);

    const int ExceptionIntDivideByZero(VarArgs &arg);

    const float ExceptionFltDenormalOperand(VarArgs &formal);

    const float ExceptionFltDivideByZero(VarArgs &arg);

    const float ExceptionFltOverflow(VarArgs &formal);

    const int InstantAssert(VarArgs &formal);

    const int InstantJuiceError(VarArgs &formal);

    const int Hang(VarArgs &formal);

    const int TestRegisterAsyncEvent(VarArgs &args);

    const int TestUnregisterAsyncEvent(VarArgs &args);

    const int TestTriggerAsyncEvent(VarArgs &args);

    const int TestTtyLogNullstring(VarArgs &formal);

    const int TestSendInt(VarArgs &args);

    const float TestSendFloat(VarArgs &args);

    const char *TestSendString(VarArgs &args);

    const int TestEvent(VarArgs &args);

    const int TestLogStat(VarArgs &args);

    const int TestLogGameStat(VarArgs &args);

    const int TestLogGlobalStat(VarArgs &args);

    const int TestAdvanceGameCycle(VarArgs &args);

    const int TestAdvanceGlobalCycle(VarArgs &args);

    const int TestResetStatCycle(VarArgs &args);

    const int TestAdvanceStatLevel(VarArgs &formal);

    const int HugeAssertMessage(VarArgs &formal);

    const int LargeAssertMessage(VarArgs &formal);

    const int Create360Thread(VarArgs &args);

    const int FlushData(VarArgs &formal);

    const int TestBeginOnlineSession(VarArgs &args);

    const int TestEndOnlineSession(VarArgs &formal);

    const int TestBeginOnlineGame(VarArgs &args);

    const int TestEndOnlineGame(VarArgs &formal);

    const int TestSetOnlineGameStatus(VarArgs &args);

    const int TestJuiceDPrintf(VarArgs &args);

    const int TestJuiceDLogText(VarArgs &args);

    const int TestJuiceDLogGameStat(VarArgs &args);

    const int TestJuiceDLogGlobalStat(VarArgs &args);

    const int TestJuiceDAssetCoverage(VarArgs &args);

    const int TestJuiceDAssetCoverateSet(VarArgs &args);

    const int TestJuiceDAssetDefine(VarArgs &args);

    const int TestJuiceDEvent(VarArgs &args);

    const int TestJuiceDTracker(VarArgs &args);

    const int TestJuiceDLogAssert(VarArgs &args);

    const int FileOpen(VarArgs &args);

    const int FileClose(VarArgs &args);

    const int FileWrite(VarArgs &args);

    const int FileRead(VarArgs &args);

    const int FileFlush(VarArgs &args);

    const int FileFlushAll(VarArgs &formal);

    const int GetFileStatus(VarArgs &args);

    const int GetFileSize(VarArgs &args);

    const int GetFileMode(VarArgs &args);

    const int GetFileType(VarArgs &args);

private:
    const int divide(int top, int bottom);

    const float divide(float top, float bottom);

    static unsigned long __stdcall JuiceDebugThreadFunc(void *lpParam);   // a thread start routine (WINAPI)
};

} // namespace Scripting
} // namespace Juice

#endif // JUICE_JUICEDEBUGRPC_H
