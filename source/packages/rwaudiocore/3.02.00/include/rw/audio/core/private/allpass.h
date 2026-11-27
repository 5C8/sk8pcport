// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Allpass, the all-pass filter section of the reverb plug-ins.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary: the file name comes from rwaudiocore 2.11.00's header of the same name (Burnout Headers), the type itself is the Skate 1 PDB's (moved here from plugins/packetplayer.h).

#ifndef RW_AUDIO_CORE_PRIVATE_ALLPASS_H
#define RW_AUDIO_CORE_PRIVATE_ALLPASS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/audio/core/plugins/packetplayer.h"

namespace rw {
namespace audio {
namespace core {

/// Allpass filter section of the reverbs: a delay of mM samples with gain mG on a ring buffer per output channel.
class Allpass
{
    int mM;
    float mG;
    float *mpBuffer;
    int mBufferSamples;
    int mBufferIndex0;
    int mOutChannels;
    // In-class as the 2.11.00 reference (.rdata 0x82002D78 = 1; storage from codegen.obj in the map).
    static const int ALLPASSBUFFEREXCESS = 1;

public:
    Allpass();

    int Configure(int delay, float g);

    int Reset();

    int Filter(int numSamples, float *pSrc, float *pDst);

    void ReleaseEvent();

    int SetOutputChannels(int outputChannels);

private:
    ~Allpass();

    int DirectFormII(int samplesThisTime, int bufferIndexM, float *pSrcTemp, float *pDstTemp);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PRIVATE_ALLPASS_H
