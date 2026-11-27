// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Compressor1: the compressor plug-in's processing and kernel configuration.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file name and the places of Configure and Process come from the Skate 2 PDB (rwaudiocore 4.04.00,
/// compressor1process.cpp), the time limits from the EAAudioCore reference (they follow the plug-in name in .rdata,
/// 0x8227FB34). Names of locals are reconstructions.

#include <math.h>
#include "rw/audio/core/plugins/compressor1.h"
#include "rw/audio/core/mixer.h"

namespace rw {
namespace audio {
namespace core {

const float Compressor1::MAX_ATTACKTIME = 10.0f;
const float Compressor1::MAX_RELEASETIME = 30.0f;

/**
  \brief Rounds to the nearest integer, halves away from zero (ftoi.h Round in the reference, without the platform
  assembly).
  \param value  The value.
  \return       The rounded value.
*/
static inline int RoundToInt(float value)
{
    int result;
    if (value >= 0.0f)
        result = static_cast<int>(value + 0.5f);
    else
        result = static_cast<int>(value - 0.5f);
    return result;
}

/**
  \brief Configures the compressor kernel from the attributes: clamps the attack and release times to their limits
  and the threshold to MIN_THRESHOLD (the attributes themselves are clamped), converts the threshold to a linear
  level (the off threshold 5% lower, for hysteresis) and the ratio to a gain exponent, and the times to samples.
  \param sampleRate  Output sample rate of the mixer.
*/
// 0x8315C388
void Compressor1::Configure(float sampleRate)
{
    if (mAttribute[ATTRIBUTE_SETATTACKTIME].f32 < 0.0f)
        mAttribute[ATTRIBUTE_SETATTACKTIME].f32 = 0.0f;
    else if (mAttribute[ATTRIBUTE_SETATTACKTIME].f32 > MAX_ATTACKTIME)
        mAttribute[ATTRIBUTE_SETATTACKTIME].f32 = MAX_ATTACKTIME;

    if (mAttribute[ATTRIBUTE_SETRELEASETIME].f32 < 0.0f)
        mAttribute[ATTRIBUTE_SETRELEASETIME].f32 = 0.0f;
    else if (mAttribute[ATTRIBUTE_SETRELEASETIME].f32 > MAX_RELEASETIME)
        mAttribute[ATTRIBUTE_SETRELEASETIME].f32 = MAX_RELEASETIME;

    // The linear level of the threshold must not be 0.
    if (mAttribute[ATTRIBUTE_SETTHRESHOLD].f32 < MIN_THRESHOLD)
        mAttribute[ATTRIBUTE_SETTHRESHOLD].f32 = MIN_THRESHOLD;

    // dB = 20 * log10(linear), so linear = 10 ^ (dB / 20).
    float thresholdOn = pow(10.0f, mAttribute[ATTRIBUTE_SETTHRESHOLD].f32 * 0.05f);
    // The compressor turns off again 5% below the on threshold (hysteresis).
    float thresholdOff = thresholdOn * 0.95f;

    // The output follows the input to the power 1 / ratio: a gain exponent of 1 / ratio - 1 (e.g. -0.9 for 10:1).
    // The compressor is off for ratios up to 1, so the exponent is negative here.
    float compExponent = 1.0f / mAttribute[ATTRIBUTE_SETRATIO].f32 - 1.0f;

    // At least one sample to move over.
    int attackSamples = RoundToInt(sampleRate * mAttribute[ATTRIBUTE_SETATTACKTIME].f32);
    if (attackSamples == 0)
        attackSamples = 1;

    int releaseSamples = RoundToInt(mAttribute[ATTRIBUTE_SETRELEASETIME].f32 * sampleRate);
    if (releaseSamples == 0)
        releaseSamples = 1;

    bool groupChannels = mAttribute[ATTRIBUTE_SETCHANNELMODE].f32 == CHANNELMODE_GROUPED;

    mCompressorLimiter1.Configure(thresholdOn, thresholdOff, compExponent, attackSamples, releaseSamples, groupChannels);
}

/**
  \brief Compresses the mixer's source buffer in place. A threshold at or above MAX_THRESHOLD or a ratio up to 1
  turns the compressor off (its kernel is cleared when it was on); otherwise the kernel is reconfigured when an
  attribute or the sample rate changed.
  \param pPlugIn  The compressor plug-in.
  \param pMixer   The mixer running the voice.
  \return         BUFFERSTATUS_AVAILABLE.
*/
// 0x83172B50
BufferStatus Compressor1::Process(PlugIn *pPlugIn, Mixer *pMixer, bool)
{
    Compressor1 *pThis = static_cast<Compressor1 *>(pPlugIn);

    if (pThis->mAttribute[ATTRIBUTE_SETTHRESHOLD].f32 >= MAX_THRESHOLD || pThis->mAttribute[ATTRIBUTE_SETRATIO].f32 <= 1.0f)
    {
        if (pThis->mState == STATE_ON)
        {
            // Just turned off.
            pThis->mCompressorLimiter1.ClearBuffer();
            pThis->mState = STATE_OFF;
        }

        pThis->mLastThreshold = pThis->mAttribute[ATTRIBUTE_SETTHRESHOLD].f32;
        pThis->mLastRatio = pThis->mAttribute[ATTRIBUTE_SETRATIO].f32;
        return BUFFERSTATUS_AVAILABLE;
    }

    if (pThis->mState == STATE_OFF)
        pThis->mState = STATE_ON;

    float sampleRate = pMixer->GetOutputSampleRate();
    if (pThis->mAttribute[ATTRIBUTE_SETTHRESHOLD].f32 != pThis->mLastThreshold
        || pThis->mAttribute[ATTRIBUTE_SETRATIO].f32 != pThis->mLastRatio
        || pThis->mAttribute[ATTRIBUTE_SETATTACKTIME].f32 != pThis->mLastAttackTime
        || pThis->mAttribute[ATTRIBUTE_SETRELEASETIME].f32 != pThis->mLastReleaseTime
        || pThis->mAttribute[ATTRIBUTE_SETCHANNELMODE].f32 != pThis->mLastChannelMode
        || sampleRate != pThis->mLastSampleRate)
    {
        pThis->Configure(sampleRate);
        pThis->mLastThreshold = pThis->mAttribute[ATTRIBUTE_SETTHRESHOLD].f32;
        pThis->mLastRatio = pThis->mAttribute[ATTRIBUTE_SETRATIO].f32;
        pThis->mLastAttackTime = pThis->mAttribute[ATTRIBUTE_SETATTACKTIME].f32;
        pThis->mLastReleaseTime = pThis->mAttribute[ATTRIBUTE_SETRELEASETIME].f32;
        pThis->mLastChannelMode = pThis->mAttribute[ATTRIBUTE_SETCHANNELMODE].f32;
        pThis->mLastSampleRate = sampleRate;
    }

    pThis->mCompressorLimiter1.Process(pMixer, pThis->GetOutputChannels());
    return BUFFERSTATUS_AVAILABLE;
}

} // namespace core
} // namespace audio
} // namespace rw
