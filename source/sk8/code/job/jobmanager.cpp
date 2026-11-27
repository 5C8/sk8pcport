// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cJobManager: creates the job scheduler and its job threads, and loads and unloads job code.

#include "jobmanager.h"

#include "jobloader.h"
#include "job_manager/job_scheduler.h"
#include "rw/core/stdc/string.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/fileloader.h"

#include <xtl.h>

namespace Sk8 {
namespace Job {

// (#line: the functions sit on the lines of the original file; the asserts report lines 37, 47, 141,
// 160, 170, 171, 182 and 183.)

/// Creates the manager with no scheduler (Init creates it) and profiling off.
// 0x82A8EB00
cJobManager::cJobManager()
#line 21
{
    mJobScheduler = NULL;
    mProfilerFrame = 0;
    mProfiling = false;
}

/// The scheduler must have been destroyed (Purge) before.
// 0x82A8E298
cJobManager::~cJobManager()
#line 36
{
    XCORE_ASSERT(mJobScheduler == 0);
}

/**
  \brief Creates the job scheduler with three job threads, on hardware threads 5, 1 and 3, and hooks
         up the job profiling.
*/
// 0x82A8F258
void cJobManager::Init()
#line 46
{
    XCORE_ASSERT(mJobScheduler== 0);

    mJobScheduler = new EA::Jobs::JobScheduler;

    EA::Jobs::JobThreadHandle jth0;
    EA::Jobs::JobThreadHandle jth1;
    EA::Jobs::JobThreadHandle jth2;

    mJobScheduler->Initialize(128, 0);

    // The thread on hardware thread 5 runs jobs of any affinity; the one on hardware thread 1 only
    // jobs with affinity 0, the one on hardware thread 3 only jobs with affinity 2.
    EA::Jobs::JobThreadParameters jp;
    jp.processor = 5;
    jth0 = mJobScheduler->AddThread(jp);

    EA::Jobs::JobThreadParameters jp1;
    jp1.processor = 1;
    jp1.affinity = EA::Jobs::JOB_AFFINITY_0;
    jth1 = mJobScheduler->AddThread(jp1);

    EA::Jobs::JobThreadParameters jp2;
    jp2.processor = 3;
    jp2.affinity = EA::Jobs::JOB_AFFINITY_2;
    jth2 = mJobScheduler->AddThread(jp2);

    mJobScheduler->SetProfilingCallback(JobSchedulerProfilerCallback);
    mJobScheduler->SetProfilingContext(this);

    // The names the profile dump gives the threads' jobs.
    mThreadNames[jth0.GetId()] = "HWT5";
    mThreadNames[jth1.GetId()] = "HWT1";
    mThreadNames[jth2.GetId()] = "HWT3";
}

/// Destroys the job scheduler (it must exist) and forgets the thread names.
// 0x82A8C8F8
void cJobManager::Purge()
#line 140
{
    XCORE_ASSERT(mJobScheduler != 0);
    mJobScheduler->Destroy();
    delete mJobScheduler;
    mJobScheduler = NULL;
    mThreadNames.clear();
}

/**
  \brief Loads a job from its DLL, jobs\<fileName>_job_na_zd.dll.
  \param fileName  The job's name.
  \return          The loaded job's code handle (UnLoadJobCode frees it).
*/
// 0x82A8AA68
cJobCodeHandle *cJobManager::LoadJobCode(const char *fileName)
#line 159
{
    XCORE_ASSERT((int)strlen( fileName ) < xcore::kMaxFilenameSize);

    char fullFileName[xcore::kMaxFilenameSize];
    char pathBuffer[xcore::kMaxFilenameSize];

    rw::core::stdc::Sprintf(pathBuffer, "%s%s%s", "jobs\\", fileName, "_job_na_zd.dll");
    xcore::ConvertSlashes(pathBuffer, fullFileName);

    cJobCodeHandle *jobCode =
        new (kMemCategory_JobManager, "JobProfile", EA::Allocator::MEM_PERM) cJobCodeHandle(fullFileName, fileName);
    XCORE_ASSERT(jobCode);
    XCORE_ASSERT(jobCode->IsLoaded());
    return jobCode;
}

/**
  \brief Makes a code handle for a job function linked into the game.
  \param codeptr  The job function.
  \param jobName  The job's name.
  \return         The job's code handle (UnLoadJobCode frees it).
*/
// 0x82A8A110
cJobCodeHandle *cJobManager::LoadJobCode(void (*codeptr)(unsigned int, unsigned int, unsigned int, unsigned int), const char *jobName)
#line 179
{
    cJobCodeHandle *jobCode =
        new (kMemCategory_JobManager, "JobProfile", EA::Allocator::MEM_PERM) cJobCodeHandle(codeptr, jobName);
    XCORE_ASSERT(jobCode);
    XCORE_ASSERT(jobCode->IsLoaded());
    return jobCode;
}

/// Frees a code handle LoadJobCode returned (and its DLL).
// 0x82A8A200
void cJobManager::UnLoadJobCode(cJobCodeHandle *jobCodeHandle)
#line 191
{
    delete jobCodeHandle;
}

} // namespace Job
} // namespace Sk8
