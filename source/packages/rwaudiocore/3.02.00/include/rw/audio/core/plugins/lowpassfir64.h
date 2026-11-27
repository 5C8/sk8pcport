// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::LowPassFir64, the low pass plug-in built on a 64th order FIR filter.

#ifndef RW_AUDIO_CORE_PLUGINS_LOWPASSFIR64_H
#define RW_AUDIO_CORE_PLUGINS_LOWPASSFIR64_H

#if defined _MSC_VER
    #pragma once
#endif

#include "packetplayer.h"
#include "rw/audio/core/plugin.h"

namespace rw {
namespace audio {
namespace core {

class Mixer;

/// Low pass plug-in: a 64th order FIR filter (Fir64; the response is symmetric, so 33 coefficients) on every output
/// channel. ATTRIBUTE_SETFREQUENCY gives the cut-off in Hz (initially 1000000). Process recalculates the coefficients
/// when it changes and runs the Fir64, which lives behind the plug-in at mFir64Offset with 256 bytes of history per
/// channel (GetSize).
class LowPassFir64 : public PlugIn
{
public:
    enum Attribute
    {
        ATTRIBUTE_SETFREQUENCY = 0,
        ATTRIBUTE_MAX = 1,
    };

    static const unsigned int GUID = ((static_cast<int>('L') << 24) | (static_cast<int>('F') << 16) | (static_cast<int>('6') << 8) | static_cast<int>('0'));
private:
    static PlugInDescRunTime sPlugInDescRunTime;
    static ChannelMapPair sChannelMaps[];
    static PlugInDescToolSide sPlugInDescToolSide;
    static ParameterDescRunTime sParameterDescRunTime[];
    static ParameterDescToolSide sParameterDescToolSide[];
    static const int LOWPASS_INIT_FREQUENCY = 1000000;
    static const unsigned char FILTER_ORDER = 64;
    static const unsigned char FILTER_SIZE = FILTER_ORDER + 1;
    PlugIn::Attribute_t mAttribute[1];
    float mCoefficients[33];
    float mLastNormalizedFrequency;
    unsigned short mFir64Offset;

public:
    static PlugInDescRunTime *GetPlugInDescRunTime();

    static const PlugInDescToolSide *GetPlugInDescToolSide();

private:
    static unsigned int GetSize(PlugInConfig *pPlugInConfig);

    static bool CreateInstance(PlugIn *pPlugIn, void *pConstructorParams);

public:
    static BufferStatus Process(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity);

private:
    void CalculateFilterCoefficients(float w);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PLUGINS_LOWPASSFIR64_H
