// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Delay: the delay plug-in's processing (the descriptions and creation are in delay.cpp, the
/// tool-side description in delaytoolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// so the definition order follows the rwaudiocore 4.04.00 line numbers of the Skate 2 PDB (delayprocess.cpp:37 and
/// :141), and the names of the locals are reconstructions.

#include <math.h>
#include "rw/audio/core/plugins/delay.h"
#include "rw/audio/core/mixer.h"
#include "rw/audio/core/stackallocator.h"
#include "rw/audio/core/system.h"
#include "rw/audio/core/voice.h"

namespace rw {
namespace audio {
namespace core {

/// Scratch samples the delay line works in during ApplyFilter (taken from the system's stack allocator each frame;
/// the binary's size).
enum { DELAY_LOCAL_BUFFER_SAMPLES = 704 };

/**
  \brief Delays the mixer's frame: follows the delay time and feedback attributes (the delay line starts when a
         delay is set, waits in FILTERSTATE_PENDING until enough samples are buffered for a longer delay, and stops
         when the delay is 0), filters the frame through the delay line and updates latency and decay.
  \param pPlugIn  The Delay plug-in.
  \param pMixer   The mixer; its source buffer is the input, its destination buffer the output (then swapped).
  \return         BUFFERSTATUS_AVAILABLE.
*/
// 0x83181B18
BufferStatus Delay::Process(PlugIn *pPlugIn, Mixer *pMixer, bool)
{
    Delay *pThis = static_cast<Delay *>(pPlugIn);

    pThis->mDelayFilter.InitFuncs();
    pThis->mDelayLine.SetFilter(&pThis->mDelayFilter);

    StackMemoryHandle stackMemoryHandle;
    pThis->GetSystem()->GetStackAllocator()->Alloc(&stackMemoryHandle, DELAY_LOCAL_BUFFER_SAMPLES * sizeof(float));
    pThis->mDelayLine.SetLocalBuffer(static_cast<float *>(stackMemoryHandle.pMem), DELAY_LOCAL_BUFFER_SAMPLES);

    int delaySamples = static_cast<int>(pMixer->GetOutputSampleRate() * pThis->mAttribute[ATTRIBUTE_SETDELAYTIME].f32);
    float feedback = pThis->mAttribute[ATTRIBUTE_SETFEEDBACK].f32;

    switch (pThis->mFilterState)
    {
    case FILTERSTATE_OFF:
        if (delaySamples > 0)
        {
            pThis->mDelayFilter.Reset();
            pThis->mDelayFilter.SetFeedback(feedback);
            pThis->mDelayLine.Reset(delaySamples);
            pThis->mFilterState = FILTERSTATE_ON;
        }
        break;

    case FILTERSTATE_ON:
        if (delaySamples <= 0)
        {
            pThis->mFilterState = FILTERSTATE_OFF;
        }
        else if (pThis->mDelayLine.GetValidDelaySamples() < delaySamples)
        {
            // Not enough history for the longer delay yet.
            pThis->mFilterState = FILTERSTATE_PENDING;
        }
        else
        {
            pThis->mDelayFilter.SetFeedback(feedback);
            pThis->mDelayLine.SetDelay(delaySamples);
        }
        break;

    case FILTERSTATE_PENDING:
        if (delaySamples <= 0)
        {
            pThis->mFilterState = FILTERSTATE_OFF;
        }
        else if (delaySamples <= pThis->mDelayLine.GetValidDelaySamples())
        {
            pThis->mDelayFilter.SetFeedback(feedback);
            pThis->mDelayLine.SetDelay(delaySamples);
            pThis->mFilterState = FILTERSTATE_ON;
        }
        break;
    }

    if (pThis->mFilterState != FILTERSTATE_OFF)
    {
        pThis->mDelayLine.ApplyFilter(MIXER_FRAME_SIZE, pMixer->GetSrcSampleBuffer(), pMixer->GetDstSampleBuffer(),
                                      IFilter::OVERWRITE);
        pMixer->SwapBuffers();
    }

    pThis->UpdateLatencyAndDecay();

    pThis->GetSystem()->GetStackAllocator()->Free(&stackMemoryHandle);
    return BUFFERSTATUS_AVAILABLE;
}

/**
  \brief Reports the delay to the voice: the latency is the delay, the decay the time the feedback takes to die
         away (the delay plus delay * 5 / -log10 |feedback|); both 0 while the delay line is off or pending.
*/
// 0x83173078
void Delay::UpdateLatencyAndDecay()
{
    if (mFilterState == FILTERSTATE_ON)
    {
        float delaySamples = static_cast<float>(mDelayLine.GetDelay());
        float feedback = mDelayFilter.GetFeedback();
        float decaySamples = delaySamples;
        if (feedback != 0.0f)
        {
            decaySamples = delaySamples - delaySamples * 5.0f / static_cast<float>(log10(fabs(feedback)));
        }
        SetLatency(delaySamples);
        SetDecay(decaySamples);
    }
    else
    {
        SetLatency(0.0f);
        SetDecay(0.0f);
    }
}

} // namespace core
} // namespace audio
} // namespace rw
