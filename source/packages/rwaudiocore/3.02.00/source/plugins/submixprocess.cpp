// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::SubMix: the submix plug-in's processing (outputs what the routes and sends mixed into it).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file name comes from the Skate 2 PDB file list (rwaudiocore 4.04.00).

#include "rw/audio/core/plugins/submix.h"
#include "rw/audio/core/mixer.h"
#include "rw/audio/core/samplebuffer.h"
#include "../cmn/ibase.h"
#include "../cmn/declick.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Outputs the submix: copies the mix buffer into the voice's buffer (declicking when a feeding plug-in
  disconnected), then clears the mix buffer for the next frame.
  \param pPlugIn  The submix plug-in.
  \param pMixer   The mixer running the voice.
  \return         BUFFERSTATUS_AVAILABLE.
*/
// 0x83162650
BufferStatus SubMix::Process(PlugIn *pPlugIn, Mixer *pMixer, bool)
{
    SubMix *pThis = static_cast<SubMix *>(pPlugIn);

    pMixer->SwapBuffers();
    SampleBuffer *pSrcSampleBuffer = pMixer->GetSrcSampleBuffer();

    for (unsigned int channel = 0; channel < static_cast<unsigned int>(pThis->GetOutputChannels()); channel++)
    {
        MemCpy(pSrcSampleBuffer->LockChannel(channel), pThis->mpSubMixBuffer + channel * MIXER_FRAME_SIZE,
            MIXER_FRAME_SIZE * sizeof(float));
    }

    if (pThis->mDeClickRequired)
    {
        DeClick(pSrcSampleBuffer, pThis->mDeClickValueTotal, pThis->GetOutputChannels(), MIXER_FRAME_SIZE);
        pThis->mDeClickRequired = false;
    }

    MemSet(pThis->mpSubMixBuffer, 0, pThis->GetOutputChannels() * MIXER_FRAME_SIZE * sizeof(float));
    return BUFFERSTATUS_AVAILABLE;
}

} // namespace core
} // namespace audio
} // namespace rw
