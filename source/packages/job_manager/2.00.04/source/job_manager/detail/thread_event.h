// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ThreadEvent: a manual-reset Win32 event threads sleep on until another thread wakes them all.
///
/// The library shipped without debug info, so this file was rebuilt from the binary (the class has
/// no Skate 1 or Skate 2 PDB type: its layout is the one handle the code uses, names are
/// reconstructions; header name and directory follow detail/thread_event.cpp, UNPROVEN).

#ifndef JOB_MANAGER_DETAIL_THREAD_EVENT_H
#define JOB_MANAGER_DETAIL_THREAD_EVENT_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>
#include "job_manager/allocator.h"

namespace EA {
namespace Jobs {
namespace Detail {

/// A Win32 event that sleeping job threads wait on (Sleep) and that WakeAll pulses; made from the
/// job allocator (JobScheduler::Initialize news one).
class ThreadEvent
{
public:
    // ThreadEvents come from the job allocator.
    // 0x8311EDF0
    static void *operator new(unsigned int size) { return GetAllocator().Alloc(size, "EA::Jobs::Detail::ThreadEvent", EA::Allocator::MEM_TEMP, 16, 0); }
    // 0x8311EE48
    static void operator delete(void *ptr) { if (ptr != NULL) GetAllocator().Free(ptr, 0); }

    ThreadEvent();
    ~ThreadEvent();

    void WakeAll();
    void Sleep(unsigned int timeoutMs);

private:
    void *mEvent; // The event's HANDLE.
};

} // namespace Detail
} // namespace Jobs
} // namespace EA

#endif // JOB_MANAGER_DETAIL_THREAD_EVENT_H
