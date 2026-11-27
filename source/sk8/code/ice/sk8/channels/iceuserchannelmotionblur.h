// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelMotionBlur: the ICE channel that overrides the motion blur post effect.

#ifndef ICE_SK8_CHANNELS_ICEUSERCHANNELMOTIONBLUR_H
#define ICE_SK8_CHANNELS_ICEUSERCHANNELMOTIONBLUR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/interfaces/iicechannelhandler.h"
#include "ice/sk8/channels/iceuserchannellightrig.h"
namespace ICE {

struct Vector4;

} // namespace ICE

class ICETake;
class ICEWidgetInfoList;
class ICEWidgetTimeBar;

/// The game's ICE motion blur channel (type 12): inside a motion blur override interval (element 104) UpdateFrameEnd
/// sets the post effects' motion blur value (34) and object apply flag (105), else restores their defaults.
class ICEUserChannelMotionBlur : public ICEChannelHandler
{
    const int mTypeID;
    const char *mFormatValue;
    const char *mFormatObjectApply;
    int mIconTexture;
    const char *mIconLabel;
    ICEWidgetInfoList *mInfoList;
    bool mVisible;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int size)
    {
        return Sk8::UserICEAlloc(size, "ICEUserChannelMotionBlur");
    }

    static void operator delete(void *, void *);

    static void operator delete(void *mem, unsigned int size)
    {
        Sk8::UserICEFree(mem);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    ICEUserChannelMotionBlur();

    virtual ~ICEUserChannelMotionBlur();

    virtual void Init()
    {
    }

    virtual void OnTakeSetup()
    {
    }

    virtual void OnTakeStart()
    {
    }

    virtual void OnTakeChange()
    {
    }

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

    virtual const char *GetIconLabel()
    {
        return mIconLabel;
    }

    virtual int GetTypeID()
    {
        return mTypeID;
    }

    virtual const ICE::Vector4 *GetFillColor(ICETake *t, unsigned short interval, bool highlighted);

    virtual unsigned int GetRelativeValue(unsigned int sceneHash, int elementIndex, unsigned int currentValue, int inc);

    virtual const char *GetLabel(unsigned int sceneHash, int elementIndex, unsigned int intervalValue);

    virtual void RenderUI(ICETake *t);

    virtual void SetIcon(ICEWidgetTimeBar *timebar);
};

#endif // ICE_SK8_CHANNELS_ICEUSERCHANNELMOTIONBLUR_H
