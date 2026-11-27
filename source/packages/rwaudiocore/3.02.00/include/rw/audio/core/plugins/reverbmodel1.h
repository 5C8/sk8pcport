// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::ReverbModel1, the algorithmic (comb and all-pass filter) reverb plug-in.

#ifndef RW_AUDIO_CORE_PLUGINS_REVERBMODEL1_H
#define RW_AUDIO_CORE_PLUGINS_REVERBMODEL1_H

#if defined _MSC_VER
    #pragma once
#endif

#include "packetplayer.h"
#include "rw/audio/core/plugin.h"
#include "rw/audio/core/private/allpassfilter.h"
#include "rw/audio/core/private/combfilter.h"

namespace rw {
namespace audio {
namespace core {

class Mixer;
class System;

/// Algorithmic reverb: six comb filters (delays from prime numbers up to 14000 picked by the space size, feedback
/// gains G1/G2 from the reverb time and brightness) into up to three all-pass filters. ConfigureModel allocates the
/// delay lines; a timer client reconfigures it off the mixer thread when the attributes or the sample rate change.
class ReverbModel1 : public PlugIn
{
public:
    enum Attribute
    {
        ATTRIBUTE_SETREVERBTIME = 0,
        ATTRIBUTE_SETSPACESIZE = 1,
        ATTRIBUTE_SETBRIGHTNESS = 2,
        ATTRIBUTE_MAX = 3,
    };

    static const unsigned int GUID = ((static_cast<int>('R') << 24) | (static_cast<int>('M') << 16) | (static_cast<int>('1') << 8) | static_cast<int>('0'));
private:
    static PlugInDescRunTime sPlugInDescRunTime;
    static ChannelMapPair sChannelMaps[];
    static PlugInDescToolSide sPlugInDescToolSide;
    static ParameterDescRunTime sParameterDescRunTime[];
    static ParameterDescToolSide sParameterDescToolSide[];
    static const unsigned short NUM_PRIMES_TO_14000 = 1652;
    static const unsigned char NUMBER_OF_COMBS = 6;
    static const unsigned char COMBBUFFEREXCESS = 2;
    static const unsigned char ALLPASSEXCESS = 2;
    static const float mPrimesTo14000[NUM_PRIMES_TO_14000];
    static const float G1_SAMPLERATES[3];
    static const float mG1Values[3][2][9];
    static const float SPEED_OF_SOUND;
    static const float ALLPASSGAIN_BASE;
    static const float ALLPASSDELAY_BASE;
    static const float ALLPASS_SPREAD_FACTOR;
    static const unsigned char MAX_NUMBER_OF_ALLPASSES = 3;
    PlugIn::Attribute_t mAttribute[3];
    AllPassFilter mAllPassFilters[3];
    DelayLine mAllPassDelayLines[3];
    TimerClient mTimerClient;
    float mLastSampleRate;
    float mLastReverbTime;
    float mLastSpaceSize;
    float mLastBrightness;
    float mCombDistances[6];
    int mCombDelays[6];
    int mMaxCombDelays[6];
    float mCombG1Values[6];
    float mCombG2Values[6];
    CombFilter mCombFilter[6];
    DelayLine mCombDelayLine[6];
    float mAllPassGains[3];
    int mAllPassDelays[3];
    float mPerAllPassScaleFactor;
    unsigned char mAllpassesInitialized;
    unsigned char mNumAllpasses;

public:
    static PlugInDescRunTime *GetPlugInDescRunTime();

    static const PlugInDescToolSide *GetPlugInDescToolSide();

private:
    static unsigned int GetSize(PlugInConfig *pPlugInConfig);

    static bool CreateInstance(PlugIn *pPlugIn, void *pConstructorParams);

public:
    static BufferStatus Process(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity);

private:
    virtual void ReleaseEvent();

    static void RwacTimerClient(void *pContext, float timeToNextCall);

    static int CalculateNumAllPasses(int outputChannels);

    int ConfigureModel(System *pSystem);

    int CalculateCombDistances(float *spaceSize, float *combDistances);

    int CalculateCombDelays(const float *combDistances, int *combDelays, float sampleRate);

    int CalculateG1Values(float *combG1Values, float sampleRate);

    int CalculateG2Values(float *combG2Values);

    void UpdateLatencyAndDecay();
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PLUGINS_REVERBMODEL1_H
