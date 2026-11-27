// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::LowPassIir2: the second order IIR low pass plug-in's processing (the tool-side description is in
/// lowpassiir2toolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file name comes from the Skate 2 PDB file list (rwaudiocore 4.04.00), the names of the locals are
/// reconstructions.

#include "rw/audio/core/plugins/lowpassiir2.h"
#include "rw/audio/core/mixer.h"
#include "rw/audio/core/samplebuffer.h"

namespace rw {
namespace audio {
namespace core {

/// Lowest cutoff in radians per sample that is filtered, and the margin kept below pi: cutoffs from 0.999 pi up pass
/// the signal unchanged (the binary's folded constants, as HIGHPASSIIR2_MIN_W).
#define LOWPASSIIR2_MIN_W (PI * 0.001f)
#define LOWPASSIIR2_MAX_W (PI * 0.999f)

/**
  \brief Runs every channel of the mixer's source buffer through the low pass into the destination buffer,
  recalculating the coefficients when the cutoff changed, then swaps the buffers. A cutoff at or above
  LOWPASSIIR2_MAX_W bypasses the filter: the signal passes unchanged, and the filter histories are cleared when the
  filter was running, so it restarts cleanly.
  \param pPlugIn  The low pass plug-in.
  \param pMixer   The mixer running the voice.
  \return         BUFFERSTATUS_AVAILABLE.
*/
// 0x831737E0
BufferStatus LowPassIir2::Process(PlugIn *pPlugIn, Mixer *pMixer, bool)
{
    LowPassIir2 *pThis = static_cast<LowPassIir2 *>(pPlugIn);

    // Cutoff in radians per sample.
    float w = pThis->mAttribute[ATTRIBUTE_SETFREQUENCY].f32 / pMixer->GetOutputSampleRate() * (2.0f * PI);

    if (w >= LOWPASSIIR2_MAX_W)
    {
        // No cutoff: bypass. Clear the histories if the last frame was filtered.
        if (pThis->mLastNormalizedFrequency < LOWPASSIIR2_MAX_W)
        {
            for (unsigned int channel = 0; channel < static_cast<unsigned int>(pThis->GetOutputChannels()); ++channel)
                pThis->mIir2[channel].ClearBuffer();
        }

        pThis->mLastNormalizedFrequency = w;
        return BUFFERSTATUS_AVAILABLE;
    }

    if (w < LOWPASSIIR2_MIN_W)
        w = LOWPASSIIR2_MIN_W;

    if (w != pThis->mLastNormalizedFrequency)
    {
        pThis->CalculateFilterCoefficients(w);
        pThis->mLastNormalizedFrequency = w;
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
