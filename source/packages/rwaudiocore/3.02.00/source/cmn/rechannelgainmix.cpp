// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::ReChannelGainMix: folds a submix to another channel count with a gain, adding into the
/// destination.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// Skate 2 and Skate It put ReChannelGainMix in rechannelgainmix.cpp (rwaudiocore 4.04.00); the body follows
/// EAAudioCore's rechannelgainmix.cpp with this version's FoldDownMapper getters (inlined in the binary).

#include "rechannelgainmix.h"
#include "mixwithgain.h"
#include "folddownmapper.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Mixes each source channel into the destination channels the fold-down tables map it to, scaled by the
         gain and the mapping's fold-down gain.
  \param pDst          Destination channel buffers (mixed into).
  \param pSrc          Source channel buffers.
  \param gain          Gain applied to every mapping.
  \param dstChannels   Destination channel count.
  \param srcChannels   Source channel count.
  \param numSamples    Samples per channel.
*/
// 0x83146A78
void ReChannelGainMix(float *pDst[], float *pSrc[], float gain, unsigned int dstChannels,
    unsigned int srcChannels, unsigned int numSamples)
{
    const FoldDownMapper::FoldDownGroup *pFoldDownGroup =
        FoldDownMapper::GetFoldDownGroup(srcChannels, dstChannels);

    for (unsigned int i = pFoldDownGroup->mappingStartIndex; i <= pFoldDownGroup->mappingEndIndex; i++)
    {
        const FoldDownMapper::FoldDownMap *pFoldDownMap = FoldDownMapper::GetFoldDownMap(i);

        const float foldDownGain = FoldDownMapper::GetFoldDownGain(
            static_cast<FoldDownMapper::FOLDDOWNGAIN>(pFoldDownMap->foldDownGain));

        MixWithGain(pDst[pFoldDownMap->destinationChannel], pSrc[pFoldDownMap->sourceChannel],
            foldDownGain * gain, numSamples);
    }
}

} // namespace core
} // namespace audio
} // namespace rw
