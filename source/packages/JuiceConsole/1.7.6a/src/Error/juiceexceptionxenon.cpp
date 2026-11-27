// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Juice crash reporting on Xenon: the unhandled-exception filter, the crash report it sends
/// through the error manager, and a call stack walk over a thread's saved context.

#include "error/juiceerrormanager.h"
#include "juicecore/juicecore.h"
#include "juicecore/juicedebugsystem.h"
#include "juicecore/juicemgraccess.h"

#include <xtl.h>
#include <xbdm.h>

void ExceptionHook(void *exceptionInfo);

/// Call stack entries captured for a crash report.
enum { kMaxCallStackDepth = 32 };

/// Leading entries of the captured call stack dropped from the report (the exception handling
/// frames above the faulting code).
enum { kExceptionHandlerFrames = 4 };

/// PowerPC stack frames are 16-byte aligned; the saved link register sits 8 bytes below the
/// next frame's back chain word.
enum { kStackFrameAlignment = 16, kSavedLinkRegisterIndex = -2 };

/**
  \brief The unhandled-exception filter (InitTrapHandler installs it): reports the first
         exception to the Juice server while connected.
  \param ExceptionInfo  The exception and the context it happened in.
  \return               EXCEPTION_EXECUTE_HANDLER.
*/
// 0x8371A6C8
long __stdcall JuiceTrapHandlerXenon(_EXCEPTION_POINTERS *ExceptionInfo)
{
    static int firstException = 1;

    if (firstException)
    {
        firstException = 0;

        if (Juice::JuiceHook::Instance()->IsConnected())
        {
            Juice::DebugSystem::WinPrint("\nJuice 360 TrapHandler Started\n");
            ExceptionHook(ExceptionInfo);
            Juice::DebugSystem::WinPrint("\nJuice 360 TrapHandler Completed...\n");
        }
    }

    return EXCEPTION_EXECUTE_HANDLER;
}

/**
  \brief Sends an "UNHANDLED EXCEPTION" crash report while connected: the call stack (without the
         handler frames) as map file addresses, its first entry replaced by the faulting address.

  The function-local statics are initialized only on the first call (exception address, captured
  stack and its cleaned copy), so a later call reports the first exception again.

  \param exceptionInfo  The _EXCEPTION_POINTERS of the exception.
*/
// 0x8371A750
void ExceptionHook(void *exceptionInfo)
{
    _EXCEPTION_POINTERS *ExceptionInfo = static_cast<_EXCEPTION_POINTERS *>(exceptionInfo);

    if (Juice::JuiceHook::Instance()->IsConnected())
    {
        static unsigned int exceptionAddress = reinterpret_cast<unsigned int>(ExceptionInfo->ExceptionRecord->ExceptionAddress);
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
  \brief Walks a thread's stack from its saved context (the back chain from r1, which must stay
         inside the thread's stack and 16-byte aligned) and stores the return addresses as map
         file addresses.
  \param info     The thread's information (its stack limits).
  \param context  The thread's context (Iar is the first entry, Gpr1 the first frame).
  \param pArray   Receives the addresses.
  \param nCount   Capacity of pArray (at most kMaxCallStackDepth are walked).
  \return         Number of addresses written.
*/
// 0x8371A918
unsigned int StoreCallStackPowerPC(_DM_THREADINFOEX info, _CONTEXT context, unsigned int *pArray, unsigned int nCount)
{
    unsigned int depth = 0;
    unsigned int tempStackVaules[kMaxCallStackDepth] = { 0 };
    unsigned int levelsToReterive = kMaxCallStackDepth;

    if (nCount < levelsToReterive)
        levelsToReterive = nCount;

    unsigned int *pFrame = reinterpret_cast<unsigned int *>(context.Gpr1);
    tempStackVaules[depth++] = context.Iar;

    while (pFrame != NULL && depth < levelsToReterive)
    {
        // Each frame starts with the back chain: the caller's frame.
        pFrame = reinterpret_cast<unsigned int *>(*pFrame);

        if (pFrame < info.StackLimit || pFrame > info.StackBase
            || reinterpret_cast<unsigned int>(pFrame) % kStackFrameAlignment != 0)
        {
            break;
        }

        tempStackVaules[depth++] = pFrame[kSavedLinkRegisterIndex];
    }

    return Juice::ErrorManager::CleanStack(depth, 0, tempStackVaules, pArray);
}
