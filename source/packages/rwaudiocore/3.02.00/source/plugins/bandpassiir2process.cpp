// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::BandPassIir2: the second order IIR band pass plug-in's processing.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file name and Process's place come from the Skate 2 PDB (rwaudiocore 4.04.00, bandpassiir2process.cpp:26),
/// the names of the locals are reconstructions.

#include "rw/audio/core/plugins/bandpassiir2.h"
#include "rw/audio/core/mixer.h"
#include "rw/audio/core/samplebuffer.h"

namespace rw {
namespace audio {
namespace core {

/// Lowest normalized frequency and bandwidth the filter accepts (a band at 0 or at the Nyquist frequency would make
/// the filter unstable); the center frequency is kept the same distance below pi.
#define BANDPASSIIR2_MIN_W (PI * 0.001f)

/**
  \brief Runs every channel of the mixer's frame through the band pass filter, recalculating the coefficients when
  the band changed. A band that takes in the whole spectrum (see below) bypasses the filter: the signal passes
  unchanged, and the filter histories are cleared when the filter was running, so it restarts cleanly.
  \param pPlugIn  The band pass plug-in.
  \param pMixer   The mixer running the voice.
  \return         BUFFERSTATUS_AVAILABLE.
*/
// 0x83172920
BufferStatus BandPassIir2::Process(PlugIn *pPlugIn, Mixer *pMixer, bool)
{
    BandPassIir2 *pThis = static_cast<BandPassIir2 *>(pPlugIn);

    // Center frequency and bandwidth in radians per sample.
    float sampleRateInverse = 1.0f / pMixer->GetOutputSampleRate();
    float w = pThis->mAttribute[ATTRIBUTE_SETFREQUENCY].f32 * sampleRateInverse * (2.0f * PI);
    float bw = pThis->mAttribute[ATTRIBUTE_SETBANDWIDTH].f32 * sampleRateInverse * (2.0f * PI);

    if (w < BANDPASSIIR2_MIN_W)
        w = BANDPASSIIR2_MIN_W;
    else if (w > PI - BANDPASSIIR2_MIN_W)
        w = PI - BANDPASSIIR2_MIN_W;

    if (bw < BANDPASSIIR2_MIN_W)
        bw = BANDPASSIIR2_MIN_W;

    if ((w <= PI / 2.0f && bw > (PI - w) * 2.0f) || (w > PI / 2.0f && bw > w * 2.0f))
    {
        // Whole spectrum: bypass. Clear the histories if the last frame was filtered.
        if (!((pThis->mLastNormalizedFrequency <= PI / 2.0f
                  && pThis->mLastNormalizedBandwidth > (PI - pThis->mLastNormalizedFrequency) * 2.0f)
              || (pThis->mLastNormalizedFrequency > PI / 2.0f
                  && pThis->mLastNormalizedBandwidth > pThis->mLastNormalizedFrequency * 2.0f)))
        {
            for (unsigned int channel = 0; channel < static_cast<unsigned int>(pThis->GetOutputChannels()); ++channel)
                pThis->mIir2[channel].ClearBuffer();
        }

        pThis->mLastNormalizedFrequency = w;
        pThis->mLastNormalizedBandwidth = bw;
        return BUFFERSTATUS_AVAILABLE;
    }

    if (w != pThis->mLastNormalizedFrequency || bw != pThis->mLastNormalizedBandwidth)
    {
        pThis->CalculateFilterCoefficients(w, bw);
        pThis->mLastNormalizedFrequency = w;
        pThis->mLastNormalizedBandwidth = bw;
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
