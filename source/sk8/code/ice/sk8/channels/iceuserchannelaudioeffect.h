// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelAudioEffect: the ICE channel that triggers NIS sound effects from a scene.

#ifndef ICE_SK8_CHANNELS_ICEUSERCHANNELAUDIOEFFECT_H
#define ICE_SK8_CHANNELS_ICEUSERCHANNELAUDIOEFFECT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/interfaces/iicechannelhandler.h"
#include "ICE/runtime/common/icedata.h"
#include "ice/sk8/channels/iceuserchannelfog.h"
#include "ice/sk8/channels/iceuserchannelfreeze.h"
#include "ice/sk8/channels/iceuserchannelgreyscale.h"
#include "ice/sk8/channels/iceuserchannelpostbrightness.h"
#include "ice/sk8/channels/iceuserchannelpostmodulate.h"
#include "ice/sk8/channels/iceuserchannelpostquantise.h"
#include "main/simpres/streamercontroller.h"
#include "render/font/font.h"
namespace ICE {

struct Vector4;

} // namespace ICE

class ICETake;
class ICEWidgetInfoList;
class ICEWidgetTimeBar;

/// Commands of an audio effect channel interval (editor names gICEAudioEffectCmds).
enum eICEAudioEffectCmds
{
    eICE_AUDIO_EFFECT_CMD_NONE = 0,
    eICE_AUDIO_EFFECT_CMD_QUEUE = 1,
    eICE_AUDIO_EFFECT_CMD_PLAY = 2,
    eICE_NUM_AUDIO_EFFECT_CMD = 3,
};

/// The game's ICE audio effect channel (type 27): each interval holds a command (gICEAudioEffectCmds: None, Queue,
/// Play) and an effect id; FireEvent plays the id through Sk8::Audio::AudioSystem::PlayNISSfx on a Play command.
class ICEUserChannelAudioEffect : public ICEChannelHandler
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

    ICEUserChannelAudioEffect();

    virtual ~ICEUserChannelAudioEffect();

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

extern const char *gICEAudioEffectCmds[3];

#endif // ICE_SK8_CHANNELS_ICEUSERCHANNELAUDIOEFFECT_H
