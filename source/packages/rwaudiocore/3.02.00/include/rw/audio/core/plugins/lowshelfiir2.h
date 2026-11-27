// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::LowShelfIir2, the low shelf plug-in built on second order IIR filters.

#ifndef RW_AUDIO_CORE_PLUGINS_LOWSHELFIIR2_H
#define RW_AUDIO_CORE_PLUGINS_LOWSHELFIIR2_H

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

/// Low shelf plug-in: a second order IIR filter (Iir2) per output channel, up to six, sharing one set of coefficients.
/// ATTRIBUTE_SETFREQUENCY gives the shelf frequency in Hz (initially 0), ATTRIBUTE_SETGAIN the linear shelf gain
/// (initially 1); Process recalculates the coefficients when they change and filters while mFilterState is on.
class LowShelfIir2 : public PlugIn
{
public:
    enum Attribute
    {
        ATTRIBUTE_SETFREQUENCY = 0,
        ATTRIBUTE_SETGAIN = 1,
        ATTRIBUTE_MAX = 2,
    };

    enum FilterState
    {
        FILTERSTATE_OFF = 0,
        FILTERSTATE_ON = 1,
        NUM_STATES = 2,
    };

    static const unsigned int GUID = ((static_cast<int>('L') << 24) | (static_cast<int>('S') << 16) | (static_cast<int>('2') << 8) | static_cast<int>('0'));
private:
    static PlugInDescRunTime sPlugInDescRunTime;
    static ChannelMapPair sChannelMaps[];
    static PlugInDescToolSide sPlugInDescToolSide;
    static ParameterDescRunTime sParameterDescRunTime[];
    static ParameterDescToolSide sParameterDescToolSide[];
    static const unsigned char LOWSHELF_INIT_FREQUENCY = 0;
    static const unsigned char LOWSHELF_INIT_GAIN = 1;
    static const unsigned char FILTER_ORDER = 2;
    PlugIn::Attribute_t mAttribute[2];
    Iir2 mIir2[6];
    LowShelfIir2::FilterState mFilterState;
    Iir2::FilterCoefficients mCoefficients;
    float mLastNormalizedFrequency;
    float mLastGain;

public:
    static PlugInDescRunTime *GetPlugInDescRunTime();

    static const PlugInDescToolSide *GetPlugInDescToolSide();

private:
    // 0x83128600
    static unsigned int GetSize(PlugInConfig *)
    {
        return sizeof(LowShelfIir2);
    }

    static bool CreateInstance(PlugIn *pPlugIn, void *pConstructorParams);

public:
    static BufferStatus Process(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity);

private:
    void CalculateFilterCoefficients(float w, float gainLinear);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PLUGINS_LOWSHELFIIR2_H
