// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Snd9Service, the plug-in that runs the SND9 sound system inside rwaudiocore.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary: the file name and the
/// member names come from the Skate 2 PDB (rwaudiocore 4.04.00, plugins\snd9.h), the Skate 1 layout (96 bytes, no
/// TimerHandle or mTimerAdded) from GetSize, the constructor and CreateInstance.

#ifndef RW_AUDIO_CORE_PLUGINS_SND9_H
#define RW_AUDIO_CORE_PLUGINS_SND9_H

#if defined _MSC_VER
    #pragma once
#endif

#include "packetplayer.h"
#include "rw/audio/core/plugin.h"

namespace rw {
namespace audio {
namespace core {

class Mixer;

/// SND9 service plug-in (Snd9::System::Init puts it on its own voice, gpSnd9ServiceVoice): a timer client drives
/// SND9's servers at the system sample rate, and Process copies the SND9 mixer's six output channels (mpMixBuf,
/// one block of MIXER_FRAME_SIZE samples each in the MIXBUFSIZE bytes at mpMixBufStart) to the plug-in's output.
class Snd9Service : public PlugIn
{
public:
    static const unsigned int GUID = ((static_cast<int>('S') << 24) | (static_cast<int>('9') << 16) | (static_cast<int>('S') << 8) | static_cast<int>('0'));
private:
    static PlugInDescRunTime sPlugInDescRunTime;
    static ChannelMapPair sChannelMaps[];
    static PlugInDescToolSide sPlugInDescToolSide;
    static const unsigned char OUTPUT_CHANNELS = 6;
    static const unsigned short MIXBUFSIZE = 6144;  // bytes: OUTPUT_CHANNELS blocks of MIXER_FRAME_SIZE floats (binary's storage 0x1800)
    TimerClient mTimerClient;
    float *mpMixBufStart;
    float *mpMixBuf[6];
    float mSampleRate;
    int mTimerTick;
    int mTimerSamplesMixed;
    int mSamplesToTimer;

public:
    static PlugInDescRunTime *GetPlugInDescRunTime();

    static const PlugInDescToolSide *GetPlugInDescToolSide();

private:
    Snd9Service(const Snd9Service &);

public:
    // 0x83164228
    Snd9Service()
    {
    }

private:
    Snd9Service &operator=(const Snd9Service &);

    // 0x8312DFF0
    static unsigned int GetSize(PlugInConfig *)
    {
        return sizeof(Snd9Service);
    }

    static bool CreateInstance(PlugIn *pPlugIn, void *pConstructorParams);

public:
    static BufferStatus Process(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity);

private:
    virtual void ReleaseEvent();

    static void RwacTimerClient(void *pContext, float time);

    void UpdateSnd9SampleRate(float sampleRate);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PLUGINS_SND9_H
