// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelBloom: the ICE channel that sets the post-effect bloom of a scene.

#ifndef ICE_SK8_CHANNELS_ICEUSERCHANNELBLOOM_H
#define ICE_SK8_CHANNELS_ICEUSERCHANNELBLOOM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/interfaces/iicechannelhandler.h"
#include "ice/sk8/channels/iceuserchannelaudiospeech.h"
namespace ICE {

struct Vector4;

} // namespace ICE

class ICETake;
class ICEWidgetInfoList;
class ICEWidgetTimeBar;

/// The game's ICE bloom channel (type 13): while element 106 is set, UpdateFrameEnd writes the take's bloom threshold
/// (element 36) and intensity (element 35) into the presentation's ICE post-effect data; otherwise it restores the defaults.
class ICEUserChannelBloom : public ICEChannelHandler
{
    const int mTypeID;
    const char *mFormatThreshold;
    const char *mFormatIntensity;
    int mIconTexture;
    const char *mIconLabel;
    ICEWidgetInfoList *mInfoList;
    bool mVisible;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int size)
    {
        return Sk8::UserICEAlloc(size, "ICEUserChannelBloom");
    }

    static void operator delete(void *, void *);

    static void operator delete(void *mem, unsigned int size)
    {
        Sk8::UserICEFree(mem);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    ICEUserChannelBloom();

    virtual ~ICEUserChannelBloom();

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

#endif // ICE_SK8_CHANNELS_ICEUSERCHANNELBLOOM_H
