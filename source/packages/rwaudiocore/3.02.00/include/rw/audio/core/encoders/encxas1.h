// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Xas1Enc, the EA XAS version 1 ADPCM encoder ('Xas1').
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary: the file name comes from rwaudiocore 2.11.00's header of the same name (Burnout Headers), the type itself is the Skate 1 PDB's (moved here from plugins/packetplayer.h).

#ifndef RW_AUDIO_CORE_ENCODERS_ENCXAS1_H
#define RW_AUDIO_CORE_ENCODERS_ENCXAS1_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/audio/core/channel.h"
#include "rw/audio/core/plugins/packetplayer.h"

namespace rw {
namespace audio {
namespace core {

/// Encoder to EA XAS version 1 ADPCM data: blocks of four 32-sample mini blocks (19 bytes each) per channel, each
/// mini block predicted with one of the sFilterPairs coefficient pairs.
class Xas1Enc : public Encoder
{
public:
    // In-class as the 2.11.00 reference (values from their .rdata copies 0x82002E14..0x82002E1D; storage from
    // codegen.obj in the map).
    static const unsigned int GUID = ((static_cast<int>('X') << 24) | (static_cast<int>('a') << 16) | (static_cast<int>('s') << 8) | static_cast<int>('1'));
private:
    static const unsigned char XAS_MINIBLOCKSAMPLES = 32;
    static const unsigned char XAS_MINIBLOCKGROUP = 4;
    static const unsigned char XAS_BLOCKSAMPLES = XAS_MINIBLOCKSAMPLES * XAS_MINIBLOCKGROUP;
    static const unsigned char XAS_MINIBLOCKBYTES = 19;
    static const unsigned char XAS_MINIBLOCKDATABYTES = 15;
    static const unsigned char XAS_BLOCKBYTES = XAS_MINIBLOCKBYTES * XAS_MINIBLOCKGROUP;
    static EncoderDesc sEncoderDesc;
    static const float sFilterPairs[4][2];
    int mResidualSamples;
    float mResidueBuffer[MAX_ROUTE_CHANNELS * XAS_BLOCKSAMPLES];

public:
    static EncoderDesc *GetEncoderDesc();

    virtual int Encode(float *pSrc, unsigned char *pDst, int numSamplesIn, int *pBytesEncoded, void *pSeekData, int *pSeekDataBytes);

    virtual int Flush(unsigned char *pDst, int *pBytesEncoded, void *pSeekData, int *pSeekDataBytes);

private:
    friend class EncoderRegistry;

    static Encoder *CreateInstance(int numChannels, int sampleRate, System *pSystem);

    void EncodeBlock(float *pSrc, unsigned char *pDst, int channels);

    void CustomInterleaveXAS(unsigned char *pSrcBlock, unsigned char *pDstBlock);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_ENCODERS_ENCXAS1_H
