// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Job thread ids: an EAThread thread id widened to the 64-bit id the job manager reports.
///
/// The library shipped without debug info, so this file was rebuilt from the binary (the two inline
/// functions the map places in BB_runtime.job_manager.obj; header named by the Skate 1 PDB file
/// lists, emitted between job_instance_handle.h's and job_thread_handle.h's inlines).

#ifndef JOB_MANAGER_JOB_THREAD_ID_H
#define JOB_MANAGER_JOB_THREAD_ID_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eathread/eathread.h"

namespace EA {
namespace Jobs {

/**
  \brief Widens an EAThread thread id to a job thread id.
  \param threadId  The EAThread id (EA::Thread::ThreadId).
  \return          The id zero-extended to 64 bits.
*/
// 0x8311E6E8
inline unsigned __int64 ToJobThreadId(void *threadId)
{
    return (unsigned __int64)(uintptr_t)threadId;
}

/**
  \brief The job thread id of the calling thread.
*/
// 0x8311E6F0
inline unsigned __int64 GetJobThreadId()
{
    return ToJobThreadId(EA::Thread::GetThreadId());
}

} // namespace Jobs
} // namespace EA

#endif // JOB_MANAGER_JOB_THREAD_ID_H
