// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The debug graph: channels of timed samples drawn as lines on screen, the handles that own a channel, and a timer
/// that submits the time a scope took to a channel.

#ifndef DEBUG_DEBUGGRAPH_H
#define DEBUG_DEBUGGRAPH_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/containers/xvector.h"
#include "eathread/eathread_spinlock.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/containers/xdeque.h"
#include "xcore/containers/xfixed_string.h"
#include "xcore/containers/xstring.h"
#include "xcore/impl/colour.h"
#include "xcore/impl/thread.h"
#include "xcore/impl/util.h"

#include <winnt.h>
#include <xtl.h>

namespace Sk8 {
namespace Render {

class cFont;

} // namespace Render
} // namespace Sk8

namespace xcore {

struct tRect;

} // namespace xcore

namespace Sk8 {
namespace Debug {

/// One channel of the debug graph (192 bytes): a named, coloured series of (time, value) samples with its range,
/// last value and total, shown or hidden.
class Channel : public xcore::MemBase
{
    typedef xcore::xfixed_string<char,64,18,0,0> String;
    typedef eastl::pair<float,float> Sample;
    typedef xcore::xdeque<eastl::pair<float,float>,18,0> SampleBuffer;
    xcore::xfixed_string<char,64,18,0,0> mName;
    xcore::tRGBA mColour;
    xcore::tRGBA mAvgColour;
    xcore::xdeque<eastl::pair<float,float>,18,0> mSamples;
    float mMin;
    float mMax;
    float mLast;
    float mTotal;
    bool mShow;
    bool mDirty;

public:
    Channel(const char *name, xcore::tRGBA colour);

    void AddSample(float time, float value);

    void Reset();

    void UpdateRange();

    void Update(float beginTime);

    void GetMinMax(float &min, float &max);

    bool Render(const xcore::tRect &rect, float beginTime, float invTimeRange, float beginValue, float invValueRange, int textX, int textY, Sk8::Render::cFont *font);

    const char *GetName() const;

    xcore::tRGBA GetColour() const;

    void SetShow(bool show);

    bool GetShow() const;
};

/// Predicate that finds a channel handle by the channel's name.
struct FindChannel
{
private:
    const char *mName;

public:
    FindChannel(const char *name);

    bool operator()(void *const handle) const;
};

/// The debug graph (80 bytes, a SingletonHolder singleton): its channels (opaque handles), the time window it
/// shows, and whether it is drawn.
class Graph
{
    typedef void *Handle;
    typedef xcore::xvector<xcore::xstring<18,0>,18,0> ChannelNameCont;
    typedef xcore::xvector<void *,18,0> HandleCont;
public:
    static void *const INVALID_HANDLE;
private:
    // GraphMenu's constructor binds its Enable Graph item to &mEnabled.
    friend class GraphMenu;

    EA::Thread::SpinLock mLock;
    xcore::StopWatch mTimer;
    float mBeginTime;
    float mEndTime;
    xcore::xvector<void *,18,0> mHandles;
    bool mEnabled;

public:
    Graph();

    ~Graph();

    void *CreateChannel(const char *name, xcore::tRGBA colour);

    void DestroyChannel(void *handle);

    void ResetChannel(void *handle);

    void SubmitChannel(void *handle, float value);

    // 0x82F9A1C0
    void SetEnabled(bool enable)
    {
        mEnabled = enable;
    }

    bool GetEnabled() const;

    void EnableChannel(const char *name, bool enable);

    bool IsChannelEnabled(const char *name) const;

    void GetChannelNames(xcore::xvector<xcore::xstring<18,0>,18,0> &names) const;

    void Update();

    void Render();
};

/// Owner of a debug graph channel (4 bytes): a handle from Graph::CreateChannel, destroyed when the owner lets go
/// of it (Release, a new handle, or the destructor). Graph::INVALID_HANDLE when it owns none.
class GraphHandle
{
    void *mHandle;

    typedef SingletonHolder<Graph, DynamicMemorySingletonTypeTraits<Graph> > TheGraph;

public:
    GraphHandle(GraphHandle &);

    // 0x82AF46F8
    GraphHandle(void *handle = Graph::INVALID_HANDLE)
        : mHandle(Graph::INVALID_HANDLE)
    {
        Set(handle);
    }

    // 0x82AEE978
    ~GraphHandle()
    {
        Release();
    }

    // 0x82AF4768
    GraphHandle &operator=(void *rhs)
    {
        Set(rhs);
        return *this;
    }

    GraphHandle &operator=(GraphHandle &);

    /// Takes over a channel handle, destroying the channel owned so far.
    // 0x82AEEA00
    void Set(void *handle)
    {
        if (mHandle != handle)
        {
            Release();
            mHandle = handle;
        }
    }

    void Clear();

    /// Adds a sample to the owned channel (none: nothing).
    // 0x82AE21E0
    void Submit(float value)
    {
        if (mHandle != Graph::INVALID_HANDLE)
            TheGraph::Get().SubmitChannel(mHandle, value);
    }

    /// Destroys the owned channel.
    // 0x82AE2290
    void Release()
    {
        if (mHandle != Graph::INVALID_HANDLE)
        {
            TheGraph::Get().DestroyChannel(mHandle);
            mHandle = Graph::INVALID_HANDLE;
        }
    }
};

/// Times its scope in milliseconds and, when asked to, submits the time to a graph channel when it ends.
class GraphTimer
{
    GraphHandle &mHandle;
    xcore::StopWatch mTimer;
    bool mSubmit;

public:
    // 0x82FC42F0
    GraphTimer(GraphHandle &handle, bool submit)
        : mHandle(handle),
          mTimer(rw::core::timer::Stopwatch::UnitsMilliseconds),
          mSubmit(submit)
    {
        mTimer.Restart();
    }

    // 0x82FC61C0
    ~GraphTimer()
    {
        if (mSubmit)
            mHandle.Submit(mTimer.GetElapsedTimeFloat());
    }
};

Channel *ToChannel(void *handle);

} // namespace Debug
} // namespace Sk8

#endif // DEBUG_DEBUGGRAPH_H
