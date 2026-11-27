// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::MsImaAdpcm: block codec of Microsoft IMA ADPCM audio (512-byte blocks per channel).
/// The rwmovie_imaadpcm library shipped without debug info, so this file was rebuilt from the binary (class and
/// member names from the Skate 2 PDB, rwmovie 3.01.01, which names this header; its inline members are the
/// out-of-line copies audiodecoder_msimaadpcm.obj emits).

#ifndef RWMOVIE_IMAADPCM_UTILS_MSIMAADPCM_H
#define RWMOVIE_IMAADPCM_UTILS_MSIMAADPCM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "imaadpcm.h"

namespace rw {
namespace movie {

/// Microsoft IMA ADPCM block codec for mono or stereo 16-bit little-endian PCM: each block holds BLOCK_SIZE
/// bytes per channel, a ChannelHeader per channel (its first sample and step index) and the codes of the other
/// SAMPLES_PER_BLOCK - 1 samples, low nibble first; stereo blocks interleave the channels in runs of
/// STEREO_INTERLEAVE_SIZE samples (4 bytes). Encode buffers samples until a block is full.
class MsImaAdpcm
{
public:
    /// Header of one channel at the start of a block.
    struct ChannelHeader
    {
        short predictor;
        unsigned char stepIndex;
        unsigned char reserved;
    };

private:
    static const unsigned int BLOCK_SIZE = 512;
    static const unsigned int SAMPLES_PER_BLOCK = 1017;
    static const unsigned int STEREO_INTERLEAVE_SIZE = 8;
    ImaAdpcm mLeft;
    ImaAdpcm mRight;
    unsigned int mNumChannels;
    unsigned int mNumBufferSamples;
    short mBuffer[2034];

public:
    MsImaAdpcm(unsigned int numChannels);

    /**
      \brief Returns the size of one encoded block: BLOCK_SIZE bytes per channel.
    */
    // 0x839DD5D8
    unsigned int GetBlockSize()
    {
        return BLOCK_SIZE * mNumChannels;
    }

    /**
      \brief Returns the number of samples (per channel) one block holds.
    */
    // 0x839DD5E8
    unsigned int GetSamplesPerBlock()
    {
        return SAMPLES_PER_BLOCK;
    }

    void EncodeInit(short *samplesLE, unsigned int numSamples);

    unsigned int Encode(short *samplesLE, unsigned int numSamples, unsigned char *output);

    unsigned int EncodeTerm(unsigned char *output);

    unsigned int Decode(unsigned char *input, unsigned int inputSize, short *samplesLE);

    unsigned char *EncodeBlock(short *samplesLE, unsigned char *output);

    unsigned char *DecodeBlock(unsigned char *input, short *samplesLE);

private:
    unsigned char *WriteHeader(short *samplesLE, unsigned char *output);

    unsigned char *ReadHeader(unsigned char *input);
};

} // namespace movie
} // namespace rw

#endif // RWMOVIE_IMAADPCM_UTILS_MSIMAADPCM_H
