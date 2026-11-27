// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The EAThread base functions on Xbox 360 (Windows implementation): thread ids as duplicated thread
/// handles kept in a TLS slot, priorities, processors, sleeping, ending threads, thread time and
/// assertion reporting.

#include "eathread/eathread.h"
#include "eathread/eathread_thread.h" // EAThreadDynamicData

#include <process.h>
#include <string.h>
#include <xtl.h>

#if defined(EA_PLATFORM_XENON)
// Xbox 360 kernel export (xboxkrnl.lib) that returns the object behind a handle; the XDK headers do
// not declare it.
extern "C" LONG ObReferenceObjectByHandle(HANDLE handle, void *pObjectType, void **ppObject);
#endif

// The TLS slot holding each thread's own handle (see GetThreadId).
static DWORD dwThreadHandleTLS = TLS_OUT_OF_INDEXES;

// Offset of the thread id (UniqueThread) in the Xbox 360 kernel thread object.
enum { kKernelThreadIdOffset = 0x14C };

// GetThreadTime's offset over GetTickCount: an absolute time is never 0 (kTimeoutImmediate) and is
// always above 10000, which lets Semaphore::Wait assert that it was not given a relative time.
enum { kThreadTimeOffset = 10000 };

namespace EA {
namespace Thread {

/// The handles GetThreadId duplicated for threads EAThread did not start (at most 16), kept so
/// that they are closed once their thread has exited.
struct DynamicThreadArray
{
#if defined(SK8_POSIX)
    // Linux: threads of shared libraries also reach GetThreadId (the game's global operator new is the process'
    // one there, and its allocator locks EA mutexes: Mesa's llvmpipe workers, the Vulkan driver's threads ...).
    void *mhDynamicThreadArray[256];
#else
    void *mhDynamicThreadArray[16];
#endif
    _RTL_CRITICAL_SECTION mCriticalSection;

    DynamicThreadArray();

    ~DynamicThreadArray();

    void CheckDynamicThreadArray(bool bCloseAll);

    void AddDynamicThreadHandle(void *hThread, bool bAdd);
};

/// A static object whose constructor allocates the TLS slot that holds the current thread's handle.
struct TLSAlloc
{
    TLSAlloc();
};

/**
  \brief Sets the handle GetThreadId returns for the calling thread (eathread_pc.cpp). The thread
         functions of eathread_thread_pc.cpp set it to the handle Begin got for the thread when it
         starts, and clear it when it ends.
  \param hThread   The thread's handle, or NULL to clear it.
  \param bDynamic  Whether the handle is owned by DynamicThreadArray.
*/
void SetCurrentThreadHandle(void *hThread, bool bDynamic);

/// The function EAThread reports failed assertions to (NULL: AssertionFailure prints them and
/// breaks into the debugger), and the context passed along; set by SetAssertionFailureFunction.
AssertionFailureFunction gpAssertionFailureFunction;
void *gpAssertionFailureContext;

// Defined in eathread_thread_pc.cpp.
EAThreadDynamicData *FindThreadDynamicData(ThreadId threadId);
void FreeThreadDynamicData(EAThreadDynamicData *pEAThreadDynamicData);

/**
  \brief Starts with no handles.
*/
// 0x831FD6D0
DynamicThreadArray::DynamicThreadArray()
{
    memset(mhDynamicThreadArray, 0, sizeof(mhDynamicThreadArray));
    InitializeCriticalSection(&mCriticalSection);
}

/**
  \brief Closes every handle still held.
*/
// 0x831FEA98
DynamicThreadArray::~DynamicThreadArray()
{
    CheckDynamicThreadArray(true);
    DeleteCriticalSection(&mCriticalSection); // Empty on the XDK.
}

static DynamicThreadArray sDynamicThreadArray;

/**
  \brief Closes the handles of threads that have exited.
  \param bCloseAll  Close every handle, whether its thread has exited or not.
*/
// 0x831FD710
void DynamicThreadArray::CheckDynamicThreadArray(bool bCloseAll)
{
    DWORD exitCode;

    EnterCriticalSection(&mCriticalSection);

    for (size_t i = 0; i < sizeof(mhDynamicThreadArray) / sizeof(mhDynamicThreadArray[0]); i++)
    {
        if (mhDynamicThreadArray[i] != NULL)
        {
            exitCode = 0;

            // A thread that returns STILL_ACTIVE (259) as its exit code would be taken as still running.
            if (bCloseAll || !GetExitCodeThread(mhDynamicThreadArray[i], &exitCode) || (exitCode != STILL_ACTIVE))
            {
                CloseHandle(mhDynamicThreadArray[i]);
                mhDynamicThreadArray[i] = NULL;
            }
        }
    }

    LeaveCriticalSection(&mCriticalSection);
}

/**
  \brief Adds a handle to the table, or closes and removes one.
  \param hThread  The handle (NULL: nothing is done).
  \param bAdd     true: add it (if the table is full, it is closed at once); false: close it and
                  remove it, if the table holds it.
*/
// 0x831FEAA0
void DynamicThreadArray::AddDynamicThreadHandle(void *hThread, bool bAdd)
{
    if (hThread != NULL)
    {
        EnterCriticalSection(&mCriticalSection);

        if (bAdd)
        {
            for (size_t i = 0; i < sizeof(mhDynamicThreadArray) / sizeof(mhDynamicThreadArray[0]); i++)
            {
                if (mhDynamicThreadArray[i] == NULL)
                {
                    mhDynamicThreadArray[i] = hThread;
                    hThread = NULL;
                    break;
                }
            }

            EAT_ASSERT(hThread == 0); // Non-NULL if the table had no free entry.
            if (hThread != NULL)
                CloseHandle(hThread);
        }
        else
        {
            for (size_t i = 0; i < sizeof(mhDynamicThreadArray) / sizeof(mhDynamicThreadArray[0]); i++)
            {
                if (mhDynamicThreadArray[i] == hThread)
                {
                    CloseHandle(hThread);
                    mhDynamicThreadArray[i] = NULL;
                    break;
                }
            }
        }

        LeaveCriticalSection(&mCriticalSection);
    }
}

/**
  \brief Allocates the thread handle TLS slot at static initialization, if it is not allocated yet.
*/
// 0x831FD7A0
TLSAlloc::TLSAlloc()
{
    if (dwThreadHandleTLS == TLS_OUT_OF_INDEXES)
        dwThreadHandleTLS = TlsAlloc();
}

static TLSAlloc sTLSAlloc;

/**
  \brief Sets the handle GetThreadId returns for the calling thread.
  \param hThread   The thread's handle, or NULL to clear it.
  \param bDynamic  Whether the handle is owned here: a new one is kept in sDynamicThreadArray (and
                   closed once the thread has exited); with NULL, the previous one is closed.
*/
// 0x831FEB90
void SetCurrentThreadHandle(void *hThread, bool bDynamic)
{
    if (dwThreadHandleTLS == TLS_OUT_OF_INDEXES) // Normally allocated by sTLSAlloc already.
        dwThreadHandleTLS = TlsAlloc();
    EAT_ASSERT(dwThreadHandleTLS != TLS_OUT_OF_INDEXES);

    if (dwThreadHandleTLS != TLS_OUT_OF_INDEXES)
    {
        sDynamicThreadArray.CheckDynamicThreadArray(false);

        if (bDynamic)
        {
            if (hThread != NULL)
                sDynamicThreadArray.AddDynamicThreadHandle(hThread, true);
            else
            {
                void *const hThreadOld = TlsGetValue(dwThreadHandleTLS);
                if (hThreadOld != NULL)
                    sDynamicThreadArray.AddDynamicThreadHandle(hThreadOld, false);
            }
        }

        TlsSetValue(dwThreadHandleTLS, hThread);
    }
}

/**
  \brief Returns the calling thread's id: a real handle to the thread.

  Windows has no call that returns a thread's own handle (GetCurrentThread returns a pseudo handle),
  so a thread that has none in the TLS slot yet gets one duplicated, owned by sDynamicThreadArray.
*/
// 0x831FEC48
ThreadId GetThreadId()
{
    if (dwThreadHandleTLS != TLS_OUT_OF_INDEXES)
    {
        const ThreadId threadId = (ThreadId)TlsGetValue(dwThreadHandleTLS);
        if (threadId != NULL)
            return threadId;
    }

    HANDLE hThread;
    const BOOL bResult = DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &hThread,
                                         0, TRUE, DUPLICATE_SAME_ACCESS);
    EAT_ASSERT(bResult);
    if (bResult)
        SetCurrentThreadHandle(hThread, true);
    return (ThreadId)hThread;
}

/**
  \brief Returns the system thread id of a thread.
  \param id  The thread (a handle).
  \return    The kernel's id of the thread, or 0 if the handle is not valid.
*/
// 0x831FD7F0
SysThreadId GetSysThreadId(ThreadId id)
{
#if defined(EA_PLATFORM_XENON)
    // There is no API for this on Xbox 360: the id is read from the kernel thread object. The
    // reference taken here is not released.
    void *pVoidKThread = NULL;

    if (ObReferenceObjectByHandle(id, NULL, &pVoidKThread) == 0)
        return *(SysThreadId *)((char *)pVoidKThread + kKernelThreadIdOffset);
    return 0;
#else
    // Windows has the call (Vista and later).
    return (SysThreadId)::GetThreadId((HANDLE)id);
#endif
}

/**
  \brief Returns the calling thread's priority.
*/
// 0x831FD848
int GetThreadPriority()
{
    return ::GetThreadPriority(GetCurrentThread());
}

/**
  \brief Sets the calling thread's priority.
  \param nPriority  The priority (not kThreadPriorityUnknown).
  \return           Whether it was set.
*/
// 0x831FECD8
bool SetThreadPriority(int nPriority)
{
    EAT_ASSERT(nPriority != kThreadPriorityUnknown);
    return ::SetThreadPriority(GetCurrentThread(), nPriority) != FALSE;
}

/**
  \brief Moves the calling thread to a hardware thread.
  \param nProcessor  The processor; taken modulo the hardware thread count, and a negative value
                     (kProcessorDefault, kProcessorAny) means processor 0.
*/
// 0x831FD850
void SetThreadProcessor(int nProcessor)
{
    if (nProcessor < 0)
        nProcessor = 0;
#if defined(EA_PLATFORM_XENON)
    XSetThreadProcessor(GetCurrentThread(), nProcessor % 6); // 6 hardware threads (3 cores, 2 threads each)
#else
    // Desktop Windows: the index was chosen for the console's 6 hardware threads, so it is only a
    // scheduling hint here (ideal processor, no hard affinity).
    SYSTEM_INFO systemInfo;
    GetSystemInfo(&systemInfo);
    SetThreadIdealProcessor(GetCurrentThread(), (DWORD)nProcessor % (systemInfo.dwNumberOfProcessors ? systemInfo.dwNumberOfProcessors : 1));
#endif
}

/**
  \brief Sleeps the calling thread.
  \param timeRelative  Milliseconds to sleep; kTimeoutImmediate only yields to another ready thread.
*/
// 0x831FD890
void ThreadSleep(const ThreadTime &timeRelative)
{
    if (timeRelative == kTimeoutImmediate)
        SwitchToThread();
    else
        SleepEx(timeRelative, TRUE);
}

/**
  \brief Ends the calling thread.
  \param threadReturnValue  The thread's return value (recorded for an EAThread thread, then passed
                            to _endthreadex).
*/
// 0x832021C8
void ThreadEnd(intptr_t threadReturnValue)
{
    EAThreadDynamicData *const pTDD = FindThreadDynamicData(GetThreadId());

    if (pTDD != NULL)
    {
        pTDD->mnReturnValue = threadReturnValue;
        pTDD->Release();
    }

    SetCurrentThreadHandle(NULL, true); // Closes the thread's own handle.
    _endthreadex((unsigned int)threadReturnValue);
}

/**
  \brief Returns the current time in milliseconds, the base of absolute timeouts.
*/
// 0x831FD8A8
ThreadTime GetThreadTime()
{
    return GetTickCount() + kThreadTimeOffset;
}

/**
  \brief Sets the function AssertionFailure reports to.
  \param pAssertionFailureFunction  The function, or NULL for the default report.
  \param pContext                   Passed to the function.
*/
// 0x831FD8D0
void SetAssertionFailureFunction(AssertionFailureFunction pAssertionFailureFunction, void *pContext)
{
    gpAssertionFailureFunction = pAssertionFailureFunction;
    gpAssertionFailureContext = pContext;
}

/**
  \brief Reports a failed EAT_ASSERT: to the function set with SetAssertionFailureFunction, or else as
         debug output followed by a break into the debugger.
  \param pExpression  The asserted expression's text.
*/
// 0x831FD8E8
void AssertionFailure(const char *pExpression)
{
    if (gpAssertionFailureFunction != NULL)
        gpAssertionFailureFunction(pExpression, gpAssertionFailureContext);
    else
    {
        OutputDebugStringA("EA::Thread::AssertionFailure: ");
        OutputDebugStringA(pExpression);
        OutputDebugStringA("\n");
        __debugbreak();
    }
}

} // namespace Thread
} // namespace EA
