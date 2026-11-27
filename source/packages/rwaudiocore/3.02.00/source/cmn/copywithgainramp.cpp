// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::CopyWithGainRamp: copies float samples while ramping the gain over the first
/// GAIN_DECLICK_FRAME_SIZE samples, then at the reached gain (VMX only).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// EAAudioCore's copywithgainramp.cpp is a later version (checks for a zero increment, calls CopyWithGain for the
/// rest); this one always ramps and has the cache-line loops written out. Names of the locals are reconstructions.

#include <xtl.h>
#include "copywithgain.h"
#include "ibase.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Copies samples scaled by a gain that grows by gainIncrement per sample over the first GAIN_DECLICK_FRAME_SIZE
         samples and stays at the reached gain for the rest.
  \param pDst           The destination (128-byte aligned, must not overlap the source).
  \param pSrc           The source (128-byte aligned).
  \param gain           Gain of the first sample.
  \param gainIncrement  Gain change per sample during the ramp.
  \param numSamples     Number of samples (a multiple of 32, more than GAIN_DECLICK_FRAME_SIZE).
*/
// 0x83140C80
void CopyWithGainRamp(float *__restrict pDst, float *__restrict pSrc, float gain, float gainIncrement,
    unsigned int numSamples)
{
    // k in every element: scale the per-vector gain step to the gain of the k-th vector after the first of a line.
    static const XMVECTOR gainStepMultiplier1 = { 1.0f, 1.0f, 1.0f, 1.0f };
    static const XMVECTOR gainStepMultiplier2 = { 2.0f, 2.0f, 2.0f, 2.0f };
    static const XMVECTOR gainStepMultiplier3 = { 3.0f, 3.0f, 3.0f, 3.0f };
    static const XMVECTOR gainStepMultiplier4 = { 4.0f, 4.0f, 4.0f, 4.0f };
    static const XMVECTOR gainStepMultiplier5 = { 5.0f, 5.0f, 5.0f, 5.0f };
    static const XMVECTOR gainStepMultiplier6 = { 6.0f, 6.0f, 6.0f, 6.0f };
    static const XMVECTOR gainStepMultiplier7 = { 7.0f, 7.0f, 7.0f, 7.0f };
    static const XMVECTOR gainStepMultiplier8 = { 8.0f, 8.0f, 8.0f, 8.0f };

    float endGain = gain + gainIncrement * GAIN_DECLICK_FRAME_SIZE;


    // Each element steps four samples per vector.
    XMVECTOR gainIncrementX4;
    gainIncrementX4.x = gainIncrement * 4.0f;
    gainIncrementX4.y = gainIncrement * 4.0f;
    gainIncrementX4.z = gainIncrement * 4.0f;
    gainIncrementX4.w = gainIncrement * 4.0f;

    XMVECTOR gain0123;
    gain0123.x = gain;
    gain0123.y = gain + gainIncrement;
    gain0123.z = gain + gainIncrement * 2.0f;
    gain0123.w = gain + gainIncrement * 3.0f;

    __dcbt(0, pSrc);

    XMVECTOR *__restrict pSrcVec = reinterpret_cast<XMVECTOR *>(pSrc);
    XMVECTOR *__restrict pDstVec = reinterpret_cast<XMVECTOR *>(pDst);
    XMVECTOR *pEndVec = pSrcVec + (numSamples >> 2);
    XMVECTOR *pEndRampVec = pSrcVec + GAIN_DECLICK_FRAME_SIZE / 4;

    // The ramp: every vector of a cache line gets its own gains.
    do
    {
        XMVECTOR v0 = pSrcVec[0];
        XMVECTOR v1 = pSrcVec[1];
        XMVECTOR v2 = pSrcVec[2];
        XMVECTOR v3 = pSrcVec[3];
        XMVECTOR v4 = pSrcVec[4];
        XMVECTOR v5 = pSrcVec[5];
        XMVECTOR v6 = pSrcVec[6];
        XMVECTOR v7 = pSrcVec[7];
        pSrcVec += 8;

        // The ramp ends before the source does: the next line always exists.
        __dcbt(0, pSrcVec);

        XMVECTOR gain0 = gain0123;
        XMVECTOR gain1 = __vmaddfp(gainStepMultiplier1, gainIncrementX4, gain0123);
        XMVECTOR gain2 = __vmaddfp(gainStepMultiplier2, gainIncrementX4, gain0123);
        XMVECTOR gain3 = __vmaddfp(gainStepMultiplier3, gainIncrementX4, gain0123);
        XMVECTOR gain4 = __vmaddfp(gainStepMultiplier4, gainIncrementX4, gain0123);
        XMVECTOR gain5 = __vmaddfp(gainStepMultiplier5, gainIncrementX4, gain0123);
        XMVECTOR gain6 = __vmaddfp(gainStepMultiplier6, gainIncrementX4, gain0123);
        XMVECTOR gain7 = __vmaddfp(gainStepMultiplier7, gainIncrementX4, gain0123);
        gain0123 = __vmaddfp(gainStepMultiplier8, gainIncrementX4, gain0123);

        v0 = __vmulfp(gain0, v0);
        v1 = __vmulfp(gain1, v1);
        v2 = __vmulfp(gain2, v2);
        v3 = __vmulfp(gain3, v3);
        v4 = __vmulfp(gain4, v4);
        v5 = __vmulfp(gain5, v5);
        v6 = __vmulfp(gain6, v6);
        v7 = __vmulfp(gain7, v7);

        // The whole destination line is written: zero it rather than load it.
        __dcbz128(0, pDstVec);
        pDstVec[0] = v0;
        pDstVec[1] = v1;
        pDstVec[2] = v2;
        pDstVec[3] = v3;
        pDstVec[4] = v4;
        pDstVec[5] = v5;
        pDstVec[6] = v6;
        pDstVec[7] = v7;
        pDstVec += 8;
    } while (pSrcVec != pEndRampVec);

    // The rest at the reached gain.
    XMVECTOR gainVec;
    gainVec.x = endGain;
    gainVec.y = endGain;
    gainVec.z = endGain;
    gainVec.w = endGain;

    do
    {
        XMVECTOR v0 = pSrcVec[0];
        XMVECTOR v1 = pSrcVec[1];
        XMVECTOR v2 = pSrcVec[2];
        XMVECTOR v3 = pSrcVec[3];
        XMVECTOR v4 = pSrcVec[4];
        XMVECTOR v5 = pSrcVec[5];
        XMVECTOR v6 = pSrcVec[6];
        XMVECTOR v7 = pSrcVec[7];
        pSrcVec += 8;

        // Touch the next cache line ahead.
        if (pSrcVec != pEndVec)
        {
            __dcbt(0, pSrcVec);
        }

        v0 = __vmulfp(gainVec, v0);
        v1 = __vmulfp(gainVec, v1);
        v2 = __vmulfp(gainVec, v2);
        v3 = __vmulfp(gainVec, v3);
        v4 = __vmulfp(gainVec, v4);
        v5 = __vmulfp(gainVec, v5);
        v6 = __vmulfp(gainVec, v6);
        v7 = __vmulfp(gainVec, v7);

        __dcbz128(0, pDstVec);
        pDstVec[0] = v0;
        pDstVec[1] = v1;
        pDstVec[2] = v2;
        pDstVec[3] = v3;
        pDstVec[4] = v4;
        pDstVec[5] = v5;
        pDstVec[6] = v6;
        pDstVec[7] = v7;
        pDstVec += 8;
    } while (pSrcVec != pEndVec);
}

} // namespace core
} // namespace audio
} // namespace rw
