// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::GainFader, the plug-in that fades a voice's gain to a target over a time with a chosen fade curve.

#ifndef RW_AUDIO_CORE_PLUGINS_GAINFADER_H
#define RW_AUDIO_CORE_PLUGINS_GAINFADER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "packetplayer.h"
#include "rw/audio/core/plugin.h"

namespace rw {
namespace audio {
namespace core {

class Mixer;

/// Gain fader plug-in: EVENT_STARTFADE (StartFadeParams) starts a fade from the current gain to endGain over
/// fadeTime seconds, at startTime or at once, along a FadeType curve; ATTRIBUTE_GETCURRENTGAIN reads the gain.
/// The nested types are its event parameters, the command that hands a fade to the mixer thread, and the fade
/// state machine.
class GainFader : public PlugIn
{
public:
    enum Attribute
    {
        ATTRIBUTE_GETCURRENTGAIN = 0,
        ATTRIBUTE_MAX = 1,
    };

    enum EventId
    {
        EVENT_STARTFADE = 0,
    };

    enum FadeType
    {
        FADETYPE_LINEARAMPLITUDE = 0,
        FADETYPE_LINEARPOWER = 1,
        FADETYPE_SINAMPLITUDE = 2,
        FADETYPE_MAX = 3,
    };

    struct StartFadeParams
    {
        double startTime;
        float fadeTime;
        float endGain;
        float fadeType;
    };

    enum FadeState
    {
        FADESTATE_FINISHED = 0,
        FADESTATE_PENDING = 1,
        FADESTATE_FADING = 2,
        NUM_STATES = 3,
    };

    struct StartFadeCommand : public Command
    {
        double startTime;
        float fadeTime;
        float endGain;
        GainFader::FadeType fadeType;
    };

    struct Request
    {
        double startTime;
        float fadeTime;
        float endGain;
        GainFader::FadeType fadeType;
    };

    static const unsigned int GUID = ((static_cast<int>('G') << 24) | (static_cast<int>('a') << 16) | (static_cast<int>('F') << 8) | static_cast<int>('0'));
private:
    static PlugInDescRunTime sPlugInDescRunTime;
    static ChannelMapPair sChannelMaps[];
    static PlugInDescToolSide sPlugInDescToolSide;
    static ParameterDescRunTime sParameterDescRunTime[];
    static ParameterDescToolSide sParameterDescToolSide[];
    static EventDescRunTime sEventDescRunTime[];
    static EventDescToolSide sEventDescToolSide[];
    PlugIn::Attribute_t mAttribute[1];
    GainFader::Request mLastRequest;
    double mStartTime;
    float mFadeTime;
    int mFadeSamplesTotal;
    int mCurrentFadeSample;
    float mStartGain;
    float mEndGain;
    float mLastGain;
    unsigned char mUnservicedRequest;
    unsigned char mFadeState;
    unsigned char mFadeType;

public:
    static PlugInDescRunTime *GetPlugInDescRunTime();

    static const PlugInDescToolSide *GetPlugInDescToolSide();

private:
    // 0x831285D8
    static unsigned int GetSize(PlugInConfig *)
    {
        return sizeof(GainFader);
    }

    static bool CreateInstance(PlugIn *, void *);

public:
    static BufferStatus Process(PlugIn *, Mixer *, bool);

private:
    virtual void EventEvent(int, void *);

    static int StartFadeHandler(Command *);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PLUGINS_GAINFADER_H
