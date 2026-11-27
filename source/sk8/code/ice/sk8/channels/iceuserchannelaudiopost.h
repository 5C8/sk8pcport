// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelAudioPost: the ICE channel that queues and plays NIS post-production audio from a scene.

#ifndef ICE_SK8_CHANNELS_ICEUSERCHANNELAUDIOPOST_H
#define ICE_SK8_CHANNELS_ICEUSERCHANNELAUDIOPOST_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/interfaces/iicechannelhandler.h"
#include "ice/sk8/channels/iceuserchannelaudiomusic.h"
namespace ICE {

struct Vector4;

} // namespace ICE

class ICETake;
class ICEWidgetInfoList;
class ICEWidgetTimeBar;

/// Commands of a post audio channel interval (element 125; editor names gICEAudioPostCmds).
enum eICEAudioPostCmds
{
    eICE_AUDIO_POST_CMD_NONE = 0,
    eICE_AUDIO_POST_CMD_QUEUE = 1,
    eICE_AUDIO_POST_CMD_PLAY = 2,
    eICE_NUM_AUDIO_POST_CMD = 3,
};

/// The game's ICE post-production audio channel (type 30): each interval holds a command (element 125,
/// gICEAudioPostCmds: None, Queue, Play) and an id (element 126); FireEvent calls Sk8::Audio::AudioSystem::QueueNISPost(id)
/// or PlayNISPost().
class ICEUserChannelAudioPost : public ICEChannelHandler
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

    ICEUserChannelAudioPost();

    virtual ~ICEUserChannelAudioPost();

    virtual void Init()
    {
    }

    virtual void OnTakeSetup();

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

extern const char *gICEAudioPostCmds[3];

#endif // ICE_SK8_CHANNELS_ICEUSERCHANNELAUDIOPOST_H
