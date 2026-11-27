// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::ImaAdpcm: the IMA ADPCM channel codec (predictor and step state, 4-bit sample codes) shared by
/// the MS and FLV IMA ADPCM block codecs.
/// The rwmovie_imaadpcm library shipped without debug info, so this file was rebuilt from the binary (class and
/// member names from the Skate 2 PDB, rwmovie 3.01.01, which names this header; names of locals are
/// reconstructions). Every member is defined in the class; the tables are in imaadpcm.cpp.

#ifndef RWMOVIE_IMAADPCM_UTILS_IMAADPCM_H
#define RWMOVIE_IMAADPCM_UTILS_IMAADPCM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "endian/endian.h"

namespace rw {
namespace movie {

/// One channel of an IMA ADPCM stream: the predicted sample and the quantizer step (index into StepTable).
/// Samples are 16-bit little-endian PCM (the byte order of the movie files), so they are byte-swapped on the
/// way in and out; a sample code is 4 bits (sign bit 8, magnitude bits 4, 2, 1 in steps of step, step/2,
/// step/4).
class ImaAdpcm
{
    static const int IndexTable[8];
    static const int StepTable[89];
    int mPredictor;
    int mStepIndex;
    int mStep;

public:
    /**
      \brief Constructs a channel with a zero predictor and the smallest step.
    */
    // 0x839DE538
    ImaAdpcm()
        : mPredictor(0)
        , mStepIndex(0)
        , mStep(StepTable[0])
    {
    }

    /**
      \brief Returns the predicted sample (host byte order).
    */
    // 0x839DE558
    short GetPredictor()
    {
        return static_cast<short>(mPredictor);
    }

    /**
      \brief Sets the predicted sample (host byte order).
      \param predictor  The new predicted sample.
    */
    // 0x839DE568
    void SetPredictor(short predictor)
    {
        mPredictor = predictor;
    }

    /**
      \brief Returns the index of the quantizer step in StepTable.
    */
    // 0x839DE578
    int GetStepIndex()
    {
        return mStepIndex;
    }

    /**
      \brief Sets the step index and the step it selects.
      \param stepIndex  Index into StepTable (0 to 88).
    */
    // 0x839DE580
    void SetStepIndex(int stepIndex)
    {
        mStepIndex = stepIndex;
        mStep = StepTable[stepIndex];
    }

    /**
      \brief Adapts the step to a sample code: moves the step index by IndexTable for the code's magnitude,
             clamped to StepTable.
      \param nibble  The 4-bit sample code.
    */
    // 0x839DE5A0
    void UpdateStep(unsigned char nibble)
    {
        mStepIndex += IndexTable[nibble & 7];
        if (mStepIndex < 0)
        {
            mStepIndex = 0;
        }
        else if (mStepIndex > 88)
        {
            mStepIndex = 88;
        }
        mStep = StepTable[mStepIndex];
    }

    /**
      \brief Adds the difference a sample code stands for to the predictor, clamped to 16 bits.
      \param nibble  The 4-bit sample code.
      \return        The new predicted sample (host byte order).
    */
    // 0x839DE5F8
    short Dequant(unsigned char nibble)
    {
        int delta = (((nibble & 7) * mStep) >> 2) + (mStep >> 3);
        if (nibble & 8)
        {
            delta = -delta;
        }

        mPredictor += delta;
        if (mPredictor < -32768)
        {
            mPredictor = -32768;
        }
        else if (mPredictor > 32767)
        {
            mPredictor = 32767;
        }
        return static_cast<short>(mPredictor);
    }

    /**
      \brief Quantizes the difference between a sample and the predictor to a sample code.
      \param sample  Sample minus predictor (host byte order).
      \return        The 4-bit sample code.
    */
    // 0x839DE668
    unsigned char Quant(short sample)
    {
        short step = static_cast<short>(mStep);
        unsigned char code = 0;

        if (sample < 0)
        {
            code = 8;
            sample = -sample;
        }
        if (sample >= step)
        {
            code |= 4;
            sample -= step;
        }
        step >>= 1;
        if (sample >= step)
        {
            code |= 2;
            sample -= step;
        }
        step >>= 1;
        if (sample >= step)
        {
            code |= 1;
        }
        return code;
    }

    /**
      \brief Encodes one sample and updates the channel state as the decoder will.
      \param sampleLE  The sample, little-endian.
      \return          The 4-bit sample code.
    */
    // 0x839DE6F0
    unsigned char EncodeSample(short sampleLE)
    {
        unsigned char nibble = Quant(EA::Endian::little_endian(sampleLE) - GetPredictor());
        Dequant(nibble);
        UpdateStep(nibble);
        return nibble;
    }

    /**
      \brief Decodes one sample code.
      \param nibble  The 4-bit sample code.
      \return        The decoded sample, little-endian.
    */
    // 0x839DE7F0
    short DecodeSample(unsigned char nibble)
    {
        short sample = Dequant(nibble);
        UpdateStep(nibble);
        return EA::Endian::little_endian(sample);
    }

    /**
      \brief Encodes samples of this channel two per byte, the first in the high nibble (FLV order).
      \param samplesLE    The first sample of the channel (interleaved, little-endian).
      \param numSamples   Number of samples to encode (rounded up to even).
      \param numChannels  Distance between two samples of the channel.
      \param output       Where the codes go.
      \return            The byte after the last code.
    */
    // 0x839DF088
    unsigned char *EncodeChannel_HighLow(short *samplesLE, unsigned int numSamples, unsigned int numChannels, unsigned char *output)
    {
        unsigned int pairStride = numChannels * 2;
        for (unsigned int i = 0; i < numSamples; i += 2)
        {
            *output = EncodeSample(samplesLE[0]) << 4;
            *output |= EncodeSample(samplesLE[numChannels]);
            samplesLE += pairStride;
            ++output;
        }
        return output;
    }

    /**
      \brief Encodes samples of this channel two per byte, the first in the low nibble (MS order).
      \param samplesLE    The first sample of the channel (interleaved, little-endian).
      \param numSamples   Number of samples to encode (rounded up to even).
      \param numChannels  Distance between two samples of the channel.
      \param output       Where the codes go.
      \return            The byte after the last code.
    */
    // 0x839DE8C8
    unsigned char *EncodeChannel_LowHigh(short *samplesLE, unsigned int numSamples, unsigned int numChannels, unsigned char *output)
    {
        unsigned int pairStride = numChannels * 2;
        for (unsigned int i = 0; i < numSamples; i += 2)
        {
            *output = EncodeSample(samplesLE[0]);
            *output |= EncodeSample(samplesLE[numChannels]) << 4;
            samplesLE += pairStride;
            ++output;
        }
        return output;
    }

    // Never emitted in this binary (FLV decoding came later; Skate 2's imaadpcm.h defines it): declaration only.
    unsigned char *DecodeChannel_HighLow(short *, unsigned int, unsigned int, unsigned char *);

    /**
      \brief Decodes codes stored two per byte, the first in the low nibble (MS order), into this channel.
      \param samplesLE    Where the channel's first sample goes (interleaved, little-endian).
      \param numSamples   Number of samples to decode (rounded up to even).
      \param numChannels  Distance between two samples of the channel.
      \param input        The codes.
      \return            The byte after the last code read.
    */
    // 0x839DE950
    unsigned char *DecodeChannel_LowHigh(short *samplesLE, unsigned int numSamples, unsigned int numChannels, unsigned char *input)
    {
        for (unsigned int i = 0; i < numSamples; i += 2)
        {
            *samplesLE = DecodeSample(*input & 0xF);
            samplesLE += numChannels;
            *samplesLE = DecodeSample(*input >> 4);
            samplesLE += numChannels;
            ++input;
        }
        return input;
    }
};

} // namespace movie
} // namespace rw

#endif // RWMOVIE_IMAADPCM_UTILS_IMAADPCM_H
