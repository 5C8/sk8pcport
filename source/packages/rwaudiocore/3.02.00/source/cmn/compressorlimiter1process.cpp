// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::CompressorLimiter1: the compressor/limiter kernel's processing (level follower, gain exponent
/// and gain per sample), configuration and reset.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name and the order Process, Configure, ClearBuffer come from the Skate 2 PDB (rwaudiocore 4.04.00,
/// compressorlimiter1process.cpp:1011, 2085, 2100; Skate 2's Process is the same code, 9352 bytes). Its line table
/// puts each 32-sample block of a Process loop on one line (1691 and 1924, about a thousand instructions each), so
/// the blocks were macros; the vector names (lpfDelay1Vec1-8, exponentVals1-8, thresholdOnInverseVec, iVect) are
/// Skate 2's. The Xenon version is VMX: the gains are XMVectorPowEst of the levels, the minimum across grouped
/// channels an unsigned compare of the gains' bits (positive floats order as integers).

#include <xtl.h>
#include <xboxmath.h>
#include "rw/audio/core/private/compressorlimiter1.h"
#include "rw/audio/core/mixer.h"
#include "rw/audio/core/samplebuffer.h"
#include "rw/audio/core/system.h"
#include "ibase.h"

namespace rw {
namespace audio {
namespace core {

/// Pole of the level follower's one pole low pass (FilterAbsSignal).
const float CompressorLimiter1::mLpfPole = 0.997f;

/// One sample of a block: the level follower's output, then the gain exponent stepped with it.
#define CL1_SAMPLE(n, sample, prevLpfDelay1, prevExponent) \
    float lpfDelay1_##n = FilterAbsSignal(sample, prevLpfDelay1); \
    float exponent_##n = CalcExponent(prevExponent, lpfDelay1_##n)

/// Levels and gain exponents of the 32 samples pSrc[i] to pSrc[i + 31], continuing from the channel's history.
#define CL1_CALC_BLOCK \
    CL1_SAMPLE(0, pSrc[i + 0], pHistory->lpfDelay1, pHistory->compExponentCurrent); \
    CL1_SAMPLE(1, pSrc[i + 1], lpfDelay1_0, exponent_0); \
    CL1_SAMPLE(2, pSrc[i + 2], lpfDelay1_1, exponent_1); \
    CL1_SAMPLE(3, pSrc[i + 3], lpfDelay1_2, exponent_2); \
    CL1_SAMPLE(4, pSrc[i + 4], lpfDelay1_3, exponent_3); \
    CL1_SAMPLE(5, pSrc[i + 5], lpfDelay1_4, exponent_4); \
    CL1_SAMPLE(6, pSrc[i + 6], lpfDelay1_5, exponent_5); \
    CL1_SAMPLE(7, pSrc[i + 7], lpfDelay1_6, exponent_6); \
    CL1_SAMPLE(8, pSrc[i + 8], lpfDelay1_7, exponent_7); \
    CL1_SAMPLE(9, pSrc[i + 9], lpfDelay1_8, exponent_8); \
    CL1_SAMPLE(10, pSrc[i + 10], lpfDelay1_9, exponent_9); \
    CL1_SAMPLE(11, pSrc[i + 11], lpfDelay1_10, exponent_10); \
    CL1_SAMPLE(12, pSrc[i + 12], lpfDelay1_11, exponent_11); \
    CL1_SAMPLE(13, pSrc[i + 13], lpfDelay1_12, exponent_12); \
    CL1_SAMPLE(14, pSrc[i + 14], lpfDelay1_13, exponent_13); \
    CL1_SAMPLE(15, pSrc[i + 15], lpfDelay1_14, exponent_14); \
    CL1_SAMPLE(16, pSrc[i + 16], lpfDelay1_15, exponent_15); \
    CL1_SAMPLE(17, pSrc[i + 17], lpfDelay1_16, exponent_16); \
    CL1_SAMPLE(18, pSrc[i + 18], lpfDelay1_17, exponent_17); \
    CL1_SAMPLE(19, pSrc[i + 19], lpfDelay1_18, exponent_18); \
    CL1_SAMPLE(20, pSrc[i + 20], lpfDelay1_19, exponent_19); \
    CL1_SAMPLE(21, pSrc[i + 21], lpfDelay1_20, exponent_20); \
    CL1_SAMPLE(22, pSrc[i + 22], lpfDelay1_21, exponent_21); \
    CL1_SAMPLE(23, pSrc[i + 23], lpfDelay1_22, exponent_22); \
    CL1_SAMPLE(24, pSrc[i + 24], lpfDelay1_23, exponent_23); \
    CL1_SAMPLE(25, pSrc[i + 25], lpfDelay1_24, exponent_24); \
    CL1_SAMPLE(26, pSrc[i + 26], lpfDelay1_25, exponent_25); \
    CL1_SAMPLE(27, pSrc[i + 27], lpfDelay1_26, exponent_26); \
    CL1_SAMPLE(28, pSrc[i + 28], lpfDelay1_27, exponent_27); \
    CL1_SAMPLE(29, pSrc[i + 29], lpfDelay1_28, exponent_28); \
    CL1_SAMPLE(30, pSrc[i + 30], lpfDelay1_29, exponent_29); \
    CL1_SAMPLE(31, pSrc[i + 31], lpfDelay1_30, exponent_30);

/// Fills a vector with four floats.
#define CL1_SET(vec, a, b, c, d) \
    vec.x = a; \
    vec.y = b; \
    vec.z = c; \
    vec.w = d

/// The block's levels and exponents as vectors.
#define CL1_SET_BLOCK \
    CL1_SET(lpfDelay1Vec1, lpfDelay1_0, lpfDelay1_1, lpfDelay1_2, lpfDelay1_3); \
    CL1_SET(exponentVals1, exponent_0, exponent_1, exponent_2, exponent_3); \
    CL1_SET(lpfDelay1Vec2, lpfDelay1_4, lpfDelay1_5, lpfDelay1_6, lpfDelay1_7); \
    CL1_SET(exponentVals2, exponent_4, exponent_5, exponent_6, exponent_7); \
    CL1_SET(lpfDelay1Vec3, lpfDelay1_8, lpfDelay1_9, lpfDelay1_10, lpfDelay1_11); \
    CL1_SET(exponentVals3, exponent_8, exponent_9, exponent_10, exponent_11); \
    CL1_SET(lpfDelay1Vec4, lpfDelay1_12, lpfDelay1_13, lpfDelay1_14, lpfDelay1_15); \
    CL1_SET(exponentVals4, exponent_12, exponent_13, exponent_14, exponent_15); \
    CL1_SET(lpfDelay1Vec5, lpfDelay1_16, lpfDelay1_17, lpfDelay1_18, lpfDelay1_19); \
    CL1_SET(exponentVals5, exponent_16, exponent_17, exponent_18, exponent_19); \
    CL1_SET(lpfDelay1Vec6, lpfDelay1_20, lpfDelay1_21, lpfDelay1_22, lpfDelay1_23); \
    CL1_SET(exponentVals6, exponent_20, exponent_21, exponent_22, exponent_23); \
    CL1_SET(lpfDelay1Vec7, lpfDelay1_24, lpfDelay1_25, lpfDelay1_26, lpfDelay1_27); \
    CL1_SET(exponentVals7, exponent_24, exponent_25, exponent_26, exponent_27); \
    CL1_SET(lpfDelay1Vec8, lpfDelay1_28, lpfDelay1_29, lpfDelay1_30, lpfDelay1_31); \
    CL1_SET(exponentVals8, exponent_28, exponent_29, exponent_30, exponent_31);

/// Gain of four samples: (level / mThresholdOn) raised to the gain exponent.
#define CL1_GAIN(lpfDelay1Vec, exponentVals) \
    XMVectorPowEst(XMVectorMultiply(lpfDelay1Vec, thresholdOnInverseVec), exponentVals)

/// Grouped channels: the smaller of the gain so far (gains of the earlier channels) and this channel's gain; the
/// first channel just stores its gain.
#define CL1_GROUP_GAIN(pGain, offset, gainVec) \
    { \
        XMVECTOR prevGainVec = __lvx(pGain, offset); \
        XMVECTOR minGainVec = __vsel(prevGainVec, gainVec, __vcmpgtuw(prevGainVec, gainVec)); \
        __stvx(__vsel(minGainVec, gainVec, isFirstChannelVec), pGain, offset); \
    }

/**
  \brief Compresses the first numChannels channels of the mixer's source buffer into its destination buffer, then
  swaps the buffers. Each channel's level follower and gain exponent run sample by sample from the channel's
  history; the gain is (level / mThresholdOn) ^ exponent. Without mGroupChannels each channel gets its own gains
  (written to its destination channel, then multiplied with the source); with it every channel gets the smallest
  gain of all channels at each sample (collected in destination channel 0, which is applied last).
  \param pMixer       The mixer running the voice.
  \param numChannels  Number of channels to process.
*/
// 0x8313E2A8
void CompressorLimiter1::Process(Mixer *pMixer, int numChannels)
{
    SampleBuffer *pSrcSampleBuffer = pMixer->GetSrcSampleBuffer();
    SampleBuffer *pDstSampleBuffer = pMixer->GetDstSampleBuffer();
    History *pHistory = mChannelHistory;

    for (unsigned int channel = 0; channel < static_cast<unsigned int>(numChannels); ++channel, ++pHistory)
    {
        float *__restrict pGroupGain = NULL;
        float *__restrict pDst = pDstSampleBuffer->LockChannel(channel);
        if (mGroupChannels)
        {
            pGroupGain = (channel != 0) ? pDstSampleBuffer->LockChannel(0) : pDst;
        }
        float *pSrc = pSrcSampleBuffer->LockChannel(channel);

        __dcbt(0, pSrc);
        __dcbt(128, pSrc);
        __dcbt(256, pSrc);
        __dcbt(384, pSrc);

        XMVECTOR lpfDelay1Vec1, lpfDelay1Vec2, lpfDelay1Vec3, lpfDelay1Vec4;
        XMVECTOR lpfDelay1Vec5, lpfDelay1Vec6, lpfDelay1Vec7, lpfDelay1Vec8;
        XMVECTOR exponentVals1, exponentVals2, exponentVals3, exponentVals4;
        XMVECTOR exponentVals5, exponentVals6, exponentVals7, exponentVals8;
        XMVECTOR thresholdOnInverseVec;

        if (!mGroupChannels)
        {
            __dcbt(0, pDst);
            __dcbt(128, pDst);
            __dcbt(256, pDst);
            __dcbt(384, pDst);

            for (int i = 0; i < MIXER_FRAME_SIZE; i += 32)
            {
                CL1_CALC_BLOCK;
                pHistory->compExponentCurrent = exponent_31;
                pHistory->lpfDelay1 = lpfDelay1_31;

                // The binary's prefetch offset grows by 128 bytes per sample (four lines ahead only in the first
                // block); kept.
                __dcbt(i * 128 + 512, pSrc);
                __dcbt(i * 128 + 512, pDst);

                float thresholdOnInverse = 1.0f / mThresholdOn;
                thresholdOnInverseVec.x = thresholdOnInverse;
                thresholdOnInverseVec.y = thresholdOnInverse;
                thresholdOnInverseVec.z = thresholdOnInverse;
                thresholdOnInverseVec.w = thresholdOnInverse;
                CL1_SET_BLOCK;

                // The gains go to the destination channel for now; the source is multiplied in after all channels.
                __stvx(CL1_GAIN(lpfDelay1Vec1, exponentVals1), pDst + i, 0);
                __stvx(CL1_GAIN(lpfDelay1Vec2, exponentVals2), pDst + i, 16);
                __stvx(CL1_GAIN(lpfDelay1Vec3, exponentVals3), pDst + i, 32);
                __stvx(CL1_GAIN(lpfDelay1Vec4, exponentVals4), pDst + i, 48);
                __stvx(CL1_GAIN(lpfDelay1Vec5, exponentVals5), pDst + i, 64);
                __stvx(CL1_GAIN(lpfDelay1Vec6, exponentVals6), pDst + i, 80);
                __stvx(CL1_GAIN(lpfDelay1Vec7, exponentVals7), pDst + i, 96);
                __stvx(CL1_GAIN(lpfDelay1Vec8, exponentVals8), pDst + i, 112);
            }
        }
        else
        {
            __dcbt(0, pGroupGain);
            __dcbt(128, pGroupGain);
            __dcbt(256, pGroupGain);
            __dcbt(384, pGroupGain);

            // All lanes set on the first channel, whose gains are stored without the minimum.
            XMVECTOR zeroVec;
            zeroVec.x = 0.0f;
            zeroVec.y = 0.0f;
            zeroVec.z = 0.0f;
            zeroVec.w = 0.0f;
            XMVECTOR iVect;
            iVect.x = static_cast<float>(channel);
            iVect.y = static_cast<float>(channel);
            iVect.z = static_cast<float>(channel);
            iVect.w = static_cast<float>(channel);
            XMVECTOR isFirstChannelVec = XMVectorEqual(iVect, zeroVec);

            for (int i = 0; i < MIXER_FRAME_SIZE; i += 32)
            {
                CL1_CALC_BLOCK;
                pHistory->compExponentCurrent = exponent_31;
                pHistory->lpfDelay1 = lpfDelay1_31;

                __dcbt(i * 128 + 512, pSrc);
                __dcbt(i * 128 + 512, pGroupGain);

                float thresholdOnInverse = 1.0f / mThresholdOn;
                thresholdOnInverseVec.x = thresholdOnInverse;
                thresholdOnInverseVec.y = thresholdOnInverse;
                thresholdOnInverseVec.z = thresholdOnInverse;
                thresholdOnInverseVec.w = thresholdOnInverse;
                CL1_SET_BLOCK;

                XMVECTOR gainVec1 = CL1_GAIN(lpfDelay1Vec1, exponentVals1);
                XMVECTOR gainVec2 = CL1_GAIN(lpfDelay1Vec2, exponentVals2);
                XMVECTOR gainVec3 = CL1_GAIN(lpfDelay1Vec3, exponentVals3);
                XMVECTOR gainVec4 = CL1_GAIN(lpfDelay1Vec4, exponentVals4);
                XMVECTOR gainVec5 = CL1_GAIN(lpfDelay1Vec5, exponentVals5);
                XMVECTOR gainVec6 = CL1_GAIN(lpfDelay1Vec6, exponentVals6);
                XMVECTOR gainVec7 = CL1_GAIN(lpfDelay1Vec7, exponentVals7);
                XMVECTOR gainVec8 = CL1_GAIN(lpfDelay1Vec8, exponentVals8);

                CL1_GROUP_GAIN(pGroupGain + i, 0, gainVec1);
                CL1_GROUP_GAIN(pGroupGain + i, 16, gainVec2);
                CL1_GROUP_GAIN(pGroupGain + i, 32, gainVec3);
                CL1_GROUP_GAIN(pGroupGain + i, 48, gainVec4);
                CL1_GROUP_GAIN(pGroupGain + i, 64, gainVec5);
                CL1_GROUP_GAIN(pGroupGain + i, 80, gainVec6);
                CL1_GROUP_GAIN(pGroupGain + i, 96, gainVec7);
                CL1_GROUP_GAIN(pGroupGain + i, 112, gainVec8);
            }
        }
    }

    if (!mGroupChannels)
    {
        for (unsigned int channel = 0; channel < static_cast<unsigned int>(numChannels); ++channel)
        {
            XMVECTOR *pSrc = reinterpret_cast<XMVECTOR *>(pSrcSampleBuffer->LockChannel(channel));
            XMVECTOR *pDst = reinterpret_cast<XMVECTOR *>(pDstSampleBuffer->LockChannel(channel));
            for (unsigned int i = 0; i < MIXER_FRAME_SIZE / 4; i += 4)
            {
                pDst[i] = XMVectorMultiply(pSrc[i], pDst[i]);
                pDst[i + 1] = XMVectorMultiply(pSrc[i + 1], pDst[i + 1]);
                pDst[i + 2] = XMVectorMultiply(pSrc[i + 2], pDst[i + 2]);
                pDst[i + 3] = XMVectorMultiply(pSrc[i + 3], pDst[i + 3]);
            }
        }
    }
    else
    {
        // Channel 0 holds the gains, so it is done last.
        for (int channel = numChannels - 1; channel >= 0; --channel)
        {
            XMVECTOR *pSrc = reinterpret_cast<XMVECTOR *>(pSrcSampleBuffer->LockChannel(channel));
            XMVECTOR *pDst = reinterpret_cast<XMVECTOR *>(pDstSampleBuffer->LockChannel(channel));
            XMVECTOR *pGain = (channel > 0) ? reinterpret_cast<XMVECTOR *>(pDstSampleBuffer->LockChannel(0)) : pDst;
            for (unsigned int i = 0; i < MIXER_FRAME_SIZE / 4; i += 4)
            {
                pDst[i] = XMVectorMultiply(pSrc[i], pGain[i]);
                pDst[i + 1] = XMVectorMultiply(pSrc[i + 1], pGain[i + 1]);
                pDst[i + 2] = XMVectorMultiply(pSrc[i + 2], pGain[i + 2]);
                pDst[i + 3] = XMVectorMultiply(pSrc[i + 3], pGain[i + 3]);
            }
        }
    }

    pMixer->SwapBuffers();
}

#undef CL1_SAMPLE
#undef CL1_CALC_BLOCK
#undef CL1_SET
#undef CL1_SET_BLOCK
#undef CL1_GAIN
#undef CL1_GROUP_GAIN

/**
  \brief Sets the thresholds, the target gain exponent and the attack and release times; the exponent steps are
  the exponent spread over those times.
  \param thresholdOn     Level at or above which the gain exponent attacks.
  \param thresholdOff    Level at or below which it releases.
  \param compExponent    Target gain exponent (negative).
  \param attackSamples   Samples the attack takes.
  \param releaseSamples  Samples the release takes.
  \param groupChannels   True: all channels get the smallest gain of any channel.
*/
// 0x83140760
void CompressorLimiter1::Configure(float thresholdOn, float thresholdOff, float compExponent, int attackSamples,
    int releaseSamples, bool groupChannels)
{
    mThresholdOn = thresholdOn;
    mThresholdOff = thresholdOff;
    mCompExponent = compExponent;
    mAttackSamples = attackSamples;
    mReleaseSamples = releaseSamples;
    mGroupChannels = groupChannels ? 1 : 0;
    mCompExponentStepOn = compExponent / attackSamples;
    mCompExponentStepOff = compExponent / releaseSamples;
}

/**
  \brief Clears the level follower and gain exponent of every channel.
*/
// 0x831407C8
void CompressorLimiter1::ClearBuffer()
{
    MemSet(mChannelHistory, 0, sizeof(mChannelHistory));
}

} // namespace core
} // namespace audio
} // namespace rw
