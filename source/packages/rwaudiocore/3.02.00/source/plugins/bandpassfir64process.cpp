// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::BandPassFir64: the FIR band pass plug-in's processing.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file name and Process's place come from the Skate 2 PDB (rwaudiocore 4.04.00, bandpassfir64process.cpp:26),
/// the names of the locals are reconstructions.

#include "rw/audio/core/plugins/bandpassfir64.h"
#include "rw/audio/core/mixer.h"
#include "rw/audio/core/private/fir64.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Runs the mixer's frame through the band pass filter, recalculating the coefficients when the band changed.
  A band that takes in the whole spectrum (see below) bypasses the filter: the signal passes unchanged, and the
  filter history is cleared when the filter was running, so it restarts cleanly.
  \param pPlugIn  The band pass plug-in.
  \param pMixer   The mixer running the voice.
  \return         BUFFERSTATUS_AVAILABLE.
*/
// 0x83172788
BufferStatus BandPassFir64::Process(PlugIn *pPlugIn, Mixer *pMixer, bool)
{
    BandPassFir64 *pThis = static_cast<BandPassFir64 *>(pPlugIn);
    Fir64 *pFir64 = reinterpret_cast<Fir64 *>(reinterpret_cast<unsigned int>(pThis) + pThis->mFir64Offset);

    // Center frequency and bandwidth in radians per sample.
    float sampleRateInverse = 1.0f / pMixer->GetOutputSampleRate();
    float w = pThis->mAttribute[ATTRIBUTE_SETFREQUENCY].f32 * sampleRateInverse * (2.0f * PI);
    float bw = pThis->mAttribute[ATTRIBUTE_SETBANDWIDTH].f32 * sampleRateInverse * (2.0f * PI);

    if (w < 0.0f)
        w = 0.0f;
    else if (w > PI)
        w = PI;

    if (bw < 0.0f)
        bw = 0.0f;

    if ((w <= PI / 2.0f && bw > (PI - w) * 2.0f) || (w > PI / 2.0f && bw > w * 2.0f))
    {
        // Whole spectrum: bypass. Clear the history if the last frame was filtered.
        if (!((pThis->mLastNormalizedFrequency <= PI / 2.0f
                  && pThis->mLastNormalizedBandwidth > (PI - pThis->mLastNormalizedFrequency) * 2.0f)
              || (pThis->mLastNormalizedFrequency > PI / 2.0f
                  && pThis->mLastNormalizedBandwidth > pThis->mLastNormalizedFrequency * 2.0f)))
            pFir64->ClearBuffer();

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

    pFir64->Filter(pMixer, pThis->mCoefficients);
    return BUFFERSTATUS_AVAILABLE;
}

} // namespace core
} // namespace audio
} // namespace rw
