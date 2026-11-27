// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The profiler: scoped profile markers recording enter/leave events with counter samples into a
/// per-thread event queue, the manager that runs the frames, and the analyzer interface.

#ifndef SCAFFOLD_PROFILING_IMPL_PROFILEIMPL_H
#define SCAFFOLD_PROFILING_IMPL_PROFILEIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "handle.h"
#include "queue.h"
#if defined(EA_PLATFORM_XENON)
#include "scaffold/profiling/impl/Xenon/counter.h"
#else
#include "scaffold/profiling/impl/PC/counter.h"
#endif
#include "scaffold/core/memory/memcategories.h"
#include "eathread/eathread_rwmutex.h"

// The profile markers. The locals they declare are the PDB's (profileHandle/scopedProfiler for a
// function, handle_<name>/scopedProfiler_<name> for a named scope): in unoptimized code their
// names decide the stack layout. PROFILE_SCOPE_NAMED stands for a function marker inlined into
// another function, where __FUNCTION__ would name the caller.
#define PROFILE_FUNCTION() \
    Profile::Handle profileHandle(__FUNCTION__, __FILE__, __LINE__); \
    Profile::ScopedProfile scopedProfiler(profileHandle)
#define PROFILE_SCOPE(name) \
    Profile::Handle handle_##name(__FUNCTION__ "::" #name, __FILE__, __LINE__); \
    Profile::ScopedProfile scopedProfiler_##name(handle_##name)
#define PROFILE_SCOPE_NAMED(name) \
    Profile::Handle profileHandle(name, __FILE__, __LINE__); \
    Profile::ScopedProfile scopedProfiler(profileHandle)

namespace Profile {

class TraceRecorder;

/// The kinds of profile events: entering and leaving a profiled scope, and a marker.
enum Event
{
    Event_Enter = 0,
    Event_Leave = 1,
    Event_Marker = 2,
};

/// Receives each frame's events of a thread's queue (Manager::EndFrame).
class Analyzer
{
public:
    // 0x82BE9A60
    virtual ~Analyzer()
    {
    }

    virtual void Analyze(const Queue<enum Event,Counter,Handle> &) = 0;
};

/// A scoped read or write lock of an EA::Thread::RWMutex (declared only: no code in this build).
class AutoRWMutex
{
protected:
    EA::Thread::RWMutex &mMutex;

public:
    AutoRWMutex(EA::Thread::RWMutex &, EA::Thread::RWMutex::LockType);

    ~AutoRWMutex();
};

/// The profiler: records profile events into the calling thread's event queue (created on the
/// thread's first event) and runs the frames, handing each frame's events to an analyzer.
class Manager
{
public:
    // Enter and Leave are called out of line throughout the binary although they are inline here
    // (PDB lines 61/62 of this header): the game was linked with link-time code generation, which
    // inlined GetCurrentQueue and AddEvent into them first and then left the grown functions out
    // of line. A plain per-file compile inlines them into their callers instead.

    /// Records entering the scope of handle.
    // 0x82826220
    static void Enter(const Handle &handle)
    {
        GetCurrentQueue().AddEvent(Event_Enter, handle);
    }

    /// Records leaving the scope of handle.
    // 0x828263E0
    static void Leave(const Handle &handle)
    {
        GetCurrentQueue().AddEvent(Event_Leave, handle);
    }

    static void Marker(const Handle &);

    static void BeginFrame();

    static void EndFrame(Analyzer *analyzer);

private:
    /// The calling thread's event queue, made (and the thread's performance counters set up) on
    /// the thread's first call.
    // 0x8281C820
    static Queue<enum Event,Counter,Handle> &GetCurrentQueue()
    {
        static __declspec(thread) Queue<Event, Counter, Handle> *sEventQueue = NULL;

        if (sEventQueue == NULL)
        {
            sEventQueue = new (kMemCategory_Debug, "Profile::Manager::EventQueue", EA::Allocator::MEM_PERM)
                Queue<Event, Counter, Handle>;
            Counter::InitThread();
        }

        return *sEventQueue;
    }
};

/// Profiles a scope: records entering it when made and leaving it when destroyed (PROFILE_FUNCTION,
/// PROFILE_SCOPE).
class ScopedProfile
{
    Handle mHandle;

public:
    // 0x828265A0
    ScopedProfile(const Handle &handle)
        : mHandle(handle)
    {
        Manager::Enter(mHandle);
    }

    // 0x82826600
    ~ScopedProfile()
    {
        Manager::Leave(mHandle);
    }
};

/// A scope bound to a TraceRecorder (declared only: no code in this build).
class ScopedTraceRecorder
{
    TraceRecorder &mRecorder;

public:
    ScopedTraceRecorder(TraceRecorder &);

    ~ScopedTraceRecorder();
};

/// A trace recorder with an interval, a counter and a recording flag (declared only: no code in
/// this build).
class TraceRecorder
{
    int mInterval;
    int mCounter;
    bool mRecording;

public:
    TraceRecorder(int);

    void Enter();

    void Leave();
};

} // namespace Profile

extern const xcore::MemCategoryID kMemCategory_Debug;

#endif // SCAFFOLD_PROFILING_IMPL_PROFILEIMPL_H
