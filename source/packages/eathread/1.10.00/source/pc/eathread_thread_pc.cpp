// (c) Electronic Arts. All Rights Reserved.
/// \file
/// EA::Thread::Thread on Xbox 360 (Windows implementation): threads started with _beginthreadex, and
/// the per-thread data (EAThreadDynamicData) shared by the Thread objects and the running thread,
/// taken from a small static pool or else from the heap.

#include "eathread/eathread_thread.h"

#include "eathread/eathread.h"
#include "eathread/eathread_atomic.h" // EA::Thread::AtomicInt

#include <new>
#include <process.h>
#include <string.h>
#include <xtl.h>

// The exception the debugger takes as a thread name (RaiseException with a ThreadNameInfo).
enum { kExceptionSetThreadName = 0x406D1388 };

// ThreadNameInfo::dwType of a thread name.
enum { kThreadNameInfoType = 0x1000 };

/// The thread name record the debugger reads from the kExceptionSetThreadName exception's
/// arguments.
struct ThreadNameInfo
{
    unsigned long dwType;     ///< kThreadNameInfoType.
    const char   *lpName;     ///< The name.
    unsigned long dwThreadId; ///< The thread's system id.
    unsigned long dwFlags;    ///< Reserved, 0.
};

namespace EA {
namespace Thread {

// Defined in eathread_pc.cpp: sets the handle GetThreadId returns for the calling thread (NULL clears it);
// bDynamic: the handle is owned by DynamicThreadArray.
void SetCurrentThreadHandle(void *hThread, bool bDynamic);

/// The size of the static pool of EAThreadDynamicData.
enum { kMaxThreadDynamicDataCount = 12 };

/// The static pool of EAThreadDynamicData (raw memory, constructed by Begin) and which of its
/// entries are taken (1) or free (0).
char gThreadDynamicData[kMaxThreadDynamicDataCount][sizeof(EAThreadDynamicData)];
AtomicInt<int> gThreadDynamicDataAllocated[kMaxThreadDynamicDataCount];

/// The processor last given to a thread started without one of its own (Begin hands them out in
/// turn).
static AtomicInt<int> nLastProcessor = 0;

/**
  \brief Takes the memory for an EAThreadDynamicData: a free entry of the static pool, or else a
         new heap object.
  \return  The memory (pool entries are not constructed yet), or NULL if the heap is out of memory.
*/
// 0x832014A8
EAThreadDynamicData *AllocateThreadDynamicData()
{
    AtomicInt<int> *pAllocated = gThreadDynamicDataAllocated;

    for (int i = 0; i < kMaxThreadDynamicDataCount; i++, pAllocated++)
    {
        if (pAllocated->SetValueConditional(1, 0)) // Takes the entry if it is free.
            return (EAThreadDynamicData *)gThreadDynamicData[i];
    }

    // The pool is used up.
    return new EAThreadDynamicData;
}

/**
  \brief Frees an EAThreadDynamicData that AllocateThreadDynamicData gave: destroys it and returns
         it to the pool, or deletes it.
  \param pEAThreadDynamicData  The data; may be NULL.
*/
// 0x832015A8
void FreeThreadDynamicData(EAThreadDynamicData *pEAThreadDynamicData)
{
    if ((pEAThreadDynamicData >= (EAThreadDynamicData *)gThreadDynamicData) &&
        (pEAThreadDynamicData < ((EAThreadDynamicData *)gThreadDynamicData + kMaxThreadDynamicDataCount)))
    {
        // The entry is marked free before it is destroyed.
        gThreadDynamicDataAllocated[pEAThreadDynamicData - (EAThreadDynamicData *)gThreadDynamicData].SetValue(0);
        pEAThreadDynamicData->~EAThreadDynamicData();
    }
    else
        delete pEAThreadDynamicData;
}

/**
  \brief Finds the data of a thread among the static pool's entries (heap-allocated data is not
         searched).
  \param threadId  The thread (its handle).
  \return          The data, or NULL if no pool entry has the thread.
*/
// 0x831FE418
EAThreadDynamicData *FindThreadDynamicData(ThreadId threadId)
{
    for (size_t i = 0; i < kMaxThreadDynamicDataCount; i++)
    {
        EAThreadDynamicData *const pTDD = (EAThreadDynamicData *)gThreadDynamicData[i];

        if (pTDD->mhThread == threadId)
            return pTDD;
    }

    return NULL;
}

} // namespace Thread
} // namespace EA

/**
  \brief Constructs the data of a thread not started yet, with no references.
*/
// 0x831FFB78
EAThreadDynamicData::EAThreadDynamicData()
: mhThread(EA::Thread::kThreadIdInvalid),
  mnThreadId(0),
  mnStatus(EA::Thread::Thread::kStatusNone),
  mnReturnValue(0),
  mpBeginThreadUserWrapper(NULL),
  mnRefCount(0)
{
}

/**
  \brief Closes the thread's handle, if it is still open.
*/
// 0x831FE450
EAThreadDynamicData::~EAThreadDynamicData()
{
    if (mhThread)
        CloseHandle(mhThread);
}

/**
  \brief Adds a reference.
*/
// 0x831FE468
void EAThreadDynamicData::AddRef()
{
    mnRefCount.Increment();
}

/**
  \brief Removes a reference; the last one frees the data (FreeThreadDynamicData).
*/
// 0x83201678
void EAThreadDynamicData::Release()
{
    if (mnRefCount.Decrement() == 0)
        EA::Thread::FreeThreadDynamicData(this);
}

namespace EA {
namespace Thread {

/**
  \brief Sets the default parameters: no stack given, default stack size, priority and processor,
         not suspended, name "".
*/
// 0x831FE490
ThreadParameters::ThreadParameters()
: mpStack(NULL),
  mnStackSize(0),
  mnPriority(kThreadPriorityDefault),
  mnProcessor(kProcessorDefault),
  mbSuspended(false),
  mpName("")
{
}

RunnableFunctionUserWrapper Thread::sGlobalRunnableFunctionUserWrapper = NULL;
RunnableClassUserWrapper    Thread::sGlobalRunnableClassUserWrapper    = NULL;
int                         Thread::sDefaultProcessor                  = kProcessorAny;

/**
  \brief Returns the wrapper function threads start through by default.
  \return  The wrapper, or NULL for none.
*/
// 0x831FE4C0
RunnableFunctionUserWrapper Thread::GetGlobalRunnableFunctionUserWrapper()
{
    return sGlobalRunnableFunctionUserWrapper;
}

/**
  \brief Sets the wrapper function threads start through by default; it can be set only once.
  \param pUserWrapper  The wrapper.
*/
// 0x831FE4D0
void Thread::SetGlobalRunnableFunctionUserWrapper(RunnableFunctionUserWrapper pUserWrapper)
{
    if (sGlobalRunnableFunctionUserWrapper != NULL)
    {
        EAT_ASSERT(false); // Already set.
    }
    else
        sGlobalRunnableFunctionUserWrapper = pUserWrapper;
}

/**
  \brief Returns the wrapper IRunnable threads start through by default.
  \return  The wrapper, or NULL for none.
*/
// 0x831FE4F8
RunnableClassUserWrapper Thread::GetGlobalRunnableClassUserWrapper()
{
    return sGlobalRunnableClassUserWrapper;
}

/**
  \brief Sets the wrapper IRunnable threads start through by default; it can be set only once.
  \param pUserWrapper  The wrapper.
*/
// 0x831FE508
void Thread::SetGlobalRunnableClassUserWrapper(RunnableClassUserWrapper pUserWrapper)
{
    if (sGlobalRunnableClassUserWrapper != NULL)
    {
        EAT_ASSERT(false); // Already set.
    }
    else
        sGlobalRunnableClassUserWrapper = pUserWrapper;
}

/**
  \brief Constructs a Thread that refers to no thread.
*/
// 0x831FE530
Thread::Thread()
{
    mThreadData.mpData = NULL;
}

/**
  \brief Constructs a Thread that refers to the same thread as t, which must have been started
         (its data is referenced without a NULL check).
  \param t  The Thread to copy.
*/
// 0x831FFBB0
Thread::Thread(const Thread &t)
: mThreadData(t.mThreadData)
{
    mThreadData.mpData->AddRef();
}

/**
  \brief Makes this Thread refer to the same thread as t, which must have been started. The data
         of the thread this object referred to before is not released.
  \param t  The Thread to copy.
  \return   This Thread.
*/
// 0x831FFBE0
Thread &Thread::operator=(const Thread &t)
{
    mThreadData = t.mThreadData;
    mThreadData.mpData->AddRef();

    return *this;
}

/**
  \brief Releases this object's reference to the thread's data; the thread itself goes on.
*/
// 0x832016B0
Thread::~Thread()
{
    if (mThreadData.mpData)
        mThreadData.mpData->Release();
}

} // namespace Thread
} // namespace EA

/**
  \brief The function a thread started by Thread::Begin(RunnableFunction, ...) runs: runs the user
         function (through the user wrapper, if any) with the thread's status and handle set.
  \param pContext  The thread's EAThreadDynamicData.
  \return          The user function's return value.
*/
// 0x832016F0
static unsigned int __stdcall RunnableFunctionInternal(void *pContext)
{
    // The data was written by the thread that called Begin.
    __lwsync();

    EAThreadDynamicData *const pTDD = (EAThreadDynamicData *)pContext;
    const EA::Thread::RunnableFunction pFunction = (EA::Thread::RunnableFunction)pTDD->mpStartContext[0];
    void *const pCallContext = pTDD->mpStartContext[1];

    // GetThreadId returns this handle for this thread (Begin's handle, not a duplicated one).
    EA::Thread::SetCurrentThreadHandle(pTDD->mpStartContext[2], false);
    pTDD->mnStatus = EA::Thread::Thread::kStatusRunning;

    if (pTDD->mpBeginThreadUserWrapper)
    {
        const EA::Thread::RunnableFunctionUserWrapper pWrapperFunction =
            (EA::Thread::RunnableFunctionUserWrapper)pTDD->mpBeginThreadUserWrapper;
        pTDD->mnReturnValue = pWrapperFunction(pFunction, pCallContext);
    }
    else
        pTDD->mnReturnValue = pFunction(pCallContext);

    const unsigned int nReturnValue = (unsigned int)pTDD->mnReturnValue;
    EA::Thread::SetCurrentThreadHandle(NULL, false);
    pTDD->mnStatus = EA::Thread::Thread::kStatusEnded;
    pTDD->Release(); // The thread's reference (see Begin).

    return nReturnValue;
}

namespace EA {
namespace Thread {

/**
  \brief Starts a thread that runs pFunction(pContext). The thread is created suspended and runs
         once its name, priority and processor are set.
  \param pFunction          The function the thread runs.
  \param pContext           Passed to pFunction.
  \param pTP                How to create the thread; NULL for the defaults.
  \param pUserWrapper       A function to run pFunction through, or NULL.
  \return                   The new thread's id (handle), or kThreadIdInvalid if it could not be
                            created.
*/
// 0x832017F0
ThreadId Thread::Begin(RunnableFunction pFunction, void *pContext, const ThreadParameters *pTP,
                       RunnableFunctionUserWrapper pUserWrapper)
{
    if (mThreadData.mpData)
        mThreadData.mpData->Release(); // This object's reference to the thread it started before.

    // User-supplied stacks are not supported.
    EAT_ASSERT(!pTP || (pTP->mpStack == NULL));

    mThreadData.mpData = new(AllocateThreadDynamicData()) EAThreadDynamicData;
    mThreadData.mpData->AddRef(); // For this object; released by its destructor or next Begin.
    mThreadData.mpData->AddRef(); // For the thread; released by RunnableFunctionInternal.
    mThreadData.mpData->mhThread = kThreadIdInvalid;
    mThreadData.mpData->mpStartContext[0] = pFunction;
    mThreadData.mpData->mpStartContext[1] = pContext;
    mThreadData.mpData->mpBeginThreadUserWrapper = pUserWrapper;

    const unsigned int nStackSize = pTP ? (unsigned int)pTP->mnStackSize : 0;
    mThreadData.mpData->mhThread = (HANDLE)_beginthreadex(NULL, nStackSize, RunnableFunctionInternal, mThreadData.mpData,
                                                          CREATE_SUSPENDED, &mThreadData.mpData->mnThreadId);

    if (mThreadData.mpData->mhThread)
    {
        if (pTP)
            SetName(pTP->mpName);
        mThreadData.mpData->mpStartContext[2] = mThreadData.mpData->mhThread; // The thread's own handle.

        if (pTP && (pTP->mnPriority != kThreadPriorityDefault))
            SetPriority(pTP->mnPriority);

        // A thread without a processor of its own gets the default processor, or else the next one in
        // turn; an explicit processor equal to the last one handed out moves the turn on past it.
        int nProcessor;

        if (pTP && (pTP->mnProcessor >= 0))
        {
            nProcessor = pTP->mnProcessor;

            if (nProcessor == nLastProcessor)
                ++nLastProcessor;
        }
        else
        {
            nProcessor = sDefaultProcessor;

            if (nProcessor < 0)
                nProcessor = ++nLastProcessor;
        }

        SetProcessor(nProcessor);

        ResumeThread(mThreadData.mpData->mhThread);
        return mThreadData.mpData->mhThread;
    }

    // The thread could not be created: drop both references.
    mThreadData.mpData->Release();
    mThreadData.mpData->Release();
    mThreadData.mpData = NULL;

    return kThreadIdInvalid;
}

} // namespace Thread
} // namespace EA

/**
  \brief The function a thread started by Thread::Begin(IRunnable *, ...) runs: calls the object's
         Run (through the user wrapper, if any) with the thread's status and handle set.
  \param pContext  The thread's EAThreadDynamicData.
  \return          Run's return value.
*/
// 0x83201B00
static unsigned int __stdcall RunnableObjectInternal(void *pContext)
{
    // The data was written by the thread that called Begin.
    __lwsync();

    EAThreadDynamicData *const pTDD = (EAThreadDynamicData *)pContext;
    EA::Thread::IRunnable *const pRunnable = (EA::Thread::IRunnable *)pTDD->mpStartContext[0];
    void *const pCallContext = pTDD->mpStartContext[1];

    // GetThreadId returns this handle for this thread (Begin's handle, not a duplicated one).
    EA::Thread::SetCurrentThreadHandle(pTDD->mpStartContext[2], false);
    pTDD->mnStatus = EA::Thread::Thread::kStatusRunning;

    if (pTDD->mpBeginThreadUserWrapper)
    {
        const EA::Thread::RunnableClassUserWrapper pWrapperClass =
            (EA::Thread::RunnableClassUserWrapper)pTDD->mpBeginThreadUserWrapper;
        pTDD->mnReturnValue = pWrapperClass(pRunnable, pCallContext);
    }
    else
        pTDD->mnReturnValue = pRunnable->Run(pCallContext);

    const unsigned int nReturnValue = (unsigned int)pTDD->mnReturnValue;
    EA::Thread::SetCurrentThreadHandle(NULL, false);
    pTDD->mnStatus = EA::Thread::Thread::kStatusEnded;
    pTDD->Release(); // The thread's reference (see Begin).

    return nReturnValue;
}

namespace EA {
namespace Thread {

/**
  \brief Starts a thread that runs pRunnable->Run(pContext). The thread is created suspended and
         runs once its name, priority and processor are set.
  \param pRunnable          The object whose Run the thread calls.
  \param pContext           Passed to Run.
  \param pTP                How to create the thread; NULL for the defaults.
  \param pUserWrapper       A function to run pRunnable through, or NULL.
  \return                   The new thread's id (handle), or kThreadIdInvalid if it could not be
                            created.
*/
// 0x83201BF8
ThreadId Thread::Begin(IRunnable *pRunnable, void *pContext, const ThreadParameters *pTP,
                       RunnableClassUserWrapper pUserWrapper)
{
    if (mThreadData.mpData)
        mThreadData.mpData->Release(); // This object's reference to the thread it started before.

    // User-supplied stacks are not supported.
    EAT_ASSERT(!pTP || (pTP->mpStack == NULL));

    mThreadData.mpData = new(AllocateThreadDynamicData()) EAThreadDynamicData;
    mThreadData.mpData->AddRef(); // For this object; released by its destructor or next Begin.
    mThreadData.mpData->AddRef(); // For the thread; released by RunnableObjectInternal.
    mThreadData.mpData->mhThread = kThreadIdInvalid;
    mThreadData.mpData->mpStartContext[0] = pRunnable;
    mThreadData.mpData->mpStartContext[1] = pContext;
    mThreadData.mpData->mpBeginThreadUserWrapper = pUserWrapper;

    const unsigned int nStackSize = pTP ? (unsigned int)pTP->mnStackSize : 0;
    mThreadData.mpData->mhThread = (HANDLE)_beginthreadex(NULL, nStackSize, RunnableObjectInternal, mThreadData.mpData,
                                                          CREATE_SUSPENDED, &mThreadData.mpData->mnThreadId);

    if (mThreadData.mpData->mhThread)
    {
        if (pTP)
            SetName(pTP->mpName);
        mThreadData.mpData->mpStartContext[2] = mThreadData.mpData->mhThread; // The thread's own handle.

        if (pTP && (pTP->mnPriority != kThreadPriorityDefault))
            SetPriority(pTP->mnPriority);

        // A thread without a processor of its own gets the default processor, or else the next one in
        // turn; an explicit processor equal to the last one handed out moves the turn on past it.
        int nProcessor;

        if (pTP && (pTP->mnProcessor >= 0))
        {
            nProcessor = pTP->mnProcessor;

            if (nProcessor == nLastProcessor)
                ++nLastProcessor;
        }
        else
        {
            nProcessor = sDefaultProcessor;

            if (nProcessor < 0)
                nProcessor = ++nLastProcessor;
        }

        SetProcessor(nProcessor);

        ResumeThread(mThreadData.mpData->mhThread);
        return mThreadData.mpData->mhThread;
    }

    // The thread could not be created: drop both references.
    mThreadData.mpData->Release();
    mThreadData.mpData->Release();
    mThreadData.mpData = NULL;

    return kThreadIdInvalid;
}

/**
  \brief Waits for the thread to end. If this object has not been begun yet, first waits (until the
         timeout) for another thread to begin it, then waits for that thread to end without getting
         its return value.
  \param timeoutAbsolute     Until when to wait (GetThreadTime), kTimeoutNone to wait as long as it
                             takes, kTimeoutImmediate to only check.
  \param pThreadReturnValue  Receives the thread's return value if it has ended; may be NULL.
  \return                    kStatusEnded if the thread ended, kStatusRunning on timeout,
                             kStatusNone if it was not begun.
*/
// 0x831FFC10
Thread::Status Thread::WaitForEnd(const ThreadTime &timeoutAbsolute, intptr_t *pThreadReturnValue)
{
    // mThreadData is written by the thread that calls Begin.
    __lwsync();

    if (mThreadData.mpData)
    {
        if (mThreadData.mpData->mhThread) // If the thread has not been found ended yet...
        {
            // A thread waiting for its own end would wait forever.
            EAT_ASSERT(mThreadData.mpData->mhThread != EA::Thread::GetThreadId());

            // Catches relative times passed by mistake (absolute times start at 10000, see GetThreadTime).
            EAT_ASSERT((timeoutAbsolute == kTimeoutImmediate) || (timeoutAbsolute > 10000));

            DWORD timeoutRelative;

            if ((timeoutAbsolute == kTimeoutNone) || (timeoutAbsolute == kTimeoutImmediate))
                timeoutRelative = timeoutAbsolute; // The same values as INFINITE and 0.
            else
            {
                const ThreadTime timeCurrent = GetThreadTime();
                timeoutRelative = (timeoutAbsolute > timeCurrent) ? (DWORD)(timeoutAbsolute - timeCurrent) : 0;
            }

            // Catches a timeout that wrapped around.
            EAT_ASSERT((timeoutRelative == INFINITE) || (timeoutRelative < 100000000));

            if (WaitForSingleObject(mThreadData.mpData->mhThread, timeoutRelative) == WAIT_TIMEOUT)
                return kStatusRunning;

            // The thread has ended: its handle is closed now rather than when the data is freed.
            CloseHandle(mThreadData.mpData->mhThread);
            mThreadData.mpData->mhThread = kThreadIdInvalid;
            mThreadData.mpData->mnStatus = kStatusEnded;
        }

        if (pThreadReturnValue)
        {
            __lwsync(); // mnReturnValue is written by the thread.
            *pThreadReturnValue = mThreadData.mpData->mnReturnValue;
        }

        return kStatusEnded;
    }

    // Not begun yet: another thread may be about to begin it, so wait (until the timeout) for it to
    // be begun, then for its end.
    while ((!mThreadData.mpData || !mThreadData.mpData->mhThread) && (GetThreadTime() < timeoutAbsolute))
    {
        ThreadSleep(1);
        __lwsync();
    }

    if (mThreadData.mpData)
        return WaitForEnd(timeoutAbsolute); // pThreadReturnValue is not passed on.

    return kStatusNone;
}

/**
  \brief Gets the thread's status without waiting; an ended thread's handle is closed.
  \param pThreadReturnValue  Receives the thread's return value if it has ended; may be NULL.
  \return                    kStatusRunning, kStatusEnded, or kStatusNone if it was not begun.
*/
// 0x831FE540
Thread::Status Thread::GetStatus(intptr_t *pThreadReturnValue) const
{
    // mThreadData is written by the thread that calls Begin.
    __lwsync();

    if (mThreadData.mpData)
    {
        if (mThreadData.mpData->mhThread) // If the thread has not been found ended yet...
        {
            DWORD dwExitStatus;

            // A thread that returns STILL_ACTIVE (259) is taken to be running.
            if (GetExitCodeThread(mThreadData.mpData->mhThread, &dwExitStatus))
            {
                if (dwExitStatus == STILL_ACTIVE)
                    return kStatusRunning;

                CloseHandle(mThreadData.mpData->mhThread);
                mThreadData.mpData->mhThread = kThreadIdInvalid;
            }
        }

        if (pThreadReturnValue)
            *pThreadReturnValue = mThreadData.mpData->mnReturnValue;
        mThreadData.mpData->mnStatus = kStatusEnded;
        return kStatusEnded;
    }

    return kStatusNone;
}

/**
  \brief Returns the thread's id.
  \return  Its handle, or kThreadIdInvalid if it was not begun.
*/
// 0x831FE600
ThreadId Thread::GetId() const
{
    if (mThreadData.mpData)
        return mThreadData.mpData->mhThread;
    return kThreadIdInvalid;
}

/**
  \brief Returns the thread's priority.
  \return  The priority, or kThreadPriorityUnknown if it was not begun.
*/
// 0x831FE620
int Thread::GetPriority() const
{
    if (mThreadData.mpData)
        return ::GetThreadPriority(mThreadData.mpData->mhThread); // The Win32 function, not EA::Thread::GetThreadPriority.
    return kThreadPriorityUnknown;
}

/**
  \brief Sets the thread's priority.
  \param nPriority  Any priority except kThreadPriorityUnknown.
  \return           Whether it was set (false if the thread was not begun).
*/
// 0x831FE640
bool Thread::SetPriority(int nPriority)
{
    EAT_ASSERT(nPriority != kThreadPriorityUnknown);

    if (mThreadData.mpData)
        return ::SetThreadPriority(mThreadData.mpData->mhThread, nPriority) != FALSE;
    return false;
}

/**
  \brief Sets the hardware thread the thread runs on; ignored if it was not begun.
  \param nProcessor  A processor index, taken modulo 6 (the hardware threads); negative values
                     (kProcessorDefault, kProcessorAny) mean processor 0.
*/
// 0x831FE6B8
void Thread::SetProcessor(int nProcessor)
{
    if (mThreadData.mpData)
    {
        if (nProcessor < 0)
            nProcessor = 0;
#if defined(EA_PLATFORM_XENON)
        XSetThreadProcessor(mThreadData.mpData->mhThread, (unsigned int)nProcessor % 6); // 6 hardware threads (3 cores, 2 threads each)
#else
        // Desktop Windows: a scheduling hint only (see SetThreadProcessor in eathread_pc.cpp).
        SYSTEM_INFO systemInfo;
        GetSystemInfo(&systemInfo);
        SetThreadIdealProcessor(mThreadData.mpData->mhThread, (DWORD)nProcessor % (systemInfo.dwNumberOfProcessors ? systemInfo.dwNumberOfProcessors : 1));
#endif
    }
}

/**
  \brief Wakes the thread from an alertable sleep or wait (ThreadSleep, WaitForEnd) by queuing an
         empty APC to it; ignored if it was not begun or has been found ended.
*/
// 0x831FFDB8
void Thread::Wake()
{
    // 0x831FE700: `Thread::Wake'::`2'::ThreadWake::Empty
    struct ThreadWake { static void WINAPI Empty(ULONG_PTR) { } };

    if (mThreadData.mpData && mThreadData.mpData->mhThread)
        QueueUserAPC(ThreadWake::Empty, mThreadData.mpData->mhThread, 0);
}

/**
  \brief Returns the thread's name.
  \return  The name, or "" if it was not begun.
*/
// 0x831FE708
const char *Thread::GetName() const
{
    if (mThreadData.mpData)
        return mThreadData.mpData->mName;
    return "";
}

/**
  \brief Sets the thread's name (truncated to EATHREAD_NAME_SIZE - 1 characters) and, while the
         thread runs, passes it on to the debugger; ignored if the thread was not begun.
  \param pName  The name; NULL is ignored.
*/
// 0x831FE730
void Thread::SetName(const char *pName)
{
    if (mThreadData.mpData && pName)
    {
        strncpy(mThreadData.mpData->mName, pName, EATHREAD_NAME_SIZE);
        mThreadData.mpData->mName[EATHREAD_NAME_SIZE - 1] = 0;

        if (mThreadData.mpData->mhThread)
        {
            // The debugger names the thread when it sees this exception; without a debugger it is
            // dismissed here.
            ThreadNameInfo threadNameInfo;
            threadNameInfo.dwType = kThreadNameInfoType;
            threadNameInfo.lpName = mThreadData.mpData->mName;
            threadNameInfo.dwThreadId = mThreadData.mpData->mnThreadId;
            threadNameInfo.dwFlags = 0;

            __try
            {
                RaiseException(kExceptionSetThreadName, 0, sizeof(threadNameInfo) / sizeof(ULONG_PTR),
                               (ULONG_PTR *)&threadNameInfo);
            }
            __except (EXCEPTION_CONTINUE_EXECUTION)
            {
            }

#if defined(SK8_PC)
            // PC: also the Windows thread description, which minidumps, the hang watchdog's thread
            // list and debuggers attached later show (the exception above reaches a debugger only
            // when one is attached at that moment).
            typedef HRESULT(WINAPI * SetThreadDescriptionFn)(HANDLE, PCWSTR);
            static SetThreadDescriptionFn setDescription =
                (SetThreadDescriptionFn)GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "SetThreadDescription");
            if (setDescription)
            {
                wchar_t wide[EATHREAD_NAME_SIZE];
                MultiByteToWideChar(CP_UTF8, 0, mThreadData.mpData->mName, -1, wide, EATHREAD_NAME_SIZE);
                setDescription((HANDLE)mThreadData.mpData->mhThread, wide);
            }
#endif
        }
    }
}

} // namespace Thread
} // namespace EA
