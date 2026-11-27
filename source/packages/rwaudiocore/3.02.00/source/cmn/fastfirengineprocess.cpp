// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::FastFirEngine processing: the partitioned FFT convolution of one mix frame (Filter) and its
/// VMX complex multiply-accumulate.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name and the definition order follow the Skate 2 PDB (rwaudiocore 4.04.00 fastfirengineprocess.cpp:
/// MultiplyAccumulateComplex line 258, Filter 941); EAAudioCore's later fastfirengineprocess.cpp gives the names and
/// comments (its Xenon VMX path is gone). Names of locals are reconstructions.

#include <xtl.h>
#include "rw/audio/core/private/fastfirengine.h"
#include "rw/audio/core/private/fft.h"
#include "rw/audio/core/samplebuffer.h"
#include "ibase.h"

namespace rw {
namespace audio {
namespace core {

// The complex multiply-accumulate works as follows:
// Let z1 = a1 + ib1, and z2 = a2 + ib2
// then z3 = z1 * z2 = (a1 + ib1) * (a2 + ib2) = a1a2 + ia1b2 + ia2b1 - b1b2
//  = (a1a2 - b1b2) + i(a1b2 + a2b1) = Re(z3) + iIm(z3), and therefore
//    Re(z3) = a1a2 - b1b2
//    Im(z3) = a1b2 + a2b1
// Here 1 is the signal and 2 the filter (a = real, b = imaginary). The FFT packs its result as pairs of real and
// imaginary parts (interleaved).

/**
  \brief Multiplies one block of the FFT'd signal by one filter block and adds the products to the output, 16 complex
         values (32 floats) per pass with VMX: the interleaved values are split into real and imaginary vectors,
         multiplied, interleaved again and added.
  \param pInput   The FFT'd signal block (mFFTSamplesRetained floats, 16-byte aligned).
  \param pFilter  The filter block: its header (the first short is the scale the samples are divided by), then
                  mFFTSamplesRetained 16-bit samples.
  \param pOutput  The accumulated spectrum (mFFTSamplesRetained floats, 16-byte aligned).
*/
// 0x83142A00
void FastFirEngine::MultiplyAccumulateComplex(float *__restrict pInput, short *__restrict pFilter,
                                              float *__restrict pOutput)
{
    // Split interleaved complex values of two vectors into their real and imaginary parts, and back.
    static const XMVECTOR permuteReal = XMVectorSetInt(XM_PERMUTE_0X, XM_PERMUTE_0Z, XM_PERMUTE_1X, XM_PERMUTE_1Z);
    static const XMVECTOR permuteImag = XMVectorSetInt(XM_PERMUTE_0Y, XM_PERMUTE_0W, XM_PERMUTE_1Y, XM_PERMUTE_1W);
    static const XMVECTOR permuteInterleaveHigh =
        XMVectorSetInt(XM_PERMUTE_0X, XM_PERMUTE_1X, XM_PERMUTE_0Y, XM_PERMUTE_1Y);
    static const XMVECTOR permuteInterleaveLow =
        XMVectorSetInt(XM_PERMUTE_0Z, XM_PERMUTE_1Z, XM_PERMUTE_0W, XM_PERMUTE_1W);

    short *__restrict pFilterSamples = pFilter + FILTER_BLOCK_HEADER_SHORTS;

    // Touch the first two cache lines of each buffer.
    __dcbt(0, pFilter);
    for (int i = 0; i < 256; i += 128)
    {
        __dcbt(i, pFilterSamples);
        __dcbt(i, pInput);
        __dcbt(i, pOutput);
    }

    float scaleValue = 1.0f / static_cast<float>(*pFilter);
    XMVECTOR scaleVec;
    scaleVec.x = scaleValue;
    scaleVec.y = scaleValue;
    scaleVec.z = scaleValue;
    scaleVec.w = scaleValue;

    // Indexed from the start of each buffer (the binary derives the output address from the signal's).
    XMVECTOR *__restrict pFilterVec = reinterpret_cast<XMVECTOR *>(pFilterSamples);
    XMVECTOR *__restrict pInputVec = reinterpret_cast<XMVECTOR *>(pInput);
    XMVECTOR *__restrict pOutputVec = reinterpret_cast<XMVECTOR *>(pOutput);
    for (int j = 0; j < mFFTSamplesRetained / 32; j++)
    {
        // 32 filter samples: to float, scaled, split into real and imaginary parts.
        XMVECTOR filter0 = pFilterVec[j * 4 + 0];
        XMVECTOR filter1 = pFilterVec[j * 4 + 1];
        XMVECTOR filter2 = pFilterVec[j * 4 + 2];
        XMVECTOR filter3 = pFilterVec[j * 4 + 3];
        // Touch ahead: the line 256 bytes past the end of this pass, here and for the signal and output.
        __dcbt(j * 64 + 320, pFilterSamples);

        XMVECTOR filt0 = __vmulfp(__vcfsx(__vupkhsh(filter0), 0), scaleVec);
        XMVECTOR filt1 = __vmulfp(__vcfsx(__vupklsh(filter0), 0), scaleVec);
        XMVECTOR filt2 = __vmulfp(__vcfsx(__vupkhsh(filter1), 0), scaleVec);
        XMVECTOR filt3 = __vmulfp(__vcfsx(__vupklsh(filter1), 0), scaleVec);
        XMVECTOR filt4 = __vmulfp(__vcfsx(__vupkhsh(filter2), 0), scaleVec);
        XMVECTOR filt5 = __vmulfp(__vcfsx(__vupklsh(filter2), 0), scaleVec);
        XMVECTOR filt6 = __vmulfp(__vcfsx(__vupkhsh(filter3), 0), scaleVec);
        XMVECTOR filt7 = __vmulfp(__vcfsx(__vupklsh(filter3), 0), scaleVec);

        XMVECTOR filterReal0 = __vperm(filt0, filt1, permuteReal);
        XMVECTOR filterImag0 = __vperm(filt0, filt1, permuteImag);
        XMVECTOR filterReal1 = __vperm(filt2, filt3, permuteReal);
        XMVECTOR filterImag1 = __vperm(filt2, filt3, permuteImag);
        XMVECTOR filterReal2 = __vperm(filt4, filt5, permuteReal);
        XMVECTOR filterImag2 = __vperm(filt4, filt5, permuteImag);
        XMVECTOR filterReal3 = __vperm(filt6, filt7, permuteReal);
        XMVECTOR filterImag3 = __vperm(filt6, filt7, permuteImag);

        // 32 signal floats, split into real and imaginary parts.
        XMVECTOR input0 = pInputVec[j * 8 + 0];
        XMVECTOR input1 = pInputVec[j * 8 + 1];
        XMVECTOR input2 = pInputVec[j * 8 + 2];
        XMVECTOR input3 = pInputVec[j * 8 + 3];
        XMVECTOR input4 = pInputVec[j * 8 + 4];
        XMVECTOR input5 = pInputVec[j * 8 + 5];
        XMVECTOR input6 = pInputVec[j * 8 + 6];
        XMVECTOR input7 = pInputVec[j * 8 + 7];
        __dcbt(j * 128 + 384, pInput);

        XMVECTOR inputReal0 = __vperm(input0, input1, permuteReal);
        XMVECTOR inputImag0 = __vperm(input0, input1, permuteImag);
        XMVECTOR inputReal1 = __vperm(input2, input3, permuteReal);
        XMVECTOR inputImag1 = __vperm(input2, input3, permuteImag);
        XMVECTOR inputReal2 = __vperm(input4, input5, permuteReal);
        XMVECTOR inputImag2 = __vperm(input4, input5, permuteImag);
        XMVECTOR inputReal3 = __vperm(input6, input7, permuteReal);
        XMVECTOR inputImag3 = __vperm(input6, input7, permuteImag);

        // Re = a1a2 - b1b2, Im = a1b2 + a2b1
        XMVECTOR realReal0 = __vmulfp(filterReal0, inputReal0);
        XMVECTOR imagImag0 = __vmulfp(filterImag0, inputImag0);
        XMVECTOR realImag0 = __vmulfp(filterReal0, inputImag0);
        XMVECTOR imagReal0 = __vmulfp(filterImag0, inputReal0);
        XMVECTOR realReal1 = __vmulfp(filterReal1, inputReal1);
        XMVECTOR imagImag1 = __vmulfp(filterImag1, inputImag1);
        XMVECTOR realImag1 = __vmulfp(filterReal1, inputImag1);
        XMVECTOR imagReal1 = __vmulfp(filterImag1, inputReal1);
        XMVECTOR realReal2 = __vmulfp(filterReal2, inputReal2);
        XMVECTOR imagImag2 = __vmulfp(filterImag2, inputImag2);
        XMVECTOR realImag2 = __vmulfp(filterReal2, inputImag2);
        XMVECTOR imagReal2 = __vmulfp(filterImag2, inputReal2);
        XMVECTOR realReal3 = __vmulfp(filterReal3, inputReal3);
        XMVECTOR imagImag3 = __vmulfp(filterImag3, inputImag3);
        XMVECTOR realImag3 = __vmulfp(filterReal3, inputImag3);
        XMVECTOR imagReal3 = __vmulfp(filterImag3, inputReal3);

        XMVECTOR real0 = __vsubfp(realReal0, imagImag0);
        XMVECTOR imag0 = __vaddfp(realImag0, imagReal0);
        XMVECTOR real1 = __vsubfp(realReal1, imagImag1);
        XMVECTOR imag1 = __vaddfp(realImag1, imagReal1);
        XMVECTOR real2 = __vsubfp(realReal2, imagImag2);
        XMVECTOR imag2 = __vaddfp(realImag2, imagReal2);
        XMVECTOR real3 = __vsubfp(realReal3, imagImag3);
        XMVECTOR imag3 = __vaddfp(realImag3, imagReal3);

        // Interleave the products again and add them to the output.
        XMVECTOR product0 = __vperm(real0, imag0, permuteInterleaveHigh);
        XMVECTOR product1 = __vperm(real0, imag0, permuteInterleaveLow);
        XMVECTOR product2 = __vperm(real1, imag1, permuteInterleaveHigh);
        XMVECTOR product3 = __vperm(real1, imag1, permuteInterleaveLow);
        XMVECTOR product4 = __vperm(real2, imag2, permuteInterleaveHigh);
        XMVECTOR product5 = __vperm(real2, imag2, permuteInterleaveLow);
        XMVECTOR product6 = __vperm(real3, imag3, permuteInterleaveHigh);
        XMVECTOR product7 = __vperm(real3, imag3, permuteInterleaveLow);

        XMVECTOR output0 = pOutputVec[j * 8 + 0];
        XMVECTOR output1 = pOutputVec[j * 8 + 1];
        XMVECTOR output2 = pOutputVec[j * 8 + 2];
        XMVECTOR output3 = pOutputVec[j * 8 + 3];
        XMVECTOR output4 = pOutputVec[j * 8 + 4];
        XMVECTOR output5 = pOutputVec[j * 8 + 5];
        XMVECTOR output6 = pOutputVec[j * 8 + 6];
        XMVECTOR output7 = pOutputVec[j * 8 + 7];
        pOutputVec[j * 8 + 0] = __vaddfp(product0, output0);
        pOutputVec[j * 8 + 1] = __vaddfp(product1, output1);
        pOutputVec[j * 8 + 2] = __vaddfp(product2, output2);
        pOutputVec[j * 8 + 3] = __vaddfp(product3, output3);
        pOutputVec[j * 8 + 4] = __vaddfp(product4, output4);
        pOutputVec[j * 8 + 5] = __vaddfp(product5, output5);
        pOutputVec[j * 8 + 6] = __vaddfp(product6, output6);
        pOutputVec[j * 8 + 7] = __vaddfp(product7, output7);
        __dcbt(j * 128 + 384, pOutput);
    }
}

/**
  \brief Filters one mix frame. The input frame is queued into the FFT buffer being filled; the work of the previous
         FFT block (FFTs of its input channels, multiply-accumulates of its signal blocks with the filter blocks,
         inverse FFTs) is done in the shares LoadDistributionCalc gave this frame; at the block's last frame the inverse
         FFTs are overlap-added and the buffers swap. The output frame is copied from the active overlap-add buffer.
  \param pSrcSampleBuffer  The input frame (mInputChannels channels).
  \param pDstSampleBuffer  Receives the output frame (mOutputChannels channels).
  \param pSystem           The audio system (unused).
*/
// 0x8316CC88
void FastFirEngine::Filter(SampleBuffer *pSrcSampleBuffer, SampleBuffer *pDstSampleBuffer, System *pSystem)
{
    float *pSignal = 0;
    short *pFilter = 0;

    // Queue the input frame.
    for (unsigned int ch = 0; ch < mInputChannels; ch++)
    {
        MemCpy(mpFFTBuf[mFFTBufQueuing] + mNumMixFrameSamples * mFrameCounter + mFFTBufStride * ch,
               pSrcSampleBuffer->LockChannel(ch), mNumMixFrameSamples * sizeof(float));
    }

    MixFrameWork *pMixFrameWork = mpMixFrameWork;

    // FFT this frame's share of the input channels of the full buffer (not the one queuing) and store each into the
    // current signal block.
    if (pMixFrameWork[mFrameCounter].FFTChannels > 0)
    {
        void *pFFTInstance = mFFTInstance.pData;
        int fftBufIndex = !mFFTBufQueuing;
        for (int ch = mChannelsFFTd; ch < pMixFrameWork[mFrameCounter].FFTChannels + mChannelsFFTd; ch++)
        {
            float *pFFTBuf = mpFFTBuf[fftBufIndex] + mFFTBufStride * ch;

            // Zero padding for a linear convolution.
            MemSet(pFFTBuf + mFFTInputSamples, 0, (mFFTSamples - mFFTInputSamples) * sizeof(float));
            FFT_ForwardReal(pFFTInstance, pFFTBuf);
            MemCpy(mpSignalBuf + (mCurrentBlock * mInputChannels + ch) * mSignalBufStride, pFFTBuf,
                   mFFTSamplesRetained * sizeof(float));
        }
        mChannelsFFTd += pMixFrameWork[mFrameCounter].FFTChannels;
    }

    // Multiply-accumulate this frame's share of the blocks: signal block (current - n) with filter block n.
    if (pMixFrameWork[mFrameCounter].MACBlocks > 0)
    {
        for (int outCh = 0; outCh < mOutputChannels; outCh++)
        {
            float *pIFFTBuf = mpIFFTBuf + mIFFTBufStride * outCh;
            if (mBlocksMACd == 0)
                MemSet(pIFFTBuf, 0, mIFFTBufStride * sizeof(float));

            for (int block = mBlocksMACd; block < pMixFrameWork[mFrameCounter].MACBlocks + mBlocksMACd; block++)
            {
                int signalBlock = mCurrentBlock - block;
                if (signalBlock < 0)
                    signalBlock += mBlocks;

                // A mono filter or a mono signal is set only for output channel 0; later output channels reuse the
                // pointer of channel 0's last block (as in the binary).
                if (mFilterChannels == 1)
                {
                    if (outCh == 0)
                        pFilter = mpFilterBuf + mFilterBlockStride * block;
                }
                else
                {
                    pFilter = mpFilterBuf + (mFilterChannels * block + outCh) * mFilterBlockStride;
                }

                if (mInputChannels == 1)
                {
                    if (outCh == 0)
                        pSignal = mpSignalBuf + mSignalBufStride * signalBlock;
                }
                else
                {
                    pSignal = mpSignalBuf + (mInputChannels * signalBlock + outCh) * mSignalBufStride;
                }

                MultiplyAccumulateComplex(pSignal, pFilter, pIFFTBuf);
            }
        }
        mBlocksMACd += pMixFrameWork[mFrameCounter].MACBlocks;
    }

    // Inverse FFT this frame's share of the output channels.
    if (pMixFrameWork[mFrameCounter].IFFTChannels > 0)
    {
        void *pFFTInstance = mFFTInstance.pData;
        for (int ch = mChannelsIFFTd; ch < pMixFrameWork[mFrameCounter].IFFTChannels + mChannelsIFFTd; ch++)
        {
            FFT_InverseReal(pFFTInstance, mpIFFTBuf + mIFFTBufStride * ch);
        }
        mChannelsIFFTd += pMixFrameWork[mFrameCounter].IFFTChannels;
    }

    if (mFrameCounter >= mFramesPerFFT - 1)
    {
        // Last frame of the block: overlap-add. The first half of each inverse FFT adds to the inactive buffer (the
        // previous block's tail), which becomes the output; the second half is the tail for the next block.
        float *pOverlapAddBuf = mpOverlapAddBuf[!mOverlapAddBufActive];
        for (int ch = 0; ch < mOutputChannels; ch++)
        {
            float *pIFFTBuf = mpIFFTBuf + mIFFTBufStride * ch;
            float *pTailBuf = mpOverlapAddBuf[mOverlapAddBufActive] + mFFTInputSamples * ch;
            float *pOutputBuf = pOverlapAddBuf + mFFTInputSamples * ch;
            for (int i = 0; i < mFFTInputSamples; i++)
            {
                pOutputBuf[i] = pIFFTBuf[i] + pOutputBuf[i];
                pTailBuf[i] = pIFFTBuf[mFFTInputSamples + i];
            }
        }

        if (++mCurrentBlock >= mBlocks)
            mCurrentBlock = 0;

        // Swap the buffers and start the next block.
        if (mOverlapAddBufActive == 0)
        {
            mOverlapAddBufActive = 1;
            mFFTBufQueuing = 1;
        }
        else
        {
            mOverlapAddBufActive = 0;
            mFFTBufQueuing = 0;
        }
        mFrameCounter = 0;
        mChannelsFFTd = 0;
        mBlocksMACd = 0;
        mChannelsIFFTd = 0;
    }
    else
    {
        mFrameCounter++;
    }

    // Output this frame of the active overlap-add buffer.
    for (unsigned int ch = 0; ch < mOutputChannels; ch++)
    {
        MemCpy(pDstSampleBuffer->LockChannel(ch),
               mpOverlapAddBuf[mOverlapAddBufActive] + mNumMixFrameSamples * mFrameCounter + mFFTInputSamples * ch,
               mNumMixFrameSamples * sizeof(float));
    }
}

} // namespace core
} // namespace audio
} // namespace rw
