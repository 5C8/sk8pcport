// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::ReverbIR1: the impulse response reverb plug-in's processing.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file name comes from the Skate 2 PDB file list (rwaudiocore 4.04.00).

#include "rw/audio/core/plugins/reverbir1.h"
#include "rw/audio/core/mixer.h"
#include "rw/audio/core/samplebuffer.h"
#include "../cmn/ibase.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Off, the voice's buffer is silenced; on, the source runs through the convolution engine into the
  destination and the buffers are swapped.
  \param pPlugIn  The reverb plug-in.
  \param pMixer   The mixer running the voice.
  \return         BUFFERSTATUS_AVAILABLE.
*/
// 0x831746E0
BufferStatus ReverbIR1::Process(PlugIn *pPlugIn, Mixer *pMixer, bool)
{
    ReverbIR1 *pThis = static_cast<ReverbIR1 *>(pPlugIn);
    SampleBuffer *pSrcSampleBuffer = pMixer->GetSrcSampleBuffer();

    switch (pThis->mFilterState)
    {
    case FILTERSTATE_OFF:
        for (unsigned int channel = 0; channel < static_cast<unsigned int>(pThis->GetOutputChannels()); channel++)
            MemSet(pSrcSampleBuffer->LockChannel(channel), 0, MIXER_FRAME_SIZE * sizeof(float));
        break;

    case FILTERSTATE_ON:
        pThis->mFastFirEngine[0].Filter(pSrcSampleBuffer, pMixer->GetDstSampleBuffer(), pThis->GetSystem());
        pMixer->SwapBuffers();
        break;

    default:
        break;
    }

    return BUFFERSTATUS_AVAILABLE;
}

} // namespace core
} // namespace audio
} // namespace rw
