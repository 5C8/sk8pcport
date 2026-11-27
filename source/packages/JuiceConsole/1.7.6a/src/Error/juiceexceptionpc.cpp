// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Juice crash reporting on PC: the PC twin of juiceexceptionxenon.cpp.  The unhandled-exception
/// filter Juice installs when it is connected reports the crash to the Juice server as on the
/// console and then hands the exception to the PC crash handler (sk8pc/crash.h: log report and
/// minidump), which SetUnhandledExceptionFilter(JuiceTrapHandlerXenon) would otherwise have
/// replaced.  The thread stack walk follows the x86 frame-pointer chain instead of the PowerPC
/// back chain.

#include "error/juiceerrormanager.h"
#include "juicecore/juicecore.h"
#include "juicecore/juicedebugsystem.h"
#include "juicecore/juicemgraccess.h"

#include "sk8pc/crash.h"

#include <xtl.h>
#include <xbdm.h>

void ExceptionHook(void *exceptionInfo);

/// Call stack entries captured for a crash report.
enum { kMaxCallStackDepth = 32 };

/// Leading entries of the captured call stack dropped from the report (the exception handling
/// frames above the faulting code).
enum { kExceptionHandlerFrames = 4 };

/**
  \brief The unhandled-exception filter (InitTrapHandler installs it; the name is the console's,
         juicecore.cpp refers to it): reports the first exception to the Juice server while
         connected, then runs the PC crash handler.
  \param ExceptionInfo  The exception and the context it happened in.
  \return               EXCEPTION_EXECUTE_HANDLER (the crash handler does not return).
*/
long __stdcall JuiceTrapHandlerXenon(_EXCEPTION_POINTERS *ExceptionInfo)
{
    static int firstException = 1;

    if (firstException)
    {
        firstException = 0;

        if (Juice::JuiceHook::Instance()->IsConnected())
        {
            Juice::DebugSystem::WinPrint("\nJuice PC TrapHandler Started\n");
            ExceptionHook(ExceptionInfo);
            Juice::DebugSystem::WinPrint("\nJuice PC TrapHandler Completed...\n");
        }
    }

    sk8pc::CrashHandleException(ExceptionInfo);
    return EXCEPTION_EXECUTE_HANDLER;
}

/**
  \brief Sends an "UNHANDLED EXCEPTION" crash report while connected: the call stack (without the
         handler frames) as map file addresses, its first entry replaced by the faulting address.
  \param exceptionInfo  The _EXCEPTION_POINTERS of the exception.
*/
void ExceptionHook(void *exceptionInfo)
{
    _EXCEPTION_POINTERS *ExceptionInfo = static_cast<_EXCEPTION_POINTERS *>(exceptionInfo);

    if (Juice::JuiceHook::Instance()->IsConnected())
    {
        static unsigned int exceptionAddress = static_cast<unsigned int>(reinterpret_cast<uintptr_t>(ExceptionInfo->ExceptionRecord->ExceptionAddress));
        Juice::DebugSystem::WinPrint("Getting Call Stack...\n");

        static unsigned int rawStackValues[kMaxCallStackDepth];
        static unsigned int retVal = DmCaptureStackBackTrace(kMaxCallStackDepth, reinterpret_cast<PVOID *>(rawStackValues));
        if (retVal != XBDM_NOERR)
            Juice::DebugSystem::WinPrint("Error retreiving call stack : %d\n", retVal);

        static unsigned int stackvalues[kMaxCallStackDepth];
        static int count = Juice::ErrorManager::CleanStack(kMaxCallStackDepth, kExceptionHandlerFrames, rawStackValues, stackvalues);

        stackvalues[0] = exceptionAddress + Juice::ErrorManager::GetMapfileOffset();
        Juice::JuiceMgrAccess::pJuiceErrorMgr->HandleCrash("UNHANDLED EXCEPTION", count, stackvalues);
    }
}

/**
  \brief Walks a thread's stack from its saved context and stores the return addresses as map
         file addresses (the console's name: juicethreadinfonode.cpp calls it).  x86: the first
         entry is the instruction pointer, then the frame-pointer chain ([ebp] = caller's ebp,
         [ebp + 4] = return address), which must stay inside the thread's stack.  Code built
         without frame pointers ends the walk early.
  \param info     The thread's information (its stack limits).
  \param context  The thread's context.
  \param pArray   Receives the addresses.
  \param nCount   Capacity of pArray (at most kMaxCallStackDepth are walked).
  \return         Number of addresses written.
*/
unsigned int StoreCallStackPowerPC(_DM_THREADINFOEX info, _CONTEXT context, unsigned int *pArray, unsigned int nCount)
{
    unsigned int depth = 0;
    unsigned int tempStackVaules[kMaxCallStackDepth] = { 0 };
    unsigned int levelsToReterive = kMaxCallStackDepth;

    if (nCount < levelsToReterive)
        levelsToReterive = nCount;

#if defined(_M_IX86) || defined(__i386__)
    uintptr_t *pFrame = reinterpret_cast<uintptr_t *>(static_cast<uintptr_t>(context.Ebp));
    tempStackVaules[depth++] = static_cast<unsigned int>(context.Eip);
#elif defined(_M_X64) || defined(__x86_64__)
    uintptr_t *pFrame = reinterpret_cast<uintptr_t *>(static_cast<uintptr_t>(context.Rbp));
    tempStackVaules[depth++] = static_cast<unsigned int>(context.Rip);
#else
    uintptr_t *pFrame = NULL;
#endif

    while (pFrame != NULL && depth < levelsToReterive)
    {
        if (pFrame < static_cast<uintptr_t *>(info.StackLimit) || pFrame + 2 > static_cast<uintptr_t *>(info.StackBase)
            || reinterpret_cast<uintptr_t>(pFrame) % sizeof(uintptr_t) != 0)
        {
            break;
        }

        tempStackVaules[depth++] = static_cast<unsigned int>(pFrame[1]);
        uintptr_t *next = reinterpret_cast<uintptr_t *>(pFrame[0]);
        if (next <= pFrame)
            break;
        pFrame = next;
    }

    return Juice::ErrorManager::CleanStack(depth, 0, tempStackVaules, pArray);
}
