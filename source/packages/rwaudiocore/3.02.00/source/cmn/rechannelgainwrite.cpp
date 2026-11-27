// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::ReChannelGainWrite: folds a submix to another channel count with a gain, overwriting the
/// destination, with one hand-written function per supported pair of channel counts.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// Skate 2 and Skate It put ReChannelGainWrite in rechannelgainwrite.cpp (rwaudiocore 4.04.00; EAAudioCore's later
/// version goes through FoldDownMapper::Fold instead). The map flags the sixteen ReChannelGainWriteNxM functions
/// inline (f i); the binary emits them just before ReChannelGainWrite, their only caller, so they are defined here
/// (UNPROVEN: rechannelgainwrite.h is also possible). Channel order: mono C; stereo L R; quad L R BL BR;
/// 5.1 L C R BL BR LFE.

#include "rechannelgainwrite.h"
#include "copywithgain.h"
#include "mixwithgain.h"
#include "ibase.h"

namespace rw {
namespace audio {
namespace core {

// Equal-power gain of a channel that is split in two (FoldDownMapper FOLDDOWNGAIN_EQUALPOWER).
#define RECHANNEL_EQUALPOWER_GAIN 0.707f

/// Mono to mono.
// 0x83146BE0
inline void ReChannelGainWrite1x1(float *pDstPointers[], float *pSrcPointers[], float gain, unsigned int numSamples)
{
    CopyWithGain(pDstPointers[0], pSrcPointers[0], gain, numSamples);
}

/// Mono to stereo: the channel goes to both sides at equal power.
// 0x83146BF0
inline void ReChannelGainWrite1x2(float *pDstPointers[], float *pSrcPointers[], float gain, unsigned int numSamples)
{
    const float equalPowerGain = gain * RECHANNEL_EQUALPOWER_GAIN;

    CopyWithGain(pDstPointers[0], pSrcPointers[0], equalPowerGain, numSamples);
    CopyWithGain(pDstPointers[1], pSrcPointers[0], equalPowerGain, numSamples);
}

/// Mono to quad: front left and right at equal power, the back channels silent.
// 0x83146C38
inline void ReChannelGainWrite1x4(float *pDstPointers[], float *pSrcPointers[], float gain, unsigned int numSamples)
{
    const float equalPowerGain = gain * RECHANNEL_EQUALPOWER_GAIN;

    CopyWithGain(pDstPointers[0], pSrcPointers[0], equalPowerGain, numSamples);
    CopyWithGain(pDstPointers[1], pSrcPointers[0], equalPowerGain, numSamples);
    MemSet(pDstPointers[2], 0, numSamples * sizeof(float));
    MemSet(pDstPointers[3], 0, numSamples * sizeof(float));
}

/// Mono to 5.1: the channel goes to the center, every other channel is silent.
// 0x83146CA8
inline void ReChannelGainWrite1x6(float *pDstPointers[], float *pSrcPointers[], float gain, unsigned int numSamples)
{
    CopyWithGain(pDstPointers[1], pSrcPointers[0], gain, numSamples);
    MemSet(pDstPointers[0], 0, numSamples * sizeof(float));
    MemSet(pDstPointers[2], 0, numSamples * sizeof(float));
    MemSet(pDstPointers[3], 0, numSamples * sizeof(float));
    MemSet(pDstPointers[4], 0, numSamples * sizeof(float));
    MemSet(pDstPointers[5], 0, numSamples * sizeof(float));
}

/// Stereo to mono: both sides summed.
// 0x83146D40
inline void ReChannelGainWrite2x1(float *pDstPointers[], float *pSrcPointers[], float gain, unsigned int numSamples)
{
    CopyWithGain(pDstPointers[0], pSrcPointers[0], gain, numSamples);
    MixWithGain(pDstPointers[0], pSrcPointers[1], gain, numSamples);
}

/// Stereo to stereo.
// 0x83146D80
inline void ReChannelGainWrite2x2(float *pDstPointers[], float *pSrcPointers[], float gain, unsigned int numSamples)
{
    CopyWithGain(pDstPointers[0], pSrcPointers[0], gain, numSamples);
    CopyWithGain(pDstPointers[1], pSrcPointers[1], gain, numSamples);
}

/// Stereo to quad: the front channels, the back channels silent.
// 0x83146DC0
inline void ReChannelGainWrite2x4(float *pDstPointers[], float *pSrcPointers[], float gain, unsigned int numSamples)
{
    CopyWithGain(pDstPointers[0], pSrcPointers[0], gain, numSamples);
    CopyWithGain(pDstPointers[1], pSrcPointers[1], gain, numSamples);
    MemSet(pDstPointers[2], 0, numSamples * sizeof(float));
    MemSet(pDstPointers[3], 0, numSamples * sizeof(float));
}

/// Stereo to 5.1: front left and right, every other channel silent.
// 0x83146E20
inline void ReChannelGainWrite2x6(float *pDstPointers[], float *pSrcPointers[], float gain, unsigned int numSamples)
{
    CopyWithGain(pDstPointers[0], pSrcPointers[0], gain, numSamples);
    CopyWithGain(pDstPointers[2], pSrcPointers[1], gain, numSamples);
    MemSet(pDstPointers[1], 0, numSamples * sizeof(float));
    MemSet(pDstPointers[3], 0, numSamples * sizeof(float));
    MemSet(pDstPointers[4], 0, numSamples * sizeof(float));
    MemSet(pDstPointers[5], 0, numSamples * sizeof(float));
}

/// Quad to mono: all four channels summed.
// 0x83146EA0
inline void ReChannelGainWrite4x1(float *pDstPointers[], float *pSrcPointers[], float gain, unsigned int numSamples)
{
    float *pDst = pDstPointers[0];

    CopyWithGain(pDst, pSrcPointers[0], gain, numSamples);
    MixWithGain(pDst, pSrcPointers[1], gain, numSamples);
    MixWithGain(pDst, pSrcPointers[2], gain, numSamples);
    MixWithGain(pDst, pSrcPointers[3], gain, numSamples);
}

/// Quad to stereo: each side gets its front and back channel.
// 0x83146F00
inline void ReChannelGainWrite4x2(float *pDstPointers[], float *pSrcPointers[], float gain, unsigned int numSamples)
{
    float *pLeft = pDstPointers[0];
    CopyWithGain(pLeft, pSrcPointers[0], gain, numSamples);
    MixWithGain(pLeft, pSrcPointers[2], gain, numSamples);

    float *pRight = pDstPointers[1];
    CopyWithGain(pRight, pSrcPointers[1], gain, numSamples);
    MixWithGain(pRight, pSrcPointers[3], gain, numSamples);
}

/// Quad to quad.
// 0x83146F68
inline void ReChannelGainWrite4x4(float *pDstPointers[], float *pSrcPointers[], float gain, unsigned int numSamples)
{
    CopyWithGain(pDstPointers[0], pSrcPointers[0], gain, numSamples);
    CopyWithGain(pDstPointers[1], pSrcPointers[1], gain, numSamples);
    CopyWithGain(pDstPointers[2], pSrcPointers[2], gain, numSamples);
    CopyWithGain(pDstPointers[3], pSrcPointers[3], gain, numSamples);
}

/// Quad to 5.1: front and back pairs, the center and LFE silent.
// 0x83146FC8
inline void ReChannelGainWrite4x6(float *pDstPointers[], float *pSrcPointers[], float gain, unsigned int numSamples)
{
    CopyWithGain(pDstPointers[0], pSrcPointers[0], gain, numSamples);
    CopyWithGain(pDstPointers[2], pSrcPointers[1], gain, numSamples);
    CopyWithGain(pDstPointers[3], pSrcPointers[2], gain, numSamples);
    CopyWithGain(pDstPointers[4], pSrcPointers[3], gain, numSamples);
    MemSet(pDstPointers[1], 0, numSamples * sizeof(float));
    MemSet(pDstPointers[5], 0, numSamples * sizeof(float));
}

/// 5.1 to mono: every channel but the LFE summed.
// 0x83147048
inline void ReChannelGainWrite6x1(float *pDstPointers[], float *pSrcPointers[], float gain, unsigned int numSamples)
{
    float *pDst = pDstPointers[0];

    CopyWithGain(pDst, pSrcPointers[1], gain, numSamples);
    MixWithGain(pDst, pSrcPointers[2], gain, numSamples);
    MixWithGain(pDst, pSrcPointers[4], gain, numSamples);
    MixWithGain(pDst, pSrcPointers[3], gain, numSamples);
    MixWithGain(pDst, pSrcPointers[0], gain, numSamples);
}

/// 5.1 to stereo: each side gets the center at equal power and its front and back channels; the LFE is dropped.
// 0x831470B8
inline void ReChannelGainWrite6x2(float *pDstPointers[], float *pSrcPointers[], float gain, unsigned int numSamples)
{
    const float equalPowerGain = gain * RECHANNEL_EQUALPOWER_GAIN;

    float *pLeft = pDstPointers[0];
    CopyWithGain(pLeft, pSrcPointers[1], equalPowerGain, numSamples);
    MixWithGain(pLeft, pSrcPointers[0], gain, numSamples);
    MixWithGain(pLeft, pSrcPointers[3], gain, numSamples);

    float *pRight = pDstPointers[1];
    CopyWithGain(pRight, pSrcPointers[1], equalPowerGain, numSamples);
    MixWithGain(pRight, pSrcPointers[2], gain, numSamples);
    MixWithGain(pRight, pSrcPointers[4], gain, numSamples);
}

/// 5.1 to quad: the front sides get the center at equal power, the back channels pass; the LFE is dropped.
// 0x83147160
inline void ReChannelGainWrite6x4(float *pDstPointers[], float *pSrcPointers[], float gain, unsigned int numSamples)
{
    const float equalPowerGain = gain * RECHANNEL_EQUALPOWER_GAIN;

    CopyWithGain(pDstPointers[0], pSrcPointers[1], equalPowerGain, numSamples);
    MixWithGain(pDstPointers[0], pSrcPointers[0], gain, numSamples);
    CopyWithGain(pDstPointers[1], pSrcPointers[1], equalPowerGain, numSamples);
    MixWithGain(pDstPointers[1], pSrcPointers[2], gain, numSamples);
    CopyWithGain(pDstPointers[2], pSrcPointers[3], gain, numSamples);
    CopyWithGain(pDstPointers[3], pSrcPointers[4], gain, numSamples);
}

/// 5.1 to 5.1 (the center first, as the binary does).
// 0x83147200
inline void ReChannelGainWrite6x6(float *pDstPointers[], float *pSrcPointers[], float gain, unsigned int numSamples)
{
    CopyWithGain(pDstPointers[1], pSrcPointers[1], gain, numSamples);
    CopyWithGain(pDstPointers[0], pSrcPointers[0], gain, numSamples);
    CopyWithGain(pDstPointers[2], pSrcPointers[2], gain, numSamples);
    CopyWithGain(pDstPointers[3], pSrcPointers[3], gain, numSamples);
    CopyWithGain(pDstPointers[4], pSrcPointers[4], gain, numSamples);
    CopyWithGain(pDstPointers[5], pSrcPointers[5], gain, numSamples);
}

/**
  \brief Folds the source channels down (or up) to the destination channel count with a gain, overwriting the
         destination. Mono, stereo, quad and 5.1 on both sides have their own functions; any other pair passes the
         common channels through and silences the extra destination channels (or drops the extra source ones).
  \param pDstPointers  Destination channel buffers (overwritten).
  \param pSrcPointers  Source channel buffers.
  \param gain          Gain applied to every channel.
  \param dstChannels   Destination channel count.
  \param srcChannels   Source channel count.
  \param numSamples    Samples per channel.
*/
// 0x83147280
void ReChannelGainWrite(float *pDstPointers[], float *pSrcPointers[], float gain, unsigned int dstChannels,
    unsigned int srcChannels, unsigned int numSamples)
{
    // Supported channel counts each have their own function (an if chain in the binary, no jump table).
    if (srcChannels == 1)
    {
        if (dstChannels == 1)
        {
            ReChannelGainWrite1x1(pDstPointers, pSrcPointers, gain, numSamples);
            return;
        }
        if (dstChannels == 2)
        {
            ReChannelGainWrite1x2(pDstPointers, pSrcPointers, gain, numSamples);
            return;
        }
        if (dstChannels == 4)
        {
            ReChannelGainWrite1x4(pDstPointers, pSrcPointers, gain, numSamples);
            return;
        }
        if (dstChannels == 6)
        {
            ReChannelGainWrite1x6(pDstPointers, pSrcPointers, gain, numSamples);
            return;
        }
    }
    else if (srcChannels == 2)
    {
        if (dstChannels == 1)
        {
            ReChannelGainWrite2x1(pDstPointers, pSrcPointers, gain, numSamples);
            return;
        }
        if (dstChannels == 2)
        {
            ReChannelGainWrite2x2(pDstPointers, pSrcPointers, gain, numSamples);
            return;
        }
        if (dstChannels == 4)
        {
            ReChannelGainWrite2x4(pDstPointers, pSrcPointers, gain, numSamples);
            return;
        }
        if (dstChannels == 6)
        {
            ReChannelGainWrite2x6(pDstPointers, pSrcPointers, gain, numSamples);
            return;
        }
    }
    else if (srcChannels == 4)
    {
        if (dstChannels == 1)
        {
            ReChannelGainWrite4x1(pDstPointers, pSrcPointers, gain, numSamples);
            return;
        }
        if (dstChannels == 2)
        {
            ReChannelGainWrite4x2(pDstPointers, pSrcPointers, gain, numSamples);
            return;
        }
        if (dstChannels == 4)
        {
            ReChannelGainWrite4x4(pDstPointers, pSrcPointers, gain, numSamples);
            return;
        }
        if (dstChannels == 6)
        {
            ReChannelGainWrite4x6(pDstPointers, pSrcPointers, gain, numSamples);
            return;
        }
    }
    else if (srcChannels == 6)
    {
        if (dstChannels == 1)
        {
            ReChannelGainWrite6x1(pDstPointers, pSrcPointers, gain, numSamples);
            return;
        }
        if (dstChannels == 2)
        {
            ReChannelGainWrite6x2(pDstPointers, pSrcPointers, gain, numSamples);
            return;
        }
        if (dstChannels == 4)
        {
            ReChannelGainWrite6x4(pDstPointers, pSrcPointers, gain, numSamples);
            return;
        }
        if (dstChannels == 6)
        {
            ReChannelGainWrite6x6(pDstPointers, pSrcPointers, gain, numSamples);
            return;
        }
    }

    // Handle all other configurations in a non-specific way. If there are less source channels than
    // destination, pass through and make the destination channels with no corresponding source channels silent.
    // If it's the other way around, copy the source channels up to the number of destination channels,
    // dropping the extra channels.
    if (srcChannels < dstChannels)
    {
        unsigned int i;

        for (i = 0; i < srcChannels; ++i)
        {
            CopyWithGain(pDstPointers[i], pSrcPointers[i], gain, numSamples);
        }

        while (i < dstChannels)
        {
            MemSet(pDstPointers[i], 0, numSamples * sizeof(float));
            i++;
        }
    }
    else
    {
        for (unsigned int i = 0; i < dstChannels; ++i)
        {
            CopyWithGain(pDstPointers[i], pSrcPointers[i], gain, numSamples);
        }
    }
}

} // namespace core
} // namespace audio
} // namespace rw
