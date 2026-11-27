// (c) Electronic Arts. All Rights Reserved.
/// \file
/// rw::movie::MsImaAdpcm: Microsoft IMA ADPCM block encoder and decoder. The rwmovie_imaadpcm library shipped without debug info, so this file was rebuilt from the binary (asserts on the binary's lines 14 and 90, definition order from the Skate 2 PDB lines; names of locals are reconstructions).

#include "msimaadpcm.h"
#include <string.h>
#include "eaassert/eaassert.h"

namespace rw {
namespace movie {
// 0x839DE9D0: constructs the codec for 1 or 2 channels (no Doxygen block here: the assert sits on line 14).
MsImaAdpcm::MsImaAdpcm(unsigned int numChannels) : mNumChannels(numChannels)
{
    EA_ASSERT_MSG((mNumChannels == 1) || (mNumChannels == 2), "MS IMA-ADPCM only supports 1 or 2 channels (mono or stereo).\n");
}

/// \brief Starts encoding: each channel's predictor from its first sample (of numSamples interleaved values), steps and buffer reset.
// 0x839DEA78
void MsImaAdpcm::EncodeInit(short *samplesLE, unsigned int numSamples)
{
    if (numSamples >= 1)
    {
        mLeft.SetPredictor(EA::Endian::little_endian(samplesLE[0]));
    }
    mLeft.SetStepIndex(0);
    if (mNumChannels == 2)
    {
        if (numSamples >= 2)
        {
            mRight.SetPredictor(EA::Endian::little_endian(samplesLE[1]));
        }
        mRight.SetStepIndex(0);
    }
    mNumBufferSamples = 0;
}

/// \brief Encodes numSamples samples per channel into whole blocks; the rest waits in the buffer.
/// \return Number of bytes written.
// 0x839DEDF0
unsigned int MsImaAdpcm::Encode(short *samplesLE, unsigned int numSamples, unsigned char *output)
{
    unsigned int bytesWritten = 0;
    // Complete the buffered block first.
    if (mNumBufferSamples != 0 && mNumBufferSamples + numSamples >= SAMPLES_PER_BLOCK)
    {
        memcpy(&mBuffer[mNumBufferSamples * mNumChannels], samplesLE, (SAMPLES_PER_BLOCK - mNumBufferSamples) * mNumChannels * sizeof(short));
        output = EncodeBlock(mBuffer, output);
        numSamples -= SAMPLES_PER_BLOCK - mNumBufferSamples;
        samplesLE += (SAMPLES_PER_BLOCK - mNumBufferSamples) * mNumChannels;
        mNumBufferSamples = 0;
        bytesWritten = GetBlockSize();
    }
    // A last, exactly full block is buffered too (the test is >, not >=): the next call or EncodeTerm encodes it.
    while (numSamples > SAMPLES_PER_BLOCK)
    {
        output = EncodeBlock(samplesLE, output);
        numSamples -= SAMPLES_PER_BLOCK;
        samplesLE += SAMPLES_PER_BLOCK * mNumChannels;
        bytesWritten += GetBlockSize();
    }
    if (numSamples != 0)
    {
        memcpy(&mBuffer[mNumBufferSamples * mNumChannels], samplesLE, numSamples * mNumChannels * sizeof(short));
        mNumBufferSamples += numSamples;
    }
    return bytesWritten;
}

/// \brief Ends encoding: pads the buffered samples with silence to a block and encodes it.
/// \return Number of bytes written (0 when nothing was buffered).
// 0x839DEF28
unsigned int MsImaAdpcm::EncodeTerm(unsigned char *output)
{
    if (mNumBufferSamples > 0)
    {
        memset(&mBuffer[mNumBufferSamples * mNumChannels], 0, (SAMPLES_PER_BLOCK - mNumBufferSamples) * mNumChannels * sizeof(short));
        EncodeBlock(mBuffer, output);
        return GetBlockSize();
    }
    return 0;
}

/**
  \brief Decodes whole blocks (inputSize bytes, a multiple of the block size) into interleaved little-endian samples.
  \return Number of samples decoded per channel.
*/
// 0x839DEFB8
unsigned int MsImaAdpcm::Decode(unsigned char *input, unsigned int inputSize, short *samplesLE)
{
    EA_ASSERT_MSG((inputSize%(BLOCK_SIZE*mNumChannels)) == 0, "Input size is not a multiple of BLOCK_SIZE\n");

    unsigned int numSamples = 0;
    while (inputSize != 0)
    {
        input = DecodeBlock(input, samplesLE);
        inputSize -= GetBlockSize();
        numSamples += SAMPLES_PER_BLOCK;
        samplesLE += SAMPLES_PER_BLOCK * mNumChannels;
    }
    return numSamples;
}

/**
  \brief Writes the channel headers of a block: each channel's first sample (as stored) and step index; the
         first samples become the predictors.
  \param samplesLE  The block's samples (interleaved, little-endian).
  \param output   Where the headers go.
  \return         The byte after the headers.
*/
// 0x839DEB00
unsigned char *MsImaAdpcm::WriteHeader(short *samplesLE, unsigned char *output)
{
    ChannelHeader *header = reinterpret_cast<ChannelHeader *>(output);
    header->predictor = samplesLE[0];
    header->stepIndex = static_cast<unsigned char>(mLeft.GetStepIndex());
    header->reserved = 0;
    mLeft.SetPredictor(EA::Endian::little_endian(samplesLE[0]));

    if (mNumChannels == 2)
    {
        ++header;
        header->predictor = samplesLE[1];
        header->stepIndex = static_cast<unsigned char>(mRight.GetStepIndex());
        header->reserved = 0;
        mRight.SetPredictor(EA::Endian::little_endian(samplesLE[1]));
    }

    return reinterpret_cast<unsigned char *>(header + 1);
}

/**
  \brief Reads the channel headers of a block into the channels' predictors and steps.
  \param input  The block.
  \return       The byte after the headers.
*/
// 0x839DEB90
unsigned char *MsImaAdpcm::ReadHeader(unsigned char *input)
{
    ChannelHeader *header = reinterpret_cast<ChannelHeader *>(input);
    mLeft.SetPredictor(EA::Endian::little_endian(header->predictor));
    mLeft.SetStepIndex(header->stepIndex);

    if (mNumChannels == 2)
    {
        ++header;
        mRight.SetPredictor(EA::Endian::little_endian(header->predictor));
        mRight.SetStepIndex(header->stepIndex);
    }

    return reinterpret_cast<unsigned char *>(header + 1);
}

/**
  \brief Encodes one block of SAMPLES_PER_BLOCK samples per channel.
  \param samplesLE  The samples (interleaved, little-endian).
  \param output   Where the block goes.
  \return         The byte after the block (output itself for an unsupported channel count).
*/
// 0x839DEC28
unsigned char *MsImaAdpcm::EncodeBlock(short *samplesLE, unsigned char *output)
{
    if (mNumChannels == 1)
    {
        output = WriteHeader(samplesLE, output);
        return mLeft.EncodeChannel_LowHigh(samplesLE + 1, SAMPLES_PER_BLOCK - 1, 1, output);
    }
    else if (mNumChannels == 2)
    {
        output = WriteHeader(samplesLE, output);
        samplesLE += 2;

        // The channels alternate in runs of STEREO_INTERLEAVE_SIZE codes (4 bytes each).
        for (unsigned int i = 0; i < (SAMPLES_PER_BLOCK - 1) / STEREO_INTERLEAVE_SIZE; ++i)
        {
            output = mLeft.EncodeChannel_LowHigh(samplesLE, STEREO_INTERLEAVE_SIZE, 2, output);
            output = mRight.EncodeChannel_LowHigh(samplesLE + 1, STEREO_INTERLEAVE_SIZE, 2, output);
            samplesLE += 2 * STEREO_INTERLEAVE_SIZE;
        }
        return output;
    }
    return output;
}

/**
  \brief Decodes one block into SAMPLES_PER_BLOCK samples per channel.
  \param input   The block.
  \param samplesLE  Where the samples go (interleaved, little-endian).
  \return        The byte after the block (input itself for an unsupported channel count).
*/
// 0x839DECD8
unsigned char *MsImaAdpcm::DecodeBlock(unsigned char *input, short *samplesLE)
{
    if (mNumChannels == 1)
    {
        input = ReadHeader(input);
        samplesLE[0] = EA::Endian::little_endian(mLeft.GetPredictor());
        return mLeft.DecodeChannel_LowHigh(samplesLE + 1, SAMPLES_PER_BLOCK - 1, 1, input);
    }
    else if (mNumChannels == 2)
    {
        input = ReadHeader(input);
        samplesLE[0] = EA::Endian::little_endian(mLeft.GetPredictor());
        samplesLE[1] = EA::Endian::little_endian(mRight.GetPredictor());
        samplesLE += 2;

        for (unsigned int i = 0; i < (SAMPLES_PER_BLOCK - 1) / STEREO_INTERLEAVE_SIZE; ++i)
        {
            input = mLeft.DecodeChannel_LowHigh(samplesLE, STEREO_INTERLEAVE_SIZE, 2, input);
            input = mRight.DecodeChannel_LowHigh(samplesLE + 1, STEREO_INTERLEAVE_SIZE, 2, input);
            samplesLE += 2 * STEREO_INTERLEAVE_SIZE;
        }
        return input;
    }
    return input;
}

} // namespace movie
} // namespace rw
