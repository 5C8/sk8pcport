// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BaseProfiler: the base of the game's profilers (on-screen and XML capture).

#ifndef MAIN_BASEPROFILER_H
#define MAIN_BASEPROFILER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/string.h"
#include "interfaces/irenderobject.h"
#include "eathread/eathread_mutex.h"
#include "scaffold/profiling/impl/profileimpl.h"
#if defined(EA_PLATFORM_XENON)
#include "scaffold/profiling/impl/Xenon/counter.h"
#else
#include "scaffold/profiling/impl/PC/counter.h"
#endif
#include "scaffold/singletons/thefileloader.h"
#include "singletons/thejobmanager.h"
namespace Sk8 {
namespace Input {

class InputSK8;

} // namespace Input

/// A named profiler: an analyzer of each frame's profile events (Analyze, under its mutex) that can
/// draw itself (Draw), take pad input and capture a number of frames; derived profilers implement
/// the *Impl hooks.
class BaseProfiler : public Profile::Analyzer, public Render::IRenderObject
{
    EA::Thread::Mutex mMutex;
    eastl::basic_string<char,eastl::allocator> mName;
    bool mDraw;
    bool mSample;

public:
    BaseProfiler(const char *name, bool draw);

    virtual ~BaseProfiler();

    void Input(Input::InputSK8 *input);

    void StartCapture(int numframes);

    // 0x82BEC540
    void SetSampling(bool sample)
    {
        mSample = sample;
    }

    // 0x82BEC550
    const char *GetName() const
    {
        return mName.c_str();
    }

private:
    virtual void Analyze(const Profile::Queue<enum Profile::Event,Profile::Counter,Profile::Handle> &events);

    virtual void Draw();

protected:
    // 0x82BFAAD8
    virtual void AnalyzeImpl(const Profile::Queue<enum Profile::Event,Profile::Counter,Profile::Handle> &events)
    {
    }

    // 0x82BFAAE0
    virtual void DrawImpl()
    {
    }

    // 0x82BFAAE8
    virtual void InputImpl(Input::InputSK8 *input)
    {
    }

    // 0x82BFAAF0
    virtual void StartCaptureImpl(int numframes)
    {
    }
};

} // namespace Sk8

#endif // MAIN_BASEPROFILER_H
