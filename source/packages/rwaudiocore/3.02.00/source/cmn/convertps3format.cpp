// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::ConvertRwAudioCoreToPs3Format: interleaves six mixer channels into the PS3 eight channel layout.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names source\cmn\convertps3format.cpp; the function (out of line, not called in this
/// Xenon build) sits between compressorlimiter1process.cpp's and copywithgain.cpp's code, as this file sits in the
/// bulk unit's alphabetical order.

#include "convertps3format.h"
#include "rw/audio/core/samplebuffer.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Interleaves the first six channels of a sample buffer into frames of eight floats in the PS3 order (left,
  right, center, LFE, left surround, right surround, then two silent channels). The mixer's channel order is front
  left, center, front right, rear left, rear right, LFE.
  \param pDst           The interleaved output, numSamples frames of eight floats.
  \param pSampleBuffer  The mixer's sample buffer.
  \param numSamples     Samples per channel to convert.
*/
// 0x831407D8
void ConvertRwAudioCoreToPs3Format(float *pDst, SampleBuffer *pSampleBuffer, unsigned int numSamples)
{
    float *pFrontLeft = pSampleBuffer->LockChannel(0);
    float *pCenter = pSampleBuffer->LockChannel(1);
    float *pFrontRight = pSampleBuffer->LockChannel(2);
    float *pRearLeft = pSampleBuffer->LockChannel(3);
    float *pRearRight = pSampleBuffer->LockChannel(4);
    float *pLfe = pSampleBuffer->LockChannel(5);

    // The front right channel's pointer is the loop counter.
    float *pFrontRightEnd = pFrontRight + numSamples;
    while (pFrontRight < pFrontRightEnd)
    {
        pDst[2] = *pCenter++;
        pDst[1] = *pFrontRight++;
        pDst[5] = *pRearRight++;
        pDst[4] = *pRearLeft++;
        pDst[0] = *pFrontLeft++;
        pDst[3] = *pLfe++;
        pDst[7] = 0.0f;
        pDst[6] = 0.0f;
        pDst += 8;
    }
}

} // namespace core
} // namespace audio
} // namespace rw
