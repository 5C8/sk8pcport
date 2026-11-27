// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Limiter1: the limiter plug-in's processing and kernel configuration.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file name and Configure's place come from the Skate 2 PDB (rwaudiocore 4.04.00, limiter1process.cpp:83), the
/// code follows EAAudioCore's limiter1process.cpp (3.02 also reconfigures when the mixer's sample rate changes).

#include <math.h>
#include "rw/audio/core/plugins/limiter1.h"
#include "rw/audio/core/mixer.h"
#include "../extern/ftoi.h"

namespace rw {
namespace audio {
namespace core {

// .rdata 0x8228853C-0x82288547, after limiter1.cpp's literals.
const float Limiter1::ATTACKTIME = 0.050f;        // seconds
const float Limiter1::MAX_RELEASETIME = 10.0f;
const float Limiter1::LIMITER_RATIO = 10.0f;

/**
  \brief Limits the mixer's source buffer in place. A threshold at or above MAX_THRESHOLD turns the limiter off
  (the kernel's state is cleared once when it was on); otherwise the kernel is reconfigured when the threshold,
  release time, channel mode or the mixer's sample rate changed.
  \param pPlugIn  The limiter plug-in.
  \param pMixer   The mixer running the voice.
  \return         BUFFERSTATUS_AVAILABLE.
*/
// 0x831735D8
BufferStatus Limiter1::Process(PlugIn *pPlugIn, Mixer *pMixer, bool)
{
    Limiter1 *pThis = static_cast<Limiter1 *>(pPlugIn);

    if (pThis->mAttribute[ATTRIBUTE_SETTHRESHOLD].f32 >= MAX_THRESHOLD)
    {
        if (pThis->mState == STATE_ON)
        {
            // Just turned off.
            pThis->mCompressorLimiter1.ClearBuffer();
            pThis->mState = STATE_OFF;
        }

        pThis->mLastThreshold = pThis->mAttribute[ATTRIBUTE_SETTHRESHOLD].f32;
        return BUFFERSTATUS_AVAILABLE;
    }

    if (pThis->mState == STATE_OFF)
        pThis->mState = STATE_ON;

    float sampleRate = pMixer->GetOutputSampleRate();
    if (pThis->mAttribute[ATTRIBUTE_SETTHRESHOLD].f32 != pThis->mLastThreshold
        || pThis->mAttribute[ATTRIBUTE_SETRELEASETIME].f32 != pThis->mLastReleaseTime
        || pThis->mAttribute[ATTRIBUTE_SETCHANNELMODE].f32 != pThis->mLastChannelMode
        || sampleRate != pThis->mLastSampleRate)
    {
        pThis->Configure(sampleRate);
        pThis->mLastThreshold = pThis->mAttribute[ATTRIBUTE_SETTHRESHOLD].f32;
        pThis->mLastReleaseTime = pThis->mAttribute[ATTRIBUTE_SETRELEASETIME].f32;
        pThis->mLastChannelMode = pThis->mAttribute[ATTRIBUTE_SETCHANNELMODE].f32;
        pThis->mLastSampleRate = sampleRate;
    }

    pThis->mCompressorLimiter1.Process(pMixer, pThis->GetOutputChannels());
    return BUFFERSTATUS_AVAILABLE;
}

/**
  \brief Configures the limiter kernel from the attributes: clamps the release time (the attribute itself), converts
  the threshold to a linear level (the off threshold 5% lower, for hysteresis), the fixed ratio to a gain exponent
  and the times to samples.
  \param sampleRate  The mixer's output sample rate.
*/
// 0x8315D430
void Limiter1::Configure(float sampleRate)
{
    if (mAttribute[ATTRIBUTE_SETRELEASETIME].f32 < 0.0f)
        mAttribute[ATTRIBUTE_SETRELEASETIME].f32 = 0.0f;
    else if (mAttribute[ATTRIBUTE_SETRELEASETIME].f32 > MAX_RELEASETIME)
        mAttribute[ATTRIBUTE_SETRELEASETIME].f32 = MAX_RELEASETIME;

    // dB = 20 * log10(linear), so linear = 10 ^ (dB / 20).
    float thresholdOn = pow(10.0f, mAttribute[ATTRIBUTE_SETTHRESHOLD].f32 * 0.05f);
    float thresholdOff = thresholdOn * 0.95f;

    // The output follows the input to the power 1 / ratio: 10:1 gives a gain exponent of 1/10 - 1 = -0.9.
    float compExponent = (1 / LIMITER_RATIO) - 1;

    int attackSamples = FToI::Round(sampleRate * ATTACKTIME);
    int releaseSamples = FToI::Round(sampleRate * mAttribute[ATTRIBUTE_SETRELEASETIME].f32);
    if (releaseSamples == 0)
        releaseSamples = 1;    // minimum samples to transition over

    bool groupChannels = mAttribute[ATTRIBUTE_SETCHANNELMODE].f32 == CHANNELMODE_GROUPED;

    mCompressorLimiter1.Configure(thresholdOn, thresholdOff, compExponent, attackSamples, releaseSamples,
        groupChannels);
}

} // namespace core
} // namespace audio
} // namespace rw
