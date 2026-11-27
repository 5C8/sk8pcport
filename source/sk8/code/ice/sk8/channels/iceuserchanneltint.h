// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelTint: the ICE channel that overrides the NIS near and far tint and negative.

#ifndef ICE_SK8_CHANNELS_ICEUSERCHANNELTINT_H
#define ICE_SK8_CHANNELS_ICEUSERCHANNELTINT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/interfaces/iicechannelhandler.h"
#include "ice/sk8/channels/iceuserchannelsaturate.h"
namespace ICE {

struct Vector4;

} // namespace ICE

class ICETake;
class ICEWidgetColorPicker;
class ICEWidgetInfoList;
class ICEWidgetTimeBar;

/// The game's ICE tint channel (type 22): while element 116 is on, UpdateFrameEnd converts the near (64-66) and far
/// (67-69) colour wheel positions to RGB for the presentation's NIS saturate colours and sets the negative flags
/// (114, 115), else the defaults; RenderUI shows both colours on colour pickers and as RGB.
class ICEUserChannelTint : public ICEChannelHandler
{
    const int mTypeID;
    const char *mFormatNear;
    const char *mFormatFar;
    int mIconTexture;
    const char *mIconLabel;
    ICEWidgetInfoList *mInfoList;
    ICEWidgetColorPicker *mColorPickerNear;
    ICEWidgetColorPicker *mColorPickerFar;
    bool mVisible;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int size)
    {
        return Sk8::UserICEAlloc(size, "ICEUserChannelTint");
    }

    static void operator delete(void *, void *);

    static void operator delete(void *mem, unsigned int size)
    {
        Sk8::UserICEFree(mem);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    ICEUserChannelTint();

    virtual ~ICEUserChannelTint();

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

    virtual void RenderUI(ICETake *t);

    virtual void SetIcon(ICEWidgetTimeBar *timebar);
};

#endif // ICE_SK8_CHANNELS_ICEUSERCHANNELTINT_H
