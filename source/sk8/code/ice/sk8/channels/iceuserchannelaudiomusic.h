// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelAudioMusic: the ICE channel that queues and plays NIS music from a scene.

#ifndef ICE_SK8_CHANNELS_ICEUSERCHANNELAUDIOMUSIC_H
#define ICE_SK8_CHANNELS_ICEUSERCHANNELAUDIOMUSIC_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/interfaces/iicechannelhandler.h"
#include "ice/sk8/channels/iceuserchannelaudioeffect.h"
namespace ICE {

struct Vector4;

} // namespace ICE

class ICETake;
class ICEWidgetInfoList;
class ICEWidgetTimeBar;

/// Commands of a music channel interval (element 120; editor names gICEAudioMusicCmds).
enum eICEAudioMusicCmds
{
    eICE_AUDIO_MUSIC_CMD_NONE = 0,
    eICE_AUDIO_MUSIC_CMD_QUEUE = 1,
    eICE_AUDIO_MUSIC_CMD_PLAY = 2,
    eICE_NUM_AUDIO_MUSIC_CMD = 3,
};

/// The game's ICE music channel (type 28): each interval holds a command (element 120, gICEAudioMusicCmds: None,
/// Queue, Play) and a music id (element 121); FireEvent calls Sk8::Audio::AudioSystem::QueueNISMusic or PlayNISMusic.
class ICEUserChannelAudioMusic : public ICEChannelHandler
{
    unsigned short mPreviousInterval;
    bool mIsTakeChange;
    const int mTypeID;
    int mIconTexture;
    const char *mIconLabel;
    ICEWidgetInfoList *mInfoList;
    bool mVisible;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int size)
    {
        return Sk8::UserICEAlloc(size, "ICEChannelHandler");
    }

    static void operator delete(void *, void *);

    static void operator delete(void *mem, unsigned int size)
    {
        Sk8::UserICEFree(mem);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    ICEUserChannelAudioMusic();

    virtual ~ICEUserChannelAudioMusic();

    virtual void Init()
    {
    }

    virtual void OnTakeSetup()
    {
    }

    virtual void OnTakeStart();

    virtual void OnTakeChange();

    virtual void OnSceneSetTime(float startTime)
    {
    }

    virtual void OnRelease()
    {
    }

    virtual void UpdateFrameBegin(ICETake *t, float dT);

    virtual void UpdateFrameEnd(ICETake *t, float dT);

    virtual void SetVisible(bool x)
    {
        mVisible = x;
    }

    virtual bool IsVisible()
    {
        return mVisible;
    }

    virtual int GetTypeID()
    {
        return mTypeID;
    }

    virtual const char *GetIconLabel()
    {
        return mIconLabel;
    }

    virtual const ICE::Vector4 *GetFillColor(ICETake *t, unsigned short interval, bool highlighted);

    virtual unsigned int GetRelativeValue(unsigned int sceneHash, int elementIndex, unsigned int currentValue, int inc);

    virtual const char *GetLabel(unsigned int sceneHash, int elementIndex, unsigned int intervalValue);

    virtual void SetIcon(ICEWidgetTimeBar *timebar);

    virtual void RenderUI(ICETake *t);

private:
    void FireEvent(unsigned int cmd, unsigned int id);
};

extern const char *gICEAudioMusicCmds[3];

#endif // ICE_SK8_CHANNELS_ICEUSERCHANNELAUDIOMUSIC_H
