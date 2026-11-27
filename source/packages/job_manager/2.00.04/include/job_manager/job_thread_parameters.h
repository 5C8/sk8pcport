// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JobThreadParameters: how JobScheduler::AddThread creates a job thread.

#ifndef JOB_MANAGER_JOB_THREAD_PARAMETERS_H
#define JOB_MANAGER_JOB_THREAD_PARAMETERS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "entry_point.h"
#include "eathread/eathread_thread.h"   // EA::Thread::ThreadParameters

namespace EA {
namespace Jobs {

/// How JobScheduler::AddThread creates a job thread: the environment, the thread's stack size, priority
/// and processor, the affinity of the jobs it runs, and its name.
class JobThreadParameters
{
public:
    JobEnvironment environment;
    int stackSize;
    int priority;
    int processor;
    JobAffinity affinity;
    const char *ptrToName;

    /// EAThread's default stack size, priority and processor; a local job thread for any job.
    JobThreadParameters()
    {
        EA::Thread::ThreadParameters tp;

        stackSize = tp.mnStackSize;
        priority = tp.mnPriority;
        processor = tp.mnProcessor;
        affinity = JOB_AFFINITY_ANY;
        ptrToName = "Job Manager - Job Thread";
        environment = JOB_ENVIRONMENT_LOCAL;
    }
};

} // namespace Jobs
} // namespace EA

#endif // JOB_MANAGER_JOB_THREAD_PARAMETERS_H
