// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::MatrixPanner: the matrix panner plug-in's channel map and processing.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file name comes from the Skate 2 PDB (rwaudiocore 4.04.00), the code follows EAAudioCore's
/// matrixpannerprocess.cpp (which also defines sConfigChannelMap: .data 0x8447AA9C, after matrixpanner.cpp's data).

#include "rw/audio/core/plugins/matrixpanner.h"
#include "rw/audio/core/mixer.h"
#include "rw/audio/core/samplebuffer.h"
#include "../cmn/ibase.h"
#include "../cmn/copywithgain.h"

namespace rw {
namespace audio {
namespace core {

/// Maps the output channels of each configuration to the fixed attribute indexes (255: unused).
/// 1x2 = L[0],R[2]; 1x4 = L[0],R[2],RL[3],RR[4]; 1x6 = 1:1.
unsigned char MatrixPanner::sConfigChannelMap[3][6] =
{
    // 1x2
    {
        0, 2, 255, 255, 255, 255
    },
    // 1x4
    {
        0, 2, 3, 4, 255, 255
    },
    // 1x6
    {
        0, 1, 2, 3, 4, 5
    }
};

/**
  \brief Copies the mono source into every output channel with that speaker's gain, ramping from the gain of the
  previous frame (on a discontinuity there is nothing to declick from, so the gains jump), then swaps the buffers.
  \param pPlugIn        The matrix panner plug-in.
  \param pMixer         The mixer running the voice.
  \param discontinuity  True on the first frame after a discontinuity.
  \return               BUFFERSTATUS_AVAILABLE.
*/
// 0x8315D9C8
BufferStatus MatrixPanner::Process(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity)
{
    MatrixPanner *pThis = static_cast<MatrixPanner *>(pPlugIn);
    SampleBuffer *pSrcSampleBuffer = pMixer->GetSrcSampleBuffer();
    SampleBuffer *pDstSampleBuffer = pMixer->GetDstSampleBuffer();

    // Cache some reused values to help the compiler out.
    unsigned char *pConfigChannelMap = sConfigChannelMap[pThis->mConfigChannelMapIndex];
    unsigned int numChannels = static_cast<unsigned int>(pThis->GetOutputChannels());

    // On the first frame there were no previous samples at another gain to declick from.
    if (discontinuity)
    {
        for (unsigned int i = 0; i < numChannels; i++)
            pThis->mGain[i] = pThis->mAttribute[pConfigChannelMap[i]].f32;
    }

    // Lock the single source channel once.
    float *pSrc = pSrcSampleBuffer->LockChannel(0);

    for (unsigned int i = 0; i < numChannels; i++)
    {
        // Scale the source to each destination channel, ramping if required.
        float newGain = pThis->mAttribute[pConfigChannelMap[i]].f32;
        float gainIncrement = (newGain - pThis->mGain[i]) * (1.0f / static_cast<float>(GAIN_DECLICK_FRAME_SIZE));
        CopyWithGainRamp(pDstSampleBuffer->LockChannel(i), pSrc, pThis->mGain[i], gainIncrement, MIXER_FRAME_SIZE);
        pThis->mGain[i] = newGain;
    }

    pMixer->SwapBuffers();
    return BUFFERSTATUS_AVAILABLE;
}

} // namespace core
} // namespace audio
} // namespace rw
