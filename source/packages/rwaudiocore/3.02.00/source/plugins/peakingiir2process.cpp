// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::PeakingIir2: the second order IIR peaking plug-in's processing (the tool-side description is in
/// peakingiir2toolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file name comes from the Skate 2 PDB file list (rwaudiocore 4.04.00), the names of the locals are
/// reconstructions.

#include "rw/audio/core/plugins/peakingiir2.h"
#include "rw/audio/core/mixer.h"
#include "rw/audio/core/samplebuffer.h"

namespace rw {
namespace audio {
namespace core {

/// Limits of the Q attribute (Process clamps the attribute itself).
#define PEAKINGIIR2_MIN_Q 0.2f
#define PEAKINGIIR2_MAX_Q 20.0f

/**
  \brief Runs every channel of the mixer's source buffer through the peaking filter into the destination buffer,
  recalculating the coefficients when the center frequency, gain or Q changed, then swaps the buffers. The center is
  kept between 0.001 pi and 0.999 pi. A gain of exactly 1 has no effect: the signal passes unchanged, and the filter
  histories are cleared when the filter was running, so it restarts cleanly.
  \param pPlugIn  The peaking plug-in.
  \param pMixer   The mixer running the voice.
  \return         BUFFERSTATUS_AVAILABLE.
*/
// 0x83174198
BufferStatus PeakingIir2::Process(PlugIn *pPlugIn, Mixer *pMixer, bool)
{
    PeakingIir2 *pThis = static_cast<PeakingIir2 *>(pPlugIn);

    // Center frequency in radians per sample.
    float w = pThis->mAttribute[ATTRIBUTE_SETFREQUENCY].f32 / pMixer->GetOutputSampleRate() * (2.0f * PI);

    if (w < 0.001f * PI)
        w = 0.001f * PI;
    else if (w > 0.999f * PI)
        w = 0.999f * PI;

    float gain = pThis->mAttribute[ATTRIBUTE_SETGAIN].f32;

    if (gain == 1.0f)
    {
        // No effect: bypass. Clear the histories if the last frame was filtered.
        if (pThis->mFilterState == FILTERSTATE_ON)
        {
            for (unsigned int channel = 0; channel < static_cast<unsigned int>(pThis->GetOutputChannels()); ++channel)
                pThis->mIir2[channel].ClearBuffer();

            pThis->mFilterState = FILTERSTATE_OFF;
        }

        pThis->mLastNormalizedFrequency = w;
        pThis->mLastGain = pThis->mAttribute[ATTRIBUTE_SETGAIN].f32;
        pThis->mLastQ = pThis->mAttribute[ATTRIBUTE_SETQ].f32;
        return BUFFERSTATUS_AVAILABLE;
    }

    if (pThis->mFilterState == FILTERSTATE_OFF)
        pThis->mFilterState = FILTERSTATE_ON;

    if (pThis->mAttribute[ATTRIBUTE_SETQ].f32 < PEAKINGIIR2_MIN_Q)
        pThis->mAttribute[ATTRIBUTE_SETQ].f32 = PEAKINGIIR2_MIN_Q;
    else if (pThis->mAttribute[ATTRIBUTE_SETQ].f32 > PEAKINGIIR2_MAX_Q)
        pThis->mAttribute[ATTRIBUTE_SETQ].f32 = PEAKINGIIR2_MAX_Q;

    if (w != pThis->mLastNormalizedFrequency || gain != pThis->mLastGain
        || pThis->mAttribute[ATTRIBUTE_SETQ].f32 != pThis->mLastQ)
    {
        pThis->CalculateFilterCoefficients(w, gain, pThis->mAttribute[ATTRIBUTE_SETQ].f32);
        pThis->mLastNormalizedFrequency = w;
        pThis->mLastGain = pThis->mAttribute[ATTRIBUTE_SETGAIN].f32;
        pThis->mLastQ = pThis->mAttribute[ATTRIBUTE_SETQ].f32;
    }

    SampleBuffer *pSrcSampleBuffer = pMixer->GetSrcSampleBuffer();
    SampleBuffer *pDstSampleBuffer = pMixer->GetDstSampleBuffer();

    for (unsigned int channel = 0; channel < static_cast<unsigned int>(pThis->GetOutputChannels()); ++channel)
    {
        pThis->mIir2[channel].Filter(pDstSampleBuffer->LockChannel(channel), pSrcSampleBuffer->LockChannel(channel),
            &pThis->mCoefficients);
    }

    pMixer->SwapBuffers();
    return BUFFERSTATUS_AVAILABLE;
}

} // namespace core
} // namespace audio
} // namespace rw
