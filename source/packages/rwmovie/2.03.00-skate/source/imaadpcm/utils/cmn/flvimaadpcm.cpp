// (c) Electronic Arts. All Rights Reserved.
/// \file
/// rw::movie::FlvImaAdpcm: FLV ADPCM block encoder. The rwmovie_imaadpcm library shipped without debug info, so this file was rebuilt from the binary (asserts on the binary's lines 14, 18 and 50, definition order from the Skate 2 PDB lines; names of locals are reconstructions). The binary has no FlvImaAdpcm::Decode, DecodeBlock or ReadHeader (declared as in Skate 2; never called here).

#include "flvimaadpcm.h"
#include <string.h>
#include "eaassert/eaassert.h"

namespace rw {
namespace movie {
// 0x839DF110: constructs the codec; the block length follows the sample rate (no Doxygen block: asserts on lines 14, 18).
FlvImaAdpcm::FlvImaAdpcm(unsigned int numChannels, unsigned int samplesPerSecond) : mNumChannels(numChannels)
{
    EA_ASSERT_MSG((mNumChannels == 1) || (mNumChannels == 2), "FLV IMA-ADPCM only supports 1 or 2 channels (mono or stereo).\n");

    // FLV audio has these four rates only.
    EA_ASSERT_MSG((samplesPerSecond == 5512) || (samplesPerSecond == 11025) || (samplesPerSecond == 22050) || (samplesPerSecond == 44100),
                  "FLV IMA-ADPCM only supports 5512, 11025, 22050, and 44100 samples persecond.\n");
    switch (samplesPerSecond)
    {
    case 5512:  mSamplesPerBlock = 256;  break;
    case 11025: mSamplesPerBlock = 512;  break;
    case 22050: mSamplesPerBlock = 1024; break;
    case 44100: mSamplesPerBlock = 2048; break;
    }
}

/// \brief Starts encoding: each channel's predictor from its first sample (of numSamples interleaved values), steps and buffer reset.
// 0x839DF278
void FlvImaAdpcm::EncodeInit(short *samplesLE, unsigned int numSamples)
{
    if (numSamples >= 1)
        mLeft.SetPredictor(EA::Endian::little_endian(samplesLE[0]));
    mLeft.SetStepIndex(0);
    // The right channel is used for stereo only.
    if (mNumChannels == 2)
    {
        if (numSamples >= 2)
            mRight.SetPredictor(EA::Endian::little_endian(samplesLE[1]));
        mRight.SetStepIndex(0);
    }
    mNumBufferSamples = 0;
}

/// \brief Encodes at most one block's worth of samples (numSamples per channel); a block not yet full waits in the buffer.
/// \return Number of bytes written.
// 0x839DF4D0
unsigned int FlvImaAdpcm::Encode(short *samplesLE, unsigned int numSamples, unsigned char *output)
{
    EA_ASSERT_MSG(numSamples <= GetSamplesPerBlock(), "This encoder must be given SAMPLES_PER_BLOCK samples or less for each call.\n");

    // More than a block is dropped when the assert is off.
    unsigned int bytesWritten = 0;
    if (numSamples <= mSamplesPerBlock)
    {
        // Complete the buffered block first.
        if (mNumBufferSamples != 0 && mNumBufferSamples + numSamples >= mSamplesPerBlock)
        {
            memcpy(&mBuffer[mNumBufferSamples * mNumChannels], samplesLE, (mSamplesPerBlock - mNumBufferSamples) * mNumChannels * sizeof(short));
            output = EncodeBlock(mBuffer, output);
            numSamples -= mSamplesPerBlock - mNumBufferSamples;
            samplesLE += (mSamplesPerBlock - mNumBufferSamples) * mNumChannels;
            bytesWritten += GetBlockSize();
            mNumBufferSamples = 0;
        }
        if (numSamples == mSamplesPerBlock)
        {
            EncodeBlock(samplesLE, output);
            return bytesWritten + GetBlockSize();
        }

        if (numSamples != 0)
        {
            memcpy(&mBuffer[mNumBufferSamples * mNumChannels], samplesLE, numSamples * mNumChannels * sizeof(short));
            mNumBufferSamples += numSamples;
        }
    }
    return bytesWritten;
}

/**
  \brief Ends encoding: pads the buffered samples with silence to a block and encodes it.
  \param output  Where the block goes.
  \return        Number of bytes written (0 when nothing was buffered).
*/
// 0x839DF6A0
unsigned int FlvImaAdpcm::EncodeTerm(unsigned char *output)
{
    if (mNumBufferSamples > 0)
    {
        memset(&mBuffer[mNumBufferSamples * mNumChannels], 0, (mSamplesPerBlock - mNumBufferSamples) * mNumChannels * sizeof(short));
        EncodeBlock(mBuffer, output);
        return GetBlockSize();
    }
    return 0;
}

/**
  \brief Writes the block header: the code size, then each channel's first sample and step index (both channels
         restart at step index 0 in every block); the first samples become the predictors.
  \param samplesLE  The block's samples (interleaved, little-endian).
  \param output   Where the header goes.
  \return         The byte the first code goes into: after the header for mono; for stereo the header ends 2 bits
                  into this byte.
*/
// 0x839DF300
unsigned char *FlvImaAdpcm::WriteHeader(short *samplesLE, unsigned char *output)
{
    // Bits: 2 code size (2: 4-bit codes), 16 sample, 6 step index.
    short sample = EA::Endian::little_endian(samplesLE[0]);
    mLeft.SetPredictor(sample);
    mLeft.SetStepIndex(0);
    *output++ = static_cast<unsigned char>((2 << 6) | ((sample >> 10) & 0x3F));
    *output++ = static_cast<unsigned char>(sample >> 2);
    *output = static_cast<unsigned char>(sample << 6);
    *output++ |= mLeft.GetStepIndex() & 0x3F;

    if (mNumChannels == 2)
    {
        // The right channel's header continues byte-aligned: 16 bits sample, then the step index in the top 6
        // bits of the next byte.
        sample = EA::Endian::little_endian(samplesLE[1]);
        mRight.SetPredictor(sample);
        mRight.SetStepIndex(0);
        *reinterpret_cast<short *>(output) = sample;
        output += 2;
        *output = static_cast<unsigned char>(mRight.GetStepIndex() << 2);
    }

    return output;
}

/**
  \brief Encodes one block of mSamplesPerBlock samples per channel.
  \param samplesLE  The samples (interleaved, little-endian).
  \param output   Where the block goes.
  \return         The byte after the last whole byte written (output itself for an unsupported channel count).
*/
// 0x839DF3E8
unsigned char *FlvImaAdpcm::EncodeBlock(short *samplesLE, unsigned char *output)
{
    if (mNumChannels == 1)
    {
        output = WriteHeader(samplesLE, output);
        return mLeft.EncodeChannel_HighLow(samplesLE + 1, mSamplesPerBlock - 1, 1, output);
    }
    else if (mNumChannels == 2)
    {
        output = WriteHeader(samplesLE, output);
        samplesLE += 2;

        // One byte of codes per sample (left code in the high nibble), 2 bits off the byte grid: its top 2 bits
        // complete the current byte, the other 6 start the next.
        for (unsigned int i = 0; i < mSamplesPerBlock - 1; ++i)
        {
            unsigned char codes = (mLeft.EncodeSample(samplesLE[0]) << 4) | mRight.EncodeSample(samplesLE[1]);
            samplesLE += 2;
            *output++ |= codes >> 6;
            *output = codes << 2;
        }
        return output;
    }
    return output;
}

} // namespace movie
} // namespace rw
