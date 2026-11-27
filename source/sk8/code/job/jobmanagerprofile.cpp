// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cJobManager's job profiling: records the scheduler's job metrics while a capture is on and writes
/// each job thread's jobs as a profile in the XmlProfiler format.

#include "jobmanager.h"

#include "EASTL/sort.h"
#include "job_manager/job_scheduler.h"
#include "job_manager/timer.h"
#include "main/xmlprofiler.h"
#include "rw/core/stdc/string.h"

#include <string.h>
#include <xtl.h>

namespace Sk8 {
namespace Job {

/**
  \brief Turns the recording of job metrics on or off; the recorded jobs are dropped either way and
         the capture starts now.
  \param enable  True to record.
*/
// 0x82A8B110
void cJobManager::EnableCapture(bool enable)
{
    GetJobScheduler().FlushProfile();

    mProfileFutex.Lock();
    mProfiling = enable;
    mProfiledJobs.clear();
    mProfileStart = static_cast<unsigned int>(EA::Jobs::GetTicks());
    mProfileFutex.Unlock();
}

/**
  \brief Writes the recorded jobs of every job thread as one profile each, for the ticks
         startTick..stopTick, and drops them.
  \param writer     The XML writer of the capture.
  \param startTick  First tick of the captured frame.
  \param stopTick   Tick at the end of the captured frame.
*/
// 0x82A8FE10
void cJobManager::DumpProfile(rw::core::xml::Writer &writer, unsigned int startTick, unsigned int stopTick)
{
    // Make the scheduler hand over the metrics of every job that has finished.
    for (int i = 0; i < 100; ++i)
    {
        GetJobScheduler().FlushProfile();
    }

    mProfileFutex.Lock();
    mProfileStart = startTick;
    mProfileEnd = stopTick;
    ++mProfilerFrame;
    for (ThreadNameMap::iterator it = mThreadNames.begin(); it != mThreadNames.end(); ++it)
    {
        WriteProfile(writer, it->first, it->second);
    }
    mProfiledJobs.clear();
    mProfileFutex.Unlock();
}

/**
  \brief Tells whether a tick lies in tickStart..tickEnd (end excluded); a range whose end is not
         after its start has wrapped around the 32-bit counter.
  \param tick       The tick.
  \param tickStart  First tick of the range.
  \param tickEnd    Tick after the range.
  \return           True when the tick is inside.
*/
// 0x82A8A268
bool IsInRange(unsigned int tick, unsigned int tickStart, unsigned int tickEnd)
{
    if (tickEnd > tickStart)
    {
        return tick >= tickStart && tick < tickEnd;
    }
    return tick >= tickStart || tick < tickEnd;
}

/**
  \brief Writes one job thread's profile: an enter and a leave event for the captured frame, and for
         each of the thread's jobs submitted and finished inside it, enter and leave events at its
         begin and end and a marker where it was submitted. Threads that ran no such job write nothing.
  \param writer  The XML writer of the capture.
  \param id      The job thread's id (JobThreadHandle::GetId).
  \param name    The job thread's name.
*/
// 0x82A8F500
void cJobManager::WriteProfile(rw::core::xml::Writer &writer, unsigned __int64 id, const char *name)
{
    mProfiledEvents.clear();

    {
        EventInfo info;
        info.name.sprintf("%s Jobs", name);
        info.type = Profile::Event_Enter;
        info.tick = mProfileStart;
        mProfiledEvents.push_back(info);
        info.type = Profile::Event_Leave;
        info.tick = mProfileEnd;
        mProfiledEvents.push_back(info);

        for (ProfiledJobs::iterator it = mProfiledJobs.begin(), itEnd = mProfiledJobs.end(); it != itEnd; ++it)
        {
            if (it->threadId == id)
            {
                const char *jobName = it->entryPoint.GetName();
                if (jobName != NULL && jobName[0] != 0)
                {
                    info.name.sprintf("%s %p", jobName, it);
                }
                else
                {
                    info.name.sprintf("unnamed %p", it);
                }

                // The profile channels count 32-bit ticks.
                if (IsInRange(static_cast<unsigned int>(it->ticksAtSubmission), mProfileStart, mProfileEnd)
                    && IsInRange(static_cast<unsigned int>(it->ticksAtEnd), mProfileStart, mProfileEnd))
                {
                    info.tick = static_cast<unsigned int>(it->ticksAtBegin);
                    info.type = Profile::Event_Enter;
                    mProfiledEvents.push_back(info);
                    info.tick = static_cast<unsigned int>(it->ticksAtEnd);
                    info.type = Profile::Event_Leave;
                    mProfiledEvents.push_back(info);
                    info.tick = static_cast<unsigned int>(it->ticksAtSubmission);
                    info.type = Profile::Event_Marker;
                    info.name.append(" Submitted", strlen(" Submitted"));
                    mProfiledEvents.push_back(info);
                }
            }
        }

        eastl::sort(mProfiledEvents.begin(), mProfiledEvents.end(), SortEventInfo());
    }

    // Events besides the frame's own two: the thread ran a job inside the capture.
    if (mProfiledEvents.size() >= 3)
    {
        writer.StartElement(kProfileElement, NULL, 0);

        // Info: the thread, the tick frequency and the frame number.
        {
            char frame[256];
            rw::core::xml::Attribute attribute[3];
            char frequency[256];

            rw::core::stdc::Snprintf(frequency, sizeof(frequency), "%u", Profile::Counter::GetFrequency());
            rw::core::stdc::Snprintf(frame, sizeof(frame), "%u", mProfilerFrame);
            attribute[0].Set("thread", name);
            attribute[1].Set("frequency", frequency);
            attribute[2].Set("frame", frame);
            writer.StartElement(kInfoElement, attribute, 3);
            writer.EndElement(kInfoElement);
        }

        // Channels: the index and name of every profile channel.
        {
            rw::core::xml::Attribute attributes[2];
            char channelCount[256];

            rw::core::stdc::ConvertIToA(Profile::Channel_Count, channelCount, 10);
            attributes[0].Set("count", channelCount);
            writer.StartElement(kChannelsElement, attributes, 1);
            for (int channel = Profile::Channel_Ticks; channel < Profile::Channel_Count; ++channel)
            {
                char channelIndex[256];
                rw::core::stdc::ConvertIToA(channel, channelIndex, 10);
                attributes[0].Set("index", channelIndex);
                attributes[1].Set("name", Profile::GetChannelName(static_cast<Profile::Channel>(channel)));
                writer.StartElement(kChannelElement, attributes, 2);
                writer.EndElement(kChannelElement);
            }
            writer.EndElement(kChannelsElement);
        }

        // Events: the name, type and tick (channel 0) of each event; the other channels are 0.
        {
            char eventCount[256];
            rw::core::xml::Attribute attributes[rw::core::xml::detail::MAX_ATTRIBUTES];
            char channelIndex[Profile::Channel_Count][256];

            rw::core::stdc::ConvertIToA(mProfiledEvents.size(), eventCount, 10);
            attributes[0].Set("count", eventCount);
            writer.StartElement(kEventsElement, attributes, 1);
            for (EventInfoVector::iterator it = mProfiledEvents.begin(), itEnd = mProfiledEvents.end(); it != itEnd; ++it)
            {
                int attributeCount = 0;
                attributes[attributeCount++].Set("name", it->name.c_str());
                switch (it->type)
                {
                    case Profile::Event_Enter:
                        attributes[attributeCount++].Set("type", kEventEnter);
                        break;
                    case Profile::Event_Leave:
                        attributes[attributeCount++].Set("type", kEventLeave);
                        break;
                    case Profile::Event_Marker:
                        attributes[attributeCount++].Set("type", kEventMarker);
                        break;
                }

                char temp[64];
                rw::core::stdc::Snprintf(temp, sizeof(temp), "%u", it->tick);
                attributes[attributeCount++].Set("channel-0", temp);
                for (int channel = Profile::Channel_Instructions; channel < Profile::Channel_Count; ++channel)
                {
                    rw::core::stdc::Snprintf(channelIndex[channel], sizeof(channelIndex[channel]), "channel-%d", channel);
                    attributes[attributeCount++].Set(channelIndex[channel], "0");
                }
                writer.StartElement(kEventElement, attributes, attributeCount);
                writer.EndElement(kEventElement);
            }
            writer.EndElement(kEventsElement);
        }

        mProfiledEvents.clear();
        writer.EndElement(kProfileElement);
    }
}

/**
  \brief The scheduler's profiling callback: while a capture is on, appends the metrics of finished
         jobs to the recorded jobs, as many as still fit.
  \param jm             The job metrics.
  \param numJobMetrics  How many there are.
  \param context        The cJobManager (SetProfilingContext).
*/
// 0x82A8F030
void cJobManager::JobSchedulerProfilerCallback(const EA::Jobs::JobMetrics *jm, int numJobMetrics, void *context)
{
    cJobManager *jobManager = static_cast<cJobManager *>(context);

    jobManager->mProfileFutex.Lock();
    if (jobManager->mProfiling)
    {
        const int numProfiled = jobManager->mProfiledJobs.size();
        const int count = eastl::min_alt<int>(jobManager->mProfiledJobs.capacity() - numProfiled, numJobMetrics);
        jobManager->mProfiledJobs.reserve(jobManager->mProfiledJobs.size() + count);
        eastl::copy(jm, jm + count, eastl::back_inserter(jobManager->mProfiledJobs));
    }
    jobManager->mProfileFutex.Unlock();
}

} // namespace Job
} // namespace Sk8
