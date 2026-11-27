// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Job: a job object with its entry point, parameters, dependencies and events, for job trees.

#ifndef JOB_MANAGER_JOB_H
#define JOB_MANAGER_JOB_H

#if defined _MSC_VER
    #pragma once
#endif

#include "entry_point.h"
#include "allocator.h"
#include "detail/bucket_list_node.h"
#include "eaassert/eaassert.h"

namespace EA {
namespace Jobs {

class JobScheduler;

/// A job built up as an object: its entry point and parameters, the jobs it depends on and the events it
/// fires; JobScheduler::AddTree adds a whole tree of them (walking it with the PrivateVisit bread crumbs).
class Job
{
public:
    enum
    {
        MAX_NAME_SIZE = 16,
        MAX_NUM_PARAMS = 4,
    };

    // Jobs come from the job allocator.
    static void *operator new(unsigned int, void *p) { return p; } // 0x83CCE3E8
    static void *operator new(unsigned int size) { return GetAllocator().Alloc(size, "EA::Jobs::Job", EA::Allocator::MEM_TEMP, 16, 0); }
    static void *operator new[](unsigned int);
    static void operator delete(void *ptr) { if (ptr != NULL) GetAllocator().Free(ptr, 0); }
    static void operator delete[](void *);

private:
    Job(const Job &);

public:
    Job(const char *name = NULL);
    ~Job();

    // Building the tree: DependsOn(job, when) makes this job wait until job begins or ends (and lists
    // this job among job's dependents); AddEvent adds an event fired when this job begins or ends.
    // Then the job is enabled and waited on.
    void Clear();
    void DependsOn(Job *, Event::When);
    void AddEvent(const Event &, Event::When);
    void Enable();
    void GetEnabler(unsigned int *&, unsigned int &) const;
    void WaitOn(WaitOnControl (*)(void *), void *, int) const;
    void SleepOn() const;
    bool IsDone() const;

    // The jobs this job depends on (DependsOn) and the jobs that depend on it (added by their
    // DependsOn calls).
    Job *GetDependency(int) const;
    int GetNumDependencies() const;
    Job *GetDependent(int) const;
    int GetNumDependents() const;

    // The entry point: the job's code and its scheduling settings. The setters change the job's own
    // copy of the entry point.
    const EntryPoint &GetEntryPoint() const;
    void SetEntryPoint(EntryPoint entryPoint) { mEntryPoint = entryPoint; }

    // The entry point's settings, one by one.
    const char *GetName() const;
    JobPriority GetPriority() const;
    JobAffinity GetAffinity() const;
    JobEnvironment GetEnvironment() const;
    bool GetBreakOnEntry() const;
    EntryPoint::KernelSwap GetKernelSwap() const;
    EntryPoint::CodeRecycle GetCodeRecycle() const;

    void SetCode(EntryPoint::LocalJob function) { mEntryPoint.SetCode(function); }
    void SetName(const char *name) { mEntryPoint.SetName(name); }
    void SetAffinity(JobAffinity affinity) { mEntryPoint.SetAffinity(affinity); }
    void SetPriority(JobPriority priority) { mEntryPoint.SetPriority(priority); }
    void SetCode(JobEnvironment environment, const void *code, int codeSize) { mEntryPoint.SetCode(environment, code, codeSize); } // 0x83CCE3F0
    void SetKernelSwap(EntryPoint::KernelSwap);
    void SetCodeRecycle(EntryPoint::CodeRecycle);
    void SetBreakOnEntry(bool);
    bool GetAllowSleepOn() const { return mEntryPoint.GetAllowSleepOn(); } // 0x83CCE3F8
    void SetAllowSleepOn(bool allowSleepOn) { mEntryPoint.SetAllowSleepOn(allowSleepOn); } // 0x83CCE400

    // The parameters the entry point is called with.
    void SetParams(unsigned int, unsigned int, unsigned int, unsigned int);
    void SetParam(int idx, unsigned int value) { EA_ASSERT(idx >= 0 && idx < MAX_NUM_PARAMS); mParams[idx] = value; }
    unsigned int GetParam(int) const;
    const unsigned int *GetParams() const;

    void SetData(void *, unsigned int);
    void *GetData() const;
    unsigned int GetDataSize() const;

    /// How far JobScheduler::AddTree's walk has got with a job.
    enum PrivateVisitorBreadCrumb
    {
        VISIT_NOT_INITIALIZED = 0,
        VISIT_ADD_JOB_NOT_READY = 1,
        VISIT_SUBMIT_EVENTS_AND_DEPS = 2,
        VISIT_ENABLE_IF_ZERO_DEPS = 3,
    };

    // 0x8311E668
    Job::PrivateVisitorBreadCrumb GetCrumb() const { return mBreadCrumb; }
    bool PrivateVisit(Job::PrivateVisitorBreadCrumb, JobScheduler &);

    const JobInstanceHandle &GetJobInstanceHandle() const;

    /// A job this job depends on, and when the dependency is met (when that job begins or ends).
    struct Dependency
    {
        Job *mJob;
        Event::When mTrigger;

        // 0x8311E680
        Dependency(Job &job, Event::When trigger) : mJob(&job), mTrigger(trigger) {}
        // 0x8311E670
        Dependency() : mJob(NULL) {}
    };

    typedef Detail::BucketListNode<Job::Dependency,10> Dependencies;
    typedef Detail::BucketListNode<Job *,6> Dependents;
    typedef Detail::BucketListNode<Event,10> Events;

private:
    Job &operator=(const Job &);

    Detail::BucketListNode<Job::Dependency,10> mDependencies;
    Detail::BucketListNode<Job *,6> mDependents;
    Detail::BucketListNode<Event,10> mEvents[2];    // by Event::When: fired when the job begins, ends
    EntryPoint mEntryPoint;
    unsigned int mParams[4];
    JobInstanceHandle mJobInstanceHandle;
    Job::PrivateVisitorBreadCrumb mBreadCrumb;
};

} // namespace Jobs
} // namespace EA

#endif // JOB_MANAGER_JOB_H
