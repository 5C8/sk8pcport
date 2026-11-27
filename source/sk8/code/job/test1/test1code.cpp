// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Job system smoke test: runs test1job once as a job on the cJobManager's scheduler and waits for it.

#include "job/jobmanager.h"
#include "job/jobloader.h"
#include "job_manager/job.h"
#include "job_manager/job_scheduler.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/print.h"

#include <stdarg.h>
#include <stdio.h>
#include <xtl.h>

// (#line: the functions sit on the lines of the original file; the asserts and spam messages of test1
// report lines 17, 20, 27, 33, 36 and 39.)

typedef SingletonHolder<Sk8::Job::cJobManager, DynamicMemorySingletonTypeTraits<Sk8::Job::cJobManager> > JobManagerHolder;

void test1job(unsigned int spuID, unsigned int data, unsigned int dataSize, unsigned int extraparams);

/**
  \brief Runs test1job once: creates a job for it, adds the job to the job manager's scheduler and
         waits until it is done.
*/
// 0x82A90010
void test1()
#line 16
{
    XCORE_SPAM("void test1()\n");

    EA::Jobs::Job *job = new EA::Jobs::Job;
    XCORE_ASSERT(job != 0);



    // The job's code is test1job itself, a function linked into the game (a local job), not code
    // loaded from a job DLL. The test releases neither the code handle nor the job.
    Sk8::Job::cJobCodeHandle *JobCode = JobManagerHolder::Get().LoadJobCode(test1job, "test1");
    XCORE_ASSERT(JobCode != 0);

    job->SetEntryPoint(JobCode->GetJobEntryPoint());
    job->SetData(NULL, 0);


    XCORE_SPAM("void test1() adding job\n");
    JobManagerHolder::Get().GetJobScheduler().AddJobs(job, 1);

    XCORE_SPAM("void test1() waiting for job to be done\n");
    job->WaitOn(NULL, NULL, -1);

    XCORE_SPAM("void test1() job is done\n");
}

/**
  \brief Formats a message printf-style and writes it to the debugger output (OutputDebugStringA).
  \param formatMessage  printf format of the message.
*/
// 0x82A8FF38
void JobPrint(const char *formatMessage, ...)
#line 46
{
    char buf[2048];
    va_list va;

    va_start(va, formatMessage);
    vsprintf(buf, formatMessage, va);
    OutputDebugStringA(buf);
}

/**
  \brief The test job: prints its parameters to the debugger output.
  \param spuID        Job parameter 0 (printed as the processor the job runs on).
  \param data         Job parameter 1 (printed in hex).
  \param dataSize     Job parameter 2.
  \param extraparams  Job parameter 3 (not used).
*/
// 0x82A8FFB0
void test1job(unsigned int spuID, unsigned int data, unsigned int dataSize, unsigned int extraparams)
#line 60
{
    JobPrint("void doJob() %d, %x, %d\n", spuID, data, dataSize);
    JobPrint("void doJob() done\n");
}
