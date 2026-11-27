// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::BandPassIir2, the band pass plug-in built on second order IIR filters.

#ifndef RW_AUDIO_CORE_PLUGINS_BANDPASSIIR2_H
#define RW_AUDIO_CORE_PLUGINS_BANDPASSIIR2_H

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

/// Band pass plug-in: a second order IIR filter (Iir2) per output channel, up to six, sharing one set of coefficients.
/// ATTRIBUTE_SETFREQUENCY and ATTRIBUTE_SETBANDWIDTH give the pass band in Hz (initially 1000000). Process turns them
/// into angular frequencies per sample (the frequency kept between 0.001 pi and 0.999 pi), recalculates the
/// coefficients when they change and filters each channel; a band reaching past 0 or the Nyquist frequency skips the
/// filter.
class BandPassIir2 : public PlugIn
{
public:
    enum Attribute
    {
        ATTRIBUTE_SETFREQUENCY = 0,
        ATTRIBUTE_SETBANDWIDTH = 1,
        ATTRIBUTE_MAX = 2,
    };

    static const unsigned int GUID = ((static_cast<int>('B') << 24) | (static_cast<int>('I') << 16) | (static_cast<int>('2') << 8) | static_cast<int>('0'));
private:
    static PlugInDescRunTime sPlugInDescRunTime;
    static ChannelMapPair sChannelMaps[];
    static PlugInDescToolSide sPlugInDescToolSide;
    static ParameterDescRunTime sParameterDescRunTime[];
    static ParameterDescToolSide sParameterDescToolSide[];
    static const int BANDPASS_INIT_FREQUENCY = 1000000;
    static const int BANDPASS_INIT_BANDWIDTH = 1000000;
    static const unsigned char FILTER_ORDER = 2;
    PlugIn::Attribute_t mAttribute[2];
    Iir2 mIir2[6];
    Iir2::FilterCoefficients mCoefficients;
    float mLastNormalizedFrequency;
    float mLastNormalizedBandwidth;

public:
    static PlugInDescRunTime *GetPlugInDescRunTime();

    static const PlugInDescToolSide *GetPlugInDescToolSide();

private:
    // 0x83128368
    static unsigned int GetSize(PlugInConfig *)
    {
        return sizeof(BandPassIir2);
    }

    static bool CreateInstance(PlugIn *pPlugIn, void *pConstructorParams);

public:
    static BufferStatus Process(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity);

private:
    void CalculateFilterCoefficients(float w, float bw);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PLUGINS_BANDPASSIIR2_H
