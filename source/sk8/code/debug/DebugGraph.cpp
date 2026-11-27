// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The debug graph: channels of timed samples drawn as line strips in a box on screen (last two seconds).
/// Channel's members, ToChannel and FindChannel are inline (the linker map marks them f i).

#include "debuggraph.h"

#include "debugshapes.h"
#include "receffects/stateman.h"
#include "render/font/font.h"
#include "render/graphicsman.h"
#include "render/postprocessor.h"
#include "render/renderman.h"
#include "render/RenderView.h"
#include "render/simpledraw.h"
#include "rw/math/fpu/scalar.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/rect.h"

#include <string.h>
#include <winnt.h>
#include <xtl.h>

/// The singleton's debug name (allocation name in DynamicMemorySingletonTypeTraits::Construct).
// 0x8445F060
template <>
const char *SingletonHolder<Sk8::Debug::Graph, DynamicMemorySingletonTypeTraits<Sk8::Debug::Graph> >::sName = "Sk8::TheDebugGraph";

typedef cStateHandle<cDepthStateDefinition, renderengine::DepthStencilState>::AutoSetAndRestore AutoDepthState;
typedef cStateHandle<cBlendStateDefinition, renderengine::BlendState>::AutoSetAndRestore AutoBlendState;

namespace Sk8 {
namespace Debug {

// 0x820946E0
void *const Graph::INVALID_HANDLE = NULL;

/**
  \brief A hidden channel holding 128 samples (0, 0); mAvgColour is the colour at a quarter of its alpha.
  \param name    The channel's name.
  \param colour  The colour of its line.
*/
// 0x82A35460
inline Channel::Channel(const char *name, xcore::tRGBA colour)
: mName(name), mColour(colour), mAvgColour(colour), mSamples(128),
  mMin(0.0f), mMax(0.0f), mLast(0.0f), mTotal(0.0f), mShow(false), mDirty(true)
{
    mAvgColour.Alpha() *= 0.25f;
}

/** \brief Appends a sample; it counts towards the total and becomes the last value. */
// 0x82A325E0
inline void Channel::AddSample(float time, float value)
{
    mSamples.push_back(Sample(time, value));
    mLast = value;
    mTotal += value;
    mDirty = true;
}

/** \brief Drops every sample. */
// 0x82A2C110
inline void Channel::Reset()
{
    mSamples.clear();
    mTotal = 0.0f;
    mDirty = true;
}

/** \brief Recomputes the smallest and largest sample value. */
// 0x82A26208
inline void Channel::UpdateRange()
{
    mMax = -FLT_MAX;
    mMin = FLT_MAX;
    const SampleBuffer::iterator end = mSamples.end();
    for (SampleBuffer::iterator it = mSamples.begin(); it != end; ++it)
    {
        mMin = rw::math::fpu::Min(mMin, it->second);
        mMax = rw::math::fpu::Max(mMax, it->second);
    }

    mDirty = false;
}

/**
  \brief Drops samples older than beginTime; an emptied channel gets its last value again at beginTime.
  \param beginTime  The oldest time the graph shows.
*/
// 0x82A32690
inline void Channel::Update(float beginTime)
{
    while (!mSamples.empty())
    {
        const Sample &oldest = mSamples.front();
        if (oldest.first >= beginTime)
            break;
        mTotal -= oldest.second;
        mSamples.pop_front();
    }

    if (mSamples.empty())
        AddSample(beginTime, mLast);
    mDirty = true;
}

/** \brief Widens [min, max] to include the channel's sample range. */
// 0x82A262B8
inline void Channel::GetMinMax(float &min, float &max)
{
    if (mDirty)
        UpdateRange();
    min = rw::math::fpu::Min(mMin, min);
    max = rw::math::fpu::Max(mMax, max);
}

/**
  \brief Draws the samples as a line strip across rect (flat from the left edge to the first sample and from the
         last one to the right edge; screen y grows downwards), then the legend "name (average/min/max)".
  \param rect                       The graph box.
  \param beginTime, invTimeRange    Time at the left edge; 1 / the time the box spans.
  \param beginValue, invValueRange  Value at the bottom edge; 1 / the value range the box spans.
  \param textX, textY               Legend position.
  \param font                       Font of the legend.
  \return                           Whether the channel was drawn (shown and not empty).
*/
// 0x82A34260
inline bool Channel::Render(const xcore::tRect &rect, float beginTime, float invTimeRange, float beginValue, float invValueRange, int textX, int textY, Sk8::Render::cFont *font)
{
    if (!mShow || mSamples.empty())
        return false;

    static eastl::vector<rw::math::vpu::Vector4> sVertices;
    sVertices.clear();
    sVertices.reserve(mSamples.size() + 2);

    sVertices.push_back(rw::math::vpu::Vector4(rect.X, (1.0f - (mSamples.front().second - beginValue) * invValueRange) * rect.H + rect.Y, 0.0f, 1.0f));
    for (SampleBuffer::iterator it = mSamples.begin(), end = mSamples.end(); it != end; ++it)
    {
        sVertices.push_back(rw::math::vpu::Vector4((it->first - beginTime) * rect.W * invTimeRange + rect.X,
                                                   (1.0f - (it->second - beginValue) * invValueRange) * rect.H + rect.Y, 0.0f, 1.0f));
    }
    const float rightX = rect.W + rect.X;
    sVertices.push_back(rw::math::vpu::Vector4(rightX, (1.0f - (mSamples.back().second - beginValue) * invValueRange) * rect.H + rect.Y, 0.0f, 1.0f));

    {
        Sk8::Render::SimpleDraw::LineStrip line(sVertices.size(), &sVertices[0], mColour);
        line.Draw();
    }

    font->SetColor(mColour);
    font->Printf((float)textX, (float)textY, "%s (%0.1f/%0.1f/%0.1f)", GetName(), mTotal / mSamples.size(), mMin, mMax);
    return true;
}

/** \brief The channel's name. */
// 0x82A1F858
inline const char *Channel::GetName() const
{
    return mName.c_str();
}

/** \brief Shows or hides the channel. */
// 0x82A197A8
inline void Channel::SetShow(bool show)
{
    mShow = show;
}

/** \brief Whether the channel is shown. */
// 0x82A197B8
inline bool Channel::GetShow() const
{
    return mShow;
}

/**
  \brief The channel behind a handle (asserts that it is one).
  \param handle  A handle from Graph::CreateChannel.
  \return        The channel.
*/
// 0x82A1F868
inline Channel *ToChannel(void *handle)
{
    Channel *channel = static_cast<Channel *>(handle);
    XCORE_ASSERT(channel);
    XCORE_ASSERT(channel->Valid());
    return channel;
}

// 0x82A197C8
inline FindChannel::FindChannel(const char *name)
: mName(name)
{
}

/** \brief Whether the handle's channel has the name (case-insensitive). */
// 0x82A1F918
inline bool FindChannel::operator()(void *const handle) const
{
    return xcore::stricmp(ToChannel(handle)->GetName(), mName) == 0;
}

/** \brief A disabled graph with no channels; its clock starts now. */
// 0x82A2E9F8
Graph::Graph()
: mTimer(rw::core::timer::Stopwatch::UnitsSeconds), mBeginTime(0.0f), mEndTime(0.0f), mEnabled(false)
{
    mTimer.Restart();
}

/** \brief Destroys every channel left. */
// 0x82A2C1C0
Graph::~Graph()
{
    while (!mHandles.empty())
        DestroyChannel(mHandles.front());
}

/**
  \brief Creates a channel (hidden until enabled by name).
  \param name    The channel's name.
  \param colour  The colour of its line.
  \return        The channel's handle.
*/
// 0x82A360A0
void *Graph::CreateChannel(const char *name, xcore::tRGBA colour)
{
    mLock.Lock();
    mHandles.push_back(new (kMemCategory_Debug, "Graph::Channel", 1) Channel(name, colour));
    void *handle = mHandles.back();
    mLock.Unlock();
    return handle;
}

/** \brief Destroys a channel (asserts that the handle is one of the graph's).
    \param handle  A handle from CreateChannel. */
// 0x82A26328
void Graph::DestroyChannel(void *handle)
{
    mLock.Lock();
    HandleCont::iterator it = eastl::find(mHandles.begin(), mHandles.end(), handle);
    XCORE_ASSERT(it!= mHandles.end());
    if (it != mHandles.end())
    {
        delete ToChannel(handle);
        xcore::vector_eraseback(mHandles, it);
    }
    mLock.Unlock();
}

/** \brief Drops every sample of a channel. */
// 0x82A2C2A0
void Graph::ResetChannel(void *handle)
{
    mLock.Lock();
    ToChannel(handle)->Reset();
    mLock.Unlock();
}

/** \brief Adds a sample to a channel at the graph's current time. */
// 0x82A327D0
void Graph::SubmitChannel(void *handle, float value)
{
    mLock.Lock();
    Channel *channel = ToChannel(handle);
    channel->AddSample(mEndTime, value);
    mLock.Unlock();
}

/** \brief Advances the graph's clock by the time since the last update and drops samples older than two seconds. */
// 0x82A32848
void Graph::Update()
{
    mLock.Lock();
    const float elapsed = mTimer.GetElapsedTimeFloat();
    mTimer.Restart();
    mEndTime += elapsed;
    mBeginTime = rw::math::fpu::Max(0.0f, mEndTime - 2.0f);
    for (HandleCont::iterator it = mHandles.begin(), end = mHandles.end(); it != end; ++it)
        ToChannel(*it)->Update(mBeginTime);
    mLock.Unlock();
}

/**
  \brief Draws the graph when enabled: a translucent box at (900, 450) - (1150, 650), every shown channel's line
         and legend, and the value scale (0, half and top, the largest value rounded up to the next ten).
*/
// 0x82A347A0
void Graph::Render()
{
    mLock.Lock();
    if (!mEnabled)
    {
        mLock.Unlock();
        return;
    }

    Sk8::Render::GfxMan->SetCurrentCameraIndex(Sk8::Render::CAMERAIDX_ORTHO_SCREENSPACE);
    Sk8::Render::cFont *font = Sk8::Render::GfxMan->fontMan->GetDebugFont();
    font->SetDrawShadow(true);

    const rw::math::vpu::Vector2 topLeft(900.0f, 450.0f);
    const rw::math::vpu::Vector2 bottomRight(1150.0f, 650.0f);
    const xcore::tRect bounds(900.0f, 450.0f, 250.0f, 200.0f);
    const float beginTime = mBeginTime;
    // At least 10 ms, so the time scale stays finite.
    const float endTime = rw::math::fpu::Max(mEndTime, beginTime + 0.01f);
    int textY = 434;

    {
        AutoDepthState depthState(States::ZTestDisable_ZWriteDisable);
        AutoBlendState blendState(States::CSrcSrcAlpha_CDestInvSrcAlpha_Add);
        const RectangleInfo rect(topLeft, bottomRight, xcore::tRGBA(0.0f, 0.0f, 0.0f, 0.75f), xcore::tRGBA(0.0f, 0.0f, 0.0f, 0.25f));
        Rectangle::Draw(rect);
    }

    float minValue = 0.0f;
    float maxValue = -FLT_MAX;
    for (HandleCont::iterator it = mHandles.begin(), end = mHandles.end(); it != end; ++it)
    {
        Channel *channel = ToChannel(*it);
        if (channel->GetShow())
            channel->GetMinMax(minValue, maxValue);
    }

    // The scale's top: the largest value rounded up to the next multiple of ten.
    const int intMax = ((int)maxValue / 10 + 1) * 10;
    const float topValue = (float)intMax;
    {
        AutoDepthState depthState(States::ZTestDisable_ZWriteDisable);
        AutoBlendState blendState(States::AlphaBlendDisabled_AlphaTestDisabled);
        const float invValueRange = 1.0f / topValue;
        const float invTimeRange = 1.0f / (endTime - beginTime);
        for (HandleCont::iterator it = mHandles.begin(), end = mHandles.end(); it != end; ++it)
        {
            if (ToChannel(*it)->Render(bounds, beginTime, invTimeRange, 0.0f, invValueRange, 900, textY, font))
                textY -= 16;
        }
    }

    font->SetColor(xcore::tRGBA::kWhite);
    font->Text(900.0f, (float)textY, "Channel (avg/min/max)");
    font->Printf(1150.0f, 645.0f, "%d", 0);
    font->Printf(1150.0f, 545.0f, "%d", (int)(topValue * 0.5f));
    font->Printf(1150.0f, 445.0f, "%d", (int)topValue);
    font->SetDrawShadow(false);
    mLock.Unlock();
}

/** \brief Shows or hides the channel of that name (none: nothing). */
// 0x82A26408
void Graph::EnableChannel(const char *name, bool enable)
{
    mLock.Lock();
    HandleCont::iterator it = eastl::find_if(mHandles.begin(), mHandles.end(), FindChannel(name));
    if (it != mHandles.end())
        ToChannel(*it)->SetShow(enable);
    mLock.Unlock();
}

/** \brief Whether the channel of that name is shown (none: false). */
// 0x82A26478
bool Graph::IsChannelEnabled(const char *name) const
{
    // The lock is not mutable; locking does not change the graph.
    EA::Thread::SpinLock &lock = const_cast<Graph *>(this)->mLock;
    lock.Lock();
    HandleCont::const_iterator it = eastl::find_if(mHandles.begin(), mHandles.end(), FindChannel(name));
    if (it != mHandles.end())
    {
        const bool show = ToChannel(*it)->GetShow();
        lock.Unlock();
        return show;
    }

    lock.Unlock();
    return false;
}

/** \brief Appends the name of every channel to names. */
// 0x82A39068
void Graph::GetChannelNames(xcore::xvector<xcore::xstring<18,0>,18,0> &names) const
{
    EA::Thread::SpinLock &lock = const_cast<Graph *>(this)->mLock;
    lock.Lock();
    names.reserve(names.size() + mHandles.size());
    for (HandleCont::const_iterator it = mHandles.begin(), end = mHandles.end(); it != end; ++it)
        names.push_back(xcore::xstring<18,0>(ToChannel(*it)->GetName()));
    lock.Unlock();
}

} // namespace Debug
} // namespace Sk8
