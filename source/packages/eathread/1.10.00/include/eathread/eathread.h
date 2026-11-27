// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EAThread base definitions: thread ids, thread time and timeouts, priorities and processors,
/// the functions that act on the current thread, and the assertion hook of the library.
///
/// This is the Xbox 360 configuration, which uses the Windows implementation (source/pc): a
/// ThreadId is a thread HANDLE, a SysThreadId the thread's DWORD id, and times are in
/// milliseconds.

#ifndef EATHREAD_EATHREAD_H
#define EATHREAD_EATHREAD_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>
#include <limits.h>

///////////////////////////////////////////////////////////////////////
// Assertions
///////////////////////////////////////////////////////////////////////

/// EAT_ASSERT_ENABLED: whether EAT_ASSERT checks anything. On in this build: the EAThread library
/// linked into the game is a debug-opt build, and its asserts are in the binary.
#ifndef EAT_ASSERT_ENABLED
    #define EAT_ASSERT_ENABLED 1
#endif

/// EAT_ASSERT: if expression is false, reports it through EA::Thread::AssertionFailure. The text
/// passed is the expression exactly as written (the binary has e.g. "IsLocked()").
/// A plain if, not wrapped in do { } while (0): the compiler inlines a call that sits in a loop more
/// readily, and with the do-while wrapper it inlined AssertionFailure into every assert, where the
/// binary calls it except in real loops (EAThread unit test, misc39). Like any bare if, it must not
/// be the body of an if that has an else: brace it there.
#if EAT_ASSERT_ENABLED
    #define EAT_ASSERT(expression) if (!(expression)) EA::Thread::AssertionFailure(#expression)
#else
    #define EAT_ASSERT(expression)
#endif

#if defined(SK8_PC)
/// PC debug aid (SK8_LOCK_TRACE=1, port/platform/locktrace.cpp): Mutex and Futex report waits,
/// acquisitions and releases with the caller's return address. NULL (no cost but the test) unless
/// the platform layer installs it.
enum { kEAThreadLockWait = 0, kEAThreadLockAcquired = 1, kEAThreadLockReleased = 2, kEAThreadLockDestroyed = 3 };
extern "C" void (*gEAThreadLockTraceHook)(int event, const void *lock, void *returnAddress);
#define EAT_LOCK_TRACE(event, lock) \
    if (gEAThreadLockTraceHook) gEAThreadLockTraceHook((event), (lock), __builtin_return_address(0))
#else
#define EAT_LOCK_TRACE(event, lock)
#endif

namespace EA {
namespace Thread {

///////////////////////////////////////////////////////////////////////
// Types and constants
///////////////////////////////////////////////////////////////////////

/// Thread scheduling policies, as the Posix standard defines them (plus cooperative).
enum Scheduling
{
    kSchedulingFIFO     =  1, ///< No time slicing: a thread runs until it blocks or a higher-priority thread is ready.
    kSchedulingRR       =  2, ///< Round robin: threads of the same priority take turns.
    kSchedulingSporadic =  4, ///< Sporadic server scheduling.
    kSchedulingTS       =  8, ///< Time sharing.
    kSchedulingCoop     = 16  ///< Cooperative: threads run until they yield.
};

/// ThreadId: identifies a thread to the EAThread API. On Microsoft platforms it is the thread's
/// HANDLE, so it can be passed to the system threading functions directly.
typedef void *ThreadId;

const ThreadId kThreadIdInvalid = ThreadId(0);           ///< No thread.
const ThreadId kThreadIdCurrent = ThreadId(INT_MAX);     ///< The calling thread.
const ThreadId kThreadIdAny     = ThreadId(INT_MAX - 1); ///< No thread in particular.

/// SysThreadId: the operating system's own thread id. Microsoft platforms identify a thread
/// either by HANDLE (ThreadId) or by DWORD id; some system functions take the latter.
typedef unsigned int SysThreadId;

const SysThreadId kSysThreadIdInvalid = SysThreadId(0);  ///< No thread.

/// ThreadTime: a time in milliseconds. Timeouts taken by the EAThread waiting functions are
/// absolute times (see GetThreadTime and ConvertRelativeTime).
typedef unsigned int ThreadTime;

const ThreadTime kTimeoutImmediate = 0;                  ///< Do not wait: try once and return.
const ThreadTime kTimeoutNone      = UINT_MAX;           ///< Wait for as long as it takes.

/// Thread priorities. EAThread maps them to the platform's priorities; a valid platform priority
/// may lie outside [kThreadPriorityMin, kThreadPriorityMax].
const int kThreadPriorityUnknown = INT_MIN;              ///< Invalid or unknown priority.
const int kThreadPriorityMin     = -128;                 ///< Lowest priority enumerated by EAThread.
const int kThreadPriorityDefault = 0;                    ///< Normal priority.
const int kThreadPriorityMax     = 127;                  ///< Highest priority enumerated by EAThread.

/// Processor choices besides a processor index.
const int kProcessorDefault = -1;                        ///< The platform's default processor.
const int kProcessorAny     = -2;                        ///< Any processor; the system may move the thread.

///////////////////////////////////////////////////////////////////////
// Current thread
///////////////////////////////////////////////////////////////////////

/**
  \brief Gets the id of the calling thread.
  \return  The thread's HANDLE; it stays valid for as long as the thread runs.
*/
ThreadId GetThreadId();

/**
  \brief Gets the operating system thread id (the DWORD id) of a thread.
  \param id  The thread, as a ThreadId (HANDLE).
  \return    The thread's system id, or 0 when id is not a valid thread handle.
*/
SysThreadId GetSysThreadId(ThreadId id);

/**
  \brief Gets the priority of the calling thread.
  \return  The priority; never kThreadPriorityUnknown, as the calling thread's priority is known.
*/
int GetThreadPriority();

/**
  \brief Sets the priority of the calling thread.
  \param nPriority  Any priority except kThreadPriorityUnknown (kThreadPriorityDefault is normal).
  \return           Whether the priority was set.
*/
bool SetThreadPriority(int nPriority);

/**
  \brief Sets the processor the calling thread runs on.
  \param nProcessor  A processor index; an index past the processor count wraps around, and a
                     negative value (kProcessorDefault, kProcessorAny) means processor 0 here.
                     The change takes effect by the next scheduling event at the latest.
*/
void SetThreadProcessor(int nProcessor);

/**
  \brief Puts the calling thread to sleep.
  \param timeRelative  How long to sleep, relative to now (not an absolute time as the waiting
                       functions take). The time is a hint; kTimeoutImmediate only yields to other
                       ready threads.
*/
void ThreadSleep(const ThreadTime &timeRelative = kTimeoutImmediate);

/**
  \brief Ends the calling thread. Only for threads started through EAThread.
  \param threadReturnValue  The value Thread::WaitForEnd and Thread::GetStatus report.
*/
void ThreadEnd(intptr_t threadReturnValue);

/**
  \brief Gets the current absolute time, as the timeouts of the waiting functions are given.
  \return  The time in milliseconds.
*/
ThreadTime GetThreadTime();

/**
  \brief Converts a time relative to now into the absolute time the waiting functions take.
  \param timeRelative  Milliseconds from now.
  \return              The absolute time.
*/
inline ThreadTime ConvertRelativeTime(const ThreadTime &timeRelative)
{
    return GetThreadTime() + timeRelative;
}

///////////////////////////////////////////////////////////////////////
// Assertion failures
///////////////////////////////////////////////////////////////////////

/// A function that receives EAThread's assertion failures: the failed expression and the context
/// given to SetAssertionFailureFunction.
typedef void (*AssertionFailureFunction)(const char *pExpression, void *pContext);

/**
  \brief Routes EAThread's assertion failures to the application's assertion system.
  \param pAssertionFailureFunction  The function to call, or NULL for the default report.
  \param pContext                   Passed to the function with each failure.
*/
void SetAssertionFailureFunction(AssertionFailureFunction pAssertionFailureFunction, void *pContext);

/**
  \brief Reports an assertion failure: through the function set with SetAssertionFailureFunction
         if there is one, else to the debug output followed by a break into the debugger.
  \param pExpression  The text of the failed expression.
*/
void AssertionFailure(const char *pExpression);

} // namespace Thread
} // namespace EA

#endif // EATHREAD_EATHREAD_H
