// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelFishEye: the ICE channel that sets the fisheye post-effect.

#ifndef ICE_SK8_CHANNELS_ICEUSERCHANNELFISHEYE_H
#define ICE_SK8_CHANNELS_ICEUSERCHANNELFISHEYE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/interfaces/iicechannelhandler.h"
#include "ice/sk8/channels/iceuserchannelfade.h"
namespace ICE {

struct Vector4;

} // namespace ICE

class ICETake;
class ICEWidgetInfoList;
class ICEWidgetTimeBar;

/// The game's ICE fisheye channel (type 15): while the take's fisheye switch (element 107) is on,
/// UpdateFrameEnd writes its horizontal and vertical adjust ratios (elements 43, 45) and warp strength
/// (44) into the presentation's post-effect data, scaling the default H/V warp and vignette multipliers
/// by the warp strength relative to the default one; otherwise it restores the defaults.
class ICEUserChannelFishEye : public ICEChannelHandler
{
    const int mTypeID;
    const char *mFormatHorizontal;
    const char *mFormatVertical;
    const char *mFormatMult;
    int mIconTexture;
    const char *mIconLabel;
    ICEWidgetInfoList *mInfoList;
    bool mVisible;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int size)
    {
        return Sk8::UserICEAlloc(size, "ICEUserChannelFishEye");
    }

    static void operator delete(void *, void *);

    static void operator delete(void *mem, unsigned int size)
    {
        Sk8::UserICEFree(mem);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    ICEUserChannelFishEye();

    virtual ~ICEUserChannelFishEye();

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

#endif // ICE_SK8_CHANNELS_ICEUSERCHANNELFISHEYE_H
