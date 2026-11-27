// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::LowPassFir64: the FIR low pass plug-in's processing.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file name and Process's place come from the Skate 2 PDB (rwaudiocore 4.04.00, lowpassfir64process.cpp:34),
/// the names of the locals are reconstructions.

#include "rw/audio/core/plugins/lowpassfir64.h"
#include "rw/audio/core/mixer.h"
#include "rw/audio/core/private/fir64.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Runs the mixer's frame through the low pass filter, recalculating the coefficients when the cutoff
  changed. A cutoff at or above the Nyquist frequency bypasses the filter: the signal passes unchanged, and the
  filter history is cleared when the filter was running, so it restarts cleanly.
  \param pPlugIn  The low pass plug-in.
  \param pMixer   The mixer running the voice.
  \return         BUFFERSTATUS_AVAILABLE.
*/
// 0x83173700
BufferStatus LowPassFir64::Process(PlugIn *pPlugIn, Mixer *pMixer, bool)
{
    LowPassFir64 *pThis = static_cast<LowPassFir64 *>(pPlugIn);
    Fir64 *pFir64 = reinterpret_cast<Fir64 *>(reinterpret_cast<unsigned int>(pThis) + pThis->mFir64Offset);

    // Cutoff in radians per sample.
    float w = pThis->mAttribute[ATTRIBUTE_SETFREQUENCY].f32 / pMixer->GetOutputSampleRate() * (2.0f * PI);

    if (w >= PI)
    {
        // Cutoff at or above Nyquist: bypass. Clear the history if the last frame was filtered.
        if (pThis->mLastNormalizedFrequency < PI)
            pFir64->ClearBuffer();

        pThis->mLastNormalizedFrequency = w;
        return BUFFERSTATUS_AVAILABLE;
    }

    if (w < 0.0f)
        w = 0.0f;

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
