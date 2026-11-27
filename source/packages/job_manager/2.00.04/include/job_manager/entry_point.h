// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EntryPoint: a job's code and its scheduling settings.

#ifndef JOB_MANAGER_ENTRY_POINT_H
#define JOB_MANAGER_ENTRY_POINT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "job_affinity.h"
#include "job_environment.h"
#include "job_priority.h"
#include "eaassert/eaassert.h"

namespace EA {
namespace Allocator {
class ICoreAllocator;
} // namespace Allocator

namespace Jobs {

namespace Detail {
/// The job scheduler implementation behind JobScheduler (defined in the job_manager library only).
class SchedulerBackend;
} // namespace Detail

/// A job's code (a local function on this platform) and its scheduling settings.
class EntryPoint
{
public:
    enum
    {
        MAX_NAME_SIZE = 16,
    };

    enum KernelSwap
    {
        SWAP_OFF = 0,
        SWAP_ON = 1,
        SWAP_DEFAULT = 0,
    };

    enum CodeRecycle
    {
        CODE_RECYCLE_OFF = 0,
        CODE_RECYCLE_ON = 1,
        CODE_RECYCLE_DEFAULT = 1,
    };

    typedef void (*LocalJob)(unsigned int, unsigned int, unsigned int, unsigned int);

    // The inline getters, in the binary's emission order (0x8311E070 to 0x8311E098).
    JobEnvironment GetEnvironment() const { return mEnvironment; }      // 0x8311E070
    JobPriority GetPriority() const { return mPriority; }               // 0x8311E078
    JobAffinity GetAffinity() const { return mAffinity; }               // 0x8311E080
    bool GetBreakOnEntry() const { return mBreakOnEntry; }              // 0x8311E088
    bool GetAllowSleepOn() const { return mAllowSleepOn; }              // 0x8311E090

    // 0x8311E098 (asserts on entry_point.h line 65)
    LocalJob GetLocalJob() const
    {
        EA_ASSERT(JOB_ENVIRONMENT_LOCAL == mEnvironment);
        return mLocalJob;
    }

private:
    char mName[16];
    JobPriority mPriority;
    JobAffinity mAffinity;
    JobEnvironment mEnvironment;
    EntryPoint::KernelSwap mKernelSwap;
    EntryPoint::CodeRecycle mCodeRecycle;
    bool mBreakOnEntry;
    bool mAllowSleepOn;
    void (*mLocalJob)(unsigned int, unsigned int, unsigned int, unsigned int);

public:
    EntryPoint(void (*)(unsigned int, unsigned int, unsigned int, unsigned int));

    // The default constructor (the PDB has its __dflt_ctor_closure); every call in the binary passes
    // (0, 0, 0): ParallelForEach, cJobCodeHandle, DataSysMan.
    EntryPoint(JobEnvironment environment = JOB_ENVIRONMENT_DEFAULT, const void *code = 0, int codeSize = 0);

    bool IsNull() const
    {
        return mLocalJob == 0;
    }

    const char *GetName() const
    {
        return mName;
    }

    EntryPoint::KernelSwap GetKernelSwap() const;

    EntryPoint::CodeRecycle GetCodeRecycle() const;

    void SetCode(void (*)(unsigned int, unsigned int, unsigned int, unsigned int));

    void SetCode(JobEnvironment, const void *, int);

    void SetName(const char *);

    void SetAffinity(JobAffinity);

    void SetPriority(JobPriority);

    void SetKernelSwap(EntryPoint::KernelSwap);

    void SetCodeRecycle(EntryPoint::CodeRecycle);

    void SetBreakOnEntry(bool);

    void SetAllowSleepOn(bool b)
    {
        mAllowSleepOn = b;
    }

private:
    void SetDefaultSettings();
};

// SetAllocator / GetAllocator are declared in job_manager/allocator.h (bulk3: units such as rwbigfile
// and xcore_lib include this header without that one).

// BatchDivisionEnum is declared in job_util/batch_desc.h (bulk4: batch_desc.obj does not include this header).

} // namespace Jobs
} // namespace EA

// JobMetrics and JobInstanceHandle (with Event and WaitOnControl, which it uses) live in their own
// headers; included here, after EntryPoint, so that this header's includers keep seeing them.
#include "profiling.h"
#include "job_instance_handle.h"

#endif // JOB_MANAGER_ENTRY_POINT_H
