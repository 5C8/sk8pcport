// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ThreadInfoNode: one game thread watched by the Juice thread manager (handle, ids, CPU, times,
/// suspend count, priority, name and call stack through the Xbox debug monitor).

#include "threading/juicethreadinfonode.h"

#include "threading/juicethreadmanager.h"
#include "juicecore/juicedebugsystem.h"

#include <string.h>
#include <xtl.h>
#include <xbdm.h>

/// Walks a thread's stack from its saved context (defined in src\Error\juiceexceptionxenon.cpp,
/// which JuiceConsole's unity build compiled before this file; no header declares it).
unsigned int StoreCallStackPowerPC(_DM_THREADINFOEX info, _CONTEXT context, unsigned int *pArray, unsigned int nCount);

// Kernel (xboxkrnl) exports the XDK's public headers do not declare: keep the calling thread from
// being suspended while it is inside the debug monitor.
EXTERN_C VOID NTAPI KeEnterCriticalRegion(VOID);
EXTERN_C VOID NTAPI KeLeaveCriticalRegion(VOID);

namespace Juice {

/// Milliseconds per unit of a _SYSTEMTIME.
enum
{
    kMsPerSecond = 1000,
    kMsPerMinute = 60 * kMsPerSecond,
    kMsPerHour = 60 * kMsPerMinute,
    kMsPerDay = 24 * kMsPerHour
};

/// Longest thread name (with its terminator) the debug monitor reports that is passed on.
enum { kMaxThreadNameLength = 128 };

unsigned int ThreadInfoNode::mStartTimeZero;

/**
  \brief Creates an empty node (no thread; ReleaseHandle resets a node to the same state).
*/
// 0x837011F8
ThreadInfoNode::ThreadInfoNode()
{
    mHandle = NULL;
    mThreadID = 0;
    mHooksHit = 0;
    mCpuId = -1;
    mLastCpuId = -1;
    mSentThreadName = false;
    mMarkedForDelete = false;
    mHooksHit = 0;
}

/**
  \return  The thread's handle (the duplicate SetHandle made).
*/
// 0x83701268
void *ThreadInfoNode::GetHandle()
{
    return mHandle;
}

/**
  \return  The thread's id, or -1 once the node is marked for deletion.
*/
// 0x83701278
unsigned int ThreadInfoNode::GetID()
{
    if (mMarkedForDelete)
        return -1;
    return mThreadID;
}

/**
  \return  The thread's id, even when the node is marked for deletion.
*/
// 0x837012A0
unsigned int ThreadInfoNode::GetOriginalID()
{
    return mThreadID;
}

// 0x837012B0
unsigned int ThreadInfoNode::GetSuspendCount()
{
    return mSuspendCount;
}

// 0x837012C0
void ThreadInfoNode::SetSuspendCount(unsigned int count)
{
    mSuspendCount = count;
}

// 0x837012D8
unsigned int ThreadInfoNode::GetPriority()
{
    return mPriority;
}

// 0x837012E8
bool ThreadInfoNode::GetSentName()
{
    return mSentThreadName;
}

// 0x837012F8
void ThreadInfoNode::SetSentName(bool sent)
{
    mSentThreadName = sent;
}

// 0x83701310
bool ThreadInfoNode::GetMarkForDelete()
{
    return mMarkedForDelete;
}

// 0x83701320
void ThreadInfoNode::SetMarkForDelete(bool del)
{
    mMarkedForDelete = del;
}

/**
  \brief Keeps a duplicate of the thread's handle (so the thread object outlives the game's handle).
  \param handle  The thread's handle.
*/
// 0x83701338
void ThreadInfoNode::SetHandle(void *handle)
{
    DuplicateHandle(NULL, handle, NULL, &mHandle, 0, FALSE, 0);
}

/**
  \brief Counts one Juice hook hit by the thread.
*/
// 0x83701380
void ThreadInfoNode::HookHit()
{
    ++mHooksHit;
}

// 0x837013A0
unsigned int ThreadInfoNode::GetHookHits()
{
    return mHooksHit;
}

/**
  \brief Records the CPU the calling thread runs on (called on the thread itself).
*/
// 0x837013B0
void ThreadInfoNode::ThreadInfoUpdate()
{
    int cpu = -1;
    cpu = GetCurrentProcessorNumber();
    DebugSystem::WinPrint("JUICE SETTING Thread ID: %u on CPU %d\n", mThreadID, cpu);
    SetCpuId(cpu);
}

/**
  \brief Closes the duplicated handle, resets the node to its constructed state and tells the
         thread manager it watches one thread less.
*/
// 0x83701408
void ThreadInfoNode::ReleaseHandle()
{
    CloseHandle(mHandle);
    DebugSystem::WinPrint("JUICE Released %u\n", mThreadID);
    mHandle = NULL;
    mThreadID = 0;
    mHooksHit = 0;
    mCpuId = -1;
    mLastCpuId = -1;
    mSentThreadName = false;
    mMarkedForDelete = false;
    mHooksHit = 0;
    ThreadManager::Instance()->DecrementThreadCount();
}

// 0x837014C0
void ThreadInfoNode::SetID(unsigned int id)
{
    mThreadID = id;
}

/**
  \brief The thread's creation time; the first time asked for (here or in GetTimes) becomes the
         zero of all reported times.
  \return  Milliseconds since that zero.
*/
// 0x837014D8
unsigned int ThreadInfoNode::GetStartTime()
{
    unsigned int total = 0;
    _FILETIME start;
    _FILETIME end;
    _FILETIME user;
    _FILETIME kernel;

    GetThreadTimes(mHandle, &start, &end, &kernel, &user);
    total = ConvertThreadTimeToMS(start);
    if (mStartTimeZero == 0)
        mStartTimeZero = total;
    total -= mStartTimeZero;
    return total;
}

/**
  \return  The thread's exit time in milliseconds since the time zero (see GetStartTime).
*/
// 0x83701568
unsigned int ThreadInfoNode::GetEndTime()
{
    unsigned int total = 0;
    _FILETIME start;
    _FILETIME end;
    _FILETIME user;
    _FILETIME kernel;

    GetThreadTimes(mHandle, &start, &end, &kernel, &user);
    total = ConvertThreadTimeToMS(end);
    total -= mStartTimeZero;
    return total;
}

/**
  \return  The time the thread has executed (kernel plus user time) in milliseconds.
*/
// 0x837015D8
unsigned int ThreadInfoNode::GetExecutionTime()
{
    unsigned int total = 0;
    _FILETIME start;
    _FILETIME end;
    _FILETIME user;
    _FILETIME kernel;

    GetThreadTimes(mHandle, &start, &end, &kernel, &user);
    total = ConvertThreadTimeToMS(kernel);
    total += ConvertThreadTimeToMS(user);
    return total;
}

/**
  \brief GetStartTime, GetEndTime and GetExecutionTime from one GetThreadTimes call.
  \param start      Receives the creation time (milliseconds since the time zero, which it sets
                    when still unset).
  \param end        Receives the exit time (milliseconds since the time zero).
  \param execution  Receives the kernel plus user time in milliseconds.
*/
// 0x83701640
void ThreadInfoNode::GetTimes(unsigned int &start, unsigned int &end, unsigned int &execution)
{
    _FILETIME fend;
    _FILETIME user;
    _FILETIME kernel;
    _FILETIME fstart;

    GetThreadTimes(mHandle, &fstart, &fend, &kernel, &user);
    start = ConvertThreadTimeToMS(fstart);
    if (mStartTimeZero == 0)
        mStartTimeZero = start;
    start -= mStartTimeZero;
    end = ConvertThreadTimeToMS(fend);
    end -= mStartTimeZero;
    execution = ConvertThreadTimeToMS(kernel);
    execution += ConvertThreadTimeToMS(user);
}

/**
  \return  The thread's exit code (STILL_ACTIVE while it runs).
*/
// 0x83701740
unsigned int ThreadInfoNode::GetExitCode()
{
    unsigned long exitCode;
    GetExitCodeThread(mHandle, &exitCode);
    return exitCode;
}

// 0x83701778
int ThreadInfoNode::GetCpuId()
{
    return mCpuId;
}

// 0x83701788
void ThreadInfoNode::SetCpuId(int id)
{
    mCpuId = id;
}

// 0x837017A0
int ThreadInfoNode::GetLastCpuId()
{
    return mLastCpuId;
}

// 0x837017B0
void ThreadInfoNode::SetLastCpuId(int id)
{
    mLastCpuId = id;
}

/**
  \brief Converts a thread time to milliseconds through its calendar form, counting only the day
         of the month and the time of day (the year and month are dropped). Durations (kernel and
         user times) convert to 1 January 1601 plus the duration, so they come out whole up to a
         month; creation and exit times are only comparable within one month.
  \param fTime  The time (100 ns units).
  \return       Milliseconds.
*/
// 0x837017C8
unsigned int ThreadInfoNode::ConvertThreadTimeToMS(_FILETIME fTime)
{
    unsigned int msTotal = 0;
    _SYSTEMTIME sysTime;

    FileTimeToSystemTime(&fTime, &sysTime);
    msTotal += sysTime.wMilliseconds;
    msTotal += sysTime.wSecond * kMsPerSecond;
    msTotal += sysTime.wMinute * kMsPerMinute;
    msTotal += sysTime.wHour * kMsPerHour;
    msTotal += (sysTime.wDay - 1) * kMsPerDay;
    return msTotal;
}

/**
  \brief Reads the thread's name, suspend count and priority from the debug monitor (nothing once
         the node is marked for deletion).
  \param name  Receives the thread's name in the debug monitor's memory, or NULL when the thread
               has none, it is too long, or the thread cannot be read.
*/
// 0x83701880
void ThreadInfoNode::UpdateInfo(const char *&name)
{
    name = NULL;
    if (!mMarkedForDelete)
    {
        _DM_THREADINFOEX tempThreadInfo;
        memset(&tempThreadInfo, 0, sizeof(tempThreadInfo));
        tempThreadInfo.Size = sizeof(tempThreadInfo);

        KeEnterCriticalRegion();
        HRESULT r = DmGetThreadInfoEx(mThreadID, &tempThreadInfo);
        KeLeaveCriticalRegion();

        if (r == XBDM_NOERR)
        {
            if (tempThreadInfo.ThreadNameLength <= 0 || tempThreadInfo.ThreadNameLength > kMaxThreadNameLength)
                name = NULL;
            else
                name = tempThreadInfo.ThreadNameAddress;
            mSuspendCount = tempThreadInfo.SuspendCount;
            mPriority = tempThreadInfo.Priority;
        }
    }
}

/**
  \brief Captures the thread's call stack: pauses the thread, reads its context and walks its
         stack (not for the calling thread itself, nor once the node is marked for deletion).
  \param pArray  Receives the return addresses.
  \param count   Capacity of pArray.
  \return        Number of addresses written (0 when the stack was not walked).
*/
// 0x83701950
unsigned int ThreadInfoNode::GetCallStack(unsigned int *pArray, unsigned int count)
{
    unsigned int stackSize = 0;

    if (mThreadID != ThreadManager::Instance()->CurrentThreadID() && !mMarkedForDelete)
    {
        _DM_THREADINFOEX tempThreadInfo;
        tempThreadInfo.Size = sizeof(tempThreadInfo);
        DmGetThreadInfoEx(mThreadID, &tempThreadInfo);

        _CONTEXT context;
        context.ContextFlags = CONTEXT_CONTROL | CONTEXT_INTEGER;
        ThreadManager::Instance()->PauseThread(mThreadID);
        DmGetThreadContext(mThreadID, &context);
        stackSize = StoreCallStackPowerPC(tempThreadInfo, context, pArray, count);
        ThreadManager::Instance()->ContinueThread(mThreadID);
    }

    return stackSize;
}

} // namespace Juice
