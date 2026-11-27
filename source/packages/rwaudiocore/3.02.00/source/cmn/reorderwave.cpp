// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::ReOrderRwAudioCoreToWave: interleaves the mixer's channels into the wave channel order.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// so the names of the locals are reconstructions (Skate 2 parameter names).

#include "reorderwave.h"
#include "rw/audio/core/samplebuffer.h"
#include "ibase.h"

namespace rw {
namespace audio {
namespace core {

/// Speaker positions of an interleaved wave frame (WAVEFORMATEXTENSIBLE order).
enum
{
    WAVE_FRONT_LEFT = 0,
    WAVE_FRONT_RIGHT = 1,
    WAVE_FRONT_CENTER = 2,
    WAVE_LOW_FREQUENCY = 3,
    WAVE_BACK_LEFT = 4,
    WAVE_BACK_RIGHT = 5
};

/**
  \brief Interleaves the channels of a sample buffer into wave order. The audio core's 5.1 channel order is front
         left, center, front right, surround left, surround right, LFE; quad and stereo are already in wave order.
         Other channel counts than 1, 2, 4 and 6 are not converted.
  \param pDst              Receives numSamples interleaved frames.
  \param pSrcSampleBuffer  The mixer's channels.
  \param numChannels       Channels (1, 2, 4 or 6).
  \param numSamples        Samples per channel.
*/
// 0x831475D8
void ReOrderRwAudioCoreToWave(float *pDst, SampleBuffer *pSrcSampleBuffer, unsigned int numChannels, unsigned int numSamples)
{
    if (numChannels == 6)
    {
        float *pFrontLeft = pSrcSampleBuffer->LockChannel(0);
        float *pCenter = pSrcSampleBuffer->LockChannel(1);
        float *pFrontRight = pSrcSampleBuffer->LockChannel(2);
        float *pSurroundRight = pSrcSampleBuffer->LockChannel(4);
        float *pSurroundLeft = pSrcSampleBuffer->LockChannel(3);
        float *pLowFrequency = pSrcSampleBuffer->LockChannel(5);
        float *pEnd = pFrontRight + numSamples;
        while (pFrontRight < pEnd)
        {
            pDst[WAVE_FRONT_CENTER] = *pCenter++;
            pDst[WAVE_FRONT_RIGHT] = *pFrontRight++;
            pDst[WAVE_BACK_RIGHT] = *pSurroundRight++;
            pDst[WAVE_BACK_LEFT] = *pSurroundLeft++;
            pDst[WAVE_FRONT_LEFT] = *pFrontLeft++;
            pDst[WAVE_LOW_FREQUENCY] = *pLowFrequency++;
            pDst += 6;
        }
    }
    else if (numChannels == 4)
    {
        float *pFrontLeft = pSrcSampleBuffer->LockChannel(0);
        float *pFrontRight = pSrcSampleBuffer->LockChannel(1);
        float *pBackLeft = pSrcSampleBuffer->LockChannel(2);
        float *pBackRight = pSrcSampleBuffer->LockChannel(3);
        float *pEnd = pFrontRight + numSamples;
        while (pFrontRight < pEnd)
        {
            pDst[1] = *pFrontRight++;
            pDst[3] = *pBackRight++;
            pDst[2] = *pBackLeft++;
            pDst[0] = *pFrontLeft++;
            pDst += 4;
        }
    }
    else if (numChannels == 2)
    {
        float *pLeft = pSrcSampleBuffer->LockChannel(0);
        float *pRight = pSrcSampleBuffer->LockChannel(1);
        float *pEnd = pRight + numSamples;
        while (pRight < pEnd)
        {
            pDst[1] = *pRight++;
            pDst[0] = *pLeft++;
            pDst += 2;
        }
    }
    else if (numChannels == 1)
    {
        MemCpy(pDst, pSrcSampleBuffer->LockChannel(0), numSamples * sizeof(float));
    }
}

} // namespace core
} // namespace audio
} // namespace rw
