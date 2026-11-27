// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Pcm16BigEnc, the big-endian 16-bit PCM encoder ('P6B0').
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary: the file name comes from rwaudiocore 2.11.00's header of the same name (Burnout Headers), the type itself is the Skate 1 PDB's (moved here from plugins/packetplayer.h).

#ifndef RW_AUDIO_CORE_ENCODERS_ENCPCM16BIG_H
#define RW_AUDIO_CORE_ENCODERS_ENCPCM16BIG_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/audio/core/plugins/packetplayer.h"

namespace rw {
namespace audio {
namespace core {

/// Encoder to big-endian 16-bit PCM data.
class Pcm16BigEnc : public Encoder
{
public:
    // In-class as the 2.11.00 reference ('P6B0' = 0x50364230; storage from codegen.obj in the map).
    static const unsigned int GUID = ((static_cast<int>('P') << 24) | (static_cast<int>('6') << 16) | (static_cast<int>('B') << 8) | static_cast<int>('0'));
private:
    static EncoderDesc sEncoderDesc;

public:
    static EncoderDesc *GetEncoderDesc();

    virtual int Encode(float *pSrc, unsigned char *pDst, int numSamplesIn, int *pBytesEncoded, void *pSeekData, int *pSeekDataBytes);

    virtual int Flush(unsigned char *pDst, int *pBytesEncoded, void *pSeekData, int *pSeekDataBytes);

private:
    friend class EncoderRegistry;

    static Encoder *CreateInstance(int numChannels, int sampleRate, System *pSystem);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_ENCODERS_ENCPCM16BIG_H
