// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ThreadInfoNode: what the Juice thread manager knows about one game thread.

#ifndef THREADING_JUICETHREADINFONODE_H
#define THREADING_JUICETHREADINFONODE_H

#if defined _MSC_VER
    #pragma once
#endif

#include <xtl.h>

namespace Juice {

/// One thread watched by the Juice thread manager: its handle and ids, CPU, suspend count,
/// priority and Juice hook hits, with thread times reported in milliseconds relative to the first
/// thread time seen (mStartTimeZero).
class ThreadInfoNode
{
    static unsigned int mStartTimeZero;
    void *mHandle;
    unsigned int mThreadID;
    unsigned int mSuspendCount;
    unsigned int mPriority;
    int mCpuId;
    int mLastCpuId;
    bool mSentThreadName;
    bool mMarkedForDelete;
    unsigned int mHooksHit;

public:
    ThreadInfoNode();

    void *GetHandle();

    bool GetSentName();

    bool GetMarkForDelete();

    int GetCpuId();

    int GetLastCpuId();

    unsigned int GetCallStack(unsigned int *pArray, unsigned int count);

    unsigned int GetID();

    unsigned int GetOriginalID();

    unsigned int GetSuspendCount();

    unsigned int GetPriority();

    unsigned int GetStartTime();

    unsigned int GetEndTime();

    unsigned int GetExecutionTime();

    unsigned int GetExitCode();

    void GetTimes(unsigned int &start, unsigned int &end, unsigned int &execution);

    void UpdateInfo(const char *&name);

    void ReleaseHandle();

    void SetHandle(void *handle);

    void SetID(unsigned int id);

    void SetCpuId(int id);

    void SetLastCpuId(int id);

    void SetSuspendCount(unsigned int count);

    void SetSentName(bool sent);

    void SetMarkForDelete(bool del);

    unsigned int GetHookHits();

    void ThreadInfoUpdate();

    void HookHit();

private:
    static unsigned int ConvertThreadTimeToMS(_FILETIME fTime);
};

} // namespace Juice

#endif // THREADING_JUICETHREADINFONODE_H
