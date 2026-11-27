// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelFreeze: the ICE channel that freezes the scene player and sends the photo and killable
/// notifications from a scene.

#ifndef ICE_SK8_CHANNELS_ICEUSERCHANNELFREEZE_H
#define ICE_SK8_CHANNELS_ICEUSERCHANNELFREEZE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/interfaces/iicechannelhandler.h"

namespace ICE {

struct Vector4;

} // namespace ICE

class ICETake;
class ICEWidgetInfoList;
class ICEWidgetTimeBar;

/// Commands of a freeze channel interval (element 127; editor names gICEFreezeCmds).
enum eICEFreezeCmds
{
    eICE_FREEZE_CMD_NONE = 0,
    eICE_FREEZE_CMD_TIMEOUT = 1,
    eICE_FREEZE_CMD_PERMANENT = 2,
    eICE_FREEZE_CMD_OWNED = 3,
    eICE_FREEZE_CMD_PHOTO_SHOT = 4,
    eICE_FREEZE_CMD_PHOTO_DISPLAY = 5,
    eICE_FREEZE_CMD_KILLABLE = 6,
    eICE_FREEZE_CMD_JUMP = 7,
    eICE_NUM_FREEZE_CMD = 8,
};

/// The game's ICE freeze channel (type 31): each interval holds a command (element 127, eICEFreezeCmds) and a frame
/// count (element 128); FireEvent freezes the scene player for that long or for good, sends the photo shot
/// (cMsgNISFEEvent) or killable (cMsgNISChallengeNotify) message, or jumps the active scene to that frame.
class ICEUserChannelFreeze : public ICEChannelHandler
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

    ICEUserChannelFreeze();

    virtual ~ICEUserChannelFreeze();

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
    void FireEvent(unsigned int cmd, unsigned int frames);
};

extern const char *gICEFreezeCmds[8];

#endif // ICE_SK8_CHANNELS_ICEUSERCHANNELFREEZE_H
