// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::GpuProfiler: measures GPU time between Start and Stop markers with device time stamps.

#ifndef RENDERENGINE_GPUPROFILER_H
#define RENDERENGINE_GPUPROFILER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "renderengine/device.h"

namespace renderengine {

/// GPU time monitors: Start and Stop insert predicated device callbacks that record a Device::TimeStamp
/// pair per monitor; the pairs are kept for numBuffers frames (Begin moves to the next frame's set), and Get
/// reads the oldest frame's pair, which the GPU has written by then: (stop - start) * m_waveLength.
class GpuProfiler
{
public:
    /// Number of frames buffered and number of monitors (time stamp pairs per frame).
    struct Parameters
    {
        unsigned int numBuffers;
        unsigned int numMonitors;
    };

protected:
    float m_waveLength;
    GpuProfiler::Parameters m_parameters;
    unsigned int m_bufferIndex;
    Device::TimeStamp *m_timeStamps;

public:
    static rw::ResourceDescriptor GetResourceDescriptor(const GpuProfiler::Parameters &parameters);

    static GpuProfiler *Initialize(rw::Resource &resource, const GpuProfiler::Parameters &parameters);

    void Release();

    void GetParameters(GpuProfiler::Parameters &parameters) const;

    void Begin();

    void End();

    void Start(unsigned int monitorIndex);

    void Stop(unsigned int monitorIndex);

    float Get(unsigned int monitorIndex);
};

} // namespace renderengine

#endif // RENDERENGINE_GPUPROFILER_H
