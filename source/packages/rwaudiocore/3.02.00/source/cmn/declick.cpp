// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::DeClick: fades out per-channel DC offsets over the first 16 samples of a sample buffer.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj)
/// along EAAudioCore's declick.cpp (a later version of the same code; this one has no assert).

#include "rw/audio/core/system.h"
#include "rw/audio/core/samplebuffer.h"
#include "declick.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief DeClick by reducing the DC offset in each channel down to 0 over 16 samples, by mixing it with the start of
         the buffer. Handles several channel blocks at once, so there is one DC offset per channel.
  \param pDestSampleBuffer  The sample buffer (at least 16 samples per channel).
  \param pDcOffsets         One DC offset per channel; each is cleared.
  \param numChannels        Number of channels.
  \param destBufferSamples  Samples per channel in the buffer (unused in this version).
*/
// 0x831411A8
void DeClick(SampleBuffer *pDestSampleBuffer, float *pDcOffsets, unsigned int numChannels,
    unsigned int destBufferSamples)
{
    for (unsigned int i = 0; i < numChannels; i++)
    {
        float *pDst = pDestSampleBuffer->LockChannel(i);

        // Use 16 values for now, may want to try more in the future.
        pDst[0]  += pDcOffsets[i] * (16.0f / 17.0f);
        pDst[1]  += pDcOffsets[i] * (15.0f / 17.0f);
        pDst[2]  += pDcOffsets[i] * (14.0f / 17.0f);
        pDst[3]  += pDcOffsets[i] * (13.0f / 17.0f);
        pDst[4]  += pDcOffsets[i] * (12.0f / 17.0f);
        pDst[5]  += pDcOffsets[i] * (11.0f / 17.0f);
        pDst[6]  += pDcOffsets[i] * (10.0f / 17.0f);
        pDst[7]  += pDcOffsets[i] * (9.0f / 17.0f);
        pDst[8]  += pDcOffsets[i] * (8.0f / 17.0f);
        pDst[9]  += pDcOffsets[i] * (7.0f / 17.0f);
        pDst[10] += pDcOffsets[i] * (6.0f / 17.0f);
        pDst[11] += pDcOffsets[i] * (5.0f / 17.0f);
        pDst[12] += pDcOffsets[i] * (4.0f / 17.0f);
        pDst[13] += pDcOffsets[i] * (3.0f / 17.0f);
        pDst[14] += pDcOffsets[i] * (2.0f / 17.0f);
        pDst[15] += pDcOffsets[i] * (1.0f / 17.0f);

        // Clear out DC offsets here as a convenience to calling code.
        pDcOffsets[i] = 0.0f;

        // Advance to next channel (dead: the next channel is locked by index).
        pDst += destBufferSamples;

        pDestSampleBuffer->UnlockChannel(i);
    }
}

} // namespace core
} // namespace audio
} // namespace rw
