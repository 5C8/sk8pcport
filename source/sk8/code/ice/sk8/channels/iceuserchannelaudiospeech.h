// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelAudioSpeech: the ICE channel that queues and plays NIS speech from a scene.

#ifndef ICE_SK8_CHANNELS_ICEUSERCHANNELAUDIOSPEECH_H
#define ICE_SK8_CHANNELS_ICEUSERCHANNELAUDIOSPEECH_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/interfaces/iicechannelhandler.h"
#include "ice/sk8/channels/iceuserchannelaudiopost.h"
namespace ICE {

struct Vector4;

} // namespace ICE

class ICETake;
class ICEWidgetInfoList;
class ICEWidgetTimeBar;

/// Commands of a speech channel interval (element 122; editor names gICEAudioSpeechCmds).
enum eICEAudioSpeechCmds
{
    eICE_AUDIO_SPEECH_CMD_NONE = 0,
    eICE_AUDIO_SPEECH_CMD_QUEUE = 1,
    eICE_AUDIO_SPEECH_CMD_PLAY = 2,
    eICE_NUM_AUDIO_SPEECH_CMD = 3,
};

/// The game's ICE speech channel (type 29): each interval holds a command (element 122, gICEAudioSpeechCmds: None,
/// Queue, Play), a character (element 124, one of the 42 gICEAudioSpeechCharacters, Sk8::Audio::eSk8Characters) and a
/// speech id (element 123); FireEvent calls Sk8::Audio::AudioSystem::QueueNISSpeech or PlayNISSpeech(character, id).
class ICEUserChannelAudioSpeech : public ICEChannelHandler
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

    ICEUserChannelAudioSpeech();

    virtual ~ICEUserChannelAudioSpeech();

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
    void FireEvent(unsigned int cmd, unsigned int character, unsigned int id);
};

extern const char *gICEAudioSpeechCmds[3];
extern const char *gICEAudioSpeechCharacters[42];

#endif // ICE_SK8_CHANNELS_ICEUSERCHANNELAUDIOSPEECH_H
