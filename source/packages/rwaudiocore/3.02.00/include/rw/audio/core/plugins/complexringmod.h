// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::ComplexRingMod, the plug-in that ring modulates a two channel (complex) signal with a complex
/// oscillator, shifting its frequencies.

#ifndef RW_AUDIO_CORE_PLUGINS_COMPLEXRINGMOD_H
#define RW_AUDIO_CORE_PLUGINS_COMPLEXRINGMOD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "packetplayer.h"
#include "rw/audio/core/plugin.h"

namespace rw {
namespace audio {
namespace core {

class Mixer;

/// Complex ring modulator: with two input channels (the two parts of a complex signal, as Hilbert makes it) Process
/// multiplies them by the cosine and sine of an oscillator of ATTRIBUTE_SETFREQUENCY Hz (initially 0), whose phase
/// mTheta runs on from frame to frame.
class ComplexRingMod : public PlugIn
{
public:
    enum Attribute
    {
        ATTRIBUTE_SETFREQUENCY = 0,
        ATTRIBUTE_MAX = 1,
    };

    static const unsigned int GUID = ((static_cast<int>('C') << 24) | (static_cast<int>('R') << 16) | (static_cast<int>('M') << 8) | static_cast<int>('0'));
private:
    static PlugInDescRunTime sPlugInDescRunTime;
    static ChannelMapPair sChannelMaps[];
    static PlugInDescToolSide sPlugInDescToolSide;
    static ParameterDescRunTime sParameterDescRunTime[];
    static ParameterDescToolSide sParameterDescToolSide[];
    static const int RINGMOD_INIT_FREQUENCY = 0;
    PlugIn::Attribute_t mAttribute[1];
    float mTheta;

public:
    static PlugInDescRunTime *GetPlugInDescRunTime();

    static const PlugInDescToolSide *GetPlugInDescToolSide();

private:
    // 0x83128950
    static unsigned int GetSize(PlugInConfig *)
    {
        return sizeof(ComplexRingMod);
    }

    static bool CreateInstance(PlugIn *pPlugIn, void *pConstructorParams);

public:
    static BufferStatus Process(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PLUGINS_COMPLEXRINGMOD_H
