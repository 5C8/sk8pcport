// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Fir64 run time: filtering a mixer frame through the 64th order symmetric FIR (with the input
/// history kept behind the object), the Hamming window of a coefficient set and clearing the history.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name and the order of the definitions follow the Skate 2 PDB (rwaudiocore 4.04.00 fir64process.cpp:
/// Filter line 32, HammingWindow 92, ClearBuffer 166, MultiplyAccumulate 211); EAAudioCore's later
/// fir64engineprocess.cpp (Fir64Engine, with cross-fades; MultiplyAccumulate is its ConvolveUnopt) gives the
/// structure and comments.

#include <math.h>
#include "rw/audio/core/private/fir64.h"
#include "rw/audio/core/mixer.h"
#include "rw/audio/core/samplebuffer.h"
#include "rw/audio/core/system.h"
#include "ibase.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Filters the mixer's source buffer into its destination buffer and swaps them. The destination channels
         serve as scratch pads: each gets the channel's history followed by the start of its input, so the first
         mFilterOrder output samples can read their past.
  \param pMixer              The mixer running the plug-in.
  \param filterCoefficients  The first half (mFilterOrder / 2 + 1) of the symmetric coefficients.
*/
// 0x8316D368
void Fir64::Filter(Mixer *pMixer, float *filterCoefficients)
{
    SampleBuffer *pSrcSampleBuffer = pMixer->GetSrcSampleBuffer();
    SampleBuffer *pDstSampleBuffer = pMixer->GetDstSampleBuffer();

    // Locate the history buffer.
    float *pInHistory = reinterpret_cast<float *>(reinterpret_cast<unsigned int>(this) + mInHistoryOffset);

    // Copy history and start of pSrc to Dst buffer as a scratch pad area.
    float *pSrcHist = pInHistory;

    for (unsigned int i = 0; i < static_cast<unsigned int>(mChannels); i++)
    {
        float *pDst = pDstSampleBuffer->LockChannel(i);

        // copy history part
        MemCpy(pDst, pSrcHist, mHistoryBytesPerChannel);
        pSrcHist += mFilterOrder;

        // copy input part
        float *pSrcInput = pSrcSampleBuffer->LockChannel(i);
        MemCpy(pDst + mFilterOrder, pSrcInput, mHistoryBytesPerChannel);

        pDstSampleBuffer->UnlockChannel(i);
        pSrcSampleBuffer->UnlockChannel(i);
    }

    // Filter the first mFilterOrder samples in place from the scratch pad (history + input).
    for (unsigned int i = 0; i < static_cast<unsigned int>(mChannels); i++)
    {
        float *pDst = pDstSampleBuffer->LockChannel(i);

        MultiplyAccumulate(pDst, pDst + mFilterOrder, filterCoefficients, mFilterOrder);

        pDstSampleBuffer->UnlockChannel(i);
    }

    // Filter the rest of the frame straight from the source, and keep its last mFilterOrder samples as the history.
    float *pDstHist = pInHistory;

    for (unsigned int i = 0; i < static_cast<unsigned int>(mChannels); i++)
    {
        float *pDst = pDstSampleBuffer->LockChannel(i);
        float *pSrc = pSrcSampleBuffer->LockChannel(i);

        MultiplyAccumulate(pDst + mFilterOrder, pSrc + mFilterOrder, filterCoefficients,
                           MIXER_FRAME_SIZE - mFilterOrder);

        MemCpy(pDstHist, &pSrc[MIXER_FRAME_SIZE - mFilterOrder], mHistoryBytesPerChannel);
        pDstHist += mFilterOrder;

        pDstSampleBuffer->UnlockChannel(i);
        pSrcSampleBuffer->UnlockChannel(i);
    }

    pMixer->SwapBuffers();
}

/**
  \brief Multiplies the first half of a coefficient set by the Hamming window.
  \param coefficients  The coefficients (filterOrder / 2 + 1 of them).
  \param filterOrder   The filter order.
*/
// 0x83144070
void Fir64::HammingWindow(float *coefficients, int filterOrder)
{
    // multiply filter coefficients by the Hamming window
    // win[n] = 0.54 - 0.46*cos(2.0f * PI * n / M)
    for (int i = 0; i < (filterOrder / 2) + 1; i++)
    {
        *coefficients *= static_cast<float>(0.54f - 0.46f * cos(2.0f * PI * i / filterOrder));
        coefficients++;
    }
}

/**
  \brief Clears the input history of every channel.
*/
// 0x83144120
void Fir64::ClearBuffer()
{
    // Locate the history buffer.
    float *pInHistory = reinterpret_cast<float *>(reinterpret_cast<unsigned int>(this) + mInHistoryOffset);

    MemSet(pInHistory, 0, mHistoryBytesPerChannel * mChannels);
}

/**
  \brief Convolves samples with the 64th order symmetric filter: pDst[i] = pSrc[i] * coef[0] + pSrc[i - 1] * coef[1]
         + ... + pSrc[i - 64] * coef[64], where coef[j] = coef[mFilterOrder - j] for the second half.
  \param pDst                Receives numSamples filtered samples.
  \param pSrc                The input; the 64 samples before it are read too.
  \param pFilterCoefficients The first half (33) of the coefficients.
  \param numSamples          Number of samples to filter.
*/
// 0x83144140
void Fir64::MultiplyAccumulate(float *pDst, float *pSrc, float *pFilterCoefficients, unsigned int numSamples)
{
    // The output does not alias the filter (the binary reads mFilterOrder once, outside the loop).
    float *__restrict pOut = pDst;

    // optimized for order = 64
    for (int i = 0; i < static_cast<int>(numSamples); i++)
    {
        float accumulator = 0.0f;

        for (int j = 0; j < 33; j += 3)    // [0 .. filterOrder/2]
        {
            accumulator += pFilterCoefficients[j] * pSrc[i - j]
                         + pFilterCoefficients[j + 1] * pSrc[i - j - 1]
                         + pFilterCoefficients[j + 2] * pSrc[i - j - 2];
        }

        for (int j = 33; j <= 64; j += 8)  // [filterOrder/2 + 1 .. filterOrder], mirrored coefficients
        {
            accumulator += pFilterCoefficients[mFilterOrder - j] * pSrc[i - j]
                         + pFilterCoefficients[mFilterOrder - j - 1] * pSrc[i - j - 1]
                         + pFilterCoefficients[mFilterOrder - j - 2] * pSrc[i - j - 2]
                         + pFilterCoefficients[mFilterOrder - j - 3] * pSrc[i - j - 3]
                         + pFilterCoefficients[mFilterOrder - j - 4] * pSrc[i - j - 4]
                         + pFilterCoefficients[mFilterOrder - j - 5] * pSrc[i - j - 5]
                         + pFilterCoefficients[mFilterOrder - j - 6] * pSrc[i - j - 6]
                         + pFilterCoefficients[mFilterOrder - j - 7] * pSrc[i - j - 7];
        }

        pOut[i] = accumulator;
    }
}

} // namespace core
} // namespace audio
} // namespace rw
