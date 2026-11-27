// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Gain, the plug-in that applies a gain to all channels.

#ifndef RW_AUDIO_CORE_PLUGINS_GAIN_H
#define RW_AUDIO_CORE_PLUGINS_GAIN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "packetplayer.h"
#include "rw/audio/core/plugin.h"

namespace rw {
namespace audio {
namespace core {

class Mixer;

/// Gain plug-in: ATTRIBUTE_SETGAIN is a linear gain; Process copies every channel with the gain ramped from
/// mPreviousGain to it across the frame (CopyWithGainRamp), or set at once after a discontinuity.
class Gain : public PlugIn
{
public:
    enum Attribute
    {
        ATTRIBUTE_SETGAIN = 0,
        ATTRIBUTE_MAX = 1,
    };

    static const unsigned int GUID = ((static_cast<int>('G') << 24) | (static_cast<int>('a') << 16) | (static_cast<int>('i') << 8) | static_cast<int>('0'));
private:
    static PlugInDescRunTime sPlugInDescRunTime;
    static ChannelMapPair sChannelMaps[];
    static ParameterDescRunTime sParameterDescRunTime[];
    static ParameterDescToolSide sParameterDescToolSide[];
    static PlugInDescToolSide sPlugInDescToolSide;
    PlugIn::Attribute_t mAttribute[1];
    float mPreviousGain;

public:
    static PlugInDescRunTime *GetPlugInDescRunTime();

    static const PlugInDescToolSide *GetPlugInDescToolSide();

private:
    // 0x831285D0
    static unsigned int GetSize(PlugInConfig *)
    {
        return sizeof(Gain);
    }

    static bool CreateInstance(PlugIn *pPlugIn, void *pConstructorParams);

public:
    static BufferStatus Process(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PLUGINS_GAIN_H
