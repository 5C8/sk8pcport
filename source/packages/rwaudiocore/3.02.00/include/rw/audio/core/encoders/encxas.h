// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::XasEnc, the EA XAS (version 0) ADPCM encoder ('Xas0').
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary: rwaudiocore 2.11.00 has no such header; file name and class layout are reconstructions (strip21: name UNPROVEN, emitted between the Pcm16BigEnc and Xas1Enc inlines), members follow Xas1Enc.

#ifndef RW_AUDIO_CORE_ENCODERS_ENCXAS_H
#define RW_AUDIO_CORE_ENCODERS_ENCXAS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/audio/core/channel.h"
#include "rw/audio/core/plugins/packetplayer.h"

namespace rw {
namespace audio {
namespace core {

/// Encoder to EA XAS (version 0) ADPCM data: one 32-sample, 19-byte block per channel. Only the library knows it
/// (no Skate 1 PDB type; RegisterAllEncoders does not register it). Layout from CreateInstance 0x831811D8 (0x324
/// bytes allocated: the Encoder base, then mResidualSamples at 0x20 and the residue buffer at 0x24, as Encode
/// 0x8315ABD8 reads them). Its constructor 0x83163FC8 and destructor 0x83164300 are implicit (map f i).
class XasEnc : public Encoder
{
public:
    // 'Xas0' (.rdata 0x8229FB60 = 0x58617330). Only GUID, XAS_BLOCKSAMPLES and XAS_BLOCKBYTES have storage in the
    // binary (BB_runtime.rwaudiocore.obj, 0x8229FB60..0x8229FB65).
    static const unsigned int GUID = ((static_cast<int>('X') << 24) | (static_cast<int>('a') << 16) | (static_cast<int>('s') << 8) | static_cast<int>('0'));
private:
    static const unsigned char XAS_BLOCKSAMPLES = 32;
    static const unsigned char XAS_BLOCKBYTES = 19;
    static EncoderDesc sEncoderDesc;
    static const float sFilterPairs[4][2];
    int mResidualSamples;
    float mResidueBuffer[MAX_CHANNELS * XAS_BLOCKSAMPLES];

public:
    static EncoderDesc *GetEncoderDesc();

    virtual int Encode(float *pSrc, unsigned char *pDst, int numSamplesIn, int *pBytesEncoded, void *pSeekData, int *pSeekDataBytes);

    virtual int Flush(unsigned char *pDst, int *pBytesEncoded, void *pSeekData, int *pSeekDataBytes);

private:
    static Encoder *CreateInstance(int numChannels, int sampleRate, System *pSystem);

    void EncodeBlock(float *pSrc, unsigned char *pDst, int channels);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_ENCODERS_ENCXAS_H
