// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AutoProfiler (writes out frames that run over a time threshold) and its NullPrintManager.

#include "autoprofiler.h"

#include "sk8printchannelman.h"
#include "scaffold/profiling/impl/info.h"
#include "scaffold/util/singletonholder.h"

namespace Sk8 {

/**
  \brief The print manager AutoProfiler installs: it has no channels and discards every print.

  Its members do nothing, so a thread that is being profiled automatically spends no time in
  console output. Each member is a one-line definition on its original source line, with its
  address after it.
*/

NullPrintManager::NullPrintManager() {}  // 0x82BEE1F0
NullPrintManager::~NullPrintManager() {}  // 0x82BEE208

void NullPrintManager::AddChannel(const char *channel_name, bool bEnable) {}  // 0x82BEE220
void NullPrintManager::EnableChannel(const char *channel_name) {}  // 0x82BEE228
void NullPrintManager::DisableChannel(const char *channel_name) {}  // 0x82BEE230
bool NullPrintManager::IsChannelEnabled(const char *channel_name) { return false; }  // 0x82BEE238
void NullPrintManager::PrintChannel(const char *channelName, const char *file, unsigned int line, const char *format, char *args) {}  // 0x82BEE248
void NullPrintManager::Print(const char *file, unsigned int line, const char *format, char *args) {}  // 0x82BEE250
void NullPrintManager::Print(const char *buf) {}  // 0x82BEE258

NullPrintManager gNullPrintManager;

/// \brief Constructs the auto profiler of a thread (threadName): frames that take timeThreshold
/// seconds or more are written out as XML (XmlProfiler::WriteProfileData). It neither draws nor
/// captures on request (XmlProfiler's draw and capture off).

// 0x82C095D0
AutoProfiler::AutoProfiler(const char *threadName, float timeThreshold)
    : XmlProfiler(threadName, false, false), mTimeThreshold(timeThreshold), mExplicitRequest(false)
{
    // While the profiler exists, prints go nowhere: the frames it measures are not slowed down by
    // console output (the destructor installs the print channel manager again).
    xcore::SetCustomPrintManager(&gNullPrintManager);
}

// 0x82BFAFC0
AutoProfiler::~AutoProfiler()
{
    // Prints go to the print channel manager again.
    xcore::SetCustomPrintManager(
        &SingletonHolder<PrintChannelMan, DynamicMemorySingletonTypeTraits<PrintChannelMan> >::Get());
}

/// \brief Writes the last frame's events out when it took mTimeThreshold seconds or more, or when a profile was requested.
// 0x82C01740
void AutoProfiler::AnalyzeImpl(const Profile::Queue<enum Profile::Event,Profile::Counter,Profile::Handle> &events)
{
    // The frame's time runs from its first event to its last one (Analyze only calls this for a
    // frame with events); the time base runs at Counter::GetFrequency() ticks per second.
    const unsigned int frameTicks = Profile::CalcDiff(events.EventBegin()->GetData().GetChannel(Profile::Channel_Ticks),
                                                      (events.EventEnd() - 1)->GetData().GetChannel(Profile::Channel_Ticks));

    // A request (RequestProfile) writes the frame whatever its time; it holds for one frame.
    if (mExplicitRequest || static_cast<float>(frameTicks) / static_cast<float>(Profile::Counter::GetFrequency()) >= mTimeThreshold)
    {
        WriteProfileData(events);
    }

    mExplicitRequest = false;
}

} // namespace Sk8
