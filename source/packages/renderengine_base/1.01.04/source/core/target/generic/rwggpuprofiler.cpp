// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::GpuProfiler: GPU time monitors measured with pairs of device time stamps, kept for
/// several frames so that the GPU has written a frame's pairs before they are read.
///
/// The asserts carry the line numbers they had in the original source (the binary's __LINE__
/// values); a #line directive in front of each one sets them.

#include "renderengine/gpuprofiler.h"

#include <xtl.h>

namespace renderengine {

/**
  \brief The memory a GPU profiler needs: the profiler, followed by its time stamps (a start and a
  stop time stamp per monitor for each buffered frame).
  \param parameters  The number of buffered frames and of monitors.
  \return            The resource descriptor.
*/
// 0x83404EA8
rw::ResourceDescriptor GpuProfiler::GetResourceDescriptor(const GpuProfiler::Parameters &parameters)
{
    return rw::ResourceDescriptor(sizeof(GpuProfiler) + parameters.numMonitors * parameters.numBuffers * 2 * sizeof(Device::TimeStamp), 4);
}

/**
  \brief Create a GPU profiler in its resource, with all its time stamps cleared.
  \param resource    Memory for the profiler (see GetResourceDescriptor).
  \param parameters  The number of buffered frames and of monitors.
  \return            The new profiler.
*/
// 0x834001C0
GpuProfiler *GpuProfiler::Initialize(rw::Resource &resource, const GpuProfiler::Parameters &parameters)
{
    GpuProfiler *gpuProfiler = static_cast<GpuProfiler *>(resource.GetMemoryResource());

    // Seconds per time stamp tick.
    gpuProfiler->m_waveLength = 1.0f / Device::GetTimeStampFrequency();
    gpuProfiler->m_parameters = parameters;
    gpuProfiler->m_bufferIndex = 0;
    // The time stamps follow the profiler in its memory.
    gpuProfiler->m_timeStamps = reinterpret_cast<Device::TimeStamp *>(gpuProfiler + 1);

    for (unsigned int i = 0; i < parameters.numMonitors * parameters.numBuffers * 2; ++i)
    {
        Device::CreateTimeStamp(gpuProfiler->m_timeStamps[i]);
    }

    return gpuProfiler;
}

/**
  \brief Release the profiler's time stamps (Device::DestroyTimeStamp does nothing on Xbox 360, so
  this compiles to nothing; the memory belongs to the resource).
*/
// 0x833F9E20
void GpuProfiler::Release()
{
    for (unsigned int i = 0; i < m_parameters.numMonitors * m_parameters.numBuffers * 2; ++i)
    {
        Device::DestroyTimeStamp(m_timeStamps[i]);
    }
}

/**
  \brief The parameters the profiler was created with.
  \param parameters  Receives them.
*/
// 0x833F9E28
void GpuProfiler::GetParameters(GpuProfiler::Parameters &parameters) const
{
    parameters = m_parameters;
}

/**
  \brief Start a frame: move on to the next buffered frame's time stamps.
*/
// 0x833F9E40
void GpuProfiler::Begin()
{
    m_bufferIndex = (m_bufferIndex + 1) % m_parameters.numBuffers;
}

/**
  \brief End a frame (nothing to do).
*/
// 0x833F9E68
void GpuProfiler::End()
{
}

/**
  \brief Start a monitor: the GPU records the start time stamp of the monitor's pair for this frame
  when it reaches this point of the command buffer.
  \param monitorIndex  The monitor.
*/
// 0x83400288
void GpuProfiler::Start(unsigned int monitorIndex)
{
#line 75
    rwASSERTM(monitorIndex < m_parameters.numMonitors, ("Invalid monitor index (%d) - only %d monitors are available.\n", monitorIndex, m_parameters.numMonitors));
    Device::SetTimeStamp(m_timeStamps[2 * (m_bufferIndex * m_parameters.numMonitors + monitorIndex)]);
}

/**
  \brief Stop a monitor: the GPU records the stop time stamp of the monitor's pair for this frame
  when it reaches this point of the command buffer.
  \param monitorIndex  The monitor.
*/
// 0x83400358
void GpuProfiler::Stop(unsigned int monitorIndex)
{
#line 89
    rwASSERTM(monitorIndex < m_parameters.numMonitors, ("Invalid monitor index (%d) - only %d monitors are available.\n", monitorIndex, m_parameters.numMonitors));
    Device::SetTimeStamp(m_timeStamps[2 * (m_bufferIndex * m_parameters.numMonitors + monitorIndex) + 1]);
}

/**
  \brief The time a monitor measured, from the oldest buffered frame (the one Begin moves to next),
  whose time stamps the GPU has written by now.
  \param monitorIndex  The monitor.
  \return              The time between its start and stop, in seconds.
*/
// 0x833F9E70
float GpuProfiler::Get(unsigned int monitorIndex)
{
#line 103
    rwASSERTM(monitorIndex < m_parameters.numMonitors, ("Invalid monitor index (%d) - only %d monitors are available.\n", monitorIndex, m_parameters.numMonitors));

    unsigned int bufferIndex = (m_bufferIndex + 1) % m_parameters.numBuffers;
    Device::TimeStamp *timeStamps = &m_timeStamps[2 * (bufferIndex * m_parameters.numMonitors + monitorIndex)];

    return static_cast<float>(Device::ReadTimeStamp(timeStamps[1]) - Device::ReadTimeStamp(timeStamps[0])) * m_waveLength;
}

} // namespace renderengine
