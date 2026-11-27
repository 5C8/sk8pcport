// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::PeakingIir2, the peaking equalizer plug-in built on second order IIR filters.

#ifndef RW_AUDIO_CORE_PLUGINS_PEAKINGIIR2_H
#define RW_AUDIO_CORE_PLUGINS_PEAKINGIIR2_H

#if defined _MSC_VER
    #pragma once
#endif

#include "packetplayer.h"
#include "rw/audio/core/plugin.h"
#include "rw/audio/core/private/iir2.h"

namespace rw {
namespace audio {
namespace core {

class Mixer;

/// Peaking equalizer plug-in: a second order IIR filter (Iir2) per output channel, up to six, sharing one set of
/// coefficients. ATTRIBUTE_SETFREQUENCY (Hz, initially 96000), ATTRIBUTE_SETGAIN (linear, initially 1) and ATTRIBUTE_SETQ
/// (initially 3); Process recalculates the coefficients when they change and filters while mFilterState is on.
class PeakingIir2 : public PlugIn
{
public:
    enum Attribute
    {
        ATTRIBUTE_SETFREQUENCY = 0,
        ATTRIBUTE_SETGAIN = 1,
        ATTRIBUTE_SETQ = 2,
        ATTRIBUTE_MAX = 3,
    };

    enum FilterState
    {
        FILTERSTATE_OFF = 0,
        FILTERSTATE_ON = 1,
        NUM_STATES = 2,
    };

    static const unsigned int GUID = ((static_cast<int>('P') << 24) | (static_cast<int>('I') << 16) | (static_cast<int>('2') << 8) | static_cast<int>('0'));
private:
    static PlugInDescRunTime sPlugInDescRunTime;
    static ChannelMapPair sChannelMaps[];
    static PlugInDescToolSide sPlugInDescToolSide;
    static ParameterDescRunTime sParameterDescRunTime[];
    static ParameterDescToolSide sParameterDescToolSide[];
    static const int PEAKING_INIT_FREQUENCY = 96000;
    static const unsigned char PEAKING_INIT_GAIN = 1;
    static const unsigned char PEAKING_INIT_Q = 3;
    static const unsigned char FILTER_ORDER = 2;
    PlugIn::Attribute_t mAttribute[3];
    Iir2 mIir2[6];
    PeakingIir2::FilterState mFilterState;
    Iir2::FilterCoefficients mCoefficients;
    float mLastNormalizedFrequency;
    float mLastGain;
    float mLastQ;

public:
    static PlugInDescRunTime *GetPlugInDescRunTime();

    static const PlugInDescToolSide *GetPlugInDescToolSide();

private:
    // 0x83128790
    static unsigned int GetSize(PlugInConfig *)
    {
        return sizeof(PeakingIir2);
    }

    static bool CreateInstance(PlugIn *pPlugIn, void *pConstructorParams);

public:
    static BufferStatus Process(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity);

private:
    void CalculateFilterCoefficients(float w, float gainLinear, float Q);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PLUGINS_PEAKINGIIR2_H
