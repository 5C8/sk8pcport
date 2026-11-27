// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::HighPassFir64, the high pass plug-in built on a 64th order FIR filter.

#ifndef RW_AUDIO_CORE_PLUGINS_HIGHPASSFIR64_H
#define RW_AUDIO_CORE_PLUGINS_HIGHPASSFIR64_H

#if defined _MSC_VER
    #pragma once
#endif

#include "packetplayer.h"
#include "rw/audio/core/plugin.h"

namespace rw {
namespace audio {
namespace core {

class Mixer;

/// High pass plug-in: a 64th order FIR filter (Fir64; the response is symmetric, so 33 coefficients) on every output
/// channel. ATTRIBUTE_SETFREQUENCY gives the cut-off in Hz (initially 0). Process turns it into an angular frequency per
/// sample (at most pi), recalculates the coefficients when it changes and runs the Fir64, which lives behind the
/// plug-in at mFir64Offset with 256 bytes of history per channel (GetSize); a cut-off of 0 or below skips the filter
/// and clears its history.
class HighPassFir64 : public PlugIn
{
public:
    enum Attribute
    {
        ATTRIBUTE_SETFREQUENCY = 0,
        ATTRIBUTE_MAX = 1,
    };

    static const unsigned int GUID = ((static_cast<int>('H') << 24) | (static_cast<int>('F') << 16) | (static_cast<int>('6') << 8) | static_cast<int>('0'));
private:
    static PlugInDescRunTime sPlugInDescRunTime;
    static ChannelMapPair sChannelMaps[];
    static PlugInDescToolSide sPlugInDescToolSide;
    static ParameterDescRunTime sParameterDescRunTime[];
    static ParameterDescToolSide sParameterDescToolSide[];
    static const unsigned char HIGHPASS_INIT_FREQUENCY = 0;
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
    static unsigned int GetSize(PlugInConfig *);

    static bool CreateInstance(PlugIn *pPlugIn, void *pConstructorParams);

public:
    static BufferStatus Process(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity);

private:
    void CalculateFilterCoefficients(float w);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PLUGINS_HIGHPASSFIR64_H
