// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::BandPassFir64, the band pass plug-in built on a 64th order FIR filter.

#ifndef RW_AUDIO_CORE_PLUGINS_BANDPASSFIR64_H
#define RW_AUDIO_CORE_PLUGINS_BANDPASSFIR64_H

#if defined _MSC_VER
    #pragma once
#endif

#include "packetplayer.h"
#include "rw/audio/core/plugin.h"

namespace rw {
namespace audio {
namespace core {

class Mixer;

/// Band pass plug-in: a 64th order FIR filter (Fir64; the response is symmetric, so 33 coefficients) on every output
/// channel. ATTRIBUTE_SETFREQUENCY and ATTRIBUTE_SETBANDWIDTH give the pass band in Hz (initially 1000000). Process
/// turns them into angular frequencies per sample, recalculates the coefficients when they change and runs the Fir64,
/// which lives behind the plug-in at mFir64Offset with 256 bytes of history per channel (GetSize); a band reaching
/// past 0 or the Nyquist frequency skips the filter and clears its history.
class BandPassFir64 : public PlugIn
{
public:
    enum Attribute
    {
        ATTRIBUTE_SETFREQUENCY = 0,
        ATTRIBUTE_SETBANDWIDTH = 1,
        ATTRIBUTE_MAX = 2,
    };

    static const unsigned int GUID = ((static_cast<int>('B') << 24) | (static_cast<int>('F') << 16) | (static_cast<int>('6') << 8) | static_cast<int>('0'));
private:
    static PlugInDescRunTime sPlugInDescRunTime;
    static ChannelMapPair sChannelMaps[];
    static PlugInDescToolSide sPlugInDescToolSide;
    static ParameterDescRunTime sParameterDescRunTime[];
    static ParameterDescToolSide sParameterDescToolSide[];
    static const int BANDPASS_INIT_FREQUENCY = 1000000;
    static const int BANDPASS_INIT_BANDWIDTH = 1000000;
    static const unsigned char FILTER_ORDER = 64;
    static const unsigned char FILTER_SIZE = FILTER_ORDER + 1;
    PlugIn::Attribute_t mAttribute[2];
    float mCoefficients[33];
    float mLastNormalizedFrequency;
    float mLastNormalizedBandwidth;
    unsigned short mFir64Offset;

public:
    static PlugInDescRunTime *GetPlugInDescRunTime();

    static const PlugInDescToolSide *GetPlugInDescToolSide();

private:
    // Out of line (0x83172778): the size depends on the channel count.
    static unsigned int GetSize(PlugInConfig *pPlugInConfig);

    static bool CreateInstance(PlugIn *pPlugIn, void *pConstructorParams);

public:
    static BufferStatus Process(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity);

private:
    void CalculateFilterCoefficients(float w, float bw);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PLUGINS_BANDPASSFIR64_H
