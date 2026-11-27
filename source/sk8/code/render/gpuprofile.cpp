// (c) Electronic Arts. All Rights Reserved.

/// \file
/// GPUProfile: debug graph channels for the GPU pass timings and the time stamp callbacks.

#include "gpuprofile.h"

#include "scaffold/core/confman/consolevar.h"
#include "scaffold/util/singletonholder.h"

#include <winnt.h>
#include <xtl.h>

const char *GPUProfile::s_labels[9] = { "GPU_Total", "GPU_PostFX", "GPU_PostFX_BloomGeneration", "GPU_PostFX_ApplyVisualFX", "GPU_PostFX_MBDOFGeneration", "GPU_PostFX_ApplyUber", "GPU_PostFX_Screenshot", "GPU_ShadowGeneration", "GPU_ShadowBlur" };
bool GPUProfile::s_isFenceInserted;
unsigned __int64 GPUProfile::s_cpuStop[9];
unsigned __int64 GPUProfile::s_cpuStart[9];
unsigned __int64 GPUProfile::s_frequency;
unsigned int GPUProfile::s_fence;
static cVarBoolRef kbEnableGPUProfile("Render", "kbEnableGPUProfile", "Enable GPU Profile", false, NULL);
Sk8::Debug::GraphHandle GPUProfile::s_handles[9];

typedef SingletonHolder<Sk8::Debug::Graph, DynamicMemorySingletonTypeTraits<Sk8::Debug::Graph> > TheDebugGraph;

/**
  \brief Reads the time stamp frequency and creates the debug graph channel of each pass.
*/
// 0x82F32BA0
void GPUProfile::Initialize()
{
    QueryPerformanceFrequency((LARGE_INTEGER *)&GPUProfile::s_frequency);
    GPUProfile::s_isFenceInserted = false;

    for (unsigned int type = 0; type < GPUPROFILE_MAX; ++type)
        GPUProfile::s_handles[type] = TheDebugGraph::Instance().CreateChannel(GPUProfile::s_labels[type], xcore::tRGBA::kWhite);
}

/**
  \brief Submits the last frame's pass timings, in milliseconds, to the debug graph. Waits first
         for the fence FrameEnd inserted, so that every callback of that frame has run.
*/
// 0x82F11598
void GPUProfile::FrameBegin()
{
    if (kbEnableGPUProfile)
    {
        if (GPUProfile::s_isFenceInserted)
        {
            GPUProfile::s_isFenceInserted = false;
            renderengine::Device::BlockUntilFence(GPUProfile::s_fence);
        }

        for (unsigned int type = 0; type < GPUPROFILE_MAX; ++type)
        {
            const float ticks = (float)(GPUProfile::s_cpuStop[type] - GPUProfile::s_cpuStart[type]);
            GPUProfile::s_handles[type].Submit(ticks * 1000.0f / (float)GPUProfile::s_frequency);
        }
    }
}

/**
  \brief Inserts the fence the next FrameBegin waits for.
*/
// 0x82EECB10
void GPUProfile::FrameEnd()
{
    if (kbEnableGPUProfile)
    {
        GPUProfile::s_isFenceInserted = true;
        GPUProfile::s_fence = renderengine::Device::InsertFence();
    }
}

/**
  \brief D3D callback of Start: records the CPU time stamp of the pass's start.
  \param context  The pass (GPUProfile::Type).
*/
// 0x82EECB70
void GPUProfile::Xbox2StartCallback(unsigned long context)
{
    QueryPerformanceCounter((LARGE_INTEGER *)&GPUProfile::s_cpuStart[context]);
}

/**
  \brief D3D callback of Stop: records the CPU time stamp of the pass's end.
  \param context  The pass (GPUProfile::Type).
*/
// 0x82EECB90
void GPUProfile::Xbox2StopCallback(unsigned long context)
{
    QueryPerformanceCounter((LARGE_INTEGER *)&GPUProfile::s_cpuStop[context]);
}
