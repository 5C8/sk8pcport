// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Xas1Dec, the EA XAS version 1 ADPCM decoder ('Xas1').
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary: the file name comes from
/// rwaudiocore 2.11.00's header of the same name (Burnout Headers), the types themselves are the Skate 1 PDB's.

#ifndef RW_AUDIO_CORE_DECODERS_DECXAS1_H
#define RW_AUDIO_CORE_DECODERS_DECXAS1_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/audio/core/plugins/packetplayer.h"

namespace rw {
namespace audio {
namespace core {

/// Decoder of EA XAS version 1 ADPCM data.
class Xas1Dec : public Decoder
{
public:
    // In-class values (their storage comes from codegen.obj in the map, the first game unit that uses them): 'Xas1' and the block sizes.
    static const unsigned int GUID = ((static_cast<int>('X') << 24) | (static_cast<int>('a') << 16) | (static_cast<int>('s') << 8) | static_cast<int>('1'));
private:
    static const unsigned char SAMPLES_PER_BLOCK = 32;
    static const unsigned char BYTES_PER_BLOCK = 19;
    static const unsigned char BLOCKS_PER_GROUP = 4;
    static const unsigned char SAMPLES_PER_GROUP = SAMPLES_PER_BLOCK * BLOCKS_PER_GROUP;
    static const unsigned char BYTES_PER_GROUP = BYTES_PER_BLOCK * BLOCKS_PER_GROUP;
    static DecoderDesc sDecoderDesc;
    static const float sShiftMulLut[13];
    static const float sFilterPairs[4][2];
    unsigned char *mpEncodedSample;
    int mRemainingSamples;

public:
    static DecoderDesc *GetDecoderDesc();

private:
    /**
      \brief Instance size and alignment of the decoder (DecoderDesc::pGetSize).
      \param numChannels  Number of channels (unused).
      \param pAlignment   Receives the alignment of the instance.
      \return             The instance size.
    */
    // 0x83128A40
    static unsigned int GetSize(unsigned int numChannels, unsigned int *pAlignment)
    {
        (void)numChannels;
        *pAlignment = 16;
        return sizeof(Xas1Dec);
    }

    static bool CreateInstanceEvent(Decoder *);

public:
    static int DecodeEvent(Decoder *, SampleBuffer *, int);

private:
    // 0x83128A50
    void Reset()
    {
        mRemainingSamples = 0;
        mpEncodedSample = 0;
    }

    void DecodeChannel(unsigned char *, float *);

public:
    Xas1Dec();

    virtual ~Xas1Dec();
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_DECODERS_DECXAS1_H
