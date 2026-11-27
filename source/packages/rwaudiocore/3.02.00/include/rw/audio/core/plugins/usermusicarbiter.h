// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::UserMusicArbiter, the plug-in that yields to the player music.

#ifndef RW_AUDIO_CORE_PLUGINS_USERMUSICARBITER_H
#define RW_AUDIO_CORE_PLUGINS_USERMUSICARBITER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "packetplayer.h"
#include "rw/audio/core/plugin.h"

namespace rw {
namespace audio {
namespace core {

class Mixer;

/// Silences its input while the player's own music (Xbox 360 custom soundtrack) has control: Process reads the
/// title-music notification (XNotifyGetNext on mNotificationListener) and, when control changes, ramps the buffer from
/// one gain to the other (SourceScaling); the state is static, shared by all instances.
class UserMusicArbiter : public PlugIn
{
public:
    static const unsigned int GUID = ((static_cast<int>('U') << 24) | (static_cast<int>('m') << 16) | (static_cast<int>('a') << 8) | static_cast<int>('0'));
private:
    static PlugInDescRunTime sPlugInDescRunTime;
    static ChannelMapPair sChannelMaps[];
    static ParameterDescRunTime sParameterDescRunTime[];
    static ParameterDescToolSide sParameterDescToolSide[];
    static PlugInDescToolSide sPlugInDescToolSide;
    static unsigned char mPreviousTitleHasControl;
    static void *mNotificationListener;

public:
    static PlugInDescRunTime *GetPlugInDescRunTime();

    static const PlugInDescToolSide *GetPlugInDescToolSide();

private:
    // 0x83128918
    static unsigned int GetSize(PlugInConfig *)
    {
        return sizeof(UserMusicArbiter);
    }

    static bool CreateInstance(PlugIn *pPlugIn, void *pConstructorParams);

public:
    static BufferStatus Process(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity);

private:
    void SourceScaling(float startGain, float endGain, Mixer *pMixer);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PLUGINS_USERMUSICARBITER_H
