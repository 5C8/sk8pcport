// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelFog: the ICE channel that overrides the presentation's fog during a scene.

#ifndef ICE_SK8_CHANNELS_ICEUSERCHANNELFOG_H
#define ICE_SK8_CHANNELS_ICEUSERCHANNELFOG_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/interfaces/iicechannelhandler.h"

namespace ICE {

struct Vector4;

} // namespace ICE

class ICETake;
class ICEWidgetColorPicker;
class ICEWidgetInfoList;
class ICEWidgetTimeBar;

/// The game's ICE fog channel (type 16): while element 108 is on, UpdateFrameEnd writes the fog colour (elements
/// 46-48, a colour wheel position), maximum (50), start (51) and distance (49, fogEnd) into the presentation's ICE
/// post-effect data, else the defaults; RenderUI shows the colour on a colour picker and as RGB.
class ICEUserChannelFog : public ICEChannelHandler
{
    const int mTypeID;
    const char *mFormat;
    const char *mFormatStart;
    const char *mFormatDist;
    const char *mFormatMax;
    int mIconTexture;
    const char *mIconLabel;
    ICEWidgetInfoList *mInfoList;
    ICEWidgetColorPicker *mColorPicker;
    bool mVisible;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int size)
    {
        return Sk8::UserICEAlloc(size, "ICEUserChannelFog");
    }

    static void operator delete(void *, void *);

    static void operator delete(void *mem, unsigned int size)
    {
        Sk8::UserICEFree(mem);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    ICEUserChannelFog();

    virtual ~ICEUserChannelFog();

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

    virtual void SetIcon(ICEWidgetTimeBar *timebar);

    virtual void RenderUI(ICETake *t);
};

#endif // ICE_SK8_CHANNELS_ICEUSERCHANNELFOG_H
