// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::FlvImaAdpcm: block codec of Flash video (FLV) ADPCM audio with 4-bit codes.
/// The rwmovie_imaadpcm library shipped without debug info, so this file was rebuilt from the binary (class and
/// member names from the Skate 2 PDB, rwmovie 3.01.01, which names this header; its inline members are the
/// out-of-line copies audioencoder_flvimaadpcm.obj emits).

#ifndef RWMOVIE_IMAADPCM_UTILS_FLVIMAADPCM_H
#define RWMOVIE_IMAADPCM_UTILS_FLVIMAADPCM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "imaadpcm.h"

namespace rw {
namespace movie {

/// FLV ADPCM block codec for mono or stereo 16-bit little-endian PCM: a big-endian bit stream that starts with
/// the 2-bit code size (2: 4-bit codes), then per channel the first sample (16 bits) and step index (6 bits),
/// CHANNEL_HEADER_SIZE bytes per channel together, then the codes of the other mSamplesPerBlock - 1 samples
/// (high nibble first; stereo interleaves left and right codes). The block length follows the sample rate
/// (256 samples at 5512 Hz up to 2048 at 44100 Hz). Encode buffers samples until a block is full.
class FlvImaAdpcm
{
    static const unsigned int CHANNEL_HEADER_SIZE = 3;
    ImaAdpcm mLeft;
    ImaAdpcm mRight;
    unsigned int mNumChannels;
    unsigned int mSamplesPerBlock;
    unsigned int mNumBufferSamples;
    short mBuffer[4096];

public:
    FlvImaAdpcm(unsigned int numChannels, unsigned int samplesPerSecond);

    /**
      \brief Returns the size of one encoded block in bytes (0 for an unsupported channel count).
    */
    // 0x839DDDF0
    unsigned int GetBlockSize()
    {
        // Mono: the header bytes and two codes per byte. Stereo: two channel headers, of which the second ends
        // 2 bits into its last byte, then one byte (a left and a right code) per sample after the first. The
        // binary has only the folded constants (+3, +5); this form is a reconstruction.
        if (mNumChannels == 1)
        {
            return CHANNEL_HEADER_SIZE + (mSamplesPerBlock / 2);
        }
        else if (mNumChannels == 2)
        {
            return (2 * CHANNEL_HEADER_SIZE) + (mSamplesPerBlock - 1);
        }
        return 0;
    }

    /**
      \brief Returns the number of samples (per channel) one block holds.
    */
    // 0x839DDA40
    unsigned int GetSamplesPerBlock()
    {
        return mSamplesPerBlock;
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

#endif // RWMOVIE_IMAADPCM_UTILS_FLVIMAADPCM_H
