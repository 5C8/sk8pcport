// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::InGameProfiler: the on-screen profiler.

#ifndef MAIN_INGAMEPROFILER_H
#define MAIN_INGAMEPROFILER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "baseprofiler.h"
#include "EASTL/fixed_vector.h"
#include "scaffold/profiling/impl/info.h"

namespace Sk8 {
namespace Input {

class InputSK8;

} // namespace Input

/// On-screen profiler (a BaseProfiler, 264 bytes): AnalyzeImpl builds a call tree from the recorded profile events
/// (mData: one ProfileData per profile handle; mStack: BuildData while walking the event queue), DrawImpl draws the
/// children of the current handle as a table (function, calls, inclusive and exclusive time, parent and total share, L2
/// misses) with the debug font, InputImpl moves the selected child (mSelHandle) and the current handle (mCurrHandle,
/// the "Root" handle at first) from four pad inputs.
class InGameProfiler : public BaseProfiler
{
    typedef eastl::fixed_vector<Profile::Handle,8,1,eastl::allocator> HandleVector;
public:
    /// Statistics of one profile handle: its call count, the total and the child total (Profile::Info) and the handles
    /// of the profiles it calls.
    struct ProfileData
    {
        Profile::Handle handle;
        unsigned int numCalls;
        Profile::Info total;
        Profile::Info childTotal;
        eastl::fixed_vector<Profile::Handle,8,1,eastl::allocator> children;
    };

    typedef eastl::vector<InGameProfiler::ProfileData,eastl::allocator> ProfileDataList;
    /// A ProfileData under construction with the first and last event of its range in the profile event queue.
    struct BuildData
    {
        InGameProfiler::ProfileData data;
        const Profile::Queue<enum Profile::Event,Profile::Counter,Profile::Handle>::EventData *start;
        const Profile::Queue<enum Profile::Event,Profile::Counter,Profile::Handle>::EventData *end;
    };

    typedef eastl::vector<InGameProfiler::BuildData,eastl::allocator> BuildDataStack;
private:
    eastl::vector<InGameProfiler::ProfileData,eastl::allocator> mData;
    eastl::vector<InGameProfiler::BuildData,eastl::allocator> mStack;
    Profile::Handle mRootHandle;
    eastl::fixed_vector<Profile::Handle,8,1,eastl::allocator> mPrevHandle;
    Profile::Handle mCurrHandle;
    Profile::Handle mSelHandle;

public:
    InGameProfiler(const char *name);

private:
    virtual void AnalyzeImpl(const Profile::Queue<enum Profile::Event,Profile::Counter,Profile::Handle> &events);

    virtual void DrawImpl();

    virtual void InputImpl(Input::InputSK8 *input);

    InGameProfiler::ProfileData *FindProfileData(const Profile::Handle &handle);

    void AddProfileData(const InGameProfiler::ProfileData &data);
};

} // namespace Sk8

#endif // MAIN_INGAMEPROFILER_H
