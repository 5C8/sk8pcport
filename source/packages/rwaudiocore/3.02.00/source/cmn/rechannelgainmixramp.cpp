// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::ReChannelGainMixRamp: folds a submix to another channel count with a gain ramp, adding into the
/// destination.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// Skate 2 and Skate It put ReChannelGainMixRamp in rechannelgainmixramp.cpp (rwaudiocore 4.04.00); the body
/// follows EAAudioCore's rechannelgainmixramp.cpp with this version's FoldDownMapper getters (inlined in the binary).

#include "rechannelgainmixramp.h"
#include "mixwithgain.h"
#include "folddownmapper.h"
#include "ibase.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Mixes each source channel into the destination channels the fold-down tables map it to, ramping the gain
         from fromGain towards toGain over the declick frame (scaled by the mapping's fold-down gain).
  \param pDst          Destination channel buffers (mixed into).
  \param pSrc          Source channel buffers.
  \param toGain        Gain the ramp heads for.
  \param fromGain      Gain of the first sample.
  \param dstChannels   Destination channel count.
  \param srcChannels   Source channel count.
  \param numSamples    Samples per channel.
*/
// 0x83146B20
void ReChannelGainMixRamp(float *pDst[], float *pSrc[], float toGain, float fromGain,
    unsigned int dstChannels, unsigned int srcChannels, unsigned int numSamples)
{
    // This version divides by one more than the declick frame (the binary's constant is 1/65), so the ramp ends
    // one step short of toGain.
    const float gainIncrement = (toGain - fromGain) * (1.0f / (GAIN_DECLICK_FRAME_SIZE + 1));

    const FoldDownMapper::FoldDownGroup *pFoldDownGroup =
        FoldDownMapper::GetFoldDownGroup(srcChannels, dstChannels);

    for (unsigned int i = pFoldDownGroup->mappingStartIndex; i <= pFoldDownGroup->mappingEndIndex; i++)
    {
        const FoldDownMapper::FoldDownMap *pFoldDownMap = FoldDownMapper::GetFoldDownMap(i);

        const float foldDownGain = FoldDownMapper::GetFoldDownGain(
            static_cast<FoldDownMapper::FOLDDOWNGAIN>(pFoldDownMap->foldDownGain));

        const float newFromGain = foldDownGain * fromGain;
        const float newGainIncrement = foldDownGain * gainIncrement;

        MixWithGainRamp(pDst[pFoldDownMap->destinationChannel], pSrc[pFoldDownMap->sourceChannel],
            newFromGain, newGainIncrement, numSamples);
    }
}

} // namespace core
} // namespace audio
} // namespace rw
