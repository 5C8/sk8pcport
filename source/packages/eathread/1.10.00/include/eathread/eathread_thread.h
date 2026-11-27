// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EA::Thread::Thread, the thread class, its start parameters, and the per-thread data of the
/// Windows implementation that the Xbox 360 uses (eathread_thread_pc.cpp).
///
/// Declarations moved here by inc1 from source/pc/eathread_thread_pc.h
/// (no Skate 1 module lists that file; 40+ list this one).

#ifndef EATHREAD_EATHREAD_THREAD_H
#define EATHREAD_EATHREAD_THREAD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eathread/eathread.h"
#include "eathread/eathread_atomic.h"

#include <stddef.h>

/// EATHREAD_NAME_SIZE: the size of a thread's name buffer, terminator included.
#ifndef EATHREAD_NAME_SIZE
    #define EATHREAD_NAME_SIZE 32
#endif

/**
  \brief The state of a thread started by EA::Thread::Thread.

  It is shared by the Thread objects that refer to the thread and by the thread itself, and freed
  when the last of them releases it (mnRefCount). The library keeps a few of them in a static
  pool; the rest are allocated.
*/
struct EAThreadDynamicData
{
    EAThreadDynamicData();
   ~EAThreadDynamicData();

    /// Adds a reference.
    void AddRef();

    /// Removes a reference; the last one frees the data.
    void Release();

    EA::Thread::ThreadId       mhThread;                 ///< The thread's HANDLE, NULL before it starts.
    unsigned int               mnThreadId;               ///< The thread's system id (EA::Thread::SysThreadId).
    int                        mnStatus;                 ///< EA::Thread::Thread::Status.
    intptr_t                   mnReturnValue;            ///< What the thread function returned.
    void                      *mpStartContext[3];        ///< The function (or IRunnable), its context, and the thread's HANDLE.
    void                      *mpBeginThreadUserWrapper; ///< The RunnableFunctionUserWrapper or RunnableClassUserWrapper to start through, if any.
    EA::Thread::AtomicInt<int> mnRefCount;               ///< References held by Thread objects and by the running thread.
    char                       mName[EATHREAD_NAME_SIZE];///< The thread's name (for debugging).
};

/// The platform data a Thread object holds: the shared state of the thread it refers to (NULL
/// until it begins one).
struct EAThreadData
{
    EAThreadDynamicData *mpData;
};

namespace EA {
namespace Thread {

struct IRunnable;

/// The function a thread runs, with the context given to Thread::Begin; its return value is the
/// thread's.
typedef intptr_t (*RunnableFunction)(void *pContext);

/// A function that runs a RunnableFunction on behalf of the thread (to wrap it in exception
/// handling, profiling and the like): it must call defaultRunnableFunction(pContext) and return
/// its value.
typedef intptr_t (*RunnableFunctionUserWrapper)(RunnableFunction defaultRunnableFunction, void *pContext);

/// The same for a thread that runs an IRunnable: it must call defaultRunnableClass->Run(pContext)
/// and return its value.
typedef intptr_t (*RunnableClassUserWrapper)(IRunnable *defaultRunnableClass, void *pContext);

/**
  \brief How a thread is to be created; passed to Thread::Begin.
*/
struct ThreadParameters
{
    void       *mpStack;     ///< Memory for the stack; must be NULL here (the system allocates it).
    size_t      mnStackSize; ///< Stack size in bytes; 0 for the default.
    int         mnPriority;  ///< Priority (kThreadPriorityDefault leaves it as created).
    int         mnProcessor; ///< Processor index, or kProcessorDefault / kProcessorAny.
    bool        mbSuspended; ///< Whether to leave the thread suspended (not read here: Begin always starts it).
    const char *mpName;      ///< Name for debugging; copied by Begin.

    /// Default parameters: no stack given, default size, priority and processor, not suspended,
    /// name "".
    ThreadParameters();
};

/**
  \brief A thread of execution.

  A Thread object starts a thread (Begin) and refers to it until the object is destroyed or
  begins another one; the thread itself goes on independently of the object. Copies refer to the
  same thread.
*/
class Thread
{
public:
    enum Status
    {
        kStatusNone,    ///< The thread has not been started.
        kStatusRunning, ///< The thread is running.
        kStatusEnded    ///< The thread has ended.
    };

    Thread();

    /// Refers to the same thread as t.
    Thread(const Thread &t);

    /// Releases the thread's data; does not end the thread.
   ~Thread();

    /// Refers to the same thread as t.
    Thread &operator=(const Thread &t);

    /// The function wrapper new function threads start through by default (NULL for none).
    static RunnableFunctionUserWrapper GetGlobalRunnableFunctionUserWrapper();

    /// Sets the default function wrapper; it can be set only once.
    static void SetGlobalRunnableFunctionUserWrapper(RunnableFunctionUserWrapper pUserWrapper);

    /// The wrapper new IRunnable threads start through by default (NULL for none).
    static RunnableClassUserWrapper GetGlobalRunnableClassUserWrapper();

    /// Sets the default IRunnable wrapper; it can be set only once.
    static void SetGlobalRunnableClassUserWrapper(RunnableClassUserWrapper pUserWrapper);

    /**
      \brief Starts a thread that runs pFunction(pContext).
      \param pFunction          The function the thread runs.
      \param pContext           Passed to pFunction.
      \param pThreadParameters  How to create the thread; NULL for the defaults.
      \param pUserWrapper       A function to run pFunction through, or NULL.
      \return                   The new thread's id, or kThreadIdInvalid when it could not be
                                created.
    */
    ThreadId Begin(RunnableFunction pFunction, void *pContext = NULL, const ThreadParameters *pThreadParameters = NULL,
                   RunnableFunctionUserWrapper pUserWrapper = GetGlobalRunnableFunctionUserWrapper());

    /**
      \brief Starts a thread that runs pRunnable->Run(pContext).
      \param pRunnable          The object whose Run the thread calls.
      \param pContext           Passed to Run.
      \param pThreadParameters  How to create the thread; NULL for the defaults.
      \param pUserWrapper       A function to run pRunnable through, or NULL.
      \return                   The new thread's id, or kThreadIdInvalid when it could not be
                                created.
    */
    ThreadId Begin(IRunnable *pRunnable, void *pContext = NULL, const ThreadParameters *pThreadParameters = NULL,
                   RunnableClassUserWrapper pUserWrapper = GetGlobalRunnableClassUserWrapper());

    /**
      \brief Waits for the thread to end. A thread must not wait for itself.
      \param timeoutAbsolute     Until when to wait (an absolute time), kTimeoutNone to wait as
                                 long as it takes, kTimeoutImmediate to only check.
      \param pThreadReturnValue  Receives the thread's return value if it has ended; may be NULL.
      \return                    kStatusEnded if the thread ended, kStatusRunning on timeout,
                                 kStatusNone if it was never started.
    */
    Status WaitForEnd(const ThreadTime &timeoutAbsolute = kTimeoutNone, intptr_t *pThreadReturnValue = NULL);

    /**
      \brief Gets the thread's status without waiting.
      \param pThreadReturnValue  Receives the thread's return value if it has ended; may be NULL.
      \return                    The status.
    */
    Status GetStatus(intptr_t *pThreadReturnValue = NULL) const;

    /// The thread's id, or kThreadIdInvalid if it has not been started.
    ThreadId GetId() const;

    /// The thread's priority, or kThreadPriorityUnknown if it has not been started.
    int GetPriority() const;

    /**
      \brief Sets the thread's priority.
      \param nPriority  Any priority except kThreadPriorityUnknown.
      \return           Whether the priority was set.
    */
    bool SetPriority(int nPriority);

    /**
      \brief Sets the processor the thread runs on (see SetThreadProcessor).
      \param nProcessor  A processor index; negative values mean processor 0 here.
    */
    void SetProcessor(int nProcessor);

    /// Wakes the thread if it is sleeping or waiting (alertably).
    void Wake();

    /// The thread's name ("" if it has not been started).
    const char *GetName() const;

    /// Sets the thread's name (truncated to EATHREAD_NAME_SIZE - 1 characters) and passes it on
    /// to the debugger; ignored if the thread has not been started.
    void SetName(const char *pName);

    /// Sets the processor threads started without a processor of their own run on.
    static void SetDefaultProcessor(int nProcessor)
        { sDefaultProcessor = nProcessor; }

    /// The processor threads started without a processor of their own run on.
    static int GetDefaultProcessor()
        { return sDefaultProcessor; }

    /// The platform-specific thread data (an EAThreadData).
    void *GetPlatformData()
        { return &mThreadData; }

protected:
    static RunnableFunctionUserWrapper sGlobalRunnableFunctionUserWrapper;
    static RunnableClassUserWrapper    sGlobalRunnableClassUserWrapper;
    static int                         sDefaultProcessor;
    EAThreadData                       mThreadData;
};

/// Creates and destroys Thread objects, in memory of their own or in memory the caller gives
/// (code in eathread_thread.cpp).
class ThreadFactory
{
public:
    static Thread *CreateThread();

    static void DestroyThread(Thread *pThread);

    static unsigned int GetThreadSize();

    static Thread *ConstructThread(void *pMemory);

    static void DestructThread(Thread *pThread);
};

/**
  \brief Something a Thread can run (Thread::Begin(IRunnable *, ...)): the thread calls Run with
         the context given to Begin, and Run's return value is the thread's.

  Its constructor is the compiler's (0x8311FA88: sets the vtable).
*/
struct IRunnable
{
    // 0x8311E690
    virtual ~IRunnable() { }

    /// The thread's work. \param pContext  The context given to Thread::Begin.
    virtual intptr_t Run(void *pContext = NULL) = 0;
};

} // namespace Thread
} // namespace EA

#endif // EATHREAD_EATHREAD_THREAD_H
