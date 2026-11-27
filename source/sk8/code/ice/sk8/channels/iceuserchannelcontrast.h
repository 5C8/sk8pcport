// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelContrast: the ICE channel that sets the NIS post-effect contrast.

#ifndef ICE_SK8_CHANNELS_ICEUSERCHANNELCONTRAST_H
#define ICE_SK8_CHANNELS_ICEUSERCHANNELCONTRAST_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/interfaces/iicechannelhandler.h"
#include "ice/sk8/channels/iceuserchannelcharactereffectmask.h"
namespace ICE {

struct Vector4;

} // namespace ICE

class ICETake;
class ICEWidgetInfoList;
class ICEWidgetTimeBar;

/// The game's ICE contrast channel (type 19): while the take's contrast switch (element 111) is on,
/// UpdateFrameEnd writes its near contrast and midpoint (elements 58, 59) and far contrast and midpoint
/// (56, 57) into the presentation's NIS post-effect data; otherwise it restores the defaults.
class ICEUserChannelContrast : public ICEChannelHandler
{
    const int mTypeID;
    const char *mFormatNear;
    const char *mFormatFar;
    int mIconTexture;
    const char *mIconLabel;
    ICEWidgetInfoList *mInfoList;
    bool mVisible;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int size)
    {
        return Sk8::UserICEAlloc(size, "ICEUserChannelContrast");
    }

    static void operator delete(void *, void *);

    static void operator delete(void *mem, unsigned int size)
    {
        Sk8::UserICEFree(mem);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    ICEUserChannelContrast();

    virtual ~ICEUserChannelContrast();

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

#endif // ICE_SK8_CHANNELS_ICEUSERCHANNELCONTRAST_H
