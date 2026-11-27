// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::LowPassIir2, the low pass plug-in built on second order IIR filters.

#ifndef RW_AUDIO_CORE_PLUGINS_LOWPASSIIR2_H
#define RW_AUDIO_CORE_PLUGINS_LOWPASSIIR2_H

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

/// Low pass plug-in: a second order IIR filter (Iir2) per output channel, up to six, sharing one set of coefficients.
/// ATTRIBUTE_SETFREQUENCY gives the cut-off in Hz (initially 1000000); Process recalculates the coefficients when it
/// changes and filters each channel.
class LowPassIir2 : public PlugIn
{
public:
    enum Attribute
    {
        ATTRIBUTE_SETFREQUENCY = 0,
        ATTRIBUTE_MAX = 1,
    };

    static const unsigned int GUID = ((static_cast<int>('L') << 24) | (static_cast<int>('I') << 16) | (static_cast<int>('2') << 8) | static_cast<int>('0'));
private:
    static PlugInDescRunTime sPlugInDescRunTime;
    static ChannelMapPair sChannelMaps[];
    static PlugInDescToolSide sPlugInDescToolSide;
    static ParameterDescRunTime sParameterDescRunTime[];
    static ParameterDescToolSide sParameterDescToolSide[];
    static const int LOWPASS_INIT_FREQUENCY = 1000000;
    static const unsigned char FILTER_ORDER = 2;
    PlugIn::Attribute_t mAttribute[1];
    Iir2 mIir2[6];
    Iir2::FilterCoefficients mCoefficients;
    float mLastNormalizedFrequency;

public:
    static PlugInDescRunTime *GetPlugInDescRunTime();

    static const PlugInDescToolSide *GetPlugInDescToolSide();

private:
    // 0x831285F8
    static unsigned int GetSize(PlugInConfig *)
    {
        return sizeof(LowPassIir2);
    }

    static bool CreateInstance(PlugIn *pPlugIn, void *pConstructorParams);

public:
    static BufferStatus Process(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity);

private:
    void CalculateFilterCoefficients(float w);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PLUGINS_LOWPASSIIR2_H
