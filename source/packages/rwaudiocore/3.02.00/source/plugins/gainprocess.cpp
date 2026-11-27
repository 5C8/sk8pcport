// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Gain: the gain plug-in's processing (the tool-side description is in gaintoolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name and Process's place come from the Skate 2 PDB (rwaudiocore 4.04.00, gainprocess.cpp:27).

#include "rw/audio/core/plugins/gain.h"
#include "rw/audio/core/mixer.h"
#include "rw/audio/core/samplebuffer.h"
#include "rw/audio/core/system.h"
#include "../cmn/ibase.h"
#include "../cmn/copywithgain.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Applies the gain to every channel of the mixer's source buffer into its destination buffer, ramping
  from the previous frame's gain to the current one so a change does not click, then swaps the buffers.
  \param pPlugIn        The gain plug-in.
  \param pMixer         The mixer running the voice.
  \param discontinuity  True when the stream restarted: the gain is applied at once, without a ramp.
  \return               BUFFERSTATUS_AVAILABLE.
*/
// 0x8315CCE0
BufferStatus Gain::Process(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity)
{
    Gain *pThis = static_cast<Gain *>(pPlugIn);
    SampleBuffer *pSrcBuffer = pMixer->GetSrcSampleBuffer();
    SampleBuffer *pDstBuffer = pMixer->GetDstSampleBuffer();

    if (discontinuity)
    {
        pThis->mPreviousGain = pThis->mAttribute[ATTRIBUTE_SETGAIN].f32;
    }

    unsigned int numChannels = pThis->GetOutputChannels();

    // CopyWithGainRamp steps the gain once per vector of four samples.
    float gainIncrement = (pThis->mAttribute[ATTRIBUTE_SETGAIN].f32 - pThis->mPreviousGain) * (4.0f / MIXER_FRAME_SIZE);

    for (unsigned int channel = 0; channel < numChannels; ++channel)
    {
        CopyWithGainRamp(pDstBuffer->LockChannel(channel), pSrcBuffer->LockChannel(channel), pThis->mPreviousGain,
            gainIncrement, MIXER_FRAME_SIZE);
    }

    pMixer->SwapBuffers();
    pThis->mPreviousGain = pThis->mAttribute[ATTRIBUTE_SETGAIN].f32;
    return BUFFERSTATUS_AVAILABLE;
}

} // namespace core
} // namespace audio
} // namespace rw
