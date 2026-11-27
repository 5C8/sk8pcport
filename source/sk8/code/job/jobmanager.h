// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Game job manager: owns the EA::Jobs job scheduler, loads job code and records job profiles.

#ifndef JOB_JOBMANAGER_H
#define JOB_JOBMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/fixed_map.h"
#include "EASTL/fixed_string.h"
#include "EASTL/fixed_vector.h"
#include "eathread/eathread_futex.h"
#include "job_manager/entry_point.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "xcore/impl/assert.h"
#include "job_manager/job_scheduler.h"
#include "rw/core/xml/writer.h"
#include "job/jobloader.h"
#line 21
namespace EA {
namespace Jobs {

class JobScheduler;

} // namespace Jobs
} // namespace EA

namespace Sk8 {
namespace Job {

class cJobCodeHandle;

} // namespace Job
} // namespace Sk8

namespace rw {
namespace core {
namespace xml {

class Writer;

} // namespace xml
} // namespace core
} // namespace rw

namespace Sk8 {
namespace Job {

/// The game's job manager: creates the EA::Jobs::JobScheduler with its job threads (Init), loads and
/// unloads job code, and while a profile capture is enabled records the scheduler's job metrics and
/// the profile events of each thread, which DumpProfile writes out as XML.
class cJobManager
{
public:
    enum
    {
        MAX_PROFILING_JOBS = 1000,
        MAX_THREADS = 10,
        MAX_EVENT_NAME = 128,
    };

    typedef eastl::fixed_string<char,128,1,eastl::allocator> EventNameStr;
    /// One recorded profile event: the profiled scope's name, enter/leave/marker, and its tick.
    struct EventInfo
    {
        eastl::fixed_string<char,128,1,eastl::allocator> name;
        Profile::Event type;
        unsigned int tick;
    };

    /// Orders recorded events by tick.
    struct SortEventInfo
    {
        // 0x82A8A068
        bool operator()(const cJobManager::EventInfo &e1, const cJobManager::EventInfo &e2)
        {
            return e1.tick < e2.tick;
        }
    };

    typedef eastl::fixed_vector<cJobManager::EventInfo,3000,1,eastl::allocator> EventInfoVector;
    typedef eastl::fixed_map<unsigned __int64,char const *,10,1,eastl::less<unsigned __int64>,eastl::allocator> ThreadNameMap;
    typedef eastl::fixed_vector<EA::Jobs::JobMetrics,1000,1,eastl::allocator> ProfiledJobs;
private:
    EA::Jobs::JobScheduler *mJobScheduler;
    EA::Thread::Futex mProfileFutex;
    eastl::fixed_map<unsigned __int64,char const *,10,1,eastl::less<unsigned __int64>,eastl::allocator> mThreadNames;
    eastl::fixed_vector<EA::Jobs::JobMetrics,1000,1,eastl::allocator> mProfiledJobs;
    eastl::fixed_vector<cJobManager::EventInfo,3000,1,eastl::allocator> mProfiledEvents;
    volatile bool mProfiling;
    int mProfilerFrame;
    unsigned int mProfileStart;
    unsigned int mProfileEnd;

public:
    cJobManager();

    virtual ~cJobManager();

    void Init();

    void Purge();

    cJobCodeHandle *LoadJobCode(void (*codeptr)(unsigned int, unsigned int, unsigned int, unsigned int), const char *jobName);

    cJobCodeHandle *LoadJobCode(const char *fileName);

    void UnLoadJobCode(cJobCodeHandle *jobCodeHandle);

    // 0x82BE9248
    bool IsJoSchedulerInited()
    {
        return mJobScheduler != 0;
    }

    // 0x8283DD20
    // (#line: the original header has this one-line body on line 51, the line its assert reports.)
#line 51
    EA::Jobs::JobScheduler &GetJobScheduler() { XCORE_ASSERT(mJobScheduler); return *mJobScheduler; }

    void EnableCapture(bool enable);

    void DumpProfile(rw::core::xml::Writer &writer, unsigned int startTick, unsigned int stopTick);

protected:
    static void JobSchedulerProfilerCallback(const EA::Jobs::JobMetrics *jm, int numJobMetrics, void *context);

    void WriteProfile(rw::core::xml::Writer &writer, unsigned __int64 id, const char *name);
};

} // namespace Job
} // namespace Sk8

#endif // JOB_JOBMANAGER_H
