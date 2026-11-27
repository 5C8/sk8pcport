// (c) Electronic Arts. All Rights Reserved.

/// \file
/// CODA's MicroTalk decoder (CMTBLKDecf): EA's linear-predictive speech codec, decoded block by block into float
/// samples for the SND9 mixer's mt unpack filters.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file, function, parameter and local names are the Skate 2 PDB's (rwaudiocore 4.04.00
/// source\9\extern\coda\cmn\mtdecf.cpp: getbits, readsamples, reftolpc, filter, initmut, decodemut, Feed, Decode);
/// the names of the four static tables are Skate 2's statics of the unit (bitmask, coeff_table, index_table,
/// decode_table), matched to the tables by use (UNPROVEN), MTDECODEENTRY is a reconstruction. The definition order
/// follows the binary's emission order and Skate 2's lines (the operators and the constructor: UNPROVEN).

#include <string.h>
#include "codai.h"

namespace Snd {

/// One entry of the multi-pulse excitation code: the code model the next code is read with, the length of this code
/// in bits, and the pulse it stands for (entries 0-3 are escapes: 0-1 a large pulse, 2-3 a run of zeros).
struct MTDECODEENTRY
{
    int nextmodel;
    int bits;
    float value;
};

/// Masks of the low 0-8 bits (getbits).
static unsigned int bitmask[9] = { 0x00, 0x01, 0x03, 0x07, 0x0F, 0x1F, 0x3F, 0x7F, 0xFF };

/// The quantized reflection coefficients; coefficients 4-11 use the 32 entries from index 16.
static float coeff_table[64] = {
    0.0f, -0.996776f, -0.990327f, -0.983879f, -0.977431f, -0.970982f, -0.964534f, -0.958085f,
    -0.951637f, -0.930754f, -0.90496f, -0.879167f, -0.853373f, -0.827579f, -0.801786f, -0.775992f,
    -0.750198f, -0.724405f, -0.698611f, -0.670635f, -0.619048f, -0.56746f, -0.515873f, -0.464286f,
    -0.412698f, -0.361111f, -0.309524f, -0.257937f, -0.206349f, -0.154762f, -0.103175f, -0.051587f,
    0.0f, 0.051587f, 0.103175f, 0.154762f, 0.206349f, 0.257937f, 0.309524f, 0.361111f,
    0.412698f, 0.464286f, 0.515873f, 0.56746f, 0.619048f, 0.670635f, 0.698611f, 0.724405f,
    0.750198f, 0.775992f, 0.801786f, 0.827579f, 0.853373f, 0.879167f, 0.90496f, 0.930754f,
    0.951637f, 0.958085f, 0.964534f, 0.970982f, 0.977431f, 0.983879f, 0.990327f, 0.996776f
};

/// The multi-pulse code: per code model, the next 8 bits of the stream give the decode_table entry.
static unsigned char index_table[2][256] = {
    {
         4,  6,  5,  9,  4,  6,  5, 13,  4,  6,  5, 10,  4,  6,  5, 17,
         4,  6,  5,  9,  4,  6,  5, 14,  4,  6,  5, 10,  4,  6,  5, 21,
         4,  6,  5,  9,  4,  6,  5, 13,  4,  6,  5, 10,  4,  6,  5, 18,
         4,  6,  5,  9,  4,  6,  5, 14,  4,  6,  5, 10,  4,  6,  5, 25,
         4,  6,  5,  9,  4,  6,  5, 13,  4,  6,  5, 10,  4,  6,  5, 17,
         4,  6,  5,  9,  4,  6,  5, 14,  4,  6,  5, 10,  4,  6,  5, 22,
         4,  6,  5,  9,  4,  6,  5, 13,  4,  6,  5, 10,  4,  6,  5, 18,
         4,  6,  5,  9,  4,  6,  5, 14,  4,  6,  5, 10,  4,  6,  5,  0,
         4,  6,  5,  9,  4,  6,  5, 13,  4,  6,  5, 10,  4,  6,  5, 17,
         4,  6,  5,  9,  4,  6,  5, 14,  4,  6,  5, 10,  4,  6,  5, 21,
         4,  6,  5,  9,  4,  6,  5, 13,  4,  6,  5, 10,  4,  6,  5, 18,
         4,  6,  5,  9,  4,  6,  5, 14,  4,  6,  5, 10,  4,  6,  5, 26,
         4,  6,  5,  9,  4,  6,  5, 13,  4,  6,  5, 10,  4,  6,  5, 17,
         4,  6,  5,  9,  4,  6,  5, 14,  4,  6,  5, 10,  4,  6,  5, 22,
         4,  6,  5,  9,  4,  6,  5, 13,  4,  6,  5, 10,  4,  6,  5, 18,
         4,  6,  5,  9,  4,  6,  5, 14,  4,  6,  5, 10,  4,  6,  5,  2,
    },
    {
         4, 11,  7, 15,  4, 12,  8, 19,  4, 11,  7, 16,  4, 12,  8, 23,
         4, 11,  7, 15,  4, 12,  8, 20,  4, 11,  7, 16,  4, 12,  8, 27,
         4, 11,  7, 15,  4, 12,  8, 19,  4, 11,  7, 16,  4, 12,  8, 24,
         4, 11,  7, 15,  4, 12,  8, 20,  4, 11,  7, 16,  4, 12,  8,  1,
         4, 11,  7, 15,  4, 12,  8, 19,  4, 11,  7, 16,  4, 12,  8, 23,
         4, 11,  7, 15,  4, 12,  8, 20,  4, 11,  7, 16,  4, 12,  8, 28,
         4, 11,  7, 15,  4, 12,  8, 19,  4, 11,  7, 16,  4, 12,  8, 24,
         4, 11,  7, 15,  4, 12,  8, 20,  4, 11,  7, 16,  4, 12,  8,  3,
         4, 11,  7, 15,  4, 12,  8, 19,  4, 11,  7, 16,  4, 12,  8, 23,
         4, 11,  7, 15,  4, 12,  8, 20,  4, 11,  7, 16,  4, 12,  8, 27,
         4, 11,  7, 15,  4, 12,  8, 19,  4, 11,  7, 16,  4, 12,  8, 24,
         4, 11,  7, 15,  4, 12,  8, 20,  4, 11,  7, 16,  4, 12,  8,  1,
         4, 11,  7, 15,  4, 12,  8, 19,  4, 11,  7, 16,  4, 12,  8, 23,
         4, 11,  7, 15,  4, 12,  8, 20,  4, 11,  7, 16,  4, 12,  8, 28,
         4, 11,  7, 15,  4, 12,  8, 19,  4, 11,  7, 16,  4, 12,  8, 24,
         4, 11,  7, 15,  4, 12,  8, 20,  4, 11,  7, 16,  4, 12,  8,  3,
    }
};

/// The multi-pulse code entries index_table points at.
static MTDECODEENTRY decode_table[29] = {
    { 1, 8,  0.0f }, { 1, 7,  0.0f }, { 0, 8,  0.0f }, { 0, 7,  0.0f },
    { 0, 2,  0.0f }, { 0, 2, -1.0f }, { 0, 2,  1.0f }, { 0, 3, -1.0f },
    { 0, 3,  1.0f }, { 1, 4, -2.0f }, { 1, 4,  2.0f }, { 1, 3, -2.0f },
    { 1, 3,  2.0f }, { 1, 5, -3.0f }, { 1, 5,  3.0f }, { 1, 4, -3.0f },
    { 1, 4,  3.0f }, { 1, 6, -4.0f }, { 1, 6,  4.0f }, { 1, 5, -4.0f },
    { 1, 5,  4.0f }, { 1, 7, -5.0f }, { 1, 7,  5.0f }, { 1, 6, -5.0f },
    { 1, 6,  5.0f }, { 1, 8, -6.0f }, { 1, 8,  6.0f }, { 1, 7, -6.0f },
    { 1, 7,  6.0f }
};

enum
{
    MT_FRAMESAMPLES = 432,      ///< Samples one MicroTalk frame decodes to.
    MT_SUBFRAMESAMPLES = 108,   ///< Samples of one of its four excitation subframes.
    MT_HISTORYSAMPLES = 324,    ///< Past excitation the pitch predictor reads from.
    MT_ORDER = 12,              ///< Order of the linear predictor.
    MT_PCMMARKER = 0xEE         ///< First byte of a version 1 block that carries raw 16-bit samples.
};

/**
  \brief Allocates a decoder through CODA's allocation hook.
  \param size  Bytes to allocate.
  \return      The memory.
*/
// 0x83137A20
void *CMTBLKDecf::operator new(unsigned int size)
{
    return CODANew(size);
}

/**
  \brief Frees a decoder through CODA's free hook.
  \param pMemory  The decoder's memory.
*/
// 0x83137A30
void CMTBLKDecf::operator delete(void *pMemory)
{
    CODADelete(pMemory);
}

/**
  \brief Reads bits from the stream, least significant first; keeps at least 8 bits in the shift register.
  \param state  The decoder state.
  \param count  Bits to read (0-8).
  \return       The bits.
*/
// 0x83137A40 (no function in IDA: every call is inlined, the copy is unreferenced)
static unsigned int getbits(UTALKSTATE_CODA *state, int count)
{
    unsigned int value = state->shiftreg & bitmask[count];
    state->shiftreg >>= count;
    state->bitcount -= count;
    if (state->bitcount < 8)
    {
        state->shiftreg |= *state->dataptr++ << state->bitcount;
        state->bitcount += 8;
    }
    return value;
}

/**
  \brief Skips bits of the stream; keeps at least 8 bits in the shift register.
  \param state  The decoder state.
  \param count  Bits to skip (0-8).
*/
// 0x83137AA0
void discardbits(UTALKSTATE_CODA *state, int count)
{
    state->shiftreg >>= count;
    state->bitcount -= count;
    if (state->bitcount < 8)
    {
        state->shiftreg |= *state->dataptr++ << state->bitcount;
        state->bitcount += 8;
    }
}

/**
  \brief Decodes the excitation of one subframe.
  \param state   The decoder state.
  \param voiced  Nonzero: multi-pulse excitation (Huffman-coded pulses and runs of zeros); zero: every sample is
                 coded as -2, 0 or 2.
  \param sample  Destination of the 108 excitation samples.
  \param step    Distance between the decoded samples (2 when every other sample is interpolated).
*/
// 0x83137AE8
void readsamples(UTALKSTATE_CODA *state, int voiced, float *sample, int step)
{
    if (voiced)
    {
        int i = 0;
        int model = 0;
        while (i < MT_SUBFRAMESAMPLES)
        {
            int index = index_table[model][state->shiftreg & 0xFF];
            model = decode_table[index].nextmodel;
            discardbits(state, decode_table[index].bits);
            if (index > 3)
            {
                // A pulse of magnitude 0-6.
                sample[i] = decode_table[index].value;
                i += step;
            }
            else if (index > 1)
            {
                // A run of 7-70 zeros, cut at the end of the subframe.
                int count = getbits(state, 6) + 7;
                if (count * step + i > MT_SUBFRAMESAMPLES)
                {
                    count = (MT_SUBFRAMESAMPLES - i) / step;
                }
                for (int j = 0; j < count; j++)
                {
                    sample[i] = 0.0f;
                    i += step;
                }
            }
            else
            {
                // A pulse of magnitude 7 or more: unary magnitude, then the sign.
                int magnitude = 7;
                while (getbits(state, 1) == 1)
                {
                    magnitude++;
                }
                if (getbits(state, 1) == 1)
                {
                    sample[i] = (float)magnitude;
                }
                else
                {
                    sample[i] = (float)-magnitude;
                }
                i += step;
            }
        }
    }
    else
    {
        for (int i = 0; i < MT_SUBFRAMESAMPLES; i += step)
        {
            int code = state->shiftreg & 3;
            if (code == 1)
            {
                sample[i] = -2.0f;
                discardbits(state, 2);
            }
            else if (code == 3)
            {
                sample[i] = 2.0f;
                discardbits(state, 2);
            }
            else
            {
                sample[i] = 0.0f;
                discardbits(state, 1);
            }
        }
    }
}

/**
  \brief Converts reflection coefficients to the coefficients of the linear predictor (step-up recursion).
  \param ref  The 12 reflection coefficients.
  \param lpc  Returns the 12 predictor coefficients.
*/
// 0x83137E88
static void reftolpc(float *ref, float *lpc)
{
    float u[MT_ORDER];
    float y[MT_ORDER];
    for (int i = MT_ORDER - 2; i >= 0; i--)
    {
        u[i + 1] = ref[i];
    }
    u[0] = 1.0f;

    for (int i = 0; i < MT_ORDER; i++)
    {
        float x = -(ref[MT_ORDER - 1] * u[MT_ORDER - 1]);
        for (int j = MT_ORDER - 2; j >= 0; j--)
        {
            x -= ref[j] * u[j];
            u[j + 1] = ref[j] * x + u[j];
        }
        u[0] = x;
        y[i] = x;
        for (int j = 0; j < i; j++)
        {
            x -= y[i - 1 - j] * lpc[j];
        }
        lpc[i] = x;
    }
}

/**
  \brief Runs the 12th-order synthesis filter over blocks of 12 samples of the decoded frame.
  \param state  The decoder state; output holds the filter's last 12 outputs, newest first.
  \param index  First sample of the frame to filter.
  \param count  Blocks of 12 samples to filter.
*/
// 0x83138108
static void filter(UTALKSTATE_CODA *state, int index, int count)
{
    float lpc[MT_ORDER];
    float *pData = &state->data[index];
    reftolpc(state->coeff, lpc);
    // Unrolled by hand: the 12 outputs of a block, each with the taps on the 12 previous outputs (output[] is
    // the history, newest first, so tap k of output j reads output[(k - j) mod 12]).
#define MT_TAP(k, j) lpc[k] * state->output[((k) - (j) + MT_ORDER) % MT_ORDER]
#define MT_SYNTH(j)                                                                                          \
    pData[j] = state->output[MT_ORDER - 1 - (j)] = MT_TAP(0, j) + MT_TAP(1, j) + MT_TAP(2, j) + MT_TAP(3, j) \
        + MT_TAP(4, j) + MT_TAP(5, j) + MT_TAP(6, j) + MT_TAP(7, j) + MT_TAP(8, j) + MT_TAP(9, j)              \
        + MT_TAP(10, j) + MT_TAP(11, j) + pData[j]
    for (int i = 0; i < count; i++)
    {
        MT_SYNTH(0);
        MT_SYNTH(1);
        MT_SYNTH(2);
        MT_SYNTH(3);
        MT_SYNTH(4);
        MT_SYNTH(5);
        MT_SYNTH(6);
        MT_SYNTH(7);
        MT_SYNTH(8);
        MT_SYNTH(9);
        MT_SYNTH(10);
        MT_SYNTH(11);
        pData += MT_ORDER;
    }
#undef MT_SYNTH
#undef MT_TAP
}

/**
  \brief Starts decoding a block: points the bit reader at it and, for the first block, reads the stream header
         (mode, voicing threshold, quantizer steps) and clears the filter state and the excitation history.
  \param data         The block (after the version 1 PCM flag).
  \param state        The decoder state.
  \param doWholeInit  Nonzero to read the header and clear the state.
*/
// 0x831386E0
void CMTBLKDecf::initmut(unsigned char *data, UTALKSTATE_CODA *state, int doWholeInit)
{
    state->dataptr = data + 1;
    state->bitcount = 8;
    state->shiftreg = state->dataptr[-1];
    if (doWholeInit)
    {
        state->mode = getbits(state, 1);
        state->voicing_threshold = 32 - getbits(state, 4);
        state->stepval[0] = (float)(getbits(state, 4) + 1) * 8.0f;
        float factor = (float)getbits(state, 6) * 0.001f + 1.04f;
        for (int i = 1; i < 64; i++)
        {
            state->stepval[i] = state->stepval[i - 1] * factor;
        }
        for (int i = 0; i < MT_ORDER; i++)
        {
            state->coeff[i] = 0.0f;
            state->output[i] = 0.0f;
        }
        for (int i = 0; i < MT_HISTORYSAMPLES; i++)
        {
            state->history[i] = 0.0f;
        }
    }
}

/**
  \brief Decodes one frame (432 samples) into state->data: the reflection coefficients, four subframes of
         excitation plus pitch prediction, then the synthesis filter with the coefficients interpolated over the
         first three blocks of 12 samples.
  \param state  The decoder state.
*/
// 0x831388C0
void decodemut(UTALKSTATE_CODA *state)
{
    float delta[MT_ORDER];
    float sample[5 + MT_SUBFRAMESAMPLES + 5];

    // The new reflection coefficients; the filter steps to them in four quarters.
    int index = getbits(state, 6);
    int voiced = index < state->voicing_threshold;
    delta[0] = (coeff_table[index] - state->coeff[0]) * 0.25f;
    for (int i = 1; i < 4; i++)
    {
        index = getbits(state, 6);
        delta[i] = (coeff_table[index] - state->coeff[i]) * 0.25f;
    }
    for (int i = 4; i < MT_ORDER; i++)
    {
        index = getbits(state, 5);
        delta[i] = (coeff_table[16 + index] - state->coeff[i]) * 0.25f;
    }

    float *pData = state->data;
    for (int offset = MT_HISTORYSAMPLES - MT_SUBFRAMESAMPLES; offset < MT_HISTORYSAMPLES + MT_HISTORYSAMPLES;
         offset += MT_SUBFRAMESAMPLES)
    {
        int pitch = offset - getbits(state, 8);
        float pitchgain = (float)getbits(state, 4) * (1.0f / 15.0f);
        float gain = state->stepval[getbits(state, 6)];
        if (!state->mode)
        {
            readsamples(state, voiced, &sample[5], 1);
        }
        else
        {
            // Half the excitation samples are coded; the others are zero or interpolated (windowed sinc).
            int odd = getbits(state, 1);
            int zero = getbits(state, 1);
            readsamples(state, voiced, &sample[5 + odd], 2);
            if (zero)
            {
                for (int i = 0; i < MT_SUBFRAMESAMPLES / 2; i++)
                {
                    sample[6 - odd + 2 * i] = 0.0f;
                }
            }
            else
            {
                for (int i = 0; i < 5; i++)
                {
                    sample[i] = 0.0f;
                }
                for (int i = 0; i < 5; i++)
                {
                    sample[5 + MT_SUBFRAMESAMPLES + i] = 0.0f;
                }
                float *pSample = &sample[6 - odd];
                for (int i = 0; i < MT_SUBFRAMESAMPLES; i += 2)
                {
                    pSample[i] = (pSample[i - 5] + pSample[i + 5]) * 0.018032679f
                        - (pSample[i - 3] + pSample[i + 3]) * 0.11459156f
                        + (pSample[i - 1] + pSample[i + 1]) * 0.59738594f;
                }
                gain *= 0.5f;
            }
        }

        // Excitation plus the pitch predictor's copy of the past excitation (history runs on into data).
        for (int i = 0; i < MT_SUBFRAMESAMPLES; i++)
        {
            *pData++ = sample[5 + i] * gain + state->history[pitch + i] * pitchgain;
        }
    }

    // The last 324 samples become the history of the next frame.
    Coda::gpMemCpy(state->history, &state->data[MT_FRAMESAMPLES - MT_HISTORYSAMPLES],
                   MT_HISTORYSAMPLES * sizeof(float));

    for (int i = 0; i < MT_ORDER; i++)
    {
        state->coeff[i] += delta[i];
    }
    filter(state, 0, 1);
    for (int i = 0; i < MT_ORDER; i++)
    {
        state->coeff[i] += delta[i];
    }
    filter(state, 12, 1);
    for (int i = 0; i < MT_ORDER; i++)
    {
        state->coeff[i] += delta[i];
    }
    filter(state, 24, 1);
    for (int i = 0; i < MT_ORDER; i++)
    {
        state->coeff[i] += delta[i];
    }
    filter(state, 36, (MT_FRAMESAMPLES - 36) / MT_ORDER);
}

/**
  \brief Constructs an empty decoder (codec version 1).
*/
// 0x83139488
CMTBLKDecf::CMTBLKDecf()
{
    mbufframes = 0;
    mRemainingSamples = 0;
    mSampleDataSize = 0;
    mRawframes = 0;
    mOffset = 0;
    mdoWholeInit = 0;
    mHasPCMData = 0;
    mCodecVersion = 1;
}

/**
  \brief Hands the decoder a sample's data and starts decoding its first block.
  \param pSampleData     The sample data.
  \param sampleDataSize  Its size in bytes.
  \param numSamples      Samples it holds.
  \return                0, or -1 without data or while the last data is not used up.
*/
// 0x831394B8
int CMTBLKDecf::Feed(void *pSampleData, int sampleDataSize, int numSamples)
{
    if (!pSampleData)
    {
        return -1;
    }
    if (mRemainingSamples)
    {
        return -1;
    }

    unsigned char *pData = (unsigned char *)pSampleData;
    mRemainingSamples = numSamples;
    mSampleDataSize = sampleDataSize;
    mbufframes = 0;
    mpSrc = pData;
    if (mCodecVersion == 1)
    {
        mHasPCMData = *pData++ == MT_PCMMARKER;
    }
    initmut(pData, &mutstate, mdoWholeInit);
    return 0;
}

/**
  \brief Decodes samples into one float buffer.
  \param pDstBuf     The destination buffer (one channel).
  \param numSamples  Samples wanted.
  \return            Samples decoded.
*/
// 0x83191620
int CMTBLKDecf::Decode(float *pDstBuf[], int numSamples)
{
    int available = mbufframes;
    if (!mRemainingSamples)
    {
        return 0;
    }

    mpDst = pDstBuf[0];
    int decodeCount = numSamples;
    if (numSamples >= mRemainingSamples)
    {
        decodeCount = mRemainingSamples;
    }

    for (int left = decodeCount; left > 0;)
    {
        // Copy what is left of the decoded frame.
        if (left < available)
        {
            available = left;
        }
        Coda::gpMemCpy(mpDst, &mutstate.data[MT_FRAMESAMPLES - mbufframes], available * sizeof(float));
        left -= available;
        mpDst += available;
        mbufframes -= available;
        if (left <= 0)
        {
            break;
        }

        decodemut(&mutstate);
        available = MT_FRAMESAMPLES;
        mbufframes = MT_FRAMESAMPLES;
        if (mCodecVersion == 1)
        {
            // The bit reader is one byte ahead: the next block starts at the byte before.
            mpSrc = mutstate.dataptr - 1;
            if (mHasPCMData)
            {
                // The block carries raw big-endian 16-bit samples that replace part of the decoded frame: the
                // offset into the frame, the sample count, the samples, then the next block's PCM flag.
                unsigned char *pRaw = mpSrc;
                ((unsigned char *)&mOffset)[0] = pRaw[0];
                ((unsigned char *)&mOffset)[1] = pRaw[1];
                pRaw += 2;
                ((unsigned char *)&mRawframes)[0] = pRaw[0];
                ((unsigned char *)&mRawframes)[1] = pRaw[1];
                pRaw += 2;
                float *pDst = &mutstate.data[mOffset];
                mpSrc = mutstate.dataptr = mpSrc + (mRawframes + 2) * sizeof(short);
                mutstate.dataptr++;
                for (short i = 0; i < mRawframes; i++)
                {
                    short temp;
                    ((unsigned char *)&temp)[0] = pRaw[0];
                    ((unsigned char *)&temp)[1] = pRaw[1];
                    pRaw += 2;
                    *pDst++ = (float)temp;
                }
                mHasPCMData = 0;
            }
            if (*mpSrc == MT_PCMMARKER)
            {
                mHasPCMData = 1;
            }
            mutstate.bitcount = 8;
            mutstate.shiftreg = *mutstate.dataptr++;
        }
    }

    mRemainingSamples -= decodeCount;
    return decodeCount;
}

/**
  \brief Saves the decoder's position (shift register, decoded samples left, first-block flag).
  \return  The state.
*/
// 0x83139540
MTFSTATE CMTBLKDecf::GetState()
{
    MTFSTATE state;
    state.shiftreg = mutstate.shiftreg;
    state.doWholeInit = mdoWholeInit;
    state.bufframes = mbufframes;
    return state;
}

/**
  \brief Restores a position saved by GetState.
  \param pState  The state.
  \param unused  Unused.
*/
// 0x83139560
void CMTBLKDecf::SetState(MTFSTATE *pState, int unused)
{
    mutstate.shiftreg = pState->shiftreg;
    mdoWholeInit = pState->doWholeInit;
    mbufframes = pState->bufframes;
}

/**
  \brief Sets the codec version (1: blocks start with a PCM flag byte).
  \param codecVersion  The version.
*/
// 0x83139580
void CMTBLKDecf::SetCodecVersion(int codecVersion)
{
    mCodecVersion = codecVersion;
}

} // namespace Snd
