// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Send: the send plug-in's processing (the tool-side description is in sendtoolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 PDB (rwaudiocore 4.04.00, sendprocess.cpp).

#include "rw/audio/core/plugins/send.h"
#include "rw/audio/core/channel.h"
#include "rw/audio/core/mixer.h"
#include "rw/audio/core/samplebuffer.h"
#include "../cmn/ibase.h"
#include "../cmn/rechannelgainmix.h"
#include "../cmn/rechannelgainmixramp.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Mixes the mixer's source buffer, scaled by the gain, into the connected submix's buffer (folded to the
  submix's channel count), ramping from the previous frame's gain when the gain changed. The source buffer passes
  through unchanged. The last sample of each channel is kept for the declick on disconnection.
  \param pPlugIn        The send plug-in.
  \param pMixer         The mixer running the voice.
  \param discontinuity  True when the stream restarted: the gain is applied at once, without a ramp.
  \return               BUFFERSTATUS_AVAILABLE.
*/
// 0x83161968
BufferStatus Send::Process(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity)
{
    Send *pThis = static_cast<Send *>(pPlugIn);

    // A send that was not connected in the previous frame starts without a ramp too.
    if (discontinuity || pThis->mDiscontinuity)
    {
        pThis->mPreviousGain = pThis->mAttribute[ATTRIBUTE_SETGAIN].f32;
        pThis->mDiscontinuity = 0;
    }

    unsigned int numSubMixChannels = pThis->mSubMixConnector.GetNumSubMixChannels();

    if (numSubMixChannels == 0)
    {
        // Not connected: ramp-free start on the next connected frame.
        pThis->mDiscontinuity = 1;
    }
    else
    {
        float *pSrcPointers[MAX_CHANNELS];
        float *pDstPointers[MAX_CHANNELS];
        unsigned int srcChannels = pThis->GetInputChannels();
        float *pSubMixBuffer = pThis->mSubMixConnector.GetSubMixBuffer();
        SampleBuffer *pSrcSampleBuffer = pMixer->GetSrcSampleBuffer();

        for (unsigned int i = 0; i < srcChannels; i++)
            pSrcPointers[i] = pSrcSampleBuffer->LockChannel(i);

        // The submix buffer holds one mixer frame per channel.
        for (unsigned int i = 0; i < numSubMixChannels; i++)
            pDstPointers[i] = pSubMixBuffer + i * MIXER_FRAME_SIZE;

        float gain = pThis->mAttribute[ATTRIBUTE_SETGAIN].f32;
        float previousGain = pThis->mPreviousGain;

        if (gain != previousGain)
        {
            ReChannelGainMixRamp(pDstPointers, pSrcPointers, gain, previousGain, numSubMixChannels, srcChannels,
                MIXER_FRAME_SIZE);
        }
        else
        {
            ReChannelGainMix(pDstPointers, pSrcPointers, gain, numSubMixChannels, srcChannels, MIXER_FRAME_SIZE);
        }

        pThis->mPreviousGain = pThis->mAttribute[ATTRIBUTE_SETGAIN].f32;

        // Keep the last sample of each channel for the declick when the send disconnects.
        for (unsigned int i = 0; i < srcChannels; i++)
            pThis->mDeClickValue[i] = pSrcPointers[i][MIXER_FRAME_SIZE - 1] * pThis->mAttribute[ATTRIBUTE_SETGAIN].f32;
    }

    return BUFFERSTATUS_AVAILABLE;
}

} // namespace core
} // namespace audio
} // namespace rw
