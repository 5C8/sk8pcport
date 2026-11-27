// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::HighPassFir64: the FIR high pass plug-in's processing.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file name and Process's place come from the Skate 2 PDB (rwaudiocore 4.04.00, highpassfir64process.cpp:36),
/// the names of the locals are reconstructions.

#include "rw/audio/core/plugins/highpassfir64.h"
#include "rw/audio/core/mixer.h"
#include "rw/audio/core/private/fir64.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Runs the mixer's frame through the high pass filter, recalculating the coefficients when the cutoff
  changed. A cutoff of 0 (or below) bypasses the filter: the signal passes unchanged, and the filter history is
  cleared when the filter was running, so it restarts cleanly.
  \param pPlugIn  The high pass plug-in.
  \param pMixer   The mixer running the voice.
  \return         BUFFERSTATUS_AVAILABLE.
*/
// 0x831731D0
BufferStatus HighPassFir64::Process(PlugIn *pPlugIn, Mixer *pMixer, bool)
{
    HighPassFir64 *pThis = static_cast<HighPassFir64 *>(pPlugIn);
    Fir64 *pFir64 = reinterpret_cast<Fir64 *>(reinterpret_cast<unsigned int>(pThis) + pThis->mFir64Offset);

    // Cutoff in radians per sample.
    float w = pThis->mAttribute[ATTRIBUTE_SETFREQUENCY].f32 / pMixer->GetOutputSampleRate() * (2.0f * PI);

    if (w <= 0.0f)
    {
        // No cutoff: bypass. Clear the history if the last frame was filtered.
        if (pThis->mLastNormalizedFrequency > 0.0f)
            pFir64->ClearBuffer();

        pThis->mLastNormalizedFrequency = w;
        return BUFFERSTATUS_AVAILABLE;
    }

    if (w > PI)
        w = PI;

    if (w != pThis->mLastNormalizedFrequency)
    {
        pThis->CalculateFilterCoefficients(w);
        pThis->mLastNormalizedFrequency = w;
    }

    pFir64->Filter(pMixer, pThis->mCoefficients);
    return BUFFERSTATUS_AVAILABLE;
}

} // namespace core
} // namespace audio
} // namespace rw
