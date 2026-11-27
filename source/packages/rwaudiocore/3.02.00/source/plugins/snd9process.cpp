// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Snd9Service: the SND9 service plug-in's processing, which hands the frame SND9 mixed to the voice.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name and Process's place come from the Skate 2 PDB (rwaudiocore 4.04.00, snd9process.cpp:30).

#include <xtl.h>
#include "rw/audio/core/plugins/snd9.h"
#include "rw/audio/core/mixer.h"
#include "rw/audio/core/samplebuffer.h"
#include "rw/audio/core/system.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Copies the frame the timer client mixed (one block per SND9 output channel) to the voice's output
  channels in the mixer's destination buffer, then swaps the buffers.
  \param pPlugIn  The Snd9Service.
  \param pMixer   The mixer running the voice.
  \return         BUFFERSTATUS_AVAILABLE.
*/
// 0x83161E60
BufferStatus Snd9Service::Process(PlugIn *pPlugIn, Mixer *pMixer, bool)
{
    Snd9Service *pThis = static_cast<Snd9Service *>(pPlugIn);
    SampleBuffer *pDstBuffer = pMixer->GetDstSampleBuffer();

    // Output channel n takes mix buffer block n (CreateInstance laid mpMixBuf out in this order).
    XMemCpy(pDstBuffer->LockChannel(0), pThis->mpMixBuf[4], MIXER_FRAME_SIZE * sizeof(float));
    XMemCpy(pDstBuffer->LockChannel(1), pThis->mpMixBuf[0], MIXER_FRAME_SIZE * sizeof(float));
    XMemCpy(pDstBuffer->LockChannel(2), pThis->mpMixBuf[1], MIXER_FRAME_SIZE * sizeof(float));
    XMemCpy(pDstBuffer->LockChannel(3), pThis->mpMixBuf[3], MIXER_FRAME_SIZE * sizeof(float));
    XMemCpy(pDstBuffer->LockChannel(4), pThis->mpMixBuf[2], MIXER_FRAME_SIZE * sizeof(float));
    XMemCpy(pDstBuffer->LockChannel(5), pThis->mpMixBuf[5], MIXER_FRAME_SIZE * sizeof(float));

    pMixer->SwapBuffers();
    return BUFFERSTATUS_AVAILABLE;
}

} // namespace core
} // namespace audio
} // namespace rw
