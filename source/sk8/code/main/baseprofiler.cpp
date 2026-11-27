// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BaseProfiler: registration with the scene graph and the locked entry points of a profiler.

#include "baseprofiler.h"

#include "render/renderman.h"

namespace Sk8 {

// Every entry point takes mMutex around its *Impl hook: Analyze runs on the profiled thread at the
// end of its frame, Draw on the render thread, Input and StartCapture on the thread that handles
// the pad, so the hooks of a derived profiler never run at the same time.
// Profile::Manager::EndFrame hands a thread's analyzer the events of the frame that just ended;
// SetSampling(false) makes the profiler skip frames. A profiler that draws is a render object of
// the scene graph (its Render::IRenderObject base) for as long as it lives.

/**
  \brief Constructs a named profiler and sets up the profiling counters of the calling thread.
  \param name  Name of the profiler.
  \param draw  Whether it draws itself: it is then added to the scene graph as a render object.
*/
// 0x82C093F8
BaseProfiler::BaseProfiler(const char *name, bool draw)
    : mName(name), mDraw(draw), mSample(true)
{
    if (draw)
    {
        Render::RenderMan::Get()->TemporaryGetSceneGraph().Add(this);
    }

    // The profiler is made on the thread it profiles.
    Profile::Counter::InitThread();
}

/// \brief Destroys the profiler, taking it out of the scene graph if it draws itself.
// 0x82BFAA00
BaseProfiler::~BaseProfiler()
{
    if (mDraw)
    {
        Render::RenderMan::Get()->TemporaryGetSceneGraph().Remove(this);
    }
}

/// \brief Passes pad input to the profiler (InputImpl), under its lock.
// 0x82BEDC00
void BaseProfiler::Input(Input::InputSK8 *input)
{
    EA::Thread::AutoMutex lock(mMutex);
    InputImpl(input);
}

/// \brief Starts capturing numframes frames (StartCaptureImpl), under the profiler's lock.
// 0x82BEDC68
void BaseProfiler::StartCapture(int numframes)
{
    EA::Thread::AutoMutex lock(mMutex);
    StartCaptureImpl(numframes);
}

/// \brief Profile::Analyzer hook: analyzes a frame's events (AnalyzeImpl) when sampling and the frame has any.
// 0x82BFAB08
void BaseProfiler::Analyze(const Profile::Queue<enum Profile::Event,Profile::Counter,Profile::Handle> &events)
{
    if (mSample && events.EventBegin() != events.EventEnd())
    {
        EA::Thread::AutoMutex lock(mMutex);
        AnalyzeImpl(events);
    }
}

/// \brief Render::IRenderObject hook: draws the profiler (DrawImpl) under its lock.
// 0x82BEDCD0
void BaseProfiler::Draw()
{
    EA::Thread::AutoMutex lock(mMutex);
    DrawImpl();
}

} // namespace Sk8
