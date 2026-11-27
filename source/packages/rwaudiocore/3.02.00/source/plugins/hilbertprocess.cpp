// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Hilbert: the Hilbert transform plug-in's all-pass coefficients and processing, with the library's
/// MyIir2 copy of the second order IIR filter.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the Skate 2 PDB puts MyIir2::Filter in hilbertprocess.cpp (rwaudiocore 4.04.00, line 50). The four coefficient
/// sets (.data 0x8447A5FC-0x8447A64B, between hilbert.cpp's and hilberttoolside.cpp's data) are placed here, where
/// Process uses them (UNPROVEN: they could also end hilbert.cpp's data).

#include "rw/audio/core/plugins/hilbert.h"
#include "rw/audio/core/mixer.h"
#include "rw/audio/core/samplebuffer.h"

/**
  \brief Runs one mixer frame (MIXER_FRAME_SIZE samples) through the filter (the same code as Iir2::Filter).

  The loop is unrolled by 8: each output uses the input and output values of the two samples before it, so the loaded
  samples serve as the history inside the block and only the last two of each are carried over. A tiny constant
  (1.0e-18f) is added to every output so that a decaying signal never becomes denormal.
  \param pDst                Output samples.
  \param pSrc                Input samples.
  \param pFilterCoefficients Coefficients to filter with.
*/
// 0x8315D1C0
void MyIir2::Filter(float *__restrict pDst, float *__restrict pSrc,
                    MyIir2::FilterCoefficients *__restrict pFilterCoefficients)
{
    float *__restrict pEnd = pSrc + rw::audio::core::MIXER_FRAME_SIZE;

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

namespace rw {
namespace audio {
namespace core {

/// Coefficients of the two all-pass sections giving the left output its phase (a1, a2, b0, b1, b2: b0 = a2, b1 = a1,
/// b2 = 1).
Hilbert::Iir2::FilterCoefficients Hilbert::sLeftPhaseShiftCoefficients0 =
{
    -1.922875f, 0.9236513f, 0.9236513f, -1.922875f, 1.0f
};

Hilbert::Iir2::FilterCoefficients Hilbert::sLeftPhaseShiftCoefficients1 =
{
    -0.40179494f, -0.21314885f, -0.21314885f, -0.40179494f, 1.0f
};

/// Coefficients of the two all-pass sections giving the right output its phase, 90 degrees from the left's.
Hilbert::Iir2::FilterCoefficients Hilbert::sRightPhaseShiftCoefficients0 =
{
    -1.9677674f, 0.96786267f, 0.96786267f, -1.9677674f, 1.0f
};

Hilbert::Iir2::FilterCoefficients Hilbert::sRightPhaseShiftCoefficients1 =
{
    -1.2627572f, 0.34741214f, 0.34741214f, -1.2627572f, 1.0f
};

/**
  \brief Filters the mono source through the left and the right all-pass cascades into the two output channels
  (destination channel 2 holds each cascade's intermediate result), then swaps the buffers.
  \param pPlugIn  The Hilbert plug-in.
  \param pMixer   The mixer running the voice.
  \return         BUFFERSTATUS_AVAILABLE.
*/
// 0x8315D348
BufferStatus Hilbert::Process(PlugIn *pPlugIn, Mixer *pMixer, bool)
{
    Hilbert *pThis = static_cast<Hilbert *>(pPlugIn);

    SampleBuffer *pSrcSampleBuffer = pMixer->GetSrcSampleBuffer();
    SampleBuffer *pDstSampleBuffer = pMixer->GetDstSampleBuffer();

    float *pSrc = pSrcSampleBuffer->LockChannel(0);
    float *pLeft = pDstSampleBuffer->LockChannel(0);
    float *pRight = pDstSampleBuffer->LockChannel(1);
    float *pScratch = pDstSampleBuffer->LockChannel(2);

    pThis->mIir2PhaseShiftL0.Filter(pScratch, pSrc, &sLeftPhaseShiftCoefficients0);
    pThis->mIir2PhaseShiftL1.Filter(pLeft, pScratch, &sLeftPhaseShiftCoefficients1);
    pThis->mIir2PhaseShiftR0.Filter(pScratch, pSrc, &sRightPhaseShiftCoefficients0);
    pThis->mIir2PhaseShiftR1.Filter(pRight, pScratch, &sRightPhaseShiftCoefficients1);

    pMixer->SwapBuffers();
    return BUFFERSTATUS_AVAILABLE;
}

} // namespace core
} // namespace audio
} // namespace rw
