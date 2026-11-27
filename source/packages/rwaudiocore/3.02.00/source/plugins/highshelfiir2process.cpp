// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::HighShelfIir2: the second order IIR high shelf plug-in's processing (the tool-side description
/// is in highshelfiir2toolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file name and Process's place come from the Skate 2 PDB (rwaudiocore 4.04.00, highshelfiir2process.cpp:26),
/// the names of the locals are reconstructions.

#include "rw/audio/core/plugins/highshelfiir2.h"
#include "rw/audio/core/mixer.h"
#include "rw/audio/core/samplebuffer.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Runs every channel of the mixer's source buffer through the high shelf into the destination buffer,
  recalculating the coefficients when the shelf frequency or gain changed, then swaps the buffers. A shelf at or
  above 0.999 pi (near Nyquist) or a gain of exactly 1 has no effect: the signal passes unchanged, and the filter
  histories are cleared when the filter was running, so it restarts cleanly.
  \param pPlugIn  The high shelf plug-in.
  \param pMixer   The mixer running the voice.
  \return         BUFFERSTATUS_AVAILABLE.
*/
// 0x83173420
BufferStatus HighShelfIir2::Process(PlugIn *pPlugIn, Mixer *pMixer, bool)
{
    HighShelfIir2 *pThis = static_cast<HighShelfIir2 *>(pPlugIn);

    // Shelf frequency in radians per sample.
    float w = pThis->mAttribute[ATTRIBUTE_SETFREQUENCY].f32 / pMixer->GetOutputSampleRate() * (2.0f * PI);

    if (w >= 0.999f * PI || pThis->mAttribute[ATTRIBUTE_SETGAIN].f32 == 1.0f)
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
        return BUFFERSTATUS_AVAILABLE;
    }

    float gain = pThis->mAttribute[ATTRIBUTE_SETGAIN].f32;

    if (pThis->mFilterState == FILTERSTATE_OFF)
        pThis->mFilterState = FILTERSTATE_ON;

    // Clamp the shelf just above 0 radians.
    if (w < 0.001f * PI)
        w = 0.001f * PI;

    if (w != pThis->mLastNormalizedFrequency || gain != pThis->mLastGain)
    {
        pThis->CalculateFilterCoefficients(w, gain);
        pThis->mLastGain = pThis->mAttribute[ATTRIBUTE_SETGAIN].f32;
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
