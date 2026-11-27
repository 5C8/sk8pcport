// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::SpeakerFoldDown6x2: folds one mixer frame of 5.1 audio down to stereo.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names source\cmn\speakerfolddown.cpp, and the ALPHA emission order of the bulk unit
/// (scalesamples.cpp < speakerfolddown.cpp < streampool.cpp) fits.

#include "rw/audio/core/system.h"
#include "copywithgain.h"
#include "mixwithgain.h"
#include "speakerfolddown.h"

namespace rw {
namespace audio {
namespace core {

// Channel indices of 5.1 and stereo buffers (rwaudiocore 2.11.00 / EAAudioCore channel.h CHANNELINDEX_* values).
enum
{
    kChannel51FrontLeft = 0,
    kChannel51FrontCenter = 1,
    kChannel51FrontRight = 2,
    kChannel51BackLeft = 3,
    kChannel51BackRight = 4,
    kChannelStereoLeft = 0,
    kChannelStereoRight = 1
};

/**
  \brief Folds a 5.1 mixer frame down to stereo: each side gets its front channel at equal-power gain and the center
         and its back channel at half power (equal power squared). The LFE channel is dropped.
  \param pDstPointers  The two stereo channel buffers (MIXER_FRAME_SIZE samples each; overwritten).
  \param pSrcPointers  The six 5.1 channel buffers.
*/
// 0x83147F88
void SpeakerFoldDown6x2(float *pDstPointers[], float *pSrcPointers[])
{
    // Equal-power gain (EAAudioCore FoldDownMapper FOLDDOWNGAIN_EQUALPOWER); the center and back channels get it
    // twice (the binary has the folded product 0x3EFFEC36).
    const float kEqualPowerGain = 0.707f;

    float *pLeft = pDstPointers[kChannelStereoLeft];
    CopyWithGain(pLeft, pSrcPointers[kChannel51FrontCenter], kEqualPowerGain * kEqualPowerGain, MIXER_FRAME_SIZE);
    MixWithGain(pLeft, pSrcPointers[kChannel51FrontLeft], kEqualPowerGain, MIXER_FRAME_SIZE);
    MixWithGain(pLeft, pSrcPointers[kChannel51BackLeft], kEqualPowerGain * kEqualPowerGain, MIXER_FRAME_SIZE);

    float *pRight = pDstPointers[kChannelStereoRight];
    CopyWithGain(pRight, pSrcPointers[kChannel51FrontCenter], kEqualPowerGain * kEqualPowerGain, MIXER_FRAME_SIZE);
    MixWithGain(pRight, pSrcPointers[kChannel51FrontRight], kEqualPowerGain, MIXER_FRAME_SIZE);
    MixWithGain(pRight, pSrcPointers[kChannel51BackRight], kEqualPowerGain * kEqualPowerGain, MIXER_FRAME_SIZE);
}

} // namespace core
} // namespace audio
} // namespace rw
