// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::HighPassIir2, the high pass plug-in built on second order IIR filters.

#ifndef RW_AUDIO_CORE_PLUGINS_HIGHPASSIIR2_H
#define RW_AUDIO_CORE_PLUGINS_HIGHPASSIIR2_H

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

/// High pass plug-in: a second order IIR filter (Iir2) per output channel, up to six, sharing one set of coefficients.
/// ATTRIBUTE_SETFREQUENCY gives the cut-off in Hz (initially 0). Process turns it into an angular frequency per
/// sample (at most 0.999 pi), recalculates the coefficients when it changes and filters each channel; a cut-off of
/// 0.001 pi or below skips the filter. CreateInstance sets a decay of 450 samples.
class HighPassIir2 : public PlugIn
{
public:
    enum Attribute
    {
        ATTRIBUTE_SETFREQUENCY = 0,
        ATTRIBUTE_MAX = 1,
    };

    static const unsigned int GUID = ((static_cast<int>('H') << 24) | (static_cast<int>('I') << 16) | (static_cast<int>('2') << 8) | static_cast<int>('0'));
private:
    static PlugInDescRunTime sPlugInDescRunTime;
    static ChannelMapPair sChannelMaps[];
    static PlugInDescToolSide sPlugInDescToolSide;
    static ParameterDescRunTime sParameterDescRunTime[];
    static ParameterDescToolSide sParameterDescToolSide[];
    static const unsigned char HIGHPASS_INIT_FREQUENCY = 0;
    static const unsigned char FILTER_ORDER = 2;
    PlugIn::Attribute_t mAttribute[1];
    Iir2 mIir2[6];
    Iir2::FilterCoefficients mCoefficients;
    float mLastNormalizedFrequency;

public:
    static PlugInDescRunTime *GetPlugInDescRunTime();

    static const PlugInDescToolSide *GetPlugInDescToolSide();

private:
    // 0x831285E0
    static unsigned int GetSize(PlugInConfig *)
    {
        return sizeof(HighPassIir2);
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

#endif // RW_AUDIO_CORE_PLUGINS_HIGHPASSIIR2_H
