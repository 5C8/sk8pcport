// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JobThread: one CPU thread of the local backend, running ready jobs until it is asked to end.
///
/// The library shipped without debug info, so this file was rebuilt from the binary (layout from the
/// code, 40 bytes as Skate It's job_manager 2.02.00; names from Skate It / the Skate 2 PDB where the
/// member still does the same thing).

#ifndef JOB_MANAGER_LOCAL_BACKEND_LOCAL_JOB_THREAD_H
#define JOB_MANAGER_LOCAL_BACKEND_LOCAL_JOB_THREAD_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>
#include "eathread/eathread_thread.h"
#include "job_manager/allocator.h"
#include "job_manager/job_thread_parameters.h"

namespace EA {
namespace Jobs {
namespace LocalBackend {

class LocalBackend;

/// A slot of LocalBackend's fixed thread table: an EAThread thread that asks its backend for one job
/// at a time (RunSingleJob) and naps on the backend's thread event when there is none.
class JobThread : public EA::Thread::IRunnable
{
    LocalBackend *mBackend;         // The backend whose jobs the thread runs (set by Start).
    bool mNotInUse;                 // The slot is free: no thread started, or it has ended.
    bool mEndRequested;             // Run returns at the next job boundary.
    EA::Thread::Thread mHandle;
    JobThreadParameters mJtp;

public:
    static void *operator new(unsigned int, void *);
    static void *operator new(unsigned int);
    static void *operator new[](unsigned int);
    // 0x83121BD8
    static void operator delete(void *ptr) { if (ptr != NULL) GetAllocator().Free(ptr, 0); }
    static void operator delete[](void *);

private:
    JobThread(const JobThread &);

public:
    JobThread();

    // 0x8311F730: ~JobThread is the compiler's (it only destroys mHandle; a user-declared one also
    // stores JobThread's vtable first, which the binary's does not).

    // 0x8311ED70
    bool NotInUse() const { return mNotInUse; }

    void Start(const JobThreadParameters &jtp, LocalBackend &backend);
    void RequestEnd();
    void WaitForEnd();

    // 0x8311ED78: the EAThread id of the running thread.
    void *GetId() const { return mHandle.GetId(); }

    JobThreadParameters GetParameters() const;

private:
    virtual int Run(void *context);

    JobThread &operator=(const JobThread &);
};

} // namespace LocalBackend
} // namespace Jobs
} // namespace EA

#endif // JOB_MANAGER_LOCAL_BACKEND_LOCAL_JOB_THREAD_H
