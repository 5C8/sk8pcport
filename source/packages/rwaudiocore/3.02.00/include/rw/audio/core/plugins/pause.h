// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Pause, the pause plug-in.

#ifndef RW_AUDIO_CORE_PLUGINS_PAUSE_H
#define RW_AUDIO_CORE_PLUGINS_PAUSE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "packetplayer.h"
#include "rw/audio/core/plugin.h"

namespace rw {
namespace audio {
namespace core {

class Mixer;

/// Pause plug-in: ATTRIBUTE_SETPAUSECONTROL (PauseControl, initially unpaused) pauses and unpauses its voice with a
/// gain ramp of PAUSE_RAMP_SAMPLES samples. PreProcess tells the mixer how many samples to request upstream (none while
/// paused, at most the samples left until the ramp ends while it changes state); a discontinuity jumps straight to the
/// requested state.
class Pause : public PlugIn
{
public:
    enum PauseControl
    {
        PAUSECONTROL_UNPAUSED = 0,
        PAUSECONTROL_PAUSED = 1,
        PAUSECONTROL_MAX = 2,
    };

    enum Attribute
    {
        ATTRIBUTE_SETPAUSECONTROL = 0,
        ATTRIBUTE_MAX = 1,
    };

    enum PauseState
    {
        STATE_PAUSED = 0,
        STATE_PAUSING = 1,
        STATE_UNPAUSED = 2,
        STATE_UNPAUSING = 3,
    };

    static const unsigned int GUID = ((static_cast<int>('P') << 24) | (static_cast<int>('a') << 16) | (static_cast<int>('u') << 8) | static_cast<int>('0'));
private:
    static PlugInDescRunTime sPlugInDescRunTime;
    static ChannelMapPair sChannelMaps[];
    static PlugInDescToolSide sPlugInDescToolSide;
    static ParameterDescRunTime sParameterDescRunTime[];
    static ParameterDescToolSide sParameterDescToolSide[];
    static EventDescRunTime sEventDescRunTime[];
    static EventDescToolSide sEventDescToolSide[];
    static const unsigned char PAUSE_RAMP_SAMPLES = 64;
    PlugIn::Attribute_t mAttribute[1];
    float mGain;
    unsigned short mOutputSamplesRequested;
    unsigned char mSamplesRemainingUntilStateChange;
    unsigned char mPauseState;
    unsigned char mDiscontinuity;

public:
    static PlugInDescRunTime *GetPlugInDescRunTime();

    static const PlugInDescToolSide *GetPlugInDescToolSide();

private:
    // 0x83128788
    static unsigned int GetSize(PlugInConfig *)
    {
        return sizeof(Pause);
    }

    static bool CreateInstance(PlugIn *pPlugIn, void *pConstructorParams);

public:
    static BufferStatus Process(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity);

    static int PreProcess(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity, int outputSamplesRequested);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PLUGINS_PAUSE_H
