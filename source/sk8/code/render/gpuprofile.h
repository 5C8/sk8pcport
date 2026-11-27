// (c) Electronic Arts. All Rights Reserved.

/// \file
/// GPUProfile: GPU timings of the render passes, measured with D3D command buffer callbacks and
/// shown as debug graph channels.

#ifndef RENDER_GPUPROFILE_H
#define RENDER_GPUPROFILE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "debug/debuggraph.h"
#include "renderengine/device.h"

#include <d3d9.h>
#include <xtl.h>

// PC: RE_PC_PASS_TIMING section marks (re_pc_perf.cpp, docs/perf_profile.md); nothing on the console.
#if defined(SK8_PC)
namespace re_pc { void PerfMark(const char *name); }
#define SK8_PERF_MARK(name) re_pc::PerfMark(name)
#else
#define SK8_PERF_MARK(name) ((void)0)
#endif

/// GPU profiler (static members only): Start and Stop insert command buffer callbacks that take a
/// CPU time stamp when the GPU reaches them; FrameBegin submits each pass's time in milliseconds
/// to its debug graph channel.
class GPUProfile
{
public:
    /// The profiled passes (each a debug graph channel named as in s_labels).
    enum Type
    {
        GPU_Total = 0,
        GPU_PostFX = 1,
        GPU_PostFX_BloomGeneration = 2,
        GPU_PostFX_ApplyVisualFX = 3,
        GPU_PostFX_MBDOFGeneration = 4,
        GPU_PostFX_ApplyUber = 5,
        GPU_PostFX_Screenshot = 6,
        GPU_ShadowGeneration = 7,
        GPU_ShadowBlur = 8,
        GPUPROFILE_MAX = 9,
    };

protected:
    static unsigned int s_fence;
    static bool s_isFenceInserted;
    static Sk8::Debug::GraphHandle s_handles[9];
    static const char *s_labels[9];
    static unsigned __int64 s_frequency;
    static unsigned __int64 s_cpuStart[9];
    static unsigned __int64 s_cpuStop[9];

public:
    static void Initialize();

    static void FrameBegin();

    static void FrameEnd();

    /**
      \brief Marks the start of a pass: inserts a callback that records the CPU time when the GPU
             gets there. Predication is opened to every tile around it so that the callback runs
             once whatever tiling pass is active.
      \param t  The pass.
    */
    // 0x82EF50D0
    static void Start(GPUProfile::Type t)
    {
#if defined(SK8_PC)
        // The passes inside the frame also mark the PC section timing (GPU_Total spans the frame).
        if (t != GPU_Total)
            re_pc::PerfMark(s_labels[t]);
#endif
        renderengine::Device::GetD3DDevice()->SetPredication(D3DPRED_ALL_Z | D3DPRED_ALL_RENDER);
        renderengine::Device::GetD3DDevice()->InsertCallback(D3DCALLBACK_IDLE, GPUProfile::Xbox2StartCallback, t);
        renderengine::Device::GetD3DDevice()->SetPredication(0);
    }

    /**
      \brief Marks the end of a pass (see Start).
      \param t  The pass.
    */
    // 0x82EF5148
    static void Stop(GPUProfile::Type t)
    {
#if defined(SK8_PC)
        static const char *const kAfter[GPUPROFILE_MAX] = { "", "after GPU_PostFX", "after GPU_PostFX_BloomGeneration", "after GPU_PostFX_ApplyVisualFX", "after GPU_PostFX_MBDOFGeneration", "after GPU_PostFX_ApplyUber", "after GPU_PostFX_Screenshot", "after GPU_ShadowGeneration", "after GPU_ShadowBlur" };
        if (t != GPU_Total)
            re_pc::PerfMark(kAfter[t]);
#endif
        renderengine::Device::GetD3DDevice()->SetPredication(D3DPRED_ALL_Z | D3DPRED_ALL_RENDER);
        renderengine::Device::GetD3DDevice()->InsertCallback(D3DCALLBACK_IDLE, GPUProfile::Xbox2StopCallback, t);
        renderengine::Device::GetD3DDevice()->SetPredication(0);
    }

    static void Xbox2StartCallback(unsigned long context);

    static void Xbox2StopCallback(unsigned long context);
};

#endif // RENDER_GPUPROFILE_H
