// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::CompressorLimiter1: level-dependent gain control (compressor and limiter) for the audio core mixer.

#ifndef RW_AUDIO_CORE_PRIVATE_COMPRESSORLIMITER1_H
#define RW_AUDIO_CORE_PRIVATE_COMPRESSORLIMITER1_H

#if defined _MSC_VER
    #pragma once
#endif

#include <math.h>
#include <ppcintrinsics.h>

namespace rw {
namespace audio {
namespace core {

class Mixer;

/// Compressor and limiter of the audio core mixer: follows the level of each channel (one pole low pass of the
/// absolute signal, pole mLpfPole = 0.997) and, while the level is at or above mThresholdOn, steps the channel's gain
/// exponent towards mCompExponent (mCompExponentStepOn per sample, reached in mAttackSamples); once the level is at
/// or below mThresholdOff it steps the exponent back to 0 (mCompExponentStepOff, mReleaseSamples). Process runs the first
/// numChannels channels of a Mixer through it (with mGroupChannels set all channels follow the level of channel 0);
/// Configure sets the thresholds, the exponent and the times; ClearBuffer (and the constructor) zero the histories.
class CompressorLimiter1
{
public:
    /// State of one channel: the low pass filter's last value and the current gain exponent.
    struct History
    {
        float lpfDelay1;
        float compExponentCurrent;
    };

private:
    static const float mLpfPole;
    CompressorLimiter1::History mChannelHistory[6];
    float mThresholdOn;
    float mThresholdOff;
    float mCompExponent;
    int mAttackSamples;
    int mReleaseSamples;
    float mCompExponentStepOn;
    float mCompExponentStepOff;
    unsigned char mGroupChannels;

public:
    CompressorLimiter1();

    void Process(Mixer *mixer, int numChannels);

    void ClearBuffer();

    void Configure(float thresholdOn, float thresholdOff, float compExponent, int attackSamples, int releaseSamples, bool groupChannels);

private:
    /**
      \brief One step of the gain exponent: at or above mThresholdOn it moves towards mCompExponent by
             mCompExponentStepOn (attack); at or below mThresholdOff it moves back towards 0 by mCompExponentStepOff,
             landing on 0 once within one step (release); in between it holds. The exponents are negative, and the
             branches are floating-point selects (no branches in the unrolled Process loops).
      \param currentExponent  The channel's exponent after the previous sample.
      \param level            The level follower's output for this sample.
      \return                 The exponent for this sample.
    */
    // 0x8313E258
    float CalcExponent(float currentExponent, float level)
    {
        double attackExponent = __fsel(currentExponent - mCompExponent, mCompExponentStepOn + currentExponent,
            currentExponent);
        double releaseExponent = __fsel(mCompExponentStepOff - currentExponent, currentExponent - mCompExponentStepOff,
            0.0);
        double holdExponent = __fsel(mThresholdOff - level, releaseExponent, currentExponent);
        return static_cast<float>(__fsel(level - mThresholdOn, attackExponent, holdExponent));
    }

    float CalcExponentUnVectorized(float currentExponent, float level);

    /**
      \brief One step of the level follower: one pole low pass of the absolute signal. The 1e-18 keeps the filter
             out of denormal values.
      \param sample    The input sample.
      \param lpfDelay  The filter's previous output.
      \return          The new output.
    */
    // 0x83128370
    float FilterAbsSignal(float sample, float lpfDelay)
    {
        return fabsf(sample) * (1.0f - mLpfPole) + lpfDelay * mLpfPole + 1.0e-18f;
    }

    void CalcGainsUnVectorized(float *, float *, float *, CompressorLimiter1::History *, int);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PRIVATE_COMPRESSORLIMITER1_H
