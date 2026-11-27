// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JobThreadHandle: forwards to the handle's scheduler backend (end, join, id, parameters).
///
/// The library shipped without debug info, so this file was rebuilt from the binary; the #line
/// directive puts the asserts on the binary's lines 15 and 22.

#include "job_manager/job_thread_handle.h"
#include "job_manager/detail/scheduler_backend.h"
#include "eaassert/eaassert.h"

namespace EA {
namespace Jobs {

#line 9
/**
  \brief Asks the thread to end after its current job.
*/
// 0x8311F1D0
void JobThreadHandle::RequestEnd()
{
    EA_ASSERT(0 != mSchedulerBackend);
    mSchedulerBackend->RequestEnd(*this);
}

// 0x8311F260: waits for the thread to end; the handle is null afterwards.
void JobThreadHandle::WaitForEnd()
{
    EA_ASSERT(0 != mSchedulerBackend);
    mSchedulerBackend->WaitForEnd(*this);
    mSchedulerBackend = 0;
    mHandle = 0;
}

// 0x8311F2F8
unsigned __int64 JobThreadHandle::GetId() const
{
    return mSchedulerBackend->GetThreadId(*this);
}

// 0x8311F318
JobThreadParameters JobThreadHandle::GetParameters() const
{
    return mSchedulerBackend->GetThreadParameters(*this);
}

} // namespace Jobs
} // namespace EA
