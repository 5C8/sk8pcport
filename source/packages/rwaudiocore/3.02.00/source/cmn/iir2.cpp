// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Iir2: the second order IIR (biquad) filter loop and history reset.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// so its contents and their order come from the code addresses and the names of locals are reconstructions.

#include "rw/audio/core/system.h"
#include "rw/audio/core/private/iir2.h"

namespace rw {
namespace audio {
namespace core {

/**
    \brief Runs one mixer frame (MIXER_FRAME_SIZE samples) through the filter.

    The loop is unrolled by 8: each output uses the input and output values of the two samples before it, so the
    loaded samples serve as the history inside the block and only the last two of each are carried over.
    A tiny constant (1.0e-18f) is added to every output so that a decaying signal never becomes denormal
    (denormals are very slow on some CPUs); it is far below audibility.
    \param pDst                Output samples.
    \param pSrc                Input samples.
    \param pFilterCoefficients Coefficients to filter with.
*/
// 0x83145538
void Iir2::Filter(float *__restrict pDst, float *__restrict pSrc, Iir2::FilterCoefficients *__restrict pFilterCoefficients)
{
    float *__restrict pEnd = pSrc + MIXER_FRAME_SIZE;

    float a1 = pFilterCoefficients->a1;
    float a2 = pFilterCoefficients->a2;
    float b0 = pFilterCoefficients->b0;
    float b1 = pFilterCoefficients->b1;
    float b2 = pFilterCoefficients->b2;

    // Load the history.
    float srcMinus1 = mInHistory.delay1;
    float srcMinus2 = mInHistory.delay2;
    float dstMinus1 = mOutHistory.delay1;
    float dstMinus2 = mOutHistory.delay2;

    while (pSrc < pEnd)
    {
        float src0 = pSrc[0];
        float src1 = pSrc[1];
        float src2 = pSrc[2];
        float src3 = pSrc[3];
        float src4 = pSrc[4];
        float src5 = pSrc[5];
        float src6 = pSrc[6];
        float src7 = pSrc[7];

        float dst0 = (b0 * src0) + (b1 * srcMinus1) + (b2 * srcMinus2) + 1.0e-18f - (a1 * dstMinus1) - (a2 * dstMinus2);
        float dst1 = (b0 * src1) + (b1 * src0) + (b2 * srcMinus1) + 1.0e-18f - (a1 * dst0) - (a2 * dstMinus1);
        float dst2 = (b0 * src2) + (b1 * src1) + (b2 * src0) + 1.0e-18f - (a1 * dst1) - (a2 * dst0);
        float dst3 = (b0 * src3) + (b1 * src2) + (b2 * src1) + 1.0e-18f - (a1 * dst2) - (a2 * dst1);
        float dst4 = (b0 * src4) + (b1 * src3) + (b2 * src2) + 1.0e-18f - (a1 * dst3) - (a2 * dst2);
        float dst5 = (b0 * src5) + (b1 * src4) + (b2 * src3) + 1.0e-18f - (a1 * dst4) - (a2 * dst3);
        float dst6 = (b0 * src6) + (b1 * src5) + (b2 * src4) + 1.0e-18f - (a1 * dst5) - (a2 * dst4);
        float dst7 = (b0 * src7) + (b1 * src6) + (b2 * src5) + 1.0e-18f - (a1 * dst6) - (a2 * dst5);

        pDst[0] = dst0;
        pDst[1] = dst1;
        pDst[2] = dst2;
        pDst[3] = dst3;
        pDst[4] = dst4;
        pDst[5] = dst5;
        pDst[6] = dst6;
        pDst[7] = dst7;

        // Shift the history for the next block.
        srcMinus2 = src6;
        srcMinus1 = src7;
        dstMinus2 = dst6;
        dstMinus1 = dst7;

        pSrc += 8;
        pDst += 8;
    }

    // Save the history for the next frame.
    mInHistory.delay1 = srcMinus1;
    mInHistory.delay2 = srcMinus2;
    mOutHistory.delay1 = dstMinus1;
    mOutHistory.delay2 = dstMinus2;
}

/**
    \brief Clears the input and output history (silence before the next frame).
*/
// 0x831456C0
void Iir2::ClearBuffer()
{
    mInHistory.delay1 = 0.0f;
    mInHistory.delay2 = 0.0f;
    mOutHistory.delay1 = 0.0f;
    mOutHistory.delay2 = 0.0f;
}

} // namespace core
} // namespace audio
} // namespace rw
