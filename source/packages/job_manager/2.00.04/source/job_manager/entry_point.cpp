// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EntryPoint: a job's code and its scheduling settings (name, priority, affinity, environment).
///
/// The library shipped without debug info, so this file was rebuilt from the binary (names of
/// parameters and locals are reconstructions); the #line directives put SetCode's asserts on the
/// binary's lines 61 and 66.

#include "job_manager/entry_point.h"
#include "eaassert/eaassert.h"

namespace EA {
namespace Jobs {

/**
  \brief Resets the settings to their defaults: no name, default priority, any affinity.
*/
// 0x8311E120
void EntryPoint::SetDefaultSettings()
{
    mName[0] = 0;
    mPriority = JOB_PRIORITY_DEFAULT;
    mAffinity = JOB_AFFINITY_ANY;
    mCodeRecycle = CODE_RECYCLE_DEFAULT;
    mKernelSwap = SWAP_DEFAULT;
    mBreakOnEntry = false;
    mAllowSleepOn = false;
}

/**
  \brief Makes an entry point for code of an environment, with the default settings.
  \param env          The environment the code runs in.
  \param ptrToCode    The code (a LocalJob function for JOB_ENVIRONMENT_LOCAL).
  \param codeSize     The code size (0 for local code).
*/
// 0x83120978
EntryPoint::EntryPoint(JobEnvironment env, const void *ptrToCode, int codeSize)
    : mEnvironment(env), mLocalJob(0)
{
    SetDefaultSettings();
    SetCode(env, ptrToCode, codeSize);
}

/**
  \brief Makes an entry point for a local job function, with the default settings.
  \param function  The function the job runs.
*/
// 0x831209E0
EntryPoint::EntryPoint(LocalJob function)
    : mLocalJob(function)
{
    SetDefaultSettings();
    mEnvironment = JOB_ENVIRONMENT_LOCAL;
}

#line 49
/**
  \brief Sets the code to run and its environment.
  \param env          The environment; only JOB_ENVIRONMENT_LOCAL exists on this platform.
  \param ptrToCode    The code: a LocalJob function for local jobs.
  \param codeSize     The code size; must be 0 for local jobs.
*/
// 0x8311E150
void EntryPoint::SetCode(JobEnvironment env, const void *ptrToCode, int codeSize)
{
    mEnvironment = env;
    if (env == JOB_ENVIRONMENT_LOCAL)
    {
        EA_ASSERT(0 == codeSize);
        mLocalJob = (LocalJob)ptrToCode;
    }
    else
    {
        EA_FAIL_MSG("none"); // no other environment on this platform
    }
}

/**
  \brief Sets a local job function as the code.
  \param function  The function the job runs.
*/
// 0x8311E228
void EntryPoint::SetCode(LocalJob function)
{
    mLocalJob = function;
    mEnvironment = JOB_ENVIRONMENT_LOCAL;
}

/**
  \brief Sets the job's name (cut to MAX_NAME_SIZE - 1 characters; NULL clears it).
  \param name  The name.
*/
// 0x8311E238
void EntryPoint::SetName(const char *name)
{
    if (name != 0)
    {
        int i;
        for (i = 0; i < MAX_NAME_SIZE; ++i)
        {
            if (name[i] == 0)
                break;
            mName[i] = name[i];
        }
        if (i >= MAX_NAME_SIZE)
            i = MAX_NAME_SIZE - 1;
        mName[i] = 0;
    }
    else
    {
        mName[0] = 0;
    }
}

/**
  \brief Sets the job's priority.
  \param priority  The priority.
*/
// 0x8311E2F8
void EntryPoint::SetPriority(JobPriority priority)
{
    mPriority = priority;
}

/**
  \brief Sets the job's thread affinity.
  \param affinity  The affinity mask.
*/
// 0x8311E300
void EntryPoint::SetAffinity(JobAffinity affinity)
{
    mAffinity = affinity;
}

/**
  \brief Sets kernel swapping (an SPU setting; ignored on this platform).
*/
// 0x8311E308
void EntryPoint::SetKernelSwap(EntryPoint::KernelSwap)
{
}

/**
  \brief Sets code recycling (an SPU setting; ignored on this platform).
*/
// 0x8311E310
void EntryPoint::SetCodeRecycle(EntryPoint::CodeRecycle)
{
}

} // namespace Jobs
} // namespace EA
